#ifndef CONTROL_PLANNER_BASE_PLANNER_H
#define CONTROL_PLANNER_BASE_PLANNER_H

/**
 * @file base_planner.h
 * @brief Declares the base waypoint planner ROS 2 node.
 *
 * @details The BasePlanner node loads a frame identifier and waypoint
 * coordinates from ROS parameters, validates them, and publishes a
 * nav_msgs::msg::Path on /planner/waypoints.
 *
 * @author Adesh Grewal
 * @version 1.01
 * @date 27-11-2026
 * @bug none reported as of 27-11-2026
 */

#include <memory>
#include <string>
#include <vector>

#include "geometry_msgs/msg/point.hpp"
#include "nav_msgs/msg/path.hpp"
#include "rclcpp/rclcpp.hpp"

namespace control::planner
{

/**
 * @brief Publishes configured two-dimensional waypoints as a ROS 2 path.
 *
 * @details During construction, the node declares the frame_id and waypoints
 * parameters, validates the waypoint coordinates, creates the transient-local
 * /planner/waypoints publisher, and publishes the configured waypoints.
 */
class BasePlanner : public rclcpp::Node
{
public:
  /**
   * @brief Constructs a planner node and publishes its configured waypoints.
   *
   * @param options ROS 2 node options used to initialize this node.
   *
   * @details The frame_id parameter is read as a string and the waypoints
   * parameter is read as a list of alternating x and y coordinates.
   *
   * @throws std::invalid_argument if frame_id is empty, waypoints do not
   * contain complete x/y pairs, or either waypoint coordinate is non-finite.
   */
  explicit BasePlanner(const rclcpp::NodeOptions & options = rclcpp::NodeOptions());

  /**
   * @brief Constructs and publishes a path from a list of waypoint points.
   *
   * @param waypoints Points whose x and y values define the path poses.
   *
   * @throws std::invalid_argument if a waypoint contains a non-finite
   * x or y coordinate.
   */
  void publish_waypoints(const std::vector<geometry_msgs::msg::Point> & waypoints);

private:
  /// @brief Transient-local publisher for nav_msgs::msg::Path messages.
  rclcpp::Publisher<nav_msgs::msg::Path>::SharedPtr path_publisher_;

  /// @brief Reference frame assigned to the published path and its poses.
  std::string frame_id_;
};

}  // namespace control::planner

#endif  // CONTROL_PLANNER_BASE_PLANNER_H
