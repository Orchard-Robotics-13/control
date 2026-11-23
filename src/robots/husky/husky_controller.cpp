#include "control/robots/husky/husky_controller.hpp"

#include <algorithm>
#include <cmath>

namespace control::husky
{
  HuskyController::HuskyController()
  {
    // velocity pub
    pubCmdVel_ = this->create_publisher<geometry_msgs::msg::TwistStamped>("/a300_00000/cmd_vel", 3);

    // odo sub
    odo_sub_ = this->create_subscription<nav_msgs::msg::Odometry>(
        "a300_00000/platform/odom", 10, std::bind(&HuskyController::odomCallback, this, std::placeholders::_1));

    path_sub_ = this->create_subscription<nav_msgs::msg::Path>(
        "/planner/waypoints",
        rclcpp::QoS(rclcpp::KeepLast(1)).transient_local(),
        std::bind(&HuskyController::pathCallback, this, std::placeholders::_1));

    // timer
    timer_ = this->create_wall_timer(std::chrono::milliseconds(500),
                                     std::bind(&HuskyController::publishVelocity, this));
  }

  HuskyController::~HuskyController()
  {
  }

  // Callbacks
  void HuskyController::odomCallback(const nav_msgs::msg::Odometry &msg)
  {
    double odom_x_ = msg.pose.pose.position.x;

    {
      std::lock_guard<std::mutex> lock(odoMtx_bar_);
      odom_ = msg;
    }

    // RCLCPP_INFO(
    //     this->get_logger(),
    //     "ODOM Message with value: %f",
    //     odom_x_);
  }

  void HuskyController::pathCallback(const nav_msgs::msg::Path::SharedPtr msg)
  {
    if (msg->poses.empty()) {
      RCLCPP_WARN(this->get_logger(), "Received an empty planner path");
      return;
    }

    const auto & position = msg->poses.front().pose.position;
    set_target(position.x, position.y);
    RCLCPP_INFO(
        this->get_logger(),
        "Received %zu waypoints; current target is (%.3f, %.3f)",
        msg->poses.size(),
        target_x_,
        target_y_);
  }

  void HuskyController::reset()
  {
    target_x_ = 0.0;
    target_y_ = 0.0;
  }

  void HuskyController::set_target(double target_x, double target_y)
  {
    target_x_ = target_x;
    target_y_ = target_y;
  }

  RobotState HuskyController::compute_command(const RobotState &state)
  {
    RobotState command = state;
    const double dx = target_x_ - state.x;
    const double dy = target_y_ - state.y;
    return command;
  }

  // Publish desired velocity // runs on timer 500 ms atm
  void HuskyController::publishVelocity()
  {
    vel_ = 0.0 ; 
    geometry_msgs::msg::TwistStamped cmd;

    cmd.header.stamp = this->now();
    cmd.header.frame_id = "base_link";

    cmd.twist.linear.x = vel_;
    cmd.twist.linear.y = 0.0;
    cmd.twist.angular.z = angular_vel_;

    pubCmdVel_->publish(cmd);
    // RCLCPP_INFO(
    //     this->get_logger(),
    //     "Published to /a300_00000/cmd_vel: linear.x=%.3f, angular.z=%.3f",
    //     cmd.twist.linear.x,
    //     cmd.twist.angular.z);
  }

}
