cmake_minimum_required(VERSION 3.8)
project(orchestrator_demo)

if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 17)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rclcpp_action REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(std_msgs REQUIRED)
find_package(std_srvs REQUIRED)
find_package(rosidl_default_generators REQUIRED)

rosidl_generate_interfaces(${PROJECT_NAME} "action/PickPlace.action")

rosidl_get_typesupport_target(cpp_typesupport_target ${PROJECT_NAME} "rosidl_typesupport_cpp")

add_executable(orchestrator_node src/orchestrator_node.cpp)
ament_target_dependencies(orchestrator_node rclcpp rclcpp_action geometry_msgs std_msgs std_srvs)
target_link_libraries(orchestrator_node "${cpp_typesupport_target}")

add_executable(mock_perception_node src/mock_perception_node.cpp)
ament_target_dependencies(mock_perception_node rclcpp geometry_msgs)

add_executable(mock_robot_node src/mock_robot_node.cpp)
ament_target_dependencies(mock_robot_node rclcpp rclcpp_action geometry_msgs)
target_link_libraries(mock_robot_node "${cpp_typesupport_target}")

install(TARGETS orchestrator_node mock_perception_node mock_robot_node
  DESTINATION lib/${PROJECT_NAME})
install(DIRECTORY launch
  DESTINATION share/${PROJECT_NAME})

ament_export_dependencies(rosidl_default_runtime)
ament_package()
