#include <chrono>
#include <cmath>
#include <cstdlib>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "control/planner/base_planner.h"
#include "gtest/gtest.h"
#include "nav_msgs/msg/odometry.hpp"
#include "nav_msgs/msg/path.hpp"
#include "rclcpp/rclcpp.hpp"

namespace
{

using namespace std::chrono_literals;

constexpr double kPositionTolerance = 0.5;
constexpr auto kOdomTimeout = 10s;
constexpr auto kWaypointTimeout = 60s;

struct Position
{
  double x;
  double y;
};

class PlannerWaypointIntegrationTest : public ::testing::Test
{
protected:
  static void SetUpTestSuite()
  {
    if (!rclcpp::ok()) {
      rclcpp::init(0, nullptr);
    }
  }

  static void TearDownTestSuite()
  {
    if (rclcpp::ok()) {
      rclcpp::shutdown();
    }
  }
};

TEST_F(PlannerWaypointIntegrationTest, RobotReachesEachWaypoint)
{
  const char * run_live_test = std::getenv("RUN_LIVE_ROBOT_TESTS");
  if (run_live_test == nullptr || std::string(run_live_test) != "1") {
    GTEST_SKIP() << "Set RUN_LIVE_ROBOT_TESTS=1 with the simulator and robot controller running";
  }

  auto monitor = std::make_shared<rclcpp::Node>("planner_waypoint_integration_test");
  Position current_position{};
  bool received_odom = false;
  nav_msgs::msg::Path::SharedPtr received_path;

  const auto odom_subscription = monitor->create_subscription<nav_msgs::msg::Odometry>(
    "/a300_00000/platform/odom",
    rclcpp::QoS(10),
    [&current_position, &received_odom](nav_msgs::msg::Odometry::ConstSharedPtr message) {
      current_position = {
        message->pose.pose.position.x,
        message->pose.pose.position.y};
      received_odom = true;
    });

  const auto path_subscription = monitor->create_subscription<nav_msgs::msg::Path>(
    "/planner/waypoints",
    rclcpp::QoS(rclcpp::KeepLast(1)).transient_local(),
    [&received_path](nav_msgs::msg::Path::SharedPtr message) {
      received_path = std::move(message);
    });

  rclcpp::executors::SingleThreadedExecutor executor;
  executor.add_node(monitor);

  const auto odom_deadline = std::chrono::steady_clock::now() + kOdomTimeout;
  while (!received_odom && std::chrono::steady_clock::now() < odom_deadline) {
    executor.spin_some();
    std::this_thread::sleep_for(10ms);
  }
  ASSERT_TRUE(received_odom) << "No odometry received on /a300_00000/platform/odom";

  const Position start_position = current_position;
  const std::vector<Position> waypoints{
    {start_position.x + 1.5, start_position.y},
    {start_position.x + 3.0, start_position.y},
    {start_position.x + 3.0, start_position.y + 1.5}};

  std::vector<double> coordinates;
  coordinates.reserve(waypoints.size() * 2U);
  for (const auto & waypoint : waypoints) {
    coordinates.push_back(waypoint.x);
    coordinates.push_back(waypoint.y);
  }

  rclcpp::NodeOptions planner_options;
  planner_options.parameter_overrides({
    rclcpp::Parameter("waypoints", coordinates),
    rclcpp::Parameter("frame_id", "odom")});
  auto planner = std::make_shared<control::planner::BasePlanner>(planner_options);
  executor.add_node(planner);

  const auto path_deadline = std::chrono::steady_clock::now() + kOdomTimeout;
  while (!received_path && std::chrono::steady_clock::now() < path_deadline) {
    executor.spin_some();
    std::this_thread::sleep_for(10ms);
  }
  ASSERT_NE(received_path, nullptr) << "Planner did not publish /planner/waypoints";
  ASSERT_EQ(received_path->poses.size(), waypoints.size());

  for (std::size_t index = 0; index < waypoints.size(); ++index) {
    EXPECT_DOUBLE_EQ(received_path->poses[index].pose.position.x, waypoints[index].x);
    EXPECT_DOUBLE_EQ(received_path->poses[index].pose.position.y, waypoints[index].y);
  }
  ASSERT_EQ(received_path->header.frame_id, "odom");

  for (std::size_t index = 0; index < waypoints.size(); ++index) {
    const auto & waypoint = waypoints[index];
    const auto waypoint_deadline = std::chrono::steady_clock::now() + kWaypointTimeout;
    bool reached = false;

    while (!reached && std::chrono::steady_clock::now() < waypoint_deadline) {
      executor.spin_some();
      const double dx = current_position.x - waypoint.x;
      const double dy = current_position.y - waypoint.y;
      reached = received_odom && std::hypot(dx, dy) <= kPositionTolerance;
      if (!reached) {
        std::this_thread::sleep_for(10ms);
      }
    }

    ASSERT_TRUE(reached)
      << "Robot did not reach waypoint " << index << " ("
      << waypoint.x << ", " << waypoint.y << ") within "
      << kPositionTolerance << " m";
  }

  executor.remove_node(planner);
  executor.remove_node(monitor);
}

}  // namespace
