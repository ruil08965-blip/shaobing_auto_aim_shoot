"""Compatibility filename for the maintained map-server launch entry."""

import os

from ament_index_python.packages import get_package_share_directory
from launch.launch_description_sources.python_launch_file_utilities import (
    get_launch_description_from_python_launch_file,
)


def generate_launch_description():
    path = os.path.join(
        get_package_share_directory('rm_navigation'), 'launch', 'map_server_launch.py')
    return get_launch_description_from_python_launch_file(path)
