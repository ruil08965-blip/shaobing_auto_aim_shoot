# rm_upstart

看门狗程序及自启动服务

## 看门狗

每个节点都会以1s一次的频率发布heartbeat话题，看门狗程序(rm_watch_dog.sh)通过ros2 topic echo监听这些话题，如果有一个节点在TIMEOUT(10s)内都没有更新心跳数据，看门狗程序将杀死所有节点并重新启动程序。

脚本从自身位置找到仓库根目录，并加载 `scripts/env_auto_aim.bash`。默认启动独立自瞄入口 `rm_bringup auto_aim.launch.py`。在仓库根目录运行：

```bash
bash JF_vision/rm_upstart/rm_watch_dog.sh
```

需要保留整车入口时，显式选择：

```bash
RM_LAUNCH_FILE=bringup.launch.py bash JF_vision/rm_upstart/rm_watch_dog.sh
```

`RM_WORKSPACE_DIR` 可覆盖仓库位置；`RM_LAUNCH_PACKAGE`、`RM_LAUNCH_FILE` 和 `RM_OUTPUT_FILE` 分别覆盖启动包、launch 文件与终端输出文件。目录可以包含空格。

## 自启动服务

先完成工作区构建。`register_service.sh` 会把脚本复制到 `/usr/sbin`，并将当前仓库目录保存为服务的 `RM_WORKSPACE_DIR` 与 `WorkingDirectory`。注册命令可从任意目录执行：

```bash
sudo bash /实际仓库路径/JF_vision/rm_upstart/register_service.sh
```

复制或移动仓库后需要重新注册，使服务指向新目录。服务需要整车入口时，可在 systemd 的服务覆盖配置中设置 `Environment="RM_LAUNCH_FILE=bringup.launch.py"`。
