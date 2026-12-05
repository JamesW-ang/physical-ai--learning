# 01 环境搭建

目标：Ubuntu 22.04 上安装 Isaac Sim、Docker、NVIDIA Container Toolkit、Isaac ROS 开发容器，并通过验证。

## 1. 本机自检

先跑 scripts/check_env.sh，确认：

    nvidia-smi                    # 看到 GPU 与驱动版本（>=535）
    docker --version              # Docker 已安装
    docker run --rm --gpus all nvidia/cuda:12.0-base-ubuntu22.04 nvidia-smi  # GPU 透传正常

## 2. 安装 NVIDIA 驱动与 Container Toolkit

Ubuntu 22.04：

    sudo apt update && sudo apt install -y nvidia-driver-535
    sudo reboot

    # Container Toolkit
    curl -fsSL https://nvidia.github.io/libnvidia-container/gpgkey | sudo gpg --dearmor -o /usr/share/keyrings/nvidia-container-toolkit-keyring.gpg
    curl -s -L https://nvidia.github.io/libnvidia-container/stable/deb/nvidia-container-toolkit.list | sed 's#deb https://#deb [signed-by=/usr/share/keyrings/nvidia-container-toolkit-keyring.gpg] https://#g' | sudo tee /etc/apt/sources.list.d/nvidia-container-toolkit.list
    sudo apt update && sudo apt install -y nvidia-container-toolkit
    sudo systemctl restart docker

## 3. 安装 Isaac Sim

方式 A：Omniverse Launcher / NVIDIA 官网下载 Isaac Sim（推荐桌面用户）
方式 B：pip 安装（无 Omniverse 依赖）：

    pip install isaacsim==4.5.0 --extra-index-url https://pypi.nvidia.com

版本以 https://docs.isaacsim.omniverse.nvidia.com 当前 release 为准。

## 4. Isaac ROS 开发容器

    mkdir -p ~/workspaces/isaac_ros-dev
    git clone https://github.com/NVIDIA-ISAAC-ROS/isaac_ros_common.git
    cd isaac_ros_common/scripts
    ./run_dev.sh ~/workspaces/isaac_ros-dev

容器内验证：

    ros2 pkg list | grep -i isaac_ros
    ros2 doctor

## 5. 常见问题

- nvidia-smi 报错：驱动未装/未重启/内核版本不匹配。
- 容器内无 GPU：Container Toolkit 未装或 docker 未重启。
- Isaac Sim 启动黑屏：检查驱动版本与 VRAM 占用（nvidia-smi）。
- 镜像拉不动：配置镜像源或使用代理。
