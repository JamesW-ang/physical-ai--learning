// 编排层节点：仿 BlockCut 的"制度层"——状态机、带超时的动作调用、报警聚合。
// 感知/规划/执行全部走 ROS 接口，本节点不实现任何视觉或运控算法。
//
// 对应关系：
//   BlockCut.StartRun / StopRun       -> SetPhase + /orchestrator/start 服务
//   BlockCut.WaitSignal(isSet,clear,timeout,errorCode,desc)
//                                     -> StartPick + Watchdog + OnAlarm(code)
//   BlockCut.OnAlarm(errorCode,msg)   -> OnAlarm 聚合 + /orchestrator/alarms 话题
//   BlockCut 6 个工作线程             -> 外部独立节点（感知/规划/执行）
#include <chrono>
#include <mutex>
#include <string>
#include <unordered_map>

#include "geometry_msgs/msg/pose_stamped.hpp"
#include "orchestrator_demo/action/pick_place.hpp"
#include "rclcpp/rclcpp.hpp"
#include "rclcpp_action/rclcpp_action.hpp"
#include "std_msgs/msg/string.hpp"
#include "std_srvs/srv/trigger.hpp"

using namespace std::chrono_literals;
using PickPlace = orchestrator_demo::action::PickPlace;
using GoalHandle = rclcpp_action::Client<PickPlace>::GoalHandle;

enum class RunPhase { INIT, READY, RUNNING, PAUSED, ERROR };

class OrchestratorNode : public rclcpp::Node
{
public:
  OrchestratorNode() : Node("orchestrator_node")
  {
    pick_timeout_ms_ = declare_parameter<int>("pick_timeout_ms", 5000);

    alarm_pub_ = create_publisher<std_msgs::msg::String>("/orchestrator/alarms", 10);

    pose_sub_ = create_subscription<geometry_msgs::msg::PoseStamped>(
      "/perception/target_pose", 10,
      [this](const geometry_msgs::msg::PoseStamped::SharedPtr msg) { OnPose(msg); });

    start_srv_ = create_service<std_srvs::srv::Trigger>(
      "/orchestrator/start",
      [this](const std::shared_ptr<std_srvs::srv::Trigger::Request>,
             std::shared_ptr<std_srvs::srv::Trigger::Response> res) { OnStart(res); });

    pick_client_ = rclcpp_action::create_client<PickPlace>(this, "pick_place");

    // 100ms 看门狗：所有"超时"判定在这里做，回调里绝不阻塞等待
    watchdog_ = create_wall_timer(100ms, [this]() { Watchdog(); });
    deadline_ = std::chrono::steady_clock::now();

    if (pick_client_->wait_for_action_server(5s)) {
      SetPhase(RunPhase::READY);
      RCLCPP_INFO(get_logger(), "动作服务器已就绪，状态 READY（调用 /orchestrator/start 开始）");
    } else {
      OnAlarm(2001, "动作服务器 5s 内未出现");
      SetPhase(RunPhase::ERROR);
    }
  }

private:
  struct AlarmStat {
    int count = 0;
    std::string last;
  };

  static const char * PhaseName(RunPhase p)
  {
    switch (p) {
      case RunPhase::INIT: return "INIT";
      case RunPhase::READY: return "READY";
      case RunPhase::RUNNING: return "RUNNING";
      case RunPhase::PAUSED: return "PAUSED";
      case RunPhase::ERROR: return "ERROR";
    }
    return "UNKNOWN";
  }

  void SetPhase(RunPhase p)
  {
    phase_ = p;
    RCLCPP_INFO(get_logger(), "状态 -> %s", PhaseName(p));
  }

  void OnPose(const geometry_msgs::msg::PoseStamped::SharedPtr msg)
  {
    std::lock_guard<std::mutex> lk(pose_mtx_);
    last_pose_ = *msg;
    have_pose_ = true;

    if (phase_ != RunPhase::RUNNING || pick_busy_) {
      return;
    }
    pick_busy_ = true;
    StartPick(last_pose_);
  }

  void StartPick(const geometry_msgs::msg::PoseStamped & pose)
  {
    PickPlace::Goal goal;
    goal.target_pose = pose;

    auto options = rclcpp_action::Client<PickPlace>::SendGoalOptions();
    options.goal_response_callback = [this](const GoalHandle::SharedPtr & gh) {
      if (!gh) {
        OnAlarm(2002, "抓取目标被动作服务器拒绝");
        pick_busy_ = false;
      }
    };
    options.result_callback = [this](const GoalHandle::WrappedResult & r) { OnPickResult(r); };

    deadline_ = std::chrono::steady_clock::now() + std::chrono::milliseconds(pick_timeout_ms_);
    timeout_reported_ = false;
    pick_client_->async_send_goal(goal, options);

    RCLCPP_INFO(get_logger(), "发送抓取目标 x=%.3f y=%.3f z=%.3f",
                pose.pose.position.x, pose.pose.position.y, pose.pose.position.z);
  }

  void OnPickResult(const GoalHandle::WrappedResult & r)
  {
    pick_busy_ = false;
    if (r.code == rclcpp_action::ResultCode::SUCCEEDED) {
      if (r.result && r.result->success) {
        RCLCPP_INFO(get_logger(), "抓取完成：%s", r.result->message.c_str());
      } else if (r.result) {
        OnAlarm(1002, "抓取失败：" + r.result->message);
      }
    } else if (r.code == rclcpp_action::ResultCode::CANCELED) {
      if (!timeout_reported_) {
        OnAlarm(1003, "抓取动作被取消");
      }
    } else {
      OnAlarm(1002, "抓取动作被中止");
    }
  }

  void Watchdog()
  {
    if (pick_busy_ && std::chrono::steady_clock::now() > deadline_) {
      timeout_reported_ = true;
      OnAlarm(1001, "抓取动作超时 " + std::to_string(pick_timeout_ms_) + " ms");
      pick_client_->async_cancel_all_goals();
      pick_busy_ = false;
    }
  }

  void OnStart(std::shared_ptr<std_srvs::srv::Trigger::Response> res)
  {
    if (phase_ == RunPhase::READY) {
      SetPhase(RunPhase::RUNNING);
      res->success = true;
      res->message = "已启动";
    } else if (phase_ == RunPhase::RUNNING) {
      res->success = true;
      res->message = "运行中";
    } else {
      res->success = false;
      res->message = "当前状态不允许启动";
    }
  }

  void OnAlarm(int code, const std::string & msg)
  {
    std::lock_guard<std::mutex> lk(alarm_mtx_);
    auto & s = alarms_[code];
    s.count += 1;
    s.last = msg;

    RCLCPP_ERROR(get_logger(), "[ALARM %d] %s (累计 %d 次)", code, msg.c_str(), s.count);

    std_msgs::msg::String out;
    out.data = "code=" + std::to_string(code) + ",msg=" + msg +
               ",count=" + std::to_string(s.count);
    alarm_pub_->publish(out);
  }

  int pick_timeout_ms_ = 5000;

  std::mutex pose_mtx_;
  geometry_msgs::msg::PoseStamped last_pose_;
  bool have_pose_ = false;
  RunPhase phase_ = RunPhase::INIT;
  bool pick_busy_ = false;
  bool timeout_reported_ = false;
  std::chrono::steady_clock::time_point deadline_;

  std::mutex alarm_mtx_;
  std::unordered_map<int, AlarmStat> alarms_;

  rclcpp::Publisher<std_msgs::msg::String>::SharedPtr alarm_pub_;
  rclcpp::Subscription<geometry_msgs::msg::PoseStamped>::SharedPtr pose_sub_;
  rclcpp::Service<std_srvs::srv::Trigger>::SharedPtr start_srv_;
  rclcpp_action::Client<PickPlace>::SharedPtr pick_client_;
  rclcpp::TimerBase::SharedPtr watchdog_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<OrchestratorNode>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
