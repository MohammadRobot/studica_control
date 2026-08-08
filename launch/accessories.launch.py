"""Start the optional Studica VMXPi accessory container."""

from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare
from launch.substitutions import PathJoinSubstitution


def generate_launch_description():
    params_file = LaunchConfiguration("params_file")

    return LaunchDescription(
        [
            DeclareLaunchArgument(
                "params_file",
                default_value=PathJoinSubstitution(
                    [FindPackageShare("studica_ros2_control"), "config", "accessories.yaml"]
                ),
                description="Accessory parameter file.",
            ),
            Node(
                package="studica_ros2_control",
                executable="accessory_container",
                name="accessory_container",
                output="screen",
                parameters=[params_file],
            ),
        ]
    )
