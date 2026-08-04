from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node
from ament_index_python.packages import get_package_share_directory
import os


def generate_launch_description():
    pkg_share = get_package_share_directory("studica_ros2_control")
    params_file = LaunchConfiguration("params_file")
    params_file_arg = DeclareLaunchArgument(
        "params_file",
        default_value=os.path.join(pkg_share, "config", "params_sensors.yaml"),
        description="Path to studica_ros2_control sensor params YAML.",
    )

    control_server = Node(
        package="studica_ros2_control",
        executable="manual_composition",
        name="control_server",
        output="screen",
        parameters=[params_file],
    )

    return LaunchDescription([params_file_arg, control_server])
