#!/usr/bin/env bash
# 检查本机是否满足 Isaac ROS 环境要求
set -u
echo "== OS =="
grep PRETTY_NAME /etc/os-release 2>/dev/null || echo "非 Ubuntu？"
echo "== GPU =="
if command -v nvidia-smi >/dev/null 2>&1; then
  nvidia-smi --query-gpu=name,driver_version,memory.total --format=csv,noheader
else
  echo "未检测到 nvidia-smi（无 NVIDIA GPU 或驱动未装）"
fi
echo "== Docker =="
command -v docker >/dev/null 2>&1 && docker --version || echo "Docker 未安装"
command -v docker >/dev/null 2>&1 && docker info >/dev/null 2>&1 && echo "docker daemon: OK" || echo "docker daemon: 不可用或未启动"
echo "== 内存/磁盘 =="
free -h 2>/dev/null | head -2 || true
df -h / 2>/dev/null | tail -1 || true
echo "== ROS =="
command -v ros2 >/dev/null 2>&1 && ros2 doctor --report 2>/dev/null | head -5 || echo "ros2 未安装（容器内才有，正常）"
