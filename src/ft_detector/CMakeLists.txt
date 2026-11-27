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
)

find_package(OpenCV 4 REQUIRED COMPONENTS core imgproc calib3d)
catkin_package()

add_executable(ft_image_input src/image_input.cpp)
target_include_directories(ft_image_input PRIVATE ${catkin_INCLUDE_DIRS} ${OpenCV_INCLUDE_DIRS})
target_link_libraries(ft_image_input ${catkin_LIBRARIES} ${OpenCV_LIBRARIES})
