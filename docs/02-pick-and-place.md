# 02 官方 Pick & Place 工作流

参考：Isaac for Manipulation（UR 机械臂 + 相机 + cuMotion）

- 文档：https://nvidia-isaac-ros.github.io/v/release-4.6/reference_workflows/isaac_for_manipulation/index.html
- 仓库：https://github.com/NVIDIA-ISAAC-ROS/isaac_ros_manipulation
- 教程（含仿真场景）：https://nvidia-isaac-ros.github.io/v/release-3.2/reference_workflows/isaac_manipulator/tutorials/tutorial_pick_and_place.html

## 链路拆解

    [Isaac Sim 场景]  UR 机械臂 + 工作台 + 目标物体 + (可选) 深度相机
            │  RGB-D 图像 / 点云
            ▼
    [感知]  FoundationPose / 位姿估计节点 -> 物体 6D 位姿（在相机坐标系）
            │  坐标变换（相机->机器人手眼标定 T_cam_robot）
            ▼
    [规划]  cuMotion / MoveIt  -> 抓取轨迹
            ▼
    [执行]  ros2_control -> 机械臂关节运动 -> 抓取/放置

## 跑通步骤（按官方文档顺序）

1. 启动 Isaac ROS dev container（见 docs/01-environment.md）
2. 拉取 isaac_ros_manipulation 并 colcon 编译
3. 按教程启动 Isaac Sim 场景（UR + 物体）
4. 启动感知 + 规划节点
5. 观察：仿真窗口里机械臂定位物体、规划轨迹、抓取放置
6. 在终端 ros2 topic echo <pose_topic>，确认位姿从感知流向规划

具体 launch 命令随 release 变化，以教程页面为准，不在此硬编码。

## 记录格式建议

每跑通一个环节，在本文件追加一行：

    [日期] 环节 | 现象 | 版本/环境
