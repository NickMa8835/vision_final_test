# vision_final_test

RoboMaster 视觉组最终考核基础项目。使用 ROS Noetic 和 OpenCV 回放考核 bag，完成红蓝装甲板检测、位姿解算、TF 发布、单目标跟踪和预测位置可视化。

src/ft_detector` 是本项目的 catkin 包。它包含检测节点 `ft_image_input`、跟踪节点 `ft_tracker`、自定义消息、参数和启动文件。`demo.launch` 负责一起启动检测、跟踪和带预设配置的 RViz。

## 环境与依赖

- 编译和运行环境为 Docker 内的 Ubuntu 20.04、ROS Noetic、OpenCV 4.2。
- 图像接入依赖 `cv_bridge`、`image_transport` 及其 compressed 插件。位姿解算用到 OpenCV 的 `calib3d`。
- ROS 依赖包括 `tf2`、`tf2_ros`、`dynamic_reconfigure`、消息生成及运行组件，调试使用 `rosbag`、`rqt_image_view`、`rqt_reconfigure` 和 RViz。

## 编译与演示

在容器里进入本仓库根目录，即包含 `src/` 的 catkin 工作区。演示终端需要能打开 RViz 图形窗口。

```bash
source /opt/ros/noetic/setup.bash
catkin_make
source devel/setup.bash
roslaunch ft_detector demo.launch
```

`demo.launch` 会启用 `/use_sim_time`，并加载检测和跟踪的 YAML。启动后，在另一个容器终端播放录像。下方路径是本机 Docker 环境中的位置，可按实际存放位置修改。

```
``bash
source /opt/ros/noetic/setup.bash
rosbag play --clock /root/ros_ws/bags/blue_1.bag \
  --topics /hk_camera/image_raw/compressed /hk_camera/camera_info
```

`blue_1.bag` 的 RViz 参考坐标系为 `camera_optical_frame`。回放 `red_4.bag` 时，可用 `roslaunch ft_detector demo.launch fixed_frame:=hk_camera_ca` 指定该 bag 的相机坐标系

在另开的图形终端运行 `rosrun rqt_image_view rqt_image_view`，选择 `/ft/debug/image`，可查看灯条轮廓、装甲板框、帧内编号、大小标签、端点和回画坐标轴。运行 `rosrun rqt_reconfigure rqt_reconfigure`，选择 `/ft_image_input`，可在线调整识别阈值。RViz 中的 TF 显示装甲板坐标轴，青色球显示预测位置。

| 话题                              | 内容                                                |
| --------------------------------- | --------------------------------------------------- |
| `/hk_camera/image_raw/compressed` | 输入的压缩相机图像                                  |
| `/hk_camera/camera_info`          | 相机内参、畸变系数和相机坐标系                      |
| `/ft/detection`                   | 当前帧检测列表，包含颜色、大小和相机坐标系下的位姿  |
| `/ft/debug/image`                 | 带检测与位姿标注的调试图                            |
| `/ft/track`                       | 单条活动轨迹的 ID、状态、位置、速度和预测位置       |
| `/ft/debug/marker`                | RViz 用于显示预测位置的 `visualization_msgs/Marker` |



## 检测、位姿与坐标系

检测节点先用 HSV 分割红蓝灯条。红色用两个色相区间再合并。随后按轮廓面积、长宽比和填充率筛选候选灯条，再按长度比、横向间距、上下偏移和角度差配对。用水平间距相对于灯条平均长度的比例区分大小板。

PnP 的四个图像点取左右灯条长轴的端点，顺序是**左上 → 右上 → 右下 → 左下**。装甲板坐标系以板中心为原点，`X` 沿板向右、`Y` 沿板向下、`Z` 按右手定则指向板背一侧。位移统一使用米。物体点的横向距离和纵向长度分别对应灯条中心距和灯条长度，尺寸从 YAML 的 `armor_geometry` 读取，相机内参和畸变从 `CameraInfo` 读取。

位姿解算使用 `solvePnP` 的 IPPE 方法并将三根坐标轴投影回调试图。TF 父坐标系来自相机消息，子坐标系命名为 `armor_<id>`。在一次蓝包验证中，同一图像时间戳下 TF 的 `z` 约为 `3.0549 m`，调试图显示 `z=3.05 m`。

## 跟踪和提前量

跟踪节点用 **α–β 滤波**，对一块装甲板的中心采用匀速模型。帧间时间取自图像时间戳。先把上一帧的位置和速度外推到当前帧，再在三维距离门限内选择最接近预测位置的观测。`α` 控制位置修正量，`β` 控制速度修正量。有匹配观测时输出 `tracking: True`，短时缺少匹配时保留轨迹 ID 并输出 `tracking: False`。预测位置按 `position + velocity × T` 计算。

跟踪参数位于 `src/ft_detector/config/tracker.yaml`，实际运行值以该文件为准。

| 参数                     | 调参起点与选择依据                                           |
| ------------------------ | ------------------------------------------------------------ |
| `alpha`                  | `0.60` 起步，让位置及时向当前观测修正，同时保留部分模型预测。 |
| `beta`                   | `0.05` 起步，让速度缓慢修正，减轻单帧 PnP 抖动对速度的影响。 |
| `association_distance_m` | `0.40 m` 起步，取考核建议范围 `0.3–0.5 m` 内的中间值。门限给测量误差和短时预测偏差留出余量，同时约束相邻装甲板之间的误关联。 |
| `lost_timeout_s`         | `0.50 s`。允许短时漏检，超过门限结束轨迹，之后重新捕获时分配新 ID。 |
| `prediction_time_s`      | `0.10 s`。用来计算 `/ft/track` 中的 `position_predict` 和 RViz 青球的位置。 |

在 `blue_1.bag` 的输出中，轨迹 `854` 最后一次匹配后连续输出了 42 条 `False`，最后一条出现在 `0.482 s`。在 `0.633 s` 重新匹配到观测时建立轨迹 `855`。这些时间均从旧轨迹的最后一条 `True` 起算。

## 调参记录

1.在用blue_1包进行调试时，镜头里出现了窗户外的污染光源

`min_x_gap_ratio` 调到 `1.60`，过程中我一点点调高下限，发现到1.6左右已经能排除x_gap_ratio筛查不彻底出现的污染

2.在同时出现两块装甲板的帧中，很多帧把两块不同装甲板的相邻两个灯条判断为一个装甲板

`max_y_offset_ratio` 从 `0.50` 下调测试效果，分别观察了0.40 、0.30 、0.18, 最终保留起效并且不影响其他检测的0.30

## 已知问题

### 地面倒影误检

回放 `red_4.bag` 时，部分地面倒影会通过 HSV、轮廓筛选和灯条配对，形成误检框。机器人前后移动时，真灯条和倒影在图像中的位置随之变化，固定分界线有漏检风险。

讨论过根据每帧车身位置更新检测区域，以及根据候选装甲板的离地高度过滤倒影。前者需要验证车身在远距离和低亮度下能否稳定定位，后者需要补充相机相对地面的标定和灯条的离地高度范围。这两种方案作为后续改进方向。

### 远距离和侧身漏检

远距离的真灯条在图像里面积较小，容易被最小轮廓面积门限过滤。侧身时，大小板的间距比例可能重叠，偶尔出现大小标签误判或跨板配对。

**以上两个问题已经通过调参尽量减小，但还是无法彻底去除**