#!/usr/bin/env python3
import os,sys,signal,subprocess,tempfile,time
from pathlib import Path
os.environ['ROS_DOMAIN_ID']='184';os.environ['ROS_LOCALHOST_ONLY']='1';os.environ['MPLBACKEND']='Agg'
import rclpy
from costmap_converter_msgs.msg import ObstacleArrayMsg,ObstacleMsg
from nav_msgs.msg import Path as PathMsg
from geometry_msgs.msg import Point32
from teb_msgs.msg import FeedbackMsg,TrajectoryMsg,TrajectoryPointMsg
root=Path(__file__).resolve().parents[1] / 'pb_sentry/rm_navigation/teb_local_planner/teb_local_planner/scripts'
rclpy.init();node=rclpy.create_node('teb_example_test')

def stop(process):
 if process.poll() is None:
  process.send_signal(signal.SIGINT)
  try:process.wait(timeout=4)
  except subprocess.TimeoutExpired:process.terminate();process.wait(timeout=3)

for name,topic,kind,expected in [('publish_test_obstacles.py','/obstacles',ObstacleArrayMsg,3),('publish_dynamic_obstacle.py','/obstacles',ObstacleArrayMsg,1),('publish_viapoints.py','/via_points',PathMsg,2)]:
 received=[];sub=node.create_subscription(kind,topic,received.append,10)
 process=subprocess.Popen([sys.executable,str(root/name)],stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True)
 try:
  deadline=time.monotonic()+8
  while not received and time.monotonic()<deadline:
   if process.poll() is not None:raise RuntimeError(process.stdout.read())
   rclpy.spin_once(node,timeout_sec=.1)
  assert received,name
  msg=received[-1];items=msg.obstacles if isinstance(msg,ObstacleArrayMsg) else msg.poses
  assert len(items)==expected,name
  if expected==3:assert [o.id for o in items]==[0,1,2]
  print('PASS',name,flush=True)
 finally:stop(process);node.destroy_subscription(sub)
feedback=FeedbackMsg();trajectory=TrajectoryMsg()
for i in range(3):
 point=TrajectoryPointMsg();point.pose.position.x=float(i);point.pose.orientation.w=1.0;point.velocity.linear.x=.5;point.time_from_start.sec=i;trajectory.trajectory.append(point)
feedback.trajectories=[trajectory]
obstacle=ObstacleMsg();obstacle.id=5;obstacle.polygon.points=[Point32(x=1.0,y=2.0,z=0.0)];feedback.obstacles_msg.obstacles=[obstacle]
pub=node.create_publisher(FeedbackMsg,'/teb_feedback',10)
with tempfile.TemporaryDirectory(prefix='teb export 空格 ') as directory:
 env=dict(os.environ,TEB_EXPORT_DIR=directory)
 for name,suffix in [('export_to_mat.py','.mat'),('export_to_svg.py','.svg')]:
  process=subprocess.Popen([sys.executable,str(root/name)],cwd=directory,env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True)
  try:
   deadline=time.monotonic()+10
   while process.poll() is None and time.monotonic()<deadline:
    pub.publish(feedback);rclpy.spin_once(node,timeout_sec=.1)
   assert process.poll()==0,(name,process.poll(),process.stdout.read() if process.poll() is not None else 'timeout')
   files=list(Path(directory).glob('*'+suffix));assert files,name
   if suffix=='.mat':
    from scipy.io import loadmat
    data=loadmat(files[0]);assert int(data['selected_trajectory_idx'][0][0])==0
   else:
    import xml.etree.ElementTree as E
    assert E.parse(files[0]).getroot().tag.endswith('svg')
   print('PASS',name,flush=True)
  finally:stop(process)
 process=subprocess.Popen([sys.executable,str(root/'visualize_velocity_profile.py')],cwd=directory,env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True)
 try:
  deadline=time.monotonic()+2
  while time.monotonic()<deadline:
   assert process.poll() is None,process.stdout.read()
   pub.publish(feedback);rclpy.spin_once(node,timeout_sec=.1)
  print('PASS visualize_velocity_profile.py (Agg)',flush=True)
 finally:stop(process)
node.destroy_node();rclpy.shutdown()
