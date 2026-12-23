#!/usr/bin/env python3
import os,signal,subprocess,time
from pathlib import Path
os.environ.update(ROS_DOMAIN_ID='186',ROS_LOCALHOST_ONLY='1',GAZEBO_MASTER_URI='http://127.0.0.1:11456')
import rclpy
from rosgraph_msgs.msg import Clock
from sensor_msgs.msg import Imu, PointCloud2
from rclpy.qos import qos_profile_sensor_data
out=Path(__file__).resolve().parents[1] / 'log/verification/gazebo.log'
out.parent.mkdir(parents=True, exist_ok=True)
with out.open('w') as log:
 proc=subprocess.Popen(['ros2','launch','pb_rm_simulation','rm_simulation.launch.py','gui:=false','rviz:=false','world:=RMUL_2026'],stdout=log,stderr=subprocess.STDOUT,start_new_session=True)
 node=None
 try:
  rclpy.init();node=rclpy.create_node('native_gazebo_smoke');clocks=[];imus=[];clouds=[]
  sub=node.create_subscription(Clock,'/clock',clocks.append,qos_profile_sensor_data)
  imu_sub=node.create_subscription(Imu,'/livox/imu',imus.append,qos_profile_sensor_data)
  lidar_sub=node.create_subscription(PointCloud2,'/livox/lidar/pointcloud',clouds.append,qos_profile_sensor_data)
  deadline=time.monotonic()+40
  while time.monotonic()<deadline:
   if proc.poll() is not None:raise RuntimeError(f'launch exited {proc.returncode}: {out}')
   rclpy.spin_once(node,timeout_sec=.2)
   text=out.read_text(errors='replace')
   if ('SpawnEntity: Successfully spawned entity' in text and len(clocks)>1
       and len(imus)>1 and clouds):
    print('PASS: RMUL 2026 Gazebo started; robot, clock, IMU, and lidar data verified',flush=True)
    break
   if 'process has died' in text:raise RuntimeError(f'process died: {out}')
  else:raise RuntimeError(
   f'No robot, clock, IMU, and lidar data within deadline: '
   f'clock={len(clocks)}, imu={len(imus)}, lidar={len(clouds)}; log: {out}')
 finally:
  if node:node.destroy_node()
  if rclpy.ok():rclpy.shutdown()
  if proc.poll() is None:
   os.killpg(proc.pid,signal.SIGINT)
   try:proc.wait(timeout=10)
   except subprocess.TimeoutExpired:os.killpg(proc.pid,signal.SIGTERM);proc.wait(timeout=5)
