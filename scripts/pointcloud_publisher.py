#!/usr/bin/env python
# -*- coding: utf-8 -*-

import rospy
from sensor_msgs.msg import PointCloud2
import sensor_msgs.point_cloud2 as pc2
from std_msgs.msg import Header
import math

def pointcloud_publisher():
    """
    This node publishes a sample PointCloud2 message to simulate an obstacle.
    The point cloud is a small square of points in front of the robot.
    """
    # Initialize the ROS node
    rospy.init_node('pointcloud_publisher', anonymous=True)

    # Create a publisher for the PointCloud2 topic
    # The topic name '/my_pointcloud' should match the one in costmap_common_params.yaml
    pub = rospy.Publisher('/my_pointcloud', PointCloud2, queue_size=10)

    # Set the publishing rate (e.g., 1 Hz)
    rate = rospy.Rate(1)

    while not rospy.is_shutdown():
        # Create a list of points for the point cloud
        # This example creates a small 3x3 square of points
        points = []
        for i in range(3):
            for j in range(3):
                # Points are 1 meter in front of the robot (x=1.0)
                # and spread out in the y-z plane.
                x = 1.0
                y = -0.1 + i * 0.1
                z = -0.1 + j * 0.1
                points.append([x, y, z])

        # Create the PointCloud2 message
        # The header specifies the frame and timestamp
        header = Header()
        header.stamp = rospy.Time.now()
        # The frame_id should match the sensor_frame in costmap_common_params.yaml
        header.frame_id = 'base_link'

        # Create the PointCloud2 message from the list of points
        pointcloud_msg = pc2.create_cloud_xyz32(header, points)

        # Publish the message
        rospy.loginfo("Publishing sample pointcloud...")
        pub.publish(pointcloud_msg)

        # Wait for the next cycle
        rate.sleep()

if __name__ == '__main__':
    try:
        pointcloud_publisher()
    except rospy.ROSInterruptException:
        pass
