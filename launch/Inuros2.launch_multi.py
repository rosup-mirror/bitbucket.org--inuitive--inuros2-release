import os
from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch_ros.actions import Node

def generate_launch_description():
    ld = LaunchDescription()
    config1 = os.path.join(
        get_package_share_directory('inuros2'),
        'config',
        'params1.yaml'
    )

    node1=Node(
        package = 'inuros2',
        name = 'sensor_node1',
        executable = 'inuros2_camera_node',
        parameters = [config1]
    )

    config2 = os.path.join(
        get_package_share_directory('inuros2'),
        'config',
        'params2.yaml'
    )

    node2=Node(
        package = 'inuros2',
        name = 'sensor_node2',
        executable = 'inuros2_camera_node',
        parameters = [config2]
    )
    ld.add_action(node1)
    ld.add_action(node2)

    return ld
