#ifndef CONTROL_PLANNER_BASE_PLANNER_H
#define CONTROL_PLANNER_BASE_PLANNER_H

#include <memory>
#include <string>
#include <vector>

#include "geometry_msgs/msg/point.hpp"
#include "nav_msgs/msg/path.hpp"
#include "rclcpp/rclcpp.hpp"

namespace control::planner
{

class BasePlanner : public rclcpp::Node
{
public:
  BasePlanner();

  void publish_waypoints(const std::vector<geometry_msgs::msg::Point> & waypoints);

private:
  rclcpp::Publisher<nav_msgs::msg::Path>::SharedPtr path_publisher_;
  std::string frame_id_;
};

}  // namespace control::planner

#endif  // CONTROL_PLANNER_BASE_PLANNER_H
