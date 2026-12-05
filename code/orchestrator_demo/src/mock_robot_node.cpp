// mock 机械臂节点：提供 pick_place 动作，用 work_ms 模拟运动时长。
// work_ms 大于编排层 pick_timeout_ms 时，可观察 1001 超时报警。
#include <chrono>
#include <memory>
#include <string>
#include <thread>

#include "orchestrator_demo/action/pick_place.hpp"
#include "rclcpp/rclcpp.hpp"
#include "rclcpp_action/rclcpp_action.hpp"

using namespace std::chrono_literals;
using PickPlace = orchestrator_demo::action::PickPlace;

class MockRobot : public rclcpp::Node
{
public:
  MockRobot() : Node("mock_robot")
  {
    work_ms_ = declare_parameter<int>("work_ms", 2000);
    fail_ = declare_parameter<bool>("fail", false);

    server_ = rclcpp_action::create_server<PickPlace>(
      this, "pick_place",
      [this](const rclcpp_action::GoalUUID &,
             std::shared_ptr<const PickPlace::Goal> goal) {
        RCLCPP_INFO(get_logger(), "收到抓取目标 x=%.3f", goal->target_pose.pose.position.x);
        return rclcpp_action::GoalResponse::ACCEPT_AND_EXECUTE;
      },
      [](const std::shared_ptr<rclcpp_action::ServerGoalHandle<PickPlace>>) {
        return rclcpp_action::CancelResponse::ACCEPT;
      },
      [this](const std::shared_ptr<rclcpp_action::ServerGoalHandle<PickPlace>> gh) {
        std::thread([this, gh]() { Execute(gh); }).detach();
      });
  }

private:
  void Execute(const std::shared_ptr<rclcpp_action::ServerGoalHandle<PickPlace>> gh)
  {
    auto feedback = std::make_shared<PickPlace::Feedback>();
    auto result = std::make_shared<PickPlace::Result>();
    const int steps = 20;
    for (int i = 0; i < steps; ++i) {
      if (gh->is_canceling()) {
        result->success = false;
        result->message = "被取消";
        gh->canceled(result);
        RCLCPP_WARN(get_logger(), "抓取被取消");
        return;
      }
      feedback->phase = "moving " + std::to_string(i * 100 / steps) + "%";
      gh->publish_feedback(feedback);
      std::this_thread::sleep_for(std::chrono::milliseconds(work_ms_ / steps));
    }
    result->success = !fail_;
    result->message = fail_ ? "模拟失败" : "picked";
    if (fail_) {
      gh->abort(result);
    } else {
      gh->succeed(result);
    }
    RCLCPP_INFO(get_logger(), "抓取结束 success=%d", static_cast<int>(result->success));
  }

  int work_ms_ = 2000;
  bool fail_ = false;
  rclcpp_action::Server<PickPlace>::SharedPtr server_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<MockRobot>());
  rclcpp::shutdown();
  return 0;
}
