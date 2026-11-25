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

int main(int argc, char** argv) {
  ros::init(argc, argv, "ft_image_input");
  ros::NodeHandle node;
  ros::NodeHandle private_node("~");
  std::vector<int> lower_hsv;
  std::vector<int> upper_hsv;
  if (!private_node.getParam("blue_hsv/lower", lower_hsv) ||
    !private_node.getParam("blue_hsv/upper", upper_hsv) ||
    lower_hsv.size() != 3 || upper_hsv.size() != 3) {
  ROS_FATAL("Expected blue_hsv/lower and blue_hsv/upper with three integers each");
  return 1;}
  const cv::Scalar blue_lower(lower_hsv[0], lower_hsv[1], lower_hsv[2]);
  const cv::Scalar blue_upper(upper_hsv[0], upper_hsv[1], upper_hsv[2]);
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

  const auto debug_pub = transport.advertise("/ft/debug/image", 1);

  sensor_msgs::CameraInfoConstPtr latest_camera_info;
  const auto on_camera_info =
    [&latest_camera_info](const sensor_msgs::CameraInfoConstPtr& msg) {
      latest_camera_info = msg;
    };
    const ros::Subscriber camera_info_sub = node.subscribe<sensor_msgs::CameraInfo>(
    "camera_info_in", 1, on_camera_info);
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

  const auto on_image = [&debug_pub, &latest_camera_info, &blue_lower, &blue_upper, &min_contour_area,&pair_params, &red_low_lower, &red_low_upper, &red_high_lower, &red_high_upper, &armor_size_threshold, &has_armor_size_threshold, &close_kernel](const sensor_msgs::ImageConstPtr& msg) {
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
    std::string label = cv::format("x=%.2f y=%.2f", pair.x_gap_ratio,pair.y_offset_ratio);
    if (has_armor_size_threshold) {
      label += pair.x_gap_ratio >= armor_size_threshold ? " LARGE" : " SMALL";
      }

      label.insert(0, color_prefix);
      label.insert(0, cv::format("ID=%d ", detection_id));
        ++detection_id;
      cv::putText(debug_image, label,
                            cv::Point(std::max(0, pair_box.x), std::max(16, pair_box.y - 4)),
                            cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(0, 255, 255), 1);
   }
  }
      const cv_bridge::CvImage output_image(msg->header, sensor_msgs::image_encodings::BGR8, debug_image);
      debug_pub.publish(output_image.toImageMsg());
    }
     catch (const cv_bridge::Exception& error) {
      ROS_ERROR_STREAM_THROTTLE(2.0, error.what());
    }
  };

  const image_transport::Subscriber image_sub = transport.subscribe(
    node.resolveName("image_in"), 1, on_image, ros::VoidPtr(),
    image_transport::TransportHints("compressed"));

  ros::spin();
  return 0;
}