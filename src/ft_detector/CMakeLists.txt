cmake_minimum_required(VERSION 3.0.2)
project(ft_detector)

find_package(catkin REQUIRED COMPONENTS
  roscpp
  sensor_msgs
  image_transport
  cv_bridge
  geometry_msgs
  tf2
  tf2_ros
  std_msgs
  message_generation
  dynamic_reconfigure
  visualization_msgs
)

find_package(OpenCV 4 REQUIRED COMPONENTS core imgproc calib3d)
add_message_files(FILES
  ArmorDetection.msg
  ArmorDetections.msg
  ArmorTrack.msg
  )

generate_messages(DEPENDENCIES
  std_msgs
  geometry_msgs
  )
  
generate_dynamic_reconfigure_options(cfg/Detector.cfg)

catkin_package(CATKIN_DEPENDS
  message_runtime
  std_msgs
  geometry_msgs
  )

add_executable(ft_image_input src/image_input.cpp)
add_dependencies(ft_image_input
  ${${PROJECT_NAME}_EXPORTED_TARGETS}
  ${catkin_EXPORTED_TARGETS}
)
target_include_directories(ft_image_input PRIVATE ${catkin_INCLUDE_DIRS} ${OpenCV_INCLUDE_DIRS})
target_link_libraries(ft_image_input ${catkin_LIBRARIES} ${OpenCV_LIBRARIES})

add_executable(ft_tracker src/tracker_node.cpp)
add_dependencies(ft_tracker
  ${${PROJECT_NAME}_EXPORTED_TARGETS}
  ${catkin_EXPORTED_TARGETS}
)
target_include_directories(ft_tracker PRIVATE ${catkin_INCLUDE_DIRS})
target_link_libraries(ft_tracker ${catkin_LIBRARIES})
