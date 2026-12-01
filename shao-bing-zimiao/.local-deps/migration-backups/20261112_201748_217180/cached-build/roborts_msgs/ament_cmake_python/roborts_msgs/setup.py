from setuptools import find_packages
from setuptools import setup

setup(
    name='roborts_msgs',
    version='2.0.0',
    packages=find_packages(
        include=('roborts_msgs', 'roborts_msgs.*')),
)
