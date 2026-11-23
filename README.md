# Control

This is the Control repository for the Orchard Robotics project.

The main branch for this repository is `main`.
we will have other branches for code updates and feature updates.
other work is done on other repos's

## Base planner

`base_planner_node` publishes a configured 2D waypoint list as a `nav_msgs/Path`
on `/planner/waypoints`. Provide `waypoints` as a flat list of x/y pairs and
optionally set `frame_id` (default: `map`):

```sh
ros2 run control base_planner_node --ros-args -p 'waypoints:=[1.0, 2.0, 3.0, 4.0]'
```

The Husky controller subscribes to this path and uses its first waypoint as its
current target.
