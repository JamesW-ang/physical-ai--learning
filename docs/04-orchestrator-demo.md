# 04 C++ 编排层 demo（BlockCut 式制度层）

产出物：code/orchestrator_demo（ROS2 ament_cmake 包）。

## 目的

验证一件事：BlockCut 那套"流程显式、动作有超时、报警可追溯"的制度层，
在 ROS 里可以原样长在**一个编排节点**上，而感知/规划/执行仍然是外部节点。

## 结构

    orchestrator_demo/
    ├── action/PickPlace.action        # 抓取动作接口（目标位姿 -> 成功/失败/反馈）
    ├── src/orchestrator_node.cpp      # 编排层：状态机 + 超时看门狗 + 报警聚合
    ├── src/mock_perception_node.cpp   # mock 感知（2Hz 发位姿，模拟 FoundationPose）
    ├── src/mock_robot_node.cpp        # mock 机械臂（work_ms 模拟运动，fail 模拟失败）
    └── launch/demo.launch.py          # 三节点一键拉起

## 概念映射（BlockCut -> ROS）

| BlockCut | 本 demo |
|---|---|
| StartRun/StopRun | SetPhase + /orchestrator/start (std_srvs/Trigger) |
| WaitSignal(isSet, timeout, errorCode, desc) | StartPick + Watchdog + OnAlarm(code) |
| OnAlarm 按码聚合计数 | alarms_ map + /orchestrator/alarms 话题 |
| 6 个工作线程 | mock_perception / mock_robot 独立节点 |
| 串口/卡 PInvoke 直接调用 | 通过 action/topic 间接调用 |
| while + sleep 轮询 | 回调 + 100ms 看门狗（不阻塞） |

## 构建与运行（在 Isaac ROS dev container 内）

    cd ~/workspaces/isaac_ros-dev/src
    cp -r <本仓库>/code/orchestrator_demo .
    cd ~/workspaces/isaac_ros-dev
    colcon build --packages-select orchestrator_demo
    source install/setup.bash

    # 终端 1
    ros2 launch orchestrator_demo demo.launch.py

    # 终端 2
    ros2 service call /orchestrator/start std_srvs/srv/Trigger "{}"

预期日志（节选）：

    [orchestrator] 状态 -> READY
    [orchestrator] 发送抓取目标 x=0.353 y=0.100 z=0.600
    [mock_robot] 收到抓取目标 x=0.353
    [orchestrator] 抓取完成：picked

## 两个实验

1. 超时报警：mock_robot 参数 work_ms=8000，大于 pick_timeout_ms=5000
   -> 5s 后打印 [ALARM 1001] 抓取动作超时 5000 ms，并取消在途目标。

2. 失败报警：mock_robot 参数 fail=true
   -> [ALARM 1002] 抓取动作被中止（abort）。

## 接入真实 Isaac ROS 时改什么

- 位姿话题：把 /perception/target_pose 换成 FoundationPose 输出，
  消息类型不同就加一个 10 行适配节点（Detection3D/Detection3DArray -> PoseStamped）。
- 动作：把 pick_place 换成 MoveIt2 execute_trajectory，或在 Isaac 仿真里换成 manipulation app 的动作。
- 编排层不用改：状态机、超时、报警、日志都是通用制度。
- 参数化：pick_timeout_ms、话题名全部走 YAML，现场调试只动配置。

## 设计说明（为什么这样写）

- **回调里不等待**：单线程 Executor 下若在订阅回调里 wait，会卡死看门狗和取消逻辑；
  所以用 async_send_goal + result 回调 + 独立看门狗，超时判定与结果处理解耦。
- **超时只报一次**：timeout_reported_ 防止取消后的 CANCELED 结果重复报警。
- **报警聚合**：同码计数，和 BlockCut 的 AlarmStat 一致，便于现场判断"偶发还是持续"。
