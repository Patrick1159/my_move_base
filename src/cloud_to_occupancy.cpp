#include <ros/ros.h>
#include <sensor_msgs/PointCloud2.h>
#include <nav_msgs/OccupancyGrid.h>

#include <pcl_ros/point_cloud.h>
#include <pcl_ros/transforms.h>
#include <pcl/point_types.h>
#include <pcl_conversions/pcl_conversions.h>

#include <tf2_ros/transform_listener.h>
#include <tf2_ros/buffer.h>
#include <geometry_msgs/TransformStamped.h>
#include <cmath>

class CloudToOccupancy
{
public:
    CloudToOccupancy()
        : tf_listener_(tf_buffer_)
    {
        ros::NodeHandle pnh("~");

        pnh.param("resolution", resolution_, 0.05);
        pnh.param("width", width_, 400);
        pnh.param("height", height_, 400);
        pnh.param("origin_x", origin_x_, -10.0);
        pnh.param("origin_y", origin_y_, -10.0);
        pnh.param("z_min", z_min_, 0.1);
        pnh.param("z_max", z_max_, 1.5);
        pnh.param("map_frame", map_frame_, std::string("map"));
        pnh.param("pointcloud_topic", pointcloud_topic_, std::string("/camera/depth/color/points"));

        map_pub_ = nh_.advertise<nav_msgs::OccupancyGrid>("/map", 1, true);
        cloud_sub_ = nh_.subscribe(
            pointcloud_topic_, 1,
            &CloudToOccupancy::cloudCallback, this);

        initMap();
        ROS_INFO("CloudToOccupancy initialized, subscribing to ptcloud topic: %s", pointcloud_topic_.c_str());
    }

private:
    ros::NodeHandle nh_;
    ros::Subscriber cloud_sub_;
    ros::Publisher map_pub_;

    tf2_ros::Buffer tf_buffer_;
    tf2_ros::TransformListener tf_listener_;

    nav_msgs::OccupancyGrid map_;

    double resolution_;
    int width_, height_;
    double origin_x_, origin_y_;
    double z_min_, z_max_;
    std::string map_frame_;
    std::string pointcloud_topic_;

    // Log-odds parameters
    std::vector<float> map_log_odds_;
    float l_hit_, l_miss_, l_min_, l_max_;
    float prob_hit_, prob_miss_, thres_min_, thres_max_;

    bool isValid(int x, int y)
    {
        return x >= 0 && x < width_ && y >= 0 && y < height_;
    }

    void initMap()
    {
        map_.header.frame_id = map_frame_;
        map_.info.resolution = resolution_;
        map_.info.width = width_;
        map_.info.height = height_;
        map_.info.origin.position.x = origin_x_;
        map_.info.origin.position.y = origin_y_;
        map_.info.origin.position.z = 0.0;
        map_.info.origin.orientation.w = 1.0;

        map_.data.assign(width_ * height_, -1);  // unknown
        map_log_odds_.assign(width_ * height_, 0.0);

        // Initialize log-odds parameters
        prob_hit_ = 0.7;
        prob_miss_ = 0.4;
        thres_min_ = -2.0;
        thres_max_ = 3.5;

        l_hit_ = std::log(prob_hit_ / (1.0 - prob_hit_));
        l_miss_ = std::log(prob_miss_ / (1.0 - prob_miss_));
        l_min_ = thres_min_;
        l_max_ = thres_max_;
    }

    void cloudCallback(const sensor_msgs::PointCloud2ConstPtr& msg)
    {
        sensor_msgs::PointCloud2 cloud_tf;
        geometry_msgs::TransformStamped transform;

        try
        {
            pcl_ros::transformPointCloud(
                map_frame_, *msg, cloud_tf, tf_buffer_);
            
            transform = tf_buffer_.lookupTransform(map_frame_, msg->header.frame_id, msg->header.stamp, ros::Duration(0.1));
        }
        catch (tf2::TransformException& ex)
        {
            ROS_WARN_THROTTLE(1.0, "TF failed: %s", ex.what());
            return;
        }

        double sensor_x = transform.transform.translation.x;
        double sensor_y = transform.transform.translation.y;
        int sensor_ix = static_cast<int>((sensor_x - origin_x_) / resolution_);
        int sensor_iy = static_cast<int>((sensor_y - origin_y_) / resolution_);

        pcl::PointCloud<pcl::PointXYZRGB> cloud;
        pcl::fromROSMsg(cloud_tf, cloud);

        // Local grid for this scan: 0=unknown, 1=free, 2=occupied
        std::vector<uint8_t> scan_grid(width_ * height_, 0);

        // 1. Mark Hits
        for (const auto& p : cloud.points)
        {
            if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z))
                continue;

            int ix = static_cast<int>((p.x - origin_x_) / resolution_);
            int iy = static_cast<int>((p.y - origin_y_) / resolution_);

            if (isValid(ix, iy))
            {
                if (p.z >= z_min_ && p.z <= z_max_)
                {
                    scan_grid[iy * width_ + ix] = 2; // Occupied
                }
            }
        }

        // 2. Raycast for Free space
        for (const auto& p : cloud.points)
        {
            if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z))
                continue;

            int ix = static_cast<int>((p.x - origin_x_) / resolution_);
            int iy = static_cast<int>((p.y - origin_y_) / resolution_);
            
            // Raycast from sensor to point
            int x0 = sensor_ix;
            int y0 = sensor_iy;
            int x1 = ix;
            int y1 = iy;

            int dx = std::abs(x1 - x0);
            int dy = std::abs(y1 - y0);
            int sx = x0 < x1 ? 1 : -1;
            int sy = y0 < y1 ? 1 : -1;
            int err = dx - dy;

            while (true)
            {
                if (x0 == x1 && y0 == y1) break; // Don't overwrite endpoint

                if (isValid(x0, y0))
                {
                    int idx = y0 * width_ + x0;
                    if (scan_grid[idx] != 2) // Don't clear occupied cells
                    {
                        scan_grid[idx] = 1; // Free
                    }
                }

                int e2 = 2 * err;
                if (e2 > -dy)
                {
                    err -= dy;
                    x0 += sx;
                }
                if (e2 < dx)
                {
                    err += dx;
                    y0 += sy;
                }
            }
        }

        // 3. Update Global Map
        for (int i = 0; i < width_ * height_; ++i)
        {
            if (scan_grid[i] == 2) // Hit
                map_log_odds_[i] += l_hit_;
            else if (scan_grid[i] == 1) // Free
                map_log_odds_[i] += l_miss_;
            
            // Clamp
            if (map_log_odds_[i] > l_max_) map_log_odds_[i] = l_max_;
            if (map_log_odds_[i] < l_min_) map_log_odds_[i] = l_min_;

            // Convert to OccupancyGrid
            if (map_log_odds_[i] > 0.0)
                map_.data[i] = 100;
            else if (map_log_odds_[i] < 0.0)
                map_.data[i] = 0;
            else
                map_.data[i] = -1;
        }

        map_.header.stamp = ros::Time::now();
        map_pub_.publish(map_);
    }
};

int main(int argc, char** argv)
{
    ros::init(argc, argv, "cloud_to_occupancy");
    CloudToOccupancy node;
    ros::spin();
    return 0;
}

