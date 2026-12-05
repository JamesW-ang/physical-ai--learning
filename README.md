# physical-ai--learning

从"相机看到目标 -> 计算 6D 位姿 -> 机械臂动起来"跑通 Isaac ROS 全流程的练习仓库。

本仓库只放 Isaac ROS 相关材料：环境搭建、官方 pick-and-place 教程走查、FoundationPose 6D 位姿说明、排错记录。

## 目标

用 NVIDIA Isaac Sim 仿真（UR 机械臂 + RealSense 深度相机）跑通官方 Pick & Place 参考工作流，理解三段链路：

1. 感知：深度相机看到物体，输出 6D 位姿（FoundationPose / 位姿估计）
2. 规划：cuMotion / MoveIt 根据位姿规划抓取轨迹
3. 执行：机械臂在仿真里完成抓取放置

## 硬件与软件要求

| 项 | 要求 |
|---|---|
| 系统 | Ubuntu 22.04（Isaac ROS 容器基于此） |
| GPU | NVIDIA RTX，显存 >= 8GB（Isaac Sim 建议 16GB+） |
| 驱动 | NVIDIA 驱动 >= 535，安装 NVIDIA Container Toolkit |
| 内存 | 32GB 建议，16GB 勉强 |
| 磁盘 | >= 100GB 空闲（Isaac Sim + 容器 + 缓存） |
| 网络 | 首次拉取容器镜像和 Isaac Sim 资源需要外网 |

## 学习路径

- Step 0  docs/01-environment.md   装好 Isaac Sim + Isaac ROS dev container
- Step 1  docs/02-pick-and-place.md 跑通官方 reference workflow
- Step 2  docs/03-foundationpose.md 理解 6D 位姿从哪来
- Step 3  自己换一个物体/场景，观察位姿输出变化

## 仓库结构

    physical-ai--learning/
    ├── README.md
    ├── docs/
    │   ├── 01-environment.md    # 环境搭建与验证
    │   ├── 02-pick-and-place.md # 官方 pick & place 工作流走查
    │   ├── 03-foundationpose.md # 6D 位姿与 FoundationPose 说明
    │   └── 04-orchestrator-demo.md # C++ 编排层 demo
    ├── scripts/
    │   └── check_env.sh         # 一键检查本机是否够格
    ├── code/
    │   └── orchestrator_demo/   # C++ 编排层 demo（状态机+超时+报警）
    └── .gitignore

## 关键链接

- Isaac ROS 基础库与开发容器：https://github.com/NVIDIA-ISAAC-ROS/isaac_ros_common
- Isaac ROS 机械臂操作参考流程：https://github.com/NVIDIA-ISAAC-ROS/isaac_ros_manipulation
- Isaac for Manipulation 官方文档：https://nvidia-isaac-ros.github.io/v/release-4.6/reference_workflows/isaac_for_manipulation/index.html
- Pick & Place 教程：https://nvidia-isaac-ros.github.io/v/release-3.2/reference_workflows/isaac_manipulator/tutorials/tutorial_pick_and_place.html
- FoundationPose（6D 位姿模型）：https://github.com/NVlabs/FoundationPose
- Isaac ROS FoundationPose 包：https://github.com/NVIDIA-ISAAC-ROS/isaac_ros_foundationpose
- Isaac Sim 下载：https://www.nvidia.com/en-us/omniverse/download/

## 注意事项

- 所有内容为仿真/公开资料，不含任何公司内部资料或保密内容。
- Isaac ROS 版本迭代快，命令与教程以官方 release 分支文档为准（见 docs/ 内对应链接）。

## 进阶：C++ 编排层 demo

docs/04-orchestrator-demo.md 里的 code/orchestrator_demo 是一个可直接编译的 ROS2 包：
用 BlockCut 的"制度层"（状态机 + 超时 + 报警聚合）编排 mock 感知节点和 mock 机械臂节点。

    ros2 launch orchestrator_demo demo.launch.py
    ros2 service call /orchestrator/start std_srvs/srv/Trigger "{}"

跑通后再把 mock 换成 Isaac ROS 的真实节点（FoundationPose / MoveIt2 / manipulation app），
编排层不用改。
