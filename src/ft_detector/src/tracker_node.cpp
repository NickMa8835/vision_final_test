#include <cmath>
#include <string>

#include <ft_detector/ArmorDetections.h>
#include <ft_detector/ArmorTrack.h>
#include <geometry_msgs/Point.h>
#include <ros/ros.h>
#include <tf2/LinearMath/Vector3.h>
#include <visualization_msgs/Marker.h>

// 把三维向量转成ROS 消息里的 Point。
geometry_msgs::Point to_point(const tf2::Vector3& value) {
  geometry_msgs::Point point;
  point.x = value.x();
  point.y = value.y();
  point.z = value.z();
  return point;
}

struct TrackState {
  bool active = false;
  int id = 0;
  tf2::Vector3 position{0.0, 0.0, 0.0};
  tf2::Vector3 velocity{0.0, 0.0, 0.0};
  ros::Time last_update;
  ros::Time last_observation;
  std::string frame_id;
};

int main(int argc, char** argv) {
  ros::init(argc, argv, "ft_tracker");
  ros::NodeHandle node;
  ros::NodeHandle private_node("~");

  // 从读话题、队列和滤波参数。
  std::string detection_topic, track_topic, marker_topic;
  int queue_size = 0;
  double alpha = 0.0, beta = 0.0, association_distance_m = 0.0;
  double lost_timeout_s = 0.0, prediction_time_s = 0.0;

  if (!private_node.getParam("detection_topic", detection_topic) ||
      !private_node.getParam("track_topic", track_topic) ||
      !private_node.getParam("marker_topic", marker_topic) ||
      !private_node.getParam("queue_size", queue_size) ||
      !private_node.getParam("alpha", alpha) ||
      !private_node.getParam("beta", beta) ||
      !private_node.getParam("association_distance_m", association_distance_m) ||
      !private_node.getParam("lost_timeout_s", lost_timeout_s) ||
      !private_node.getParam("prediction_time_s", prediction_time_s) ||
      queue_size < 1 || alpha < 0.0 || alpha > 1.0 || beta < 0.0 ||
      association_distance_m <= 0.0 || lost_timeout_s <= 0.0 ||
      prediction_time_s < 0.0) {
    ROS_FATAL("Missing or invalid tracker parameters");
    return 1;
  }

  const auto track_pub =
      node.advertise<ft_detector::ArmorTrack>(track_topic, queue_size);
  const auto marker_pub =
      node.advertise<visualization_msgs::Marker>(marker_topic, queue_size);

  TrackState state;
  int next_track_id = 0;

  const auto on_detections = [&](const ft_detector::ArmorDetections::ConstPtr& msg) {
    const ros::Time stamp = msg->header.stamp;

    visualization_msgs::Marker marker;
    marker.header = msg->header;
    marker.ns = "track_prediction";
    marker.id = 0;  // 控制RViz用同一个标记位置来画预测点。

    // 结束旧轨迹条件
    if (state.active &&
        (stamp < state.last_update ||
         msg->header.frame_id != state.frame_id ||
         (stamp - state.last_observation).toSec() > lost_timeout_s)) {
      state.active = false;
      marker.action = visualization_msgs::Marker::DELETE;
      marker_pub.publish(marker);
    }

    // 同一时间戳到两次时只处理一次，避免后面除以零。
    if (state.active && stamp == state.last_update) {
      return;
    }

    const double dt = state.active ? (stamp - state.last_update).toSec() : 0.0;
    const tf2::Vector3 predicted = state.position + state.velocity * dt;

    bool matched = false;
    tf2::Vector3 measurement{0.0, 0.0, 0.0};
    double best_distance_sq = association_distance_m * association_distance_m;

    for (const auto& detection : msg->detections) {
      const auto& point = detection.pose.position;
      if (!std::isfinite(point.x) || !std::isfinite(point.y) ||
          !std::isfinite(point.z)) {
        continue;
      }

      const tf2::Vector3 observed(point.x, point.y, point.z);

      // 建轨时取第一个有效观测。已有轨迹时，找门限内离预测点最近的。
      if (!state.active) {
        measurement = observed;
        matched = true;
        break;
      }

      const double distance_sq = (observed - predicted).length2();
      if (distance_sq <= best_distance_sq) {
        best_distance_sq = distance_sq;
        measurement = observed;
        matched = true;
      }
    }

    if (!state.active) {
      if (!matched) {
        return;
      }

      state.active = true;
      state.id = next_track_id++;
      state.position = measurement;
      state.velocity = tf2::Vector3(0.0, 0.0, 0.0);
      state.frame_id = msg->header.frame_id;
    } else {
      state.position = predicted;
      if (matched) {
        // residual：实际测量位置减去预测位置。
        const tf2::Vector3 residual = measurement - predicted;
        state.position += residual * alpha;
        state.velocity += residual * (beta / dt);
      }
    }

    state.last_update = stamp;
    if (matched) {
      state.last_observation = stamp;
    }

    ft_detector::ArmorTrack track;
    track.header = msg->header;
    track.id = state.id;
    track.tracking = matched;
    track.position = to_point(state.position);
    track.velocity.x = state.velocity.x();
    track.velocity.y = state.velocity.y();
    track.velocity.z = state.velocity.z();
    track.position_predict = to_point(
        state.position + state.velocity * prediction_time_s);
    track_pub.publish(track);

    marker.type = visualization_msgs::Marker::SPHERE;
    marker.action = visualization_msgs::Marker::ADD;
    marker.pose.position = track.position_predict;
    marker.pose.orientation.w = 1.0;
    marker.scale.x = marker.scale.y = marker.scale.z = 0.05;
    marker.color.g = 1.0;
    marker.color.b = 1.0;
    marker.color.a = 1.0;
    marker_pub.publish(marker);
  };

  const auto detection_sub = node.subscribe<ft_detector::ArmorDetections>(
      detection_topic, queue_size, on_detections);
  ros::spin();
  return 0;
}