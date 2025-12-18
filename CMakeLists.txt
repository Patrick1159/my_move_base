cmake_minimum_required(VERSION 2.8.3)
project(my_move_base)

find_package(catkin REQUIRED COMPONENTS
  roscpp
  sensor_msgs
  nav_msgs
  tf2
  tf2_ros
  pcl_ros
)

catkin_package(
#  INCLUDE_DIRS include
#  LIBRARIES my_move_base
#  CATKIN_DEPENDS roscpp rospy sensor_msgs move_base
#  DEPENDS system_lib
)

include_directories(
  ${catkin_INCLUDE_DIRS}
)

install(DIRECTORY launch maps config scripts
  DESTINATION ${CATKIN_PACKAGE_SHARE_DESTINATION}
)

# pointcloud to occupancy
add_executable(cloud_to_occupancy src/cloud_to_occupancy.cpp)
target_link_libraries(cloud_to_occupancy ${catkin_LIBRARIES})
