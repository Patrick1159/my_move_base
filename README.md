# ROS `move_base` Navigation Demo

This package provides a demonstration of the ROS `move_base` navigation stack. It is configured to show how to:

1.  Load and switch between static maps.
2.  Incorporate sensor data (specifically, a `PointCloud2` topic) into the costmap for dynamic obstacle avoidance.

This is designed to be a starting point for building a navigation system, allowing you to integrate your own maps and obstacle detection modules.

## Package Structure

```
my_move_base/
├── CMakeLists.txt
├── package.xml
├── README.md
├── launch/
│   ├── move_base.launch    # Main launch file for the navigation stack
│   └── map_server.launch   # Launch file for the map server
├── maps/
│   ├── my_map.yaml         # Map metadata file
│   └── my_map.pgm          # Map image file (replace with your own)
├── config/
│   ├── costmap_common_params.yaml    # Shared costmap parameters
│   ├── local_costmap_params.yaml     # Local costmap specific parameters
│   ├── global_costmap_params.yaml    # Global costmap specific parameters
│   └── base_local_planner_params.yaml # Parameters for the local planner
└── scripts/
    └── pointcloud_publisher.py # Python script to simulate an obstacle point cloud
```
## 0. Clone
```bash
mkdir -p catkin_ws/src/
cd catkin_ws/src/
git clone https://github.com/Patrick1159/my_move_base.git
```

## 1. How to Change the Static Map

The static map is served by the `map_server` node. You can easily switch maps by changing the map files and updating the launch configuration.

### 1.1. Create Your Map

-   **Map File**: A `.pgm` image file representing your environment.
-   **Metadata File**: A `.yaml` file containing the map's resolution, origin, and other properties.

Place your map files (e.g., `my_office.pgm` and `my_office.yaml`) into the `maps/` directory.

An example `my_map.yaml` looks like this:

```yaml
image: my_map.pgm
resolution: 0.05
origin: [-10.0, -10.0, 0.0]
negate: 0
occupied_thresh: 0.65
free_thresh: 0.196
```

### 1.2. Update the Launch File

The `launch/map_server.launch` file specifies which map to load. You can change the `map_file` argument to point to your new map's `.yaml` file.

```xml
<launch>
  <!-- Change the default value to your map file -->
  <arg name="map_file" default="$(find my_move_base)/maps/my_map.yaml"/>

  <!-- The map_server node loads the map specified by map_file -->
  <node name="map_server" pkg="map_server" type="map_server" args="$(arg map_file)" />
</launch>
```

Alternatively, you can specify the map file when you launch the demo without editing the file:
`roslaunch my_move_base move_base.launch map_file:=/path/to/your/map.yaml`

## 2. How to Convert PointCloud to Costmap Obstacles

The `move_base` stack uses costmaps to represent the environment for navigation. We can configure the costmap to use a `PointCloud2` topic as a source for obstacle information.

### 2.1. Costmap Configuration

The parameters for the costmaps are located in the `config/` directory. The key file for this setup is `costmap_common_params.yaml`.

In `config/costmap_common_params.yaml`, we define an `obstacle_layer` that subscribes to a `PointCloud2` topic:

```yaml
obstacle_layer:
  observation_sources: pointcloud_source

  pointcloud_source:
    sensor_frame: base_link
    data_type: PointCloud2
    topic: /my_pointcloud # Your point cloud topic
    marking: true
    clearing: true
```

-   **`topic: /my_pointcloud`**: This is the topic the costmap will listen to. Your obstacle detection module should publish `PointCloud2` messages to this topic.
-   **`data_type: PointCloud2`**: Specifies the message type.
-   **`marking: true`**: Allows the costmap to add new obstacles based on the point cloud data.
-   **`clearing: true`**: Allows the costmap to remove obstacles when they are no longer detected.

### 2.2. Publishing Obstacle Data

The `scripts/pointcloud_publisher.py` script provides an example of how to publish a `PointCloud2` message. It publishes a small cluster of points in front of the robot to simulate a detected obstacle.

You should replace this script with your own obstacle detection module that publishes to the `/my_pointcloud` topic.

## 3. How to Run the Demo

### 3.1. Build the Workspace

From the root of your Catkin workspace (`catkin_ws`), run:

```bash
catkin_make
```

### 3.2. Source the Environment

In every new terminal you open, source the setup file:

```bash
source devel/setup.bash
```

### 3.3. Launch the Navigation Stack

This will start `move_base`, the `map_server`, and load all the navigation parameters.

```bash
roslaunch my_move_base move_base.launch
```

### 3.4. Run the PointCloud Publisher

In a separate terminal, run the simulation script for obstacle detection:

```bash
rosrun my_move_base pointcloud_publisher.py
```

## 4. Visualization in Rviz

You can use Rviz to visualize the navigation stack and interact with it.

1.  Launch Rviz: `rviz`
2.  Add the following displays:
    -   **Map**: Topic `/map`
    -   **PointCloud2**: Topic `/my_pointcloud`
    -   **Costmap**:
        -   Global Costmap: Topic `/move_base/global_costmap/costmap`
        -   Local Costmap: Topic `/move_base/local_costmap/costmap`
    -   **Path**:
        -   Global Plan: Topic `/move_base/TrajectoryPlannerROS/global_plan`
    -   **RobotModel**: To display your robot's model (if you have one).

3.  Use the **"2D Nav Goal"** tool in the Rviz toolbar to set a navigation goal for the robot. `move_base` will then plan a path and start moving the robot.

## 5. Integrating gmapping
You can save the static constructed map through `gmapping` package.

### 5.1 Instacll packages
```bash
sudo apt-get install ros-noetic-gmapping
sudo apt-get install ros-noetic-pointcloud-to-laserscan
```

### 5.2 Mapping
`roslaunch my_move_base gmapping.launch`

Control the robot manually to map.

### 5.3 Save map
```bash
# after -f: path and file name
rosrun map_server map_saver -f ~/catkin_ws/src/my_move_base/maps/corridor_map
```

### 5.4 Use map
Replace `map_file` parameter in `map_server.launch`.

## 6. Integrating OctoMap
You can use `octomap_server` to build a 3D occupancy grid map from point cloud data.

### 6.1 Install packages
```bash
sudo apt-get install ros-noetic-octomap-ros
sudo apt-get install ros-noetic-octomap-server
```

### 6.2 Mapping
```bash
roslaunch my_move_base octo_map.launch
```
This will launch the octomap server and Rviz for visualization.

### 6.3 Saving mapping
```bash
# after -f: path and file name
rosrun map_server map_saver -f ~/catkin_ws/src/my_move_base/maps/corridor_map
```