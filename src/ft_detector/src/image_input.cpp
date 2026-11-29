#include <cv_bridge/cv_bridge.h>
#include <image_transport/image_transport.h>
#include <ros/ros.h>
#include <sensor_msgs/Image.h>
#include <sensor_msgs/CameraInfo.h>
#include <opencv2/imgproc.hpp>           
#include <sensor_msgs/image_encodings.h> 
#include <vector>
#include <cmath>
#include <algorithm>                 
#include <string>      
#include <utility>
#include <opencv2/calib3d.hpp>
#include <geometry_msgs/TransformStamped.h>
#include <tf2/LinearMath/Matrix3x3.h>
#include <tf2/LinearMath/Quaternion.h>
#include <tf2_ros/transform_broadcaster.h>
#include <ft_detector/ArmorDetection.h>
#include <ft_detector/ArmorDetections.h>
#include <cstdint>
#include <dynamic_reconfigure/server.h>
#include <ft_detector/DetectorConfig.h>

  // 端点确定：返回一根灯条的两个端点，first 是上端，second 是下端。
  std::pair<cv::Point2f, cv::Point2f> get_light_endpoints(
    const cv::RotatedRect& light) {
    cv::Point2f corners[4];
    light.points(corners);
  // 相邻的两条边中，较短的一条就是灯条的短边。
  const double edge_01 = cv::norm(corners[1] - corners[0]);
  const double edge_12 = cv::norm(corners[2] - corners[1]);

   cv::Point2f top;
   cv::Point2f bottom;
   if (edge_01 <= edge_12) {
    top = (corners[0] + corners[1]) * 0.5f;
    bottom = (corners[2] + corners[3]) * 0.5f;
    } 
   else {
    top = (corners[1] + corners[2]) * 0.5f;
    bottom = (corners[3] + corners[0]) * 0.5f;
    }
  // 图像的 y 向下增大，所以 y 较小的端点在上面。
   if (top.y > bottom.y) {
    std::swap(top, bottom);
   }
   return {top, bottom};
  }

  //把成功解算的结果装在一起
  struct ArmorPose {
  cv::Vec3d rvec;
  cv::Vec3d tvec;
  double error_px;
  };

  bool draw_armor_pose(const std::vector<cv::Point2f>& image_points,
                     double width_m,
                     double light_length_m,
                     const sensor_msgs::CameraInfo& info,
                     cv::Mat& debug_image,
                     ArmorPose& pose) {

  // K[0] 和 K[4] 对应 fx、fy。四点需要围成一个凸四边形。
  if (info.K[0] <= 0.0 || info.K[4] <= 0.0 ||
      !cv::isContourConvex(image_points)) {
    return false;
  }

  const float half_width = static_cast<float>(width_m / 2.0);
  const float half_length = static_cast<float>(light_length_m / 2.0);
  const std::vector<cv::Point3f> object_points = {
      {-half_width, -half_length, 0.0f},
      { half_width, -half_length, 0.0f},
      { half_width,  half_length, 0.0f},
      {-half_width,  half_length, 0.0f}
  };

  // CameraInfo 的 K 是按行存放的 9 个数，D 是畸变系数。
  const cv::Matx33d camera_matrix(info.K.data());
  const cv::Mat distortion(info.D, true);

  // IPPE 适用于这里的平面四点。tvec 的单位随实物点，这里是米。
  cv::Vec3d rvec, tvec;
  if (!cv::solvePnP(object_points, image_points, camera_matrix, distortion,
                    rvec, tvec, false, cv::SOLVEPNP_IPPE) ||
      !cv::checkRange(rvec) || !cv::checkRange(tvec) || tvec[2] <= 0.0) {
    return false;
  }

  // 从板的原点出发，沿 X、Y、Z 各画一段 3 cm 的轴。
  const std::vector<cv::Point3f> axis_points = {
      {0.0f, 0.0f, 0.0f},
      {0.03f, 0.0f, 0.0f},
      {0.0f, 0.03f, 0.0f},
      {0.0f, 0.0f, 0.03f}
  };
  std::vector<cv::Point2f> axis_pixels;
  cv::projectPoints(axis_points, rvec, tvec, camera_matrix, distortion,
                   axis_pixels);

  // BGR 顺序下分别是红、绿、蓝，对应 X、Y、Z。
  const cv::Scalar colors[] = {{0, 0, 255}, {0, 255, 0}, {255, 0, 0}};
  for (int axis = 0; axis < 3; ++axis) {
    cv::line(debug_image, axis_pixels[0], axis_pixels[axis + 1],
             colors[axis], 2, cv::LINE_AA);
  }

  // 把实物四点投回图像，算它们与检测点之间的均方根像素误差。
  std::vector<cv::Point2f> projected_points;
  cv::projectPoints(object_points, rvec, tvec, camera_matrix, distortion,
                   projected_points);
  const double error_px =
      cv::norm(image_points, projected_points, cv::NORM_L2) /
      std::sqrt(static_cast<double>(image_points.size()));

   pose = {rvec, tvec, error_px};
   return true;
  } 

int main(int argc, char** argv) {
  ros::init(argc, argv, "ft_image_input");
  ros::NodeHandle node;
  ros::NodeHandle private_node("~");
  std::string image_topic, camera_info_topic, debug_image_topic, detection_topic;
int queue_size = 0;

  if (!private_node.getParam("topics/image", image_topic) ||
      !private_node.getParam("topics/camera_info", camera_info_topic) ||
      !private_node.getParam("topics/debug_image", debug_image_topic) ||
      !private_node.getParam("topics/detection", detection_topic) ||
      !private_node.getParam("queue_size", queue_size) || queue_size < 1) 
      {ROS_FATAL("Missing topic parameters or invalid queue_size");
      return 1;
      }
  std::vector<int> lower_hsv;
  std::vector<int> upper_hsv;
  if (!private_node.getParam("blue_hsv/lower", lower_hsv) ||
    !private_node.getParam("blue_hsv/upper", upper_hsv) ||
    lower_hsv.size() != 3 || upper_hsv.size() != 3) {
  ROS_FATAL("Expected blue_hsv/lower and blue_hsv/upper with three integers each");
  return 1;}
  cv::Scalar blue_lower(lower_hsv[0], lower_hsv[1], lower_hsv[2]);
  cv::Scalar blue_upper(upper_hsv[0], upper_hsv[1], upper_hsv[2]);
  double min_contour_area = 0.0;
  if (!private_node.getParam("min_contour_area", min_contour_area)) {
  ROS_FATAL("Missing parameter: min_contour_area");
  return 1;
  }
  
  // 读取一个包含 H、S、V 的列表，把结果写进调用方传入的 bound。
  const auto read_hsv_bound =
    [&private_node](const std::string& name, cv::Scalar& bound) -> bool {
  std::vector<int> values;
  if (!private_node.getParam(name, values) || values.size() != 3) {
    ROS_FATAL_STREAM("Expected three HSV values for " << name);
    return false;
    }

  bound = cv::Scalar(values[0], values[1], values[2]);
  return true;
  };

  cv::Scalar red_low_lower, red_low_upper;
  cv::Scalar red_high_lower, red_high_upper;

  if (!read_hsv_bound("red_hsv/low/lower", red_low_lower) ||
    !read_hsv_bound("red_hsv/low/upper", red_low_upper) ||
    !read_hsv_bound("red_hsv/high/lower", red_high_lower) ||
    !read_hsv_bound("red_hsv/high/upper", red_high_upper)) {
    return 1;
  }

  image_transport::ImageTransport transport(node);

  const auto debug_pub = transport.advertise(debug_image_topic, queue_size);

  sensor_msgs::CameraInfoConstPtr latest_camera_info;
  const auto on_camera_info =
    [&latest_camera_info](const sensor_msgs::CameraInfoConstPtr& msg) {
      latest_camera_info = msg;
    };
    const ros::Subscriber camera_info_sub = node.subscribe<sensor_msgs::CameraInfo>(
    camera_info_topic, queue_size, on_camera_info);
  struct LightPairParams {
    double min_height_ratio;
    double max_y_offset_ratio;
    double min_x_gap_ratio;
    double max_x_gap_ratio;
    double max_angle_difference_deg;
  };

  LightPairParams pair_params{};
   if (!private_node.getParam("light_pair/min_height_ratio", pair_params.min_height_ratio) ||
    !private_node.getParam("light_pair/max_y_offset_ratio", pair_params.max_y_offset_ratio) ||
    !private_node.getParam("light_pair/min_x_gap_ratio", pair_params.min_x_gap_ratio) ||
    !private_node.getParam("light_pair/max_x_gap_ratio", pair_params.max_x_gap_ratio) ||
    !private_node.getParam("light_pair/max_angle_difference_deg",pair_params.max_angle_difference_deg)) {
      ROS_FATAL("Missing light_pair parameters");
      return 1;
      }

   double armor_size_threshold = 0.0;
   const bool has_armor_size_threshold =
   private_node.getParam("armor_size_threshold", armor_size_threshold);

   int mask_close_height = 0;
   if (!private_node.getParam("mask_close_height", mask_close_height) ||
     mask_close_height < 1 || mask_close_height % 2 == 0) {
     ROS_FATAL("mask_close_height must be a positive odd integer");
     return 1;
    }

    const cv::Mat close_kernel = cv::getStructuringElement(
    cv::MORPH_RECT, cv::Size(1, mask_close_height));

    std::vector<double> small_geometry;
    std::vector<double> large_geometry;
    private_node.getParam("armor_geometry/small", small_geometry);
    private_node.getParam("armor_geometry/large", large_geometry); 

    //创建发布器
    tf2_ros::TransformBroadcaster tf_broadcaster;

    const ros::Publisher detection_pub =
    node.advertise<ft_detector::ArmorDetections>(detection_topic, queue_size);

    //5动态调参
    dynamic_reconfigure::Server<ft_detector::DetectorConfig> config_server(private_node);

    ft_detector::DetectorConfig initial = ft_detector::DetectorConfig::__getDefault__();
    initial.blue_h_min = blue_lower[0];
    initial.blue_s_min = blue_lower[1];
    initial.blue_v_min = blue_lower[2];
    initial.blue_h_max = blue_upper[0];
    initial.blue_s_max = blue_upper[1];
    initial.blue_v_max = blue_upper[2];

    initial.red_low_h_min = red_low_lower[0];
    initial.red_low_s_min = red_low_lower[1];
    initial.red_low_v_min = red_low_lower[2];
    initial.red_low_h_max = red_low_upper[0];
    initial.red_low_s_max = red_low_upper[1];
    initial.red_low_v_max = red_low_upper[2];

    initial.red_high_h_min = red_high_lower[0];
    initial.red_high_s_min = red_high_lower[1];
    initial.red_high_v_min = red_high_lower[2];
    initial.red_high_h_max = red_high_upper[0];
    initial.red_high_s_max = red_high_upper[1];
    initial.red_high_v_max = red_high_upper[2];

    initial.min_contour_area = min_contour_area;
    initial.max_x_gap_ratio = pair_params.max_x_gap_ratio;
    initial.max_angle_difference_deg = pair_params.max_angle_difference_deg;
    config_server.updateConfig(initial);

    config_server.setCallback(
      [&](ft_detector::DetectorConfig& config, std::uint32_t) {
        blue_lower = cv::Scalar(config.blue_h_min, config.blue_s_min, config.blue_v_min);
        blue_upper = cv::Scalar(config.blue_h_max, config.blue_s_max, config.blue_v_max);
        red_low_lower = cv::Scalar(config.red_low_h_min, config.red_low_s_min,
                                config.red_low_v_min);
        red_low_upper = cv::Scalar(config.red_low_h_max, config.red_low_s_max,
                                config.red_low_v_max);
        red_high_lower = cv::Scalar(config.red_high_h_min, config.red_high_s_min,
                                 config.red_high_v_min);
        red_high_upper = cv::Scalar(config.red_high_h_max, config.red_high_s_max,
                                 config.red_high_v_max);
        min_contour_area = config.min_contour_area;
        pair_params.max_x_gap_ratio = config.max_x_gap_ratio;
        pair_params.max_angle_difference_deg = config.max_angle_difference_deg;
     });

    double min_contour_aspect_ratio = 0.0;
    double min_contour_fill_ratio = 0.0;
    if (!private_node.getParam("min_contour_aspect_ratio", min_contour_aspect_ratio) ||
        !private_node.getParam("min_contour_fill_ratio", min_contour_fill_ratio)) {
      ROS_FATAL("Missing contour shape parameters");
      return 1;
    }

  const auto on_image = [&debug_pub, &latest_camera_info, &blue_lower, &blue_upper, &min_contour_area,&pair_params, &red_low_lower, &red_low_upper, &red_high_lower, &red_high_upper, &armor_size_threshold, &has_armor_size_threshold, &close_kernel, &small_geometry, &large_geometry, &tf_broadcaster, &detection_pub, &min_contour_aspect_ratio, &min_contour_fill_ratio](const sensor_msgs::ImageConstPtr& msg) {
    try {
      const auto image = cv_bridge::toCvShare(msg, sensor_msgs::image_encodings::BGR8);
      ROS_INFO_STREAM_ONCE("OpenCV image: "
                           << image->image.cols << " x " << image->image.rows
                           << ", frame_id=" << msg->header.frame_id);
      if (latest_camera_info) {
      const sensor_msgs::CameraInfo& info = *latest_camera_info;
      ROS_INFO_STREAM_ONCE("CameraInfo: " << info.width << " x " << info.height
                           << ", fx=" << info.K[0] << ", fy=" << info.K[4]
                           << ", D count=" << info.D.size());
      }
      cv::Mat hsv;
      cv::cvtColor(image->image, hsv, cv::COLOR_BGR2HSV);  
      cv::Mat blue_mask;
      cv::inRange(hsv, blue_lower, blue_upper, blue_mask);

      cv::Mat red_low_mask, red_high_mask, red_mask;
      cv::inRange(hsv, red_low_lower, red_low_upper, red_low_mask);
      cv::inRange(hsv, red_high_lower, red_high_upper, red_high_mask);
      cv::bitwise_or(red_low_mask, red_high_mask, red_mask);

      cv::Mat debug_image = image->image.clone();
      //ID编号
      int detection_id = 0;

      // 每次收到一帧图像，就创建一份新的检测结果。
      ft_detector::ArmorDetections frame_detections;
      frame_detections.header = msg->header;

    const cv::Mat* const masks[] = {&blue_mask, &red_mask};
    for (int color_index = 0; color_index < 2; ++color_index) {
      const cv::Mat& mask = *masks[color_index];
      const char* color_prefix = color_index == 0 ? "B " : "R ";
      std::vector<std::vector<cv::Point>> contours;
      // 从黑白掩膜里找外边界，结果写入 contours。
      cv::Mat closed_mask;
      cv::morphologyEx(mask, closed_mask, cv::MORPH_CLOSE, close_kernel);
      cv::findContours(closed_mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
      // -1 表示画出所有轮廓，(0, 255, 0) 在 BGR 顺序里是绿色，2 是线宽。
      const int contour_count = static_cast<int>(contours.size());
      std::vector<cv::RotatedRect> light_candidates;
      for (int i = 0; i < contour_count; ++i) {
      const double area = cv::contourArea(contours[i]);
      if (area < min_contour_area) {
         continue;  // 这个轮廓太小，直接检查下一个。
        }
      const cv::RotatedRect box = cv::minAreaRect(contours[i]);
      const double long_side = std::max(box.size.width, box.size.height);
      const double short_side = std::min(box.size.width, box.size.height);
      if (short_side <= 0.0) {
         continue;
        }

      const double aspect_ratio = long_side / short_side;
      const double fill_ratio = area / (long_side * short_side);
      if (aspect_ratio < min_contour_aspect_ratio ||
          fill_ratio < min_contour_fill_ratio) {
          continue;
      }
      light_candidates.push_back(box);
      // 这里传 i，只画当前通过面积检查的这一条轮廓。
      cv::drawContours(debug_image, contours, i, cv::Scalar(0, 255, 0), 2);
      }
      // 取旋转矩形长边的方向。高比宽长时，长边方向要转 90°。
    const auto long_axis_angle = [](const cv::RotatedRect& box) {
    return box.angle + (box.size.height > box.size.width ? 90.0 : 0.0);
  };

    struct CandidatePair {
    std::size_t first;
    std::size_t second;
    double x_gap_ratio;
    double y_offset_ratio;
    };

  std::vector<CandidatePair> candidate_pairs;
  std::vector<int> pair_counts(light_candidates.size(), 0);

  for (std::size_t i = 0; i < light_candidates.size(); ++i) {
    for (std::size_t j = i + 1; j < light_candidates.size(); ++j) {
      const cv::RotatedRect& a = light_candidates[i];
      const cv::RotatedRect& b = light_candidates[j];

      const double length_a = std::max(a.size.width, a.size.height);
      const double length_b = std::max(b.size.width, b.size.height);
      const double average_length = (length_a + length_b) / 2.0;
      if (average_length <= 0.0) {
        continue;
      }

      const double height_ratio = std::min(length_a, length_b)
                              / std::max(length_a, length_b);
      const double y_offset_ratio = std::abs(a.center.y - b.center.y) / average_length;
      const double x_gap_ratio = std::abs(a.center.x - b.center.x) / average_length;

      // 灯条长轴转 180° 还是同一个方向。
      // remainder 把角度差折回到 -90° 到 90°，再取绝对值。
      const double angle_difference = std::abs(
          std::remainder(long_axis_angle(a) - long_axis_angle(b), 180.0));

      if (height_ratio < pair_params.min_height_ratio ||
          y_offset_ratio > pair_params.max_y_offset_ratio ||
          x_gap_ratio < pair_params.min_x_gap_ratio ||
          x_gap_ratio > pair_params.max_x_gap_ratio ||        
          angle_difference > pair_params.max_angle_difference_deg) {
        continue;
      }

      candidate_pairs.push_back({i, j, x_gap_ratio, y_offset_ratio});
      ++pair_counts[i];
      ++pair_counts[j];
    }
  }

  // 先收集完整帧的候选对，现在才知道哪根灯条有多个搭档。
  for (const auto& pair : candidate_pairs) {
    const std::size_t i = pair.first;
    const std::size_t j = pair.second;
    if (pair_counts[i] != 1 || pair_counts[j] != 1) {
      continue;
    }

    const cv::Rect pair_box = light_candidates[i].boundingRect() |
                            light_candidates[j].boundingRect();
    cv::rectangle(debug_image, pair_box, cv::Scalar(0, 255, 255), 2);
    // 用两根灯条中心的 x 判断左右。图像里 x 越小，位置越靠左。
    const bool first_is_left = light_candidates[i].center.x <
                           light_candidates[j].center.x;

    const auto left_endpoints =
       get_light_endpoints(light_candidates[first_is_left ? i : j]);
    const auto right_endpoints =
       get_light_endpoints(light_candidates[first_is_left ? j : i]);

    // 每根灯条的 first 是上端，second 是下端。 
    const std::vector<cv::Point2f> image_points = {
      left_endpoints.first,    // 0：左上
      right_endpoints.first,   // 1：右上
      right_endpoints.second,  // 2：右下
      left_endpoints.second    // 3：左下
    };

    for (std::size_t point_id = 0; point_id < image_points.size(); ++point_id) 
    {
    const cv::Point2f& point = image_points[point_id];
    const cv::Point pixel(cvRound(point.x), cvRound(point.y));

    cv::circle(debug_image, pixel, 3, cv::Scalar(255, 0, 255), cv::FILLED);
    cv::putText(debug_image, std::to_string(point_id), pixel + cv::Point(5, 8),
              cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(255, 0, 255), 1);
    }
    std::string label = cv::format("x=%.2f y=%.2f", pair.x_gap_ratio,pair.y_offset_ratio);
    if (has_armor_size_threshold) {
      label += pair.x_gap_ratio >= armor_size_threshold ? " LARGE" : " SMALL";
      }

      label.insert(0, color_prefix);
      label.insert(0, cv::format("ID=%d ", detection_id));
        
  if (latest_camera_info && has_armor_size_threshold) {
      const bool is_large = pair.x_gap_ratio >= armor_size_threshold;
      const auto& geometry = is_large ? large_geometry : small_geometry;

  if (geometry.size() == 2 && geometry[0] > 0.0 && geometry[1] > 0.0) {
     ArmorPose pose{};
     if (draw_armor_pose(image_points, geometry[0], geometry[1],
                    *latest_camera_info, debug_image, pose)) {
     label += cv::format(" z=%.2fm err=%.1fpx", pose.tvec[2], pose.error_px);

    // rvec → 3×3 旋转矩阵 → ROS 四元数。
    cv::Matx33d rotation_matrix;
    cv::Rodrigues(pose.rvec, rotation_matrix);

    const tf2::Matrix3x3 tf_rotation(
      rotation_matrix(0, 0), rotation_matrix(0, 1), rotation_matrix(0, 2),
      rotation_matrix(1, 0), rotation_matrix(1, 1), rotation_matrix(1, 2),
      rotation_matrix(2, 0), rotation_matrix(2, 1), rotation_matrix(2, 2));

    tf2::Quaternion rotation;
    tf_rotation.getRotation(rotation);
    rotation.normalize();

    geometry_msgs::TransformStamped transform;
    transform.header.stamp = msg->header.stamp;
    transform.header.frame_id = latest_camera_info->header.frame_id;
    transform.child_frame_id = "armor_" + std::to_string(detection_id);

    transform.transform.translation.x = pose.tvec[0];
    transform.transform.translation.y = pose.tvec[1];
    transform.transform.translation.z = pose.tvec[2];
    transform.transform.rotation.x = rotation.x();
    transform.transform.rotation.y = rotation.y();
    transform.transform.rotation.z = rotation.z();
    transform.transform.rotation.w = rotation.w();

    tf_broadcaster.sendTransform(transform);

    ft_detector::ArmorDetection detection;
    detection.id = detection_id;
    detection.is_red = (color_index == 1);  // 当前循环中 0 是蓝色，1 是红色。
    detection.is_large_armor = is_large;

    // TF 和检测消息共用同一份位置和四元数。
    detection.pose.position.x = transform.transform.translation.x;
    detection.pose.position.y = transform.transform.translation.y;
    detection.pose.position.z = transform.transform.translation.z;
    detection.pose.orientation = transform.transform.rotation;

    frame_detections.header.frame_id = transform.header.frame_id;
    frame_detections.detections.push_back(detection);
    } else {
      label += " PnP invalid";
    }
    }
      else {
        label += " PnP: geometry pending";
      }
    }
      cv::putText(debug_image, label,
                            cv::Point(std::max(0, pair_box.x), std::max(16, pair_box.y - 4)),
                            cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(0, 255, 255), 1);
      ++detection_id;
   }
  }
      const cv_bridge::CvImage output_image(msg->header, sensor_msgs::image_encodings::BGR8, debug_image);
      debug_pub.publish(output_image.toImageMsg());
      
      // 掩膜是单通道，先转成三通道，才能和两张彩色图拼在一起。
      // 黑色还是黑色，白色还是白色。
     /* cv::Mat mask_view;
      cv::cvtColor(red_mask, mask_view, cv::COLOR_GRAY2BGR);

      // 从左到右依次是原图、HSV 红色掩膜、带绿线和黄框的调试图。
      cv::Mat comparison_image;
      cv::hconcat(
        std::vector<cv::Mat>{image->image, mask_view, debug_image},
        comparison_image);

     const cv_bridge::CvImage output_image(
     msg->header, sensor_msgs::image_encodings::BGR8, comparison_image);
     debug_pub.publish(output_image.toImageMsg());
    */ 
    
      detection_pub.publish(frame_detections);
    }
     catch (const cv_bridge::Exception& error) {
      ROS_ERROR_STREAM_THROTTLE(2.0, error.what());
    }
  };

  const image_transport::Subscriber image_sub = transport.subscribe(
    node.resolveName(image_topic), queue_size, on_image, ros::VoidPtr(),
    image_transport::TransportHints("compressed"));

  ros::spin();
  return 0;
}