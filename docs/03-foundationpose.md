# 03 FoundationPose 与 6D 位姿

## 6D 位姿是什么

物体在某个坐标系下的位置（x, y, z）+ 姿态（rx, ry, rz，旋转）。抓取/装配需要位姿，不是单纯"看到了"。

## 计算链路

    相机图像 -> 目标检测/分割（去背景）
             -> 6D 位姿估计（FoundationPose 等）-> 位姿（在相机坐标系）
             -> 手眼标定矩阵 T（相机->机器人）
             -> 位姿（在机器人坐标系）-> 规划器

**标定 != 6D 位姿**：标定给出坐标系之间的变换矩阵；6D 位姿是标定后用算法对目标定位的结果。二者缺一不可。

## FoundationPose

- 仓库：https://github.com/NVlabs/FoundationPose
- ROS 封装：https://github.com/NVIDIA-ISAAC-ROS/isaac_ros_foundationpose
- 输入：RGB-D（或 RGB）+ 物体 CAD 模型（mesh）
- 输出：物体 6D 位姿
- 特点：单张图即可估计，不需要采集成千上万张训练图

## 在 Isaac ROS 里跑

1. 在 dev container 中编译 isaac_ros_foundationpose
2. 准备目标物体的 mesh（.obj/.ply）
3. 按包内 sample 启动：相机话题 -> 位姿输出话题
4. 用 RViz / Isaac Sim 可视化 pose 箭头，确认朝向正确

## 与手眼标定的衔接

    T_robot_object = T_robot_camera (手眼标定) x T_camera_object (FoundationPose)

所以：标定误差会直接放大到抓取精度，这是"标定是地基"的工程含义。
