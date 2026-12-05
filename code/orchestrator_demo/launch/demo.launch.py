from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():
    return LaunchDescription([
        Node(package="orchestrator_demo", executable="mock_perception_node",
             name="mock_perception", output="screen",
             parameters=[{"rate_hz": 2.0}]),
        Node(package="orchestrator_demo", executable="mock_robot_node",
             name="mock_robot", output="screen",
             parameters=[{"work_ms": 2000, "fail": False}]),
        Node(package="orchestrator_demo", executable="orchestrator_node",
             name="orchestrator", output="screen",
             parameters=[{"pick_timeout_ms": 5000}]),
    ])
