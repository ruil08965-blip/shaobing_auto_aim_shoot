#!/bin/bash
# watch_dog.sh

TIMEOUT=10  # 设定超时时间为10秒
NAMESPACE="" # 命名空间 例如 "/infantry_3" 注意要有"/"
NODE_NAMES=("armor_detector" "armor_solver")  # 列出所有需要监控的节点名称，注意是用空格分隔
SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
HOME_DIR="${HOME:-$(getent passwd "$(id -u)" | cut -d: -f6)}"
WORKING_DIR="$(cd -- "${RM_WORKSPACE_DIR:-$SCRIPT_DIR/../..}" && pwd)" || exit 1
LAUNCH_PACKAGE="${RM_LAUNCH_PACKAGE:-rm_bringup}"
LAUNCH_FILE="${RM_LAUNCH_FILE:-auto_aim.launch.py}" # 可用 bringup.launch.py 启动整车
OUTPUT_FILE="${RM_OUTPUT_FILE:-$WORKING_DIR/screen.output}"

rmw="rmw_fastrtps_cpp" #RMW
export RMW_IMPLEMENTATION="$rmw" # RMW实现

export ROS_HOSTNAME=$(hostname)
export ROS_HOME="${ROS_HOME:-$HOME_DIR/.ros}"
export ROS_DOMAIN_ID="${ROS_DOMAIN_ID:-2}"

if [[ ! -f "$WORKING_DIR/scripts/env_auto_aim.bash" ]]; then
    echo "Missing workspace environment: $WORKING_DIR/scripts/env_auto_aim.bash" >&2
    exit 1
fi
source "$WORKING_DIR/scripts/env_auto_aim.bash" || exit 1

rmw_config=""
if [[ "$rmw" == "rmw_fastrtps_cpp" ]]
then
  if [[ ! -z $rmw_config ]]
  then
    export FASTRTPS_DEFAULT_PROFILES_FILE=$rmw_config
  fi
elif [[ "$rmw" == "rmw_cyclonedds_cpp" ]]
then
  if [[ ! -z $rmw_config ]]
  then
    export CYCLONEDDS_URI=$rmw_config
  fi
fi

function bringup() {
    nohup ros2 launch "$LAUNCH_PACKAGE" "$LAUNCH_FILE" > "$OUTPUT_FILE" 2>&1 &
}

function restart() {
    pkill -f ros  # 杀掉所有ROS2进程
    ros2 daemon stop
    ros2 daemon start
    bringup
}

bringup
sleep $TIMEOUT
sleep $TIMEOUT

# 监控每个节点的心跳
while true; do
    for node in "${NODE_NAMES[@]}"; do
        topic="$NAMESPACE/$node/heartbeat"
        echo "- Check $node"
        if ros2 topic list 2>/dev/null | grep -q $topic 2>/dev/null; then
            data_value=$(timeout 10 ros2 topic echo $topic --once | grep -o "data: [0-9]*" | awk '{print $2}' 2>/dev/null)
            if [ ! -z "$data_value" ]; then
                echo "    $node is OK! Heartbeat Count: $data_value"
            else
                echo "    Heartbeat lost for $topic, restarting all nodes..."
                restart
                break 
            
            fi
        else
            echo "    Heartbeat topic $topic does not exist, restarting all nodes..."
            restart
            break
        fi
    done
    sleep $TIMEOUT
done

