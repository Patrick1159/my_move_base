cmake_minimum_required(VERSION 2.8.3)
project(my_move_base)

find_package(catkin REQUIRED COMPONENTS
  roscpp
  rospy
  sensor_msgs
  move_base
)

catkin_package(
#  INCLUDE_DIRS include
#  LIBRARIES my_move_base
#  CATKIN_DEPENDS roscpp rospy sensor_msgs move_base
#  DEPENDS system_lib
)

install(DIRECTORY launch maps config scripts
  DESTINATION ${CATKIN_PACKAGE_SHARE_DESTINATION}
)
