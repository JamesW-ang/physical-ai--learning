// mock 感知节点：模拟 FoundationPose 的输出，按固定频率发布目标位姿。
// 真实接入时把话题换成 Isaac ROS 的位姿输出（或用适配节点转换消息类型）。
#include <chrono>
#include <cmath>

#include "geometry_msgs/msg/pose_stamped.hpp"
#include "rclcpp/rclcpp.hpp"

using namespace std::chrono_literals;

class MockPerception : public rclcpp::Node
{
public:
  MockPerception() : Node("mock_perception")
  {
    rate_hz_ = declare_parameter<double>("rate_hz", 2.0);
    pub_ = create_publisher<geometry_msgs::msg::PoseStamped>("/perception/target_pose", 10);
    auto period = std::chrono::milliseconds(static_cast<int>(1000.0 / rate_hz_));
    timer_ = create_wall_timer(period, [this]() { Tick(); });
  }

private:
  void Tick()
  {
    t_ += 0.5;
    geometry_msgs::msg::PoseStamped msg;
    msg.header.stamp = now();
    msg.header.frame_id = "camera";
    msg.pose.position.x = 0.35 + 0.02 * std::sin(t_);
    msg.pose.position.y = 0.10;
    msg.pose.position.z = 0.60;
    msg.pose.orientation.w = 1.0;
    pub_->publish(msg);
  }

  double rate_hz_ = 2.0;
  double t_ = 0.0;
  rclcpp::Publisher<geometry_msgs::msg::PoseStamped>::SharedPtr pub_;
  rclcpp::TimerBase::SharedPtr timer_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<MockPerception>());
  rclcpp::shutdown();
  return 0;
}
