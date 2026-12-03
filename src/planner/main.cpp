#include "control/planner/base_planner.h"

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv); // Initialize ROS 2
    auto planner =  std::make_shared<control::planner::BasePlanner>();
    rclcpp::spin(planner);
    rclcpp::shutdown();
    return 0 ;
}
