#include "control/planner/base_planner.h"

#include <cmath>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace control::planner
{

/**
 * @brief Constructs the base planner node and initializes its configuration.
 * The idea of the planner node is to send a list of ORDERED waypoints to the controller.
//  * the controller is to decide which robot gets what points
 *
 * @param options ROS 2 node options used to initialize the node.
 *
 * @throws std::invalid_argument if planner parameters are invalid.
 */
BasePlanner::BasePlanner(const rclcpp::NodeOptions & options)
: rclcpp::Node("base_planner", options)
{
  // Load two-dimensional waypoints and the frame used for the output path.
  const auto coordinates = declare_parameter<std::vector<double>>(
    "waypoints", std::vector<double>{});
  frame_id_ = declare_parameter<std::string>("frame_id", "map");

  // Validate parameter structure and values before constructing waypoint poses.
  if (frame_id_.empty()) {
    throw std::invalid_argument("The planner frame_id parameter must not be empty");
  }
  if (coordinates.size() % 2U != 0U) {
    throw std::invalid_argument("The planner waypoints parameter must contain x/y pairs");
  }

  std::vector<geometry_msgs::msg::Point> waypoints;
  waypoints.reserve(coordinates.size() / 2);
  for (std::size_t index = 0; index < coordinates.size(); index += 2U) {
    if (!std::isfinite(coordinates[index]) || !std::isfinite(coordinates[index + 1])) {
      throw std::invalid_argument("Planner waypoint coordinates must be finite");
    }

    geometry_msgs::msg::Point point;
    point.x = coordinates[index];
    point.y = coordinates[index + 1];
    waypoints.push_back(point);
  }

  // Retain the most recent path for later subscribers.

  // DEV NEEDED CHANGE TO ACTION RATHER THAN TOPIC node.
  const auto qos = rclcpp::QoS(rclcpp::KeepLast(1)).transient_local();
  path_publisher_ = create_publisher<nav_msgs::msg::Path>("/planner/waypoints", qos);

  if (waypoints.empty()) {
    RCLCPP_WARN(get_logger(), "No waypoints configured; no path will be published");
    return;
  }

  publish_waypoints(waypoints);
}

/**
 * @brief Publishes waypoint points as stamped poses in a ROS 2 path.
 *
 * @param waypoints Points to convert into ordered PoseStamped path poses.
 *
 * @throws std::invalid_argument if any waypoint coordinate is non-finite.
 */
void BasePlanner::publish_waypoints(
  const std::vector<geometry_msgs::msg::Point> & waypoints)
{
  nav_msgs::msg::Path path;
  path.header.frame_id = frame_id_;
  path.header.stamp = now();
  path.poses.reserve(waypoints.size());

  for (const auto & point : waypoints) {
    if (!std::isfinite(point.x) || !std::isfinite(point.y)) {
      throw std::invalid_argument("Planner waypoint coordinates must be finite");
    }

    geometry_msgs::msg::PoseStamped pose;
    pose.header = path.header;
    pose.pose.position = point;
    pose.pose.orientation.w = 1.0;
    path.poses.push_back(std::move(pose));
  }

  path_publisher_->publish(path);
  RCLCPP_INFO(get_logger(), "Published a path with %zu waypoints", path.poses.size());
}

}  // namespace control::planner
