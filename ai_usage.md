本次考核我用了GPT-6.2 Sol 来指导开发和deepseek网页版来学习概念、语法

## deepseek：

```
# ROS 订阅与发布通信机制学习笔记

## 1. RPC 与 TCP 的作用

- **RCP 是笔误**，应为 **RPC**（Remote Procedure Call，远程过程调用）。
- **RPC**：负责连接建立前的协商。订阅者通过 Master 拿到发布者地址，通过 RPC 向发布者请求连接，协商传输协议。
- **TCP**：负责实际的数据传输。协商成功后，双方建立 TCP 连接，话题数据（Message）通过 TCP 持续传输。
- **补充**：ROS 话题传输默认用 TCPROS（基于 TCP，保证可靠），也可改用 UDPROS（实时性高，适合遥控）。

## 2. 发布者与订阅者如何建立联系

- **核心在于“话题名称”在 Master 处的匹配**。
- **流程**：
  1. 双方分别向 Master 注册发布/订阅话题。
  2. Master 匹配话题名称，通知订阅者有发布者，并给出地址。
  3. 订阅者主动通过 RPC 向发布者请求连接。
- 如果话题名字不匹配，Master 不会促成连接。

## 3. `advertise` 和 `subscribe` 是什么

- **`advertise`**：`ros::NodeHandle` 的方法，创建发布者（返回 `ros::Publisher`），需指定话题名、消息类型和发送队列长度。
- **`subscribe`**：`ros::NodeHandle` 的方法，创建订阅者（返回 `ros::Subscriber`），需指定话题名、接收队列长度和回调函数。

## 4. `nh.subscribe` 和回调函数

- **`nh.subscribe`**：创建并返回 `ros::Subscriber` 对象，向 Master 注册订阅请求，收到消息时自动调用绑定的回调函数。
- **回调函数（如 `chatterCallback`）**：是用户自己写的普通函数，当收到消息时由 ROS 自动调用。参数类型必须与消息类型匹配。

## 5. `ros::NodeHandle nh;` 的作用

- **NodeHandle 是节点的“通信入口/句柄”**，用来向 Master 注册发布者、订阅者，管理命名空间，访问参数服务器。
- **`NodeHandle` 是类型，`nh` 是变量名**。
- **一个 `nh` 可以注册多个订阅者/发布者**。只有需要不同的命名空间时才需创建多个 NodeHandle。
- 节点不是靠 `nh` 获得身份，而是靠 `nh.subscribe` 注册获得订阅者身份。

## 6. 接收队列长度

- **单位是消息的条数**，非字节数。
- 文本消息：单条小，通常只受队列条数限制。
- 图片消息：单条大，除了队列条数，底层还有字节缓冲区 `buff_size` 限制。实时处理建议 `queue_size=1` 并调大 `buff_size`。

## 7. `advertise` 的写法

- 格式与 `subscribe` 类似，返回 `ros::Publisher`，不需要回调函数，需显式指定消息类型。
- 发布消息时用 `pub.publish(msg)`。
- 图片等大消息，发布端队列也建议设小（如 1）。

## 8. 回调函数与 `sub` 的关系

- **回调函数不是由 `sub` 调用的**。
- `nh.subscribe` 把回调函数注册给 ROS，ROS 底层回调线程在消息到达时调用回调函数。
- `sub` 只是订阅关系的**句柄/凭证**。

## 9. 句柄是什么

- 句柄是你与底层系统交互的**凭据/入口**。
- `sub` 代表订阅关系，不负责执行回调，消息不在 `sub` 里。
- `nh` 是节点与 Master 交互的句柄，`sub` 是订阅关系的句柄，`pub` 是发布关系的句柄。

## 10. 订阅消息的存储与处理

- `Subscriber` 不保存消息内容。
- 消息暂存在**接收队列**中，由回调线程取出后通过**回调函数参数**传给用户。
- 两种处理模式：
  1. **回调里直接处理**（适合实时、轻量逻辑）。
  2. **回调里只存，主循环再取用**（适合复杂计算、多传感器同步，需加锁）。

## 11. Master 可以关闭的含义

- **ROS Master 只在“牵线搭桥”阶段起作用**，一旦发布者和订阅者建立好 TCP 直连，数据传输不再依赖 Master。
- 已建立的连接不受 Master 关闭影响，但**新的**连接建立仍需要 Master 在线。

## 12. `auto` 和 `ImageTransport`

- **`auto`**：C++ 类型推导关键字，让编译器根据右侧表达式推导变量类型，不是没有类型。
- **`ImageTransport`**：图像传输专用封装。基于 `NodeHandle` 构造，支持 `raw`、`compressed` 等多种传输格式协商，底层仍依赖 `NodeHandle` 注册。

## 13. `nh` 在普通 pub/sub 和 ImageTransport 中的使用区别

- 普通 pub/sub：直接调用 `nh.subscribe(...)` 或 `nh.advertise(...)`。
- `ImageTransport`：把 `nh` 作为构造参数传入，内部持有并使用它去注册。

## 14. `transport` 对象的本质

- **不代表节点**，而是节点内部的**图像传输专用管理器**。
- 面向的是 `image_transport` 的**传输插件体系**，不是直接面向 Master。
- 需要 `nh` 是因为最终注册话题、建立 TCP 连接仍靠节点句柄。

## 15. `msg.data = "hello"` 的含义

- C++ 语法，访问对象的成员变量并赋值。
- `msg` 是 `std_msgs::String` 对象，`data` 是其内部成员变量。
- `pub.publish(msg)` 是将装好数据的整体对象发送出去。

## 16. TCP 连接在哪里建立

- 不在代码中直接体现，由 ROS 底层自动完成。
- `advertise` 只负责注册。
- 真正触发连接是在有订阅者匹配后，调用 `pub.publish(msg)` 时，底层自动建立连接并传输。

## 17. `ros::Rate` 的作用与用法

- 控制循环频率。
- 用法：`ros::Rate rate(10);` 创建对象，循环末尾 `rate.sleep();`。
- 不加 `rate.sleep()` 会导致 CPU 满载、疯狂发消息、撑爆队列。

## 18. ROS API 与大模型 API 的区别

- **ROS API**：本地 C++/Python 库的函数和类（如 `nh.subscribe`），本地调用，无需公网，免费，执行极快，用于控制机器人。
- **大模型 API**：远程 HTTP 网络服务，需联网，通常按 Token 收费，执行较慢，用于处理 AI 任务。
- 两者可结合，例如用大模型理解意图，再通过 ROS API 控制机械臂。

## 19. `rvec` 和 `tvec`

- 描述物体相对于相机的 3D 位姿（从物体坐标系到相机坐标系的变换）。
- **`rvec`**：旋转向量，方向代表旋转轴，长度代表角度（弧度）。
- **`tvec`**：平移向量，物体原点在相机坐标系下的 (X, Y, Z) 位置。

## 20. 时间戳（Timestamp）

- 数据产生或获取的时间标签，底层格式为 `ros::Time`（sec + nsec）。

- **用途**：多传感器融合对齐、tf 坐标变换历史查询、rosbag 数据回放。

- **注意**：需区分系统时间（Wall Time）和仿真时间（ROS Time / `use_sim_time`）。

- ### 常见位置：`msg->header.stamp`。


```





## GPT：

> 你好，我是一名大学生，正在参加我们学校robomaster战队视觉组的入队考核，我们考核需要独立完成一个项目，我使用的系统是ubuntu26.0，在docker上跑ros，稍后我会将考核文件发给你，我需要你从拆解任务、理清注意要点、梳理任务先后顺序，一步步带我往下，直到最终跑通完成项目，在这个过程中需要解答我的问题，帮助我理解新知识新内容，你可以做到吗

可以。你把考核文件发来，我们从读题开始，一步步推进到在你的 Docker + ROS 环境里跑通项目，并按考核要求逐项验收。

1. **读题和拆解**：明确要实现什么、提交什么、怎么验收。找出容易遗漏的约束，把任务按依赖关系排好。
2. **确认环境**：根据题目核对宿主机和容器的 Ubuntu 版本、ROS 发行版、依赖，以及摄像头或录制数据的接入方式。
3. **分步实现和调试**：先跑通最小链路，再逐项加功能。每一步我会说明要做什么、为什么现在做、看到什么输出才算通过。遇到报错，你把命令和输出贴过来，我们一起定位。
4. **最终验收**：从容器启动开始复跑完整流程，对照题目检查结果，并整理你能讲清楚的实现思路和调试过程。

考核要求独立完成，我们就以你动手实现为主。我会帮你理清思路、解释原理、审阅代码和排查问题，让你最后能自己复现，也能解释每个关键选择。

先把**考核原文**发来就行。如果有配套仓库、数据集或评分标准，也可以一起发。环境细节等看完题目再核对。

> 我先把文档发给你，后续还有数据集等其他内容等需要用到了再上传

<details><summary>2 previous messages</summary>

> 我先读考核 PDF，把必做项、验收标准和任务顺序梳理清楚，再标出第一步需要用到哪些材料。
>
> <details><summary>Ran 4 commands</summary>
>
> - Ran `command -v pdftotext; command -v pdftoppm; pwd`
> - Ran `pdfinfo '/workspace/attachments/f74e8fcb-cb5f-46c5-91cc-d300c8461ffd/视觉组最终考核.pdf'`
> - Ran `pdftotext -layout '/workspace/attachments/f74e8fcb-cb5f-46c5-91cc-d300c8461ffd/视觉组最终考核.pdf' -`
> - Ran `python - <<'PY'
> import subprocess
> p='/workspace/attachments/f74e8fcb-cb5f-46c5-91cc-d300c8461ffd/视觉组最终考核.pdf'
> for n in range(1,10):
>     s=subprocess.check_output(['pdftotext','-f',str(n),'-l',str(n),'-layout',p,'-'], text=True)
>     lines=[l.strip() for l in s.splitlines() if l.strip()]
>     print(n, ' | '.join(lines[:2]))
>     for idx,l in enumerate(lines):
>         if '截止时间' in l or '月 29' in l:
>             print(' | '.join(lines[max(0,idx-1):idx+3]))
> PY`
>
> </details>
> </details>

我读完了《视觉组最终考核》。建议先把 **70 分的必做链路**跑通，再决定做哪些进阶项。现在只需要确认 Docker 里的 ROS 环境，数据集等到回放这一步再用。

## 按这个顺序做

| 顺序 | 要做的事               | 做到什么算过关                                               |
| ---- | ---------------------- | ------------------------------------------------------------ |
| 1    | 环境和图像接入         | 容器能编译 catkin 包、回放普通 bag、读取 `camera_info`，并在 rqt 里看到 `/ft/debug/image`。 |
| 2    | OpenCV 装甲板识别      | 先用一段录像跑通单色识别，再覆盖红蓝、大小装甲板和同帧多目标。调试图能看出哪些灯条配成了装甲板。 |
| 3    | PnP、TF 和检测消息     | `/ft/detection` 有合理的位姿，RViz 能看到 TF，投影回图像的坐标轴跟着装甲板转。 |
| 4    | 单目标跟踪和预测可视化 | `/ft/track` 有数据，短时漏检可以维持轨迹，超时后能重新捕获，RViz 能看到预测位置。 |
| 5    | 集成验收和提交         | 一条 `roslaunch` 启动基础链路，动态调参实时生效，录制 2–3 分钟演示，并整理 README、`ai_usage.md`、Git tag 和提交压缩包。 |

有三个容易返工的地方，第一版就值得留意。

- **图像时间戳一路传下去。** 检测、TF、调试图和跟踪都要使用输入图像的时间戳。跟踪的 `dt` 也用相邻图像的时间差。
- **识别参数从开始就放进 YAML。** 先让 launch 能加载，等识别跑通后再接 `dynamic_reconfigure`。做 PnP 时，四个像素点的顺序和物体点的尺寸定义要对应，发布位置统一用米。
- **从第一步就留下开发记录。** 每跑通一小段就提交一次，顺手记下验证结果和 AI 帮了什么。现场验收会问数据流、坐标系、参数含义和失败原因。文档给出的邮件截止时间是 **2026 年 11 月 29 日 23:59（北京时间）**，压缩包应与远程 `vision-final-test-submit` tag 对应同一提交。

## 现在只做第一步：确认环境

考核推荐的组合是**容器内 Ubuntu 20.04 + ROS Noetic + OpenCV 4.x**。宿主机可以继续用你现在的 Ubuntu。先看已有容器，确认能否复用。

在**宿主机**终端执行：

```bash
docker ps -a --format 'table {{.Names}}\t{{.Image}}\t{{.Status}}'
```

如果你的 ROS 容器正在运行，在**容器内**执行：

```bash
cat /etc/os-release
ls /opt/ros
printenv ROS_DISTRO
command -v roscore rosbag catkin_make
```

把输出贴过来即可。即使有命令没有输出，也先把现状发来，我会据此给你下一步。等到回放阶段，第一段用普通的 `blue_1.bag` 就够了。PDF 明确要求队内私有 bag 和真值不得外传，所以这类文件留在你电脑上，我们用本机的 `rosbag info` 和终端输出推进。

> ❯ docker ps -a --format 'table {{.Names}}\t{{.Image}}\t{{.Status}}'\
> NAMES                IMAGE                          STATUS\
> ros_noetic_env       osrf/ros:noetic-desktop-full   Exited (0) 3 weeks ago\
> condescending_saha   hello-world                    Exited (0) 4 weeks ago\

`ros_noetic_env` 已经存在，镜像是 `osrf/ros:noetic-desktop-full`，与考核推荐的 ROS Noetic 一致。`Exited (0)` 表示容器目前已停止，上一次退出码是 0。我们先启动它，确认 ROS 工具和项目目录挂载。

**1. 在 Ubuntu 宿主机终端执行**

```bash
docker inspect --format '{{range .Mounts}}{{println .Source "->" .Destination}}{{end}}' ros_noetic_env
docker start ros_noetic_env
docker exec -it ros_noetic_env bash
```

第一条会列出宿主机目录与容器目录的对应关系。把这段输出留一下，下一步用它确定 catkin 工作区和代码仓库放在哪里。如果没有输出，就记作「没有挂载」。

**2. 进入容器后执行**

```bash
source /opt/ros/noetic/setup.bash
cat /etc/os-release
rosversion -d
command -v roscore rosbag catkin_make
pkg-config --modversion opencv4
```

预期看到容器内是 **Ubuntu 20.04**，`rosversion -d` 输出 `noetic`，三个 ROS 命令都有路径，OpenCV 版本是 `4.x`。`source` 成功时通常没有输出。

把**挂载结果和容器内的输出**贴过来。如果 `docker exec` 提示容器没有运行，就在宿主机执行 `docker logs --tail 30 ros_noetic_env`，把报错和日志一起贴过来。这一步还不用准备 bag。

> NAME="Ubuntu"\
> VERSION="20.04.6 LTS (Focal Fossa)"\
> ID=ubuntu\
> ID_LIKE=debian\
> PRETTY_NAME="Ubuntu 20.04.6 LTS"\
> VERSION_ID="20.04"\
> HOME_URL="https\://www\.ubuntu.com/"\
> SUPPORT_URL="https\://help.ubuntu.com/"\
> BUG_REPORT_URL="https\://bugs.launchpad.net/ubuntu/"\
> PRIVACY_POLICY_URL="https\://www\.ubuntu.com/legal/terms-and-policies/privacy-policy"\
> VERSION_CODENAME=focal\
> UBUNTU_CODENAME=focal\
> root@LEGION:\~/ros_ws# rosversion -d\
> noetic\
> root@LEGION:\~/ros_ws# command -v roscore rosbag catkin_make\
> /opt/ros/noetic/bin/roscore\
> /opt/ros/noetic/bin/rosbag\
> /opt/ros/noetic/bin/catkin_make\
> root@LEGION:\~/ros_ws# pkg-config --modversion opencv4\
> \

容器已经确认是 **Ubuntu 20.04.6 + ROS Noetic**，`roscore`、`rosbag` 和 `catkin_make` 都在。现在还有两项要确认：OpenCV 开发包是否可用，以及 `~/ros_ws` 有没有映射到宿主机。

**在容器内**执行下面这组命令。上次 `pkg-config` 的输出是空白，这次会显示具体错误和退出码。

```bash
command -v pkg-config
pkg-config --print-errors --modversion opencv4
printf 'pkg-config exit=%s\n' "$?"
dpkg-query -W -f='${db:Status-Abbrev} ${Package} ${Version}\n' \
  libopencv-dev ros-noetic-cv-bridge ros-noetic-compressed-image-transport
```

如果 `libopencv-dev` 那行以 `ii` 开头且版本是 `4.x`，就说明 OpenCV 开发包已安装。若此时 `pkg-config` 仍报错，我们再检查它的查找路径。

**在宿主机另开一个终端**，查看现有挂载：

```bash
docker inspect --format '{{range .Mounts}}{{println .Source "->" .Destination}}{{end}}' ros_noetic_env
```

把这两段输出贴过来。挂载命令如果没有输出，告诉我「没有挂载」即可。如果普通版 `blue_1.bag` 已经能从容器里访问，也可以顺手对它运行 `rosbag info`，贴出 `topics:` 部分。下一步我们就用实际的话题名验证图像和相机参数能不能读到。

> root@LEGION:\~/ros_ws# command -v roscore rosbag catkin_make\
> /opt/ros/noetic/bin/roscore\
> /opt/ros/noetic/bin/rosbag\
> /opt/ros/noetic/bin/catkin_make\
> root@LEGION:\~/ros_ws# pkg-config --modversion opencv4\
> 4.2.0\
> root@LEGION:\~/ros_ws# command -v pkg-config\
> /usr/bin/pkg-config\
> root@LEGION:\~/ros_ws# pkg-config --print-errors --modversion opencv4\
> 4.2.0\
> root@LEGION:\~/ros_ws# printf 'pkg-config exit=%s\n' "$?"\
> pkg-config exit=0\
> root@LEGION:\~/ros_ws# dpkg-query -W -f='${db:Status-Abbrev} ${Package} ${Version}\n' \\\
> \>   libopencv-dev ros-noetic-cv-bridge ros-noetic-compressed-image-transport\

OpenCV 已确认可用，版本是 **4.2.0**，`pkg-config` 退出码为 `0`。现在可以进入第一段 bag 的检查。

**1. 在容器内确认图像依赖。** 你贴出的 `>` 是 Bash 的续行提示。如果终端还停在那里，按 `Ctrl+C` 回到正常提示符，然后逐行执行：

```bash
rospack find cv_bridge
rospack find compressed_image_transport
```

两条都输出包路径，就可以继续。前者负责 ROS 图像消息与 OpenCV 图像之间的转换，后者负责接收压缩图像。

**2. 用普通版 `blue_1.bag` 检查话题。** 如果容器已经能访问 bag，把下面的路径换成实际的**容器内路径**：

```bash
rosbag info "/容器内实际目录/blue_1.bag"
```

如果 bag 只在宿主机上，而且还没挂载数据目录，可以先在宿主机用 `docker cp` 临时复制一份到现有容器：

```bash
docker cp "/宿主机实际目录/blue_1.bag" ros_noetic_env:/tmp/blue_1.bag
```

然后在容器内执行 `rosbag info /tmp/blue_1.bag`。这一步只读 bag 的信息，**不用启动 `roscore`**。

把两条 `rospack` 的结果和 `rosbag info` 的 **`topics:` 部分**贴过来就行。我们要核对图像话题是否为 `sensor_msgs/CompressedImage`、相机参数话题是否为 `sensor_msgs/CameraInfo`。如果你已经查到 `~/ros_ws` 对应的宿主机挂载路径，也一起带上，建包时会用到。

> 等等，我先给你看看挂载有没有问题❯ docker inspect --format '{{range .Mounts}}{{println .Source "->" .Destination}}{{end}}' ros_noetic_env\
> /dev -> /dev\
> /home/nick/ros_ws -> /root/ros_ws\
> /tmp/.X11-unix -> /tmp/.X11-unix\

**工作区挂载路径对得上。** 宿主机的 `/home/nick/ros_ws` 对应容器里的 `/root/ros_ws`，也就是你终端里显示的 `~/ros_ws`。后面可以在宿主机编辑代码、做 Git 提交，在容器里用 `catkin_make` 编译同一份代码。

你刚才的命令只显示了路径。如果要确认工作区可写，可以在宿主机执行：

```bash
docker inspect --format '{{range .Mounts}}{{println .Destination .RW}}{{end}}' ros_noetic_env
```

看到 `/root/ros_ws true` 就表示 Docker 将它以读写方式挂载。容器终端当前是 `root`，在容器里新建的源码可能归 `root` 所有，所以源码优先在宿主机创建。

`/tmp/.X11-unix` 也已经挂载。等打开 rqt 时，再验证 `DISPLAY` 和图形权限。我们先停在挂载确认这一步。

> 你刚刚说现在可以进入第一段 bag 的检查，请问这一步重点检查什么信息，如果可以的话在我们的对话中出现新概念请你给我解释一下，并且跟我说一下和其他的关联

可以。以后第一次遇到新概念，我会说清楚**它是什么、现在为什么用它、它跟前后步骤有什么关系**。我们就从 bag 开始。

### 现在检查 bag 是在重点检查什么信息？

这一步用 **`rosbag info` 看录制文件的目录**，核对它实际有哪些话题、每条话题是什么消息类型、录了多少条消息。话题名决定我们的程序**从哪里接数据**，消息类型决定程序**按什么格式读数据**。先核对这两项，写接收程序时就有依据。

接下来的顺序是：

1. `rosbag info` 查看文件里录了什么。
2. `rosbag play` 回放，把图像和相机参数发回各自的话题。
3. 你的程序**订阅**话题，也就是持续接收上面发来的消息。第一轮只验证能收到相机参数、能解码图像并显示出来。

刚才确认的 **Docker 挂载**也和这一步直接相关。比如你把 bag 放在宿主机的 `/home/nick/ros_ws/bags/blue_1.bag`，容器里就能用 `/root/ros_ws/bags/blue_1.bag` 访问同一个文件。`rosbag info` 在容器内执行，所以传给它的是后面这个路径。

> 请给我讲讲需要里的这些内容，分别是什么，作用是什么cv_bridge 、\
> image_transport （含 compressed 插件）、 tf2 、 dynamic_reconfigure 、 rqt 、 rviz 、\
> rosbag 。

这份清单覆盖了项目的几个环节。`rosbag` 提供录好的输入，`image_transport` 和 `cv_bridge` 把图像送进 OpenCV，`tf2` 管理坐标系之间的关系，`dynamic_reconfigure` 负责运行时调参，`rqt` 和 `RViz` 帮你检查结果。

## 读入图像

| 名称              | 是什么                                                       | 在考核里怎么用                                               |
| ----------------- | ------------------------------------------------------------ | ------------------------------------------------------------ |
| `rosbag`          | ROS 1 的消息录制和回放工具。`.bag` 是它读写的文件。          | `rosbag info` 查看录了哪些话题，`rosbag play` 把相机图像和 `camera_info` 发回 ROS。你的程序可以反复处理同一段录像。 |
| `image_transport` | ROS 的图像传输接口。它通过**插件**支持不同的传输方式，例如原始图像 `raw` 和压缩图像 `compressed`。 | 程序订阅基础话题 `/hk_camera/image_raw`，选择 `compressed` 方式后，插件会接收 `/hk_camera/image_raw/compressed` 上的数据并解码。解码后的图像会交给你的程序。 |
| `cv_bridge`       | ROS 图像消息和 OpenCV 图像之间的转换库。`cv::Mat` 是 OpenCV 用来表示图像像素的数据结构。 | 把解码后的 ROS 图像交给 `cv_bridge`，得到 OpenCV 可以处理的 `cv::Mat`。处理完后，也可以把画好标记的图转回 ROS 消息，发布到 `/ft/debug/image`。 |

以一帧图像为例，数据会这样走：

```text
bag 回放 → 压缩图像消息 → compressed 插件解码
         → ROS 图像消息 → cv_bridge 转换 → OpenCV 处理
```

这里最容易混淆的是中间两步。**解码**把压缩字节恢复成像素，**转换**把这些像素交给 OpenCV 使用。

## 查看结果、调参和处理坐标系

| 名称                  | 是什么                                                       | 在考核里怎么用                                               |
| --------------------- | ------------------------------------------------------------ | ------------------------------------------------------------ |
| `rqt`                 | ROS 的图形工具框架，可以打开不同的插件。                     | `rqt_image_view` 看 `/ft/debug/image` 上的二维画面，`rqt_reconfigure` 用来拖滑块调参数，`rqt_graph` 看各个程序和话题怎么连起来。 |
| `dynamic_reconfigure` | 让运行中的 ROS 程序接收参数更新的机制。                      | YAML 提供启动时的参数。程序运行后，你可以在 `rqt_reconfigure` 里调整颜色阈值或最小轮廓面积，程序收到新值后，就能在 `rqt_image_view` 里观察识别效果。 |
| `tf2`                 | ROS 用来管理**坐标系之间的平移和旋转**的库。坐标系规定原点在哪、各条轴朝哪。 | 位姿计算得出装甲板相对相机的位置和朝向后，程序可以发布 `相机坐标系 → 装甲板坐标系` 的变换。RViz 据此知道该把装甲板的三根轴画在哪里。 |
| `RViz`                | ROS 的三维可视化工具。                                       | 看相机和装甲板的坐标轴，以及跟踪时发布的三维位置标记。想检查像素上的框有没有画对，用 `rqt`。想检查空间中的位置和朝向，用 `RViz`。 |

> 你前面叫我检查bag时说“如果 bag 只在宿主机上”，这里我不太理解，我已经把附件里的所有bag文件都下载下来了，下在我的电脑上，你的话意思是不是说，我现在的电脑ubuntu系统是宿主机，文件在它上面，容器如果要用，还得专门设置载入一下才可以，那如果我用外接硬盘属于什么

对，你理解得对。**你电脑上运行的 Ubuntu 是宿主机**，下载的 `.bag` 文件首先在宿主机上。Docker 容器有自己的目录视图，要让容器读到宿主机上的文件，需要让文件出现在容器能访问的路径里。你已经有一条这样的共享路径，所以这次可以直接利用它。

### 你已经有的挂载怎么用？

之前查到的 `/home/nick/ros_ws -> /root/ros_ws`，就是一个 **Docker 目录挂载**。它让宿主机上的一个目录在容器里也能访问。两边的路径不同，指向的是同一份文件。

| 在哪里操作    | 同一个 bag 的路径                   |
| ------------- | ----------------------------------- |
| 宿主机 Ubuntu | `/home/nick/ros_ws/bags/blue_1.bag` |
| Docker 容器内 | `/root/ros_ws/bags/blue_1.bag`      |

如果 bag 现在在宿主机的「下载」目录里，你可以先用文件管理器把普通版 `blue_1.bag` 复制到 `/home/nick/ros_ws/bags/`。放进这个共享目录后，容器马上就能看到它，**无需重启容器**。

### 外接硬盘算什么？

外接硬盘插在电脑上，就属于**宿主机可访问的存储设备**。这里有两个层次的「挂载」：

1. **Ubuntu 挂载硬盘**，让宿主机能通过目录访问盘里的文件，例如 `/media/nick/移动硬盘/`。
2. **Docker 挂载目录**，让容器也能通过自己的路径访问宿主机上的某个目录。你目前共享的是 `ros_ws`。如果想让容器直接读外接硬盘上的 bag，可以在创建容器时把硬盘里的数据目录额外挂载进去，设为只读也足够回放。

现在最省事的是**只复制第一份 `blue_1.bag` 到已共享的 `bags/` 目录**。然后在容器内执行下面这条，它会列出这份 bag 里的话题和消息类型：

```bash
rosbag info /root/ros_ws/bags/blue_1.bag
```

> root@LEGION:\~/ros_ws# rosbag info /root/ros_ws/bags/blue_1.bag\
> path:        /root/ros_ws/bags/blue_1.bag\
> version:     2.0\
> duration:    44.7s\
> start:       May 01 2026 05:09:57.62 (1777612197.62)\
> end:         May 01 2026 05:10:42.36 (1777612242.36)\
> size:        372.6 MB\
> messages:    79355\
> compression: none [483/483 chunks]\
> types:       sensor_msgs/CameraInfo      [c9a58c1b0b154e0e6da7578cb991d214]\
> &#x20;            sensor_msgs/CompressedImage [8f7a12909da2c9d3332d540a0977563f]\
> &#x20;            tf2_msgs/TFMessage          [94810edda583a504dfda3829e70d7eec]\
> topics:      /hk_camera/camera_info             7224 msgs    : sensor_msgs/CameraInfo     \
> &#x20;            /hk_camera/image_raw/compressed    7224 msgs    : sensor_msgs/CompressedImage\
> &#x20;            /tf                               56901 msgs    : tf2_msgs/TFMessage         \
> &#x20;            /tf_static                         8006 msgs    : tf2_msgs/TFMessage\

这份 `blue_1.bag` 检查通过。**容器已经能从共享目录读到文件，两条相机话题也和考核文档一致。** 大约 44.7 秒里录了 7,224 帧压缩图像和 7,224 条相机参数消息。

输出里的 `compression: none` 指 **bag 文件存储时没有再做一层压缩**。图像话题的类型是 `sensor_msgs/CompressedImage`，说明每帧图像本身仍然是压缩的。后面会由 `image_transport` 的插件解码。

## 下一步：验证回放后能收到消息

刚才的 `rosbag info` 是查看文件目录。现在用 `rosbag play` 把数据发出来，再用 `rostopic echo` 临时接收一条消息。这和以后你写的图像节点是同一个思路：先确定回放端能发，再验证接收端能收到。

下面开三个终端，**都进入同一个 `ros_noetic_env` 容器**。新开的宿主机终端用 `docker exec -it ros_noetic_env bash` 进入容器。

**终端 1 · 启动 ROS Master**

```bash
source /opt/ros/noetic/setup.bash
roscore
```

ROS Master 帮助发布者和订阅者找到彼此。让这个终端保持运行。

**终端 2 · 循环回放两条相机话题**

```bash
source /opt/ros/noetic/setup.bash
rosparam set /use_sim_time true
rosbag play --clock -l /root/ros_ws/bags/blue_1.bag --topics /hk_camera/image_raw/compressed /hk_camera/camera_info
```

`-l` 让录像播完后重头播放，方便你切到另一个终端。`--clock` 发布回放时钟，`/use_sim_time` 让 ROS 程序用这个时钟。**每条图像消息还有自己的时间戳**，后面发布处理结果时，要保留的是那一帧图像消息里的时间戳。

**终端 3 · 各接收一条消息**

```bash
source /opt/ros/noetic/setup.bash
rostopic echo -n 1 /hk_camera/camera_info
rostopic echo -n 1 /hk_camera/image_raw/compressed/header
```

`-n 1` 表示收到一条就退出。第一条看相机参数里的 `width`、`height`、`K` 和 `D`，其中 `K` 是相机内参矩阵，`D` 是镜头畸变系数。第二条只看图像的 `header`，也就是包含时间戳 `stamp` 和相机坐标系名称 `frame_id` 的消息头。

**两条命令都能打印结果，这一步就通过。** 把相机参数的 `width`、`height`、`K`、`D` 和图像的 `header` 贴过来。下一步我们让程序接收并解码这同一条图像流。

> header: \
> &#x20; seq: 79060\
> &#x20; stamp: \
> &#x20;   secs: 1777612219\
> &#x20;   nsecs: 557744098\
> &#x20; frame_id: "camera_optical_frame"\
> height: 1080\
> width: 1440\
> distortion_model: "plumb_bob"\
> D: [-0.079653, 0.091696, -0.000245, 0.000162, 0.0]\
> K: [1796.20338, 0.0, 692.16655, 0.0, 1792.4876, 583.05647, 0.0, 0.0, 1.0]\
> R: [1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0]\
> P: [1775.87927, 0.0, 691.36883, 0.0, 0.0, 1778.97961, 582.89637, 0.0, 0.0, 0.0, 1.0, 0.0]\
> binning_x: 0\
> binning_y: 0\
> roi: \
> &#x20; x_offset: 0\
> &#x20; y_offset: 0\
> &#x20; height: 0\
> &#x20; width: 0\
> &#x20; do_rectify: False\
> \---\
> root@LEGION:\~/ros_ws# rostopic echo -n 1 /hk_camera/image_raw/compressed/header

**相机参数已经接收成功。** 这份 `CameraInfo` 对应的是宽 **1440**、高 **1080** 的图像，坐标系叫 `camera_optical_frame`。你贴出的内容停在第二条命令，还没看到图像消息的 `header`，所以接下来只需把图像这一路确认完。

这份输出后面最常用的是两个字段：

- **`K` 是相机内参矩阵。** 它包含以像素为单位的焦距和主点位置，用来描述相机如何把空间中的点投影到图像上。
- **`D` 是镜头畸变系数。** `plumb_bob` 是这台相机采用的畸变模型名称。后面用原始图像里的像素点估算位姿时，程序会从 `CameraInfo` 读取 `K` 和 `D`。

### 确认图像消息

如果第二条命令已经打印了 `header`，直接贴出来就行。如果还在等，按 `Ctrl+C`，保持回放终端运行，然后在检查终端执行：

```bash
rostopic info /hk_camera/image_raw/compressed
rostopic echo -n 1 --noarr /hk_camera/image_raw/compressed
```

`rostopic info` 能看到**此刻谁在发布**这个话题。`--noarr` 会省略图像字节数组，只留下方便查看的字段，比如 `header` 和 `format`。这次直接检查完整的图像消息话题。

看到图像的 `stamp` 和 `frame_id`，就说明图像也能收到。两条 `echo` 是分别取样的，时间戳不同很正常。把图像的 `header` 和 `format` 贴过来，就可以进入第一个接收和解码图像的 ROS 节点。

> root@LEGION:\~/ros_ws# rostopic echo -n 1 /hk_camera/image_raw/compressed/header\
> seq: 51431\
> stamp: \
> &#x20; secs: 1777612236\
> &#x20; nsecs: 775781654\
> frame_id: "camera_optical_frame"\
> \---\

**回放检查通过。** 图像和 `CameraInfo` 都收到了，两者的 `frame_id` 都是 `camera_optical_frame`。现在来写第一个 ROS **节点**。节点就是一个加入 ROS 通信的程序，这个节点的第一版只做一件事：**把 bag 里的图像解码成 OpenCV 能读取的画面，再原样发到 `/ft/debug/image`。**

## 1. 在宿主机创建包

在 **Ubuntu 宿主机**执行。源码归你的宿主机用户所有，容器通过已经确认的挂载读取它。

```bash
mkdir -p ~/ros_ws/src/ft_detector/src
cd ~/ros_ws/src/ft_detector
```

用编辑器在当前目录创建 `package.xml`：

```xml
<?xml version="1.0"?>
<package format="2">
  <name>ft_detector</name>
  <version>0.0.1</version>
  <description>RoboMaster vision assessment detector</description>
  <maintainer email="nick@example.com">nick</maintainer>
  <license>TODO</license>

  <buildtool_depend>catkin</buildtool_depend>
  <depend>roscpp</depend>
  <depend>sensor_msgs</depend>
  <depend>image_transport</depend>
  <depend>cv_bridge</depend>
  <exec_depend>compressed_image_transport</exec_depend>
</package>
```

这里的邮箱和许可证是占位信息。`roscpp` 是 ROS 1 的 C++ 客户端库，提供启动节点等接口。`compressed_image_transport` 写成**运行依赖**，因为节点启动后才会加载这个插件。

同一目录创建 `CMakeLists.txt`：

```cmake
cmake_minimum_required(VERSION 3.0.2)
project(ft_detector)

find_package(catkin REQUIRED COMPONENTS
  roscpp
  sensor_msgs
  image_transport
  cv_bridge
)

catkin_package()

add_executable(ft_image_input src/image_input.cpp)
target_include_directories(ft_image_input PRIVATE ${catkin_INCLUDE_DIRS})
target_link_libraries(ft_image_input ${catkin_LIBRARIES})
```

`add_executable` 指定要把哪个 `.cpp` 编译成可执行程序。`target_link_libraries` 把程序和它调用的 ROS 库连起来。

## 2. 写最小图像节点

在包内创建 `src/image_input.cpp`：

```cpp
#include <cv_bridge/cv_bridge.h>
#include <image_transport/image_transport.h>
#include <ros/ros.h>
#include <sensor_msgs/Image.h>

int main(int argc, char** argv) {
  ros::init(argc, argv, "ft_image_input");
  ros::NodeHandle node;
  image_transport::ImageTransport transport(node);

  const auto debug_pub = transport.advertise("/ft/debug/image", 1);

  const auto on_image = [&debug_pub](const sensor_msgs::ImageConstPtr& msg) {
    try {
      const auto image = cv_bridge::toCvShare(msg);
      ROS_INFO_STREAM_ONCE("OpenCV image: "
                           << image->image.cols << " x " << image->image.rows
                           << ", frame_id=" << msg->header.frame_id);
      debug_pub.publish(msg);
    } catch (const cv_bridge::Exception& error) {
      ROS_ERROR_STREAM_THROTTLE(2.0, error.what());
    }
  };

  const auto image_sub = transport.subscribe(
      "image_in", 1, on_image, ros::VoidPtr(),
      image_transport::TransportHints("compressed"));

  ros::spin();
  return 0;
}
```

读这段代码时，先抓住三个地方：

- **`on_image` 是回调。** 每收到一帧，ROS 就调用它一次。`ros::spin()` 让节点持续等待并处理这些消息。订阅队列长度设为 `1`，避免来不及处理时积压很多旧帧。
- **`compressed` 和 `toCvShare` 各做一步。** 插件先解码压缩图像，回调拿到的是解码后的 ROS 图像消息。`toCvShare` 再把像素交给 OpenCV，日志里的 `cols` 和 `rows` 就是 OpenCV 读到的宽和高。
- **调试图直接发布 `msg`。** 这一版原样转发，所以保留了那帧图像的 `stamp` 和 `frame_id`。以后在画面上加标记时，仍要把原始消息头带上。

## 3. 在容器里编译、运行和验证

保持 `roscore` 和 `rosbag play` 运行。在**容器内**另一个终端执行：

```bash
source /opt/ros/noetic/setup.bash
cd /root/ros_ws
catkin_make
```

编译成功后，在同一个终端执行：

```bash
source devel/setup.bash
rosrun ft_detector ft_image_input image_in:=/hk_camera/image_raw
```

`image_in:=...` 叫**话题重映射**，它把代码里写的输入名接到实际的相机话题。这里传的是基础话题 `/hk_camera/image_raw`，`compressed` 插件会接收它下面的 `/compressed` 话题。

**本轮通过标准**是节点打印 `OpenCV image: 1440 x 1080, frame_id=camera_optical_frame`，并且在另一个容器终端能收到输出消息头：

```bash
rostopic echo -n 1 /ft/debug/image/header
```

把节点日志和这条 `header` 的输出贴过来。若 `catkin_make` 报错，贴第一条实际报错及其附近几行。下一轮就在这个节点上加 `CameraInfo` 缓存，并用 rqt 看画面。

> 刚刚你给我写的“最小图像节点”，请重新生成带注释的版本，如果可以最好对应好题目里的要求，这样我才能学到东西而不是只会粘贴复制

可以。后面写代码时，我会在关键步骤旁标明**它在做什么、数据从哪来、对应题目的哪项要求**。下面是上一版 `image_input.cpp` 加上注释后的样子，代码逻辑保持原样。

## 带注释的最小图像节点

```cpp
#include <cv_bridge/cv_bridge.h>                  // ROS 图像与 OpenCV 图像的转换
#include <image_transport/image_transport.h>      // 图像订阅、发布和传输插件
#include <ros/ros.h>                             // ROS 1 节点初始化、日志和事件处理
#include <sensor_msgs/Image.h>                    // 解码后的 ROS 图像消息类型

int main(int argc, char** argv) {
  // 初始化节点，并读取命令行里的 ROS 参数，例如 image_in:=... 话题重映射。
  ros::init(argc, argv, "ft_image_input");

  // NodeHandle 是程序使用 ROS 功能的入口，可以通过它订阅话题、读取参数等。
  ros::NodeHandle node;
  image_transport::ImageTransport transport(node);

  // 对应题目「发布调试图」。advertise 声明这个节点会向该话题发图，
  // 具体哪一帧要发，由下面回调里的 publish 决定。发布队列长度是 1。
  const auto debug_pub = transport.advertise("/ft/debug/image", 1);

  // 定义图像回调。每当订阅收到一帧，ROS 就调用它，把那一帧交给 msg。
  // [&debug_pub] 让回调引用上面创建的发布者，因此回调里可以发布调试图。
  const auto on_image = [&debug_pub](const sensor_msgs::ImageConstPtr& msg) {
    try {
      // 对应题目「用 cv_bridge 转成 cv::Mat，尽量避免深拷贝」。
      // 此时 compressed 插件已经解码。toCvShare 在条件允许时共享像素内存，
      // 通过 image->image 就能以只读方式访问里面的 cv::Mat。
      const auto image = cv_bridge::toCvShare(msg);

      // 用 OpenCV 读到的宽、高确认转换成功。ONCE 表示只打印一次，
      // 这样每秒收到很多帧时，终端也不会被同一条日志刷满。
      ROS_INFO_STREAM_ONCE("OpenCV image: "
                           << image->image.cols << " x " << image->image.rows
                           << ", frame_id=" << msg->header.frame_id);

      // 这一版把解码后的图像原样发出去，保留输入的 stamp 和 frame_id。
      // 以后在图上画框时，新生成的图像消息也要带上这两个字段。
      debug_pub.publish(msg);
    } catch (const cv_bridge::Exception& error) {
      // 某帧转换出错时记录原因，后面的帧可以继续处理。
      // THROTTLE 对重复日志限频，单位是秒。
      ROS_ERROR_STREAM_THROTTLE(2.0, error.what());
    }
  };

  // 对应题目「订阅 compressed 图像，订阅队列不要太大」。
  // image_in 是代码里的输入名，运行时映射到 /hk_camera/image_raw。
  // compressed 插件接收它下面的 /compressed 话题，解码后调用 on_image。
  // 队列长度 1 让节点处理不过来时尽量保留较新的帧。
  // VoidPtr() 是这个订阅接口的可选对象跟踪参数，这里传空。
  const auto image_sub = transport.subscribe(
      "image_in", 1, on_image, ros::VoidPtr(),
      image_transport::TransportHints("compressed"));

  // image_sub 保存这条订阅。它在 main 里保持存活，
  // ros::spin() 则持续等待消息，并执行收到消息后的回调。
  ros::spin();
  return 0;
}
```

## 对照题目看这一版做到哪里

| 题目要求                                    | 这一版的实现和验证方式                                       |
| ------------------------------------------- | ------------------------------------------------------------ |
| 接收 compressed 图像并转成 `cv::Mat`        | `subscribe` 选择压缩插件，`toCvShare` 提供 `cv::Mat`。日志打印 `1440 x 1080` 就能验证 OpenCV 读到了图像。 |
| 保留 `header.stamp` 和 `header.frame_id`    | `publish(msg)` 转发解码后的图像消息，沿用输入的时间戳和坐标系。可以用 `rostopic echo -n 1 /ft/debug/image/header` 检查。 |
| 调试图发到 `/ft/debug/image`，用 rqt 看     | 这版已写好调试话题的发布。打开 `rqt_image_view` 并选中这个话题，实际看到画面才算完成这项验证。 |
| 订阅 `CameraInfo`，读取 `K`、`D` 和图像尺寸 | 前面用 `rostopic echo` 已确认 bag 会发布这些信息。下一步在节点里加**第二条订阅**，收到消息后保存一份，供后续图像处理使用。 |
| 话题和队列长度由 YAML 配置                  | 目前输入话题可以通过命令行重映射，队列长度暂填 `1`。接入 launch 和 YAML 时，再把这些设置放到配置里。 |

读第一版代码时，可以沿着一帧图像走一遍：**`subscribe` 接进来 → 插件解码 → `on_image` 拿到图像 → `toCvShare` 让 OpenCV 读取像素 → `publish` 把画面送到调试话题。** 下一步加 `CameraInfo` 时，你会看到同一个节点怎样同时接收两种消息，以及为什么图像和相机参数各需要一个回调。

> 你说节点里得写话题名，意思就是写节点里可以现场创一个话题对吧，那`debug_pub`是什么，一个节点程序内部的一个类吗，还是说它就是话题名，然后我的节点程序通过rosbag play从不同包里面读的msg话题是什么，名字是什么，是bag录制时定义的吗还是rosbag play程序编辑的

对，**节点可以在运行时登记一个新话题**。在你的代码里，执行 `advertise("/ft/debug/image", 1)` 时，节点告诉 ROS 自己会往这个名字发布图像。如果话题上已经有同类型的发布者，节点就会加入同一条话题。

### `debug_pub` 是什么？

把原来的 `auto` 换成明确的类型，就好理解了。

```cpp
const image_transport::Publisher debug_pub =
    transport.advertise("/ft/debug/image", 1);
```

- `image_transport::Publisher` 是**类名**。
- `debug_pub` 是这行代码创建的**对象的变量名**。
- `"/ft/debug/image"` 是这个发布者绑定的**话题名**。

所以 `debug_pub.publish(msg)` 的意思是：用 `debug_pub` 这个发布者，把 `msg` 发到它已绑定的 `/ft/debug/image`。你可以把变量改名为 `debug_image_publisher`，只要调用它的地方也一起改，ROS 里看到的话题仍然叫 `/ft/debug/image`。

### bag 回放的话题名从哪来？

**原始话题名来自录制时运行的程序。** 当时相机程序在 `/hk_camera/image_raw/compressed` 发布图像，在 `/hk_camera/camera_info` 发布相机参数。录制工具把**话题名和消息一起**存进了 `blue_1.bag`。你之前用 `rosbag info` 看到的就是这些记录。

`rosbag play` 读取 `.bag` 文件，默认按**录制时的名字**重新发布。我们命令里的 `--topics` 只是挑选要回放的那两条。你的节点接收的是 ROS 上正在发布的消息，所以换一份带有同名、同类型话题的 bag，节点可以照常接收。

具体到这版代码，图像是这样进来的：

```text
bag 里记录的话题     /hk_camera/image_raw/compressed
          ↓ rosbag play 按这个名字发布压缩图像
compressed 插件      接收并解码
          ↓ 把解码后的图像交给回调
on_image(msg)        msg 是这一帧图像在 C++ 里的参数名
```

运行命令里的 `image_in:=/hk_camera/image_raw` 是给**你的节点**指定输入的基础话题名，压缩插件会接到末尾带 `/compressed` 的话题。`/hk_camera/camera_info` 也在回放，不过我们目前是用 `rostopic echo` 接收它，下一步才会在 C++ 节点里加上这条订阅。

> 现在请在给我写一遍该节点和注释，这一次注释里要写清楚哪些是创建节点做的必备工作，比如初始化、接入文件，哪些是针对本次任务需要写的，比如读compressed等，写清楚一点，不要简单用几个名词代过

这份代码放在 `ft_detector/src/image_input.cpp`。它沿用上一版的功能，把发布者、订阅者和图像指针写成了明确的类型，方便你用熟悉的 C++ 概念来读。

先回答你说的「接入文件」。这里涉及两件事。`#include` 是 **C++ 编译时引入头文件**，让编译器认识程序用到的类型和函数。`.bag` 则由 **`rosbag play` 在运行时打开**，它把里面的图像发布到 ROS 话题。这个 C++ 节点通过订阅话题接收图像，所以换一份话题名相同的 bag，代码也能继续用。

```cpp
// 【C++ 编译准备】引入本文件要用的类型和函数声明。
// ros/ros.h 提供节点初始化、NodeHandle、日志和回调处理接口。
#include <ros/ros.h>

// 【本次任务】引入 ROS 图像消息、图像传输插件接口和 OpenCV 转换接口。
#include <sensor_msgs/Image.h>
#include <image_transport/image_transport.h>
#include <cv_bridge/cv_bridge.h>

int main(int argc, char** argv) {
  // 【节点启动的基础步骤】
  // 初始化这个进程的 ROS 功能，并为节点设置默认名字 ft_image_input。
  // argc 和 argv 是 C++ main 收到的命令行参数。ROS 会从中读取
  // image_in:=/hk_camera/image_raw 这样的重映射设置。
  ros::init(argc, argv, "ft_image_input");

  // 【节点启动的基础步骤】
  // NodeHandle 是 ROS 提供的一个类，node 是我们创建的对象。
  // 后面的代码通过这个对象使用当前节点的话题发布和订阅功能。
  ros::NodeHandle node;

  // 【本次任务：接收和发布图像】
  // transport 是图像传输对象。把 node 传给它，它就能代表当前节点
  // 建立图像订阅和发布。后面还会通过它选择 compressed 插件。
  image_transport::ImageTransport transport(node);

  // 【题目要求：把调试图发布到 /ft/debug/image】
  // advertise 将这个话题名登记为当前节点的一个发布话题。
  // 它返回一个 Publisher 对象，我们把这个对象命名为 debug_pub。
  // 这里先建立发布关系，等收到图像后，再调用 publish 发送具体的一帧。
  // 第二个参数 1 是发布队列长度。
  const image_transport::Publisher debug_pub =
      transport.advertise("/ft/debug/image", 1);

  // 【节点收消息的常见写法：定义回调】
  // 这是一个 C++ lambda。下面会把它交给订阅接口，
  // 这样每次收到一帧，ROS 就会调用它，并把那一帧作为 msg 传进来。
  // [&debug_pub] 表示按引用使用外面已经创建好的发布者。
  // ImageConstPtr 是 ROS 定义的共享指针类型，指向一条只读的图像消息。
  const auto on_image = [&debug_pub](const sensor_msgs::ImageConstPtr& msg) {
    try {
      // 【题目要求：使用 cv_bridge 把图像交给 OpenCV】
      // 回调执行到这里时，compressed 插件已经把图像解码成了像素。
      // toCvShare 让 OpenCV 在条件允许时直接访问这份像素内存，
      // 从而避免复制整张图。cv_image->image 是其中的 cv::Mat。
      const cv_bridge::CvImageConstPtr cv_image = cv_bridge::toCvShare(msg);

      // 【本次验证：确认 OpenCV 能读到图像】
      // cols 是像素列数，也就是宽。rows 是像素行数，也就是高。
      // 日志里可以用 << 连起来打印，和 std::cout 的写法相似。
      // ONCE 表示这处日志只打印一次，便于你在终端里找到验证结果。
      ROS_INFO_STREAM_ONCE("OpenCV image: "
                           << cv_image->image.cols << " x " << cv_image->image.rows
                           << ", frame_id=" << msg->header.frame_id);

      // 【题目要求：发布调试图，保留输入图像的时间戳和坐标系名】
      // debug_pub 在上面已经绑定了 /ft/debug/image。
      // 这一版直接发布收到的图像，因此沿用 msg->header.stamp
      // 和 msg->header.frame_id。后面画识别框时，也要带上这两个字段。
      debug_pub.publish(msg);
    } catch (const cv_bridge::Exception& error) {
      // 【本次任务：处理单帧转换失败】
      // 记录这一帧出错的原因。回调结束后，节点还能接着处理后续帧。
      // THROTTLE(2.0, ...) 表示这处错误日志最多每两秒打印一次。
      ROS_ERROR_STREAM_THROTTLE(2.0, error.what());
    }
  };

  // 【题目要求：接收 compressed 图像，使用较小的订阅队列】
  // "image_in" 是代码里的输入名。运行时的重映射会把它变成
  // /hk_camera/image_raw，compressed 插件再接到末尾带 /compressed 的话题。
  // 订阅队列设为 1，处理速度跟不上时，可以减少等待处理的旧帧。
  // 参数 on_image 指定收到一帧后要调用哪个函数。
  // ros::VoidPtr() 是空值，对应这个接口里的可选对象跟踪参数。
  const image_transport::Subscriber image_sub = transport.subscribe(
      "image_in", 1, on_image, ros::VoidPtr(),
      image_transport::TransportHints("compressed"));

  // 【让这个订阅节点持续运行的基础步骤】
  // image_sub 是保存订阅关系的对象，它在 main 里一直存活。
  // spin() 在这里持续等待消息，有消息到达时执行相应的回调。
  // 你按 Ctrl+C 停止节点后，spin() 返回，main 才执行下面的 return。
  ros::spin();
  return 0;
}
```

读这段代码时，可以按**执行次数**来区分。`main` 启动时创建一次发布者、注册一次订阅。之后每收到一帧，就执行一次 `on_image`，在里面转换并发布那一帧。所以 `advertise` 在回调外，`publish` 在回调内。

这版覆盖题目第 1 节的**图像接入**，并为 `/ft/debug/image` 提供画面。你之前用 `rostopic echo` 已经确认了 `/hk_camera/camera_info` 有数据。等这一版跑通，我们再让同一个节点订阅 `CameraInfo`，读出 `K`、`D` 和图像尺寸，并在 rqt 里验证画面。

> 我还是很多地方没懂，我一点点问你，先从前往后，1.init（）这个命令是干什么的 2.重映射到底是什么，你前面提到好几次并且从来没解释过 3.命令行参数是什么，为什么一定得设置它，我按c++的思维，后面都没用到int argc和char argv，为什么要定义两个变量 4.node是什么，我们为什么要创建一个对象，还有nodehandle又是在干嘛的，它是ros提供的一个类，然后呢？

我们按你列的顺序，只看节点开头这几行。

### 1. `ros::init()` 是干什么的？

```cpp
ros::init(argc, argv, "ft_image_input");
```

`init` 是 `initialize` 的缩写，意思是**初始化**。调用这行之前，你运行的是一个刚进入 `main` 的 C++ 程序。这行让 ROS 库完成这个进程的初始化，确定节点的默认名字是 `ft_image_input`，并读取启动命令里的 ROS 设置。

它和你在另一个终端运行的 `roscore` 各管一件事。`roscore` 启动供多个节点使用的 ROS Master，`ros::init()` 则初始化**当前这个 C++ 程序**的 ROS 功能。

### 2. 什么是重映射？

**重映射就是在启动时指定：代码里用的这个名字，实际接到 ROS 里的哪个名字。**

例如，我们在代码里写的是 `transport.subscribe("image_in", ...)`，所以代码把输入称为 `image_in`。而这份 bag 回放时，相机的基础话题叫 `/hk_camera/image_raw`。运行时用下面的命令把两者接起来。

```bash
rosrun ft_detector ft_image_input image_in:=/hk_camera/image_raw
```

`:=` 左边是程序里用的名字，右边是实际使用的话题名。这样将来如果换了相机、话题名变了，你可以只改启动命令，继续使用同一个可执行程序。

这里还有两步容易混在一起。**重映射**先把 `image_in` 换成 `/hk_camera/image_raw`。然后，代码选用的 **`compressed` 插件**根据这个基础名，去接收 `/hk_camera/image_raw/compressed`。

### 3. 命令行参数是什么？为什么 `main` 要写 `argc` 和 `argv`？

命令行参数就是**启动程序时传给它的字符串**。用上面那条 `rosrun` 命令启动后，可以把你这个程序收到的内容理解成这样：

```text
argc    = 2
argv[0] = 可执行程序的路径
argv[1] = "image_in:=/hk_camera/image_raw"
```

`argc` 是字符串的个数，`argv` 让你能按下标取出每个字符串。你看到的 `char** argv`，在 `main` 的形参里也可以写成 `char* argv[]`。每个 `argv[i]` 都是一个 C 风格字符串。

你观察得对，图像处理代码里没有再出现这两个变量。**它们已经在第一行用过了**，我们把它们传给 `ros::init(argc, argv, ...)`，由 ROS 库去读 `argv[1]` 里的重映射设置。C++ 也允许写 `int main()`。这里选择带参数的写法，是为了让节点能接收终端传进来的设置。

### 4. `node` 是什么？`NodeHandle` 这个类有什么用？

```cpp
ros::NodeHandle node;
```

按你熟悉的 C++ 来看，这就是用 `ros::NodeHandle` 这个**类**创建一个名叫 `node` 的**对象**。真正运行的 ROS 节点是整个 `ft_image_input` 程序，`node` 是这个程序内部用来**访问 ROS 功能**的对象。

具体看下一行：

```cpp
image_transport::ImageTransport transport(node);
```

`ImageTransport` 负责图像的收发，它需要知道通过哪个 ROS 接口来建立这些连接，所以构造它时把 `node` 传进去。之后 `transport.advertise(...)` 和 `transport.subscribe(...)` 就能为当前节点建立图像发布和订阅。

你也可以把变量 `node` 改名为 `nh`，同时写成 `transport(nh)`。这只是改了 C++ 变量名。**ROS 里看到的节点名 `ft_image_input`，是在 `ros::init()` 那一行设置的。**

> 所以argc就是rosrun一个程序运行的节点数吗，比如这里同时rosrun ft_detector和 ft_image_input，所以是2,而argv就存储节点的路径以及某些设置比如重映射

`argv` 这部分你理解得对。**`argc` 数的是传给 C++ 程序的字符串个数，包含程序自己的启动名。** 这条命令实际只启动一个节点。

```bash
rosrun ft_detector ft_image_input image_in:=/hk_camera/image_raw
```

`rosrun` 先用 `ft_detector` 找到**包**，再从包里找到并启动 `ft_image_input` 这个**可执行程序**。进入 `main` 时，程序收到的是：

```text
argv[0] = ft_image_input 的启动路径
argv[1] = "image_in:=/hk_camera/image_raw"
argc    = 2
```

所以这个 `2` 来自**程序启动路径 + 一条重映射设置**。如果你只运行 `rosrun ft_detector ft_image_input`，仍然启动同一个节点，这时只有 `argv[0]`，所以 `argc` 是 `1`。

> ```cpp
> 1.const image_transport::Publisher debug_pub =
>    transport.advertise("/ft/debug/image", 1);这里是什么意思，Publisher是image_transport一个具体的类型吗，是不是定义为Publisher后advertise就是负责发布的，为什么要加个transport. 这是在干嘛
> ```

对，`image_transport::Publisher` 是一个具体的 **C++ 类**。这行代码可以先读右边，再读左边。

```cpp
const image_transport::Publisher debug_pub =
    transport.advertise("/ft/debug/image", 1);
```

**先看右边。** `transport` 是前面创建的对象：

```cpp
image_transport::ImageTransport transport(node);
```

它的类型是 `image_transport::ImageTransport`，`advertise` 是这个类的成员函数。C++ 用 `对象.成员函数(...)` 来调用方法，所以这里写 `transport.advertise(...)`。因为创建 `transport` 时传入了 `node`，这次调用就会为当前节点在 `/ft/debug/image` 上建立图像发布关系。参数 `1` 是发布队列的长度。

**再看左边。** `advertise(...)` 会返回一个 `image_transport::Publisher` 对象，我们把它保存到变量 `debug_pub`。这个对象已经绑定了刚才指定的话题，所以后面收到一帧图像时，可以直接写：

```cpp
debug_pub.publish(msg);
```

这里用了**两个对象、两个动作**。`transport.advertise(...)` 在启动时执行一次，建立发布关系并返回发布者。之后每来一帧，`debug_pub.publish(msg)` 才把这一帧发出去。

> 我写好这个节点的cpp文件想保存，vscode提示我Failed to save '#include \<cv_bridge/cv_bridge.h>': Unable to write file '/home/nick/ros_ws/catkin_ws/src/ft_detector/src/image_input.cpp' (NoPermissions (FileSystemError): Error: EACCES: permission denied, open '/home/nick/ros_ws/catkin_ws/src/ft_detector/src/image_input.cpp')，怎么解决

这个报错表示 **VS Code 没有权限写入 `image_input.cpp`**。最可能的原因是 `ft_detector` 或里面的文件之前由容器里的 `root` 创建，而 VS Code 是以宿主机用户 `nick` 运行的。你挂载进容器的目录和宿主机是同一份文件，所以文件的所有者也会影响宿主机上的编辑权限。

先**保留 VS Code 里未保存的内容**。在 **Ubuntu 宿主机**终端执行：

```bash
namei -l /home/nick/ros_ws/catkin_ws/src/ft_detector/src/image_input.cpp
```

`namei -l` 会逐层列出路径中每个目录和文件的所有者与权限。重点看最后的 `ft_detector`、它里面的 `src` 和 `image_input.cpp`。如果文件还没保存成功，它可能还不存在，这时就看它所在的 `src` 目录。

如果这几项里显示所有者是 `root`，在同一个**宿主机终端**执行：

```bash
sudo chown -R nick:"$(id -gn nick)" /home/nick/ros_ws/catkin_ws/src/ft_detector
```

`chown` 是**更改所有者**，`-R` 表示也处理目录里的文件。这条命令只把本次考核的 `ft_detector` 包交给 `nick`，然后回到 VS Code 再按一次 `Ctrl+S`。

如果 `namei` 显示这些文件已经归 `nick`，或者改完仍然保存失败，把 `namei -l` 的输出贴过来，就能继续看是文件权限还是上级目录权限的问题。

> 可能我前面的roscore按了crtl+c关闭后还没加载结束我就把终端关闭了，导致现在想新开roscore提示我有roscore了，请问这种情况怎么关闭

有可能是旧的 ROS Master 还在运行。先在**同一个 `ros_noetic_env` 容器**里确认，然后按进程号关掉它。

**1. 查找旧进程**

```bash
source /opt/ros/noetic/setup.bash
pgrep -af '(^|[ /])(roscore|rosmaster)([[:space:]]|$)'
```

`pgrep` 按名字查正在运行的进程。每行开头的数字就是 **PID（进程号）**。`roscore` 是启动和管理 ROS 基础服务的程序，`rosmaster` 是其中实际提供 Master 服务的进程。

**2. 让旧进程退出**

如果查到了旧的 `roscore`，优先关它。把下面的 `PID` 换成它那一行开头的数字：

```bash
kill -INT PID
```

`-INT` 就是 `Ctrl+C` 对应的信号。等几秒，再执行一次上面的 `pgrep`。如果此时只剩下旧的 `rosmaster`，就用同一条命令，换成 `rosmaster` 的 PID。

**3. 重新启动**

查不到旧进程后，重新运行 `roscore`。回到项目测试时，也重新启动 `rosbag play`，让它向新启动的 Master 注册。

如果 `pgrep` 一开始就没有输出，但 `roscore` 仍提示已有 Master，把**完整报错**和 `printenv ROS_MASTER_URI` 的输出贴出来。`ROS_MASTER_URI` 是当前 ROS 程序要连接的 Master 地址，可以据此确认它指向哪里。

> 127 /usr/bin/python3 /opt/ros/noetic/bin/roscore\
> 135 /usr/bin/python3 /opt/ros/noetic/bin/rosmaster --core -p 11311 -w 3 \_\_log:=/root/.ros/log/2366b22e-e652-11f1-b7ed-68c6ac2773ec/master.log\
> 第二行这个rosmaster又是什么

`rosmaster` 是**实际提供 ROS Master 服务的进程**，`roscore` 是负责启动和管理这套基础服务的程序。你看到的两行通常是同一次 `roscore` 启动产生的两个进程。

- **PID `127` 的 `roscore`** 负责启动基础服务，并在退出时清理它启动的进程。
- **PID `135` 的 `rosmaster`** 负责登记哪些节点发布或订阅了哪些话题。`-p 11311` 表示它在 `11311` 端口提供服务。

拿你的项目举例，`rosbag play` 会告诉 Master「我发布相机图像」，`ft_image_input` 会告诉 Master「我要订阅这个话题」。**Master 帮它们找到彼此，连接建立后，图像就在这两个程序之间直接传输。**

所以要关闭旧的这一套，先在容器里执行 `kill -INT 127`。等几秒再查进程，正常情况下 `135` 也会随它退出。如果确认只剩 `135`，再执行 `kill -INT 135`。两者都退出后，就可以重新运行 `roscore`。

> 我ros_ws/catkin_ws里面还有以前写的程序，我编译cmake时依然直接在catkin_ws里吗，还是进入这次的ft包里面编译本次的src，我以前的程序没改动过

**在 `catkin_ws` 这一层运行 `catkin_make`。** `catkin_ws` 是整个工作区，`ft_detector` 是其中一个包。`catkin_make` 会从工作区的 `src/` 找到各个包，再读取每个包自己的 `CMakeLists.txt`。

在 **Docker 容器内**执行：

```bash
source /opt/ros/noetic/setup.bash
cd /root/ros_ws/catkin_ws
catkin_make
```

默认会检查工作区里的所有包。你以前的程序如果已经编译过，且源码和依赖都没变，通常会直接复用已有的编译结果。这叫**增量编译**。这次新增的 `ft_detector` 则会根据它自己的 `CMakeLists.txt` 编译成 `ft_image_input`。

编译成功后，在同一个终端执行 `source devel/setup.bash`，让 `rosrun` 能找到刚编译好的程序。**编译这一步可以在 `roscore` 关闭时完成**，等要运行节点并接收 bag 消息时再启动它。

> 我按照你给的编译步骤编译成功，运行了
> ```bash
> rosrun ft_detector ft_image_input image_in:=/hk_camera/image_raw和rostopic echo -n 1 /ft/debug/image/header，前者没有返回，后者提示WARNING: no messages received and simulated time is active.
> Is /clock being published?
> ```

`rosrun` 一直占着终端是正常的。节点在 `ros::spin()` 里等图像，收到第一帧后才会打印 `OpenCV image: 1440 x 1080`。目前调试话题也收不到消息，**先检查 bag 是否在重启 `roscore` 之后重新播放了**。

### 1. 在回放终端重新启动 bag

保持 `roscore` 和 `ft_image_input` 运行。如果旧的 `rosbag play` 还在回放终端里，先在那个终端按 `Ctrl+C`，然后在**同一个容器**里执行：

```bash
source /opt/ros/noetic/setup.bash
rosbag play --clock -l /root/ros_ws/bags/blue_1.bag --topics /hk_camera/image_raw/compressed /hk_camera/camera_info
```

这会让回放程序向当前的 Master 注册。`--clock` 负责发布回放时钟，`-l` 让 bag 循环播放，方便检查。

### 2. 从时钟查到输入，再查输出

在另一个容器终端执行：

```bash
timeout 5s rostopic echo -n 1 /clock
rostopic info /hk_camera/image_raw/compressed
timeout 5s rostopic echo -n 1 /ft/debug/image/header
```

`timeout 5s` 表示最多等五秒。这三条分别确认：

1. **`/clock`** 有值，说明回放时钟正在发布。
2. **压缩图像话题**的 `Publishers` 里应有 `/play_...`，`Subscribers` 里应有 `/ft_image_input`。这能确认 bag 和你的节点接在了同一条话题上。
3. **调试图像**能收到 `stamp` 和 `frame_id`，说明你的回调已经收到图像并成功转发。

如果第二条能看到 `/play_...`，但看不到 `/ft_image_input`，再跑 `rosnode info /ft_image_input`，把其中的 `Subscriptions` 贴出来。那一栏会告诉我们节点实际订阅了哪个话题。

> root@LEGION:\~/ros_ws# timeout 5s rostopic echo -n 1 /clock\
> clock: \
> &#x20; secs: 1777612201\
> &#x20; nsecs: 663331007\
> \---\
> root@LEGION:\~/ros_ws# rostopic info /hk_camera/image_raw/compressed\
> Type: sensor_msgs/CompressedImage\
> \
> Publishers: \
> &#x20;\* /play_1795437622021047033 (http\://LEGION:35775/)\
> \
> Subscribers: None\
> \
> \
> root@LEGION:\~/ros_ws# timeout 5s rostopic echo -n 1 /ft/debug/image/header\
> WARNING: no messages received and simulated time is active.\
> Is /clock being published?\

<details><summary>2 previous messages</summary>

> `/clock` 和图像发布端都正常。我核对一下 Noetic 源码里压缩插件应用重映射的顺序，看看为什么节点没接到这条话题。
>
> <details><summary>Ran 6 commands</summary>
>
> - Ran `curl -fsSL --max-time 8 https://raw.githubusercontent.com/ros-perception/image_common/noetic-devel/image_transport/src/image_transport.cpp | rg -n -A 14 'ImageTransport::subscribe\('`
> - Ran `curl -fsSL --max-time 8 https://raw.githubusercontent.com/ros-perception/image_common/noetic-devel/image_transport/src/subscriber.cpp | rg -n -C 3 'resolveName|subscriber_->subscribe|base_topic'`
> - Ran `curl -fsSL --max-time 8 https://raw.githubusercontent.com/ros-perception/image_common/noetic-devel/image_transport/include/image_transport/simple_subscriber_plugin.h | rg -n -C 3 'resolveName|subscribe\(|getTopicToSubscribe'`
> - Ran `curl -fsSL --max-time 8 https://raw.githubusercontent.com/ros-perception/image_transport_plugins/noetic-devel/compressed_image_transport/include/compressed_image_transport/compressed_subscriber.h | rg -n -C 2 'SimpleSubscriberPlugin|subscribe|TransportName'`
> - Ran `curl -fsSL --max-time 8 https://raw.githubusercontent.com/ros-perception/image_common/noetic-devel/image_transport/include/image_transport/subscriber_plugin.h | rg -n -C 4 'resolveName|subscribeImpl|void subscribe\('`
> - Ran `curl -fsSL --max-time 8 https://raw.githubusercontent.com/ros-perception/image_transport_plugins/noetic-devel/compressed_image_transport/src/compressed_subscriber.cpp | rg -n -C 5 'subscribeImpl|resolveName'`
>
> </details>
> </details>

`/clock` 已经收到，bag 也在发布图像。现在问题出在 **`Subscribers: None`**：你的节点没有订阅到 `/hk_camera/image_raw/compressed`。

我核对了 Noetic 的源码，前面把重映射的顺序讲反了。我们传入 `"image_in"` 时，`compressed` 插件会先拼出 `image_in/compressed`，再把这个完整名字交给 ROS 订阅。启动命令里的 `image_in:=/hk_camera/image_raw` 只匹配基础名 `image_in`，所以没有匹配到拼接后的名字。[Noetic `image_transport` 源码](https://github.com/ros-perception/image_common/blob/noetic-devel/image_transport/include/image_transport/simple_subscriber_plugin.h#L98-L113)

### 改一处代码

在 `image_input.cpp` 里，把 `transport.subscribe` 的第一个参数从 `"image_in"` 改成 `node.resolveName("image_in")`：

```cpp
// 先应用命令行里的重映射，得到基础话题 /hk_camera/image_raw。
// 再由 compressed 插件拼出 /hk_camera/image_raw/compressed。
const image_transport::Subscriber image_sub = transport.subscribe(
    node.resolveName("image_in"), 1, on_image, ros::VoidPtr(),
    image_transport::TransportHints("compressed"));
```

这里正好用到了前面讲的 `node` 对象。**`resolveName` 是 `NodeHandle` 的成员函数**，它会根据当前节点的命名规则和启动参数，算出这个名字在 ROS 里实际对应什么。

### 重新编译并验证

保持 `roscore` 和 bag 回放运行。只在节点终端按 `Ctrl+C`，然后在容器内重新编译：

```bash
cd /root/ros_ws/catkin_ws
catkin_make
```

编译成功后，在同一个终端运行原来的启动命令：

```bash
source devel/setup.bash
rosrun ft_detector ft_image_input image_in:=/hk_camera/image_raw
```

在另一个终端检查：

```bash
rostopic info /hk_camera/image_raw/compressed
timeout 5s rostopic echo -n 1 /ft/debug/image/header
```

第一条的 `Subscribers` 出现 `/ft_image_input`，说明输入接上了。第二条能打印 `stamp` 和 `frame_id`，说明图像已经经过解码、进入回调并发布到了调试话题。如果订阅者仍未出现，把 `rosnode info /ft_image_input` 的 `Subscriptions` 那一栏贴过来。

> 接收到了root@LEGION:\~/ros_ws# timeout 5s rostopic echo -n 1 /clock\
> clock: \
> &#x20; secs: 1777612211\
> &#x20; nsecs: 626241904\
> \---\
> root@LEGION:\~/ros_ws# rostopic info /hk_camera/image_raw/compressed\
> Type: sensor_msgs/CompressedImage\
> \
> Publishers: \
> &#x20;\* /play_1795437622021047033 (http\://LEGION:35775/)\
> \
> Subscribers: \
> &#x20;\* /ft_image_input (http\://LEGION:44003/)\
> \
> \
> root@LEGION:\~/ros_ws# timeout 5s rostopic echo -n 1 /ft/debug/image/header\
> seq: 36\
> stamp: \
> &#x20; secs: 1777612217\
> &#x20; nsecs: 508726610\
> frame_id: "camera_optical_frame"\
> \---\

**图像接入跑通了。** `/ft_image_input` 已经订阅了 bag 发布的压缩图像，`/ft/debug/image` 也收到了带时间戳和 `camera_optical_frame` 的输出。接下来补齐考核第 1 节的两项要求：**让节点自己接收相机参数，并在 rqt 里看到画面。**

## 1. 给原来的节点加 `CameraInfo` 订阅

相机参数走的是另一条话题 `/hk_camera/camera_info`。题目提到它可能没有每帧都到，所以我们用一个变量**保存最近收到的一份参数**。这就是这里说的「缓存」：相机参数来了就更新这个变量，图像来了就读当前保存的值。

在 `image_input.cpp` 顶部加上头文件：

```cpp
#include <sensor_msgs/CameraInfo.h>  // 让编译器认识相机参数消息的类型
```

在 `debug_pub` 创建完以后、`on_image` 定义之前，加上这段：

```cpp
// 这个共享指针指向最近收到的相机参数消息。刚启动时它是空的。
sensor_msgs::CameraInfoConstPtr latest_camera_info;

// 相机参数每到一条，ROS 就调用一次这个回调。
// 按引用捕获变量，这样回调更新的是外面那一份 latest_camera_info。
const auto on_camera_info =
    [&latest_camera_info](const sensor_msgs::CameraInfoConstPtr& msg) {
      latest_camera_info = msg;
    };

// CameraInfo 是普通 ROS 消息，所以直接用 NodeHandle 建立订阅。
// 这里的 <sensor_msgs::CameraInfo> 指定了这条订阅读取的消息类型。
// camera_info_in 是输入名，启动时再映射到 bag 里的实际话题。
const ros::Subscriber camera_info_sub = node.subscribe<sensor_msgs::CameraInfo>(
    "camera_info_in", 1, on_camera_info);
```

`latest_camera_info = msg;` 复制的是**共享指针**。参数回调结束以后，`latest_camera_info` 仍指着这份消息，图像回调就可以继续读取它。这里的 `node.subscribe` 会直接对 `camera_info_in` 应用重映射，因此可以直接传这个名字。

## 2. 在图像回调里读取缓存

把原来 `on_image` 那行的捕获列表从 `[&debug_pub]` 改成 `[&debug_pub, &latest_camera_info]`。然后在回调里、`debug_pub.publish(msg);` **前面**加上：

```cpp
// 图像和相机参数是两条独立的话题，图像可能先到。
// 先检查指针里有没有保存参数，再去读取它指向的消息。
if (latest_camera_info) {
  const sensor_msgs::CameraInfo& info = *latest_camera_info;

  // K 用一维数组保存 3×3 内参矩阵。K[0] 和 K[4] 是横向和纵向焦距。
  // D 里保存畸变系数，目前先打印它的个数来验证字段读到了。
  ROS_INFO_STREAM_ONCE("CameraInfo: " << info.width << " x " << info.height
                       << ", fx=" << info.K[0] << ", fy=" << info.K[4]
                       << ", D count=" << info.D.size());
}
```

这里把检查放在**图像回调**里，是为了验证处理图像时确实能拿到缓存。第一帧如果比相机参数来得早，就先跳过这条日志，继续发布画面。

## 3. 重新运行，打开 rqt

保持 `roscore` 和 bag 回放运行。停掉旧的 `ft_image_input`，在容器的 `/root/ros_ws/catkin_ws` 里重新执行 `catkin_make`。编译成功后运行：

```bash
source devel/setup.bash
rosrun ft_detector ft_image_input image_in:=/hk_camera/image_raw camera_info_in:=/hk_camera/camera_info
```

终端应多出一条 `CameraInfo` 日志，显示 **`1440 x 1080`、`fx` 约 `1796.2`、`D count=5`**。这些值可以和你之前用 `rostopic echo` 看到的结果对上。

再开一个容器终端执行：

```bash
source /opt/ros/noetic/setup.bash
rosrun rqt_image_view rqt_image_view
```

窗口打开后，从下拉框选 `/ft/debug/image`。**参数日志正确、rqt 能看到回放画面**，这轮就通过了。如果窗口打不开，把终端的完整报错贴过来，我们再查 Docker 的图形显示设置。

> &#x20;const auto on_image = [&debug_pub, &latest_camera_info]\(const sensor_msgs::ImageConstPtr& msg) {\
> &#x20;   try {\
> &#x20;     const auto image = cv_bridge::toCvShare(msg);\
> &#x20;     ROS_INFO_STREAM_ONCE("OpenCV image: "\
> &#x20;                          << image->image.cols << " x " << image->image.rows\
> &#x20;                          << ", frame_id=" << msg->header.frame_id);\
> &#x20;     debug_pub.publish(msg);\
> &#x20;   } catch (const cv_bridge::Exception& error) {\
> &#x20;     ROS_ERROR_STREAM_THROTTLE(2.0, error.what());\
> &#x20;   }\
> &#x20; };回调在哪里加

你贴出来的 `on_image` **已经是图像回调**。要加的代码分两处：

1. **在 `on_image` 上面**，紧接 `debug_pub` 的创建，定义相机参数回调 `on_camera_info`，并订阅相机参数话题。
2. **在 `on_image` 里面**，紧挨着 `debug_pub.publish(msg);` 前面，加 `if` 读取缓存。你已经在 `[&debug_pub, &latest_camera_info]` 里加好了对缓存变量的引用。

这两处放在一起是这样的：

```cpp
const image_transport::Publisher debug_pub =
    transport.advertise("/ft/debug/image", 1);

// ① 相机参数回调放在这里，和 on_image 在同一层。
sensor_msgs::CameraInfoConstPtr latest_camera_info;
const auto on_camera_info =
    [&latest_camera_info](const sensor_msgs::CameraInfoConstPtr& msg) {
      latest_camera_info = msg;  // 每收到一条相机参数，就保存下来。
    };

const ros::Subscriber camera_info_sub = node.subscribe<sensor_msgs::CameraInfo>(
    "camera_info_in", 1, on_camera_info);

const auto on_image = [&debug_pub, &latest_camera_info](
                          const sensor_msgs::ImageConstPtr& msg) {
  try {
    const auto image = cv_bridge::toCvShare(msg);
    ROS_INFO_STREAM_ONCE("OpenCV image: "
                         << image->image.cols << " x " << image->image.rows
                         << ", frame_id=" << msg->header.frame_id);

    // ② 在发布图像前，看看相机参数回调有没有保存过数据。
    if (latest_camera_info) {
      const sensor_msgs::CameraInfo& info = *latest_camera_info;
      ROS_INFO_STREAM_ONCE("CameraInfo: " << info.width << " x " << info.height
                           << ", fx=" << info.K[0] << ", fy=" << info.K[4]
                           << ", D count=" << info.D.size());
    }

    debug_pub.publish(msg);
  } catch (const cv_bridge::Exception& error) {
    ROS_ERROR_STREAM_THROTTLE(2.0, error.what());
  }
};
```

如果你已经写好了第 ① 处，就只把第 ② 处的 `if` 加到你贴的代码里。文件顶部也需要有 `#include <sensor_msgs/CameraInfo.h>`，让编译器认识这里用到的相机参数类型。

> root@LEGION:\~/ros_ws# rosrun rqt_image_view rqt_image_view\
> Authorization required, but no authorization protocol specified\
> could not connect to display :0\
> This application failed to start because no Qt platform plugin could be initialized. Reinstalling the application may fix this problem.\
> \
> Available platform plugins are: eglfs, linuxfb, minimal, minimalegl, offscreen, vnc, xcb.\
> \
> Segmentation fault (core dumped)\
> 这是怎么了

这是 **Docker 容器里的 rqt 没有获得宿主机的图形显示权限**。关键报错是 `Authorization required`。你已经挂载了 `/tmp/.X11-unix`，这让容器能连接 Ubuntu 桌面的显示服务，但显示服务还需要授权，才会允许容器里的 `root` 打开窗口。后面的 Qt 报错是窗口启动失败时出现的。

### 1. 在 Ubuntu 宿主机给显示授权

用你登录桌面时的 **`nick` 用户**，在宿主机打开一个终端，执行：

```bash
xhost +SI:localuser:root
```

`xhost` 管理谁可以连接当前的 X11 显示服务。这条命令授权的是**本机的 `root` 用户**，也就是你容器终端里 `root@LEGION` 对应的身份。

### 2. 把宿主机当前的显示地址传给容器

在**同一个宿主机终端**执行：

```bash
docker exec -it -e DISPLAY="$DISPLAY" ros_noetic_env bash
```

`DISPLAY` 告诉图形程序窗口应该在哪个桌面会话里打开。进入容器后执行：

```bash
source /opt/ros/noetic/setup.bash
rosrun rqt_image_view rqt_image_view
```

窗口打开后，在下拉框选 **`/ft/debug/image`**。如果 `roscore`、bag 回放和 `ft_image_input` 都在运行，就应该看到回放画面。

用完 rqt 后，可以回到**宿主机终端**执行 `xhost -SI:localuser:root` 撤销这次授权。如果仍然报错，把宿主机上 `xhost` 命令的输出和容器里新的 rqt 报错一起贴过来。

> ok，成功播放了，请总结一下我们目前的进度，并指导我下一步该怎么做

你已经跑通了**从 bag 回放到 rqt 显示的图像链路**。现在有一个能看到处理结果的调试窗口，可以进入考核第 2 节的传统 OpenCV 识别。

## 目前的进度

| 环节         | 已验证的结果                                                 |
| ------------ | ------------------------------------------------------------ |
| 开发环境     | Docker 里的 Ubuntu 20.04、ROS Noetic、OpenCV 4.2.0 可用，`ft_detector` 已编译成功。 |
| 数据回放     | `blue_1.bag` 能循环回放。我们收到了 `/clock`、压缩图像和 `CameraInfo`。 |
| C++ 图像节点 | `/ft_image_input` 订阅到了压缩图像，经解码后把图像发到 `/ft/debug/image`，输出消息带有时间戳和 `camera_optical_frame`。 |
| 图形显示     | rqt 已能打开并显示 `/ft/debug/image` 的回放画面。            |

**第 1 节还有一项独立验收。** 看一下你启动 C++ 节点的终端。如果有 `CameraInfo: 1440 x 1080, fx=1796.2..., D count=5`，就确认了图像回调能读到缓存的相机参数。之前的 `rostopic echo` 证明的是 **bag 发出了参数**，这条日志证明的是**你写的节点实际读到了参数**。

## 下一步：先生成一张蓝色掩膜

这一步继续用 `blue_1.bag`。目标是让 rqt 显示一张**黑白图**，其中符合蓝色条件的像素是白色，其余是黑色。这种用来标记哪些像素被选中的图叫**掩膜（mask）**。

改动的位置就是 `on_image`，从 `cv_bridge::toCvShare(...)` 读到图像之后，到 `debug_pub.publish(...)` 发出结果之前。

1. **把彩色图转成 HSV。** HSV 把颜色分成色相 `H`、饱和度 `S`、明亮程度 `V`。用 `cv::cvtColor` 把 OpenCV 的 BGR 图像转成 HSV，这样就可以按色相范围筛蓝色。
2. **用 `cv::inRange` 生成黑白图。** 它逐个检查像素的 `H`、`S`、`V` 是否落在你给的上下限内。上下限从 YAML 读取。第一组值用来试验，后面根据 rqt 里的效果调整。
3. **把掩膜发到现有的 `/ft/debug/image`。** 掩膜只有一个通道，发布时用 `mono8`，也就是每个像素用一个 8 位数表示。继续沿用输入图像的 `msg->header`，这样同一帧的时间戳和坐标系也会带过去。

**这一轮的验收标准**是 rqt 里能看到跟随录像变化的黑白图，蓝灯条所在区域大部分能被选成白色。画面里有少量其他白块也可以先记下来。下一小步再用**轮廓**找出这些白色区域的边界，根据形状把灯条和杂点区分开。

> root@LEGION:\~/ros_ws/catkin_ws# rosrun ft_detector ft_image_input image_in:=/hk_camera/image_raw camera_info_in:=/hk_camera/camera_info\
> [INFO] [1795441970.770944811, 1777612207.957436630]: OpenCV image: 1440 x 1080, frame_id=camera_optical_frame info里怎么没有你说的fx和D count

`[INFO]` 是 ROS 的**日志级别**。你收到的这条 `OpenCV image: ...` 说明图像回调已经执行了。`fx` 和 `D count` 会出现在**另一条日志**里，条件是图像回调读到了缓存的相机参数：

```text
[INFO] ... CameraInfo: 1440 x 1080, fx=1796.2, fy=1792.49, D count=5
```

你贴出的 `camera_info_in:=/hk_camera/camera_info` 写法是对的。保持节点和 bag 运行，在另一个**容器终端**执行：

```bash
rostopic info /hk_camera/camera_info
```

看输出里的两栏：

- **`Publishers` 没有 `/play_...`**：当前回放没有发布相机参数。检查 `rosbag play` 的 `--topics` 后面是否同时列了 `/hk_camera/image_raw/compressed` 和 `/hk_camera/camera_info`。
- **`Subscribers` 没有 `/ft_image_input`**：节点还没接上相机参数话题。确认 `node.subscribe<sensor_msgs::CameraInfo>(...)` 已经写进 `main`，然后从 `catkin_ws` 重新编译并重启节点。
- **两边都有**：再用 `timeout 5s rostopic echo -n 1 /hk_camera/camera_info/header` 确认当前有消息。如果能收到，就检查 `on_camera_info` 里有没有 `latest_camera_info = msg;`，以及 `on_image` 里有没有放在 `debug_pub.publish(msg);` 前面的 `if (latest_camera_info)` 日志块。

把第一条命令的输出贴过来，就能看出问题在回放端、订阅端，还是回调里。

> root@LEGION:\~/ros_ws# rostopic info /hk_camera/camera_info\
> Type: sensor_msgs/CameraInfo\
> \
> Publishers: \
> &#x20;\* /play_1795437622021047033 (http\://LEGION:35775/)\
> \
> Subscribers: None\
> \
> 怎么是这样的

这份输出说明 **bag 正在发布相机参数，但 `/hk_camera/camera_info` 上没有订阅者**。所以相机参数回调还没收到消息，图像回调里的 `latest_camera_info` 就一直是空的。

先保持程序运行，在另一个容器终端执行：

```bash
rosnode info /ft_image_input
```

看 `Subscriptions` 这一栏。它列出的是**当前正在运行的节点实际订阅的话题**。

- **如果没有任何 `CameraInfo` 话题**，检查下面这行是否写在 `main()` 里，位于 `on_camera_info` 定义之后、`ros::spin()` 之前。定义 `on_camera_info` 只是写好了收到参数后该做什么，执行 `node.subscribe(...)` 才会向 ROS 登记订阅。
- **如果显示的是 `/camera_info_in`**，说明订阅建好了，但还没接到 bag 的话题。核对 `subscribe` 里的 `"camera_info_in"` 是否和启动参数 `camera_info_in:=/hk_camera/camera_info` 左边完全一致。

```cpp
const ros::Subscriber camera_info_sub = node.subscribe<sensor_msgs::CameraInfo>(
    "camera_info_in", 1, on_camera_info);
```

确认后，保存文件，在容器的 `/root/ros_ws/catkin_ws` 里重新执行 `catkin_make`。编译成功后，停掉旧的图像节点，再启动新编译的版本：

```bash
source devel/setup.bash
rosrun ft_detector ft_image_input image_in:=/hk_camera/image_raw camera_info_in:=/hk_camera/camera_info
```

只需要重启图像节点，保持 bag 回放。如果还是没有 `CameraInfo` 日志，把 `rosnode info /ft_image_input` 的 `Subscriptions` 一栏贴过来。

> 我们这里用的相机是bag录制时用的相机吗

对，**我们用的是录制 `blue_1.bag` 时那台相机采集的数据**。现在运行程序时，提供数据的是 `rosbag play`。

| 话题                              | 回放时收到的内容                             |
| --------------------------------- | -------------------------------------------- |
| `/hk_camera/image_raw/compressed` | 那台相机当时拍下的图像                       |
| `/hk_camera/camera_info`          | 录制时发布的相机参数，包括焦距和镜头畸变系数 |

所以你刚才看到 `Publishers` 里是 `/play_...`，它就是把这两路数据重新发出来的回放程序。如果换一份 bag，节点也应该读取**那份 bag 自己的 `CameraInfo`**，这样图像和相机参数才能对应上。

现在的 `Subscribers: None` 说明相机参数已经发出来了，下一步要确认的是 `/ft_image_input` 有没有订阅这一路。

> 刚刚是我操作失误了，我cpp文件修改后没有保存，这下有了“root@LEGION:\~/ros_ws/catkin_ws# rosrun ft_detector ft_image_input image_in:=/hk_camera/image_raw camera_info_in:=/hk_camera/camera_info\
> [INFO] [1795443236.724308992, 1777612221.650629693]: OpenCV image: 1440 x 1080, frame_id=camera_optical_frame\
> [INFO] [1795443236.726056440, 1777612221.650629693]: CameraInfo: 1440 x 1080, fx=1796.2, fy=1792.49, D count=5\
> ”，是不是1就没问题了

对，**第 1 节的主要功能已经跑通了**。`OpenCV image` 日志证明节点解码出了 `1440 × 1080` 的图像，`CameraInfo` 日志证明**图像回调读到了你自己缓存的相机参数**。再加上之前验证过的 `/ft/debug/image` 消息头和 rqt 画面，`blue_1.bag` 这一轮已经通过。

题目还有一项要求是**换一个 bag 也能跑**，这项可以顺手验一下。把普通版 `blue_guard.bag` 放进共享的 `bags/` 目录，保持节点和 rqt 运行，只停止原来的回放，在容器里换成：

```bash
rosbag play --clock -l /root/ros_ws/bags/blue_guard.bag --topics /hk_camera/image_raw/compressed /hk_camera/camera_info
```

如果 rqt 能显示新录像，且 `/ft/debug/image` 仍能收到消息，就可以把第 1 节标记为完成。日志用了 `ROS_INFO_STREAM_ONCE`，同一次节点运行里，换 bag 后这两行通常只会在首次收到对应数据时打印。**这次以新画面和话题消息为准。**

验证完就回到 `blue_1.bag`，开始第 2 节的第一小步：生成蓝色 HSV 掩膜。

> 开始2之前我有个问题，2是要新建一个节点编写程序来实现吗

**第 2 节继续用现有的 `ft_image_input` 节点就可以。** 第 1 节已经让这个节点收到图像并转成 OpenCV 的 `cv::Mat`，第 2 节就在同一帧图像上加识别处理。

第一小步是在 `image_input.cpp` 的 `on_image` 回调里，**拿到 `cv::Mat` 之后、发布调试图之前**，加上生成蓝色掩膜的代码。这样 bag 回放和 rqt 都可以沿用，rqt 还是选 `/ft/debug/image`，这次看到的是节点处理后的黑白图。

以后识别代码变长了，可以把它拆成函数，甚至放进单独的 `.cpp` 文件。只要这些文件仍然一起编译成 `ft_image_input`，运行起来就是同一个节点。到**第 6 节跟踪**时，题目才要求另建一个跟踪节点，让它订阅检测结果。

> 那开始吧

开始第 2 节。**这一轮的目标是把 `blue_1.bag` 的彩色画面变成蓝色掩膜，并在 rqt 里看到结果。** 掩膜是一张黑白图，符合蓝色条件的像素显示为白色，其余显示为黑色。我们继续改现有的 `ft_detector` 包。

## 1. 把蓝色范围放进 YAML

在 `ft_detector` 目录下创建 `config/blue_hsv.yaml`：

```yaml
blue_hsv:
  lower: [90, 60, 80]
  upper: [135, 255, 255]
```

三个数字依次是 **H（色相）、S（饱和度）、V（亮度）**。例如 `lower` 表示一个像素的色相至少为 `90`、饱和度至少为 `60`、亮度至少为 `80`。这组数是**初始试值**，需要用你看到的实际画面来调。OpenCV 对这类 8 位图像使用的 H 范围是 `0～179`，S 和 V 的范围都是 `0～255`。

再创建 `launch/blue_mask.launch`：

```xml
<launch>
  <param name="/use_sim_time" value="true" />

  <node pkg="ft_detector" type="ft_image_input"
        name="ft_image_input" output="screen">
    <rosparam command="load" file="$(find ft_detector)/config/blue_hsv.yaml" />
    <remap from="image_in" to="/hk_camera/image_raw" />
    <remap from="camera_info_in" to="/hk_camera/camera_info" />
  </node>
</launch>
```

**launch 文件是 ROS 的启动配置。** 上面的 `<remap>` 就是你之前在命令行写的 `image_in:=...` 和 `camera_info_in:=...`。`<rosparam>` 会把 YAML 里的值加载到这个节点名下，供 C++ 在启动时读取。

## 2. 让 CMake 找到 OpenCV

这一次 C++ 会直接调用 OpenCV 的图像处理函数。在 `CMakeLists.txt` 里，找到 `catkin_package()`，在它前面加：

```cmake
find_package(OpenCV 4 REQUIRED COMPONENTS core imgproc)
```

再把原来的 `target_include_directories` 和 `target_link_libraries` 两行改成：

```cmake
target_include_directories(ft_image_input PRIVATE ${catkin_INCLUDE_DIRS} ${OpenCV_INCLUDE_DIRS})
target_link_libraries(ft_image_input ${catkin_LIBRARIES} ${OpenCV_LIBRARIES})
```

`imgproc` 是 OpenCV 的图像处理模块。第一行告诉编译器去哪找头文件，第二行把编译后的节点和 OpenCV 库链接起来。在 `package.xml` 里也加上 `<depend>libopencv-dev</depend>`，声明这个开发依赖。

## 3. 在 `image_input.cpp` 里生成掩膜

**先在文件顶部加头文件：**

```cpp
#include <opencv2/imgproc.hpp>           // cvtColor 和 inRange
#include <sensor_msgs/image_encodings.h> // BGR8 和 MONO8 图像格式
#include <vector>                       // 用来接收 YAML 中的整数列表
```

**再在 `ros::NodeHandle node;` 后面加参数读取：**

```cpp
// "~" 表示从当前节点自己的参数空间读取。
// 这里对应 launch 文件中写在 <node> 内的 <rosparam>。
ros::NodeHandle private_node("~");
std::vector<int> lower_hsv;
std::vector<int> upper_hsv;

// getParam 把 YAML 中的列表读进 vector。
// 每个列表必须有三个数，才能依次取出 H、S、V。
if (!private_node.getParam("blue_hsv/lower", lower_hsv) ||
    !private_node.getParam("blue_hsv/upper", upper_hsv) ||
    lower_hsv.size() != 3 || upper_hsv.size() != 3) {
  ROS_FATAL("Expected blue_hsv/lower and blue_hsv/upper with three integers each");
  return 1;
}

// cv::Scalar 在这里用来把 H、S、V 三个数作为一组交给 OpenCV。
const cv::Scalar blue_lower(lower_hsv[0], lower_hsv[1], lower_hsv[2]);
const cv::Scalar blue_upper(upper_hsv[0], upper_hsv[1], upper_hsv[2]);
```

这段放在回调外，所以**节点启动时读一次配置**。然后把 `on_image` 的捕获列表改成下面这样，让回调能使用刚读到的上下限：

```cpp
[&debug_pub, &latest_camera_info, &blue_lower, &blue_upper]
```

在 `on_image` 里，把原来的 `toCvShare(msg)` 改成明确按 **BGR** 取图。BGR 表示每个像素按蓝、绿、红的顺序存放：

```cpp
const auto image = cv_bridge::toCvShare(msg, sensor_msgs::image_encodings::BGR8);
```

最后，把 `debug_pub.publish(msg);` **替换**为下面这段：

```cpp
// cvtColor 读取 BGR 图像，把转换后的结果写到 hsv。
cv::Mat hsv;
cv::cvtColor(image->image, hsv, cv::COLOR_BGR2HSV);

// inRange 逐个检查像素。H、S、V 都在范围内就写 255（白色），
// 只要有一个超出范围就写 0（黑色）。
cv::Mat mask;
cv::inRange(hsv, blue_lower, blue_upper, mask);

// mask 只有一个通道，所以用 MONO8 格式发布。
// 传入原图的 msg->header，保留这帧图像的时间戳与坐标系。
const sensor_msgs::ImagePtr mask_msg =
    cv_bridge::CvImage(msg->header, sensor_msgs::image_encodings::MONO8, mask)
        .toImageMsg();
debug_pub.publish(mask_msg);
```

## 4. 编译并在 rqt 里验证

**先保存 C++ 文件和配置文件。** 保持 `roscore`、`blue_1.bag` 回放和 rqt 运行，停掉旧的 `ft_image_input`。在容器里编译：

```bash
cd /root/ros_ws/catkin_ws
catkin_make
```

编译成功后，在同一个终端执行：

```bash
source devel/setup.bash
roslaunch ft_detector blue_mask.launch
```

rqt 继续选 **`/ft/debug/image`**。先看两点：**画面是否变成随录像变化的黑白图，蓝灯条附近是否出现白色区域。** 如果画面全黑、白块太多，或者灯条只剩一点，把你看到的现象告诉我，我们就对照 H、S、V 的含义，一次改一项，看看哪一个条件筛得太宽或太窄。

> cpp代码这样，你检查一下

<details><summary>2 previous messages</summary>

> 我先读你上传的 C++ 代码，按节点启动、相机参数订阅和蓝色掩膜这几部分检查，重点找会影响编译或运行的问题。
>
> <details><summary>Ran a command</summary>
>
> - Ran `nl -ba /workspace/attachments/91356fa3-5330-4219-931a-3df9cd478a66/jiedian.md
> command -v catkin_make
> command -v docker
> command -v g++`
>
> </details>
> </details>

我检查了 `jiedian.md`。**第 56 行需要改成 `debug_pub.publish(mask_msg);`。** 你已经生成了黑白掩膜，也把它转成了 ROS 图像消息 `mask_msg`，但最后发布的 `msg` 还是回调收到的彩色原图。所以这版即使编译成功，rqt 里看到的也仍是彩色画面。

把发布这部分改成：

```cpp
const sensor_msgs::ImagePtr mask_msg =
    cv_bridge::CvImage(msg->header, sensor_msgs::image_encodings::MONO8, mask)
        .toImageMsg();

debug_pub.publish(mask_msg);
```

这里 `msg->header` 提供原图的**时间戳和坐标系**，`mask` 提供新的**黑白像素**。`mask_msg` 就是把这两部分装在一起的输出消息。

其余流程从源码看接得对：启动时读取 HSV 参数，回调里把 BGR 转成 HSV，再用 `inRange` 生成掩膜。相机参数的 `if` 在生成掩膜之前已经闭合，所以第一帧即使早于 `CameraInfo` 到达，也能生成掩膜。

我做的是源码检查。改完记得**保存**，重新 `catkin_make`，再用 `roslaunch ft_detector blue_mask.launch` 启动，让 launch 加载 YAML。运行后可以检查：

```bash
rostopic echo -n 1 /ft/debug/image/encoding
```

看到 `mono8`，并且 rqt 显示黑白画面，就确认掩膜已经发出来了。

> 按你的代码，54行的 .toImageMsg();是什么，还有55行已经有debug_pub.publish(msg);了，56行还需要改吗

找到你文件里的 `debug_pub.publish(msg);`，**把这一行替换成 `debug_pub.publish(mask_msg);`**。按代码内容找就行。最后保留一次 `publish`。

`.toImageMsg()` 是 `cv_bridge::CvImage` 的成员函数。它把 OpenCV 的黑白掩膜转成 ROS 能发布的图像消息。原来那条跨行的语句可以拆开写，意思一样：

```cpp
// 把原图的消息头、黑白图的编码和掩膜像素放在一起。
const cv_bridge::CvImage mask_image(
    msg->header, sensor_msgs::image_encodings::MONO8, mask);

// 调用 mask_image 对象的方法，得到可以发布的 ROS 消息。
const sensor_msgs::ImagePtr mask_msg = mask_image.toImageMsg();

// 把黑白掩膜发到 /ft/debug/image。
debug_pub.publish(mask_msg);
```

`msg` 是回调收到的**彩色原图**，`mask_msg` 是你刚生成的**黑白掩膜**。如果保留两条 `publish`，每次回调就会往同一个话题发两张图。这里我们让 rqt 看掩膜，所以发布 `mask_msg`。

> ok,现在麻烦再检查一遍cpp，看看有没有问题

<details><summary>2 previous messages</summary>

> 我会检查你这次上传的 `image_input.cpp`，确认发布出去的是掩膜，并再过一遍参数读取、订阅和回调。
>
> <details><summary>Explored a file, ran a command</summary>
>
> <details><summary>Explored a file</summary>
>
> - Read `./attachments/ab384a4e-16b1-4cc8-ade7-3d479a57ec83/image_input.cpp`
>
> </details>
>
> - Ran `command -v catkin_make
> ls -ld /opt/ros/noetic /usr/include/opencv4 2>/dev/null`
>
> </details>
> </details>

检查了你这次上传的 `image_input.cpp`。**上一版的问题已经修好**：第 55 行只调用了一次 `debug_pub.publish(mask_msg);`，发布的是刚生成的黑白掩膜。

我也核对了参数读取、压缩图像订阅和回调。源码里没有发现会阻止这一步运行的其他问题。掩膜用 `MONO8` 编码，并带上了原图的时间戳和坐标系。第 42–55 行都在 `try` 内，可以统一往里缩进一级，读起来更清楚。

这次是源码检查。下一步在容器里执行 `catkin_make`，再用 `roslaunch ft_detector blue_mask.launch` 启动，让 launch 加载 HSV 参数。**rqt 的 `/ft/debug/image` 显示随录像变化的黑白图**，就说明掩膜发布跑通了。

> 效果这样，我怎么判断hsv哪个参数能优化，你能判断吗，如果能请教我判断并告诉我调的值的含义

<details><summary>3 previous messages</summary>

> 我先看录屏里掩膜漏掉了哪些区域、选进了哪些背景，再结合你现在的阈值，判断该优先试调哪个值。
>
> <details><summary>Ran 3 commands</summary>
>
> - Ran `command -v ffprobe
> command -v ffmpeg
> pwd`
> - Ran `ffprobe -v error -show_entries format=duration:stream=width,height,codec_name,r_frame_rate -of json '/workspace/attachments/35c00d52-bc0e-410a-b1d6-5143a4920aed/录屏 2026-11-23 23-13-51.webm'
> ls -a /workspace`
> - Ran `mkdir -p /workspace/work/hsv_review
> ffmpeg -hide_banner -loglevel error -i '/workspace/attachments/35c00d52-bc0e-410a-b1d6-5143a4920aed/录屏 2026-11-23 23-13-51.webm' -vf 'fps=1,scale=640:400,tile=3x3' -frames:v 1 -y /workspace/work/hsv_review/contact.jpg`
>
> </details>
>
> Viewed an image
> </details>

我看了录屏。**中间几条细竖白线在多帧里都能看到，左侧反复出现一簇碎白点，中间上方偶尔还会出现一条横白线。** 说明掩膜已经筛出了轮廓。接下来要看的是，能不能减少这些额外白块，同时保住中间的竖条。

**我建议第一轮只把 `V` 下限从 `80` 提到 `120`。** 这是一个对照实验。录屏里的白色只表示该像素通过了筛选，原来的 H、S、V 已经看不到了。所以，从黑白图可以判断**哪里需要改善**，具体该改哪个值，要靠对照原图或一次只改一个参数来验证。

## 三个参数分别怎么判断

| 参数          | 它管什么                                                    | 什么现象值得调它                                             |
| ------------- | ----------------------------------------------------------- | ------------------------------------------------------------ |
| **H，色相**   | 像素偏什么颜色。OpenCV 中 `90` 附近偏青，`120` 附近是蓝色。 | 原图里杂点偏青、目标偏蓝，可以试着**提高 H 下限**。杂点偏紫，可以试着**降低 H 上限**。 |
| **S，饱和度** | 颜色有多浓。灰白区域的 S 较低，鲜艳的蓝色 S 较高。          | 原图里杂点发灰、目标颜色更浓，可以**提高 S 下限**。如果蓝灯很亮、中心接近白色，而且掩膜里只剩蓝色边缘，可以试着**降低 S 下限**。 |
| **V，亮度**   | 像素有多亮。`V` 下限越高，能通过的像素就必须越亮。          | 原图里杂点比目标暗，可以**提高 V 下限**。如果调高后目标的暗边或较暗的灯条也消失了，就把它往回调。 |

## 这次怎么试

只改 `config/blue_hsv.yaml` 里的第三个下限值：

```yaml
blue_hsv:
  lower: [90, 60, 120]  # H 和 S 沿用原值，V 从 80 提到 120
  upper: [135, 255, 255]
```

保存后重启 `roslaunch ft_detector blue_mask.launch`，尽量看**同一段录像**，比较左侧碎点和中间竖条。

- **碎点少了，竖条仍然完整**：`120` 可以作为下一轮的基线。
- **碎点少了，竖条也变细或断开**：试 `100`，看能否保住竖条。
- **两边几乎没变化**：先恢复 `80`，再对照原图，看杂点是偏灰还是偏青，分别决定下一轮试 `S` 还是 `H`。

那条横白线可以单独观察。**如果它和竖条的颜色、亮度很接近，下一步用轮廓的方向来区分会更直接。** 判断一次调参是否有效，要同时看两件事：杂点有没有变少，原本能看见的竖条有没有变差。

> 我调了几次不同的值变化不是很明显，都大差不差，具体需要能达到什么效果，能后面再调或者直接用初始试值吗

**可以先用初始试值，等做完轮廓筛选再调。** 从你前面的录屏看，中间的细竖条在多帧里都能看出来。如果你试的几组值效果接近，就先恢复 `lower: [90, 60, 80]`、`upper: [135, 255, 255]`，把这组值当作基线。

这一小步的验收标准是：**在几帧灯条清楚可见的画面里，对照原图，确认大部分灯条在掩膜上有一段连续、可辨认的白色区域。** 左侧零碎白点和偶尔出现的横白条可以先留着，下一步用轮廓的**面积、形状和方向**来区分。值得回头优先调 HSV 的情况是，原图里明明清楚可见的灯条，在掩膜里却经常整条消失或断成许多小点。

如果你想确认前几次修改确实生效，可以在**重启 `blue_mask.launch` 后**查一下：

```bash
rosparam get /ft_image_input/blue_hsv
```

你的节点只在启动时读取 YAML 里的阈值。确认读到的是试过的新值后，如果画面还是差不多，就可以继续做下一步：**用 `cv::findContours` 找出白色区域的边界，画到调试图上，看每条灯在代码里会被识别成几个轮廓。**

> ok接下来做什么

接下来做**轮廓提取**。你现在有了黑白掩膜，轮廓就是掩膜里每块相连白色区域的外边界。把这些边界画回彩色原图，就能看出：**一条灯条在掩膜里是完整的一块，还是断成了好几块。**

## 改 `image_input.cpp`

在 `on_image` 回调里，保留生成掩膜的这行：

```cpp
cv::inRange(hsv, blue_lower, blue_upper, mask);
```

紧接着，把后面创建和发布 `mask_msg` 的代码替换成：

```cpp
// contours 是一组轮廓。每条轮廓又是一组像素坐标 cv::Point。
std::vector<std::vector<cv::Point>> contours;

// 从黑白掩膜里找外边界，结果写入 contours。
// RETR_EXTERNAL 只取最外层边界。
// CHAIN_APPROX_SIMPLE 省略直线段上的中间点，让轮廓用更少的点表示。
cv::findContours(mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

// clone() 复制一份彩色图，供我们在上面画线。
cv::Mat debug_image = image->image.clone();

// -1 表示画出所有轮廓，(0, 255, 0) 在 BGR 顺序里是绿色，2 是线宽。
cv::drawContours(debug_image, contours, -1, cv::Scalar(0, 255, 0), 2);

// 这次输出的是画过轮廓的彩色图，所以用 BGR8。
// 从输入消息带上原来的时间戳和坐标系。
const cv_bridge::CvImage output_image(
    msg->header, sensor_msgs::image_encodings::BGR8, debug_image);
debug_pub.publish(output_image.toImageMsg());
```

这里有两张图。**`mask` 给 OpenCV 找轮廓，`debug_image` 给你在 rqt 里看轮廓画到了哪里。** 这两步用到的 `imgproc.hpp` 和 `<vector>` 已经在你的代码里。

## 怎么验收

保存文件，在容器的 `/root/ros_ws/catkin_ws` 里运行 `catkin_make`。编译成功后，重启 `roslaunch ft_detector blue_mask.launch`，让 `blue_1.bag` 保持回放。rqt 继续看 `/ft/debug/image`，这次应该看到**彩色原图加绿色边界**。

找几帧灯条清楚的画面，观察**一条灯条对应几个绿框轮廓**，以及左侧碎点和横条是否也被圈了出来。背景被画出来是这一步的预期结果，因为我们画了全部轮廓。等这一步跑通，再根据你实际看到的形状，决定先用面积还是方向来筛。

> 我现在不太明白，上一步的黑白掩膜是什么，这一步又是在做什么，请给我介绍一下2的流程，并说明最终要达到哪些目的，注意事项是什么

第 2 节要做到的是：**从一帧彩色图像里找出能确认的装甲板，在原图上标出它们的位置、编号和大小。** 中间有三个层次：先找符合颜色条件的**像素**，再找像灯条的**区域**，最后把左右两根灯条配成一块**装甲板**。

## 黑白掩膜是什么？这一步又在做什么？

**掩膜是一张和原图同样大的黑白图。** 对原图的每个像素，`cv::inRange` 检查它的 H、S、V 是否都在设定范围内。符合条件的位置写成白色 `255`，其余位置写成黑色 `0`。比如原图某个位置是符合条件的蓝色，掩膜的**同一个位置**就是白色。

你录屏里**中间的细竖条、左侧的碎点，还有偶尔出现的横条**，都是通过了颜色筛选的区域。到这一步，我们知道了哪些像素符合颜色条件。接下来要判断这些像素聚在一起是什么形状。

**轮廓就是一块相连白色区域的边界。** `cv::findContours` 会把边界上的像素坐标找出来。刚才那段代码再用 `cv::drawContours` 把边界画回彩色原图，所以 rqt 会从黑白掩膜切换为**彩色原图加绿线**。这一步的作用是让你看清，原图里的一根灯条，在程序里对应一条完整轮廓，还是断成了几小块。

## 第 2 节的完整流程

| 步骤           | 程序在做什么                                                 | 怎么判断这一小步做对了                                       |
| -------------- | ------------------------------------------------------------ | ------------------------------------------------------------ |
| ① 颜色分割     | 把原图转成 HSV，用阈值选出符合颜色条件的像素，得到黑白掩膜。 | 原图里清楚可见的灯条，大部分在掩膜里有成片的白色区域。       |
| ② 提取轮廓     | 找出白色区域的外边界，把它们画回原图观察。**这是你现在要验证的一步。** | 绿线能圈住灯条，碎点和横条也各自有边界。                     |
| ③ 筛选单根灯条 | 看轮廓有多大、是否细长、方向是否接近竖直，留下可能是灯条的区域。 | 左侧碎点和横条大多被筛掉，清楚的竖灯条仍然保留。             |
| ④ 左右灯条配对 | 比较两根候选灯条的高度、方向和间距，判断它们能不能组成一块装甲板，再区分大小。 | 识别框能围住同一块板的左右两根灯条；同一帧有多块清楚的板时，能分别框出来。 |
| ⑤ 显示结果     | 在 `/ft/debug/image` 上画识别框、编号和大小标记，用 rqt 查看。 | 看着原视频就能对照每个框画在哪里、识别成了哪种大小。         |

## 最终验收注意什么

- **蓝色和红色都要测。** 现在先用蓝色跑通。红色的 H 跨过 OpenCV 色相范围的首尾，所以之后要取两个 H 范围，再把两个掩膜合起来。
- **大小判断要考虑远近。** 同一块板离相机越远，图上的像素间距越小。后面可以用**两灯间距相对于灯条高度的比例**来判断大小。
- **遮挡、半截灯条优先跳过可疑配对。** 同一帧出现多个候选时，尤其注意是否把不同装甲板的灯条配到了一起。编号能区分当前这一帧的识别结果即可。
- **按问题出现的步骤排查。** 原图有灯条、掩膜里却没白块，就查 HSV；掩膜有白块、筛选后没剩灯条，就查面积和形状条件；两根灯条都保留了但没框成板，就查配对条件。阈值继续放在 YAML 里。

**你现在只要验第 ② 步。** 先找几帧灯条清楚的录像，看绿线是否贴着它们的边界。这个中间结果看懂了，接下来再筛面积和方向，你就能直接判断是哪个条件把某个轮廓留下或去掉了。

> 我讲讲我的理解，你看看哪里不对或者可以补充，先画黑白掩模图，把装甲板边界坐标找出来，然后通过找到的坐标把边界在彩色图上表示出来，在彩色图上可以看到边界是大了还是小了，再反过来调hsv调整边框

你的流程理解对了。**需要改一个词：这一步找的是「白色区域的边界」**。一块白色区域可能是一根灯条、灯条的一小段，也可能是符合 HSV 条件的背景。**整块装甲板的识别框，要等后面把左右两根灯条配成一对才会得到。**

你说的「把边界在彩色图上表示出来」是对的。掩膜和原图一样大，同一个 `(x, y)` 对应同一个像素，所以可以直接把找到的轮廓画回原图。彩色图能帮你判断的是**哪些像素被选多了、哪些被选漏了**：

- **原图里的灯条很完整，绿线却只圈到一小截**，就回看掩膜，检查是不是 HSV 把其余部分筛掉了。
- **绿线把灯条和旁边的一片背景一起圈住**，说明它们在掩膜里连成了一块，可以检查 HSV 是否把邻近背景也选了进来。
- **灯条已经被圈得比较完整，旁边还有单独的碎点或横条**，就可以进入下一步，用面积和形状筛掉它们。

所以你可以这样记：**HSV 决定哪些像素变白，轮廓提取找出白块的边界，画回原图帮你判断筛得怎么样。** 调 HSV 改变的是入选的像素，绿线会随白色区域的变化一起变。

> 你说的“把创建和发布 `mask_msg` 的代码替换”是哪行代码
>
> User context
>
> Images:
> - `https://sdmntprwestus3.oaiusercontent.com/files/00000000-5dac-81fd-91d6-aace9070c828/raw?se=2026-11-29T07%3A06%3A29Z&sp=r&sv=2026-06-06&sr=b&scid=be0320c3-ae54-41ce-b857-a5c046ad5f90&skoid=0b778285-7b0b-4cdc-ac3b-fb93e8c3686f&sktid=a48cca56-e6da-484e-a814-9c849652bcb3&skt=2026-11-29T00%3A02%3A46Z&ske=2026-11-30T00%3A02%3A46Z&sks=b&skv=2026-06-06&sig=H3KCSnXCqnvcz1SrWbNoR5oE3Svyz%2BRkuoW/34a0WGU%3D`

截图里，**替换第 52～55 行**，就是下面这四行：

```cpp
const sensor_msgs::ImagePtr mask_msg =
    cv_bridge::CvImage(msg->header, sensor_msgs::image_encodings::MONO8, mask)
        .toImageMsg();
debug_pub.publish(mask_msg);
```

第 **51 行**的 `cv::inRange(hsv, blue_lower, blue_upper, mask);` **保留**，因为找轮廓还需要它生成的 `mask`。

把前面那段从 `std::vector<std::vector<cv::Point>> contours;` 到 `debug_pub.publish(output_image.toImageMsg());` 的代码贴到第 52～55 行的位置。贴完后，第 51 行下面就直接开始找轮廓，整段仍在 `try` 的右花括号里面。

> 彩色图加绿色边界出来了，现在一条灯条刚好对应一个绿框轮廓，然后在现在的图里一块装甲板有两个灯条，效果还行

**轮廓提取这一步通过了。** 你看到一根灯条对应一个轮廓，说明这几帧里的蓝色掩膜把灯条保留得比较完整。一块装甲板的两根灯条也能分别圈出来。下一步先**按面积筛掉零碎的小轮廓**，让后面配对时少处理一些杂点。

### 1. 在 YAML 里加一个面积下限

在 `config/blue_hsv.yaml` 末尾加这一行，和 `blue_hsv:` 顶格对齐：

```yaml
min_contour_area: 12.0
```

`12.0` 是试值，单位是**平方像素**。`cv::contourArea` 算的是轮廓围起来的面积。面积小于这个值的轮廓，这一轮就跳过。

### 2. 让 C++ 读取这个值

在 `image_input.cpp` 里，紧接着 `blue_lower` 和 `blue_upper` 的定义添加：

```cpp
double min_contour_area = 0.0;
if (!private_node.getParam("min_contour_area", min_contour_area)) {
  ROS_FATAL("Missing parameter: min_contour_area");
  return 1;
}
```

然后在 `on_image` 的捕获列表末尾加上 `&min_contour_area`。这样图像回调就能读到节点启动时从 YAML 加载的面积下限。

### 3. 把「一次画全部」改成「逐个检查再画」

找到原来的 `cv::drawContours(debug_image, contours, -1, ...)`，只替换这一行：

```cpp
const int contour_count = static_cast<int>(contours.size());
for (int i = 0; i < contour_count; ++i) {
  const double area = cv::contourArea(contours[i]);
  if (area < min_contour_area) {
    continue;  // 这个轮廓太小，直接检查下一个。
  }

  // 这里传 i，只画当前通过面积检查的这一条轮廓。
  cv::drawContours(debug_image, contours, i, cv::Scalar(0, 255, 0), 2);
}
```

保存、重新 `catkin_make`，再重启 `blue_mask.launch`。在 rqt 里对照同一段录像，**如果碎点少了，而清楚可见的两根灯条仍分别有绿线，这轮就达到了目的**。如果较远处的灯条也被筛掉，就把面积下限调低。面积够大的横条可能还会留下，下一轮再用方向来区分。

> 你说的碎点、小轮廓是什么，我用肉眼看好像没看到

**碎点**是黑白掩膜里很小、和灯条分开的白块，比如几个连在一起的白色像素。程序找到这块白色区域的边界，得到的就是一条**小轮廓**。画回彩色图时，它可能只像一个绿点或一小截绿线，窗口缩小后容易看漏。

我前面说的碎点，是指你**早先那段黑白录屏左侧**偶尔出现的细白点和短白线。你现在这几帧可能没有它们。如果原图里只有一块板，两根灯条各有一圈绿线，画面上也没有额外的绿线，那这几帧的轮廓结果就已经很干净了。

**面积筛选有没有用，要看画面里原本有没有小轮廓可筛。** `12.0` 只是试值。如果加了筛选后肉眼看不出变化，只要两根灯条仍然圈得完整，就可以先继续。等后面遇到确实多圈了小白块的画面，再用那一帧验证面积阈值。

> &#x20; `blue_lower` 和 `blue_upper` 的定义是这两行吗“const cv::Scalar blue_lower(lower_hsv[0], lower_hsv[1], lower_hsv[2]);\
> &#x20; const cv::Scalar blue_upper(upper_hsv[0], upper_hsv[1], upper_hsv[2]);“

对，就是这两行。`blue_lower` 和 `blue_upper` 各把从 YAML 读到的三个数按 **H、S、V** 的顺序装进一个 `cv::Scalar`，供 `cv::inRange` 使用。

把读取 `min_contour_area` 的那段代码加在 **`blue_upper` 这一行的分号后面**，也就是 `image_transport::ImageTransport transport(node);` 前面。这个位置在 `main()` 里，节点启动时会读取一次面积阈值。

> 这一次catkin_make报错了“/root/ros_ws/catkin_ws/src/ft_detector/src/image_input.cpp: In lambda function:\
> /root/ros_ws/catkin_ws/src/ft_detector/src/image_input.cpp:66:18: error: ‘min_contour_area’ is not captured\
> &#x20;  66 |       if (area < min_contour_area) {\
> &#x20;     \|                  ^\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\
> /root/ros_ws/catkin_ws/src/ft_detector/src/image_input.cpp:41:83: note: the lambda has no capture-default\
> &#x20;  41 |   const auto on_image = [&debug_pub, &latest_camera_info, &blue_lower, &blue_upper]\(const sensor_msgs::ImageConstPtr& msg) {\
> &#x20;     \|                                                                                   ^\
> /root/ros_ws/catkin_ws/src/ft_detector/src/image_input.cpp:23:10: note: ‘double min_contour_area’ declared here\
> &#x20;  23 |   double min_contour_area = 0.0;\
> &#x20;     \|          ^\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\
> make[2]: \*\*\* [ft_detector/CMakeFiles/ft_image_input.dir/build.make:63: ft_detector/CMakeFiles/ft_image_input.dir/src/image_input.cpp.o] Error 1\
> make[1]: \*\*\* [CMakeFiles/Makefile2:1540: ft_detector/CMakeFiles/ft_image_input.dir/all] Error 2\
> make[1]: \*\*\* Waiting for unfinished jobs....\
> [ 95%] Linking CXX executable /root/ros_ws/catkin_ws/devel/lib/smb_highlevel_controller/obstacle_monitor\
> [ 95%] Built target obstacle_monitor\
> make: \*\*\* [Makefile:141: all] Error 2\
> Invoking "make -j32 -l32" failed\
> ”

第 23 行已经定义了 `min_contour_area`。这次漏改的是**第 41 行 `on_image` 的捕获列表**。把回调的开头改成：

```cpp
const auto on_image =
    [&debug_pub, &latest_camera_info, &blue_lower, &blue_upper, &min_contour_area](
        const sensor_msgs::ImageConstPtr& msg) {
```

方括号 `[...]` 是 **lambda 的捕获列表**，用来告诉 C++ 回调可以访问哪些外部变量。`&min_contour_area` 表示按引用捕获，让回调可以读取 `main()` 里从 YAML 加载的那个面积阈值。

保存后重新执行 `catkin_make`。看这类编译日志时，优先看第一条 `error:`。这里第 66 行是使用变量的地方，第 41 行是需要修改的地方，后面的 `make ... Error 2` 是这次编译失败逐层传上去的结果。

> 少了很多，但还有一些

> 碎块少了很多，但还有差不多1/4没去除

只要原来清楚可见的两根灯条还保留着，**面积筛选这一步就达到了目的**。剩下的碎块可以用形状继续筛。先保留你现在的面积阈值，这一轮只加一个条件：**轮廓要足够细长**。

## 1. 用长边除以短边

我们用 `cv::minAreaRect` 给每个轮廓套一个能旋转的最小矩形。灯条斜着时，矩形也能跟着倾斜。拿到矩形后，用**长边 ÷ 短边**衡量它有多细长。例如 `20 × 5` 的比值是 `4`，`10 × 8` 的比值是 `1.25`。

在 `config/blue_hsv.yaml` 里，和 `min_contour_area` 同一层加上：

```yaml
min_contour_aspect_ratio: 2.0
```

`2.0` 是第一轮试值，意思是长边至少要达到短边的两倍。

## 2. 把检查加到现有循环里

先在 `main()` 里，**紧跟读取 `min_contour_area` 的那段代码之后**加上：

```cpp
double min_contour_aspect_ratio = 0.0;
if (!private_node.getParam("min_contour_aspect_ratio", min_contour_aspect_ratio)) {
  ROS_FATAL("Missing parameter: min_contour_aspect_ratio");
  return 1;
}
```

文件顶部加 `#include <algorithm>`，供 `std::max` 和 `std::min` 使用。然后在 `on_image` 的方括号 `[...]` 末尾补上 `&min_contour_aspect_ratio`，就像上次捕获面积阈值一样。

最后，在遍历轮廓的 `for` 循环里，**面积检查之后、`cv::drawContours(...)` 之前**插入：

```cpp
const cv::RotatedRect box = cv::minAreaRect(contours[i]);
const double long_side = std::max(box.size.width, box.size.height);
const double short_side = std::min(box.size.width, box.size.height);

// 短边为 0 时先跳过，避免除以 0。
if (short_side <= 0.0 || long_side / short_side < min_contour_aspect_ratio) {
  continue;
}
```

保存、重新 `catkin_make`，再重启 `blue_mask.launch`。**对照同一段录像，看偏圆、偏方的碎块有没有减少，以及两根灯条是否仍分别有绿线。** 如果横着的细条还在，这是预期现象：它也可能满足长短边比例，下一步再用方向区分。

> 剩下的碎块先不理，先继续推进

先保留现有筛选，**开始做灯条配对**。这轮用 `blue_1.bag` 验证一个结果：原图上两根属于同一块装甲板的灯条，能被**同一个黄色框**围住。原有的绿色轮廓也继续画，这样你能看出来黄框是由哪两个候选组成的。

## 1. 把配对条件放进 YAML

在 `config/blue_hsv.yaml` 末尾加：

```yaml
light_pair:
  min_height_ratio: 0.65
  max_y_offset_ratio: 0.50
  min_x_gap_ratio: 0.80
  max_x_gap_ratio: 6.00
```

这组是**初始试值**。配对时，我们检查三件事：

| 检查项               | 怎么算                          | 用来排除什么               |
| -------------------- | ------------------------------- | -------------------------- |
| 两根灯条长度是否接近 | 较短的长度 ÷ 较长的长度         | 一长一短、明显不匹配的轮廓 |
| 上下是否大致对齐     | 中心点的纵向距离 ÷ 平均灯条长度 | 一上一下、相差太远的轮廓   |
| 左右间距是否合理     | 中心点的横向距离 ÷ 平均灯条长度 | 几乎重叠或离得太远的轮廓   |

这里用**比例**是因为同一块板离相机远一点时，灯条和间距在图上通常都会变小。用灯条自身的长度做参照，同一组条件就能适用于更多画面。

## 2. 在 `main()` 里读取配置

把这段放在你已有的轮廓筛选参数读取之后、`on_image` 定义之前：

```cpp
struct LightPairParams {
  double min_height_ratio;
  double max_y_offset_ratio;
  double min_x_gap_ratio;
  double max_x_gap_ratio;
};

LightPairParams pair_params{};
if (!private_node.getParam("light_pair/min_height_ratio", pair_params.min_height_ratio) ||
    !private_node.getParam("light_pair/max_y_offset_ratio", pair_params.max_y_offset_ratio) ||
    !private_node.getParam("light_pair/min_x_gap_ratio", pair_params.min_x_gap_ratio) ||
    !private_node.getParam("light_pair/max_x_gap_ratio", pair_params.max_x_gap_ratio)) {
  ROS_FATAL("Missing light_pair parameters");
  return 1;
}
```

文件顶部加 `#include <cmath>`，给下面的 `std::abs` 用。如果还没有 `#include <algorithm>`，也加上，给 `std::min` 和 `std::max` 用。然后在 `on_image` 的捕获列表 `[...]` 最后加 **`&pair_params`**，和上次捕获 `&min_contour_area` 一样。

## 3. 保存通过筛选的候选，再两两配对

在现有的**轮廓筛选 `for` 循环之前**加：

```cpp
std::vector<cv::RotatedRect> light_candidates;
```

在循环内部，**各项筛选之后、画绿色轮廓之前**加：

```cpp
light_candidates.push_back(box);
```

这里的 `box` 是上一轮 `cv::minAreaRect(contours[i])` 算出来的旋转矩形。如果你还没加那行，就在 `push_back` 上方补上：

```cpp
const cv::RotatedRect box = cv::minAreaRect(contours[i]);
```

最后，在**整个轮廓筛选循环结束以后、创建 `output_image` 之前**加配对代码：

```cpp
// i 固定第一根候选，j 从 i + 1 开始，每一对只检查一次。
for (std::size_t i = 0; i < light_candidates.size(); ++i) {
  for (std::size_t j = i + 1; j < light_candidates.size(); ++j) {
    const cv::RotatedRect& a = light_candidates[i];
    const cv::RotatedRect& b = light_candidates[j];

    // 旋转矩形的长边作为灯条长度。
    const double length_a = std::max(a.size.width, a.size.height);
    const double length_b = std::max(b.size.width, b.size.height);
    const double average_length = (length_a + length_b) / 2.0;
    if (average_length <= 0.0) {
      continue;
    }

    const double height_ratio = std::min(length_a, length_b)
                              / std::max(length_a, length_b);
    const double y_offset_ratio = std::abs(a.center.y - b.center.y) / average_length;
    const double x_gap_ratio = std::abs(a.center.x - b.center.x) / average_length;

    if (height_ratio < pair_params.min_height_ratio ||
        y_offset_ratio > pair_params.max_y_offset_ratio ||
        x_gap_ratio < pair_params.min_x_gap_ratio ||
        x_gap_ratio > pair_params.max_x_gap_ratio) {
      continue;
    }

    // 这里的 | 取一个能同时包住两个小矩形的大矩形。
    const cv::Rect pair_box = a.boundingRect() | b.boundingRect();
    cv::rectangle(debug_image, pair_box, cv::Scalar(0, 255, 255), 2);
  }
}
```

保存、`catkin_make`，再重启 `blue_mask.launch`。**先找一帧只有一块清楚装甲板的画面，确认两条绿轮廓被一个黄框围住。** 这版会画出所有满足条件的候选对。如果同一根灯条进了两个黄框，就把那一帧记下来，后面处理多块板时可以用它验证配对是否选对了。

> 你看，我这里on_image定义是在42,轮廓筛选不是到55左右了吗，那怎么能放在已有的轮廓筛选参数读取之后、\`on_image\` 定义之前。
>
> User context
>
> Images:
> - `https://sdmntpreastus3.oaiusercontent.com/files/00000000-27a0-8212-8cae-fa2593fb8538/raw?se=2026-11-29T07%3A06%3A23Z&sp=r&sv=2026-06-06&sr=b&scid=be0320c3-ae54-41ce-b857-a5c046ad5f90&skoid=0b778285-7b0b-4cdc-ac3b-fb93e8c3686f&sktid=a48cca56-e6da-484e-a814-9c849652bcb3&skt=2026-11-28T23%3A00%3A00Z&ske=2026-11-29T23%3A00%3A00Z&sks=b&skv=2026-06-06&sig=gq3xzceHuj4UzywrqPHbkaAf9EKz1oL5lPGVJC/Qkqk%3D`

**就放在截图第 40 行的空白处**，也就是 `camera_info_sub` 那条语句结束后、第 42 行 `const auto on_image = ...` 之前。把 `struct LightPairParams` 和读取 `light_pair` 参数的整段代码放在那里。

我前面说的「轮廓筛选参数读取」，指的是 `main()` 前面这句：

```cpp
private_node.getParam("min_contour_area", min_contour_area)
```

**读阈值和用阈值是两件事。** 节点启动时从 YAML 读一次 `min_contour_area`。之后每收到一帧图像，才在你截图第 67 行用 `if (area < min_contour_area)` 筛轮廓。

`pair_params` 也一样。在第 40 行读取它，然后在 `on_image` 的方括号 `[...]` 里，紧接 `&min_contour_area` 加上 **`, &pair_params`**。这样每一帧执行配对时，回调都能用到启动时读好的值。

> 3\. 保存通过筛选的候选，再两两配对这里的代码分别加在哪里
>
> User context
>
> Images:
> - `https://sdmntprwestus3.oaiusercontent.com/files/00000000-8ea8-81fd-a8be-45b520458f7f/raw?se=2026-11-29T07%3A06%3A23Z&sp=r&sv=2026-06-06&sr=b&scid=be0320c3-ae54-41ce-b857-a5c046ad5f90&skoid=0b778285-7b0b-4cdc-ac3b-fb93e8c3686f&sktid=a48cca56-e6da-484e-a814-9c849652bcb3&skt=2026-11-28T23%3A42%3A53Z&ske=2026-11-29T23%3A42%3A53Z&sks=b&skv=2026-06-06&sig=muij/nK%2BoYYP2Pg/Q6qxOjeVSCU7UsFwUsbGVVpvJkM%3D`

按你这张截图，第 3 步的代码都加在 `on_image` 的 `try` 里面，分三个位置。

**① 第 80 行后、第 81 行 `for` 前**，创建一个列表，用来存这一帧通过筛选的候选：

```cpp
std::vector<cv::RotatedRect> light_candidates;
```

**② 第 85 行的 `}` 后、第 87 行 `cv::drawContours(...)` 前**，把通过面积筛选的轮廓存进去。这两行要在第 81 行开始的 `for` **里面**。你的截图里还没有定义 `box`，所以两行都加：

```cpp
const cv::RotatedRect box = cv::minAreaRect(contours[i]);
light_candidates.push_back(box);
```

**③ 第 88 行的 `}` 后、第 89 行 `const cv_bridge::CvImage output_image(...)` 前**，贴上一条回复里从 `for (std::size_t i = 0; ...)` 开始的**整段两两配对代码**。这个位置在筛选循环**外面**，此时整帧的候选已经收集齐了。画完黄框，再由原来的 `output_image` 和 `publish` 发布整张图。

记住这个顺序就能找到位置：**循环前建列表 → 循环内存候选 → 循环结束后配对 → 发布图像。** 插入代码后行号会变，按这几条原有语句定位即可。

> launch成功了，识别的很不错，我们的蓝色现在是不是就跑通了

**是的，蓝色识别的第一版已经在 `blue_1.bag` 上跑通了。** 你在 rqt 里看到黄框围住同一块装甲板的两根灯条，说明整条流程已经接上：HSV 选出蓝色像素，轮廓筛选留下灯条候选，配对再把两根灯条组合成一个识别框。

可以把这版记作**蓝色识别基线**。收尾时挑一段同帧有多块装甲板的画面，确认每个黄框都对应自己的两根灯条。若同一根灯条被两个框共用，就记下那一帧，后面用来验证配对是否改对了。

第 2 节接下来还要覆盖**红色识别、大小区分和帧内编号**。现在可以先保留这组蓝色参数，继续推进。

> 好，继续推进，请问需要改cpp文件原本蓝色识别的参数吗

**蓝色阈值直接沿用你已经验证过的那组。** 这一步在 YAML 里新增红色阈值，在 C++ 里生成红色掩膜。红、蓝掩膜各自走一遍你已有的「找轮廓 → 筛候选 → 配对」，这样红灯条和蓝灯条会各自在自己的候选列表里配对。

## 1. 在 YAML 末尾加红色阈值

在 `config/blue_hsv.yaml` 末尾添加，和 `blue_hsv:` 顶格对齐：

```yaml
red_hsv:
  low:
    lower: [0, 60, 80]
    upper: [10, 255, 255]
  high:
    lower: [170, 60, 80]
    upper: [179, 255, 255]
```

OpenCV 的 H 范围是 `0～179`。**色相是一圈**，红色正好在首尾交界处，所以要分别筛 `0～10` 和 `170～179`，再把两个结果合起来。这里也是初始试值，效果用红色录像验证。面积和配对阈值先沿用目前的设置。

## 2. 在 `main()` 里读取红色参数

文件顶部加 `#include <string>`。然后在 `blue_upper` 定义之后、`on_image` 定义之前，加这段：

```cpp
// 读取一个包含 H、S、V 的列表，把结果写进调用方传入的 bound。
const auto read_hsv_bound =
    [&private_node](const std::string& name, cv::Scalar& bound) -> bool {
  std::vector<int> values;
  if (!private_node.getParam(name, values) || values.size() != 3) {
    ROS_FATAL_STREAM("Expected three HSV values for " << name);
    return false;
  }

  bound = cv::Scalar(values[0], values[1], values[2]);
  return true;
};

cv::Scalar red_low_lower, red_low_upper;
cv::Scalar red_high_lower, red_high_upper;

if (!read_hsv_bound("red_hsv/low/lower", red_low_lower) ||
    !read_hsv_bound("red_hsv/low/upper", red_low_upper) ||
    !read_hsv_bound("red_hsv/high/lower", red_high_lower) ||
    !read_hsv_bound("red_hsv/high/upper", red_high_upper)) {
  return 1;
}
```

再在 `on_image` 的 `[...]` 里，紧接 `&pair_params` 加上：

```cpp
, &red_low_lower, &red_low_upper, &red_high_lower, &red_high_upper
```

## 3. 生成两个颜色的掩膜，复用已有配对

在 `on_image` 中找到 `cv::cvtColor(...)`。**紧接它后面**，把原来创建 `mask` 并调用 `inRange` 的两行换成下面这段：

```cpp
cv::Mat blue_mask;
cv::inRange(hsv, blue_lower, blue_upper, blue_mask);

cv::Mat red_low_mask, red_high_mask, red_mask;
cv::inRange(hsv, red_low_lower, red_low_upper, red_low_mask);
cv::inRange(hsv, red_high_lower, red_high_upper, red_high_mask);

// 同一个像素只要在任意一张红色掩膜里是白色，合并后就是白色。
cv::bitwise_or(red_low_mask, red_high_mask, red_mask);

cv::Mat debug_image = image->image.clone();

// 第一遍处理蓝色掩膜，第二遍处理红色掩膜。
for (const cv::Mat& mask : {blue_mask, red_mask}) {
```

现在把这层 `for` 的范围放对：

- **开头**紧挨着原来的 `std::vector<std::vector<cv::Point>> contours;`。从这行开始，到找轮廓、筛选、收集 `light_candidates`、两两配对画黄框，都放在这层 `for` 里面。这样处理每种颜色时，都会从空的候选列表开始。
- **中间**删掉原先那行 `cv::Mat debug_image = image->image.clone();`，因为上面已经在双色循环之前创建了它。两个颜色的结果会画在同一张图上。
- **结尾**在 `const cv_bridge::CvImage output_image(...)` 的正上方补一个 `}`，关掉这层双色循环。这样两种颜色都画完后，每帧只发布一次。

## 4. 用红色 bag 验证

保存、`catkin_make`，再启动 `roslaunch ft_detector blue_mask.launch`。把回放换成普通版 `red_1&3.bag`。文件名带 `&`，所以路径要加引号：

```bash
rosbag play --clock -l "/root/ros_ws/bags/red_1&3.bag" --topics /hk_camera/image_raw/compressed /hk_camera/camera_info
```

rqt 还是看 `/ft/debug/image`。**先找一块清楚的红色装甲板，看两根灯条有没有绿轮廓、外面有没有一个黄框。** 如果绿轮廓没出来，先看红色阈值；如果两根绿轮廓都有却没有黄框，再查配对条件。最后切回 `blue_1.bag` 看一眼，确认之前能框住的蓝色板也还能框住。

> 这里25行就是定义blue_upper吗，那26行开始是在干嘛
>
> User context
>
> Images:
> - `https://sdmntprindiasocentral.oaiusercontent.com/files/00000000-2090-8211-ae9a-128b63221037/raw?se=2026-11-29T07%3A06%3A20Z&sp=r&sv=2026-06-06&sr=b&scid=be0320c3-ae54-41ce-b857-a5c046ad5f90&skoid=0b778285-7b0b-4cdc-ac3b-fb93e8c3686f&sktid=a48cca56-e6da-484e-a814-9c849652bcb3&skt=2026-11-28T21%3A02%3A39Z&ske=2026-11-29T21%3A02%3A39Z&sks=b&skv=2026-06-06&sig=jr/IeMjJqCRxYDuE%2BW7pGOsbhI1PVsrleMDIZx7bYIo%3D`

对，**第 25 行就是 `blue_upper` 的定义**。它把 `upper_hsv` 里的三个数按 **H、S、V** 的顺序装进一个 `cv::Scalar`。第 24 行的 `blue_lower` 同理，装的是蓝色范围的下限。

**第 26～30 行负责读取最小轮廓面积**：

- **第 26 行**创建变量 `min_contour_area`，初始值是 `0.0`。
- **第 27 行**调用 `getParam`。读取成功时，YAML 里的值（比如 `12.0`）会写进这个变量，后面每帧筛轮廓时就用它。
- **第 27 行的 `!`** 表示「读取失败才进入 `if`」。进去后会打印缺少参数的错误，再通过 `return 1` 退出程序。

所以，**把上条回复中读取红色阈值的整段代码插在第 25 行和第 26 行之间**。也就是 `blue_upper` 定义完成后，`double min_contour_area = 0.0;` 之前。

> [FATAL] [1795521220.474065053]: Expected three HSV values for red_hsv/low/lower\
> [ft_image_input-1] process has died [pid 8049, exit code 1, cmd /root/ros_ws/catkin_ws/devel/lib/ft_detector/ft_image_input image_in:=/hk_camera/image_raw camera_info_in:=/hk_camera/camera_info \_\_name:=ft_image_input \_\_log:=/root/.ros/log/55e49774-e739-11f1-93cc-68c6ac2773ec/ft_image_input-1.log].\
> log file: /root/.ros/log/55e49774-e739-11f1-93cc-68c6ac2773ec/ft_image_input-1\*.log\
> all processes on machine have died, roslaunch will exit                    catkin_make正常，rosrun报错了\

**编译已经通过，报错发生在节点启动时读取红色阈值这一步。** 这条 `FATAL` 表示节点没有读到 `red_hsv/low/lower`，或者读到的值不是代码预期的三个整数。程序随后执行了 `return 1`，所以日志里显示 `exit code 1`。

先打开 `ft_detector/config/blue_hsv.yaml`，检查红色配置是否是下面这样。**`red_hsv:` 要和 `blue_hsv:`、`light_pair:` 顶格对齐。**

```yaml
red_hsv:
  low:
    lower: [0, 60, 80]
    upper: [10, 255, 255]
  high:
    lower: [170, 60, 80]
    upper: [179, 255, 255]
```

按 `Ctrl+S` 保存，然后在**容器终端**执行：

```bash
roslaunch --dump-params ft_detector blue_mask.launch
```

这条命令会预览 launch 将加载的参数。找一下 **`/ft_image_input/red_hsv/low/lower`**，它的值应该是 `[0, 60, 80]`。

- **如果路径里多了 `light_pair` 或 `blue_hsv`**，说明 YAML 的缩进把红色配置放进了另一个参数组。
- **如果路径直接从 `/red_hsv` 开头**，检查 launch 里的 `<rosparam>` 是否写在 `name="ft_image_input"` 的 `<node>` 标签内部。代码用 `private_node("~")`，所以它到 `/ft_image_input/` 下面找参数。
- **如果输出里完全没有 `red_hsv`**，检查文件是否保存，以及 launch 的 `<rosparam>` 加载的是否是 `config/blue_hsv.yaml`。

确认路径和值正确后，直接重新运行 `roslaunch ft_detector blue_mask.launch`。如果预览里的值正确、启动时仍报错，把预览中 `red_hsv` 的几行贴过来。

> yaml好像没问题啊
>
> User context
>
> Images:
> - `https://sdmntpraustraliaeast.oaiusercontent.com/files/00000000-f6d4-81fa-90bd-d73c3d8dfe64/raw?se=2026-11-29T07%3A06%3A19Z&sp=r&sv=2026-06-06&sr=b&scid=be0320c3-ae54-41ce-b857-a5c046ad5f90&skoid=0b778285-7b0b-4cdc-ac3b-fb93e8c3686f&sktid=a48cca56-e6da-484e-a814-9c849652bcb3&skt=2026-11-28T21%3A03%3A44Z&ske=2026-11-29T21%3A03%3A44Z&sks=b&skv=2026-06-06&sig=ou4bWNN6now1YugweBUC998n6g1TgVcjtTYWDcCBZj4%3D`

截图里的 YAML **缩进和值都对**。`red_hsv`、`low`、`lower` 这三层正好对应代码查找的 `red_hsv/low/lower`，值也是三个整数 `[0, 60, 80]`。这段不用再改缩进。

现在检查**容器实际读到的文件**和 **launch 准备加载的参数**。在容器里执行：

```bash
source /root/ros_ws/catkin_ws/devel/setup.bash
cat /root/ros_ws/catkin_ws/src/ft_detector/config/blue_hsv.yaml
roslaunch --dump-params ft_detector blue_mask.launch
```

- 第一条检查文件内容的 `cat` 如果**看不到 `red_hsv`**，检查 VS Code 里编辑的文件路径，并按 `Ctrl+S` 保存。
- 如果 `cat` **能看到 `red_hsv`**，但 `--dump-params` 里**没有 `/ft_image_input/red_hsv/low/lower`**，接下来就查 `blue_mask.launch` 里的 `<rosparam>` 加载了哪个文件、把参数放在哪个节点下面。
- 如果预览里**路径正确，值也是 `[0, 60, 80]`**，把那几行和 C++ 里的 `read_hsv_bound` 函数贴过来，我们再检查读取条件。

> ok，成功运行了，但是装甲板随机体转动时，会有那么几帧框框框住不同装甲板的相邻灯条，这个要紧吗，是否需要处理，是否需要现在处理，或者说可以先推进后续步骤会解决（我是第一次完整走识别这个步骤很多并不清楚需要你帮我判断）

**建议现在做一次小修，再继续推进。** 你描述的是**错配**：两根灯条都识别到了，但它们来自不同装甲板，程序却把它们配成了同一块。这是第 2 节需要处理的问题。旋转和遮挡时偶尔少画一帧可以接受，题目也明确说这类情况宁可漏检。

**后续位姿解算和跟踪能减轻部分影响，但不能可靠地修正错配。** 位姿解算会拿检测给出的像素点去算位置，两根灯条配错时，它仍可能算出一个看起来合理的结果。跟踪有时能滤掉突然跳远的结果，位置接近的错框也可能被接收。

### 先暂停一帧，看看是哪一种

| 你在 rqt 里看到什么                                | 该怎么处理                                                   |
| -------------------------------------------------- | ------------------------------------------------------------ |
| **正确框和错误框同时出现，还共用一根绿轮廓**       | 优先处理。我们当前会画出所有通过条件的候选对，所以同一根灯条可以被用两次。让它最后只属于一个**有把握**的配对；两对都差不多时，跳过这次有歧义的配对。 |
| **只有一个黄框，而且它把两块板的相邻灯条框到一起** | 只限制「一根灯条使用一次」也会留下这个框。记下这一帧，看转动时是否只露出各半块板、两根灯条的方向是否明显不同。这类样本用来验证后面的方向筛选。 |

**推进顺序就定为：先看一帧错配 → 处理最明显的冲突 → 继续做大小区分和帧内编号。** 这一轮验收两点就够了：清楚可见的板还能正常出框，同一根灯条被两个框共用的情况能消掉。剩下的旋转错帧留作回归样本，在把检测结果接给位姿解算前再复查。

> 怎么暂停rqt的图像

**切到正在运行 `rosbag play` 的终端，按一次空格键。** 终端显示 `[PAUSED]` 后，bag 就会暂停发图，rqt 会停在最后收到的那一帧。再按一次空格就继续播放。

暂停时，可以在**同一个回放终端按 `s`** 单步前进。`s` 每次推进的是一条 **ROS 消息**，遇到 `CameraInfo` 时画面可能看起来没动，再按一下直到图像更新。

如果错框一闪就过，可以在原来的 `rosbag play` 命令中加上 `-r 0.25`，用四分之一速度回放，再按空格停在错框出现的位置。

> 你说的两种情况都有

两种都出现，就先做两道检查：**先筛灯条的方向，再处理共用灯条的冲突。** 方向差大的候选对先跳过。剩下的候选里，只有两根灯条都只匹配到对方，才画黄框。这样遇到有歧义的画面时，可以按题目的要求少检一帧。

## 1. 加一个方向差阈值

在 YAML 的 `light_pair:` 下面，和 `max_x_gap_ratio` 对齐，加一行：

```yaml
  max_angle_difference_deg: 20.0
```

`20.0` 是试值，意思是两根灯条的长轴最多允许相差 **20°**。在 C++ 的 `LightPairParams` 结构体里加 `double max_angle_difference_deg;`，再把读取参数的 `if` 条件末尾从原来的 `max_x_gap_ratio` 扩展为：

```cpp
!private_node.getParam("light_pair/max_x_gap_ratio", pair_params.max_x_gap_ratio) ||
!private_node.getParam("light_pair/max_angle_difference_deg",
                       pair_params.max_angle_difference_deg)) {
```

文件顶部再加 `#include <utility>`，给下面的 `std::pair` 用。

## 2. 替换原来的两两配对循环

**在红蓝各自处理的循环里**，找到收集 `light_candidates` 的循环结束处。把后面那段以 `for (std::size_t i = 0; ...)` 开头的**配对和画黄框代码**换成下面这段。放在红蓝循环的右花括号之前。

```cpp
// 取旋转矩形长边的方向。高比宽长时，长边方向要转 90°。
const auto long_axis_angle = [](const cv::RotatedRect& box) {
  return box.angle + (box.size.height > box.size.width ? 90.0 : 0.0);
};

// 每个 pair 存两根灯条的下标，pair_counts 记录每根灯条有几个搭档。
std::vector<std::pair<std::size_t, std::size_t>> candidate_pairs;
std::vector<int> pair_counts(light_candidates.size(), 0);

for (std::size_t i = 0; i < light_candidates.size(); ++i) {
  for (std::size_t j = i + 1; j < light_candidates.size(); ++j) {
    const cv::RotatedRect& a = light_candidates[i];
    const cv::RotatedRect& b = light_candidates[j];

    const double length_a = std::max(a.size.width, a.size.height);
    const double length_b = std::max(b.size.width, b.size.height);
    const double average_length = (length_a + length_b) / 2.0;
    if (average_length <= 0.0) {
      continue;
    }

    const double height_ratio = std::min(length_a, length_b)
                              / std::max(length_a, length_b);
    const double y_offset_ratio = std::abs(a.center.y - b.center.y) / average_length;
    const double x_gap_ratio = std::abs(a.center.x - b.center.x) / average_length;

    // 灯条长轴转 180° 还是同一个方向。
    // remainder 把角度差折回到 -90° 到 90°，再取绝对值。
    const double angle_difference = std::abs(
        std::remainder(long_axis_angle(a) - long_axis_angle(b), 180.0));

    if (height_ratio < pair_params.min_height_ratio ||
        y_offset_ratio > pair_params.max_y_offset_ratio ||
        x_gap_ratio < pair_params.min_x_gap_ratio ||
        x_gap_ratio > pair_params.max_x_gap_ratio ||
        angle_difference > pair_params.max_angle_difference_deg) {
      continue;
    }

    candidate_pairs.emplace_back(i, j);
    ++pair_counts[i];
    ++pair_counts[j];
  }
}

// 先收集完整帧的候选对，现在才知道哪根灯条有多个搭档。
for (const auto& pair : candidate_pairs) {
  const std::size_t i = pair.first;
  const std::size_t j = pair.second;
  if (pair_counts[i] != 1 || pair_counts[j] != 1) {
    continue;
  }

  const cv::Rect pair_box = light_candidates[i].boundingRect() |
                            light_candidates[j].boundingRect();
  cv::rectangle(debug_image, pair_box, cv::Scalar(0, 255, 255), 2);
}
```

保存、编译、重启 launch，再用单步回放对照三种画面：

- **正常帧**：清楚的两根灯条仍然能组成一个黄框。
- **原来共用灯条的帧**：同一根灯条只会出现在一个黄框里。两对都符合条件时，这版会把有争议的框都跳过。
- **原来只剩一个错框的帧**：看方向检查能否把它筛掉。如果仍然出现，说明那两根灯条也满足当前的方向条件。把这一帧留作样本，可以先继续做大小区分和编号，接入位姿解算前再复查它。

> if (!private_node.getParam("light_pair/min_height_ratio", pair_params.min_height_ratio) ||\
> &#x20;   !private_node.getParam("light_pair/max_y_offset_ratio", pair_params.max_y_offset_ratio) ||\
> &#x20;   !private_node.getParam("light_pair/max_x_gap_ratio", pair_params.max_x_gap_ratio) ||\
> &#x20;   !private_node.getParam("light_pair/max_angle_difference_deg",pair_params.max_angle_difference_deg))  if里有四行代码，你只让我改了后两行，请问这四行分别是哪些限制

**这里应该有五行 `getParam`。** 原来有四个限制，这次新增了角度差。你贴的版本漏掉了 **`min_x_gap_ratio`（最小横向间距）**，要把它补在 `max_x_gap_ratio` 前面。

| 参数                       | 它限制什么                                                   |
| -------------------------- | ------------------------------------------------------------ |
| `min_height_ratio`         | **两根灯条的长度要接近。** `0.65` 表示较短的灯条至少要达到较长灯条的 65%。 |
| `max_y_offset_ratio`       | **两根灯条的中心要大致上下对齐。** `0.50` 表示中心的纵向距离最多是平均灯条长度的一半。 |
| `min_x_gap_ratio`          | **两根灯条之间要留有足够的横向间距。** `0.80` 表示中心的横向距离至少是平均灯条长度的 0.8 倍。 |
| `max_x_gap_ratio`          | **两根灯条也不能离得太远。** `6.00` 表示中心的横向距离最多是平均灯条长度的 6 倍。 |
| `max_angle_difference_deg` | **两根灯条的长边方向要接近。** `20.0` 表示两根长轴的夹角最多是 20°。 |

完整的读取代码如下：

```cpp
if (!private_node.getParam("light_pair/min_height_ratio", pair_params.min_height_ratio) ||
    !private_node.getParam("light_pair/max_y_offset_ratio", pair_params.max_y_offset_ratio) ||
    !private_node.getParam("light_pair/min_x_gap_ratio", pair_params.min_x_gap_ratio) ||
    !private_node.getParam("light_pair/max_x_gap_ratio", pair_params.max_x_gap_ratio) ||
    !private_node.getParam("light_pair/max_angle_difference_deg",
                           pair_params.max_angle_difference_deg)) {
  ROS_FATAL("Missing light_pair parameters");
  return 1;
}
```

这段 `if` 只负责**从 YAML 读取五个值**。`!` 和 `||` 连起来表示「只要有一项读取失败，就报错退出」。真正检查某两根灯条是否满足这些限制，是在后面的配对循环里。如果漏读 `min_x_gap_ratio`，`pair_params{}` 会让该值保持为 `0.0`，原本设定的 `0.80` 就没有用到。

> 我想问个问题，装甲板上面是有两个灯条，能发出红蓝两种光，还是装甲板上面有两个红灯条两个蓝灯条

<details><summary>2 previous messages</summary>

> 我查一下 RoboMaster 的装甲模块资料，确认设备上的灯条布局，以及当前红蓝掩膜分别对应什么。
>
> <details><summary>Called 2 tools</summary>
>
> MCP tool call
>
> codex_apps.search_service.web_run
>
> ```json
> {
> "response_length": "long",
> "system2_search_query": [
>  {
>    "q": "site:robomaster.com 装甲模块 灯条 红色 蓝色 两侧 装甲灯 RoboMaster 用户手册"
>  },
>  {
>    "q": "DJI RoboMaster Standard Armor Module two light bars red blue team official manual sides"
>  },
>  {
>    "q": "RoboMaster armor module two light strips both red blue competition dataset official armor plate LED"
>  }
> ]
> }
> ```
>
> ```text
> {"content":[{"type":"text","text":"裁判系统 用户手册\n\n## 页面安装\n装甲模块进行页面安装时，装甲模块的受力面和支撑架必须稳固连接， (https://cdn-hz.robomaster.com/robomasters/public/document/%E7%AC%AC%E5%8D%81%E5%85%AD%E5%B1%8A%E5%85%A8%E5%9B%BD%E5%A4%A7%E5%AD%A6%E7%94%9F%E6%9C%BA%E5%99%A8%E4%BA%BA%E5%A4%A7%E8%B5%9BRoboMasters2017%E8%A3%81%E5%88%A4%E7%B3%BB%E7%BB%9F%E7%94%A8%E6%88%B7%E6%89%8B%E5%86%8C2.0.pdf)\n【turn0search33】 [wordlim: 200] Published: 9.6 years ago; Crawled: last year; 裁判系统 用户手册 ...   <tr><td>红色或者蓝色持续慢闪</td><td>装甲模块处于设置 ID 模式</td></tr> ... • 装甲模块接口均为等效接口，连接时最好均匀分主控灯条模块中主控面板两个接口上串联装甲模块的个数，以均匀分该接口的电流。\n\n--------------------------------------------------------------------------------\n灯条状态说明\n\n<table id=\"e1\">\n<tr>\n<th>状态</th>\n<th>主控灯条< (https://cdn-hz.robomaster.com/tem/RoboMaster2018%20%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E8%A3%81%E5%88%A4%E7%B3%BB%E7%BB%9F%E8%A7%84%E8%8C%83%E6%89%8B%E5%86%8CV1.3.pdf)\n【turn0search34】 [wordlim: 200] Published: 8.8 years ago; Crawled: 3 weeks ago; <th>主控两侧辅助灯条</th> ... <th>装甲灯</th> ... 自检过程中，比赛服务器会自动检测客户端连接状态，比赛机器人无线连接状态，机器人模块状态，场内道具具状态等。 ... 20s 裁判系统自检阶段，机器人操作手（除空中机器人操作手）只能待在比赛操作间，空中机器人操作手只能待在空中机器人操作间，在这期间选手可以检查用于比赛使用的电脑鼠标、键盘是否功能正常。\n\n--------------------------------------------------------------------------------\n# ROBOMASTER (https://rm-static.djicdn.com/tem/26898/RoboMaster%202020%20Robot%20Building%20Specification%20Manual%20V1.2%20%2820200527%29.pdf)\n【turn0search35】 [wordlim: 200] Published: 6.5 years ago; Crawled: last week; # ROBOMASTER ... - Hole/thread annotations: 2-M3 (two locations), Ø4.50, M4, 2-M4 (two locations). ... Technical engineering drawings of the Small Armor Module, showing front and side views. ... - Vertical light-bar components on the left and right sides. ... © 2020 DJI All Rights Reserved.\n\n--------------------------------------------------------------------------------\nROBO MASTER (https://bbs-web-static.robomaster.com/38afa6d7914345f7bb5d496692fd429b1773977681621/RoboMaster%202026%20%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E8%B6%85%E7%BA%A7%E5%AF%B9%E6%8A%97%E8%B5%9B%E6%AF%94%E8%B5%9B%E8%A7%84%E5%88%99%E6%89%8B%E5%86%8CV1.4.0%EF%BC%8820260320%EF%BC%89.pdf)\n【turn0search36】 [wordlim: 200] Published: 8 months ago; Crawled: today; ROBO MASTER ... - [3] 第三组灯：装置正面两侧的竖向灯区域（图中显示红色灯条）。 ... ● 第二、三组灯常亮，显示队伍对应的颜色（红色或蓝色）\n\n--------------------------------------------------------------------------------\n关于 RoboMaster 2025 机甲大师超级对抗赛·区域赛赛事调研—研发产品板块反馈说明-RoboMaster 社区 (https://bbs.robomaster.com/article/760616?source=4)\n【turn0search0】 [wordlim: 200] Published: 1.4 years ago; Crawled: 3 weeks ago; 如：主控模块、电源管理模块 、灯条模块、小装甲模块、大装甲模块、装甲支撑架、相机图传模块（发送端）、场地交互模块、17mm 测速模块、42mm 测速模块、定位模块、超级电容管理模块等 ... | 离线模式下需要先独立设置机器人血量、射速上限、初速度上限等参数；且在备赛中建议大家连接服务器进行测试，以匹配各赛季的规则，可通过查阅《RoboMaster 裁判系统用户手册》知悉设置参数的方法。 ... 一侧的灯条无法点亮(蓝色或红色，或两种颜色均无法点亮），由大弹丸多次击打导致，出现过2次。 ... 模块说明：售卖的有教育折扣的RoboMaster品牌物资。\n\n--------------------------------------------------------------------------------\n装甲模块至多粘贴 1 张装甲贴纸。 (https://bbs-web-static.robomaster.com/6367360c67454a2b9e448fc3b980d1bd1766656409272/RoboMaster%202026%20%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E9%AB%98%E6%A0%A1%E7%B3%BB%E5%88%97%E8%B5%9B%E6%9C%BA%E5%99%A8%E4%BA%BA%E5%88%B6%E4%BD%9C%E8%A7%84%E8%8C%83%E6%89%8B%E5%86%8CV1.1.0%EF%BC%8820251225%EF%BC%89.pdf)\n【turn0search37】 [wordlim: 200] Published: 11 months ago; Crawled: today; 光轴、摄像头镜片等降低光泽度后无法使用的物品除外，但此类物品与装甲模块两侧灯条边缘的最短直线距离需大于 100mm。 ... 在设计机器人时，建议尽可能不使用红色系或蓝色系的配件。\n\n--------------------------------------------------------------------------------\n关于 RoboMaster 2025 机甲大师超级对抗赛·区域赛赛事调研—研发产品板块反馈说明-RoboMaster 社区 (https://bbs.robomaster.com/article/760616?source=8)\n【turn0search1】 [wordlim: 200] Published: 1.4 years ago; Crawled: 4 weeks ago; | 离线模式下需要先独立设置机器人血量、射速上限、初速度上限等参数；且在备赛中建议大家连接服务器进行测试，以匹配各赛季的规则，可通过查阅《RoboMaster 裁判系统用户手册》知悉设置参数的方法。 ... 一侧的灯条无法点亮(蓝色或红色，或两种颜色均无法点亮），由大弹丸多次击打导致，出现过2次。 ... 观察到赛场上的装甲板模块很少有这些问题，分析原因可能为：材料老化、安装不当、长时间被大弹丸击打导致的材料疲劳  | 裁判系统模块有设计的使用工况和寿命，我们也在逐步优化材料以匹配赛事强度的增加，在日常测试时建议避免暴力测试。 ... 模块说明：售卖的有教育折扣的RoboMaster品牌物资。\n\n--------------------------------------------------------------------------------\n〖RM2018 技术答疑〗裁判系统FAQ(增加裁判系统异常灯效说明)-RoboMaster 社区 (https://bbs.robomaster.com/article/3622?source=5)\n【turn0search2】 [wordlim: 200] Published: 9.1 years ago; Crawled: last month; 2) 现象：所有装甲模块指示灯条正常显示（红方机器人显示红色，打击时会红灯闪烁；蓝方机器人显示蓝色，打击时会蓝灯闪烁），但主控模块显示屏显示装甲模块离线，打击每一块装甲模块，主控模块灯条的辅助灯均会闪烁； ... 3) 现象：所有装甲模块指示灯条正常显示（红方机器人显示红色，打击时会红灯闪烁；蓝方机器人显示蓝色，打击时会蓝灯闪烁），但主控模块显示屏显示装甲模块离线，部分装甲模块被打击时，主控模块灯条的辅助灯不闪烁； ... 解决办法：使用2.4G家用路由，SSID设置为 studentAP，密码设置为 12345678，其他设置可以参考裁判系统用户手册组件局域网章节，设置成功后，无人机主控上电会自动连接该AP，实现与服务器通信。\n\n--------------------------------------------------------------------------------\n公告 (https://www.robomaster.com/zh-CN/resource/pages/announcement/1577)\n【turn0search3】 [wordlim: 200] Published: 3.7 years ago; Crawled: last month; 若在非比赛期间有裁判系统的维修需要，请联系邮箱robomaster.support@dji.com进行后续维修处理。 ... 小装甲模块AM02(单个)  | 灯条不亮/颜色偏暗  | 更换灯条板  | 19\n小装甲模块AM02(单个)  | 上电自检通过，但敲击后灯条不闪烁或出现红蓝双闪  | 更换传感器  | 28\n\n--------------------------------------------------------------------------------\n公告 (https://www.robomaster.com/zh-CN/resource/pages/announcement/1423)\n【turn0search4】 [wordlim: 200] Published: 4.8 years ago; Crawled: last month; 裁判系统用户手册及各模块说明详见（同2020赛季）：https://www.robomaster.com/zh-CN/products/components/referee。 ... 由于RoboMaster 高校系列赛包含多项赛事，各赛事涉及的兵种及对应借用的裁判系统有重复，裁判系统借用及归还逻辑后续更新，实际借用清单以组委会发放及下表公示为准。 ... 大装甲模块AM12(单个)  | 灯条不亮/颜色偏暗  | 更换灯条板  | 19\n\n--------------------------------------------------------------------------------\nRoboMaster 裁判系统装甲模块 (https://www.robomaster.com/zh-CN/products/components/detail/149)\n【turn0search5】 [wordlim: 200] Crawled: 5 days ago; 本产品分为两种规格，AM11装甲模块(大)、AM01装甲模块(小) ，装甲模块属于机器人裁判系统的伤害感知部分，可安装于机器人周围外侧，用于检测机器人被弹丸攻击,及碰撞情况。 ...   * #### RoboMaster裁判系统装甲模块AM01及AM11 使用说明书\n\n--------------------------------------------------------------------------------\nRoboMaster 装甲模块 AM12 2020 (https://www.robomaster.com/zh-CN/products/components/detail/2599)\n【turn0search6】 [wordlim: 200] Crawled: 2 months ago; RoboMaster装甲模块属于机器人裁判系统的伤害感知部分，可安装于机器人周围外侧，用于检测机器人被弹丸攻击及碰撞的情况。 ...   * #### RM2020 裁判系统用户手册V1.4\n\n--------------------------------------------------------------------------------\n〖RM2020 心得分享〗HFUT苍穹，自制装甲板-RoboMaster 社区 (https://bbs.robomaster.com/article/7357?source=4)\n【turn0search7】 [wordlim: 200] Published: 6.4 years ago; Crawled: last week; 首先去打印两块装甲板，成本大概在100左右（反正我花的钱是这么多）记住在灯带位置的部分要手动修改去除掉（模型挖空，方面放灯）。 ... 去买红色和蓝色灯带，最好是12V的，一米就行（一块板子只用到了12个灯珠），然后焊接好，准备好开关什么的\n\n--------------------------------------------------------------------------------\nRoboMaster 灯条模块 LI01 2020 (https://www.robomaster.com/zh-CN/products/components/detail/2594)\n【turn0search8】 [wordlim: 200] Crawled: last month; RoboMaster裁判系统灯条模块是显示机器人当前血量和状态的单元。 ...   * #### RM2020 裁判系统用户手册V1.4\n\n--------------------------------------------------------------------------------\nRoboMaster 装甲模块 AM02 2020 (https://www.robomaster.com/zh-CN/products/components/detail/2600)\n【turn0search9】 [wordlim: 200] Crawled: 2 months ago; RoboMaster装甲模块属于机器人裁判系统的伤害感知部分，可安装于机器人周围外侧，用于检测机器人被弹丸攻击及碰撞的情况。 ...   * #### RM2020 裁判系统用户手册V1.4\n\n--------------------------------------------------------------------------------\n〖通知帖〗〖RM2019 裁判系统软件更新〗8月20日-RoboMaster 社区 (https://bbs.robomaster.com/article/5475?source=5)\n【turn0search10】 [wordlim: 200] Published: 7.8 years ago; Crawled: last month; 裁判系统主控、电源模块、灯条、装甲、测速、服务器、客户端 ... 升级固件前，先设置好装甲模块ID，确保装甲ID不冲突，如果没有设置装甲ID而误升级，导致装甲固件丢失（板载指示灯红色快速闪烁），需要把固件损坏的装甲模块单独一块一块连接到电源模块上进行重新升级，固件恢复后再设置ID； ... RoboMaster Tool 2 是一款专用于裁判系统模块的升级工具，联网后会自动更新最新版固件，一键自动下载，麻麻再也不用担心找不到最新固件啦！\n\n--------------------------------------------------------------------------------\n关于 RoboMaster 2024 机甲大师超级对抗赛复活赛&全国赛赛事调研—研发产品板块反馈说明-RoboMaster 社区 (https://bbs.robomaster.com/article/340270?source=8)\n【turn0search11】 [wordlim: 200] Published: 2.0 years ago; Crawled: last month; 裁判系统战损率还是挺高的  | 装甲板模块的灯条部分非常容易坏，基本上每场都要换两三个 这个损坏是它的那个白色的塑料片，直接物理上的损坏了（断了），然后就得整块更换 平时自己在学校里测试自瞄也出现过，弹丸刚好打到那个位置就很容易裂开  | 组委会正逐步更换高强度的材料，装甲灯条破损的我们不收取定损费用。 ... 参赛队可按照规则手册中“场地交互模块卡铺设示意图”铺设卡片，还原比赛条件进行测试。 ... 怎么判断主控死的，灯条闪灯、按键失灵会持续多少时间？——装甲板两侧闪紫灯，灯条黄灯频闪，主控一直连接中 2.\n\n--------------------------------------------------------------------------------\nROBOMASTER 2024 Radar Referee System Instruction Manual (https://manuals.plus/m/f7fb0b4f84e9863a137bf3bd9714c4c075c566771d1077edf6aff570027589e3)\n【turn0search12】 [wordlim: 200] Published: 2.9 years ago; Crawled: last month;      2024 DJI All Rights Reserved. ...     [1] Side light indicator [2] The top fastened with M4 screws ... The two sides of the Armor Module without sidelights should be parallel to the XY plane. ...     \fS133 The space extending 30 mm to the left and right of any impact surface on a Balancing Standard Robot's armor module must not be blocked, that is, the areas shown in the below image must not be blocked.\n\n--------------------------------------------------------------------------------\n122 PDF document (https://device.report/m/c8bc7fe9b2b4663917d25d90e0f1395bea2f15cae4d47b640096d54fe78322be)\n【turn0search13】 [wordlim: 200] Published: 1.4 years ago; Crawled: last month;      Robot visual features: Light indicators on both sides of the Armor Module, and armor stickers. ... For robot numberings, please refer to the “Robot Line-up” chapter in the RoboMaster 2025 University Championship Rules Manual. The following specifications shall be followed when attaching armor stickers on robots: 17 © 2025 DJI All Rights Reserved. ...     \fS36 The Red Team’s robots may use a color from the red spectrum for their protective shell, while the Blue Team may use any color from the blue spectrum.\n\n--------------------------------------------------------------------------------\nROBOMASTER 2024 Radar Referee System Instruction Manual (https://device.report/m/f7fb0b4f84e9863a137bf3bd9714c4c075c566771d1077edf6aff570027589e3)\n【turn0search14】 [wordlim: 200] Published: 2.9 years ago; Crawled: last week; The external navigation lights of Aerial should be able to switch to red and blue, so as to be consistent with the team color during a match. ...     [1] Side light indicator [2] The top fastened with M4 screws ... The two sides of the Armor Module without sidelights should be parallel to the XY plane. ...     \fS133 The space extending 30 mm to the left and right of any impact surface on a Balancing Standard Robot's armor module must not be blocked, that is, the areas shown in the below image must not be blocked.\n\n--------------------------------------------------------------------------------\n1 PDF document (https://device.report/m/8fc44294257c17110c02abc4812c38b6ad6b5358d7558801fb5e91c8ecd76240)\n【turn0search15】 [wordlim: 200] Published: 2.4 years ago; Crawled: last month;     Teams participating in RoboMaster are required to develop and build their robots. ...     [1] Side light indicator ... The two sides of the Armor Module without sidelights should be parallel to the XY plane. ... The direction vectors of the four Armor Modules must be in a one-to-one correspondence between the positive X-axis, the negative X-axis, the positive Y-axis, and the negative Y-axis of the robot's body coordinate system (the positive X-axis and negative X-axis for Balancing Standard Robots), and the angular error between the direction vector and the corresponding coordinate axis vector cannot exceed 5°.\n\n--------------------------------------------------------------------------------\nROBOMASTER RoboMaster Referee System User Manual (https://manuals.plus/m/efc9a2756fd808a46b17677fa5a6a0bd0cd298678b18367d4acb4cdebda8fcd7)\n【turn0search16】 [wordlim: 200] Published: 5.7 years ago; Crawled: last month;     12  2021 DJI All Rights Reserved. ...     S30 The Red Team's robots may use a color from the red spectrum for their protective shell, while the Blue Team may use any color from the blue spectrum. ... The school badges or team badges must be displayed prominently on a robot, and their distance with the Armor Light Indicator must be more than 30 mm. ... S82 When installing the Light Indicator Module of a Standard, the main Light Indicator must be higher than the ...     \fnumber of Armor Modules in series on the two 6-pin ports of the Power Management Module should preferably be equally distributed, to divide the current on the ports evenly.\n\n--------------------------------------------------------------------------------\nEN：ICRA 2018 DJI RoboMaster AI Challenge Referee System Specification Manual (https://manuals.plus/m/c1fb087610041e7b780ecfebb461d436b62dd544d3e9b6d71744b9219fe8e6cd)\n【turn0search17】 [wordlim: 200] Published: 9.0 years ago; Crawled: 2 weeks ago; Ensure that an imaginary line between the two auxiliary light bars is parallel to the ground, and that the ... (Optional) Mount Armor Mount A at the rear of the robot using the M4 screw holes on the two sides of the Main Control Module.\n\n--------------------------------------------------------------------------------\nRoboMaster 2026 机甲大师高校系列赛机器人制作规范手册V1.0.0（20251021） | PDF (https://www.scribd.com/document/938098219/RoboMaster-2026-%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E9%AB%98%E6%A0%A1%E7%B3%BB%E5%88%97%E8%B5%9B%E6%9C%BA%E5%99%A8%E4%BA%BA%E5%88%B6%E4%BD%9C%E8%A7%84%E8%8C%83%E6%89%8B%E5%86%8CV1-0-0-20251021)\n【turn0search18】 [wordlim: 200] Published: 1.1 years ago; Crawled: today; 2.1.4 视觉特征 ... 关于机器人编号，请参阅《RoboMaster 2026 机甲大师超级对抗赛比\n\n--------------------------------------------------------------------------------\nROBOMASTER CP.RM.00000103.01 RoboMaster S1 Intelligent Educational Robot Owner's Manual (https://device.report/m/d198eca151d4cd4c73ff7b6d5f49c28ec4657fe38d0c62d3de4a72a088d85b98)\n【turn0search19】 [wordlim: 200] Crawled: 4 weeks ago;     16  2021 DJI All Rights Reserved. ... The Red and Blue Teams each have their own Base. The Base is equipped with three Armor Modules distributed evenly on its sides. ...     [1] Base Receiving Area [2] Armor Module\n    \n    [3] Base HP Light Indicator ...     One team's Supplier Zone is the Supplier Penalty Zone for the other team's robots. ...     \f Visual Marker: A special pattern that is recognizable by the Video Transmitter Module on a Referee System, used for interactions between robots and the Battlefield, Battlefield Components or between one robot and another.\n\n--------------------------------------------------------------------------------\nRoboMaster 2026 机甲大师高校系列赛机器人制作规范手册V1.3.0（20260209） | PDF (https://www.scribd.com/document/1019661915/RoboMaster-2026-%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E9%AB%98%E6%A0%A1%E7%B3%BB%E5%88%97%E8%B5%9B%E6%9C%BA%E5%99%A8%E4%BA%BA%E5%88%B6%E4%BD%9C%E8%A7%84%E8%8C%83%E6%89%8B%E5%86%8CV1-3-0-20260209)\n【turn0search20】 [wordlim: 200] Published: 9 months ago; Crawled: today; uW/mm²。 ... 关于机器人编号，请参阅《RoboMaster 2026 机甲大师超级对抗赛 ... ## 灯条模块 灯条模块通过 LED 灯条指示机器人红/蓝方、血量、增益、模块离线等状态。\n\n--------------------------------------------------------------------------------\nrm-rules-kb/rm_knowledge/26/RoboMaster 2026 机甲大师高校系列赛机器人制作规范手册V2.0.0（20260626）.txt at master · striken-delta/rm-rules-kb · GitHub (https://github.com/striken-delta/rm-rules-kb/blob/master/rm_knowledge/26/RoboMaster%202026%20%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E9%AB%98%E6%A0%A1%E7%B3%BB%E5%88%97%E8%B5%9B%E6%9C%BA%E5%99%A8%E4%BA%BA%E5%88%B6%E4%BD%9C%E8%A7%84%E8%8C%83%E6%89%8B%E5%86%8CV2.0.0%EF%BC%8820260626%EF%BC%89.txt)\n【turn0search21】 [wordlim: 200] Published: 5 months ago; Crawled: 2 weeks ago; 3.82uW/mm²。 ... 关于机器人编号，请参阅《RoboMaster 2026 机甲大师超级对抗赛比 ... 灯条模块通过LED 灯条指示机器人红/蓝方、血量、增益、模块离线等状态。\n\n--------------------------------------------------------------------------------\nREADME.md · rmcv/armor at main (https://huggingface.co/datasets/rmcv/armor/blob/main/README.md)\n【turn0search22】 [wordlim: 200] Crawled: last month; Tags: robomaster armor-plate webdataset ...   * tar 分片每个 0.5–2 GB，内部成对存放 `<key>.jpg` 和 `<key>.json`（WebDataset 格式）。\n\n--------------------------------------------------------------------------------\nRoboMaster 2019 Robotics Competition Rules Manual (181026) (https://manuals.plus/m/df6ed787faf4cb85152c6d4f0f4ea3a9e39e6330f7e6b0e7b807e8cedbe69c0e)\n【turn0search23】 [wordlim: 200] Published: 8.2 years ago; Crawled: last month; Connection wires of the left and right auxiliary light bars are parallel to the ground; 3. The main light bar of Standard Robots must be above the upper edge of the armor module; 1. ... The projectile speed and rate of fire should be displayed (each robot must be capable of shooting using a remote control for the convenience of inspection); 2. ... There MUST any large magnetic material or inducible magnetic material (e.g. iron barrel, motors, magnets) within 70mm of the \"RoboMaster\" logo on the speed measurement module.\n\n--------------------------------------------------------------------------------\nROBOMASTER University Series Robot Competition Instruction Manual (https://manuals.plus/m/b05a65240fa5b2440ff9e306258d8330c503f828be1fa99d0feb434910b66df8)\n【turn0search24】 [wordlim: 200] Published: 3.1 years ago; Crawled: last month;     Robot visual features: Light indicators on both sides of the Armor Module, and armor stickers. ... For robot numberings, please refer to the \"Robot Line-up\" chapter in the RoboMaster 2024 University Championship Rules Manual. ...     To ensure the protective shells of robots do not affect the shootout battles in the Competition Area and the matchviewing experience, the following specifications must be followed when designing and creating a robot's exterior: Basic Requirements: S30 The cables of robots are neat and not exposed. ...     S35 The Red Team's robots may use a color from the red spectrum for their protective shell, while the Blue Team may use any color from the blue spectrum. ...     S36 A robot must display two school badges or team badges, each facing a different side.\n\n--------------------------------------------------------------------------------\nROBOMASTER 23rd China Robot Competition Instructions (https://device.report/m/6684a45229a64dc2a5b03314b0750a17c5a0019fe7aebda56ec937a11c1bbc77)\n【turn0search25】 [wordlim: 200] Published: 2.6 years ago; Crawled: last week;      2024 DJI All Rights Reserved. ... A Light Indicator Module can be mounted on an Armor Module and secured to the armor support frame using ten M3 screws. ...     [1] Side light indicator ... In the below description, the standard Cartesian coordinate system consisting of x, y and z axes is used for the robot, and the origin is the robot's center of mass.\n\n--------------------------------------------------------------------------------\nDJI - RoboMaster S1 Remote Controlled Robot : User Manual : Page 26 (https://www.manualshelf.com/manual/dji/cp-rm-00000103-02/2-1-user-manual-english/page-26.html)\n【turn0search26】 [wordlim: 200] Crawled: last month; ROBOMASTER S1\n\nUser Manual ... The S1 features LED indicators on the four armor modules of the chassis body and on both sides of ... Updating rmware White bars indicating progress Solid white\n\nFirmware update failed Solid red Solid red ... team color\n\n--------------------------------------------------------------------------------\nrmcv/armor · Datasets at Hugging Face (https://huggingface.co/datasets/rmcv/armor)\n【turn0search27】 [wordlim: 200] Crawled: last month; Tags: robomaster armor-plate webdataset ...   * tar 分片每个 0.5–2 GB，内部成对存放 `<key>.jpg` 和 `<key>.json`（WebDataset 格式）。\n\n--------------------------------------------------------------------------------\nRoboMaster S1 - Programming Guide - DJI (https://www.dji.com/robomaster-s1/programming-guide)\n【turn0search28】 [wordlim: 200] Crawled: today; When any point on the armor is hit, the robot’s HP reduces by 1; when the HP level drops to 0, all LEDs will turn off and the robot will stop moving. ... If the gimbal is the last armor section hit, all LEDs on the gimbal will flash red. ... ID=3: Chassis left side\n\n--------------------------------------------------------------------------------\nRoboMaster 2024 机甲大师高校系列赛机器人制作规范手册 | PDF (https://www.scribd.com/document/826569426/RoboMaster-2024-%25E6%259C%25BA%25E7%2594%25B2%25E5%25A4%25A7%25E5%25B8%2588%25E9%25AB%2598%25E6%25A0%25A1%25E7%25B3%25BB%25E5%2588%2597%25E8%25B5%259B%25E6%259C%25BA%25E5%2599%25A8%25E4%25BA%25BA%25E5%2588%25B6%25E4%25BD%259C%25E8%25A7%2584%25E8%258C%2583%25E6%2589%258B%25E5%2586%258C)\n【turn0search29】 [wordlim: 200] Published: 3.1 years ago; Crawled: last week; 2.1.4 视觉特征 ... 关于机器人编号，请参阅《RoboMaster 2024 机甲大师超级对抗赛比\n\n--------------------------------------------------------------------------------\nROBOMASTER RoboMaster 2022 University AI Challenge Rules User Guide (https://manuals.plus/m/4e998745d6030bc5cff7c61affce12c530acc4f50d7e6562adc1860aa40a3457)\n【turn0search30】 [wordlim: 200] Published: 5.1 years ago; Crawled: 5 months ago; The environment in and around the Competition Area is relatively complex. ...     \fR6 Do not project light onto an Armor Module and do not mount any structure or device that interferes with Computer Vision feature recognition of the Armor Module by reflecting or refracting light on both sides of the Armor Module on the robot. ...     For example: when 135s into the match, all the armor module light bars of the RED 1 is changed to blue, and the light bars of other modules remain red.\n\n--------------------------------------------------------------------------------\nSupport for RoboMaster EP Core - DJI United States (https://www.dji.com/robomaster-ep-core)\n【turn0search31】 [wordlim: 200] Crawled: 2 weeks ago; Go to Settings -> Display in the RoboMaster app to change the color of the armor LED indicator. ... (3) Check whether the hit detection/motion controller module functions normally in the RoboMaster app.\n\n--------------------------------------------------------------------------------\nGitHub - Sarcasticsquadd/Robomaster-onboarding · GitHub (https://github.com/Sarcasticsquadd/Robomaster-onboarding)\n【turn0search32】 [wordlim: 200] Crawled: last month;     * `cv::Scalar lowerHSV2`: The second lower bound of the HSV color range of red light bars. ... Scroll back up in this doc, and notice how the armor plates of the robot have two uniformly shaped and colored \"light bars.\" ... Now your goal is to match up which ones likely represent the armor plate's light bars. ... Purdue RoboMaster Club Algorithm Team\n\n--------------------------------------------------------------------------------\nHow to Assemble RoboMaster S1 - YouTube (https://www.youtube.com/watch?v=wq1dDl36Luc)\n【turn0youtube41】 [wordlim: 200] Published: 7.5 years ago; Crawled: 4 weeks ago; Join the OFFICIAL DJI ROBOMASTER S1 OWNERS GROUP:   / robomasters\n\n--------------------------------------------------------------------------------\nRoboMaster S1 several new functions announced！！ - YouTube (https://www.youtube.com/watch?v=nYG7XazVO98)\n【turn0youtube42】 [wordlim: 200] Published: 7.0 years ago; Crawled: 5 months ago; \"Media\" programming module adds \"Play note\" Scratch blocks. ... 【Team】: Players are divided into two teams: Red and Blue. ... Markers A to D can be printed/downloaded from the official DJI website) ... PKG installation files are available for download at the official RoboMaster S1 website.\n"}],"isError":false,"_meta":{"raw_messages":[{"id":"9c848c0d-bcd5-405a-afee-655b8167582f","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://cdn-hz.robomaster.com/robomasters/public/document/%E7%AC%AC%E5%8D%81%E5%85%AD%E5%B1%8A%E5%85%A8%E5%9B%BD%E5%A4%A7%E5%AD%A6%E7%94%9F%E6%9C%BA%E5%99%A8%E4%BA%BA%E5%A4%A7%E8%B5%9BRoboMasters2017%E8%A3%81%E5%88%A4%E7%B3%BB%E7%BB%9F%E7%94%A8%E6%88%B7%E6%89%8B%E5%86%8C2.0.pdf","domain":"cdn-hz.robomaster.com","title":"裁判系统 用户手册\n\n## 页面安装\n装甲模块进行页面安装时，装甲模块的受力面和支撑架必须稳固连接，","text":"【turn0search33】 [wordlim: 200] Published: 9.6 years ago; Crawled: last year; 裁判系统 用户手册 ...   <tr><td>红色或者蓝色持续慢闪</td><td>装甲模块处于设置 ID 模式</td></tr> ... • 装甲模块接口均为等效接口，连接时最好均匀分主控灯条模块中主控面板两个接口上串联装甲模块的个数，以均匀分该接口的电流。\n","snippet":"裁判系统 用户手册 ...   <tr><td>红色或者蓝色持续慢闪</td><td>装甲模块处于设置 ID 模式</td></tr> ... • 装甲模块接口均为等效接口，连接时最好均匀分主控灯条模块中主控面板两个接口上串联装甲模块的个数，以均匀分该接口的电流。","pub_date":null,"crawl_date":null,"pub_timestamp":1491900966.0,"crawl_timestamp":1763538933.0,"ref_id":"turn0search33"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"__internal":{"sonic_browser_tool":{"turn_index":1,"successful_turn_index":1,"execution_mode":"stateless","content":{"turn0search33":{"url":"https://cdn-hz.robomaster.com/robomasters/public/document/%E7%AC%AC%E5%8D%81%E5%85%AD%E5%B1%8A%E5%85%A8%E5%9B%BD%E5%A4%A7%E5%AD%A6%E7%94%9F%E6%9C%BA%E5%99%A8%E4%BA%BA%E5%A4%A7%E8%B5%9BRoboMasters2017%E8%A3%81%E5%88%A4%E7%B3%BB%E7%BB%9F%E7%94%A8%E6%88%B7%E6%89%8B%E5%86%8C2.0.pdf","result_type":"web-pdf","title":"裁判系统 用户手册\n\n## 页面安装\n装甲模块进行页面安装时，装甲模块的受力面和支撑架必须稳固连接，","ref_type":"search","internal_open":true,"content_type":null,"pub_date":1491900966.0,"anchor":"裁判系统 用户手册 ...   <tr><td>红色或者蓝色持续慢闪</td><td>装甲模块处于设置 ID 模式</td></tr> ... • 装甲模块接口均为等效接口，连接时最好均匀分主控灯条模块中主控面板两个接口上串联装甲模块的个数，以均匀分该接口的电流。","anchor_type":"optional","lineno":null,"pageno":null,"height":null,"offset":null},…79118 chars truncated…条模块 灯条模块通过 LED 灯条指示机器人红/蓝方、血量、增益、模块离线等状态。\n","snippet":"uW/mm²。 ... 关于机器人编号，请参阅《RoboMaster 2026 机甲大师超级对抗赛 ... ## 灯条模块 灯条模块通过 LED 灯条指示机器人红/蓝方、血量、增益、模块离线等状态。","pub_date":null,"crawl_date":null,"pub_timestamp":1770595200.0,"crawl_timestamp":1795459802.0,"ref_id":"turn0search20"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn0search20","minimal_str":"RoboMaster 2026 机甲大师高校系列赛机器人制作规范手册V1.3.0（20260209） | PDF (https://www.scribd.com/document/1019661915/RoboMaster-2026-%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E9%AB%98%E6%A0%A1%E7%B3%BB%E5%88%97%E8%B5%9B%E6%9C%BA%E5%99%A8%E4%BA%BA%E5%88%B6%E4%BD%9C%E8%A7%84%E8%8C%83%E6%89%8B%E5%86%8CV1-3-0-20260209)\n【turn0search20】 [wordlim: 200] Published: 9 months ago; Crawled: today; ","fetch_request":"{\"q\":\"RoboMaster armor module two light strips both red blue competition dataset official armor plate LED\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":275,"upsert_skip_copy":true,"source_name":"Scribd","result_type":"web","__internal":{"cot_search_result_score":6.986562490463257,"cot_search_result_score_cutoff":6.429826736450195}},"recipient":"all","channel":"analysis"},{"id":"79b4b06f-ab8f-4fac-85df-0a1c0ee2cfcf","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://github.com/striken-delta/rm-rules-kb/blob/master/rm_knowledge/26/RoboMaster%202026%20%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E9%AB%98%E6%A0%A1%E7%B3%BB%E5%88%97%E8%B5%9B%E6%9C%BA%E5%99%A8%E4%BA%BA%E5%88%B6%E4%BD%9C%E8%A7%84%E8%8C%83%E6%89%8B%E5%86%8CV2.0.0%EF%BC%8820260626%EF%BC%89.txt","domain":"github.com","title":"rm-rules-kb/rm_knowledge/26/RoboMaster 2026 机甲大师高校系列赛机器人制作规范手册V2.0.0（20260626）.txt at master · striken-delta/rm-rules-kb · GitHub","text":"【turn0search21】 [wordlim: 200] Published: 5 months ago; Crawled: 2 weeks ago; 3.82uW/mm²。 ... 关于机器人编号，请参阅《RoboMaster 2026 机甲大师超级对抗赛比 ... 灯条模块通过LED 灯条指示机器人红/蓝方、血量、增益、模块离线等状态。\n","snippet":"3.82uW/mm²。 ... 关于机器人编号，请参阅《RoboMaster 2026 机甲大师超级对抗赛比 ... 灯条模块通过LED 灯条指示机器人红/蓝方、血量、增益、模块离线等状态。","pub_date":null,"crawl_date":null,"pub_timestamp":1782432000.0,"crawl_timestamp":1794096506.0,"ref_id":"turn0search21"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn0search21","minimal_str":"rm-rules-kb/rm_knowledge/26/RoboMaster 2026 机甲大师高校系列赛机器人制作规范手册V2.0.0（20260626）.txt at master · striken-delta/rm-rules-kb · GitHub (https://github.com/striken-delta/rm-rules-kb/blob/master/rm_knowledge/26/RoboMaster%202026%20%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E9%AB%98%E6%A0%A1%E7%B3%BB%E5%88%97%E8%B5%9B%E6%9C%BA%E5%99%A8%E4%BA%BA%E5%88%B6%E4%BD%9C%E8%A7%84%E8%8C%83%E6%89%8B%E5%86%8CV2.0.0%EF%BC%8820260626%EF%BC%89.txt)\n【turn0search21】 [wordlim: 200] Published: 5 months ago; Crawled: 2 weeks ago; ","fetch_request":"{\"q\":\"RoboMaster armor module two light strips both red blue competition dataset official armor plate LED\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":328,"upsert_skip_copy":true,"source_name":"GitHub","result_type":"web","__internal":{"cot_search_result_score":6.983180046081543,"cot_search_result_score_cutoff":6.429826736450195}},"recipient":"all","channel":"analysis"},{"id":"b068f1ec-c4db-4ef0-8006-52d82e62fd87","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://huggingface.co/datasets/rmcv/armor/blob/main/README.md","domain":"huggingface.co","title":"README.md · rmcv/armor at main","text":"【turn0search22】 [wordlim: 200] Crawled: last month; Tags: robomaster armor-plate webdataset ...   * tar 分片每个 0.5–2 GB，内部成对存放 `<key>.jpg` 和 `<key>.json`（WebDataset 格式）。\n","snippet":"Tags: robomaster armor-plate webdataset ...   * tar 分片每个 0.5–2 GB，内部成对存放 `<key>.jpg` 和 `<key>.json`（WebDataset 格式）。","pub_date":null,"crawl_date":null,"pub_timestamp":null,"crawl_timestamp":1792547200.0,"ref_id":"turn0search22"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn0search22","minimal_str":"README.md · rmcv/armor at main (https://huggingface.co/datasets/rmcv/armor/blob/main/README.md)\n【turn0search22】 [wordlim: 200] Crawled: last month; ","fetch_request":"{\"q\":\"RoboMaster armor module two light strips both red blue competition dataset official armor plate LED\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":107,"upsert_skip_copy":true,"result_type":"web","__internal":{"cot_search_result_score":6.983057737350464,"cot_search_result_score_cutoff":6.429826736450195}},"recipient":"all","channel":"analysis"},{"id":"07b0f5c8-5c53-45ae-abc0-603ce96afc1c","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://manuals.plus/m/df6ed787faf4cb85152c6d4f0f4ea3a9e39e6330f7e6b0e7b807e8cedbe69c0e","domain":"manuals.plus","title":"RoboMaster 2019 Robotics Competition Rules Manual (181026)","text":"【turn0search23】 [wordlim: 200] Published: 8.2 years ago; Crawled: last month; Connection wires of the left and right auxiliary light bars are parallel to the ground; 3. The main light bar of Standard Robots must be above the upper edge of the armor module; 1. ... The projectile speed and rate of fire should be displayed (each robot must be capable of shooting using a remote control for the convenience of inspection); 2. ... There MUST any large magnetic material or inducible magnetic material (e.g. iron barrel, motors, magnets) within 70mm of the \"RoboMaster\" logo on the speed measurement module.\n","snippet":"Connection wires of the left and right auxiliary light bars are parallel to the ground; 3. The main light bar of Standard Robots must be above the upper edge of the armor module; 1. ... The projectile speed and rate of fire should be displayed (each robot must be capable of shooting using a remote control for the convenience of inspection); 2. ... There MUST any large magnetic material or inducible magnetic material (e.g. iron barrel, motors, magnets) within 70mm of the \"RoboMaster\" logo on the speed measurement module.","pub_date":null,"crawl_date":null,"pub_timestamp":1537401600.0,"crawl_timestamp":1792748065.0,"ref_id":"turn0search23"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn0search23","minimal_str":"RoboMaster 2019 Robotics Competition Rules Manual (181026) (https://manuals.plus/m/df6ed787faf4cb85152c6d4f0f4ea3a9e39e6330f7e6b0e7b807e8cedbe69c0e)\n【turn0search23】 [wordlim: 200] Published: 8.2 years ago; Crawled: last month; ","fetch_request":"{\"q\":\"DJI RoboMaster Standard Armor Module two light bars red blue team official manual sides\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":219,"upsert_skip_copy":true,"result_type":"web","__internal":{"cot_search_result_score":6.982306003570557,"cot_search_result_score_cutoff":6.429826736450195}},"recipient":"all","channel":"analysis"},{"id":"00e9cd2e-83c6-4ca9-bfaf-344d5c597110","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://manuals.plus/m/b05a65240fa5b2440ff9e306258d8330c503f828be1fa99d0feb434910b66df8","domain":"manuals.plus","title":"ROBOMASTER University Series Robot Competition Instruction Manual","text":"【turn0search24】 [wordlim: 200] Published: 3.1 years ago; Crawled: last month;     Robot visual features: Light indicators on both sides of the Armor Module, and armor stickers. ... For robot numberings, please refer to the \"Robot Line-up\" chapter in the RoboMaster 2024 University Championship Rules Manual. ...     To ensure the protective shells of robots do not affect the shootout battles in the Competition Area and the matchviewing experience, the following specifications must be followed when designing and creating a robot's exterior: Basic Requirements: S30 The cables of robots are neat and not exposed. ...     S35 The Red Team's robots may use a color from the red spectrum for their protective shell, while the Blue Team may use any color from the blue spectrum. ...     S36 A robot must display two school badges or team badges, each facing a different side.\n","snippet":"    Robot visual features: Light indicators on both sides of the Armor Module, and armor stickers. ... For robot numberings, please refer to the \"Robot Line-up\" chapter in the RoboMaster 2024 University Championship Rules Manual. ...     To ensure the protective shells of robots do not affect the shootout battles in the Competition Area and the matchviewing experience, the following specifications must be followed when designing and creating a robot's exterior: Basic Requirements: S30 The cables of robots are neat and not exposed. ...     S35 The Red Team's robots may use a color from the red spectrum for their protective shell, while the Blue Team may use any color from the blue spectrum. ...     S36 A robot must display two school badges or team badges, each facing a different side.","pub_date":null,"crawl_date":null,"pub_timestamp":1698710400.0,"crawl_timestamp":1790624853.0,"ref_id":"turn0search24"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn0search24","minimal_str":"ROBOMASTER University Series Robot Competition Instruction Manual (https://manuals.plus/m/b05a65240fa5b2440ff9e306258d8330c503f828be1fa99d0feb434910b66df8)\n【turn0search24】 [wordlim: 200] Published: 3.1 years ago; Crawled: last month; ","fetch_request":"{\"q\":\"RoboMaster armor module two light strips both red blue competition dataset official armor plate LED\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":251,"upsert_skip_copy":true,"result_type":"web","__internal":{"cot_search_result_score":6.981017827987671,"cot_search_result_score_cutoff":6.429826736450195}},"recipient":"all","channel":"analysis"},{"id":"7adb2853-7002-4ec9-b28c-e87bd503684d","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://device.report/m/6684a45229a64dc2a5b03314b0750a17c5a0019fe7aebda56ec937a11c1bbc77","domain":"device.report","title":"ROBOMASTER 23rd China Robot Competition Instructions","text":"【turn0search25】 [wordlim: 200] Published: 2.6 years ago; Crawled: last week;      2024 DJI All Rights Reserved. ... A Light Indicator Module can be mounted on an Armor Module and secured to the armor support frame using ten M3 screws. ...     [1] Side light indicator ... In the below description, the standard Cartesian coordinate system consisting of x, y and z axes is used for the robot, and the origin is the robot's center of mass.\n","snippet":"     2024 DJI All Rights Reserved. ... A Light Indicator Module can be mounted on an Armor Module and secured to the armor support frame using ten M3 screws. ...     [1] Side light indicator ... In the below description, the standard Cartesian coordinate system consisting of x, y and z axes is used for the robot, and the origin is the robot's center of mass.","pub_date":null,"crawl_date":null,"pub_timestamp":1713398400.0,"crawl_timestamp":1794594545.0,"ref_id":"turn0search25"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn0search25","minimal_str":"ROBOMASTER 23rd China Robot Competition Instructions (https://device.report/m/6684a45229a64dc2a5b03314b0750a17c5a0019fe7aebda56ec937a11c1bbc77)\n【turn0search25】 [wordlim: 200] Published: 2.6 years ago; Crawled: last week; ","fetch_request":"{\"q\":\"DJI RoboMaster Standard Armor Module two light bars red blue team official manual sides\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":173,"upsert_skip_copy":true,"source_name":"device.report","result_type":"web","__internal":{"cot_search_result_score":6.980925559997559,"cot_search_result_score_cutoff":6.429826736450195}},"recipient":"all","channel":"analysis"},{"id":"13526fdf-8bfc-44e2-aa9a-d3240a21cb82","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://www.manualshelf.com/manual/dji/cp-rm-00000103-02/2-1-user-manual-english/page-26.html","domain":"www.manualshelf.com","title":"DJI - RoboMaster S1 Remote Controlled Robot : User Manual : Page 26","text":"【turn0search26】 [wordlim: 200] Crawled: last month; ROBOMASTER S1\n\nUser Manual ... The S1 features LED indicators on the four armor modules of the chassis body and on both sides of ... Updating rmware White bars indicating progress Solid white\n\nFirmware update failed Solid red Solid red ... team color\n","snippet":"ROBOMASTER S1\n\nUser Manual ... The S1 features LED indicators on the four armor modules of the chassis body and on both sides of ... Updating rmware White bars indicating progress Solid white\n\nFirmware update failed Solid red Solid red ... team color","pub_date":null,"crawl_date":null,"pub_timestamp":null,"crawl_timestamp":1791054678.0,"ref_id":"turn0search26"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn0search26","minimal_str":"DJI - RoboMaster S1 Remote Controlled Robot : User Manual : Page 26 (https://www.manualshelf.com/manual/dji/cp-rm-00000103-02/2-1-user-manual-english/page-26.html)\n【turn0search26】 [wordlim: 200] Crawled: last month; ","fetch_request":"{\"q\":\"DJI RoboMaster Standard Armor Module two light bars red blue team official manual sides\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":136,"upsert_skip_copy":true,"result_type":"web","__internal":{"cot_search_result_score":6.97760283946991,"cot_search_result_score_cutoff":6.429826736450195}},"recipient":"all","channel":"analysis"},{"id":"708bb17d-e9ab-4393-8658-b54e4b4f1671","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://huggingface.co/datasets/rmcv/armor","domain":"huggingface.co","title":"rmcv/armor · Datasets at Hugging Face","text":"【turn0search27】 [wordlim: 200] Crawled: last month; Tags: robomaster armor-plate webdataset ...   * tar 分片每个 0.5–2 GB，内部成对存放 `<key>.jpg` 和 `<key>.json`（WebDataset 格式）。\n","snippet":"Tags: robomaster armor-plate webdataset ...   * tar 分片每个 0.5–2 GB，内部成对存放 `<key>.jpg` 和 `<key>.json`（WebDataset 格式）。","pub_date":null,"crawl_date":null,"pub_timestamp":null,"crawl_timestamp":1790976410.0,"ref_id":"turn0search27"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn0search27","minimal_str":"rmcv/armor · Datasets at Hugging Face (https://huggingface.co/datasets/rmcv/armor)\n【turn0search27】 [wordlim: 200] Crawled: last month; ","fetch_request":"{\"q\":\"RoboMaster armor module two light strips both red blue competition dataset official armor plate LED\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":104,"upsert_skip_copy":true,"result_type":"web","__internal":{"cot_search_result_score":6.976912617683411,"cot_search_result_score_cutoff":6.429826736450195}},"recipient":"all","channel":"analysis"},{"id":"7dcf15bf-e8a1-4ff0-911e-92adc1ab3a5d","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://www.dji.com/robomaster-s1/programming-guide","domain":"www.dji.com","title":"RoboMaster S1 - Programming Guide - DJI","text":"【turn0search28】 [wordlim: 200] Crawled: today; When any point on the armor is hit, the robot’s HP reduces by 1; when the HP level drops to 0, all LEDs will turn off and the robot will stop moving. ... If the gimbal is the last armor section hit, all LEDs on the gimbal will flash red. ... ID=3: Chassis left side\n","snippet":"When any point on the armor is hit, the robot’s HP reduces by 1; when the HP level drops to 0, all LEDs will turn off and the robot will stop moving. ... If the gimbal is the last armor section hit, all LEDs on the gimbal will flash red. ... ID=3: Chassis left side","pub_date":null,"crawl_date":null,"pub_timestamp":null,"crawl_timestamp":1795460224.0,"ref_id":"turn0search28"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn0search28","minimal_str":"RoboMaster S1 - Programming Guide - DJI (https://www.dji.com/robomaster-s1/programming-guide)\n【turn0search28】 [wordlim: 200] Crawled: today; ","fetch_request":"{\"q\":\"DJI RoboMaster Standard Armor Module two light bars red blue team official manual sides\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":127,"upsert_skip_copy":true,"source_name":"DJI Official","result_type":"web","__internal":{"cot_search_result_score":6.976706266403198,"cot_search_result_score_cutoff":6.429826736450195}},"recipient":"all","channel":"analysis"},{"id":"ee7eee35-98ec-4a8b-9aef-9a5a3bf1a167","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://www.scribd.com/document/826569426/RoboMaster-2024-%25E6%259C%25BA%25E7%2594%25B2%25E5%25A4%25A7%25E5%25B8%2588%25E9%25AB%2598%25E6%25A0%25A1%25E7%25B3%25BB%25E5%2588%2597%25E8%25B5%259B%25E6%259C%25BA%25E5%2599%25A8%25E4%25BA%25BA%25E5%2588%25B6%25E4%25BD%259C%25E8%25A7%2584%25E8%258C%2583%25E6%2589%258B%25E5%2586%258C","domain":"www.scribd.com","title":"RoboMaster 2024 机甲大师高校系列赛机器人制作规范手册 | PDF","text":"【turn0search29】 [wordlim: 200] Published: 3.1 years ago; Crawled: last week; 2.1.4 视觉特征 ... 关于机器人编号，请参阅《RoboMaster 2024 机甲大师超级对抗赛比\n","snippet":"2.1.4 视觉特征 ... 关于机器人编号，请参阅《RoboMaster 2024 机甲大师超级对抗赛比","pub_date":null,"crawl_date":null,"pub_timestamp":1697587200.0,"crawl_timestamp":1794488322.0,"ref_id":"turn0search29"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn0search29","minimal_str":"RoboMaster 2024 机甲大师高校系列赛机器人制作规范手册 | PDF (https://www.scribd.com/document/826569426/RoboMaster-2024-%25E6%259C%25BA%25E7%2594%25B2%25E5%25A4%25A7%25E5%25B8%2588%25E9%25AB%2598%25E6%25A0%25A1%25E7%25B3%25BB%25E5%2588%2597%25E8%25B5%259B%25E6%259C%25BA%25E5%2599%25A8%25E4%25BA%25BA%25E5%2588%25B6%25E4%25BD%259C%25E8%25A7%2584%25E8%258C%2583%25E6%2589%258B%25E5%2586%258C)\n【turn0search29】 [wordlim: 200] Published: 3.1 years ago; Crawled: last week; ","fetch_request":"{\"q\":\"RoboMaster armor module two light strips both red blue competition dataset official armor plate LED\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":304,"upsert_skip_copy":true,"source_name":"Scribd","result_type":"web","__internal":{"cot_search_result_score":6.97575318813324,"cot_search_result_score_cutoff":6.429826736450195}},"recipient":"all","channel":"analysis"},{"id":"827cccb2-e215-4314-aa31-526d3a0879eb","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://manuals.plus/m/4e998745d6030bc5cff7c61affce12c530acc4f50d7e6562adc1860aa40a3457","domain":"manuals.plus","title":"ROBOMASTER RoboMaster 2022 University AI Challenge Rules User Guide","text":"【turn0search30】 [wordlim: 200] Published: 5.1 years ago; Crawled: 5 months ago; The environment in and around the Competition Area is relatively complex. ...     \fR6 Do not project light onto an Armor Module and do not mount any structure or device that interferes with Computer Vision feature recognition of the Armor Module by reflecting or refracting light on both sides of the Armor Module on the robot. ...     For example: when 135s into the match, all the armor module light bars of the RED 1 is changed to blue, and the light bars of other modules remain red.\n","snippet":"The environment in and around the Competition Area is relatively complex. ...     \fR6 Do not project light onto an Armor Module and do not mount any structure or device that interferes with Computer Vision feature recognition of the Armor Module by reflecting or refracting light on both sides of the Armor Module on the robot. ...     For example: when 135s into the match, all the armor module light bars of the RED 1 is changed to blue, and the light bars of other modules remain red.","pub_date":null,"crawl_date":null,"pub_timestamp":1634256000.0,"crawl_timestamp":1782044469.0,"ref_id":"turn0search30"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn0search30","minimal_str":"ROBOMASTER RoboMaster 2022 University AI Challenge Rules User Guide (https://manuals.plus/m/4e998745d6030bc5cff7c61affce12c530acc4f50d7e6562adc1860aa40a3457)\n【turn0search30】 [wordlim: 200] Published: 5.1 years ago; Crawled: 5 months ago; ","fetch_request":"{\"q\":\"RoboMaster armor module two light strips both red blue competition dataset official armor plate LED\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":200,"upsert_skip_copy":true,"result_type":"web","__internal":{"cot_search_result_score":6.972232699394226,"cot_search_result_score_cutoff":6.429826736450195}},"recipient":"all","channel":"analysis"},{"id":"74a86bb5-3526-4629-845b-9f0dfd4be1d0","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://www.dji.com/robomaster-ep-core","domain":"www.dji.com","title":"Support for RoboMaster EP Core - DJI United States","text":"【turn0search31】 [wordlim: 200] Crawled: 2 weeks ago; Go to Settings -> Display in the RoboMaster app to change the color of the armor LED indicator. ... (3) Check whether the hit detection/motion controller module functions normally in the RoboMaster app.\n","snippet":"Go to Settings -> Display in the RoboMaster app to change the color of the armor LED indicator. ... (3) Check whether the hit detection/motion controller module functions normally in the RoboMaster app.","pub_date":null,"crawl_date":null,"pub_timestamp":null,"crawl_timestamp":1793873636.0,"ref_id":"turn0search31"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn0search31","minimal_str":"Support for RoboMaster EP Core - DJI United States (https://www.dji.com/robomaster-ep-core)\n【turn0search31】 [wordlim: 200] Crawled: 2 weeks ago; ","fetch_request":"{\"q\":\"DJI RoboMaster Standard Armor Module two light bars red blue team official manual sides\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":98,"upsert_skip_copy":true,"source_name":"DJI","result_type":"web","__internal":{"cot_search_result_score":6.970638751983643,"cot_search_result_score_cutoff":6.429826736450195}},"recipient":"all","channel":"analysis"},{"id":"09ae42b9-84ae-4806-87a0-6a9e52206b31","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://github.com/Sarcasticsquadd/Robomaster-onboarding","domain":"github.com","title":"GitHub - Sarcasticsquadd/Robomaster-onboarding · GitHub","text":"【turn0search32】 [wordlim: 200] Crawled: last month;     * `cv::Scalar lowerHSV2`: The second lower bound of the HSV color range of red light bars. ... Scroll back up in this doc, and notice how the armor plates of the robot have two uniformly shaped and colored \"light bars.\" ... Now your goal is to match up which ones likely represent the armor plate's light bars. ... Purdue RoboMaster Club Algorithm Team\n","snippet":"    * `cv::Scalar lowerHSV2`: The second lower bound of the HSV color range of red light bars. ... Scroll back up in this doc, and notice how the armor plates of the robot have two uniformly shaped and colored \"light bars.\" ... Now your goal is to match up which ones likely represent the armor plate's light bars. ... Purdue RoboMaster Club Algorithm Team","pub_date":null,"crawl_date":null,"pub_timestamp":null,"crawl_timestamp":1792731861.0,"ref_id":"turn0search32"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn0search32","minimal_str":"GitHub - Sarcasticsquadd/Robomaster-onboarding · GitHub (https://github.com/Sarcasticsquadd/Robomaster-onboarding)\n【turn0search32】 [wordlim: 200] Crawled: last month; ","fetch_request":"{\"q\":\"RoboMaster armor module two light strips both red blue competition dataset official armor plate LED\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":143,"upsert_skip_copy":true,"source_name":"GitHub","result_type":"web","__internal":{"cot_search_result_score":6.969230771064758,"cot_search_result_score_cutoff":6.429826736450195}},"recipient":"all","channel":"analysis"},{"id":"4f923de3-e6bf-4f9d-9e6a-eba411e1eeed","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://www.youtube.com/watch?v=wq1dDl36Luc","domain":"www.youtube.com","title":"How to Assemble RoboMaster S1 - YouTube","text":"【turn0youtube41】 [wordlim: 200] Published: 7.5 years ago; Crawled: 4 weeks ago; Join the OFFICIAL DJI ROBOMASTER S1 OWNERS GROUP:   / robomasters\n","snippet":"Join the OFFICIAL DJI ROBOMASTER S1 OWNERS GROUP:   / robomasters","pub_date":null,"crawl_date":null,"pub_timestamp":1560211200.0,"crawl_timestamp":1792938439.0,"ref_id":"turn0youtube41"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web-youtube","result_source":"labrador","ref_id":"turn0youtube41","minimal_str":"How to Assemble RoboMaster S1 - YouTube (https://www.youtube.com/watch?v=wq1dDl36Luc)\n【turn0youtube41】 [wordlim: 200] Published: 7.5 years ago; Crawled: 4 weeks ago; ","fetch_request":"{\"q\":\"DJI RoboMaster Standard Armor Module two light bars red blue team official manual sides\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":87,"upsert_skip_copy":true,"result_type":"web-youtube","__internal":{"cot_search_result_score":6.429826736450195,"cot_search_result_score_cutoff":6.429826736450195}},"recipient":"all","channel":"analysis"},{"id":"56cf8621-a7a5-4622-abab-929c8114d3a7","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://www.youtube.com/watch?v=nYG7XazVO98","domain":"www.youtube.com","title":"RoboMaster S1 several new functions announced！！ - YouTube","text":"【turn0youtube42】 [wordlim: 200] Published: 7.0 years ago; Crawled: 5 months ago; \"Media\" programming module adds \"Play note\" Scratch blocks. ... 【Team】: Players are divided into two teams: Red and Blue. ... Markers A to D can be printed/downloaded from the official DJI website) ... PKG installation files are available for download at the official RoboMaster S1 website.\n","snippet":"\"Media\" programming module adds \"Play note\" Scratch blocks. ... 【Team】: Players are divided into two teams: Red and Blue. ... Markers A to D can be printed/downloaded from the official DJI website) ... PKG installation files are available for download at the official RoboMaster S1 website.","pub_date":null,"crawl_date":null,"pub_timestamp":1574985600.0,"crawl_timestamp":1782397964.0,"ref_id":"turn0youtube42"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web-youtube","result_source":"labrador","ref_id":"turn0youtube42","minimal_str":"RoboMaster S1 several new functions announced！！ - YouTube (https://www.youtube.com/watch?v=nYG7XazVO98)\n【turn0youtube42】 [wordlim: 200] Published: 7.0 years ago; Crawled: 5 months ago; ","fetch_request":"{\"q\":\"DJI RoboMaster Standard Armor Module two light bars red blue team official manual sides\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":133,"upsert_skip_copy":true,"result_type":"web-youtube","__internal":{"cot_search_result_score":6.359885096549988,"cot_search_result_score_cutoff":6.429826736450195}},"recipient":"all","channel":"analysis"}],"error":null,"_codex_apps":{"resource_uri":"/connector_openai_search_service/implicit_link::connector_openai_search_service/web_run"}}}
> ```
>
> MCP tool call
>
> codex_apps.search_service.web_run
>
> ```json
> {
> "find": [
>  {
>    "pattern": "装甲模块两侧灯条",
>    "ref_id": "turn0search37"
>  },
>  {
>    "pattern": "红方机器人显示红色",
>    "ref_id": "turn0search2"
>  },
>  {
>    "pattern": "一侧的灯条无法点亮",
>    "ref_id": "turn0search0"
>  }
> ],
> "response_length": "short"
> }
> ```
>
> ```text
> 装甲模块至多粘贴 1 张装甲贴纸。 (https://bbs-web-static.robomaster.com/6367360c67454a2b9e448fc3b980d1bd1766656409272/RoboMaster%202026%20%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E9%AB%98%E6%A0%A1%E7%B3%BB%E5%88%97%E8%B5%9B%E6%9C%BA%E5%99%A8%E4%BA%BA%E5%88%B6%E4%BD%9C%E8%A7%84%E8%8C%83%E6%89%8B%E5%86%8CV1.1.0%EF%BC%8820251225%EF%BC%89.pdf)
> 【turn1view0】 [wordlim: 200] Crawled: today; Content type: application/pdf; Source: find({"ref_id":"turn0search37","pattern":"装甲模块两侧灯条"}); Total lines: 4330
> L707: ● 激光发射装置发射的波需为连续波（CW）。
> L708: 
> L709: S30 检录时，激光发射装置需在水平距离 5m 的竖直墙面上垂直投射，激光光斑包围圆直径≤7.5mm。
> L710: 
> L711: 💡 建议在水平距离 5m 的竖直墙面上垂直投射，激光光斑包围圆直径≥5.5mm。
> L712: 
> L713: S31 机器人及其他装置可用的激光安全规格如下表所示：
> L714: 
> L715: <table id="e1">
> L716: 
> L717: | 适用设备/机器人 | 激光安全规格：Class I | 激光安全规格：Class II | 激光安全规格：Class III 及以上 |
> L718: |---|---|---|---|
> L719: | 激光发射装置 | 允许（不建议） | 允许 | 不允许 |
> L720: | 其他 | 允许 | 不允许 | 不允许 |
> L721: 
> L722: </table>
> L723: ## 2.1.4 视觉特征
> L724: 
> L725: 裁判系统装甲模块两侧有明显的灯光效果供机器人自动识别瞄准算法的开发。赛场及周围的环境比较复杂，组委会无法保证比赛现场视觉特征不会造成视觉干扰，视觉算法应适应场地光线的变化与周边可能的其它干扰。
> L726: 
> L727: 设计机器人时需遵循以下规范：
> L728: 
> L729: S32 不得模拟视觉特征。
> L730: 
> L731: S33 不得使用任何手段改变机器人视觉特征。
> L732: 
> L733: 💡
> L734: - 机器人视觉特征：装甲模块两侧灯条、装甲贴纸、激光检测模块灯效。
> L735: - 场地视觉特征：飞镖发射站、视觉标签、能量机关灯效、科技核心灯效、飞镖引导灯等。
> L736: ## 2.1.5 装甲贴纸
> L737: 
> L738: 赛前检录和比赛中，组委会工作人员将按照机器人编号规则给机器人提供对应的装甲贴纸。关于贴纸示意图，请参阅“附录二 参考图纸”。关于机器人编号，请参阅《RoboMaster 2026 机甲大师超级对抗赛比赛规则手册》中的“机器人阵容”章节。
> L739: 
> L740: 为机器人粘贴装甲贴纸时需遵循以下规范：
> L741: 
> L742: S34 机器人需按照规则粘贴对应编号的装甲贴纸，数字与符号方向正确，无明显气泡，且贴纸无破损，1 块
> L743: 
> L744: 19　© 2025 大疆 版权所有
> L745: 
> L746: 装甲模块至多粘贴 1 张装甲贴纸。
> L747: 
> L748: S35 组委会提供的装甲贴纸仅可张贴在装甲模块上，除组委会提供的装甲贴纸，不可在机器人的装甲模块或其它外观结构上粘贴形似装甲贴纸的图案。
> L749: ## 2.1.6 外观设计
> L750: 
> L751: 为了防止机器人的外观设计影响赛场上射击对抗以及观赛体验，设计与制作机器人外观时需遵循以下规范：
> L752: 
> L753: **基础要求：**
> L754: 
> L755: S36 机器人的线路需整齐、无金属线芯裸露，无法避免的外露线材需用拖链、理线器等材料进行保护。
> L756: 
> L757: S37 机器人的外观中不得出现明显影响美观的材料，如洗脸盆、塑料瓶、瓦楞纸、床单、白色泡沫板、气垫膜等。
> L758: 
> L759: S38 不得使用渔网作为外观设计材料，但是可以用于制作空中机器人保护罩。
> L760: 
> L761: S39 不得设计或使用尖锐结构，以防造成场地破坏和人员伤害。
> L762: 
> L763: **光泽度：**
> L764: 
> L765: S40 机器人任意大于 10mm*20mm 的区域外观的光泽度不得大于 30Gs。光轴、摄像头镜片等降低光泽度后无法使用的物品除外，但此类物品与装甲模块两侧灯条边缘的最短直线距离需大于 100mm。
> L766: 
> L767: **涂装颜色：**
> L768: 
> L769: <visual_element id="e1">
> L770: 提示图标（灯泡）及两条建议：
> L771: - 建议全队机器人外观风格协调一致。
> L772: - 建议单个机器人外观上带有两个己方学校校徽或队徽，分别贴在不同方向。单个校徽或队徽的面积大小不超过 100mm*100mm。校徽或队徽需处于机器人的显眼位置，且与装甲模块两侧灯条的距离不小于 30mm。如果出现外观不满足规范的情况，检录工作人员会要求更正校徽或者队徽的粘贴位置或大小。
> L773: </visual_element>
> L774: 
> L775: S41 红方机器人保护壳颜色可使用红色系，蓝方机器人可使用蓝色系。机器人至多出现 4 处对方赛队颜色的区域，且单个区域的面积不得超过 60mm*60mm。
> L776: 
> L777: <visual_element id="e2">
> L778: 提示图标（灯泡）及建议：
> L779: 
> L780: 在设计机器人时，建议尽可能不使用红色系或蓝色系的配件。
> 
> --------------------------------------------------------------------------------
> 〖RM2018 技术答疑〗裁判系统FAQ(增加裁判系统异常灯效说明)-RoboMaster 社区 (https://bbs.robomaster.com/article/3622?source=5)
> 【turn1view1】 [wordlim: 200] Crawled: 2 weeks ago; Content type: text/html; Source: find({"ref_id":"turn0search2","pattern":"红方机器人显示红色"}); Total lines: 227
> L0: 【0†文章】 【1†问答】 【2†专栏】
> L1: 
> L2: [Input: 多个关键词可用逗号或空格隔开]
> L3: 
> L4: 发帖
> L5: 
> L6: 我的战队
> L7: 
> L8: 〖RM2018 技术答疑〗裁判系统FAQ(增加裁判系统异常灯效说明)
> L9: 
> L10: 28206
> L11: 
> L12: 0
> L13: 
> L14: 90
> L15: 
> L16: 2017-10-26
> L17: 
> L18: 2018赛季总决赛即将开始，为了方便大家平时使用裁判系统现在把截止目前为止遇到的裁判系统问题总结如下：
> L19: 
> L20: 裁判系统FAQ
> L21: 下表是裁判系统的异常灯效，方便快速定位问题，详细说明可以参照表格下面的FAQ[attach]17921[/attach]
> L22: 1. 装甲模块：
> L23: 1) 现象：装甲模块指示灯条红蓝双闪；
> L24: 原因1：传感器损坏；
> L25: 解决办法：更换装甲模块；
> L26: 补充说明：传感器额定承受压力是16.5m/s的高尔夫球打击，平时使用时撞击所产生的压力可能会大于16.5m/s的高尔夫球产生的压力，所以建议平时使用增加防撞结构；
> L27: 原因2：装甲模块上电时有压力未释放，例如装甲模块上电时被外力挤压；
> L28: 解决办法：排除外力，重新上电可恢复正常。
> L29: 原因3：机器人类型设置错误；
> L30: 解决办法：设置正确的机器人ID，比如小装甲模块只能设置为步兵1、4、5；
> L31: 补充说明：大小装甲模块内部使用的自检参数是不同的，装甲模块会根据机器人类型和ID来选择使用对应的参数工作。
> L32: 2) 现象：所有装甲模块指示灯条正常显示（红方机器人显示红色，打击时会红灯闪烁；蓝方机器人显示蓝色，打击时会蓝灯闪烁），但主控模块显示屏显示装甲模块离线，打击每一块装甲模块，主控模块灯条的辅助灯均会闪烁；
> L33: 原因：装甲模块ID设置错误；
> L34: 解决办法：重新设置装甲ID；
> L35: 补充说明：不同机器人的装甲模块数量不同，每个装甲模块都有对应的ID，比如步兵机器人需要4块装甲模块，那么步兵机器人的装甲模块ID应该为0~3，比如缺少1号ID，主控模块显示屏则会显示装甲模块1离线。
> L36: 3) 现象：所有装甲模块指示灯条正常显示（红方机器人显示红色，打击时会红灯闪烁；蓝方机器人显示蓝色，打击时会蓝灯闪烁），但主控模块显示屏显示装甲模块离线，部分装甲模块被打击时，主控模块灯条的辅助灯不闪烁；
> L37: 原因：部分装甲模块被打击时，主控模块灯条的辅助灯不闪烁，则这几块装甲模块与主控模块的连线异常；
> L38: 解决办法：检查该装甲模块与主控模块之间的连线，排除连线异常问题；
> L39: 4) 现象：上电后装甲模块指示灯不亮，装甲模块背部板载指示灯红色、绿色、黄色常亮或者有规律地慢速闪烁，打击该装甲模块，装甲模块背部板载指示灯不会改变状态；
> L40: 原因：该装甲模块固件损坏；
> L41: 解决办法：重新升级固件；
> L42: 补充说明：裁判系统升级固件时，如果存在装甲模块ID重复，则会导致ID重复的所有装甲模块固件被损坏；比如出厂的装甲模块ID均为0号，如果不设置ID就直接升级，将会导致所有装甲模块固件损坏，如果存在多块装甲模块固件同时被损坏，则应该断开ID重复的装甲模块，或者只连接一块装甲模块到主控模块上，再进行升级，否则会出现升级失败的情况；
> L43: 5) 现象：装甲模块背部板载指示灯红色、绿色、黄色常亮或者有规律地慢速闪烁，打击该装甲模块，装甲模块背部板载指示灯改变状态为快速闪烁3次然后恢复之前的状态；
> L44: 原因：该装甲模块指示灯损坏；
> L45: 解决办法：更换装甲模块；
> L46: 6) 现象：上电后装甲模块指示灯不亮，装甲模块背部板载指示不亮；
> L47: 原因1：装甲模块供电异常，未通电或者短路；
> L48: 解决办法：检查该装甲模块供电线路，排除线路异常；
> L49: 原因2：装甲模块损坏；
> L50: 解决办法：更换装甲模块；
> L51: 7) 现象：上电后装甲模块紫灯持续闪烁；
> L52: 原因：装甲模块与主控模块通信失败；
> L53: 解决办法：检查主控模块是否工作正常；
> L54: 8) 现象：上电后装甲模块红灯或蓝灯常亮一次然后熄灭；
> L55: 原因：装甲模块与主控模块之间的连线故障；
> L56: 解决办法：检查装甲模块的连线，排除连线异常；
> L57: 9) 现象：上电后装甲模块红灯或蓝灯常亮，打击该装甲模块装甲指示灯闪烁，但主控模块灯条辅助灯不闪烁，机器人不掉血，从主控模块读取装甲模块的版本，可以读到该装甲模块的版本；
> L58: 原因：主控模块debug功能关闭了装甲伤害检测；
> L59: 解决办法：使用主控模块显示屏开启装甲伤害检测；
> L60: 10) 现象：上电后装甲模块亮一次紫灯后变为红/蓝色，工作正常；
> L61: 原因：装甲模块使用大装甲参数时会有此现像，比如机器人设置为英雄2号；该功能用于区分装甲模块的参数是否正确，由于是调试参数，所以没有同步的到规范手册。
> L62: 解决办法：为正常现像；
> L63: 2. 主控模块：
> L64: 1) 现象：主控模块上电后，底盘或云台电源输出接口只有一个有电；
> L65: 原因：主控模块底盘或云台输出接口mos开关损坏；
> L66: 解决办法：更换主控模块
> L67: 补充说明：主控灯柱的底盘和云台输出不宜承受过大的电涌，容易导致mos器件击穿，出现不供电或者无法切断电源的问题；
> L68: 2) 现象：主控模块上电后，底盘或云台电源输出接口均没有电压输出；
> L69: 原因1：主控模块未开启离线模式；
> L70: 解决办法：进入debug菜单，手动开启离线模式；
> L71: 3）现象：主控模块上电后，底盘或云台电源输出接口均没有电压输出，手动开启离线模式，依然没有电压输出；
> L72: 原因：主控模块底盘或云台输出接口mos开关损坏；
> L73: 补充说明1：主控灯柱的底盘和云台输出不宜承受过大的电涌，容易导致mos器件击穿，出现不供电或者无法切断电源的问题；
> L74: 补充说明2：主控模块的会根据定位模块来决定是否上电：如果定位模块在比赛场地内，必须登录服务器才能给底盘上电；如果定位模块在比赛场地外或者未安装定位模块则只能手动进入debug菜单，开启离线模式而上电（从4.0.0.25以后的版本，长按确认键可以保存离线模式到flash）；
> L75: 4) 现象：主控模块指示灯条主灯不亮，辅助灯黄灯闪烁，主控模块显示屏无显示，主控模块板载信号灯红色常亮；
> L76: 原因：主控模块固件损坏；
> L77: 解决办法：重新升级主控模块固件；
> L78: 补充说明：主控模块固件较大，升级时要注意通信链路的稳定性，裁判系统升级使用的串口波特率为921600，确保升级所使用的串口模块在该波特率下能稳定工作，否则会导致主控模块升级失败，固件损坏；
> L79: 5) 现象：主控模块指示灯条主灯和辅助灯均不亮，主控模块显示屏无显示，主控模块板载信号灯不亮；
> 
> --------------------------------------------------------------------------------
> 关于 RoboMaster 2025 机甲大师超级对抗赛·区域赛赛事调研—研发产品板块反馈说明-RoboMaster 社区 (https://bbs.robomaster.com/article/760616?source=4)
> 【turn1view2】 [wordlim: 200] Crawled: 3 days ago; Content type: text/html; Source: find({"ref_id":"turn0search0","pattern":"一侧的灯条无法点亮"}); Total lines: 53
> No matching text found for "一侧的灯条无法点亮"
> ```
>
> </details>
> </details>

是你说的第一种。**标准 RoboMaster 装甲板左右各有一根灯条，两根都能显示红色或蓝色。** 正常比赛时，同一块板的左右灯条显示同一种颜色，红方两根都亮红，蓝方两根都亮蓝。[RoboMaster 机器人制作规范 §2.1.4](https://bbs-web-static.robomaster.com/6367360c67454a2b9e448fc3b980d1bd1766656409272/RoboMaster%202026%20%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E9%AB%98%E6%A0%A1%E7%B3%BB%E5%88%97%E8%B5%9B%E6%9C%BA%E5%99%A8%E4%BA%BA%E5%88%B6%E4%BD%9C%E8%A7%84%E8%8C%83%E6%89%8B%E5%86%8CV1.1.0%EF%BC%8820251225%EF%BC%89.pdf) · [裁判系统 FAQ](https://bbs.robomaster.com/article/3622?source=5)

代码里的 `red_hsv/low` 和 `red_hsv/high` 是因为**红色的色相跨在 OpenCV 的 `0` 和 `179` 两端**。两个范围合起来就是一张红色掩膜，再从这张掩膜里找左右灯条。同一辆车的相邻装甲板也可以是同色，所以我们还需要用间距、方向等条件判断两根灯条是否属于同一块板。

> 替换原来的两两配对循环应该在第几行改

<details><summary>2 previous messages</summary>

> 我看一下这份 `image_input.cpp` 的行号，帮你确认旧配对循环从哪一行开始、到哪一个右花括号结束。
>
> <details><summary>Explored a file</summary>
>
> - Read `./attachments/d8c12f41-e303-48fa-a154-886ec41d71ed/image_input.cpp`
>
> </details>
> </details>

你上传的 `image_input.cpp` 里，**替换第 126～158 行（含首尾）**。

- **第 126 行**是旧配对的注释 `// i 固定第一根候选...`，第 127 行开始遍历候选灯条。
- **第 157、158 行**的两个 `}` 分别结束旧配对的内层和外层循环，选区到第 158 行结束。
- **第 159 行**的 `}` 结束的是红蓝掩膜循环。它应接在新配对代码下方，再往下就是第 160 行的 `output_image`。

把这段选区换成之前给你的**从 `const auto long_axis_angle = ...` 开始，到最后画黄框的循环结束**的整段代码。`<utility>` 和角度参数在你这份文件里已经加好了。

> ## /root/ros_ws/catkin_ws/src/ft_detector/src/image_input.cpp: In lambda function:
>
> \
> /root/ros_ws/catkin_ws/src/ft_detector/src/image_input.cpp:128:3: error: ‘r’ was not declared in this scope\
> &#x20; 128 |   r  eturn box.angle + (box.size.height > box.size.width ? 90.0 : 0.0);\
> &#x20;     \|   ^\
> /root/ros_ws/catkin_ws/src/ft_detector/src/image_input.cpp: In lambda function:\
> /root/ros_ws/catkin_ws/src/ft_detector/src/image_input.cpp:155:45: error: invalid operands of types ‘void’ and ‘void’ to binary ‘operator-’\
> &#x20; 155 |           std::remainder(long_axis_angle(a) - long_axis_angle(b), 180.0));\
> &#x20;     \|                          \~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~ ^ \~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\
> &#x20;     \|                                         |                    |\
> &#x20;     \|                                         void                 void\
> make[2]: \*\*\* [ft_detector/CMakeFiles/ft_image_input.dir/build.make:63: ft_detector/CMakeFiles/ft_image_input.dir/src/image_input.cpp.o] Error 1\
> make[1]: \*\*\* [CMakeFiles/Makefile2:1540: ft_detector/CMakeFiles/ft_image_input.dir/all] Error 2\
> make[1]: \*\*\* Waiting for unfinished jobs....\
> [ 95%] Linking CXX executable /root/ros_ws/catkin_ws/devel/lib/smb_highlevel_controller/obstacle_monitor\
> [ 95%] Built target obstacle_monitor\
> make: \*\*\* [Makefile:141: all] Error 2\
> Invoking "make -j32 -l32" failed\
> 编译报错了

**根因在第 128 行。** `return` 中间多了空格，变成了 `r  eturn`。把 `long_axis_angle` 这几行改成：

```cpp
const auto long_axis_angle = [](const cv::RotatedRect& box) {
  return box.angle + (box.size.height > box.size.width ? 90.0 : 0.0);
};
```

第 155 行是连带报错。编译器没有识别到有效的 `return`，就把这个 lambda 的返回类型推断为 `void`，于是两个调用结果无法相减。修好 `return` 后，它会返回一个数值，角度差就能正常计算。

按 `Ctrl+S` 保存，再运行 `catkin_make`。

> 错框的问题好一点，但还是有，我刚刚回看文档上面写“灯条角度统一到同一范围（例如 [-90, 90) ），否\
> 则角度差会在边界跳变。”这是什么意思，跟刚刚写的角度是一回事吗

**是同一个问题。** 文档说的「边界跳变」，是指灯条看起来只转了一点，但角度数值一跨过范围的边界，直接相减就会得到一个很大的差。

比如两根灯条都几乎竖直，一根是 `89°`，另一根是 `-89°`。直接相减得到 `178°`，但**灯条的长轴首尾等价**，转 `180°` 后还是同一条轴。把 `-89°` 看成等价的 `91°`，就能看出两根灯条的方向只差 **`2°`**。

你刚写的代码分两步处理：

1. **`long_axis_angle(...)` 取灯条长边的角度。** 旋转矩形有宽和高，哪条边更长，就用哪条边的方向。
2. **`std::abs(std::remainder(角度差, 180.0))` 算两根长轴的最小夹角。** 上面例子中的 `178°` 会折回 `-2°`，取绝对值后就是 `2°`。

文档里的 `[-90°, 90°)` 是表示单根灯条方向的一种约定。即使用了这个范围，`89°` 和 `-89°` 也会分别落在两端，所以**比较时仍要处理环绕**。你当前的代码已经做了这一步。

至于剩下的错框，**两块不同装甲板上的灯条也可能几乎平行**。这种情况下，它们通过角度检查是符合预期的。可以先暂停一帧看错配的两根灯条是否确实接近平行，再判断角度阈值有没有调整空间。

> 为什么会可能一根89度一根-89,它们的正负号是怎么量的

**以图像里「向右」为 `0°`，顺时针量是正角，逆时针量是负角。** OpenCV 的图像坐标里，`x` 向右增大，`y` 向下增大，所以向下是 `+90°`，向上是 `-90°`。

想象你从灯条的**上端指向下端**：

- 下端稍微偏右，这个方向比正下方少转一点，可以是 **`89°`**。
- 下端稍微偏左，这个方向比正下方多转一点，可以是 **`91°`**。

那 `-89°` 从哪来？我们比较的是灯条的**长轴**，把起点和终点互换，还是同一根灯条。`91°` 顺着长轴指向一端，`91° - 180° = -89°` 则指向另一端。为了把角度写在文档约定的 `[-90°, 90°)` 里，就用 `-89°` 表示这根灯条。

所以实际画面里，两根灯条可能只是**从竖直方向分别向左右各歪了 `1°`**。记下来的角度是 `89°` 和 `-89°`，但它们的长轴只差 **`2°`**。你刚写的 `std::remainder` 就是在比较时把这个边界跳变处理掉。

> 长轴是什么，你可不可以作图解释一下

<details><summary>2 previous messages</summary>

> 我用可视化技能画一张灯条示意图，把长轴、短轴和旋转矩形的长边标出来。
>
> <details><summary>Created a file, ran a command</summary>
>
> - Wrote `/workspace/work/lamp-long-axis.html` (+43 -0)
> - Ran `pwd
> sed -n '1,100p' work/lamp-long-axis.html
> python3 - <<'PY'
> from pathlib import Path
> import math
> import xml.etree.ElementTree as ET
> p = Path('work/lamp-long-axis.html')
> svg = ET.fromstring(p.read_text().split('<svg', 1)[1].split('</svg>', 1)[0].join(('<svg', '</svg>')))
> assert svg.tag == 'svg'
> c, s = math.cos(math.radians(25)), math.sin(math.radians(25))
> for x, y, ex, ey in [(0,-89,58.4,31.3),(36,0,128.6,96.8),(21,47,134.9,145.7)]:
>     assert math.hypot(96+c*x+s*y-ex,112-s*x+c*y-ey)<0.15
> print('SVG and callout positions checked')
> PY`
>
> </details>
> </details>

**长轴就是沿着灯条最细长的方向、穿过灯条中心的那条直线。** 用 `cv::minAreaRect` 套出旋转矩形后，看矩形的哪条边更长，长轴就和那条边平行。

沿着长轴从任一端去量，角度会相差 `180°`，但表示的还是图里同一条实线。这就是你的配对代码按 `180°` 来比较两根灯条方向的原因。

> 现在只有少数几帧会框住不同装甲板相邻两帧，那现在还能怎么优化，x或者y最大最小值能改一下吗，另外题目要求大/小装甲板都要识别并能区分，我们的代码做到了吗

**`x` 和 `y` 的阈值可以改，先看错框和正常框的数值能不能分开。大小装甲板目前还没有区分。** 你现在的程序会按同一组条件给通过配对的灯条画黄框，框里还没有 `SMALL` 或 `LARGE` 的判断。

## 先看错框该调哪个值

你代码里的 `x_gap_ratio` 和 `y_offset_ratio` 都是**两根灯条中心的距离，除以这两根灯条的平均长度**。所以 YAML 里的 `0.50` 表示半根灯条的长度，单位和画面分辨率无关。

| 暂停后看到的现象                     | 可以试的方向                                                 |
| ------------------------------------ | ------------------------------------------------------------ |
| 错配的两根灯条比正常配对**靠得更近** | 提高 `min_x_gap_ratio`。                                     |
| 错配的两根灯条比正常配对**离得更远** | 降低 `max_x_gap_ratio`。                                     |
| 错配的两根灯条明显**一高一低**       | 降低 `max_y_offset_ratio`。`y` 只设上限，因为上下完全对齐时偏移就是 `0`。 |

比如，**假设**几帧正常配对的 `y` 都在 `0.25` 以下，而错配在 `0.40` 附近，就可以把当前的 `0.50` 试着降到 `0.35`，再回放这几帧检查。**如果正常框和错框的数值差不多，就先推进大小区分。** 继续收紧同一个条件，容易把正常框也筛掉。

### 把 `x`、`y` 画到黄框上

你现在已经在配对循环里算出了这两个值。只需要把它们跟候选一起存下来。把原来的 `candidate_pairs` 声明替换成：

```cpp
struct CandidatePair {
  std::size_t first;
  std::size_t second;
  double x_gap_ratio;
  double y_offset_ratio;
};

std::vector<CandidatePair> candidate_pairs;
```

把 `candidate_pairs.emplace_back(i, j);` 换成：

```cpp
candidate_pairs.push_back({i, j, x_gap_ratio, y_offset_ratio});
```

最后，在 `cv::rectangle(...)` **下面**加一行标签。`cv::putText` 是 OpenCV 在图像上写字的函数：

```cpp
cv::putText(debug_image,
            cv::format("x=%.2f y=%.2f", pair.x_gap_ratio, pair.y_offset_ratio),
            cv::Point(std::max(0, pair_box.x), std::max(16, pair_box.y - 4)),
            cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(0, 255, 255), 1);
```

## 大小装甲板怎么区分

**配对合格和大小分类是两个判断。** 现在的 `min_x_gap_ratio`、`max_x_gap_ratio` 只判断两根灯条的间距是否合理。通过之后，还要进一步判断这对灯条更符合小板还是大板的间距。

可以直接用刚画出来的 `x` 做第一版。**找几帧已知是大板和小板、都比较正对相机的画面，分别记下 `x` 的范围。** 如果两组有明显空档，就把分界值放进 YAML，再给黄框标 `SMALL` 或 `LARGE`。先用正对画面，是因为侧转时横向间距在图像上会缩短，大板的 `x` 也可能变小。

**这轮最值得做的是先画出 `x`、`y`。** 同一份调试图既能帮你判断剩下的错框值不值得调，也能给大小分类提供实际读数。

> 错框更长一点但不是特别明显，但很明显宽一些

**按你的描述，优先检查 `max_x_gap_ratio`（横向间距上限）。** 错框明显更宽，说明两根灯条可能离得太远。真正决定能不能筛掉它的是黄框旁边的 `x`，也就是**两根灯条的横向中心距除以平均灯条长度**。框的宽度肉眼更大时，`x` 也值得对照确认。

暂停几帧，分别记下**正常小板、正常大板和错框**的 `x`。重点比较**正常框里最大的 `x`**和**错框里最小的 `x`**。

- **如果两组之间有空档**，就把 `max_x_gap_ratio` 放在中间。例如，假设正常框最大是 `4.8`，错框最小是 `5.5`，可以先试 `5.2`。改完 YAML 重启 launch，回放这几帧，确认错框消失、正常大板还能出框。
- **如果错框和正常大板的 `x` 有重叠**，就先推进大小分类。只凭间距上限筛这种错框，容易把正常大板一起筛掉。

所以这轮先量 `x`。**尤其要拿错框和正常大板比**，因为大板本身就比小板宽。

> 然后大装甲板是官方给的1号，小的是2号，前面补充一点，小装甲板的捕捉很完美，不会错框，前面调试说的问题都是大装甲板的

明白。按你这批考核素材，**1 号是大板，2 号是小板，错框集中在 1 号转动时**。这样范围就缩小了。先用 1 号判断间距上限能不能调，2 号留作对照，确认调完后原来识别得好的小板还能正常出框。

用黄框旁的 `x` 读数做两次比较：

| 要决定什么                       | 比较哪些画面                                                 |
| -------------------------------- | ------------------------------------------------------------ |
| **要不要降低 `max_x_gap_ratio`** | 比较 **1 号正常大板的最大 `x`** 和 **1 号错框的最小 `x`**。如果错框的最小值仍明显更大，就在两者之间选上限。这样能筛掉过宽的错框，同时保住正常大板。 |
| **大小分界设在哪里**             | 各挑几帧**比较正对相机**的正确画面，看 **2 号小板的最大 `x`** 和 **1 号大板的最小 `x`** 之间有没有空档。有空档就能选一个试用分界，给黄框标 `SMALL` 或 `LARGE`。 |

现在先暂停记三组值就够了：**1 号正确框、1 号错框、2 号正确框**。如果 1 号正确框和错框的 `x` 重叠，就先做大小分类，把转动错框留作后续测试样本。

> 那区分大小装甲板需不需要尺寸，你看看官方网站有没有这两个装甲板尺寸，然后分析一下怎么设计合理

<details><summary>7 previous messages</summary>

> 我会核对 RoboMaster 官方图纸里的大小装甲尺寸，再分清哪些尺寸对应你画面里的灯条，哪些能用来设计分类规则。
>
> <details><summary>Explored a search, a list, ran a command, called 4 tools</summary>
>
> MCP tool call
>
> codex_apps.search_service.web_run
>
> ```json
> {
> "response_length": "long",
> "system2_search_query": [
>  {
>    "q": "site:robomaster.com RoboMaster 2026 机器人制作规范手册 V2.0 大装甲模块 小装甲模块 235 125 图纸 附录"
>  },
>  {
>    "q": "RoboMaster 官方 AM02 AM12 大装甲模块 小装甲模块 235 127 120 125 尺寸 图纸 灯条"
>  },
>  {
>    "q": "site:robomaster.com 装甲模块 AM12 AM02 尺寸 图 140 236 125 灯条 中心距"
>  }
> ]
> }
> ```
>
> ```text
> {"content":[{"type":"text","text":"Armor Modules AM02&AM12 (https://www.robomaster.com/zh-CN/products/components/detail/1424)\n【turn2search0】 [wordlim: 200] Crawled: 6 days ago; The Armor Module of the RoboMaster Referee System belongs to the damage detection part of the Referee System, which can be installed on the exteriorof your robot for detecting collisions and projectile attacks.. ... Dimensions: 140 x 125 mm(AM02） 235 x 127 mm（AM12）\n\n裁判系统>2019硬件\n\n### Armor Modules AM02&AM12\n\n预售\n\n购买\n\nThis product can not be purchased online,to get more information about offline purchase process,please refer to material purchase document.\n\n#### 产品描述\n\nThe Armor Module of the RoboMaster Referee System belongs to the damage detection part of the Referee System, which can be installed on the exteriorof your robot for detecting collisions and projectile attacks..\n\n#### 产品技术参数\n\nMaximum Detection Frequency: 20 Hz\nMinimum Test Pressure: 19 N\nMaximum Bearing Pressure: 490 N\nPower Supply: 12 V\nDimensions: 140 x 125 mm(AM02） 235 x 127 mm（AM12）\nWeight: Approx. 359 g（AM02） Approx. 546 g（AM12）\n\n#### 相关下载\n\n  * #### RoboMaster Referee System Armor Modules AM02.STEP\n\n更新于: 2019-02-25\n\n下载\n  * #### RoboMaster Referee System Armor Modules AM12.STEP\n\n更新于: 2019-02-25\n\n下载\n  * #### Armor Modules EN&CHS.pdf\n\n更新于: 2019-02-25\n\n下载\n--------------------------------------------------------------------------------\nRoboMaster 装甲模块 AM12 2020 (https://www.robomaster.com/zh-CN/products/components/detail/2599)\n【turn2search1】 [wordlim: 200] Crawled: 2 months ago; 尺寸:235 x 127 mm ...   * #### RoboMaster 装甲模块 AM02&AM12 2020 使用说明书\n\n裁判系统>2020硬件\n\n### RoboMaster 装甲模块 AM12 2020\n\nRMB 852\n\n购买\n\n此产品暂不支持线上购买，请查阅物资购买资料了解线下购买流程。\n\n#### 产品描述\n\nRoboMaster装甲模块属于机器人裁判系统的伤害感知部分，可安装于机器人周围外侧，用于检测机器人被弹丸攻击及碰撞的情况。\n\n#### 产品技术参数\n\n产品型号:AM12\n最大检测频率:20 Hz\n最小检测压力:19 N\n最大承受压力:490 N\n供电:12 V\n尺寸:235 x 127 mm\n重量:约549 g\n\n#### 相关下载\n\n  * #### RoboMaster 装甲模块 AM02&AM12 2020 使用说明书\n\n更新于: 2025-02-25\n\n下载\n  * #### RoboMaster 装甲模块 AM12 2020.STEP\n\n更新于: 2025-02-25\n\n下载\n  * #### RM2020 裁判系统用户手册V1.4\n\n更新于: 2025-02-25\n\n下载\n--------------------------------------------------------------------------------\nArmor Modules AM02&AM12 (https://www.robomaster.com/en-US/products/components/detail/1424)\n【turn2search2】 [wordlim: 200] Crawled: 2 months ago; Dimensions: 140 x 125 mm(AM02） 235 x 127 mm（AM12）\n\nReferee System>2019 Season Hardware\n\n### Armor Modules AM02&AM12\n\nPre-sale\n\nBuy\n\nThis product can not be purchased online,to get more information about offline purchase process,please refer to material purchase document.\n\n#### Product description\n\nThe Armor Module of the RoboMaster Referee System belongs to the damage detection part of the Referee System, which can be installed on the exteriorof your robot for detecting collisions and projectile attacks..\n\n#### Product Specifications\n\nMaximum Detection Frequency: 20 Hz\nMinimum Test Pressure: 19 N\nMaximum Bearing Pressure: 490 N\nPower Supply: 12 V\nDimensions: 140 x 125 mm(AM02） 235 x 127 mm（AM12）\nWeight: Approx. 359 g（AM02） Approx. 546 g（AM12）\n\n#### Related download\n\n  * #### RoboMaster Referee System Armor Modules AM02.STEP\n\nUpdated on: 2019-02-25\n\ndownload\n  * #### RoboMaster Referee System Armor Modules AM12.STEP\n\nUpdated on: 2019-02-25\n\ndownload\n  * #### Armor Modules EN&CHS.pdf\n\nUpdated on: 2019-02-25\n\ndownload\n--------------------------------------------------------------------------------\nRoboMaster 装甲模块 AM12 2019 (https://www.robomaster.com/zh-CN/products/components/detail/1461)\n【turn2search3】 [wordlim: 200] Crawled: 2 months ago; 尺寸:235 x 127 mm ...   * #### RoboMaster 装甲模块 AM02&AM12 2019 使用说明书\n\n裁判系统>2019硬件\n\n### RoboMaster 装甲模块 AM12 2019\n\nRMB 852\n\n购买\n\n此产品暂不支持线上购买，请查阅物资购买资料了解线下购买流程。\n\n#### 产品描述\n\nRoboMaster装甲模块属于机器人裁判系统的伤害感知部分，可安装于机器人周围外侧，用于检测机器人被弹丸攻击及碰撞的情况。\n\n#### 产品技术参数\n\n产品型号:AM12\n最大检测频率:20 Hz\n最小检测压力:19 N\n最大承受压力:490 N\n供电:12 V\n尺寸:235 x 127 mm\n重量:约549 g\n\n#### 相关下载\n\n  * #### RoboMaster 装甲模块 AM02&AM12 2019 使用说明书\n\n更新于: 2019-04-01\n\n下载\n  * #### RoboMaster 装甲模块 AM12 2019.STEP\n\n更新于: 2019-04-01\n\n--------------------------------------------------------------------------------\nRoboMaster 装甲模块 AM02 2020 (https://www.robomaster.com/zh-CN/products/components/detail/2600)\n【turn2search4】 [wordlim: 200] Crawled: 2 months ago; 尺寸:140 x 125 mm ...   * #### RoboMaster 装甲模块 AM02&AM12 2020 使用说明书\n\n裁判系统>2020硬件\n\n### RoboMaster 装甲模块 AM02 2020\n\nRMB 788\n\n购买\n\n此产品暂不支持线上购买，请查阅物资购买资料了解线下购买流程.\n\n#### 产品描述\n\nRoboMaster装甲模块属于机器人裁判系统的伤害感知部分，可安装于机器人周围外侧，用于检测机器人被弹丸攻击及碰撞的情况。\n\n#### 产品技术参数\n\n产品型号:AM02\n最大检测频率:20 Hz\n最小检测压力:19 N\n最大承受压力:490 N\n供电:12 V\n尺寸:140 x 125 mm\n重量:约359 g\n\n#### 相关下载\n\n  * #### RoboMaster 装甲模块 AM02&AM12 2020 使用说明书\n\n更新于: 2025-02-25\n\n下载\n  * #### RoboMaster 装甲模块 AM02 2020.STEP\n\n更新于: 2025-02-25\n\n下载\n  * #### RM2020 裁判系统用户手册V1.4\n\n更新于: 2025-02-25\n\n下载\n--------------------------------------------------------------------------------\n### 警告与异常\n\n<table id=\"e1\">\n<tr>\n<th colspan=\"2\">警告 (https://rm-static.djicdn.com/tem/17348/Armor%20Modules%20EN%26CHS.pdf)\n【turn2search28】 [wordlim: 200] Published: 8.0 years ago; Crawled: last week; <td>装甲模块传感器损坏</td> ... <th>AM02</th>\n<th>AM12</th> ... <td>尺寸</td>\n<td>140 x 125 mm</td>\n<td>235 x 127 mm</td> ... R 和 ROBOMASTER 是大疆创新的商标\n### 警告与异常\n\n<table id=\"e1\">\n<tr>\n<th colspan=\"2\">警告与异常</th>\n</tr>\n<tr>\n<td>红蓝灯交替闪烁</td>\n<td>装甲模块传感器损坏</td>\n</tr>\n<tr>\n<td>紫灯持续闪烁</td>\n<td>装甲上电之后，未能与裁判系统通信成功</td>\n</tr>\n<tr>\n<td>红蓝紫灯交替闪烁</td>\n<td>模块 ID 冲突</td>\n</tr>\n</table>\n\n## 产品参数\n\n<table id=\"e2\">\n<tr>\n<th>产品型号</th>\n<th>AM02</th>\n<th>AM12</th>\n</tr>\n<tr>\n<td>最大检测频率</td>\n<td>20 Hz</td>\n<td>20 Hz</td>\n</tr>\n<tr>\n<td>最小检测压力</td>\n<td>19 N</td>\n<td>19 N</td>\n</tr>\n<tr>\n<td>最大承受压力</td>\n<td>490 N</td>\n<td>490 N</td>\n</tr>\n<tr>\n<td>供电</td>\n<td>12 V</td>\n<td>12 V</td>\n</tr>\n<tr>\n<td>尺寸</td>\n<td>140 x 125 mm</td>\n<td>235 x 127 mm</td>\n</tr>\n<tr>\n<td>重量</td>\n<td>约 359 g</td>\n<td>约 546 g</td>\n</tr>\n</table>\n\nWWW.ROBOMASTER.COM\n\nR 和 ROBOMASTER 是大疆创新的商标\n\nCopyright© 2018 大疆创新 版权所有。\n--------------------------------------------------------------------------------\nRoboMaster 裁判系统装甲模块 (https://www.robomaster.com/zh-CN/products/components/detail/149)\n【turn2search5】 [wordlim: 200] Crawled: 6 days ago; 本产品分为两种规格，AM11装甲模块(大)、AM01装甲模块(小) ，装甲模块属于机器人裁判系统的伤害感知部分，可安装于机器人周围外侧，用于检测机器人被弹丸攻击,及碰撞情况。 ... 额定电压：12V ... 尺寸：140*125mm\n\n裁判系统>2018硬件\n\n### RoboMaster 裁判系统装甲模块\n\n#### 产品描述\n\n本产品分为两种规格，AM11装甲模块(大)、AM01装甲模块(小) ，装甲模块属于机器人裁判系统的伤害感知部分，可安装于机器人周围外侧，用于检测机器人被弹丸攻击,及碰撞情况。\n\n#### 产品技术参数\n\nAM11装甲模块(大)\n最大检测频率：20Hz\n最小检测压力：19N\n最大承受压力：490N\n额定电压：12V\n尺寸：235*127mm\n重量：546g\nAM01装甲模块(小)\n最大检测频率：20Hz\n最小检测压力：19N\n最大承受压力：490N\n额定电压：12V\n尺寸：140*125mm\n重量：359g\n\n#### 相关下载\n\n  * #### RoboMaster裁判系统装甲模块AM01及AM11 使用说明书\n\n更新于: 2019-03-18\n\n下载\n  * #### RoboMaster裁判系统装甲模块AM01-STEP\n\n更新于: 2019-03-18\n\n下载\n  * #### RoboMaster裁判系统装甲模块AM11-STEP\n\n更新于: 2019-03-18\n\n下载\n--------------------------------------------------------------------------------\n# 机器人制作规范手册 (https://bbs-web-static.robomaster.com/a36873dca86c4883b9b067eda72ad43b1767087376172/RoboMaster%202026%20%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E9%AB%98%E6%A0%A1%E7%B3%BB%E5%88%97%E8%B5%9B%E6%9C%BA%E5%99%A8%E4%BA%BA%E5%88%B6%E4%BD%9C%E8%A7%84%E8%8C%83%E6%89%8B%E5%86%8CV1.2.0%EF%BC%8820251230%EF%BC%89.pdf)\n【turn2search29】 [wordlim: 200] Published: 10 months ago; Crawled: 2 weeks ago; # 机器人制作规范手册\n\n**版本：V1.2.0** ... **ROBOMASTER 2026** ... - 左侧中部偏右：两个并排的方形模块正视工程图，展示方形外壳、中央矩形区域及四角固定螺栓。 ... - 图纸中包含若干细小英文技术标注、引线及尺寸辅助线。\n# 机器人制作规范手册\n\n**版本：V1.2.0**\n\n第二十五届全国大学生机器人大赛  \n**ROBOMASTER 2026**\n\n**机甲大师高校系列赛**\n\n# 机器人制作规范手册\n\nRoboMaster 组委会 编制\n\n**2025 年 12 月 发布**\n\n<visual_element id=\"e1\">\n封面技术工程图及机器人结构示意：\n\n- 整体背景：浅灰色工程制图网格，带有细密方格和较粗的主网格线。\n- 右上角：RoboMaster 标志，包含 stylized 字母 R 图形、中文品牌标识及 ROBOMASTER 英文标识。\n- 右侧主体：大型机器人底盘及机械结构工程线稿，展示机器人底盘的俯视和仰视结构，包括：\n  - 中央圆形安装结构及周围固定孔。\n  - 底盘框架、连接板、安装支架和螺栓孔。\n  - 多组弹簧减震机构及悬挂连杆。\n  - 左右两侧的轮组及机械连接结构。\n  - 中央及下部的长条形结构件和电子模块安装区域。\n- 左侧上部：机器人整体外观及结构视图，展示车体外壳、顶部轮组和侧面机械结构。\n- 左侧中下部：三个上下排列的圆形轮组正视工程图，展示轮毂、中心安装孔、周围滚轮及固定结构。\n- 左侧中部偏右：两个并排的方形模块正视工程图，展示方形外壳、中央矩形区域及四角固定螺栓。\n- 右下角边缘：另有部分圆形轮组工程图。\n- 图纸中包含若干细小英文技术标注、引线及尺寸辅助线。\n- 封面主标题采用深灰色粗体，标题中的“制作规范”为亮蓝色；“2026”年份也采用亮蓝色。\n- 左上角蓝色横幅标注版本号“V1.2.0”。\n</visual_element>\n--------------------------------------------------------------------------------\nRoboMaster 社区 (https://bbs.robomaster.com/wiki/20204847/809871?source=7)\n【turn2search6】 [wordlim: 200] Published: 1.2 years ago; Crawled: 2 days ago; V2.0.0  | 2026年6月26日  | RoboMaster 2026 机甲大师高校系列赛机器人制作规范手册V2.0.0（20260626）. pdf 下载量：4154 立即预览 下载文件 ﻿ ... V1.3.0  | 2026年2月9日  | RoboMaster 2026 机甲大师高校系列赛机器人制作规范手册V1.3.0（20260209）. pdf 下载量：3263 立即预览 下载文件 ﻿\n\n--------------------------------------------------------------------------------\nArmor Modules AM12 (https://www.robomaster.com/en-US/products/components/detail/2614)\n【turn2search7】 [wordlim: 200] Crawled: 2 months ago; Dimensions: 140 x 125 mm(AM02） 235\nx 127 mm（AM12） ...   * #### RoboMaster Referee System Armor Modules AM12\n\n--------------------------------------------------------------------------------\nRoboMaster 装甲模块 AM02 2019 (https://www.robomaster.com/zh-CN/products/components/detail/1261)\n【turn2search8】 [wordlim: 200] Crawled: 2 months ago; 尺寸:140 x 125 mm ...   * #### RoboMaster 装甲模块 AM02&AM12 2019 使用说明书\n\n--------------------------------------------------------------------------------\nV1.1\n机甲大师赛\n裁判系统用户手册\nRoboMaster组委会  编制\n2019年03月  更新 (https://rm-static.djicdn.com/tem/19806/RM2019%20%E8%A3%81%E5%88%A4%E7%B3%BB%E7%BB%9F%E7%94%A8%E6%88%B7%E6%89%8B%E5%86%8CV1.1%EF%BC%8820190329%EF%BC%89.pdf)\n【turn2search32】 [wordlim: 200] Published: 7 months ago; 3) 灯条模块（LI01）：显示机器人当前血量和状态的单元。 ... 4) 装甲模块（AM02&AM12）：机器人端的伤害感知系统，分为小装甲模块和大装甲模块。\n\n--------------------------------------------------------------------------------\nArmor Modules AM02 (https://www.robomaster.com/zh-CN/products/components/detail/2615)\n【turn2search9】 [wordlim: 200] Crawled: last month; Power Supply: 12 V\nDimensions: 140 x 125 mm(AM02） Weight: Approx. 359 g（AM02） ...   * #### RoboMaster Referee System Armor Modules AM02.\n\n--------------------------------------------------------------------------------\n1. 物品清单\n\n<table id=\"e1\">\n<tr>\n<td>主控模块 MC02</td>\n< (https://rm-static.djicdn.com/tem/19806/RM2019%E8%A3%81%E5%88%A4%E7%B3%BB%E7%BB%9F%E8%A7%84%E8%8C%83%E6%89%8B%E5%86%8CV1.2.pdf)\n【turn2search33】 [wordlim: 200] Published: 7.6 years ago; Crawled: last year; <td>灯条模块的示意图：细长灯条组件，带支架。 ... <td>装甲模块（小） AM02</td> ... <td>装甲模块（大）的示意图：大尺寸矩形装甲板。 ... <td>场地交互模块卡的示意图：方形卡片，印有 “R” 和 ROBOMASTER 标识。\n\n--------------------------------------------------------------------------------\n规则/资料中心 Rules/Resources Hub-RoboMaster 社区 (https://bbs.robomaster.com/wiki/20204847)\n【turn2search10】 [wordlim: 200] Crawled: 6 days ago; 此站点由RoboMaster组委会建设与维护，集中提供参赛所需的官方资料，旨在帮助队伍高效获取信息。 ... •赛事规则：比赛规则手册、机器人制作规范手册、参赛手册、串口协议\n\n•赛事产品：裁判系统（含机载端模块、赛事引擎）、机器人套件&配件、RM Assistant的产品详情、资料下载、购买&售后政策\n\n--------------------------------------------------------------------------------\n公告 (https://www.robomaster.com/zh-CN/resource/pages/announcement/1577)\n【turn2search11】 [wordlim: 200] Published: 3.7 years ago; Crawled: last month; 大装甲模块AM12(单个)  | 灯条不亮/颜色偏暗  | 更换灯条板  | 19 ... 图传模块（发送端）VT02  | CAN芯片异常，使用主控读不到图传模块版本，图传模块指示灯红灯常亮  | 更换转接板  | 29\n\n--------------------------------------------------------------------------------\nrm-rules-kb/rm_knowledge/26/RoboMaster 2026 机甲大师高校系列赛机器人制作规范手册V2.0.0（20260626）.txt at master · striken-delta/rm-rules-kb · GitHub (https://github.com/striken-delta/rm-rules-kb/blob/master/rm_knowledge/26/RoboMaster%202026%20%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E9%AB%98%E6%A0%A1%E7%B3%BB%E5%88%97%E8%B5%9B%E6%9C%BA%E5%99%A8%E4%BA%BA%E5%88%B6%E4%BD%9C%E8%A7%84%E8%8C%83%E6%89%8B%E5%86%8CV2.0.0%EF%BC%8820260626%EF%BC%89.txt)\n【turn2search12】 [wordlim: 200] Published: 5 months ago; Crawled: 2 weeks ago; 飞镖发射站属于官方场地道具，详情请参阅《RoboMaster 2026 机甲大师超级对抗赛比赛规则手册》中 ... S127 ... 大功率，该局次雷达运算平台端电源的市 ... 灯条模块可安装在装甲模块上，使用M3*10 的螺钉固定在装甲支撑架上。 ... 图 3-12 灯条模块安装示意图 ... 上边缘120°内，左、右边缘145°内发生有条件遮挡，遮挡条件为：在该装甲模块受击打面所在的平 ... 图 3-51 激光检测模块尺寸 ... 附录2 参考图纸 ... 附录图 8 基地小装甲贴纸\n\n--------------------------------------------------------------------------------\nRoboMaster 社区 (https://bbs.robomaster.com/wiki/20204847/809872)\n【turn2search13】 [wordlim: 200] Crawled: 5 days ago; V1.3.0  | 2026年2月9日  | RoboMaster 2026 机甲大师高校系列赛机器人制作规范手册V1.3.0（20260209）. pdf 大小：NaNMB 下载量：3360 立即预览 下载文件 ﻿\n\n--------------------------------------------------------------------------------\n公告 (https://www.robomaster.com/zh-CN/resource/pages/announcement/1809)\n【turn2search14】 [wordlim: 200] Published: 1.9 years ago; Crawled: last month; 小装甲模块 AM02/AM03  | 不含连接线\n大装甲模块 AM12/AM13  | 不含连接线 ... 灯条模块 LI01  | 按借用模块数量配套提供\n\n--------------------------------------------------------------------------------\nRoboMaster 社区 (https://bbs.robomaster.com/wiki/20204847/1969150)\n【turn2search15】 [wordlim: 200] Crawled: 3 days ago; V1.0.0  | 2026年10月15日  | RoboMaster 2027 机甲大师高校系列赛机器人制作规范手册V1.0.0（20261015）. pdf 大小：NaNMB 下载量：766 立即预览 下载文件 ﻿ ... V1.0.0  | October 28, 2026  | RoboMaster 2027 University Series Robot Specification Manual V1.0.0（20261028）. pdf 大小：NaNMB 下载量：26 立即预览 下载文件 ﻿\n\n--------------------------------------------------------------------------------\nRoboMaster 社区 (https://bbs.robomaster.com/wiki/20204847/1969149?source=7)\n【turn2search16】 [wordlim: 200] Crawled: yesterday; V1.0.0  | 2026年10月15日  | RoboMaster 2027 机甲大师高校系列赛机器人制作规范手册V1.0.0（20261015）. pdf 下载量：1675 立即预览 下载文件 ﻿ ... V1.0.0  | October 28, 2026  | RoboMaster 2027 University Series Robot Specification Manual V1.0.0（20261028）. pdf 大小：NaNMB 下载量：43 立即预览 下载文件 ﻿\n\n--------------------------------------------------------------------------------\n公告 (https://www.robomaster.com/zh-CN/resource/pages/announcement/1768)\n【turn2search17】 [wordlim: 200] Published: 2.1 years ago; Crawled: today; RoboMaster 2025机甲大师高校系列赛（以下简称“RM2025”）包含超级对抗赛、高校联盟赛，涉及的主要参赛规范文件为《比赛规则手册》《参赛手册》《机器人制作规范手册》等。 ... 1.2.0  | RoboMaster 2025机甲大师高校系列赛机器人制作规范手册V1.2.0  |\n\n--------------------------------------------------------------------------------\nRoboMaster 下载 (https://www.robomaster.com/zh-CN/resource/download/competition)\n【turn2search18】 [wordlim: 200] Crawled: today; RoboMaster 2023 机甲大师高校联盟赛参赛手册 V1.0 （20221026）2022-12-02下载RoboMaster 2023 机甲大师高校联盟赛比赛规则手册 V1.0（20221026）2022-12-02下载RoboMaster 2022 机甲大师高校系列赛规则预告 V1.1 （20220518）2022-12-02下载RoboMaster 2022 机甲大师超级对抗赛比赛规则手册 V1.3 （20220518）2022-12-02下载RoboMaster 2022 机甲大师超级对抗赛比赛规则手册 V2.0 （20220714）2022-12-02下载RoboMaster 2022 机甲大师超级对抗赛比赛规则修订说明 V1.0 （20220607）2022-12-02下载RoboMaster 2022 机甲大师超级对抗赛比赛规则修订说明 V1.1 （20220614）2022-12-02下载RoboMaster 2022 机甲大师超级对抗赛及高校单项赛比赛规则修订说明 V1.2 （20220620）2022-12-02下载RoboMaster 2022 机甲大师超级对抗赛及高校单项赛比赛规则修订说明 V2.0（20220812）2022-12-02下载RoboMaster 机甲大师赛物资销售合同（20221105）2022-12-02下载RoboMaster 2023 机甲大师高校系列赛机器人制作规范手册 V1.0（20221026）2022-12-02下载RoboMaster 2023 机甲大师超级对抗赛比赛规则手册V1.0 （20221026）2022-12-02下载无人飞行器智能感知技术竞赛线上仿真赛最终成绩（极速穿圈）2022-12-02下载无人飞行器智能感知技术竞赛线上仿真赛最终成绩（自主飞行）2022-12-02下载2022无人飞行器智能感知技术竞赛 线下赛参赛手册V1.0（20221116）2022-12-02下载RoboMaster裁判端使用说明2022-12-02下载RoboMaster 2022 赛事引擎裁判系统使用手册（联盟赛版）V1.0 2022-12-02下载RoboMaster 2022 高校联盟赛选手端界面说明（3V3）V1.0 2022-12-02下载RoboMaster 机甲大师超级对抗赛选手端界面说明（20220720）2022-12-02下载RoboMaster 2022 高校联盟赛选手端界面说明（1V1）V1.0 2022-12-02下载\n\n--------------------------------------------------------------------------------\n公告 (https://www.robomaster.com/zh-CN/resource/pages/announcement/1107)\n【turn2search19】 [wordlim: 200] Published: 6.2 years ago; Crawled: last month; 裁判系统借用套件编号  | 项目  | 主控模块MC02  | 小装甲模块AM02  | 大装甲模块AM12  | A型装甲支撑架AH02  | B型装甲支撑架AH12  | 17mm测速模块SM01  | 42mm测速模块SM11  | 图传模块发射端VT02  | 图传模块接收端VT12  | 场地交互模块FI02  | 电源管理模块PM02  | 灯条模块LI01  | RFID卡  | 包含小配件 ... 每个主控模块MC02、每个灯条模块LI01、每个17mm测速模块SM01、每个42mm测速模块SM11、每个图传模块发射端VT02中，均附带航空对接线*1。 ... 丢失  | 无  | 236.5\n\n--------------------------------------------------------------------------------\n公告 (https://www.robomaster.com/zh-CN/resource/pages/announcement/1370?djifrom=rmut1)\n【turn2search20】 [wordlim: 200] Published: 5.1 years ago; Crawled: last month; 高校系列赛通用  | 机器人制作规范手册  | 1.0  | RoboMaster 2022机甲大师高校系列赛机器人制作规范手册V1.0  |\n\n--------------------------------------------------------------------------------\n公告 (https://www.robomaster.com/zh-CN/resource/pages/announcement/1908)\n【turn2search21】 [wordlim: 200] Published: 8 months ago; Crawled: today; 1、在RoboMaster 2026 机甲大师高校联盟赛重庆站3V3对抗赛第20场的比赛过程中，赛事裁判系统监控到火箭军工程大学上场的3号步兵机器人出现超级电容模块能量释放异常的情况，赛后裁判长按照规则手册要求发起暂停成绩确认流程进行核实，确认步兵机器人存在电容模组标称容量不符合《RoboMaster 2026机甲大师高校系列赛机器人制作规范手册》S6条例的要求，根据《RoboMaster 2026机甲大师高校联盟赛比赛规则手册》R32条例给予违规方当场判负处罚，现给予公示。 ... 2、在RoboMaster 2026 机甲大师高校联盟赛重庆站3V3对抗赛第43场的比赛过程中，蓝方联勤保障部队工程大学3号步兵装有红色激光瞄准器且处于开启状态，不符合《RoboMaster 2026机甲大师高校系列赛机器人制作规范手册》“2.1.3光学手段”章节要求。\n\n--------------------------------------------------------------------------------\n公告 (https://www.robomaster.com/zh-CN/resource/pages/announcement/1653)\n【turn2search22】 [wordlim: 200] Published: 3.1 years ago; Crawled: today; 2.0  | RoboMaster 2024机甲大师高校系列赛机器人制作规范手册V2.0  | 最新  | 20240704\n\n--------------------------------------------------------------------------------\nRoboMaster 机甲大师超级对抗赛介绍 (https://www.robomaster.com/zh-CN/robo/rm?djifrom=pr)\n【turn2search23】 [wordlim: 200] Crawled: last week; 1、赛事规则：比赛规则手册、机器人制作规范手册、参赛手册、串口协议\n2、赛事产品介绍：裁判系统（含机载端模块、赛事引擎）、机器人套件&配件等 ... 只要你热爱机器人，希望在RoboMaster机甲大师赛场展露你的才华与智慧，均可报名加入！ ... 条件②：成功通过在 RMUL 2026 的 3V3 对抗赛小组赛中成 功晋级的队伍；非甲级队伍条件可放宽至主奖项获得二等奖\n\n--------------------------------------------------------------------------------\nRoboMaster 高校联盟赛 (https://www.robomaster.com/zh-CN/robo/college-league?type=college-league-process)\n【turn2search24】 [wordlim: 200] Crawled: 2 months ago; 步兵对抗赛中，双方步兵机器人在战场中进行1V1对抗，射击对方装甲模块，比赛结束时，步兵机器人剩余血量高的队伍获胜。 ... 物资折扣支持：成功报名参赛的队伍可通过教育折扣价购买比赛所需物资，详见：《RoboMaster 2026机甲大师高校系列赛物资购买说明》； ... *甲级队伍与非甲级队伍的具体审核规范见《RoboMaster 2026机甲大师高校联盟赛参赛手册》 ... A4：视资金实际丰俭情况进行实验室设备采购，制作每个机器人的投入约为1-2万，并需要额外根据队伍到比赛地区的距离做差旅预算。\n\n--------------------------------------------------------------------------------\n公告 (https://www.robomaster.com/zh-CN/resource/pages/announcement/1423)\n【turn2search25】 [wordlim: 200] Published: 4.8 years ago; Crawled: last month; 提前借用  | 图传模块（接收端）VT12  | 1  | 1  | 0  | 1  | 1  | 1  | 0  | 0  | 0 ... 小装甲模块AM02(单个)  | 灯条不亮/颜色偏暗  | 更换灯条板  | 19\n\n--------------------------------------------------------------------------------\n公告 (https://www.robomaster.com/zh-CN/resource/pages/announcement/1894)\n【turn2search26】 [wordlim: 200] Published: 11 months ago; Crawled: today; 小装甲模块AM02/03(单个)  | 灯罩损坏  | 更换灯罩  | 37 ... 大装甲模块AM12/13(单个)  | 灯罩损坏  | 更换灯罩  | 37 ... 相机图传模块（发送端）VT03  | 全损  | 1449\n\n--------------------------------------------------------------------------------\n公告 (https://www.robomaster.com/zh-CN/resource/pages/announcement/988)\n【turn2search27】 [wordlim: 200] Published: 8.0 years ago; Crawled: 2 months ago; 12  | TB47D电池  | 1  | ... 20  | RoboMaster 裁判系统装甲模块AM02  | 4  | ... 23  | RoboMaster 裁判系统灯条模块LI01  | 1  |\n"}],"isError":false,"_meta":{"raw_messages":[{"id":"2b412532-733a-495f-858c-2d91bc14e298","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://www.robomaster.com/zh-CN/products/components/detail/1424","domain":"www.robomaster.com","title":"Armor Modules AM02&AM12","text":"【turn2search0】 [wordlim: 200] Crawled: 6 days ago; The Armor Module of the RoboMaster Referee System belongs to the damage detection part of the Referee System, which can be installed on the exteriorof your robot for detecting collisions and projectile attacks.. ... Dimensions: 140 x 125 mm(AM02） 235 x 127 mm（AM12）\n\n裁判系统>2019硬件\n\n### Armor Modules AM02&AM12\n\n预售\n\n购买\n\nThis product can not be purchased online,to get more information about offline purchase process,please refer to material purchase document.\n\n#### 产品描述\n\nThe Armor Module of the RoboMaster Referee System belongs to the damage detection part of the Referee System, which can be installed on the exteriorof your robot for detecting collisions and projectile attacks..\n\n#### 产品技术参数\n\nMaximum Detection Frequency: 20 Hz\nMinimum Test Pressure: 19 N\nMaximum Bearing Pressure: 490 N\nPower Supply: 12 V\nDimensions: 140 x 125 mm(AM02） 235 x 127 mm（AM12）\nWeight: Approx. 359 g（AM02） Approx. 546 g（AM12）\n\n#### 相关下载\n\n  * #### RoboMaster Referee System Armor Modules AM02.STEP\n\n更新于: 2019-02-25\n\n下载\n  * #### RoboMaster Referee System Armor Modules AM12.STEP\n\n更新于: 2019-02-25\n\n下载\n  * #### Armor Modules EN&CHS.pdf\n\n更新于: 2019-02-25\n\n下载","snippet":"The Armor Module of the RoboMaster Referee System belongs to the damage detection part of the Referee System, which can be installed on the exteriorof your robot for detecting collisions and projectile attacks.. ... Dimensions: 140 x 125 mm(AM02） 235 x 127 mm（AM12）","pub_date":null,"crawl_date":null,"pub_timestamp":null,"crawl_timestamp":1795013003.0,"ref_id":"turn2search0"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"__internal":{"sonic_browser_tool":{"turn_index":1,"successful_turn_index":1,"execution_mode":"stateless","content":{"turn2search0":{"url":"https://www.robomaster.com/zh-CN/products/components/detail/1424","result_type":"web","title":"Armor Modules AM02&AM12","ref_type":"search","content_type":null,"anchor":"The Armor Module of the RoboMaster Referee System belongs to the damage detection part of the Referee System, which can be installed on the exteriorof your robot for detecting collisions and projectile attacks.. ... Dimensions: 140 x 125 mm(AM02） 235 x 127 mm（AM12）","anchor_type":"optional","lineno":null,"pageno":null,"height":null,"offset":null},"turn2search1":{"url":"https://www.robomaster.com/zh-CN/products/components/detail/2599","result_type":"web","title":"RoboMaster 装甲模块 AM12 2020","ref_type":"search","content_type":null,"anchor":"尺寸:235 x 127 mm ...   * #### RoboMaster 装甲模块 AM02&AM12 2020 使用说明书","anchor_type":"optional","lineno":null,"pageno":null,"height":null,"offset":null},"turn2search2":{"url":"https://www.robomaster.com/en-US/products/components/detail/1424","result_type":"web","title":"Armor Modules AM02&AM12","ref_type":"search","content_type":null,"anchor":"Dimensions: 140 x 125 mm(AM02） 235 x 127 mm（AM12）","anchor_type":"optional","lineno":null,"pageno":null,"height":null,"offset":null},"turn2search3":{"url":"https://www.robomaster.com/zh-CN/products/components/detail/1461","result_type":"web","title":"RoboMaster 装甲模块 AM12 2019","ref_type":"search","content_type":null,"anchor":"尺寸:235 x 127 mm ...   * #### RoboMaster 装甲模块 AM02&AM12 2019 使用说明书","anchor_type":"optional","lineno":null,"pageno":null,"height":null,"offset":null},"turn2search4":{"url":"https://www.robomaster.com/zh-CN/products/components/detail/2600","result_type":"web","title":"RoboMaster 装甲模块 AM02 2020","ref_type":"search","content_type":null,"anchor":"尺寸:140 x 125 mm ...  …49288 chars truncated…wl_timestamp":1790757829.0,"ref_id":"turn2search14"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn2search14","minimal_str":"公告 (https://www.robomaster.com/zh-CN/resource/pages/announcement/1809)\n【turn2search14】 [wordlim: 200] Published: 1.9 years ago; Crawled: last month; ","fetch_request":"{\"q\":\"RoboMaster 官方 AM02 AM12 大装甲模块 小装甲模块 235 127 120 125 尺寸 图纸 灯条\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":110,"upsert_skip_copy":true,"result_type":"web","__internal":{"cot_search_result_score":6.998075246810913,"cot_search_result_score_cutoff":6.998494029045105}},"recipient":"all","channel":"analysis"},{"id":"b7009ff1-1318-4849-b7fa-9d1615698911","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://bbs.robomaster.com/wiki/20204847/1969150","domain":"bbs.robomaster.com","title":"RoboMaster 社区","text":"【turn2search15】 [wordlim: 200] Crawled: 3 days ago; V1.0.0  | 2026年10月15日  | RoboMaster 2027 机甲大师高校系列赛机器人制作规范手册V1.0.0（20261015）. pdf 大小：NaNMB 下载量：766 立即预览 下载文件 ﻿ ... V1.0.0  | October 28, 2026  | RoboMaster 2027 University Series Robot Specification Manual V1.0.0（20261028）. pdf 大小：NaNMB 下载量：26 立即预览 下载文件 ﻿\n","snippet":"V1.0.0  | 2026年10月15日  | RoboMaster 2027 机甲大师高校系列赛机器人制作规范手册V1.0.0（20261015）. pdf 大小：NaNMB 下载量：766 立即预览 下载文件 ﻿ ... V1.0.0  | October 28, 2026  | RoboMaster 2027 University Series Robot Specification Manual V1.0.0（20261028）. pdf 大小：NaNMB 下载量：26 立即预览 下载文件 ﻿","pub_date":null,"crawl_date":null,"pub_timestamp":null,"crawl_timestamp":1795213000.0,"ref_id":"turn2search15"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn2search15","minimal_str":"RoboMaster 社区 (https://bbs.robomaster.com/wiki/20204847/1969150)\n【turn2search15】 [wordlim: 200] Crawled: 3 days ago; ","fetch_request":"{\"q\":\"site:robomaster.com RoboMaster 2026 机器人制作规范手册 V2.0 大装甲模块 小装甲模块 235 125 图纸 附录\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":179,"upsert_skip_copy":true,"result_type":"web","__internal":{"cot_search_result_score":6.995547890663147,"cot_search_result_score_cutoff":6.998494029045105}},"recipient":"all","channel":"analysis"},{"id":"d7be390a-d771-45bf-8d67-43e632aeac3d","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://bbs.robomaster.com/wiki/20204847/1969149?source=7","domain":"bbs.robomaster.com","title":"RoboMaster 社区","text":"【turn2search16】 [wordlim: 200] Crawled: yesterday; V1.0.0  | 2026年10月15日  | RoboMaster 2027 机甲大师高校系列赛机器人制作规范手册V1.0.0（20261015）. pdf 下载量：1675 立即预览 下载文件 ﻿ ... V1.0.0  | October 28, 2026  | RoboMaster 2027 University Series Robot Specification Manual V1.0.0（20261028）. pdf 大小：NaNMB 下载量：43 立即预览 下载文件 ﻿\n","snippet":"V1.0.0  | 2026年10月15日  | RoboMaster 2027 机甲大师高校系列赛机器人制作规范手册V1.0.0（20261015）. pdf 下载量：1675 立即预览 下载文件 ﻿ ... V1.0.0  | October 28, 2026  | RoboMaster 2027 University Series Robot Specification Manual V1.0.0（20261028）. pdf 大小：NaNMB 下载量：43 立即预览 下载文件 ﻿","pub_date":null,"crawl_date":null,"pub_timestamp":null,"crawl_timestamp":1795388060.0,"ref_id":"turn2search16"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn2search16","minimal_str":"RoboMaster 社区 (https://bbs.robomaster.com/wiki/20204847/1969149?source=7)\n【turn2search16】 [wordlim: 200] Crawled: yesterday; ","fetch_request":"{\"q\":\"site:robomaster.com RoboMaster 2026 机器人制作规范手册 V2.0 大装甲模块 小装甲模块 235 125 图纸 附录\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":175,"upsert_skip_copy":true,"result_type":"web","__internal":{"cot_search_result_score":6.993057012557983,"cot_search_result_score_cutoff":6.998494029045105}},"recipient":"all","channel":"analysis"},{"id":"9c57526c-d7b0-49f4-b0ff-fa5f1fe345b3","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://www.robomaster.com/zh-CN/resource/pages/announcement/1768","domain":"www.robomaster.com","title":"公告","text":"【turn2search17】 [wordlim: 200] Published: 2.1 years ago; Crawled: today; RoboMaster 2025机甲大师高校系列赛（以下简称“RM2025”）包含超级对抗赛、高校联盟赛，涉及的主要参赛规范文件为《比赛规则手册》《参赛手册》《机器人制作规范手册》等。 ... 1.2.0  | RoboMaster 2025机甲大师高校系列赛机器人制作规范手册V1.2.0  |\n","snippet":"RoboMaster 2025机甲大师高校系列赛（以下简称“RM2025”）包含超级对抗赛、高校联盟赛，涉及的主要参赛规范文件为《比赛规则手册》《参赛手册》《机器人制作规范手册》等。 ... 1.2.0  | RoboMaster 2025机甲大师高校系列赛机器人制作规范手册V1.2.0  |","pub_date":null,"crawl_date":null,"pub_timestamp":1729468800.0,"crawl_timestamp":1795498218.0,"ref_id":"turn2search17"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn2search17","minimal_str":"公告 (https://www.robomaster.com/zh-CN/resource/pages/announcement/1768)\n【turn2search17】 [wordlim: 200] Published: 2.1 years ago; Crawled: today; ","fetch_request":"{\"q\":\"site:robomaster.com RoboMaster 2026 机器人制作规范手册 V2.0 大装甲模块 小装甲模块 235 125 图纸 附录\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":147,"upsert_skip_copy":true,"result_type":"web","__internal":{"cot_search_result_score":6.991404056549072,"cot_search_result_score_cutoff":6.998494029045105}},"recipient":"all","channel":"analysis"},{"id":"3c584dae-18cb-4e19-8c8c-023e61d4cae1","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://www.robomaster.com/zh-CN/resource/download/competition","domain":"www.robomaster.com","title":"RoboMaster 下载","text":"【turn2search18】 [wordlim: 200] Crawled: today; RoboMaster 2023 机甲大师高校联盟赛参赛手册 V1.0 （20221026）2022-12-02下载RoboMaster 2023 机甲大师高校联盟赛比赛规则手册 V1.0（20221026）2022-12-02下载RoboMaster 2022 机甲大师高校系列赛规则预告 V1.1 （20220518）2022-12-02下载RoboMaster 2022 机甲大师超级对抗赛比赛规则手册 V1.3 （20220518）2022-12-02下载RoboMaster 2022 机甲大师超级对抗赛比赛规则手册 V2.0 （20220714）2022-12-02下载RoboMaster 2022 机甲大师超级对抗赛比赛规则修订说明 V1.0 （20220607）2022-12-02下载RoboMaster 2022 机甲大师超级对抗赛比赛规则修订说明 V1.1 （20220614）2022-12-02下载RoboMaster 2022 机甲大师超级对抗赛及高校单项赛比赛规则修订说明 V1.2 （20220620）2022-12-02下载RoboMaster 2022 机甲大师超级对抗赛及高校单项赛比赛规则修订说明 V2.0（20220812）2022-12-02下载RoboMaster 机甲大师赛物资销售合同（20221105）2022-12-02下载RoboMaster 2023 机甲大师高校系列赛机器人制作规范手册 V1.0（20221026）2022-12-02下载RoboMaster 2023 机甲大师超级对抗赛比赛规则手册V1.0 （20221026）2022-12-02下载无人飞行器智能感知技术竞赛线上仿真赛最终成绩（极速穿圈）2022-12-02下载无人飞行器智能感知技术竞赛线上仿真赛最终成绩（自主飞行）2022-12-02下载2022无人飞行器智能感知技术竞赛 线下赛参赛手册V1.0（20221116）2022-12-02下载RoboMaster裁判端使用说明2022-12-02下载RoboMaster 2022 赛事引擎裁判系统使用手册（联盟赛版）V1.0 2022-12-02下载RoboMaster 2022 高校联盟赛选手端界面说明（3V3）V1.0 2022-12-02下载RoboMaster 机甲大师超级对抗赛选手端界面说明（20220720）2022-12-02下载RoboMaster 2022 高校联盟赛选手端界面说明（1V1）V1.0 2022-12-02下载\n","snippet":"RoboMaster 2023 机甲大师高校联盟赛参赛手册 V1.0 （20221026）2022-12-02下载RoboMaster 2023 机甲大师高校联盟赛比赛规则手册 V1.0（20221026）2022-12-02下载RoboMaster 2022 机甲大师高校系列赛规则预告 V1.1 （20220518）2022-12-02下载RoboMaster 2022 机甲大师超级对抗赛比赛规则手册 V1.3 （20220518）2022-12-02下载RoboMaster 2022 机甲大师超级对抗赛比赛规则手册 V2.0 （20220714）2022-12-02下载RoboMaster 2022 机甲大师超级对抗赛比赛规则修订说明 V1.0 （20220607）2022-12-02下载RoboMaster 2022 机甲大师超级对抗赛比赛规则修订说明 V1.1 （20220614）2022-12-02下载RoboMaster 2022 机甲大师超级对抗赛及高校单项赛比赛规则修订说明 V1.2 （20220620）2022-12-02下载RoboMaster 2022 机甲大师超级对抗赛及高校单项赛比赛规则修订说明 V2.0（20220812）2022-12-02下载RoboMaster 机甲大师赛物资销售合同（20221105）2022-12-02下载RoboMaster 2023 机甲大师高校系列赛机器人制作规范手册 V1.0（20221026）2022-12-02下载RoboMaster 2023 机甲大师超级对抗赛比赛规则手册V1.0 （20221026）2022-12-02下载无人飞行器智能感知技术竞赛线上仿真赛最终成绩（极速穿圈）2022-12-02下载无人飞行器智能感知技术竞赛线上仿真赛最终成绩（自主飞行）2022-12-02下载2022无人飞行器智能感知技术竞赛 线下赛参赛手册V1.0（20221116）2022-12-02下载RoboMaster裁判端使用说明2022-12-02下载RoboMaster 2022 赛事引擎裁判系统使用手册（联盟赛版）V1.0 2022-12-02下载RoboMaster 2022 高校联盟赛选手端界面说明（3V3）V1.0 2022-12-02下载RoboMaster 机甲大师超级对抗赛选手端界面说明（20220720）2022-12-02下载RoboMaster 2022 高校联盟赛选手端界面说明（1V1）V1.0 2022-12-02下载","pub_date":null,"crawl_date":null,"pub_timestamp":null,"crawl_timestamp":1795458363.0,"ref_id":"turn2search18"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn2search18","minimal_str":"RoboMaster 下载 (https://www.robomaster.com/zh-CN/resource/download/competition)\n【turn2search18】 [wordlim: 200] Crawled: today; ","fetch_request":"{\"q\":\"site:robomaster.com RoboMaster 2026 机器人制作规范手册 V2.0 大装甲模块 小装甲模块 235 125 图纸 附录\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":696,"upsert_skip_copy":true,"result_type":"web","__internal":{"cot_search_result_score":6.990686655044556,"cot_search_result_score_cutoff":6.998494029045105}},"recipient":"all","channel":"analysis"},{"id":"ca5e54ba-db49-47d4-b779-37613928ac2a","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://www.robomaster.com/zh-CN/resource/pages/announcement/1107","domain":"www.robomaster.com","title":"公告","text":"【turn2search19】 [wordlim: 200] Published: 6.2 years ago; Crawled: last month; 裁判系统借用套件编号  | 项目  | 主控模块MC02  | 小装甲模块AM02  | 大装甲模块AM12  | A型装甲支撑架AH02  | B型装甲支撑架AH12  | 17mm测速模块SM01  | 42mm测速模块SM11  | 图传模块发射端VT02  | 图传模块接收端VT12  | 场地交互模块FI02  | 电源管理模块PM02  | 灯条模块LI01  | RFID卡  | 包含小配件 ... 每个主控模块MC02、每个灯条模块LI01、每个17mm测速模块SM01、每个42mm测速模块SM11、每个图传模块发射端VT02中，均附带航空对接线*1。 ... 丢失  | 无  | 236.5\n","snippet":"裁判系统借用套件编号  | 项目  | 主控模块MC02  | 小装甲模块AM02  | 大装甲模块AM12  | A型装甲支撑架AH02  | B型装甲支撑架AH12  | 17mm测速模块SM01  | 42mm测速模块SM11  | 图传模块发射端VT02  | 图传模块接收端VT12  | 场地交互模块FI02  | 电源管理模块PM02  | 灯条模块LI01  | RFID卡  | 包含小配件 ... 每个主控模块MC02、每个灯条模块LI01、每个17mm测速模块SM01、每个42mm测速模块SM11、每个图传模块发射端VT02中，均附带航空对接线*1。 ... 丢失  | 无  | 236.5","pub_date":null,"crawl_date":null,"pub_timestamp":1598572800.0,"crawl_timestamp":1792233960.0,"ref_id":"turn2search19"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn2search19","minimal_str":"公告 (https://www.robomaster.com/zh-CN/resource/pages/announcement/1107)\n【turn2search19】 [wordlim: 200] Published: 6.2 years ago; Crawled: last month; ","fetch_request":"{\"q\":\"site:robomaster.com 装甲模块 AM12 AM02 尺寸 图 140 236 125 灯条 中心距\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":264,"upsert_skip_copy":true,"result_type":"web","__internal":{"cot_search_result_score":6.990651965141296,"cot_search_result_score_cutoff":6.998494029045105}},"recipient":"all","channel":"analysis"},{"id":"1d26b856-0c6a-4fb3-b449-568c09102f31","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://www.robomaster.com/zh-CN/resource/pages/announcement/1370?djifrom=rmut1","domain":"www.robomaster.com","title":"公告","text":"【turn2search20】 [wordlim: 200] Published: 5.1 years ago; Crawled: last month; 高校系列赛通用  | 机器人制作规范手册  | 1.0  | RoboMaster 2022机甲大师高校系列赛机器人制作规范手册V1.0  |\n","snippet":"高校系列赛通用  | 机器人制作规范手册  | 1.0  | RoboMaster 2022机甲大师高校系列赛机器人制作规范手册V1.0  |","pub_date":null,"crawl_date":null,"pub_timestamp":1634256000.0,"crawl_timestamp":1792008189.0,"ref_id":"turn2search20"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn2search20","minimal_str":"公告 (https://www.robomaster.com/zh-CN/resource/pages/announcement/1370?djifrom=rmut1)\n【turn2search20】 [wordlim: 200] Published: 5.1 years ago; Crawled: last month; ","fetch_request":"{\"q\":\"site:robomaster.com RoboMaster 2026 机器人制作规范手册 V2.0 大装甲模块 小装甲模块 235 125 图纸 附录\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":111,"upsert_skip_copy":true,"result_type":"web","__internal":{"cot_search_result_score":6.987842440605164,"cot_search_result_score_cutoff":6.998494029045105}},"recipient":"all","channel":"analysis"},{"id":"c4d4afeb-c8ee-42e0-a44d-3869ef7a477e","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://www.robomaster.com/zh-CN/resource/pages/announcement/1908","domain":"www.robomaster.com","title":"公告","text":"【turn2search21】 [wordlim: 200] Published: 8 months ago; Crawled: today; 1、在RoboMaster 2026 机甲大师高校联盟赛重庆站3V3对抗赛第20场的比赛过程中，赛事裁判系统监控到火箭军工程大学上场的3号步兵机器人出现超级电容模块能量释放异常的情况，赛后裁判长按照规则手册要求发起暂停成绩确认流程进行核实，确认步兵机器人存在电容模组标称容量不符合《RoboMaster 2026机甲大师高校系列赛机器人制作规范手册》S6条例的要求，根据《RoboMaster 2026机甲大师高校联盟赛比赛规则手册》R32条例给予违规方当场判负处罚，现给予公示。 ... 2、在RoboMaster 2026 机甲大师高校联盟赛重庆站3V3对抗赛第43场的比赛过程中，蓝方联勤保障部队工程大学3号步兵装有红色激光瞄准器且处于开启状态，不符合《RoboMaster 2026机甲大师高校系列赛机器人制作规范手册》“2.1.3光学手段”章节要求。\n","snippet":"1、在RoboMaster 2026 机甲大师高校联盟赛重庆站3V3对抗赛第20场的比赛过程中，赛事裁判系统监控到火箭军工程大学上场的3号步兵机器人出现超级电容模块能量释放异常的情况，赛后裁判长按照规则手册要求发起暂停成绩确认流程进行核实，确认步兵机器人存在电容模组标称容量不符合《RoboMaster 2026机甲大师高校系列赛机器人制作规范手册》S6条例的要求，根据《RoboMaster 2026机甲大师高校联盟赛比赛规则手册》R32条例给予违规方当场判负处罚，现给予公示。 ... 2、在RoboMaster 2026 机甲大师高校联盟赛重庆站3V3对抗赛第43场的比赛过程中，蓝方联勤保障部队工程大学3号步兵装有红色激光瞄准器且处于开启状态，不符合《RoboMaster 2026机甲大师高校系列赛机器人制作规范手册》“2.1.3光学手段”章节要求。","pub_date":null,"crawl_date":null,"pub_timestamp":1774051200.0,"crawl_timestamp":1795510033.0,"ref_id":"turn2search21"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn2search21","minimal_str":"公告 (https://www.robomaster.com/zh-CN/resource/pages/announcement/1908)\n【turn2search21】 [wordlim: 200] Published: 8 months ago; Crawled: today; ","fetch_request":"{\"q\":\"site:robomaster.com RoboMaster 2026 机器人制作规范手册 V2.0 大装甲模块 小装甲模块 235 125 图纸 附录\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":311,"upsert_skip_copy":true,"result_type":"web","__internal":{"cot_search_result_score":6.987665772438049,"cot_search_result_score_cutoff":6.998494029045105}},"recipient":"all","channel":"analysis"},{"id":"0f70311a-4331-421a-b512-90e68616a7a9","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://www.robomaster.com/zh-CN/resource/pages/announcement/1653","domain":"www.robomaster.com","title":"公告","text":"【turn2search22】 [wordlim: 200] Published: 3.1 years ago; Crawled: today; 2.0  | RoboMaster 2024机甲大师高校系列赛机器人制作规范手册V2.0  | 最新  | 20240704\n","snippet":"2.0  | RoboMaster 2024机甲大师高校系列赛机器人制作规范手册V2.0  | 最新  | 20240704","pub_date":null,"crawl_date":null,"pub_timestamp":1697587200.0,"crawl_timestamp":1795461390.0,"ref_id":"turn2search22"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn2search22","minimal_str":"公告 (https://www.robomaster.com/zh-CN/resource/pages/announcement/1653)\n【turn2search22】 [wordlim: 200] Published: 3.1 years ago; Crawled: today; ","fetch_request":"{\"q\":\"site:robomaster.com RoboMaster 2026 机器人制作规范手册 V2.0 大装甲模块 小装甲模块 235 125 图纸 附录\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":95,"upsert_skip_copy":true,"result_type":"web","__internal":{"cot_search_result_score":6.987550258636475,"cot_search_result_score_cutoff":6.998494029045105}},"recipient":"all","channel":"analysis"},{"id":"5b97523e-82d7-4cc2-9142-fc8da83d8c93","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://www.robomaster.com/zh-CN/robo/rm?djifrom=pr","domain":"www.robomaster.com","title":"RoboMaster 机甲大师超级对抗赛介绍","text":"【turn2search23】 [wordlim: 200] Crawled: last week; 1、赛事规则：比赛规则手册、机器人制作规范手册、参赛手册、串口协议\n2、赛事产品介绍：裁判系统（含机载端模块、赛事引擎）、机器人套件&配件等 ... 只要你热爱机器人，希望在RoboMaster机甲大师赛场展露你的才华与智慧，均可报名加入！ ... 条件②：成功通过在 RMUL 2026 的 3V3 对抗赛小组赛中成 功晋级的队伍；非甲级队伍条件可放宽至主奖项获得二等奖\n","snippet":"1、赛事规则：比赛规则手册、机器人制作规范手册、参赛手册、串口协议\n2、赛事产品介绍：裁判系统（含机载端模块、赛事引擎）、机器人套件&配件等 ... 只要你热爱机器人，希望在RoboMaster机甲大师赛场展露你的才华与智慧，均可报名加入！ ... 条件②：成功通过在 RMUL 2026 的 3V3 对抗赛小组赛中成 功晋级的队伍；非甲级队伍条件可放宽至主奖项获得二等奖","pub_date":null,"crawl_date":null,"pub_timestamp":null,"crawl_timestamp":1794752381.0,"ref_id":"turn2search23"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn2search23","minimal_str":"RoboMaster 机甲大师超级对抗赛介绍 (https://www.robomaster.com/zh-CN/robo/rm?djifrom=pr)\n【turn2search23】 [wordlim: 200] Crawled: last week; ","fetch_request":"{\"q\":\"site:robomaster.com RoboMaster 2026 机器人制作规范手册 V2.0 大装甲模块 小装甲模块 235 125 图纸 附录\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":200,"upsert_skip_copy":true,"result_type":"web","__internal":{"cot_search_result_score":6.985585808753967,"cot_search_result_score_cutoff":6.998494029045105}},"recipient":"all","channel":"analysis"},{"id":"73d2b81c-bcff-4e57-9110-55dc93ab3f24","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://www.robomaster.com/zh-CN/robo/college-league?type=college-league-process","domain":"www.robomaster.com","title":"RoboMaster 高校联盟赛","text":"【turn2search24】 [wordlim: 200] Crawled: 2 months ago; 步兵对抗赛中，双方步兵机器人在战场中进行1V1对抗，射击对方装甲模块，比赛结束时，步兵机器人剩余血量高的队伍获胜。 ... 物资折扣支持：成功报名参赛的队伍可通过教育折扣价购买比赛所需物资，详见：《RoboMaster 2026机甲大师高校系列赛物资购买说明》； ... *甲级队伍与非甲级队伍的具体审核规范见《RoboMaster 2026机甲大师高校联盟赛参赛手册》 ... A4：视资金实际丰俭情况进行实验室设备采购，制作每个机器人的投入约为1-2万，并需要额外根据队伍到比赛地区的距离做差旅预算。\n","snippet":"步兵对抗赛中，双方步兵机器人在战场中进行1V1对抗，射击对方装甲模块，比赛结束时，步兵机器人剩余血量高的队伍获胜。 ... 物资折扣支持：成功报名参赛的队伍可通过教育折扣价购买比赛所需物资，详见：《RoboMaster 2026机甲大师高校系列赛物资购买说明》； ... *甲级队伍与非甲级队伍的具体审核规范见《RoboMaster 2026机甲大师高校联盟赛参赛手册》 ... A4：视资金实际丰俭情况进行实验室设备采购，制作每个机器人的投入约为1-2万，并需要额外根据队伍到比赛地区的距离做差旅预算。","pub_date":null,"crawl_date":null,"pub_timestamp":null,"crawl_timestamp":1789314947.0,"ref_id":"turn2search24"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn2search24","minimal_str":"RoboMaster 高校联盟赛 (https://www.robomaster.com/zh-CN/robo/college-league?type=college-league-process)\n【turn2search24】 [wordlim: 200] Crawled: 2 months ago; ","fetch_request":"{\"q\":\"site:robomaster.com RoboMaster 2026 机器人制作规范手册 V2.0 大装甲模块 小装甲模块 235 125 图纸 附录\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":245,"upsert_skip_copy":true,"result_type":"web","__internal":{"cot_search_result_score":6.985092639923096,"cot_search_result_score_cutoff":6.998494029045105}},"recipient":"all","channel":"analysis"},{"id":"ddec9efc-09d5-42c8-a797-04fad3a985ce","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://www.robomaster.com/zh-CN/resource/pages/announcement/1423","domain":"www.robomaster.com","title":"公告","text":"【turn2search25】 [wordlim: 200] Published: 4.8 years ago; Crawled: last month; 提前借用  | 图传模块（接收端）VT12  | 1  | 1  | 0  | 1  | 1  | 1  | 0  | 0  | 0 ... 小装甲模块AM02(单个)  | 灯条不亮/颜色偏暗  | 更换灯条板  | 19\n","snippet":"提前借用  | 图传模块（接收端）VT12  | 1  | 1  | 0  | 1  | 1  | 1  | 0  | 0  | 0 ... 小装甲模块AM02(单个)  | 灯条不亮/颜色偏暗  | 更换灯条板  | 19","pub_date":null,"crawl_date":null,"pub_timestamp":1645660800.0,"crawl_timestamp":1790719172.0,"ref_id":"turn2search25"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn2search25","minimal_str":"公告 (https://www.robomaster.com/zh-CN/resource/pages/announcement/1423)\n【turn2search25】 [wordlim: 200] Published: 4.8 years ago; Crawled: last month; ","fetch_request":"{\"q\":\"site:robomaster.com 装甲模块 AM12 AM02 尺寸 图 140 236 125 灯条 中心距\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":146,"upsert_skip_copy":true,"result_type":"web","__internal":{"cot_search_result_score":6.9562846422195435,"cot_search_result_score_cutoff":6.998494029045105}},"recipient":"all","channel":"analysis"},{"id":"fe114dd0-5a6e-4ec8-82c6-9f20e3b2064a","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://www.robomaster.com/zh-CN/resource/pages/announcement/1894","domain":"www.robomaster.com","title":"公告","text":"【turn2search26】 [wordlim: 200] Published: 11 months ago; Crawled: today; 小装甲模块AM02/03(单个)  | 灯罩损坏  | 更换灯罩  | 37 ... 大装甲模块AM12/13(单个)  | 灯罩损坏  | 更换灯罩  | 37 ... 相机图传模块（发送端）VT03  | 全损  | 1449\n","snippet":"小装甲模块AM02/03(单个)  | 灯罩损坏  | 更换灯罩  | 37 ... 大装甲模块AM12/13(单个)  | 灯罩损坏  | 更换灯罩  | 37 ... 相机图传模块（发送端）VT03  | 全损  | 1449","pub_date":null,"crawl_date":null,"pub_timestamp":1766361600.0,"crawl_timestamp":1795491583.0,"ref_id":"turn2search26"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn2search26","minimal_str":"公告 (https://www.robomaster.com/zh-CN/resource/pages/announcement/1894)\n【turn2search26】 [wordlim: 200] Published: 11 months ago; Crawled: today; ","fetch_request":"{\"q\":\"site:robomaster.com 装甲模块 AM12 AM02 尺寸 图 140 236 125 灯条 中心距\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":138,"upsert_skip_copy":true,"result_type":"web","__internal":{"cot_search_result_score":6.948373198509216,"cot_search_result_score_cutoff":6.998494029045105}},"recipient":"all","channel":"analysis"},{"id":"97bd5927-337c-4657-9055-c0b202690566","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://www.robomaster.com/zh-CN/resource/pages/announcement/988","domain":"www.robomaster.com","title":"公告","text":"【turn2search27】 [wordlim: 200] Published: 8.0 years ago; Crawled: 2 months ago; 12  | TB47D电池  | 1  | ... 20  | RoboMaster 裁判系统装甲模块AM02  | 4  | ... 23  | RoboMaster 裁判系统灯条模块LI01  | 1  |\n","snippet":"12  | TB47D电池  | 1  | ... 20  | RoboMaster 裁判系统装甲模块AM02  | 4  | ... 23  | RoboMaster 裁判系统灯条模块LI01  | 1  |","pub_date":null,"crawl_date":null,"pub_timestamp":1544572800.0,"crawl_timestamp":1788860201.0,"ref_id":"turn2search27"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn2search27","minimal_str":"公告 (https://www.robomaster.com/zh-CN/resource/pages/announcement/988)\n【turn2search27】 [wordlim: 200] Published: 8.0 years ago; Crawled: 2 months ago; ","fetch_request":"{\"q\":\"site:robomaster.com 装甲模块 AM12 AM02 尺寸 图 140 236 125 灯条 中心距\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":120,"upsert_skip_copy":true,"result_type":"web","__internal":{"cot_search_result_score":6.858855724334717,"cot_search_result_score_cutoff":6.998494029045105}},"recipient":"all","channel":"analysis"}],"error":null,"_codex_apps":{"resource_uri":"/connector_openai_search_service/implicit_link::connector_openai_search_service/web_run"}}}
> ```
>
> MCP tool call
>
> codex_apps.search_service.web_run
>
> ```json
> {
> "open": [
>  {
>    "ref_id": "turn2search15"
>  },
>  {
>    "ref_id": "turn2search6"
>  }
> ],
> "response_length": "long",
> "system2_search_query": [
>  {
>    "q": "site:robomaster.com AM03 小装甲模块 AM13 大装甲模块 尺寸 140 235 灯条 灯罩"
>  },
>  {
>    "q": "site:robomaster.com AM03 AM13  \"140\"  装甲 \"灯条\" 尺寸 参考图纸"
>  },
>  {
>    "q": "site:robomaster.com 2026 机器人制作规范 图 大装甲模块 小装甲模块 尺寸图 灯条 AM03"
>  }
> ]
> }
> ```
>
> ```text
> {"content":[{"type":"text","text":"# 装甲模块外形尺寸及安装示意图 (https://bbs-web-static.robomaster.com/a36873dca86c4883b9b067eda72ad43b1767087376172/RoboMaster%202026%20%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E9%AB%98%E6%A0%A1%E7%B3%BB%E5%88%97%E8%B5%9B%E6%9C%BA%E5%99%A8%E4%BA%BA%E5%88%B6%E4%BD%9C%E8%A7%84%E8%8C%83%E6%89%8B%E5%86%8CV1.2.0%EF%BC%8820251230%EF%BC%89.pdf)\n【turn3search19】 [wordlim: 200] Published: 10 months ago; Crawled: 2 weeks ago; # 装甲模块外形尺寸及安装示意图 ... **图 3-16 小装甲模块示意图** ... - 左右两侧各有一个侧灯，标注为 [1]。 ... © 2025 大疆 版权所有　70\n# 装甲模块外形尺寸及安装示意图\n\n## 小装甲模块外形\n\n小装甲模块外形如图所示：\n\n<visual_element id=\"e1\">\n**图 3-16 小装甲模块示意图**\n\n小装甲模块包含正视图和侧视图。\n\n**正视图（左侧）：**\n- 整体宽度：135 mm。\n- 外形为近似矩形，四角带有倒角。\n- 正面中央有一个矩形区域。\n- 四角位置各有一个圆形固定孔。\n- 左右两侧各有一个侧灯，标注为 [1]。\n- 顶部有两个安装结构。\n\n**侧视图（右侧）：**\n- 模块倾斜安装，侧面具有加强筋结构。\n- 模块斜向主体长度尺寸：125 mm。\n- 底部基准位置至下方尺寸标注位置的垂直尺寸：38 mm。\n- 顶部安装位置标注为 [2]。\n\n**尺寸及标注：**\n- 135：正视图整体宽度。\n- 125：侧视图斜向整体长度。\n- 38：侧视图底部垂直尺寸。\n- [1] 侧灯。\n- [2] 顶部用 M4 螺钉固定。\n</visual_element>\n\n图 3-16 小装甲模块示意图\n\n## 大装甲模块外形\n\n大装甲模块如图所示：\n\n<visual_element id=\"e2\">\n**图 3-17 大装甲模块示意图**\n\n大装甲模块包含正视图和侧视图。\n\n**正视图（左侧）：**\n- 整体宽度：230 mm。\n- 外形为横向长方形，边角及上下边缘带有结构性凹凸。\n- 正面中央有一个横向矩形区域。\n- 四角位置各有一个圆形固定孔。\n- 左右两侧各有一个侧灯，标注为 [1]。\n- 顶部和底部具有安装结构。\n\n**侧视图（右侧）：**\n- 模块倾斜安装，侧面具有加强筋结构。\n- 模块斜向主体长度尺寸：127 mm。\n- 底部基准位置至下方尺寸标注位置的垂直尺寸：38 mm。\n- 顶部安装位置标注为 [2]。\n\n**尺寸及标注：**\n- 230：正视图整体宽度。\n- 127：侧视图斜向整体长度。\n- 38：侧视图底部垂直尺寸。\n- [1] 侧灯。\n- [2] 顶部用 M4 螺钉固定。\n</visual_element>\n\n图 3-17 大装甲模块示意图\n\n## 注意事项\n\nS147　请勿对装甲模块进行任何修改或装饰。\n\n---\n\n© 2025 大疆 版权所有　70\n--------------------------------------------------------------------------------\n小装甲模块外形如图所示： (https://bbs-web-static.robomaster.com/715e2519e5384666a5d13edda17c6b831770696773838/RoboMaster%202026%20%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E9%AB%98%E6%A0%A1%E7%B3%BB%E5%88%97%E8%B5%9B%E6%9C%BA%E5%99%A8%E4%BA%BA%E5%88%B6%E4%BD%9C%E8%A7%84%E8%8C%83%E6%89%8B%E5%86%8CV1.3.0%EF%BC%8820260209%EF%BC%89.pdf)\n【turn3search20】 [wordlim: 200] Published: 9 months ago; Crawled: 9 months ago; 小装甲模块示意图。左侧为正视图，顶部标注宽度 135；图中标注 [1] 指向侧灯。 ... 71　© 2026 大疆 版权所有\n小装甲模块外形如图所示：\n\n<visual_element id=\"e1\">\n小装甲模块示意图。左侧为正视图，顶部标注宽度 135；图中标注 [1] 指向侧灯。右侧为侧视图，标注 [2] 指向顶部固定位置，旁边有尺寸 125 和底部高度 38。\n</visual_element>\n\n[1] 侧灯　　[2] 顶部用 M4 螺钉固定\n\n图 3-16 小装甲模块示意图\n\n大装甲模块如图所示：\n\n<visual_element id=\"e2\">\n大装甲模块示意图。左侧为正视图，顶部标注宽度 230；图中标注 [1] 指向侧灯。右侧为侧视图，标注 [2] 指向顶部固定位置，旁边有尺寸 127 和底部高度 38。\n</visual_element>\n\n[1] 侧灯　　[2] 顶部用 M4 螺钉固定\n\n图 3-17 大装甲模块示意图\n\nS149　请勿对装甲模块进行任何修改或装饰。\n\n71　© 2026 大疆 版权所有\n--------------------------------------------------------------------------------\nRoboMaster 裁判系统装甲模块 (https://www.robomaster.com/zh-CN/products/components/detail/149)\n【turn3search0】 [wordlim: 200] Crawled: 6 days ago; 本产品分为两种规格，AM11装甲模块(大)、AM01装甲模块(小) ，装甲模块属于机器人裁判系统的伤害感知部分，可安装于机器人周围外侧，用于检测机器人被弹丸攻击,及碰撞情况。 ... AM01装甲模块(小)\n\n裁判系统>2018硬件\n\n### RoboMaster 裁判系统装甲模块\n\n#### 产品描述\n\n本产品分为两种规格，AM11装甲模块(大)、AM01装甲模块(小) ，装甲模块属于机器人裁判系统的伤害感知部分，可安装于机器人周围外侧，用于检测机器人被弹丸攻击,及碰撞情况。\n\n#### 产品技术参数\n\nAM11装甲模块(大)\n最大检测频率：20Hz\n最小检测压力：19N\n最大承受压力：490N\n额定电压：12V\n尺寸：235*127mm\n重量：546g\nAM01装甲模块(小)\n最大检测频率：20Hz\n最小检测压力：19N\n最大承受压力：490N\n额定电压：12V\n尺寸：140*125mm\n重量：359g\n\n#### 相关下载\n\n  * #### RoboMaster裁判系统装甲模块AM01及AM11 使用说明书\n\n更新于: 2019-03-18\n\n下载\n  * #### RoboMaster裁判系统装甲模块AM01-STEP\n\n更新于: 2019-03-18\n\n下载\n  * #### RoboMaster裁判系统装甲模块AM11-STEP\n\n更新于: 2019-03-18\n\n下载\n--------------------------------------------------------------------------------\n公告 (https://www.robomaster.com/zh-CN/resource/pages/announcement/1809)\n【turn3search1】 [wordlim: 200] Published: 1.9 years ago; Crawled: last month; 小装甲模块 AM02/AM03  | 不含连接线\n大装甲模块 AM12/AM13  | 不含连接线 ... 灯条模块 LI01  | 按借用模块数量配套提供 ... *该方案指南不提供额外技术支持，如对赛事产品的使用存在疑问，请按常规流程提交技术支持单，我们将及时协助解决。\n\n块名称  | 配套线材情况\n--- | ---\n主控模块 MC02  | 按借用模块数量配套提供\n小装甲模块 AM02/AM03  | 不含连接线\n大装甲模块 AM12/AM13  | 不含连接线\nA型装甲支撑架 AH02  | /\n17mm测速模块 SM01  | 按借用模块数量配套提供\n42mm测速模块 SM11  | 按借用模块数量配套提供\n相机图传模块（发送端） VT03  | 按借用模块数量配套提供\n相机图传模块（接收端） VT13  | 按借用模块数量配套提供\n电源管理模块 PM02  | 不含连接线\n灯条模块 LI01  | 按借用模块数量配套提供\n超级电容管理模块 CM01  | 不含连接线\n场地交互卡 TC01  | /\n\n2、技术方案支持\n\n为便于各参赛队伍开展赛事交流活动，组委会提供 RoboMaster 交流赛技术方案指南作为参考，请根据实际活动需求自行查阅：https://bbs.robomaster.com/article/1316686\n\n*该方案指南不提供额外技术支持，如对赛事产品的使用存在疑问，请按常规流程提交技术支持单，我们将及时协助解决。\n--------------------------------------------------------------------------------\n公告 (https://www.robomaster.com/zh-CN/resource/pages/announcement/1894)\n【turn3search2】 [wordlim: 200] Published: 11 months ago; Crawled: today; RoboMaster 机甲大师高校系列赛中，裁判系统机载端是裁判系统的重要组成部分，其具有监测机器人功率、弹丸发射和伤害等功能，裁判系统用户手册及各模块说明书详见：https://bbs.robomaster.com/wiki/20204847/804679? ... ①场地交互标签卡：便于按照实际铺卡情况测试机器人场地交互模块安装是否规范、结合赛事引擎进行功能测试 ... *获得RMUC 2026区域赛参赛资格且在2027赛季甲级队伍名单中的参赛队伍，组委会将于2026年RoboMaster 机甲大师高校积分榜完整版更新确认后的10-20个工作日内，将下表数量的裁判系统模块寄出，参赛队须在2027赛季首批裁判系统发放前归还。 ... 小装甲模块AM02/03(单个)  | 全损  | 394\n大装甲模块AM12/13(单个)  | 全损  | 426 ... 灯条模块LI01  | 全损  | 630\n2、模块全损处理\n\n*若裁判系统模块丢失将按照“全损”进行处理\n\n*裁判系统归还模块需为本赛季发放借用模块，如不是则该模块将按照“全损”处理\n\n*裁判系统模块严禁拆解，在定损中发现模块防拆标签损坏（正常使用的磨损不视为损坏）达到可拆解模块的程度则该模块将按照“全损”处理\n\n模块  | 项目  | 借用模块定损价格  | 付款流程\n主控模块MC02  | 全损  | 594  | 1.轻流流程确认定损/维修明细2.前往淘宝萝马集市付款，拍下1单后暂不付款，联系客服进行改价，确认改价金额无误方付款。如需开票，联系淘宝客服处理3.将付款截图上传至对应轻流流程\n电源管理模块PM02  | 全损  | 620\n小装甲模块AM02/03(单个)  | 全损  | 394\n大装甲模块AM12/13(单个)  | 全损  | 426\nA型装甲支撑架AH02(单个)  | 全损  | 89\n17mm测速模块SM01  | 全损  | 619\n42mm测速模块SM11  | 全损  | 740\n相机图传模块（发送端）VT03  | 全损  | 1449\n相机图传模块（接收端）VT13  | 全损  | 699\n定位模块UW01  | 全损  | 999\n场地交互模块FI02  | 全损  | 288\n灯条模块LI01  | 全损  | 630\n电容管理模块CM01  | 全损  | 99\n场地交互模块卡TC01  | 全损  | 15\n航空对接线  | 破损/丢失（单根）\n其中含有航空对接线的模块：\n主控模块MC02×1\n17mm测速模块SM01×1\n42mm测速模块SM11×1\n相机图传模块（发送端）VT03×1\n定位模块UW01×1\n灯条模块LI01×1  | 25\n\n\n--------------------------------------------------------------------------------\nRoboMaster 社区 (https://bbs.robomaster.com/wiki/20204847/809871?source=7)\n【turn3search3】 [wordlim: 200] Published: 1.2 years ago; Crawled: 2 days ago; V2.0.0  | 2026年6月26日  | RoboMaster 2026 机甲大师高校系列赛机器人制作规范手册V2.0.0（20260626）. pdf 下载量：4154 立即预览 下载文件 ﻿\nV1.4.1  | 2026年4月21日  | RoboMaster 2026 机甲大师高校系列赛机器人制作规范手册V1.4.1（20260421）. pdf 下载量：3083 立即预览 下载文件 ﻿\n\n# 机器人制作规范手册 Robot Specification Manual\n\n版本  | 发布日期  | 文档\n--- | --- | ---\nV2.0.0  | 2026年6月26日  | RoboMaster 2026 机甲大师高校系列赛机器人制作规范手册V2.0.0（20260626）. pdf 下载量：4154 立即预览 下载文件 ﻿\nV1.4.1  | 2026年4月21日  | RoboMaster 2026 机甲大师高校系列赛机器人制作规范手册V1.4.1（20260421）. pdf 下载量：3083 立即预览 下载文件 ﻿\nV1.4.0  | 2026年3月23日  | RoboMaster 2026 机甲大师高校系列赛机器人制作规范手册V1.4.0（20260323）. pdf 下载量：2725 立即预览 下载文件 ﻿\nV1.3.0  | 2026年2月9日  | RoboMaster 2026 机甲大师高校系列赛机器人制作规范手册V1.3.0（20260209）. pdf 下载量：3263 立即预览 下载文件 ﻿\nV1.2.0  | 2025年12月30日  | RoboMaster 2026 机甲大师高校系列赛机器人制作规范手册V1.2.0（20251230）. pdf 下载量：2813 立即预览 下载文件 ﻿\n\n--------------------------------------------------------------------------------\n公告 (https://www.robomaster.com/zh-CN/resource/pages/announcement/1577)\n【turn3search4】 [wordlim: 200] Published: 3.7 years ago; Crawled: last month; 〖借用协议附件一〗RMU 2023 机甲大师高校系列赛裁判系统借用及归还清单：https://docs.qq.com/sheet/DUEVCamZRWVR6ZXFo? ... 小装甲模块AM02(单个)  | 前面板留有非官方贴纸未清除干净  | 更换结构  | 114 ... 大装甲模块AM12(单个)  | 灯条不亮/颜色偏暗  | 更换灯条板  | 19\n小装甲模块AM02(单个)  | 前面板变形/滑牙/严重划痕  | 更换结构  | 114\n小装甲模块AM02(单个)  | 前面板留有非官方贴纸未清除干净  | 更换结构  | 114\n小装甲模块AM02(单个)  | 后壳变形/开裂  | 无法维修  | 237\n小装甲模块AM02(单个)  | 丢失  | 无  | 474\n大装甲模块AM12(单个)  | 背后金属触点损坏  | 更换主板  | 205\n大装甲模块AM12(单个)  | 无法上电  | 更换主板  | 205\n大装甲模块AM12(单个)  | 可以上电，但数据通信不正常  | 更换主板  | 205\n大装甲模块AM12(单个)  | 灯条不亮/颜色偏暗  | 更换灯条板  | 19\n大装甲模块AM12(单个)  | 上电自检通过，但敲击后灯条不闪烁或出现红蓝双闪  | 更换传感器  | 28\n大装甲模块AM12(单个)  | 红蓝双闪  | 更换传感器  | 28\n大装甲模块AM12(单个)  | 灯罩损坏  | 更换灯罩  | 19\n大装甲模块AM12(单个)  | 前面板留有非官方贴纸未清除干净  | 更换结构  | 123\n大装甲模块AM12(单个)  | 前面板变形/滑牙/严重划痕  | 更换结构  | 123\n大装甲模块AM12(单个)  | 后壳变形/开裂  | 无法维修  | 256\n大装甲模块AM12(单个)  | 丢失  | 无  | 512\nA型装甲支撑架AH02(单个)  | 减震垫丢失  | 补充减震垫  | 10\nA型装甲支撑架AH02(单个)  | 外观破损/滑牙/变形/外观有无法消除的异物  | 无法维修  | 53\n\n--------------------------------------------------------------------------------\n公告 (https://www.robomaster.com/zh-CN/resource/pages/announcement/1107)\n【turn3search5】 [wordlim: 200] Published: 6.2 years ago; Crawled: last month; RoboMaster 2020机甲大师赛中，裁判系统是一个由组委会提供的、全自主、无人工参与的判定比赛胜负的电子系统，可记录机器人在比赛中被攻击的情况，如血量值、弹丸发射速度、底盘功率，并将实时信息发送到对应操作间电脑以及裁判系统服务器，自动判定比赛胜负，确保比赛的公平性。 ... 裁判系统借用套件编号  | 项目  | 主控模块MC02  | 小装甲模块AM02  | 大装甲模块AM12  | A型装甲支撑架AH02  | B型装甲支撑架AH12  | 17mm测速模块SM01  | 42mm测速模块SM11  | 图传模块发射端VT02  | 图传模块接收端VT12  | 场地交互模块FI02  | 电源管理模块PM02  | 灯条模块LI01  | RFID卡  | 包含小配件 ... A  | 对抗赛内地队伍（已于赛季初获得RM2020竞赛机器人赠与）  | 4  | 8  | 6  | 28  | 0  | 4  | 1  | 3  | 3  | 3  | 4  | 4  | 0  | 16  | 3  | 1\n\n--------------------------------------------------------------------------------\nRoboMaster 装甲模块 AM12 2020 (https://www.robomaster.com/zh-CN/products/components/detail/2599)\n【turn3search6】 [wordlim: 200] Crawled: 2 months ago; RoboMaster装甲模块属于机器人裁判系统的伤害感知部分，可安装于机器人周围外侧，用于检测机器人被弹丸攻击及碰撞的情况。 ...   * #### RoboMaster 装甲模块 AM02&AM12 2020 使用说明书\n\n--------------------------------------------------------------------------------\nRoboMaster 装甲模块 AM12 2019 (https://www.robomaster.com/zh-CN/products/components/detail/1461)\n【turn3search7】 [wordlim: 200] Crawled: 2 months ago; ### RoboMaster 装甲模块 AM12 2019 ... RoboMaster装甲模块属于机器人裁判系统的伤害感知部分，可安装于机器人周围外侧，用于检测机器人被弹丸攻击及碰撞的情况。 ... 尺寸:235 x 127 mm\n\n--------------------------------------------------------------------------------\nRoboMaster 装甲模块 AM02 2020 (https://www.robomaster.com/zh-CN/products/components/detail/2600)\n【turn3search8】 [wordlim: 200] Crawled: 2 months ago; RoboMaster装甲模块属于机器人裁判系统的伤害感知部分，可安装于机器人周围外侧，用于检测机器人被弹丸攻击及碰撞的情况。 ...   * #### RoboMaster 装甲模块 AM02&AM12 2020 使用说明书\n\n--------------------------------------------------------------------------------\nRoboMaster 社区 (https://bbs.robomaster.com/wiki/20204847/809872)\n【turn3search9】 [wordlim: 200] Crawled: 5 days ago; V1.3.0  | 2026年2月9日  | RoboMaster 2026 机甲大师高校系列赛机器人制作规范手册V1.3.0（20260209）. pdf 大小：NaNMB 下载量：3360 立即预览 下载文件 ﻿\n\n--------------------------------------------------------------------------------\nRoboMaster 装甲模块 AM02 2019 (https://www.robomaster.com/zh-CN/products/components/detail/1261)\n【turn3search10】 [wordlim: 200] Crawled: 2 months ago; ### RoboMaster 装甲模块 AM02 2019 ... RoboMaster装甲模块属于机器人裁判系统的伤害感知部分，可安装于机器人周围外侧，用于检测机器人被弹丸攻击及碰撞的情况。 ... 尺寸:140 x 125 mm ... 更新于: 2019-03-18\n\n--------------------------------------------------------------------------------\n〖RM2020 规则/技术答疑+步兵灯条模块安装〗-RoboMaster 社区 (https://bbs.robomaster.com/article/7213)\n【turn3search11】 [wordlim: 200] Published: 6.6 years ago; Crawled: 2 months ago; 〖RM2020 规则/技术答疑+步兵灯条模块安装〗 ... 制作规范手册 ... 灯条模块安装步骤的选装中提到灯条模块可以安装在机器人合适的位置上，是不是说明灯条模块可以不装在装甲板支架上。\n\n--------------------------------------------------------------------------------\n公告 (https://www.robomaster.com/zh-CN/resource/pages/announcement/1423)\n【turn3search12】 [wordlim: 200] Published: 4.8 years ago; Crawled: last month; 提前借用  | 小装甲模块AM02  | 4  | 0  | 0  | 0  | 0  | 4  | 0  | 0  | 0\n提前借用  | 大装甲模块AM12  | 0  | 2  | 2  | 4  | 0  | 0  | 0  | 0  | 0 ... 提前借用  | 灯条模块LI01  | 1  | 1  | 1  | 1  | 0  | 1  | 0  | 0  | 0\n\n--------------------------------------------------------------------------------\n公告 (https://www.robomaster.com/zh-CN/resource/pages/announcement/1772)\n【turn3search13】 [wordlim: 200] Published: 2.0 years ago; Crawled: 4 weeks ago; （4）工程机器人相关项目，涉及工程机器人的取矿兑矿和抓取大资源岛矿石项目，更新内容为：①工程机器人初始状态要求；②各等级兑换槽点位要求；③更新了工程机器人抓取大资源岛矿石后的存放要求 ... 灯条模块安装区域（按照规范文件要求正确安装）  | 必做 ... 过程中，底盘功率限制在60W以内（若机器人设计了电容模块，则允许在初始阶段充满电容）  | 功能展示开始前，使用展示机器人硬件拓扑等方式，证明接线符合机器人制作规范，并证明功率记录方式的准确性，此过程可加速但不可剪辑。 ... 自动识别并跟随距离5米处旋转速度大于0.4转/秒的小装甲模块，连续发射50发弹丸击打小装甲模块，统计命中率并展示目标前后的血量差作为证明材料，过程中机器人可以移动但项目完成前不可触碰或者干涉机器人运行。\n\n--------------------------------------------------------------------------------\nRM2024 工程机器人设计思路及案例分享-RoboMaster 社区 (https://bbs.robomaster.com/article/22148?source=8)\n【turn3search14】 [wordlim: 200] Published: 2.2 years ago; Crawled: 2 months ago; 弊端：存在在位配合，母件的任何修改都有可能导致该零件的草图或者特征崩溃，当大面积使用此方法后，整体的关系变得非常复杂，无法很快地通过配合关系定位出关键修改尺寸。 ... 图6 机械臂设计图 ... 将四块小装甲板，主控模块，灯条模块根据机器人制作规范放置在底盘上，并确定避震器的角度以及其固定方法。\n\n--------------------------------------------------------------------------------\n公告 (https://www.robomaster.com/zh-CN/resource/pages/announcement/1772/)\n【turn3search15】 [wordlim: 200] Published: 2.0 years ago; Crawled: last month; 模拟激活小/大能量机关：击打处于旋转状态的小/大能量机关，统计每次能量机关装甲模块命中数 ... 过程中，底盘功率限制在70W以内（若机器人设计了电容模块，则允许在初始阶段充满电容）  | 功能展示开始前，使用展示机器人硬件拓扑等方式，证明接线符合机器人制作规范，并证明功率记录方式的准确性，此过程可加速但不可剪辑。 ... 正式阶段，机器人先平移2米以上的距离，然后保持底盘静止发射10发弹丸击打20米以外的大装甲模块或尺寸相同的目标，注意目标放置角度与相对地面高度需参考规则手册中基地顶部装甲设置。 ... 近距离辅助机位拍摄到的飞镖命中目标瞬间清晰截图（每命中一次截一张）  | 中期&完整  | 选做  | 16\n\n--------------------------------------------------------------------------------\n公告 (https://www.robomaster.com/zh-CN/resource/pages/announcement/988)\n【turn3search16】 [wordlim: 200] Published: 8.0 years ago; Crawled: 2 months ago; 其他支持  | 购买 AI 机器人后，可享受教育折扣购买比赛所需其它物资 Manifold 2的教育折扣为8折，其它产品为6折；  | ... 13  | RoboMaster TB47电池100W充电器AC线（中国）  | 1  | ... 20  | RoboMaster 裁判系统装甲模块AM02  | 4  | \n21  | RoboMaster 裁判系统装甲模块支撑架  | 8  | ... 23  | RoboMaster 裁判系统灯条模块LI01  | 1  |\n\n--------------------------------------------------------------------------------\n公告 (https://www.robomaster.com/zh-CN/resource/pages/activities/987)\n【turn3search17】 [wordlim: 200] Published: 8.0 years ago; Crawled: last month; 整个比赛过程能够安全的到达终点区域后，这样可以计20分；在整个比赛场中有两块装甲板，装甲板两侧有灯条，颜色为红色， 一红一蓝随机摆放，每次能够成功击打（每次比赛每块装甲板只能打击一次，多余打击不计分数）装甲板，将获得20分。整个比赛最多得分140分。 ...  初赛于10月13日-14日开展，采用裁判打分的的形式，参赛选手要进行不同功能模块的演示，裁判依据效果来打分，每一项满分5分，项目分别有巡线、打击目标靶、抓取得分块，总分15分。\n\n--------------------------------------------------------------------------------\nRoboMaster 社区 (https://bbs.robomaster.com/wiki/20204847/1969150)\n【turn3view0】 [wordlim: 200] Crawled: today; Content type: text/html; Source: open({\"ref_id\":\"turn2search15\",\"lineno\":null}); Total lines: 27\nL0: 规则/资料中心 Rules/Resources Hub\nL1: \nL2: [Input: 根据关键词搜索]\nL3: \nL4: 首页\nL5: \nL6:   * 比赛规则 Rulebooks\nL7: \nL8:   * 赛事产品 Event Products\nL9: \nL10:   * 技术评审 Technical Assessment\nL11: \nL12:   * 品牌宣传包 Event Branding Kit\nL13: \nL14:   * 招商指引 Event Sponsorship Guide\nL15: \nL16:   * 培训体系 Learning Labs\nL17: \nL18:   * 语言版本说明 Notice on Language Support\nL19: \nL20:   * 参考文献\nL21: \nL22: 【0†网上有害信息举报专区†www.12377.cn】\nL23: \nL24: |\nL25: \nL26: 【1†备案号 粤ICP备2022092332号†beian.miit.gov.cn】\n\n--------------------------------------------------------------------------------\nRoboMaster 社区 (https://bbs.robomaster.com/wiki/20204847/809871?source=7)\n【turn3view1】 [wordlim: 200] Crawled: today; Content type: text/html; Source: open({\"ref_id\":\"turn2search6\",\"lineno\":null}); Total lines: 27\nL0: 规则/资料中心 Rules/Resources Hub\nL1: \nL2: [Input: 根据关键词搜索]\nL3: \nL4: 首页\nL5: \nL6:   * 比赛规则 Rulebooks\nL7: \nL8:   * 赛事产品 Event Products\nL9: \nL10:   * 技术评审 Technical Assessment\nL11: \nL12:   * 品牌宣传包 Event Branding Kit\nL13: \nL14:   * 招商指引 Event Sponsorship Guide\nL15: \nL16:   * 培训体系 Learning Labs\nL17: \nL18:   * 语言版本说明 Notice on Language Support\nL19: \nL20:   * 参考文献\nL21: \nL22: 【0†网上有害信息举报专区†www.12377.cn】\nL23: \nL24: |\nL25: \nL26: 【1†备案号 粤ICP备2022092332号†beian.miit.gov.cn】\n"}],"isError":false,"_meta":{"raw_messages":[{"id":"d5336316-2032-4add-884f-921b0ba79fd6","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://bbs-web-static.robomaster.com/a36873dca86c4883b9b067eda72ad43b1767087376172/RoboMaster%202026%20%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E9%AB%98%E6%A0%A1%E7%B3%BB%E5%88%97%E8%B5%9B%E6%9C%BA%E5%99%A8%E4%BA%BA%E5%88%B6%E4%BD%9C%E8%A7%84%E8%8C%83%E6%89%8B%E5%86%8CV1.2.0%EF%BC%8820251230%EF%BC%89.pdf","domain":"bbs-web-static.robomaster.com","title":"# 装甲模块外形尺寸及安装示意图","text":"【turn3search19】 [wordlim: 200] Published: 10 months ago; Crawled: 2 weeks ago; # 装甲模块外形尺寸及安装示意图 ... **图 3-16 小装甲模块示意图** ... - 左右两侧各有一个侧灯，标注为 [1]。 ... © 2025 大疆 版权所有　70\n# 装甲模块外形尺寸及安装示意图\n\n## 小装甲模块外形\n\n小装甲模块外形如图所示：\n\n<visual_element id=\"e1\">\n**图 3-16 小装甲模块示意图**\n\n小装甲模块包含正视图和侧视图。\n\n**正视图（左侧）：**\n- 整体宽度：135 mm。\n- 外形为近似矩形，四角带有倒角。\n- 正面中央有一个矩形区域。\n- 四角位置各有一个圆形固定孔。\n- 左右两侧各有一个侧灯，标注为 [1]。\n- 顶部有两个安装结构。\n\n**侧视图（右侧）：**\n- 模块倾斜安装，侧面具有加强筋结构。\n- 模块斜向主体长度尺寸：125 mm。\n- 底部基准位置至下方尺寸标注位置的垂直尺寸：38 mm。\n- 顶部安装位置标注为 [2]。\n\n**尺寸及标注：**\n- 135：正视图整体宽度。\n- 125：侧视图斜向整体长度。\n- 38：侧视图底部垂直尺寸。\n- [1] 侧灯。\n- [2] 顶部用 M4 螺钉固定。\n</visual_element>\n\n图 3-16 小装甲模块示意图\n\n## 大装甲模块外形\n\n大装甲模块如图所示：\n\n<visual_element id=\"e2\">\n**图 3-17 大装甲模块示意图**\n\n大装甲模块包含正视图和侧视图。\n\n**正视图（左侧）：**\n- 整体宽度：230 mm。\n- 外形为横向长方形，边角及上下边缘带有结构性凹凸。\n- 正面中央有一个横向矩形区域。\n- 四角位置各有一个圆形固定孔。\n- 左右两侧各有一个侧灯，标注为 [1]。\n- 顶部和底部具有安装结构。\n\n**侧视图（右侧）：**\n- 模块倾斜安装，侧面具有加强筋结构。\n- 模块斜向主体长度尺寸：127 mm。\n- 底部基准位置至下方尺寸标注位置的垂直尺寸：38 mm。\n- 顶部安装位置标注为 [2]。\n\n**尺寸及标注：**\n- 230：正视图整体宽度。\n- 127：侧视图斜向整体长度。\n- 38：侧视图底部垂直尺寸。\n- [1] 侧灯。\n- [2] 顶部用 M4 螺钉固定。\n</visual_element>\n\n图 3-17 大装甲模块示意图\n\n## 注意事项\n\nS147　请勿对装甲模块进行任何修改或装饰。\n\n---\n\n© 2025 大疆 版权所有　70","snippet":"# 装甲模块外形尺寸及安装示意图 ... **图 3-16 小装甲模块示意图** ... - 左右两侧各有一个侧灯，标注为 [1]。 ... © 2025 大疆 版权所有　70","pub_date":null,"crawl_date":null,"pub_timestamp":1767084502.0,"crawl_timestamp":1794270786.0,"ref_id":"turn3search19"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"__internal":{"sonic_browser_tool":{"turn_index":1,"successful_turn_index":1,"execution_mode":"stateless","content":{"turn3search19":{"url":"https://bbs-web-static.robomaster.com/a36873dca86c4883b9b067eda72ad43b1767087376172/RoboMaster%202026%20%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E9%AB%98%E6%A0%A1%E7%B3%BB%E5%88%97%E8%B5%9B%E6%9C%BA%E5%99%A8%E4%BA%BA%E5%88%B6%E4%BD%9C%E8%A7%84%E8%8C%83%E6%89%8B%E5%86%8CV1.2.0%EF%BC%8820251230%EF%BC%89.pdf","result_type":"web-pdf","title":"# 装甲模块外形尺寸及安装示意图","ref_type":"search","internal_open":true,"content_type":null,"pub_date":1767084502.0,"anchor":"# 装甲模块外形尺寸及安装示意图 ... **图 3-16 小装甲模块示意图** ... - 左右两侧各有一个侧灯，标注为 [1]。 ... © 2025 大疆 版权所有　70","anchor_type":"optional","lineno":null,"pageno":null,"height":null,"offset":null},"turn3search20":{"url":"https://bbs-web-static.robomaster.com/715e2519e5384666a5d13edda17c6b831770696773838/RoboMaster%202026%20%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E9%AB%98%E6%A0%A1%E7%B3%BB%E5%88%97%E8%B5%9B%E6%9C%BA%E5%99%A8%E4%BA%BA%E5%88%B6%E4%BD%9C%E8%A7%84%E8%8C%83%E6%89%8B%E5%86%8CV1.3.0%EF%BC%8820260209%EF%BC%89.pdf","result_type":"web-pdf","title":"小装甲模块外形如图所示：","ref_type":"search","internal_open":true,"content_type":null,"pub_date":1770696048.0,"anchor":"小装甲模块示意图。左侧为正视图，顶部标注宽度 135；图中标注 [1] 指向侧灯。 ... 71　© 2026 大疆 版权所有","anchor_type":"optional","lineno":null,"pageno":null,"height":null,"offset":null},"turn3search0":{"url":"https://www.robomaster.com/zh-CN/products/components/detail/149","result_type":"web","title":"RoboMaster 裁判系统装甲模块","ref_type":"search","content_type":null,"anchor":"本产品分为两种规格，AM11装甲模块(大)、AM01装甲模块(小) ，装甲模块属于机器人裁判系统的伤害感知部分，可安装于机器人周围外侧，用于检测机器人被弹丸攻击,及碰撞情况。 ... AM01装甲模块(小)","anchor_type":"optional","lineno":null,"pageno":null,"height":null,"offset":null},"turn3search1":{"url":"https://www.robomaster.com/zh-CN/resource/pages/announcement/1809","result_type":"web","title":"公告","ref_type":"search","content_type":null,"pub_date":1736121600.0,"anchor":"小装甲模块 AM02/AM03  | 不含连接线\n大装甲模块 AM12/AM13  | 不含连接线 ... 灯条模块 LI01  | 按借用模块数量配套提供 ... *该方案指南不提供额外技术支持，如对赛事产品的使用存在疑问，请按常规流程提交技术支持单，我们将及时协助解决。","anchor_type":"optional","lineno":null,"pageno":null,"height":null,"offset":null},"turn3search2":{"url":"https://www.robomaster.com/zh-CN/resource/pages/announcement/1894","result_type":"web","title":"公告","ref_type":"search","content_type":null,"pub_date":1766361600.0,"anchor":"RoboMaster 机甲大师高校系列赛中，裁判系统机载端是裁判系统的重要组成部分，其具有监测机器人功率、弹丸发射和伤害等功能，裁判系统用户手册及各模块说明书详见：https://bbs.robomaster.com/wiki/20204847/804679? ... ①…26572 chars truncated…套件编号  | 项目  | 主控模块MC02  | 小装甲模块AM02  | 大装甲模块AM12  | A型装甲支撑架AH02  | B型装甲支撑架AH12  | 17mm测速模块SM01  | 42mm测速模块SM11  | 图传模块发射端VT02  | 图传模块接收端VT12  | 场地交互模块FI02  | 电源管理模块PM02  | 灯条模块LI01  | RFID卡  | 包含小配件 ... A  | 对抗赛内地队伍（已于赛季初获得RM2020竞赛机器人赠与）  | 4  | 8  | 6  | 28  | 0  | 4  | 1  | 3  | 3  | 3  | 4  | 4  | 0  | 16  | 3  | 1","pub_date":null,"crawl_date":null,"pub_timestamp":1598572800.0,"crawl_timestamp":1792233960.0,"ref_id":"turn3search5"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn3search5","minimal_str":"公告 (https://www.robomaster.com/zh-CN/resource/pages/announcement/1107)\n【turn3search5】 [wordlim: 200] Published: 6.2 years ago; Crawled: last month; ","fetch_request":"{\"q\":\"site:robomaster.com AM03 小装甲模块 AM13 大装甲模块 尺寸 140 235 灯条 灯罩\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":378,"upsert_skip_copy":true,"result_type":"web","__internal":{"cot_search_result_score":6.9871132373809814,"cot_search_result_score_cutoff":6.988004803657532}},"recipient":"all","channel":"analysis"},{"id":"5b7e99a1-eb23-4a02-894d-796d7086af24","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://www.robomaster.com/zh-CN/products/components/detail/2599","domain":"www.robomaster.com","title":"RoboMaster 装甲模块 AM12 2020","text":"【turn3search6】 [wordlim: 200] Crawled: 2 months ago; RoboMaster装甲模块属于机器人裁判系统的伤害感知部分，可安装于机器人周围外侧，用于检测机器人被弹丸攻击及碰撞的情况。 ...   * #### RoboMaster 装甲模块 AM02&AM12 2020 使用说明书\n","snippet":"RoboMaster装甲模块属于机器人裁判系统的伤害感知部分，可安装于机器人周围外侧，用于检测机器人被弹丸攻击及碰撞的情况。 ...   * #### RoboMaster 装甲模块 AM02&AM12 2020 使用说明书","pub_date":null,"crawl_date":null,"pub_timestamp":null,"crawl_timestamp":1789764600.0,"ref_id":"turn3search6"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn3search6","minimal_str":"RoboMaster 装甲模块 AM12 2020 (https://www.robomaster.com/zh-CN/products/components/detail/2599)\n【turn3search6】 [wordlim: 200] Crawled: 2 months ago; ","fetch_request":"{\"q\":\"site:robomaster.com AM03 小装甲模块 AM13 大装甲模块 尺寸 140 235 灯条 灯罩\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":123,"upsert_skip_copy":true,"result_type":"web","__internal":{"cot_search_result_score":6.9860875606536865,"cot_search_result_score_cutoff":6.988004803657532}},"recipient":"all","channel":"analysis"},{"id":"331af66a-bcaa-4575-83ea-58297e996e87","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://www.robomaster.com/zh-CN/products/components/detail/1461","domain":"www.robomaster.com","title":"RoboMaster 装甲模块 AM12 2019","text":"【turn3search7】 [wordlim: 200] Crawled: 2 months ago; ### RoboMaster 装甲模块 AM12 2019 ... RoboMaster装甲模块属于机器人裁判系统的伤害感知部分，可安装于机器人周围外侧，用于检测机器人被弹丸攻击及碰撞的情况。 ... 尺寸:235 x 127 mm\n","snippet":"### RoboMaster 装甲模块 AM12 2019 ... RoboMaster装甲模块属于机器人裁判系统的伤害感知部分，可安装于机器人周围外侧，用于检测机器人被弹丸攻击及碰撞的情况。 ... 尺寸:235 x 127 mm","pub_date":null,"crawl_date":null,"pub_timestamp":null,"crawl_timestamp":1789303876.0,"ref_id":"turn3search7"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn3search7","minimal_str":"RoboMaster 装甲模块 AM12 2019 (https://www.robomaster.com/zh-CN/products/components/detail/1461)\n【turn3search7】 [wordlim: 200] Crawled: 2 months ago; ","fetch_request":"{\"q\":\"site:robomaster.com AM03 小装甲模块 AM13 大装甲模块 尺寸 140 235 灯条 灯罩\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":125,"upsert_skip_copy":true,"result_type":"web","__internal":{"cot_search_result_score":6.982239842414856,"cot_search_result_score_cutoff":6.988004803657532}},"recipient":"all","channel":"analysis"},{"id":"2509ff98-71b6-46f2-920e-5a4f92647a6b","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://www.robomaster.com/zh-CN/products/components/detail/2600","domain":"www.robomaster.com","title":"RoboMaster 装甲模块 AM02 2020","text":"【turn3search8】 [wordlim: 200] Crawled: 2 months ago; RoboMaster装甲模块属于机器人裁判系统的伤害感知部分，可安装于机器人周围外侧，用于检测机器人被弹丸攻击及碰撞的情况。 ...   * #### RoboMaster 装甲模块 AM02&AM12 2020 使用说明书\n","snippet":"RoboMaster装甲模块属于机器人裁判系统的伤害感知部分，可安装于机器人周围外侧，用于检测机器人被弹丸攻击及碰撞的情况。 ...   * #### RoboMaster 装甲模块 AM02&AM12 2020 使用说明书","pub_date":null,"crawl_date":null,"pub_timestamp":null,"crawl_timestamp":1789970800.0,"ref_id":"turn3search8"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn3search8","minimal_str":"RoboMaster 装甲模块 AM02 2020 (https://www.robomaster.com/zh-CN/products/components/detail/2600)\n【turn3search8】 [wordlim: 200] Crawled: 2 months ago; ","fetch_request":"{\"q\":\"site:robomaster.com AM03 小装甲模块 AM13 大装甲模块 尺寸 140 235 灯条 灯罩\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":123,"upsert_skip_copy":true,"result_type":"web","__internal":{"cot_search_result_score":6.97990095615387,"cot_search_result_score_cutoff":6.988004803657532}},"recipient":"all","channel":"analysis"},{"id":"9969f8fb-4d8b-4e99-ae2d-03918a697498","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://bbs.robomaster.com/wiki/20204847/809872","domain":"bbs.robomaster.com","title":"RoboMaster 社区","text":"【turn3search9】 [wordlim: 200] Crawled: 5 days ago; V1.3.0  | 2026年2月9日  | RoboMaster 2026 机甲大师高校系列赛机器人制作规范手册V1.3.0（20260209）. pdf 大小：NaNMB 下载量：3360 立即预览 下载文件 ﻿\n","snippet":"V1.3.0  | 2026年2月9日  | RoboMaster 2026 机甲大师高校系列赛机器人制作规范手册V1.3.0（20260209）. pdf 大小：NaNMB 下载量：3360 立即预览 下载文件 ﻿","pub_date":null,"crawl_date":null,"pub_timestamp":null,"crawl_timestamp":1795073250.0,"ref_id":"turn3search9"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn3search9","minimal_str":"RoboMaster 社区 (https://bbs.robomaster.com/wiki/20204847/809872)\n【turn3search9】 [wordlim: 200] Crawled: 5 days ago; ","fetch_request":"{\"q\":\"site:robomaster.com 2026 机器人制作规范 图 大装甲模块 小装甲模块 尺寸图 灯条 AM03\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":121,"upsert_skip_copy":true,"result_type":"web","__internal":{"cot_search_result_score":6.977187991142273,"cot_search_result_score_cutoff":6.988004803657532}},"recipient":"all","channel":"analysis"},{"id":"d1cdd09c-eaa5-40fa-be04-a68bb963a7e6","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://www.robomaster.com/zh-CN/products/components/detail/1261","domain":"www.robomaster.com","title":"RoboMaster 装甲模块 AM02 2019","text":"【turn3search10】 [wordlim: 200] Crawled: 2 months ago; ### RoboMaster 装甲模块 AM02 2019 ... RoboMaster装甲模块属于机器人裁判系统的伤害感知部分，可安装于机器人周围外侧，用于检测机器人被弹丸攻击及碰撞的情况。 ... 尺寸:140 x 125 mm ... 更新于: 2019-03-18\n","snippet":"### RoboMaster 装甲模块 AM02 2019 ... RoboMaster装甲模块属于机器人裁判系统的伤害感知部分，可安装于机器人周围外侧，用于检测机器人被弹丸攻击及碰撞的情况。 ... 尺寸:140 x 125 mm ... 更新于: 2019-03-18","pub_date":null,"crawl_date":null,"pub_timestamp":null,"crawl_timestamp":1789905140.0,"ref_id":"turn3search10"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn3search10","minimal_str":"RoboMaster 装甲模块 AM02 2019 (https://www.robomaster.com/zh-CN/products/components/detail/1261)\n【turn3search10】 [wordlim: 200] Crawled: 2 months ago; ","fetch_request":"{\"q\":\"site:robomaster.com AM03 小装甲模块 AM13 大装甲模块 尺寸 140 235 灯条 灯罩\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":136,"upsert_skip_copy":true,"result_type":"web","__internal":{"cot_search_result_score":6.974306225776672,"cot_search_result_score_cutoff":6.988004803657532}},"recipient":"all","channel":"analysis"},{"id":"3167b12d-bb7f-4ec4-ad5d-7ba10551645b","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://bbs.robomaster.com/article/7213","domain":"bbs.robomaster.com","title":"〖RM2020 规则/技术答疑+步兵灯条模块安装〗-RoboMaster 社区","text":"【turn3search11】 [wordlim: 200] Published: 6.6 years ago; Crawled: 2 months ago; 〖RM2020 规则/技术答疑+步兵灯条模块安装〗 ... 制作规范手册 ... 灯条模块安装步骤的选装中提到灯条模块可以安装在机器人合适的位置上，是不是说明灯条模块可以不装在装甲板支架上。\n","snippet":"〖RM2020 规则/技术答疑+步兵灯条模块安装〗 ... 制作规范手册 ... 灯条模块安装步骤的选装中提到灯条模块可以安装在机器人合适的位置上，是不是说明灯条模块可以不装在装甲板支架上。","pub_date":null,"crawl_date":null,"pub_timestamp":1586044800.0,"crawl_timestamp":1790014179.0,"ref_id":"turn3search11"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn3search11","minimal_str":"〖RM2020 规则/技术答疑+步兵灯条模块安装〗-RoboMaster 社区 (https://bbs.robomaster.com/article/7213)\n【turn3search11】 [wordlim: 200] Published: 6.6 years ago; Crawled: 2 months ago; ","fetch_request":"{\"q\":\"site:robomaster.com 2026 机器人制作规范 图 大装甲模块 小装甲模块 尺寸图 灯条 AM03\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":146,"upsert_skip_copy":true,"result_type":"web","__internal":{"cot_search_result_score":6.914456844329834,"cot_search_result_score_cutoff":6.988004803657532}},"recipient":"all","channel":"analysis"},{"id":"3d46dd1d-e20d-4bca-b5ad-3734b4c3301c","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://www.robomaster.com/zh-CN/resource/pages/announcement/1423","domain":"www.robomaster.com","title":"公告","text":"【turn3search12】 [wordlim: 200] Published: 4.8 years ago; Crawled: last month; 提前借用  | 小装甲模块AM02  | 4  | 0  | 0  | 0  | 0  | 4  | 0  | 0  | 0\n提前借用  | 大装甲模块AM12  | 0  | 2  | 2  | 4  | 0  | 0  | 0  | 0  | 0 ... 提前借用  | 灯条模块LI01  | 1  | 1  | 1  | 1  | 0  | 1  | 0  | 0  | 0\n","snippet":"提前借用  | 小装甲模块AM02  | 4  | 0  | 0  | 0  | 0  | 4  | 0  | 0  | 0\n提前借用  | 大装甲模块AM12  | 0  | 2  | 2  | 4  | 0  | 0  | 0  | 0  | 0 ... 提前借用  | 灯条模块LI01  | 1  | 1  | 1  | 1  | 0  | 1  | 0  | 0  | 0","pub_date":null,"crawl_date":null,"pub_timestamp":1645660800.0,"crawl_timestamp":1790719172.0,"ref_id":"turn3search12"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn3search12","minimal_str":"公告 (https://www.robomaster.com/zh-CN/resource/pages/announcement/1423)\n【turn3search12】 [wordlim: 200] Published: 4.8 years ago; Crawled: last month; ","fetch_request":"{\"q\":\"site:robomaster.com AM03 小装甲模块 AM13 大装甲模块 尺寸 140 235 灯条 灯罩\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":206,"upsert_skip_copy":true,"result_type":"web","__internal":{"cot_search_result_score":6.906649470329285,"cot_search_result_score_cutoff":6.988004803657532}},"recipient":"all","channel":"analysis"},{"id":"7ea0d6a6-191c-4ee4-919d-4f6d539efee9","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://www.robomaster.com/zh-CN/resource/pages/announcement/1772","domain":"www.robomaster.com","title":"公告","text":"【turn3search13】 [wordlim: 200] Published: 2.0 years ago; Crawled: 4 weeks ago; （4）工程机器人相关项目，涉及工程机器人的取矿兑矿和抓取大资源岛矿石项目，更新内容为：①工程机器人初始状态要求；②各等级兑换槽点位要求；③更新了工程机器人抓取大资源岛矿石后的存放要求 ... 灯条模块安装区域（按照规范文件要求正确安装）  | 必做 ... 过程中，底盘功率限制在60W以内（若机器人设计了电容模块，则允许在初始阶段充满电容）  | 功能展示开始前，使用展示机器人硬件拓扑等方式，证明接线符合机器人制作规范，并证明功率记录方式的准确性，此过程可加速但不可剪辑。 ... 自动识别并跟随距离5米处旋转速度大于0.4转/秒的小装甲模块，连续发射50发弹丸击打小装甲模块，统计命中率并展示目标前后的血量差作为证明材料，过程中机器人可以移动但项目完成前不可触碰或者干涉机器人运行。\n","snippet":"（4）工程机器人相关项目，涉及工程机器人的取矿兑矿和抓取大资源岛矿石项目，更新内容为：①工程机器人初始状态要求；②各等级兑换槽点位要求；③更新了工程机器人抓取大资源岛矿石后的存放要求 ... 灯条模块安装区域（按照规范文件要求正确安装）  | 必做 ... 过程中，底盘功率限制在60W以内（若机器人设计了电容模块，则允许在初始阶段充满电容）  | 功能展示开始前，使用展示机器人硬件拓扑等方式，证明接线符合机器人制作规范，并证明功率记录方式的准确性，此过程可加速但不可剪辑。 ... 自动识别并跟随距离5米处旋转速度大于0.4转/秒的小装甲模块，连续发射50发弹丸击打小装甲模块，统计命中率并展示目标前后的血量差作为证明材料，过程中机器人可以移动但项目完成前不可触碰或者干涉机器人运行。","pub_date":null,"crawl_date":null,"pub_timestamp":1732838400.0,"crawl_timestamp":1793063501.0,"ref_id":"turn3search13"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn3search13","minimal_str":"公告 (https://www.robomaster.com/zh-CN/resource/pages/announcement/1772)\n【turn3search13】 [wordlim: 200] Published: 2.0 years ago; Crawled: 4 weeks ago; ","fetch_request":"{\"q\":\"site:robomaster.com 2026 机器人制作规范 图 大装甲模块 小装甲模块 尺寸图 灯条 AM03\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":294,"upsert_skip_copy":true,"result_type":"web","__internal":{"cot_search_result_score":6.9005186557769775,"cot_search_result_score_cutoff":6.988004803657532}},"recipient":"all","channel":"analysis"},{"id":"7da1bc57-3415-4a94-93ad-7b2656dc75d1","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://bbs.robomaster.com/article/22148?source=8","domain":"bbs.robomaster.com","title":"RM2024 工程机器人设计思路及案例分享-RoboMaster 社区","text":"【turn3search14】 [wordlim: 200] Published: 2.2 years ago; Crawled: 2 months ago; 弊端：存在在位配合，母件的任何修改都有可能导致该零件的草图或者特征崩溃，当大面积使用此方法后，整体的关系变得非常复杂，无法很快地通过配合关系定位出关键修改尺寸。 ... 图6 机械臂设计图 ... 将四块小装甲板，主控模块，灯条模块根据机器人制作规范放置在底盘上，并确定避震器的角度以及其固定方法。\n","snippet":"弊端：存在在位配合，母件的任何修改都有可能导致该零件的草图或者特征崩溃，当大面积使用此方法后，整体的关系变得非常复杂，无法很快地通过配合关系定位出关键修改尺寸。 ... 图6 机械臂设计图 ... 将四块小装甲板，主控模块，灯条模块根据机器人制作规范放置在底盘上，并确定避震器的角度以及其固定方法。","pub_date":null,"crawl_date":null,"pub_timestamp":1724976000.0,"crawl_timestamp":1789413045.0,"ref_id":"turn3search14"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn3search14","minimal_str":"RM2024 工程机器人设计思路及案例分享-RoboMaster 社区 (https://bbs.robomaster.com/article/22148?source=8)\n【turn3search14】 [wordlim: 200] Published: 2.2 years ago; Crawled: 2 months ago; ","fetch_request":"{\"q\":\"site:robomaster.com 2026 机器人制作规范 图 大装甲模块 小装甲模块 尺寸图 灯条 AM03\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":184,"upsert_skip_copy":true,"result_type":"web","__internal":{"cot_search_result_score":6.890169262886047,"cot_search_result_score_cutoff":6.988004803657532}},"recipient":"all","channel":"analysis"},{"id":"f31c6471-d778-481f-8ac5-b99908a5314a","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://www.robomaster.com/zh-CN/resource/pages/announcement/1772/","domain":"www.robomaster.com","title":"公告","text":"【turn3search15】 [wordlim: 200] Published: 2.0 years ago; Crawled: last month; 模拟激活小/大能量机关：击打处于旋转状态的小/大能量机关，统计每次能量机关装甲模块命中数 ... 过程中，底盘功率限制在70W以内（若机器人设计了电容模块，则允许在初始阶段充满电容）  | 功能展示开始前，使用展示机器人硬件拓扑等方式，证明接线符合机器人制作规范，并证明功率记录方式的准确性，此过程可加速但不可剪辑。 ... 正式阶段，机器人先平移2米以上的距离，然后保持底盘静止发射10发弹丸击打20米以外的大装甲模块或尺寸相同的目标，注意目标放置角度与相对地面高度需参考规则手册中基地顶部装甲设置。 ... 近距离辅助机位拍摄到的飞镖命中目标瞬间清晰截图（每命中一次截一张）  | 中期&完整  | 选做  | 16\n","snippet":"模拟激活小/大能量机关：击打处于旋转状态的小/大能量机关，统计每次能量机关装甲模块命中数 ... 过程中，底盘功率限制在70W以内（若机器人设计了电容模块，则允许在初始阶段充满电容）  | 功能展示开始前，使用展示机器人硬件拓扑等方式，证明接线符合机器人制作规范，并证明功率记录方式的准确性，此过程可加速但不可剪辑。 ... 正式阶段，机器人先平移2米以上的距离，然后保持底盘静止发射10发弹丸击打20米以外的大装甲模块或尺寸相同的目标，注意目标放置角度与相对地面高度需参考规则手册中基地顶部装甲设置。 ... 近距离辅助机位拍摄到的飞镖命中目标瞬间清晰截图（每命中一次截一张）  | 中期&完整  | 选做  | 16","pub_date":null,"crawl_date":null,"pub_timestamp":1732838400.0,"crawl_timestamp":1790815706.0,"ref_id":"turn3search15"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn3search15","minimal_str":"公告 (https://www.robomaster.com/zh-CN/resource/pages/announcement/1772/)\n【turn3search15】 [wordlim: 200] Published: 2.0 years ago; Crawled: last month; ","fetch_request":"{\"q\":\"site:robomaster.com 2026 机器人制作规范 图 大装甲模块 小装甲模块 尺寸图 灯条 AM03\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":287,"upsert_skip_copy":true,"result_type":"web","__internal":{"cot_search_result_score":6.874181151390076,"cot_search_result_score_cutoff":6.988004803657532}},"recipient":"all","channel":"analysis"},{"id":"ec5ed579-458a-46b3-92ba-29f86473255b","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://www.robomaster.com/zh-CN/resource/pages/announcement/988","domain":"www.robomaster.com","title":"公告","text":"【turn3search16】 [wordlim: 200] Published: 8.0 years ago; Crawled: 2 months ago; 其他支持  | 购买 AI 机器人后，可享受教育折扣购买比赛所需其它物资 Manifold 2的教育折扣为8折，其它产品为6折；  | ... 13  | RoboMaster TB47电池100W充电器AC线（中国）  | 1  | ... 20  | RoboMaster 裁判系统装甲模块AM02  | 4  | \n21  | RoboMaster 裁判系统装甲模块支撑架  | 8  | ... 23  | RoboMaster 裁判系统灯条模块LI01  | 1  |\n","snippet":"其他支持  | 购买 AI 机器人后，可享受教育折扣购买比赛所需其它物资 Manifold 2的教育折扣为8折，其它产品为6折；  | ... 13  | RoboMaster TB47电池100W充电器AC线（中国）  | 1  | ... 20  | RoboMaster 裁判系统装甲模块AM02  | 4  | \n21  | RoboMaster 裁判系统装甲模块支撑架  | 8  | ... 23  | RoboMaster 裁判系统灯条模块LI01  | 1  |","pub_date":null,"crawl_date":null,"pub_timestamp":1544572800.0,"crawl_timestamp":1788860201.0,"ref_id":"turn3search16"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn3search16","minimal_str":"公告 (https://www.robomaster.com/zh-CN/resource/pages/announcement/988)\n【turn3search16】 [wordlim: 200] Published: 8.0 years ago; Crawled: 2 months ago; ","fetch_request":"{\"q\":\"site:robomaster.com AM03 小装甲模块 AM13 大装甲模块 尺寸 140 235 灯条 灯罩\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":198,"upsert_skip_copy":true,"result_type":"web","__internal":{"cot_search_result_score":6.765933632850647,"cot_search_result_score_cutoff":6.988004803657532}},"recipient":"all","channel":"analysis"},{"id":"050000a4-5d7f-4f9a-b67c-0f0d3b520094","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://www.robomaster.com/zh-CN/resource/pages/activities/987","domain":"www.robomaster.com","title":"公告","text":"【turn3search17】 [wordlim: 200] Published: 8.0 years ago; Crawled: last month; 整个比赛过程能够安全的到达终点区域后，这样可以计20分；在整个比赛场中有两块装甲板，装甲板两侧有灯条，颜色为红色， 一红一蓝随机摆放，每次能够成功击打（每次比赛每块装甲板只能打击一次，多余打击不计分数）装甲板，将获得20分。整个比赛最多得分140分。 ...  初赛于10月13日-14日开展，采用裁判打分的的形式，参赛选手要进行不同功能模块的演示，裁判依据效果来打分，每一项满分5分，项目分别有巡线、打击目标靶、抓取得分块，总分15分。\n","snippet":"整个比赛过程能够安全的到达终点区域后，这样可以计20分；在整个比赛场中有两块装甲板，装甲板两侧有灯条，颜色为红色， 一红一蓝随机摆放，每次能够成功击打（每次比赛每块装甲板只能打击一次，多余打击不计分数）装甲板，将获得20分。整个比赛最多得分140分。 ...  初赛于10月13日-14日开展，采用裁判打分的的形式，参赛选手要进行不同功能模块的演示，裁判依据效果来打分，每一项满分5分，项目分别有巡线、打击目标靶、抓取得分块，总分15分。","pub_date":null,"crawl_date":null,"pub_timestamp":1544572800.0,"crawl_timestamp":1790666107.0,"ref_id":"turn3search17"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn3search17","minimal_str":"公告 (https://www.robomaster.com/zh-CN/resource/pages/activities/987)\n【turn3search17】 [wordlim: 200] Published: 8.0 years ago; Crawled: last month; ","fetch_request":"{\"q\":\"site:robomaster.com AM03 AM13  \\\"140\\\"  装甲 \\\"灯条\\\" 尺寸 参考图纸\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":230,"upsert_skip_copy":true,"result_type":"web","__internal":{"cot_search_result_score":6.5111212730407715,"cot_search_result_score_cutoff":6.988004803657532}},"recipient":"all","channel":"analysis"},{"id":"95b8dfc2-7e13-4fa0-9809-a2a5f2d0a396","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://bbs.robomaster.com/wiki/20204847/1969150","domain":"bbs.robomaster.com","title":"RoboMaster 社区","text":"【turn3view0】 [wordlim: 200] Crawled: today; Content type: text/html; Source: open({\"ref_id\":\"turn2search15\",\"lineno\":null}); Total lines: 27\nL0: 规则/资料中心 Rules/Resources Hub\nL1: \nL2: [Input: 根据关键词搜索]\nL3: \nL4: 首页\nL5: \nL6:   * 比赛规则 Rulebooks\nL7: \nL8:   * 赛事产品 Event Products\nL9: \nL10:   * 技术评审 Technical Assessment\nL11: \nL12:   * 品牌宣传包 Event Branding Kit\nL13: \nL14:   * 招商指引 Event Sponsorship Guide\nL15: \nL16:   * 培训体系 Learning Labs\nL17: \nL18:   * 语言版本说明 Notice on Language Support\nL19: \nL20:   * 参考文献\nL21: \nL22: 【0†网上有害信息举报专区†www.12377.cn】\nL23: \nL24: |\nL25: \nL26: 【1†备案号 粤ICP备2022092332号†beian.miit.gov.cn】\n","snippet":"Total lines: 27\n","pub_date":null,"crawl_date":null,"pub_timestamp":null,"crawl_timestamp":1795528000.197943,"ref_id":"turn3view0"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":null,"result_source":"browse_service","ref_id":"turn3view0","minimal_str":"RoboMaster 社区 (https://bbs.robomaster.com/wiki/20204847/1969150)\n【turn3view0】 [wordlim: 200] Crawled: today; Content type: text/html; Source: open({\"ref_id\":\"turn2search15\",\"lineno\":null}); ","n_tokens":305,"upsert_skip_copy":true,"result_type":"web"},"recipient":"all","channel":"analysis"},{"id":"11e933bd-4bb0-4a17-b76e-1ed8a485e32f","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://bbs.robomaster.com/wiki/20204847/809871?source=7","domain":"bbs.robomaster.com","title":"RoboMaster 社区","text":"【turn3view1】 [wordlim: 200] Crawled: today; Content type: text/html; Source: open({\"ref_id\":\"turn2search6\",\"lineno\":null}); Total lines: 27\nL0: 规则/资料中心 Rules/Resources Hub\nL1: \nL2: [Input: 根据关键词搜索]\nL3: \nL4: 首页\nL5: \nL6:   * 比赛规则 Rulebooks\nL7: \nL8:   * 赛事产品 Event Products\nL9: \nL10:   * 技术评审 Technical Assessment\nL11: \nL12:   * 品牌宣传包 Event Branding Kit\nL13: \nL14:   * 招商指引 Event Sponsorship Guide\nL15: \nL16:   * 培训体系 Learning Labs\nL17: \nL18:   * 语言版本说明 Notice on Language Support\nL19: \nL20:   * 参考文献\nL21: \nL22: 【0†网上有害信息举报专区†www.12377.cn】\nL23: \nL24: |\nL25: \nL26: 【1†备案号 粤ICP备2022092332号†beian.miit.gov.cn】\n","snippet":"Total lines: 27\n","pub_date":null,"crawl_date":null,"pub_timestamp":1756944000.0,"crawl_timestamp":1795507269.634416,"ref_id":"turn3view1"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":null,"result_source":"browse_service","ref_id":"turn3view1","minimal_str":"RoboMaster 社区 (https://bbs.robomaster.com/wiki/20204847/809871?source=7)\n【turn3view1】 [wordlim: 200] Crawled: today; Content type: text/html; Source: open({\"ref_id\":\"turn2search6\",\"lineno\":null}); ","n_tokens":308,"upsert_skip_copy":true,"result_type":"web"},"recipient":"all","channel":"analysis"}],"error":null,"_codex_apps":{"resource_uri":"/connector_openai_search_service/implicit_link::connector_openai_search_service/web_run"}}}
> ```
>
> <details><summary>Explored a search, a list</summary>
>
> - Listed files in `attachments`
> - Searched for `考核|\.pdf$`
>
> </details>
>
> MCP tool call
>
> codex_apps.search_service.web_run
>
> ```json
> {
>   "find": [
>     {
>       "pattern": "图 3-16 小装甲模块示意图",
>       "ref_id": "turn3search20"
>     }
>   ],
>   "response_length": "medium",
>   "system2_search_query": [
>     {
>       "q": "\"RoboMaster 2027\" \"小装甲模块外形\" 135 230 机器人制作规范 机甲大师 pdf"
>     },
>     {
>       "q": "\"RoboMaster 2026\" \"V2.0.0\" \"小装甲模块外形\" 135 230 robomaster pdf"
>     },
>     {
>       "q": "RoboMaster \"装甲模块\" \"灯条中心距\" 官方 135 230 55 56"
>     }
>   ]
> }
> ```
>
> ```text
> {"content":[{"type":"text","text":"rm-rules-kb/rm_knowledge/26/RoboMaster 2026 机甲大师高校系列赛机器人制作规范手册V2.0.0（20260626）.txt at master · striken-delta/rm-rules-kb · GitHub (https://github.com/striken-delta/rm-rules-kb/blob/master/rm_knowledge/26/RoboMaster%202026%20%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E9%AB%98%E6%A0%A1%E7%B3%BB%E5%88%97%E8%B5%9B%E6%9C%BA%E5%99%A8%E4%BA%BA%E5%88%B6%E4%BD%9C%E8%A7%84%E8%8C%83%E6%89%8B%E5%86%8CV2.0.0%EF%BC%8820260626%EF%BC%89.txt)\n【turn4search0】 [wordlim: 200] Published: 5 months ago; Crawled: 2 weeks ago; # RoboMaster 2026 机甲大师高校系列赛机器人制作规范手册V2.0.0（20260626）.txt ... RoboMaster 比赛为机器人赛事，宗旨是培养青年工程师人才，相关文件中可能涉及敏感用词、名称、操 ... 块或其它外观结构上粘贴形似装甲贴纸的图案。 ... 情况，在变形前、中、后机器人任意形态均不得超过最大伸展尺寸要求。 ... 2.4.6.2 视觉特征 ... 小装甲模块外形如图所示： ... 转接零件详细工程图见“附录1 17mm 测速模块转接零件工程图”，三维模型可从RoboMaster 官网的 ... 激光检测模块的下边缘90°、上边缘135°内，不得存在除其出线位置及其线材的任何遮挡，遮挡\n\n阅读提示\n\nRoboMaster 比赛为机器人赛事，宗旨是培养青年工程师人才，相关文件中可能涉及敏感用词、名称、操\n\n作、技术等内容，这些内容不反映任何现实中存在的技术或行动，也无意涉及任何特定的国家、组织或个\n\n人。本手册旨在阐述机器人比赛规则，不得用于RoboMaster 比赛以外的任何其他目的，不应被认为与真\n\n实事件或实体有任何关联。\n\n修改日志\n\n日期\n\n版本\n\n修改记录\n\n2026.06.26\n\nV2.0.0\n\n\n\n修订空中机器人检录规范，详见“2.4.4 空中机器人”\n\n\n\n修订工程机器人最大伸展尺寸测量说明，详见“表 2-7 工程机器人制作\n\n参数说明”\n\n\n\n修订机器人装甲模块高度差的相关要求，详见“3.6.1.3 机器人变形”\n\n\n\n修订超级电容管理模块安装的相关要求，详见“3.12.2 安装要求”\n\n\n\n修订激光检测模块安装的相关要求，详见“3.13 激光检测模块”\n\n\n\n修订激光产品的限制要求，详见“2.1.3 光学手段”\n\n-\n\n=== Page 37 ===\n\n36 © 2026 大疆 版权所有\n\n项目\n\n限制\n\n备注\n\n自定义控制器\n\n最大供电总容量（Wh）\n\n300\n\n-\n\n最大供电电压（V）\n\n30\n\n-\n\n发射机构\n\n1 个17mm 发射机构\n\n-\n\n最大重量（kg）\n\n25\n\n包含电池重量，但不包含裁判系统\n\n重量\n\n最大收纳尺寸（mm）\n\n机器人存在一种长、宽、高不大于\n\n600*600*600 的状态\n\n-\n\n最大伸展尺寸（mm）\n\n在任意情况下，机器人的长、宽、\n\n高不得大于800*800*800\n\n-\n\n裁判系统\n\n\n\n小装甲模块\n\n\n\n17mm 测速模块\n\n\n\n相机图传模块（发送端）\n\n\n\n场地交互模块\n\n\n\n定位模块\n\n\n\n主控模块\n\n\n\n电源管理模块\n\n\n\n灯条模块\n\n\n\n17mm 荧光弹丸充能装置\n\n\n\n超级电容管理模块\n\n重量为3.25kg\n\n2.4.4 空中机器人\n\nS99 空中机器人需具备持续飞行至少10 秒的功能，且参赛队伍在检录时须提供该机器人飞行的视频。视\n\n频需遵循以下规范：\n\n\n\n视频需全程能够明显看出所展示机器人为正在检录的机器人。\n\n=== Page 38 ===\n\n© 2026 大疆 版权所有 37\n\n\n\n视频需展示空中机器人飞行至少10 秒，并且包括视频拍摄时间、机器人与飞手同框照片等能够\n\n证明视频时效性与真实性的内容。\n\n\n\n视频需提前拍摄，比赛场馆不会提供专用的视频拍摄场所。\n\nS100\n\n空中机器人制作参数需符合以下要求：\n\n表 2-9 空中机器人制作参数说明\n\n\n[1] 航空转接线\n\n图 3-14 灯条模块接线示意图\n\n3.5.2 安装要求\n\n灯条模块的安装需满足以下要求：\n\nS145\n\n左右辅助灯条的连线需与地面平行。\n\n安装灯条模块时建议参考以下规范：至少从一个水平方向上下倾斜45°直视机器人时，可\n\n以完整看到主灯条和辅助灯条的状态，否则比赛过程中灯条灯效传递的信息可能会丢失、\n\n对异常情况的发现和处理可能会延误。\n\n3.6 装甲模块安装规范\n\n装甲模块需通过指定的装甲支撑架安装至机器人上。本赛季指定的装甲支撑架为装甲支撑架A 型。\n\nS146\n\n装甲支撑架可仅使用后部安装面或底部安装面安装在机器人底盘上。\n\n=== Page 68 ===\n\n© 2026 大疆 版权所有 67\n\nS147\n\n仅允许使用官方提供的装甲支撑架安装装甲模块，禁止修改或破坏装甲支撑架。\n\n指定装甲支撑架外形如下图所示：\n\n[1] 后部安装面\n\n[2] 底部安装面 [3] 装甲模块安装面\n\n[4] 电气连接触点 [5] JST-6-pin 接线端口\n\n图 3-15 指定装甲支撑架示意图\n\n小装甲模块外形如图所示：\n\n[1] 侧灯 [2] 顶部用M4 螺钉固定\n\n图 3-16 小装甲模块示意图\n\n=== Page 69 ===\n\n68 © 2026 大疆 版权所有\n\n\n--------------------------------------------------------------------------------\nRoboMaster 2026 机甲大师超级对抗赛比赛规则手册V1.1.0（20251225） | PDF (https://www.scribd.com/document/973091113/RoboMaster-2026-%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E8%B6%85%E7%BA%A7%E5%AF%B9%E6%8A%97%E8%B5%9B%E6%AF%94%E8%B5%9B%E8%A7%84%E5%88%99%E6%89%8B%E5%86%8CV1-1-0-20251225)\n【turn4search1】 [wordlim: 200] Published: 11 months ago; Crawled: today; ，调整了部分比赛机制，版本号为：V2.0.0 ...  调整基地、前哨站的装甲模块的形状和尺寸 ...  调整飞镖检测模块、基地装甲模块的攻击伤害机制\n2025.12.25 V1.1.0\n\n--------------------------------------------------------------------------------\n〖过程〗从20fps到80fps：RDKX5上的RoboMaster自瞄移植-电子产品世界论坛 (https://forum.eepw.com.cn/thread/401989/1)\n【turn4search2】 [wordlim: 200] Published: last month; Crawled: today; 我们先看了看有没有类似的开源方案，答案是有，就是RoboMaster-装甲板检测案例（https://forum.d-robotics.cc/t/topic/28335），这个开源办法里，作者和我们一样采用大恒相机，场景契合度非常高。 ... 但是，深圳大学2026模型在我们板端推理11ms（我们这版量化的实测值），这其实不太健康，只不过在我们的流水线下，它不是瓶颈，因此没有换参数量更小的模型。 ... 根因有两条，都在时间上：一是相机 SDK 默认按 FIFO（OldestFirst） 交付图像，我们消费不过来时队列会积压旧帧，读到的画面越来越旧；二是代码用帧到达本机的时刻当帧时间戳，再配当时最新的云台姿态——图像内容和姿态对不上，静止目标被解算成了运动目标，EKF 的速度、半径跟着乱，预测参考一起摆。 ... 2026 年 10 月 15 日，RoboMaster 2027 赛季的《机器人制作规范手册》V1.0.0 发布。 ... 「在 2027 赛季，裁判系统装甲模块受击面为点阵屏幕，受击面可以显示对应机器人编号或图案（具体样式后续更新）。」 ... 检测目标从\"灯条围出的矩形 + 中间的数字\"变成一块整面发光的屏，外形特征、边缘、亮度分布全变了；分类头更是直接失去意义——编号不再是印上去的字，而是屏上画出来的东西。\n\n--------------------------------------------------------------------------------\nRoboMaster 2026 机甲大师超级对抗赛比赛规则手册V1.4.0 | PDF (https://www.scribd.com/document/1048419844/RoboMaster-2026-%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E8%B6%85%E7%BA%A7%E5%AF%B9%E6%8A%97%E8%B5%9B%E6%AF%94%E8%B5%9B%E8%A7%84%E5%88%99%E6%89%8B%E5%86%8CV1-4-0)\n【turn4search3】 [wordlim: 200] Published: 8 months ago; Crawled: today; © 2026 大疆 版权所有 39 ... ## 其中飞镖检测模块的小装甲模块可检测飞镖和 42mm 弹丸的击打；飞镖检测传感器可检测飞镖触发装置 ... ## [1] 小装甲模块 [2] 飞镖检测传感器 [3] 飞镖引导灯\n\n--------------------------------------------------------------------------------\nRoboMaster 2026 机甲大师超级对抗赛比赛规则手册V1.0.0（20251021） | PDF (https://www.scribd.com/document/938098216/RoboMaster-2026-%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E8%B6%85%E7%BA%A7%E5%AF%B9%E6%8A%97%E8%B5%9B%E6%AF%94%E8%B5%9B%E8%A7%84%E5%88%99%E6%89%8B%E5%86%8CV1-0-0-20251021)\n【turn4search4】 [wordlim: 200] Published: 1.1 years ago; Crawled: today; ## [1] 大装甲模块 [2] 飞镖检测模块 ... ## 其中飞镖检测模块的小装甲模块可检测飞镖和 42mm 弹丸的击打；飞镖检测传感器可检测飞镖触发装置\n\n--------------------------------------------------------------------------------\n小装甲模块外形如图所示： (https://bbs-web-static.robomaster.com/715e2519e5384666a5d13edda17c6b831770696773838/RoboMaster%202026%20%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E9%AB%98%E6%A0%A1%E7%B3%BB%E5%88%97%E8%B5%9B%E6%9C%BA%E5%99%A8%E4%BA%BA%E5%88%B6%E4%BD%9C%E8%A7%84%E8%8C%83%E6%89%8B%E5%86%8CV1.3.0%EF%BC%8820260209%EF%BC%89.pdf)\n【turn4view0】 [wordlim: 200] Crawled: 9 months ago; Content type: application/pdf; Source: find({\"ref_id\":\"turn3search20\",\"pattern\":\"图 3-16 小装甲模块示意图\"}); Total lines: 3029\nL234: © 2026 大疆 版权所有  8\nL235: \nL236: 图 3-16 小装甲模块示意图 ........................................................................ 71\nL237: \nL238: 图 3-17 大装甲模块示意图 ........................................................................ 71\nL239: \nL240: 图 3-18 机器人坐标系示意图 .................................................................... 72\nL241: \nL242: 图 3-19 机器人不同底盘形态 X 轴示意图 .................................................. 72\nL243: \nL244: 图 3-20 装甲模块受力示意图 .................................................................... 73\nL245: 图 3-21 机器人保护示意图 ........................................................................ 74\nL246: \nL247: 图 3-22 底盘预留孔位 .............................................................................. 75\nL248: \nL249: 图 3-23 装甲支撑架安装示意图 ................................................................ 75\nL250: \nL251: 图 3-24 装甲模块安装示意图 .................................................................... 76\nL252: \nL253: 图 3-25 装甲模块连线示意图 .................................................................... 77\nL254: 图 3-26 装甲模块安装规范示意图 ............................................................ 77\nL255: \nL256: 图 3-27 英雄、步兵和哨兵机器人装甲模块禁止遮挡区域 .......................... 78\nL257: \nL258: 图 3-28 工程机器人装甲模块禁止遮挡区域 ................................................ 79\nL259: \nL260: 图 3-29 17mm 测速模块示意图 ................................................................ 80\nL261: \nL262: 图 3-30 42mm 测速模块示意图 ................................................................ 81\nL263: \nL264: 图 3-31 17mm 发射管示意图 .................................................................... 82\nL265: 图 3-32 测速模块安装示意图 .................................................................... 83\nL266: \nL267: 图 3-33 17mm 转接零件示意图 ................................................................ 83\nL268: \nL269: 图 3-34 17mm 转接零件固定方式示意图 .................................................. 84\nL270: \nL271: 图 3-35 17mm 短发射管安装示意图 ........................................................ 85\nL272: \nL273: 图 3-36 42mm 发射管示意图 .................................................................... 86\nL274: 图 3-37 测速模块安装示意图 .................................................................... 87\nL275: \nL276: 图 3-38 测速模块安装规范示意图 ............................................................ 88\nL277: \nL278: 图 3-39 场地交互模块示意图 .................................................................... 89\nL279: \nL280: 图 3-40 场地交互模块连线示意图 ............................................................ 89\nL281: \nL282: 9    © 2026 大疆 版权所有\nL283: \nL284: ROBOMASTER\nL285: 图 3-41 场地交互模块安装示意图 ............................................................ 90\nL286: 图 3-42 相机图传模块（发送端）示意图 .................................................... 91\nL287: 图 3-43 相机图传模块（发送端）安装示意图 .............................................. 92\nL288: 图 3-44 相机图传模块（发送端）禁止遮挡区域 ........................................ 93\nL289: 图 3-45 相机图传模块（接收端）示意图 .................................................... 93\nL290: 图 3-46 定位模块示意图 .............................................................................. 94\nL2278: <visual_element id=\"e1\">\nL2279: 小装甲模块示意图。左侧为正视图，顶部标注宽度 135；图中标注 [1] 指向侧灯。右侧为侧视图，标注 [2] 指向顶部固定位置，旁边有尺寸 125 和底部高度 38。\nL2280: </visual_element>\nL2281: \nL2282: [1] 侧灯　　[2] 顶部用 M4 螺钉固定\nL2283: \nL2284: 图 3-16 小装甲模块示意图\nL2285: \nL2286: 大装甲模块如图所示：\nL2287: \nL2288: <visual_element id=\"e2\">\nL2289: 大装甲模块示意图。左侧为正视图，顶部标注宽度 230；图中标注 [1] 指向侧灯。右侧为侧视图，标注 [2] 指向顶部固定位置，旁边有尺寸 127 和底部高度 38。\nL2290: </visual_element>\nL2291: \nL2292: [1] 侧灯　　[2] 顶部用 M4 螺钉固定\nL2293: \nL2294: 图 3-17 大装甲模块示意图\nL2295: \nL2296: S149　请勿对装甲模块进行任何修改或装饰。\nL2297: \nL2298: 71　© 2026 大疆 版权所有\nL2299: \nL2300: 3.6.1 通用规范\nL2301: \nL2302: 机器人底盘：承载机器人动力系统及其附属部件的机构；支撑机器人机体的机构。\nL2303: 机器人机体坐标系是标准的 X、Y、Z 笛卡尔坐标系，坐标原点为机器人的质量中心，根据地面机器人装甲模块安装要求，以机器人所使用的底盘构型理论上最大效率方向为该机器人的 X 轴和指向地心的 Z 轴正方向建立机器人坐标系。若特殊底盘构型（例：轮胎）存在多个最大效率方向，则可任选其中一个方向作为 X 轴，多种形态的底盘 X 轴定义参考下图：\nL2304: \nL2305: <visual_element id=\"e1\">\nL2306: 机器人坐标系示意图：一台四轮机器人底盘的线稿图，标出坐标方向箭头，左下为 Y+，下方为 Z+，右下为 X+。\nL2307: </visual_element>\nL2308: \nL2309: 图 3-18 机器人坐标系示意图\nL2310: \nL2311: <visual_element id=\"e2\">\nL2312: 机器人不同底盘形态 X 轴示意图：四个底盘形态示意图，分别在不同轮式/框架布局上用箭头标出 X 轴方向；左上为三角形底盘，右上为方形底盘，左下为矩形底盘，右下为窄长矩形底盘。\nL2313: </visual_element>\nL2314: \nL2315: 图 3-19 机器人不同底盘形态 X 轴示意图\nL2316: \nL2317: © 2026 大疆 版权所有 72\nL2318: \nL2319: 3.6.1.1 装甲模块安装\nL2346: ### 3.6.1.4 装甲模块保护\nL2347: \nL2348: S156  参赛队伍需为地面机器人设计保险杠，减少因装甲模块撞击而造成的伤害。\nL2349: \nL2350: S157  在水平地面上任意一侧紧靠竖直刚性平面时，装甲模块不能直接接触该刚性平面，如下图所示：\nL2351: \nL2352: <visual_element id=\"e1\">\nL2353: 示意图：机器人位于两侧竖直刚性平面之间，上下还有水平刚性平面；右侧有标注“[1]”的引线指向侧面刚性平面。图下注释为“[1] 墙”。\nL2354: </visual_element>\nL2355: \nL2356: 图 3-21 机器人保护示意图\nL2357: \nL2358: S158  除装甲支撑架外，任何结构禁止与装甲模块产生任何接触。\nL2359: \nL2360: © 2026 大疆 版权所有 74\nL2361: \nL2362: 3.6.2 安装步骤\nL2363: \nL2364: 地面机器人的装甲模块安装步骤相同。下面以步兵机器人装甲模块为例对安装步骤进行讲解。以下安装步骤仅使用装甲支撑架底部安装面为例。\nL2365: \nL2366: 1. 按照下图尺寸，在底盘预留 4 组安装孔位，每一块装甲模块对应一组安装孔，每一组的 4 个安装孔位的大小和相对位置均保持一致。\nL2367: <visual_element id=\"e1\">\nL2368: 底盘预留孔位示意图：不规则外形板件轮廓，顶部标注水平尺寸 95，孔径标注 Ø4.20，右上局部标注水平/垂直尺寸 25 和 10，右侧标注垂直尺寸 95；板件四周分布多组十字孔位。\nL2369: </visual_element>\nL2370: \nL2371: 图 3-22 底盘预留孔位\nL2372: \nL2373: 2. 每个装甲支撑架都需使用 2 颗 M4 螺钉固定至底盘上。安装完成后的效果如下图所示：\nL2374: \nL2375: <visual_element id=\"e2\">\nL2376: 装甲支撑架安装示意图：一台四轮机器人底盘的线稿透视图，中央有圆柱形机构，上方安装机械臂/支架结构，底盘四周可见多个装甲支撑架与轮组。\nL2377: </visual_element>\nL2378: \nL2379: 图 3-23 装甲支撑架安装示意图\nL2380: \nL2381: 75  © 2026 大疆 版权所有\nL2382: \nL2383: ROBO MASTER\nL2384: \nL2385: 3. 安装装甲模块至装甲支撑架，并使用 M4 螺钉固定。具体安装步骤如下：\nL2386: <visual_element id=\"e1\">\nL2387: 装甲模块安装示意图：一个装甲模块安装到装甲支撑架上的线稿示意，带有标注 [1]、[2]、[3]。 [2] 指向装甲模块上方外壳/顶面， [3] 指向上方卡扣位置， [1] 指向下方卡槽/底部卡扣位置。\nL2388: </visual_element>\nL2389: \nL2390: 图 3-24 装甲模块安装示意图\nL2391: \nL2392: 1) 将装甲模块下方卡槽装入装甲支撑架下方卡扣\nL2393: 2) 将装甲模块上方端面装入装甲支撑架上方卡扣\nL2394: 3) 装入紧固螺钉\nL2395: \nL2396: 4. 使用包装内提供的 6-pin 连接线串联各装甲模块至电源管理模块的装甲模块接口。装甲支撑架的 2 个 6-pin 接口均为等效接口。\nL2397: \nL2398: • 根据机器人自身情况合理连线，保证连接稳固，避免线材受损。\nL2399: • 连接时建议均分电源管理模块中两个 6-pin 接口上串联装甲模块的数量，以均分该接口的电流。\nL2400: \nL2401: © 2026 大疆 版权所有 76\nL2402: <visual_element id=\"e1\">\nL2403: Diagram of four armor modules connected to a central power management module labeled “[1]”. The central module is shown as a rectangular unit with multiple ports; four identical armor-module drawings are arranged around it (upper left, upper right, lower left, lower right) with connecting lines indicating wiring/connection paths. Label under the diagram: “[1] 电源管理模块”.\nL2404: </visual_element>\nL2405: \nL2406: 图 3-25 装甲模块连线示意图\nL2407: \nL2408: 3.6.3 安装要求\nL2409: \nL2410: S159 英雄、步兵和哨兵机器人的装甲模块受击面下边缘 105° 内、上边缘 120° 内、左、右边缘 145° 内不得被遮挡。\nL2411: <visual_element id=\"e2\">\n"}],"isError":false,"_meta":{"raw_messages":[{"id":"ee7ab00c-3aac-4ff3-bf05-bdb645dc8de5","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://github.com/striken-delta/rm-rules-kb/blob/master/rm_knowledge/26/RoboMaster%202026%20%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E9%AB%98%E6%A0%A1%E7%B3%BB%E5%88%97%E8%B5%9B%E6%9C%BA%E5%99%A8%E4%BA%BA%E5%88%B6%E4%BD%9C%E8%A7%84%E8%8C%83%E6%89%8B%E5%86%8CV2.0.0%EF%BC%8820260626%EF%BC%89.txt","domain":"github.com","title":"rm-rules-kb/rm_knowledge/26/RoboMaster 2026 机甲大师高校系列赛机器人制作规范手册V2.0.0（20260626）.txt at master · striken-delta/rm-rules-kb · GitHub","text":"【turn4search0】 [wordlim: 200] Published: 5 months ago; Crawled: 2 weeks ago; # RoboMaster 2026 机甲大师高校系列赛机器人制作规范手册V2.0.0（20260626）.txt ... RoboMaster 比赛为机器人赛事，宗旨是培养青年工程师人才，相关文件中可能涉及敏感用词、名称、操 ... 块或其它外观结构上粘贴形似装甲贴纸的图案。 ... 情况，在变形前、中、后机器人任意形态均不得超过最大伸展尺寸要求。 ... 2.4.6.2 视觉特征 ... 小装甲模块外形如图所示： ... 转接零件详细工程图见“附录1 17mm 测速模块转接零件工程图”，三维模型可从RoboMaster 官网的 ... 激光检测模块的下边缘90°、上边缘135°内，不得存在除其出线位置及其线材的任何遮挡，遮挡\n\n阅读提示\n\nRoboMaster 比赛为机器人赛事，宗旨是培养青年工程师人才，相关文件中可能涉及敏感用词、名称、操\n\n作、技术等内容，这些内容不反映任何现实中存在的技术或行动，也无意涉及任何特定的国家、组织或个\n\n人。本手册旨在阐述机器人比赛规则，不得用于RoboMaster 比赛以外的任何其他目的，不应被认为与真\n\n实事件或实体有任何关联。\n\n修改日志\n\n日期\n\n版本\n\n修改记录\n\n2026.06.26\n\nV2.0.0\n\n\n\n修订空中机器人检录规范，详见“2.4.4 空中机器人”\n\n\n\n修订工程机器人最大伸展尺寸测量说明，详见“表 2-7 工程机器人制作\n\n参数说明”\n\n\n\n修订机器人装甲模块高度差的相关要求，详见“3.6.1.3 机器人变形”\n\n\n\n修订超级电容管理模块安装的相关要求，详见“3.12.2 安装要求”\n\n\n\n修订激光检测模块安装的相关要求，详见“3.13 激光检测模块”\n\n\n\n修订激光产品的限制要求，详见“2.1.3 光学手段”\n\n-\n\n=== Page 37 ===\n\n36 © 2026 大疆 版权所有\n\n项目\n\n限制\n\n备注\n\n自定义控制器\n\n最大供电总容量（Wh）\n\n300\n\n-\n\n最大供电电压（V）\n\n30\n\n-\n\n发射机构\n\n1 个17mm 发射机构\n\n-\n\n最大重量（kg）\n\n25\n\n包含电池重量，但不包含裁判系统\n\n重量\n\n最大收纳尺寸（mm）\n\n机器人存在一种长、宽、高不大于\n\n600*600*600 的状态\n\n-\n\n最大伸展尺寸（mm）\n\n在任意情况下，机器人的长、宽、\n\n高不得大于800*800*800\n\n-\n\n裁判系统\n\n\n\n小装甲模块\n\n\n\n17mm 测速模块\n\n\n\n相机图传模块（发送端）\n\n\n\n场地交互模块\n\n\n\n定位模块\n\n\n\n主控模块\n\n\n\n电源管理模块\n\n\n\n灯条模块\n\n\n\n17mm 荧光弹丸充能装置\n\n\n\n超级电容管理模块\n\n重量为3.25kg\n\n2.4.4 空中机器人\n\nS99 空中机器人需具备持续飞行至少10 秒的功能，且参赛队伍在检录时须提供该机器人飞行的视频。视\n\n频需遵循以下规范：\n\n\n\n视频需全程能够明显看出所展示机器人为正在检录的机器人。\n\n=== Page 38 ===\n\n© 2026 大疆 版权所有 37\n\n\n\n视频需展示空中机器人飞行至少10 秒，并且包括视频拍摄时间、机器人与飞手同框照片等能够\n\n证明视频时效性与真实性的内容。\n\n\n\n视频需提前拍摄，比赛场馆不会提供专用的视频拍摄场所。\n\nS100\n\n空中机器人制作参数需符合以下要求：\n\n表 2-9 空中机器人制作参数说明\n\n\n[1] 航空转接线\n\n图 3-14 灯条模块接线示意图\n\n3.5.2 安装要求\n\n灯条模块的安装需满足以下要求：\n\nS145\n\n左右辅助灯条的连线需与地面平行。\n\n安装灯条模块时建议参考以下规范：至少从一个水平方向上下倾斜45°直视机器人时，可\n\n以完整看到主灯条和辅助灯条的状态，否则比赛过程中灯条灯效传递的信息可能会丢失、\n\n对异常情况的发现和处理可能会延误。\n\n3.6 装甲模块安装规范\n\n装甲模块需通过指定的装甲支撑架安装至机器人上。本赛季指定的装甲支撑架为装甲支撑架A 型。\n\nS146\n\n装甲支撑架可仅使用后部安装面或底部安装面安装在机器人底盘上。\n\n=== Page 68 ===\n\n© 2026 大疆 版权所有 67\n\nS147\n\n仅允许使用官方提供的装甲支撑架安装装甲模块，禁止修改或破坏装甲支撑架。\n\n指定装甲支撑架外形如下图所示：\n\n[1] 后部安装面\n\n[2] 底部安装面 [3] 装甲模块安装面\n\n[4] 电气连接触点 [5] JST-6-pin 接线端口\n\n图 3-15 指定装甲支撑架示意图\n\n小装甲模块外形如图所示：\n\n[1] 侧灯 [2] 顶部用M4 螺钉固定\n\n图 3-16 小装甲模块示意图\n\n=== Page 69 ===\n\n68 © 2026 大疆 版权所有\n\n","snippet":"# RoboMaster 2026 机甲大师高校系列赛机器人制作规范手册V2.0.0（20260626）.txt ... RoboMaster 比赛为机器人赛事，宗旨是培养青年工程师人才，相关文件中可能涉及敏感用词、名称、操 ... 块或其它外观结构上粘贴形似装甲贴纸的图案。 ... 情况，在变形前、中、后机器人任意形态均不得超过最大伸展尺寸要求。 ... 2.4.6.2 视觉特征 ... 小装甲模块外形如图所示： ... 转接零件详细工程图见“附录1 17mm 测速模块转接零件工程图”，三维模型可从RoboMaster 官网的 ... 激光检测模块的下边缘90°、上边缘135°内，不得存在除其出线位置及其线材的任何遮挡，遮挡","pub_date":null,"crawl_date":null,"pub_timestamp":1782432000.0,"crawl_timestamp":1794096506.0,"ref_id":"turn4search0"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"__internal":{"sonic_browser_tool":{"turn_index":1,"successful_turn_index":1,"execution_mode":"stateless","content":{"turn4search0":{"url":"https://github.com/striken-delta/rm-rules-kb/blob/master/rm_knowledge/26/RoboMaster%202026%20%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E9%AB%98%E6%A0%A1%E7%B3%BB%E5%88%97%E8%B5%9B%E6%9C%BA%E5%99%A8%E4%BA%BA%E5%88%B6%E4%BD%9C%E8%A7%84%E8%8C%83%E6%89%8B%E5%86%8CV2.0.0%EF%BC%8820260626%EF%BC%89.txt","result_type":"web","title":"rm-rules-kb/rm_knowledge/26/RoboMaster 2026 机甲大师高校系列赛机器人制作规范手册V2.0.0（20260626）.txt at master · striken-delta/rm-rules-kb · GitHub","ref_type":"search","content_type":null,"pub_date":1782432000.0,"source_name":"GitHub","anchor":"# RoboMaster 2026 机甲大师高校系列赛机器人制作规范手册V2.0.0（20260626）.txt ... RoboMaster 比赛为机器人赛事，宗旨是培养青年工程师人才，相关文件中可能涉及敏感用词、名称、操 ... 块或其它外观结构上粘贴形似装甲贴纸的图案。 ... 情况，在变形前、中、后机器人任意形态均不得超过最大伸展尺寸要求。 ... 2.4.6.2 视觉特征 ... 小装甲模块外形如图所示： ... 转接零件详细工程图见“附录1 17mm 测速模块转接零件工程图”，三维模型可从RoboMaster 官网的 ... 激光检测模块的下边缘90°、上边缘135°内，不得存在除其出线位置及其线材的任何遮挡，遮挡","anchor_type":"optional","lineno":null,"pageno":null,"height":null,"offset":null},"turn4search1":{"url":"https://www.scribd.com/document/973091113/RoboMaster-2026-%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E8%B6%85%E7%BA%A7%E5%AF%B9%E6%8A%97%E8%B5%9B%E6%AF%94%E8%B5%9B%E8%A7%84%E5%88%99%E6%89%8B%E5%86%8CV1-1-0-20251225","result_type":"web","title":"RoboMaster 2026 机甲大师超级对抗赛比赛规则手册V1.1.0（20251225） | PDF","ref_type":"search","content_type":null,"pub_date":1766620800.0,"source_name":"Scribd","anchor":"，调整了部分比赛机制，版本号为：V2.0.0 ...  调整基地、前哨站的装甲模块的形状和尺寸 ...  调整飞镖检测模块、基地装甲模块的攻击伤害机制\n2025.12.25 V1.1.0","anchor_type":"optional","lineno":null,"pageno":null,"height":null,"offset":null},"turn4search2":{"url":"https://forum.eepw.com.cn/thread/401989/1","result_type":"web","title":"〖过程〗从20fps到80fps：RDKX5上的RoboMaster自瞄移植-电子产品世界论坛","ref_type":"search","content_type":null,"pub_date":1792540800.0,"anchor":"我们先看了看有没有类似的开源方案，答案是有，就是RoboMaster-装甲板检测案例（https://forum.d-robotics.cc/t/topic/28335），这个开源办法里，作者和我们一样采用大恒相机，场景契合度非常高。 ... 但是，深圳大学2026模型在我们板端推理11ms（我们这版量化的实测值），这其实不太健康，只不过在我们的流水线下，它不是瓶颈，因此没有换参数量更小的模型。 ... 根因有两条，都在时间上：一是相机 SDK 默认按 FIFO（OldestFirst） 交付图像，我们消费不过来时队列会积压旧帧，读到的画面越来越旧；二是代码用帧到达本机的时刻当帧时间戳，再配当时最新的云台姿态——图像内容和姿态对不上，静止目标被解算成了运动目标，EKF 的速度、半径跟着乱，预测参考一起摆。 ... 2026 年 10 月 15 日，RoboMaster 2027 赛季的《机器人制作规范手册》V1.0.0 发布。 ... 「在 2027 赛季，裁判系统装甲模块受击面为点阵屏幕，受击面可以显示对应机器人编号或图案（具体样式后续更新）。」 ... 检测目标从\"灯条围出的矩形 + 中间的数字\"变成一块整面发光的屏，外形特征、边缘、亮度分布全变了；分类头更是直接失去意义——编号不再是印上去的字，而是屏上画出来的东西。","anchor_type":"optional","lineno":null,"pageno":null,"height":null,"offset":null},"turn4search3":{"url":"https://www.scribd.com/document/1048419844/RoboMaster-2026-%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E8%B6%85%E7%BA%A7%E5%AF%B9%E6%8A%97%E8%B5%9B%E6%AF%94%E8%B5%9B%E8%A7%84%E5%88%99%E6%89%8B%E5%86%8CV1-4-0","result_type":"web","title":"RoboMaster 2026 机甲大师超级对抗赛比赛规则手册V1.4.0 | PDF","ref_type":"search","content_type":null,"pub_date":1773878400.0,"source_name":"Scribd","anchor":"© 2026 大疆 版权所有 39 ... ## 其中飞镖检测模块的小装甲模块可检测飞镖和 42mm 弹丸的击打；飞镖检测传感器可检测飞镖触发装置 ... ## [1] 小装甲模块 [2] 飞镖检测传感器 [3] 飞镖引导灯","anchor_type":"optional","lineno":null,"pageno":null,"height":null,"offset":null},"turn4search4":{"url":"https://www.scribd.com/document/938098216/RoboMaster-2026-%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E8%B6%85%E7%BA%A7%E5%AF%B9%E6%8A%97%E8%B5%9B%E6%AF%94%E8%B5%9B%E8%A7%84%E5%88%99%E6%89%8B%E5%86%8C…4948 chars truncated…模组电源，专为高性能游戏与专业应用打造","anchor_type":"optional","lineno":null,"pageno":null,"height":null,"offset":null},"turn4search10":{"url":"https://news.youth.cn/gn/202311/t20231102_14883024.htm","result_type":"web","title":"第十八届“挑战杯”全国大学生课外学术科技作品竞赛授奖名单_新闻频道_中国青年网","ref_type":"search","content_type":null,"pub_date":1698883200.0,"anchor":"　　基于SLS成型技术的可控密度材料自适应结构——Topol科技赋能运动健康 东莞理工学院 ... 　　组合式智能水肥一体机 石河子大学 ... 　　修\"槽\"强\"芯\"—半导体晶圆倒角工具的微槽智能激光加工 湖南大学 ... 　　小目标快速准确可迁移智能检测算法 广东工业大学","anchor_type":"optional","lineno":null,"pageno":null,"height":null,"offset":null},"turn4search11":{"url":"https://news.mydrivers.com/blog/20200617.htm","result_type":"web","title":"新闻中心 ——驱动之家：您身边的电脑专家","ref_type":"search","content_type":null,"pub_date":1592352000.0,"anchor":"12+2供电模组设计，8+4Pin高强度供电接针，主接口覆有金属装甲，搭配超大散热鳍片和特质导热贴，6层PCB设计，配备AI智能超频、AI智能散热、AI智能网络三大华硕特有黑科技。 ... AURA SYNC神光同步，板载第二代可编程灯效接针。 ... 购买链接 TUF GAMING X570-PLUS(WI-FI)——硬派电竞装备 618仅售1379元 长期领先京东X570主板销量榜，14供电模组设计，搭配6层PCB设计及寿命长达6万小时的静音风扇，双M.2接口并配备厚实散热片，板载Intel无线网卡，引入DTS游戏音效定制技术，3种预设音效模式。","anchor_type":"optional","lineno":null,"pageno":null,"height":null,"offset":null},"turn4search12":{"url":"https://www.scribd.com/document/521625227/1624890093-2016","result_type":"web","title":"2016 | PDF","ref_type":"search","content_type":null,"pub_date":1459468800.0,"source_name":"Scribd","anchor":"此外，他们去年还试验栽了一些1×2寸、3×3寸，2×5寸和3×3×7寸的双行条栽","anchor_type":"optional","lineno":null,"pageno":null,"height":null,"offset":null},"turn4search13":{"url":"https://www.scribd.com/document/996170027/%E4%B8%AD%E5%9B%BD%E5%8C%96%E5%AD%A6%E5%A5%A5%E6%9E%97%E5%8C%B9%E5%85%8B-%E5%88%9D%E8%B5%9B-%E9%A2%98%E7%9B%AE%E5%90%88%E9%9B%86-1","result_type":"web","title":"中国化学奥林匹克 (初赛) 题目合集 | PDF","ref_type":"search","content_type":null,"pub_date":1642550400.0,"source_name":"Scribd","anchor":"主要原因是纤维素分子与离子液体中的什么结构之间形成了什么类型的键？ ... 第 17 届中国化学奥林匹克(初赛)试题","anchor_type":"optional","lineno":null,"pageno":null,"height":null,"offset":null},"turn4search14":{"url":"https://news.sina.com.cn/old1000/news1000_20060413.shtml","result_type":"web","title":"滚动_新闻中心_新浪网","ref_type":"search","content_type":null,"pub_date":1144886400.0,"anchor":"      * [科技] [4.13]例报 今日三大件市场价格略有变化 17:46 ...       * [影音] 资料图片：《加油！ ...       * [科技] 窄告新春促销受追捧 10台笔记本被抢一空 17:45","anchor_type":"optional","lineno":null,"pageno":null,"height":null,"offset":null},"turn4search15":{"url":"https://www.difangwenge.org/forum.php?extra=page%3D1&mobile=no&mod=viewthread&ordertype=1&tid=22544","result_type":"web","title":"文革与当代史研究网 - Powered by Discuz!","ref_type":"search","content_type":null,"pub_date":1711929600.0,"anchor":"5）对流窜边界之股散匪的会剿问题，各区可依照具体情况进行研究，提出对边沿区组织会剿的意见，不使匪有此剿彼窜，钻隙活动的余地。（","anchor_type":"optional","lineno":null,"pageno":null,"height":null,"offset":null},"turn4search16":{"url":"https://pdfcoffee.com/-6445-pdf-free.html","result_type":"web","title":"基础印尼语学习及印尼风俗文化介绍 - PDFCOFFEE.COM","ref_type":"search","content_type":null,"source_name":"pdfcoffee.com","anchor":"士兵：共分八级，即军士长、上士、一 级中士、二级中士、一级下士、二级下士、一等兵、二等兵。 ... （二）陆海空三军的兵力和装备 1.","anchor_type":"optional","lineno":null,"pageno":null,"height":null,"offset":null},"turn4search17":{"url":"https://rmrb.haitun.store/rmrb/1999-10-14","result_type":"web","title":"海豚时光瓶 人民日报，人民日报历史版，人民日报往期查看，人民日报免费阅读","ref_type":"search","content_type":null,"pub_date":939859200.0,"anchor":"第8版(体育)专栏：　　团体赛后表功臣　　本报记者许立群　　邢傲伟：头炮打得响　　17岁的邢傲伟是中国男队最年轻的选手。","anchor_type":"optional","lineno":null,"pageno":null,"height":null,"offset":null},"turn4view0":{"url":"https://bbs-web-static.robomaster.com/715e2519e5384666a5d13edda17c6b831770696773838/RoboMaster%202026%20%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E9%AB%98%E6%A0%A1%E7%B3%BB%E5%88%97%E8%B5%9B%E6%9C%BA%E5%99%A8%E4%BA%BA%E5%88%B6%E4%BD%9C%E8%A7%84%E8%8C%83%E6%89%8B%E5%86%8CV1.3.0%EF%BC%8820260209%EF%BC%89.pdf","result_type":"web-pdf","title":"小装甲模块外形如图所示：","ref_type":"view","internal_open":true,"content_type":"application/pdf","pub_date":1770696048.0,"anchor":"Total lines: 3029\n","anchor_type":"optional","lineno":null,"pageno":null,"height":null,"offset":null}},"link_urls":{"turn4view0":{}},"link_metadata":{"turn4search0":{},"turn4search1":{},"turn4search2":{},"turn4search3":{},"turn4search4":{},"turn4search5":{},"turn4search6":{},"turn4search7":{},"turn4search8":{},"turn4search9":{},"turn4search10":{},"turn4search11":{},"turn4search12":{},"turn4search13":{},"turn4search14":{},"turn4search15":{},"turn4search16":{},"turn4search17":{},"turn4view0":{}},"num_image_queries":0,"commerce_blocked_canvas":false,"image_group_shown":false,"elapsed_tokens":6088,"elapsed_queries":3,"post_parser_search_tool_key_counts":{"system2_search_query":3},"min_tokens":4096,"default_tokens":6144,"max_tokens":8192,"system1_tokens":null,"system2_tokens":null,"effective_min_tokens":4096,"effective_default_tokens":6144,"effective_max_tokens":8192,"n_tokens":6144,"num_product_queries":0,"product_queries":[],"product_lookup_keys_by_ref_id":{},"refid_randomizer_state":{}},"sonic_thread_id":null,"sonic_turn_index":1,"sonic_user_id":"user-A5e6NaNSGioTYxAaU2Pkm3qm","precise_location_metadata":null,"cot_search_result_score":6.999899864196777,"cot_search_result_score_cutoff":1.0443420000374317,"search_artifacts":{"fetched_images":[],"api_products":{"products":[]},"businesses":{"ref_id_to_result":{},"results_map":{},"fetches":[],"businesses":[],"diagnostics":[{"name":"diagnostic_summary","location":null,"description":"status=tool_output_no_response; tool_output=tool_output_no_response","cite":null,"ref_id":null}]},"search_costs":{"subagent_uncached_prompted_tokens":0,"subagent_generated_tokens":0,"labrador_cpu_seconds":3.4898754510000005,"ranker_prompted_tokens":487705,"ranker_prompted_tokens_by_model":{"sonic-re-fh-chunk-ev3-sx3":487705},"incomplete":false}},"tool_cost_info":{"arg_lens":{"system2_search_query":3,"find":1}}},"sonic_tool_info":{"all_tools_call":{}},"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn4search0","minimal_str":"rm-rules-kb/rm_knowledge/26/RoboMaster 2026 机甲大师高校系列赛机器人制作规范手册V2.0.0（20260626）.txt at master · striken-delta/rm-rules-kb · GitHub (https://github.com/striken-delta/rm-rules-kb/blob/master/rm_knowledge/26/RoboMaster%202026%20%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E9%AB%98%E6%A0%A1%E7%B3%BB%E5%88%97%E8%B5%9B%E6%9C%BA%E5%99%A8%E4%BA%BA%E5%88%B6%E4%BD%9C%E8%A7%84%E8%8C%83%E6%89%8B%E5%86%8CV2.0.0%EF%BC%8820260626%EF%BC%89.txt)\n【turn4search0】 [wordlim: 200] Published: 5 months ago; Crawled: 2 weeks ago; ","fetch_request":"{\"q\":\"\\\"RoboMaster 2026\\\" \\\"V2.0.0\\\" \\\"小装甲模块外形\\\" 135 230 robomaster pdf\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":1573,"upsert_skip_copy":true,"source_name":"GitHub","result_type":"web"},"recipient":"all","channel":"analysis"},{"id":"b63a952a-52c0-4300-865a-d0fd0d48fac1","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://www.scribd.com/document/973091113/RoboMaster-2026-%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E8%B6%85%E7%BA%A7%E5%AF%B9%E6%8A%97%E8%B5%9B%E6%AF%94%E8%B5%9B%E8%A7%84%E5%88%99%E6%89%8B%E5%86%8CV1-1-0-20251225","domain":"www.scribd.com","title":"RoboMaster 2026 机甲大师超级对抗赛比赛规则手册V1.1.0（20251225） | PDF","text":"【turn4search1】 [wordlim: 200] Published: 11 months ago; Crawled: today; ，调整了部分比赛机制，版本号为：V2.0.0 ...  调整基地、前哨站的装甲模块的形状和尺寸 ...  调整飞镖检测模块、基地装甲模块的攻击伤害机制\n2025.12.25 V1.1.0\n","snippet":"，调整了部分比赛机制，版本号为：V2.0.0 ...  调整基地、前哨站的装甲模块的形状和尺寸 ...  调整飞镖检测模块、基地装甲模块的攻击伤害机制\n2025.12.25 V1.1.0","pub_date":null,"crawl_date":null,"pub_timestamp":1766620800.0,"crawl_timestamp":1795459501.0,"ref_id":"turn4search1"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn4search1","minimal_str":"RoboMaster 2026 机甲大师超级对抗赛比赛规则手册V1.1.0（20251225） | PDF (https://www.scribd.com/document/973091113/RoboMaster-2026-%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E8%B6%85%E7%BA%A7%E5%AF%B9%E6%8A%97%E8%B5%9B%E6%AF%94%E8%B5%9B%E8%A7%84%E5%88%99%E6%89%8B%E5%86%8CV1-1-0-20251225)\n【turn4search1】 [wordlim: 200] Published: 11 months ago; Crawled: today; ","fetch_request":"{\"q\":\"\\\"RoboMaster 2026\\\" \\\"V2.0.0\\\" \\\"小装甲模块外形\\\" 135 230 robomaster pdf\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":264,"upsert_skip_copy":true,"source_name":"Scribd","result_type":"web","__internal":{"cot_search_result_score":6.99506938457489,"cot_search_result_score_cutoff":1.0443420000374317}},"recipient":"all","channel":"analysis"},{"id":"87ddcb84-ba7e-4fb5-bee8-128a3051e0be","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://forum.eepw.com.cn/thread/401989/1","domain":"forum.eepw.com.cn","title":"〖过程〗从20fps到80fps：RDKX5上的RoboMaster自瞄移植-电子产品世界论坛","text":"【turn4search2】 [wordlim: 200] Published: last month; Crawled: today; 我们先看了看有没有类似的开源方案，答案是有，就是RoboMaster-装甲板检测案例（https://forum.d-robotics.cc/t/topic/28335），这个开源办法里，作者和我们一样采用大恒相机，场景契合度非常高。 ... 但是，深圳大学2026模型在我们板端推理11ms（我们这版量化的实测值），这其实不太健康，只不过在我们的流水线下，它不是瓶颈，因此没有换参数量更小的模型。 ... 根因有两条，都在时间上：一是相机 SDK 默认按 FIFO（OldestFirst） 交付图像，我们消费不过来时队列会积压旧帧，读到的画面越来越旧；二是代码用帧到达本机的时刻当帧时间戳，再配当时最新的云台姿态——图像内容和姿态对不上，静止目标被解算成了运动目标，EKF 的速度、半径跟着乱，预测参考一起摆。 ... 2026 年 10 月 15 日，RoboMaster 2027 赛季的《机器人制作规范手册》V1.0.0 发布。 ... 「在 2027 赛季，裁判系统装甲模块受击面为点阵屏幕，受击面可以显示对应机器人编号或图案（具体样式后续更新）。」 ... 检测目标从\"灯条围出的矩形 + 中间的数字\"变成一块整面发光的屏，外形特征、边缘、亮度分布全变了；分类头更是直接失去意义——编号不再是印上去的字，而是屏上画出来的东西。\n","snippet":"我们先看了看有没有类似的开源方案，答案是有，就是RoboMaster-装甲板检测案例（https://forum.d-robotics.cc/t/topic/28335），这个开源办法里，作者和我们一样采用大恒相机，场景契合度非常高。 ... 但是，深圳大学2026模型在我们板端推理11ms（我们这版量化的实测值），这其实不太健康，只不过在我们的流水线下，它不是瓶颈，因此没有换参数量更小的模型。 ... 根因有两条，都在时间上：一是相机 SDK 默认按 FIFO（OldestFirst） 交付图像，我们消费不过来时队列会积压旧帧，读到的画面越来越旧；二是代码用帧到达本机的时刻当帧时间戳，再配当时最新的云台姿态——图像内容和姿态对不上，静止目标被解算成了运动目标，EKF 的速度、半径跟着乱，预测参考一起摆。 ... 2026 年 10 月 15 日，RoboMaster 2027 赛季的《机器人制作规范手册》V1.0.0 发布。 ... 「在 2027 赛季，裁判系统装甲模块受击面为点阵屏幕，受击面可以显示对应机器人编号或图案（具体样式后续更新）。」 ... 检测目标从\"灯条围出的矩形 + 中间的数字\"变成一块整面发光的屏，外形特征、边缘、亮度分布全变了；分类头更是直接失去意义——编号不再是印上去的字，而是屏上画出来的东西。","pub_date":null,"crawl_date":null,"pub_timestamp":1792540800.0,"crawl_timestamp":1795460827.0,"ref_id":"turn4search2"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn4search2","minimal_str":"〖过程〗从20fps到80fps：RDKX5上的RoboMaster自瞄移植-电子产品世界论坛 (https://forum.eepw.com.cn/thread/401989/1)\n【turn4search2】 [wordlim: 200] Published: last month; Crawled: today; ","fetch_request":"{\"q\":\"\\\"RoboMaster 2027\\\" \\\"小装甲模块外形\\\" 135 230 机器人制作规范 机甲大师 pdf\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":471,"upsert_skip_copy":true,"result_type":"web","__internal":{"cot_search_result_score":6.989267587661743,"cot_search_result_score_cutoff":1.0443420000374317}},"recipient":"all","channel":"analysis"},{"id":"03b33163-e1bb-4fce-ac90-af4ce8ee1ae1","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://www.scribd.com/document/1048419844/RoboMaster-2026-%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E8%B6%85%E7%BA%A7%E5%AF%B9%E6%8A%97%E8%B5%9B%E6%AF%94%E8%B5%9B%E8%A7%84%E5%88%99%E6%89%8B%E5%86%8CV1-4-0","domain":"www.scribd.com","title":"RoboMaster 2026 机甲大师超级对抗赛比赛规则手册V1.4.0 | PDF","text":"【turn4search3】 [wordlim: 200] Published: 8 months ago; Crawled: today; © 2026 大疆 版权所有 39 ... ## 其中飞镖检测模块的小装甲模块可检测飞镖和 42mm 弹丸的击打；飞镖检测传感器可检测飞镖触发装置 ... ## [1] 小装甲模块 [2] 飞镖检测传感器 [3] 飞镖引导灯\n","snippet":"© 2026 大疆 版权所有 39 ... ## 其中飞镖检测模块的小装甲模块可检测飞镖和 42mm 弹丸的击打；飞镖检测传感器可检测飞镖触发装置 ... ## [1] 小装甲模块 [2] 飞镖检测传感器 [3] 飞镖引导灯","pub_date":null,"crawl_date":null,"pub_timestamp":1773878400.0,"crawl_timestamp":1795462381.0,"ref_id":"turn4search3"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn4search3","minimal_str":"RoboMaster 2026 机甲大师超级对抗赛比赛规则手册V1.4.0 | PDF (https://www.scribd.com/document/1048419844/RoboMaster-2026-%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E8%B6%85%E7%BA%A7%E5%AF%B9%E6%8A%97%E8%B5%9B%E6%AF%94%E8%B5%9B%E8%A7%84%E5%88%99%E6%89%8B%E5%86%8CV1-4-0)\n【turn4search3】 [wordlim: 200] Published: 8 months ago; Crawled: today; ","fetch_request":"{\"q\":\"\\\"RoboMaster 2026\\\" \\\"V2.0.0\\\" \\\"小装甲模块外形\\\" 135 230 robomaster pdf\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":268,"upsert_skip_copy":true,"source_name":"Scribd","result_type":"web","__internal":{"cot_search_result_score":6.988888502120972,"cot_search_result_score_cutoff":1.0443420000374317}},"recipient":"all","channel":"analysis"},{"id":"4314f42f-878c-41d8-a5f8-5348bf212236","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://www.scribd.com/document/938098216/RoboMaster-2026-%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E8%B6%85%E7%BA%A7%E5%AF%B9%E6%8A%97%E8%B5%9B%E6%AF%94%E8%B5%9B%E8%A7%84%E5%88%99%E6%89%8B%E5%86%8CV1-0-0-20251021","domain":"www.scribd.com","title":"RoboMaster 2026 机甲大师超级对抗赛比赛规则手册V1.0.0（20251021） | PDF","text":"【turn4search4】 [wordlim: 200] Published: 1.1 years ago; Crawled: today; ## [1] 大装甲模块 [2] 飞镖检测模块 ... ## 其中飞镖检测模块的小装甲模块可检测飞镖和 42mm 弹丸的击打；飞镖检测传感器可检测飞镖触发装置\n","snippet":"## [1] 大装甲模块 [2] 飞镖检测模块 ... ## 其中飞镖检测模块的小装甲模块可检测飞镖和 42mm 弹丸的击打；飞镖检测传感器可检测飞镖触发装置","pub_date":null,"crawl_date":null,"pub_timestamp":1761004800.0,"crawl_timestamp":1795483446.0,"ref_id":"turn4search4"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn4search4","minimal_str":"RoboMaster 2026 机甲大师超级对抗赛比赛规则手册V1.0.0（20251021） | PDF (https://www.scribd.com/document/938098216/RoboMaster-2026-%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E8%B6%85%E7%BA%A7%E5%AF%B9%E6%8A%97%E8%B5%9B%E6%AF%94%E8%B5%9B%E8%A7%84%E5%88%99%E6%89%8B%E5%86%8CV1-0-0-20251021)\n【turn4search4】 [wordlim: 200] Published: 1.1 years ago; Crawled: today; ","fetch_request":"{\"q\":\"\\\"RoboMaster 2026\\\" \\\"V2.0.0\\\" \\\"小装甲模块外形\\\" 135 230 robomaster pdf\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":257,"upsert_skip_copy":true,"source_name":"Scribd","result_type":"web","__internal":{"cot_search_result_score":6.975717782974243,"cot_search_result_score_cutoff":1.0443420000374317}},"recipient":"all","channel":"analysis"},{"id":"b14338c9-a2cb-4d08-8584-47eef9238029","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://bbs-web-static.robomaster.com/715e2519e5384666a5d13edda17c6b831770696773838/RoboMaster%202026%20%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E9%AB%98%E6%A0%A1%E7%B3%BB%E5%88%97%E8%B5%9B%E6%9C%BA%E5%99%A8%E4%BA%BA%E5%88%B6%E4%BD%9C%E8%A7%84%E8%8C%83%E6%89%8B%E5%86%8CV1.3.0%EF%BC%8820260209%EF%BC%89.pdf","domain":"bbs-web-static.robomaster.com","title":"小装甲模块外形如图所示：","text":"【turn4view0】 [wordlim: 200] Crawled: 9 months ago; Content type: application/pdf; Source: find({\"ref_id\":\"turn3search20\",\"pattern\":\"图 3-16 小装甲模块示意图\"}); Total lines: 3029\nL234: © 2026 大疆 版权所有  8\nL235: \nL236: 图 3-16 小装甲模块示意图 ........................................................................ 71\nL237: \nL238: 图 3-17 大装甲模块示意图 ........................................................................ 71\nL239: \nL240: 图 3-18 机器人坐标系示意图 .................................................................... 72\nL241: \nL242: 图 3-19 机器人不同底盘形态 X 轴示意图 .................................................. 72\nL243: \nL244: 图 3-20 装甲模块受力示意图 .................................................................... 73\nL245: 图 3-21 机器人保护示意图 ........................................................................ 74\nL246: \nL247: 图 3-22 底盘预留孔位 .............................................................................. 75\nL248: \nL249: 图 3-23 装甲支撑架安装示意图 ................................................................ 75\nL250: \nL251: 图 3-24 装甲模块安装示意图 .................................................................... 76\nL252: \nL253: 图 3-25 装甲模块连线示意图 .................................................................... 77\nL254: 图 3-26 装甲模块安装规范示意图 ............................................................ 77\nL255: \nL256: 图 3-27 英雄、步兵和哨兵机器人装甲模块禁止遮挡区域 .......................... 78\nL257: \nL258: 图 3-28 工程机器人装甲模块禁止遮挡区域 ................................................ 79\nL259: \nL260: 图 3-29 17mm 测速模块示意图 ................................................................ 80\nL261: \nL262: 图 3-30 42mm 测速模块示意图 ................................................................ 81\nL263: \nL264: 图 3-31 17mm 发射管示意图 .................................................................... 82\nL265: 图 3-32 测速模块安装示意图 .................................................................... 83\nL266: \nL267: 图 3-33 17mm 转接零件示意图 ................................................................ 83\nL268: \nL269: 图 3-34 17mm 转接零件固定方式示意图 .................................................. 84\nL270: \nL271: 图 3-35 17mm 短发射管安装示意图 ........................................................ 85\nL272: \nL273: 图 3-36 42mm 发射管示意图 .................................................................... 86\nL274: 图 3-37 测速模块安装示意图 .................................................................... 87\nL275: \nL276: 图 3-38 测速模块安装规范示意图 ............................................................ 88\nL277: \nL278: 图 3-39 场地交互模块示意图 .................................................................... 89\nL279: \nL280: 图 3-40 场地交互模块连线示意图 ............................................................ 89\nL281: \nL282: 9    © 2026 大疆 版权所有\nL283: \nL284: ROBOMASTER\nL285: 图 3-41 场地交互模块安装示意图 ............................................................ 90\nL286: 图 3-42 相机图传模块（发送端）示意图 .................................................... 91\nL287: 图 3-43 相机图传模块（发送端）安装示意图 .............................................. 92\nL288: 图 3-44 相机图传模块（发送端）禁止遮挡区域 ........................................ 93\nL289: 图 3-45 相机图传模块（接收端）示意图 .................................................... 93\nL290: 图 3-46 定位模块示意图 .............................................................................. 94\nL2278: <visual_element id=\"e1\">\nL2279: 小装甲模块示意图。左侧为正视图，顶部标注宽度 135；图中标注 [1] 指向侧灯。右侧为侧视图，标注 [2] 指向顶部固定位置，旁边有尺寸 125 和底部高度 38。\nL2280: </visual_element>\nL2281: \nL2282: [1] 侧灯　　[2] 顶部用 M4 螺钉固定\nL2283: \nL2284: 图 3-16 小装甲模块示意图\nL2285: \nL2286: 大装甲模块如图所示：\nL2287: \nL2288: <visual_element id=\"e2\">\nL2289: 大装甲模块示意图。左侧为正视图，顶部标注宽度 230；图中标注 [1] 指向侧灯。右侧为侧视图，标注 [2] 指向顶部固定位置，旁边有尺寸 127 和底部高度 38。\nL2290: </visual_element>\nL2291: \nL2292: [1] 侧灯　　[2] 顶部用 M4 螺钉固定\nL2293: \nL2294: 图 3-17 大装甲模块示意图\nL2295: \nL2296: S149　请勿对装甲模块进行任何修改或装饰。\nL2297: \nL2298: 71　© 2026 大疆 版权所有\nL2299: \nL2300: 3.6.1 通用规范\nL2301: \nL2302: 机器人底盘：承载机器人动力系统及其附属部件的机构；支撑机器人机体的机构。\nL2303: 机器人机体坐标系是标准的 X、Y、Z 笛卡尔坐标系，坐标原点为机器人的质量中心，根据地面机器人装甲模块安装要求，以机器人所使用的底盘构型理论上最大效率方向为该机器人的 X 轴和指向地心的 Z 轴正方向建立机器人坐标系。若特殊底盘构型（例：轮胎）存在多个最大效率方向，则可任选其中一个方向作为 X 轴，多种形态的底盘 X 轴定义参考下图：\nL2304: \nL2305: <visual_element id=\"e1\">\nL2306: 机器人坐标系示意图：一台四轮机器人底盘的线稿图，标出坐标方向箭头，左下为 Y+，下方为 Z+，右下为 X+。\nL2307: </visual_element>\nL2308: \nL2309: 图 3-18 机器人坐标系示意图\nL2310: \nL2311: <visual_element id=\"e2\">\nL2312: 机器人不同底盘形态 X 轴示意图：四个底盘形态示意图，分别在不同轮式/框架布局上用箭头标出 X 轴方向；左上为三角形底盘，右上为方形底盘，左下为矩形底盘，右下为窄长矩形底盘。\nL2313: </visual_element>\nL2314: \nL2315: 图 3-19 机器人不同底盘形态 X 轴示意图\nL2316: \nL2317: © 2026 大疆 版权所有 72\nL2318: \nL2319: 3.6.1.1 装甲模块安装\nL2346: ### 3.6.1.4 装甲模块保护\nL2347: \nL2348: S156  参赛队伍需为地面机器人设计保险杠，减少因装甲模块撞击而造成的伤害。\nL2349: \nL2350: S157  在水平地面上任意一侧紧靠竖直刚性平面时，装甲模块不能直接接触该刚性平面，如下图所示：\nL2351: \nL2352: <visual_element id=\"e1\">\nL2353: 示意图：机器人位于两侧竖直刚性平面之间，上下还有水平刚性平面；右侧有标注“[1]”的引线指向侧面刚性平面。图下注释为“[1] 墙”。\nL2354: </visual_element>\nL2355: \nL2356: 图 3-21 机器人保护示意图\nL2357: \nL2358: S158  除装甲支撑架外，任何结构禁止与装甲模块产生任何接触。\nL2359: \nL2360: © 2026 大疆 版权所有 74\nL2361: \nL2362: 3.6.2 安装步骤\nL2363: \nL2364: 地面机器人的装甲模块安装步骤相同。下面以步兵机器人装甲模块为例对安装步骤进行讲解。以下安装步骤仅使用装甲支撑架底部安装面为例。\nL2365: \nL2366: 1. 按照下图尺寸，在底盘预留 4 组安装孔位，每一块装甲模块对应一组安装孔，每一组的 4 个安装孔位的大小和相对位置均保持一致。\nL2367: <visual_element id=\"e1\">\nL2368: 底盘预留孔位示意图：不规则外形板件轮廓，顶部标注水平尺寸 95，孔径标注 Ø4.20，右上局部标注水平/垂直尺寸 25 和 10，右侧标注垂直尺寸 95；板件四周分布多组十字孔位。\nL2369: </visual_element>\nL2370: \nL2371: 图 3-22 底盘预留孔位\nL2372: \nL2373: 2. 每个装甲支撑架都需使用 2 颗 M4 螺钉固定至底盘上。安装完成后的效果如下图所示：\nL2374: \nL2375: <visual_element id=\"e2\">\nL2376: 装甲支撑架安装示意图：一台四轮机器人底盘的线稿透视图，中央有圆柱形机构，上方安装机械臂/支架结构，底盘四周可见多个装甲支撑架与轮组。\nL2377: </visual_element>\nL2378: \nL2379: 图 3-23 装甲支撑架安装示意图\nL2380: \nL2381: 75  © 2026 大疆 版权所有\nL2382: \nL2383: ROBO MASTER\nL2384: \nL2385: 3. 安装装甲模块至装甲支撑架，并使用 M4 螺钉固定。具体安装步骤如下：\nL2386: <visual_element id=\"e1\">\nL2387: 装甲模块安装示意图：一个装甲模块安装到装甲支撑架上的线稿示意，带有标注 [1]、[2]、[3]。 [2] 指向装甲模块上方外壳/顶面， [3] 指向上方卡扣位置， [1] 指向下方卡槽/底部卡扣位置。\nL2388: </visual_element>\nL2389: \nL2390: 图 3-24 装甲模块安装示意图\nL2391: \nL2392: 1) 将装甲模块下方卡槽装入装甲支撑架下方卡扣\nL2393: 2) 将装甲模块上方端面装入装甲支撑架上方卡扣\nL2394: 3) 装入紧固螺钉\nL2395: \nL2396: 4. 使用包装内提供的 6-pin 连接线串联各装甲模块至电源管理模块的装甲模块接口。装甲支撑架的 2 个 6-pin 接口均为等效接口。\nL2397: \nL2398: • 根据机器人自身情况合理连线，保证连接稳固，避免线材受损。\nL2399: • 连接时建议均分电源管理模块中两个 6-pin 接口上串联装甲模块的数量，以均分该接口的电流。\nL2400: \nL2401: © 2026 大疆 版权所有 76\nL2402: <visual_element id=\"e1\">\nL2403: Diagram of four armor modules connected to a central power management module labeled “[1]”. The central module is shown as a rectangular unit with multiple ports; four identical armor-module drawings are arranged around it (upper left, upper right, lower left, lower right) with connecting lines indicating wiring/connection paths. Label under the diagram: “[1] 电源管理模块”.\nL2404: </visual_element>\nL2405: \nL2406: 图 3-25 装甲模块连线示意图\nL2407: \nL2408: 3.6.3 安装要求\nL2409: \nL2410: S159 英雄、步兵和哨兵机器人的装甲模块受击面下边缘 105° 内、上边缘 120° 内、左、右边缘 145° 内不得被遮挡。\nL2411: <visual_element id=\"e2\">\n","snippet":"Total lines: 3029\n","pub_date":null,"crawl_date":null,"pub_timestamp":1770696048.0,"crawl_timestamp":1771985450.0,"ref_id":"turn4view0"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":null,"result_source":"labrador","ref_id":"turn4view0","minimal_str":"小装甲模块外形如图所示： (https://bbs-web-static.robomaster.com/715e2519e5384666a5d13edda17c6b831770696773838/RoboMaster%202026%20%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E9%AB%98%E6%A0%A1%E7%B3%BB%E5%88%97%E8%B5%9B%E6%9C%BA%E5%99%A8%E4%BA%BA%E5%88%B6%E4%BD%9C%E8%A7%84%E8%8C%83%E6%89%8B%E5%86%8CV1.3.0%EF%BC%8820260209%EF%BC%89.pdf)\n【turn4view0】 [wordlim: 200] Crawled: 9 months ago; Content type: application/pdf; Source: find({\"ref_id\":\"turn3search20\",\"pattern\":\"图 3-16 小装甲模块示意图\"}); ","n_tokens":3255,"upsert_skip_copy":true,"result_type":"web-pdf"},"recipient":"all","channel":"analysis"}],"error":null,"_codex_apps":{"resource_uri":"/connector_openai_search_service/implicit_link::connector_openai_search_service/web_run"}}}
> ```
>
> - Ran `pdftotext -layout /workspace/attachments/f74e8fcb-cb5f-46c5-91cc-d300c8461ffd/视觉组最终考核.pdf - | rg -n -C 6 '235|120×125|灯条中'`
>
> MCP tool call
>
> codex_apps.search_service.web_run
>
> ```json
> {
>   "response_length": "short",
>   "screenshot": [
>     {
>       "pageno": 71,
>       "ref_id": "turn4view0"
>     }
>   ]
> }
> ```
>
> ```text
> 小装甲模块外形如图所示： (https://bbs-web-static.robomaster.com/715e2519e5384666a5d13edda17c6b831770696773838/RoboMaster%202026%20%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E9%AB%98%E6%A0%A1%E7%B3%BB%E5%88%97%E8%B5%9B%E6%9C%BA%E5%99%A8%E4%BA%BA%E5%88%B6%E4%BD%9C%E8%A7%84%E8%8C%83%E6%89%8B%E5%86%8CV1.3.0%EF%BC%8820260209%EF%BC%89.pdf)
> 【turn5view0】<<ImageDisplayed>>
> ```
>
> </details>
>
> 官网产品页的小板宽度是 140 mm，考核文档写的是 120 mm。我再核对官方图纸的标注位置，看看哪些数字能对应到你现在测的灯条。
>
> <details><summary>Ran a command</summary>
>
> - Ran `mkdir -p /workspace/work/armor-reference
> curl -fsSL --max-time 20 'https://bbs-web-static.robomaster.com/715e2519e5384666a5d13edda17c6b831770696773838/RoboMaster%202026%20%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E9%AB%98%E6%A0%A1%E7%B3%BB%E5%88%97%E8%B5%9B%E6%9C%BA%E5%99%A8%E4%BA%BA%E5%88%B6%E4%BD%9C%E8%A7%84%E8%8C%83%E6%89%8B%E5%86%8CV1.3.0%EF%BC%8820260209%EF%BC%89.pdf' -o /workspace/work/armor-reference/official.pdf && pdftoppm -f 72 -l 72 -r 120 -png -singlefile /workspace/work/armor-reference/official.pdf /workspace/work/armor-reference/page72`
>
> </details>
>
> Viewed an image
>
> <details><summary>Ran a command</summary>
>
> - Ran `pdftoppm -f 71 -l 71 -r 140 -png -singlefile /workspace/work/armor-reference/official.pdf /workspace/work/armor-reference/page71`
>
> </details>
>
> Viewed an image
> </details>

**第 2 节区分大小，可以先用图像里的灯条比例。实际毫米尺寸在第 3 节做位姿解算时才需要。** 你的代码已经算出了 `x_gap_ratio`，可以直接用它做第一版大小分类。

## 官网查到的尺寸

| 官方型号        | 产品页标注的尺寸 | 来源                                                         |
| --------------- | ---------------: | ------------------------------------------------------------ |
| AM02 小装甲模块 | **140 × 125 mm** | [RoboMaster AM02 产品页](https://www.robomaster.com/zh-CN/products/components/detail/2600) |
| AM12 大装甲模块 | **235 × 127 mm** | [RoboMaster AM12 产品页](https://www.robomaster.com/zh-CN/products/components/detail/2599) |

官方制作规范的正视图还标了**板体横向尺寸**，小板 **135 mm**、大板 **230 mm**。这两张图标出了侧灯的位置，没有单独给出发光区域的中心距和长度。你的考核文档第 3 节则列出小板 **120 × 125 mm**、大板 **235 × 127 mm**，并要求选用灯条端点时实测灯条中心距和长度。做位姿解算前，要先确定你选的是哪四个像素点，再给它们配上对应的实物尺寸。尤其是小板的 `120 mm` 和 `140 mm`，应按考核素材和选点定义核对。 [RoboMaster 制作规范第 71 页，图 3-16 和图 3-17](https://bbs-web-static.robomaster.com/715e2519e5384666a5d13edda17c6b831770696773838/RoboMaster%202026%20%E6%9C%BA%E7%94%B2%E5%A4%A7%E5%B8%88%E9%AB%98%E6%A0%A1%E7%B3%BB%E5%88%97%E8%B5%9B%E6%9C%BA%E5%99%A8%E4%BA%BA%E5%88%B6%E4%BD%9C%E8%A7%84%E8%8C%83%E6%89%8B%E5%86%8CV1.3.0%EF%BC%8820260209%EF%BC%89.pdf#page=71)

## 你这版怎么设计

1. **用 `x_gap_ratio` 分类。** 它等于「两根灯条中心的横向像素距离 ÷ 平均灯条像素长度」。同一块板离相机远一点时，分子和分母通常一起变小，所以这个比值比直接用黄框像素宽度更适合分类。
2. **用 1 号和 2 号的正确框定分界。** 各选几帧灯条完整、比较正对相机的画面。记下 **2 号小板的最大 `x`** 和 **1 号大板的最小 `x`**。如果两者之间有空档，就取中点作为第一版分界，放进 YAML，再在黄框旁标 `SMALL` 或 `LARGE`。之后用没参与定阈值的画面验证，尤其看看 1 号侧转后会不会被判成小板。
3. **把大小分界和错框上限分开。** 大小分界回答「已经配对的这一块是什么尺寸」。`max_x_gap_ratio` 回答「这两根灯条离得是否过远」。用**正确的小板和大板**定大小分界，再用**1 号正确框和错框**判断要不要收紧间距上限。

现在先读 **1 号大板和 2 号小板的正确框 `x`**。有了这两组读数，就能定出一个适合你这批录像的分界值。

> 我的电脑重启了，请你帮我整理一下开机后工作环境设置的代码，包括创建容器，用xhost给显示权限、运行bag、roslunch package

电脑重启后，**先启动原来的 `ros_noetic_env` 容器**。之前的源码、配置和 bag 都在宿主机的 `~/ros_ws` 里，容器启动后继续通过 `/root/ros_ws` 访问它们。

## 1. 在 Ubuntu 宿主机启动容器

先查容器是否还在：

```bash
docker ps -a --filter name=ros_noetic_env
```

如果能看到 `ros_noetic_env`，执行：

```bash
docker start ros_noetic_env
```

如果列表里没有这个容器，再用下面的命令创建。第一个挂载共享你的项目和 bag，第二个挂载让 rqt 能连接宿主机的图形显示服务。

```bash
docker run -dit --name ros_noetic_env \
  --mount "type=bind,source=$HOME/ros_ws,target=/root/ros_ws" \
  --mount type=bind,source=/tmp/.X11-unix,target=/tmp/.X11-unix,readonly \
  --workdir /root/ros_ws \
  osrf/ros:noetic-desktop-full bash
```

然后用登录桌面的 **`nick` 用户**，在**宿主机终端**执行图形授权：

```bash
xhost +SI:localuser:root
```

## 2. 分三个终端启动 ROS、bag 和识别节点

每开一个新的宿主机终端，先用下面这条命令进入同一个容器：

```bash
docker exec -it ros_noetic_env bash
```

**终端 1 · 在容器内启动 ROS Master**

```bash
source /opt/ros/noetic/setup.bash
roscore
```

让它保持运行。这样你调完 YAML 时，可以单独重启识别节点。

**终端 2 · 在容器内回放 bag**

```bash
source /opt/ros/noetic/setup.bash
rosparam set /use_sim_time true
rosbag play --clock -l /root/ros_ws/bags/blue_1.bag \
  --topics /hk_camera/image_raw/compressed /hk_camera/camera_info
```

要测试红色，就把上面的 bag 路径换成 `"/root/ros_ws/bags/red_1&3.bag"`。路径里的 `&` 要用引号包住。

**终端 3 · 在容器内启动 `ft_detector`**

```bash
cd /root/ros_ws/catkin_ws
source devel/setup.bash
roslaunch ft_detector blue_mask.launch
```

`ft_detector` 是包名，`blue_mask.launch` 是启动文件。它会加载你现在的红蓝阈值和配对参数。如果改了 `.cpp`，就在这个工作区先执行 `catkin_make`，编译成功后再启动。

## 3. 打开 rqt 看识别结果

另开一个**宿主机终端**，把当前桌面的 `DISPLAY` 传给容器：

```bash
docker exec -it -e DISPLAY="$DISPLAY" ros_noetic_env bash
```

进入后执行：

```bash
source /opt/ros/noetic/setup.bash
rosrun rqt_image_view rqt_image_view
```

在 rqt 下拉框里选 **`/ft/debug/image`**。看到回放画面和灯条轮廓、配对框，就恢复到重启前的工作状态了。需要停在某一帧时，切到 **bag 回放终端**按空格。

> 配置好了，现在先跟你核对一下进度，昨天加完角度限制后，我和你的沟通都是偏向于了解学习，还没有推进，我现在需要解决的问题有两个，一是错框依然存在，二是装甲板大小识别，关于问题一，大装甲板才会错判，但我们目前大小装甲板是用相同的参数判断对吧，我发现图像里，大装甲板侧身时两块装甲板相邻的两个灯条看起来距离很小，跟小装甲板一样，这时候会发生错框，现在可以调x和y，但我觉得先把问题二解决了能更好辅助解决问题一

**进度对得上。** 红蓝识别已经跑通，最后一次改动是加角度差限制和处理共用灯条的候选对。**大板和小板目前都用同一组 `light_pair` 参数配对，程序还没有输出大小标签。**

**先做大小识别，这个顺序合理。** 你发现的现象也说明了它能帮到哪一步：大板侧转时，不同板的两根相邻灯条可能刚好有一个「像小板」的 `x`。加上大小标签后，你能验证错框是否真的落入小板的区间。**如果它和正常小板的 `x`、`y` 都重叠，仅靠收紧这两个阈值，很难筛掉错框又保住你现在识别得很好的 2 号板。** 所以先测，再决定要不要调。

## 这次先把 `x`、`y` 和大小标签接到黄框上

在 `main()` 里，放到 `on_image` 定义前：

```cpp
double armor_size_threshold = 0.0;
const bool has_armor_size_threshold =
    private_node.getParam("armor_size_threshold", armor_size_threshold);
```

在 `on_image` 的捕获列表 `[...]` 末尾加上 `, &armor_size_threshold, &has_armor_size_threshold`。这样第一次运行可以先显示读数，等你在 YAML 里填入分界值，再显示大小标签。

在配对代码里，把原来那行 `std::vector<std::pair<...>> candidate_pairs;` 换成下面这段。前两个字段仍然是灯条下标，后两个字段把已经算过的比例带到画框的地方。

```cpp
struct CandidatePair {
  std::size_t first;
  std::size_t second;
  double x_gap_ratio;
  double y_offset_ratio;
};

std::vector<CandidatePair> candidate_pairs;
```

把 `candidate_pairs.emplace_back(i, j);` 换成：

```cpp
candidate_pairs.push_back({i, j, x_gap_ratio, y_offset_ratio});
```

最后，在画黄框的 `cv::rectangle(...)` **正下方**加：

```cpp
std::string label = cv::format("x=%.2f y=%.2f", pair.x_gap_ratio,
                              pair.y_offset_ratio);
if (has_armor_size_threshold) {
  label += pair.x_gap_ratio >= armor_size_threshold ? " LARGE" : " SMALL";
}

cv::putText(debug_image, label,
            cv::Point(std::max(0, pair_box.x), std::max(16, pair_box.y - 4)),
            cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(0, 255, 255), 1);
```

## 用录像定分界

重新编译、启动后，暂停几帧，记下三组读数：

- **2 号小板正确框**的 `x`。
- **1 号大板正确框**的 `x`，先挑比较正对相机的画面。
- **1 号侧转时的错框**的 `x` 和 `y`。这组用来复查错配。

如果**小板最大的 `x` 小于大板最小的 `x`**，就在两者之间取中点，把 `armor_size_threshold` 作为顶格参数加到 YAML 里，重启 launch。第一轮验收是 **2 号正确框标 `SMALL`，1 号正对时的正确框标 `LARGE`**。再单独回放 1 号侧转的那几帧，看是**正确的大板框在侧转时被标小了**，还是**跨了两块板的错框被标成小板**。这两种现象需要不同的修法，画出读数后就能分清。

> &#x20;std::vector\<std::pair\<std::size_t, std::size_t>> candidate_pairs;\
> &#x20; std::vector\<int> pair_counts(light_candidates.size(), 0);这里第二行代码是什么，不用改吗

**第二行还需要。** 它给每根候选灯条准备一个计数器，用来判断有没有多个配对在争用同一根灯条。

```cpp
std::vector<int> pair_counts(light_candidates.size(), 0);
```

这里的两个参数分别是「建多少个元素」和「每个元素初始是多少」。如果这一帧有 3 根候选灯条，就会创建 `[0, 0, 0]`。如果第 0 根分别和第 1、2 根通过了配对条件，计数就变成 `[2, 1, 1]`。第 0 根有两个可能的搭档，按当前规则，这两个有歧义的框都会跳过。

所以**替换第一行**，编辑后这部分是：

```cpp
struct CandidatePair {
  std::size_t first;
  std::size_t second;
  double x_gap_ratio;
  double y_offset_ratio;
};

std::vector<CandidatePair> candidate_pairs;
std::vector<int> pair_counts(light_candidates.size(), 0);
```

`candidate_pairs` 记录**具体有哪些配对及其 x、y 比例**，`pair_counts` 记录**每根灯条参与了几个配对**。

> candidate_pairs.emplace_back(i, j);\
> &#x20;     ++pair_counts[i];\
> &#x20;     ++pair_counts[j];第一行换掉，后面的两个++还要吗，有其他地方用到吗

**两个 `++` 都要保留。** 这三行改完是这样：

```cpp
candidate_pairs.push_back({i, j, x_gap_ratio, y_offset_ratio});
++pair_counts[i];
++pair_counts[j];
```

第一行保存这对灯条的下标和比例。后面两行分别给灯条 `i` 和灯条 `j` 的**配对次数**加 `1`。

这些计数在**后面画黄框的 `for` 循环**里用到：

```cpp
if (pair_counts[i] != 1 || pair_counts[j] != 1) {
  continue;
}
```

只有两根灯条都恰好有一个候选搭档，才会画框。如果删掉两个 `++`，计数就一直是 `0`，所有黄框都会被跳过。

> for (const auto& pair : candidate_pairs) {\
> &#x20;   const std::size_t i = pair.first;\
> &#x20;   const std::size_t j = pair.second;\
> &#x20;   if (pair_counts[i] != 1 || pair_counts[j] != 1) {\
> &#x20;     continue;\
> &#x20;   }\
> \
> &#x20;   const cv::Rect pair_box = light_candidates[i].boundingRect() |\
> &#x20;                           light_candidates[j].boundingRect();\
> &#x20;   cv::rectangle(debug_image, pair_box, cv::Scalar(0, 255, 255), 2);\
> &#x20;  }这里最后在rectangle后面加的代码，是不是也得放for循环里

对，**放在这个 `for` 循环里面，紧接 `cv::rectangle(...)` 后面、最后一个 `}` 前面**。也就是画完当前的黄框，马上给这个框写上它自己的标签。

```cpp
  cv::rectangle(debug_image, pair_box, cv::Scalar(0, 255, 255), 2);

  std::string label = cv::format("x=%.2f y=%.2f", pair.x_gap_ratio,
                                pair.y_offset_ratio);
  if (has_armor_size_threshold) {
    label += pair.x_gap_ratio >= armor_size_threshold ? " LARGE" : " SMALL";
  }

  cv::putText(debug_image, label,
              cv::Point(std::max(0, pair_box.x), std::max(16, pair_box.y - 4)),
              cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(0, 255, 255), 1);
}  // 这里才结束 for 循环
```

`pair` 提供**当前这一对**的 `x`、`y`，`pair_box` 提供**当前这个框**的位置。它们的作用域都在循环内，所以标签也在同一次循环里画。

> 正对时正确读数：1.大装甲板(x=4.89.，y=0.05) 2.小装甲板（x=2.61,y=0.00)  侧身时大装甲板错框： 1.（x=1.97,y=0.42）2.(x=1.07,y=0.47) 3.(x=3.09,y=0.32) 4.(x=5.22,y=0.19) 5.(x=4.88,y=0.36)，我估计了一下，小装甲板正确识别x大概在2.40-3.00区间，但不知道为什么小装甲板侧身且正确识别时反而有些x到达5.00左右，而大装甲板x大概在4.50-5.10左右，最高不超过5.20, 而看错框的xy可以看到，主要出在y上，y给的余量太多了，基本0.19以上就是错框，按照宁可漏检的要求，我觉得这项检测要求应该降低

**你的判断有道理。这轮先把 `max_y_offset_ratio` 从 `0.50` 降到 `0.18`，只改这一项。** 你记录的 5 个错框，`y` 都在 `0.19～0.47`，而两个正对的正确框分别是 `0.05` 和 `0.00`。相比之下，错框的 `x` 有大有小，还和正常大板重叠，所以先调 `y` 更有依据。

在 `blue_hsv.yaml` 的 `light_pair` 下改成：

```yaml
  max_y_offset_ratio: 0.18
```

`0.18` 表示两根灯条中心的上下偏移最多是**平均灯条长度的 18%**。保存并重启 launch 后，先回放那 5 个错框，再专门看几帧**侧身但原本框对了**的大小装甲板。`0.18` 能挡住已记录的 5 个错框，但你目前只记了正对时正确框的 `y`。如果侧身时的正确框也明显减少，可以试着放宽到 `0.22`，接受 `y=0.19` 那个错框暂时留下。

**小板侧身时 `x` 到 `5.00`，先看绿轮廓有没有只圈住灯条的一截。** `x` 是横向中心距除以平均灯条长度。如果程序只圈到了两根灯条各自的一小截，分母变小，`x` 就会变大。比如中心距同样是 `60` 像素，平均灯条长度从 `24` 变成 `12` 像素，`x` 就会从 `2.5` 变成 `5.0`。这是一个可以在暂停帧里核对的原因。

**大小分类可以用 `3.75` 做第一版调试分界**，它是小板上沿 `3.00` 和大板下沿 `4.50` 的中点。先用它验证灯条完整、比较正对的画面。你已经观察到侧身小板的 `x` 会进入大板区间，所以这一步以**先复查 `y` 筛选、再看高 `x` 的小板轮廓是否完整**为顺序。

> 感觉y调太小了，现在侧身转过来时识别不出来，只有正正对着才可以

**`0.18` 卡得太紧了，先放宽到 `0.30`。** 上次选 `0.18` 时，我们只有正对画面的正确框读数。现在回放结果说明，有些侧身时的正确配对也被筛掉了。

把 YAML 里的 `light_pair` 参数改成下面这样，保存后重启 `blue_mask.launch`。

```yaml
  max_y_offset_ratio: 0.30
```

按你之前记下的读数，`0.30` 仍会挡住 `y=0.32、0.36、0.42、0.47` 的四个错框。`y=0.19` 的那一帧还会通过这一项检查。**这次优先看原本能框对的侧身画面有没有恢复**，再回看几个典型错框。

如果 `0.30` 还是会丢掉很多正确框，就临时恢复 `0.50`，暂停在几帧**侧身但框对了**的画面，记下黄框旁的 `y`。正式上限根据这些正确读数来定，留一点余量。如果正确框和错框的 `y` 重叠，就选一个能保住大多数清楚侧身画面的值，再用其他条件处理剩下的错框。

> 我决定现在可以了，就先这样，但我有个问题，现在图像上装甲板是在原地陀螺转，但在实际识别时装甲板和主机到镜头的距离也是不断变化的，那xy又得重新设计，我们现在的代码是不是做不到这点？（我只是先问一下，目前还是应该以推进作业为主）

**距离变化本身不用重新设计 `x`、`y`。** 你现在算的是**图像里的比例**：两根灯条中心的横向或纵向像素距离，除以平均灯条长度。装甲板变远时，只要姿态差不多、两根灯条也都看得完整，这些像素尺寸通常会一起缩小。

比如近处两灯横向相距 `100 px`，平均长 `25 px`，那么 `x = 4`。远一点后，它们分别缩到 `50 px` 和 `12.5 px`，`x` 还是 `4`。`y` 也是同样的道理。

真正容易影响结果的是**太远时灯条只剩几个像素**，绿色轮廓可能断开，或被固定的 `min_contour_area` 筛掉。**侧转**也会改变画面中的比例，因为横向间距和灯条长度可能缩小得不一样。你之前看到小板侧身时 `x` 变大，就值得从这两种现象去排查。我们目前验证的是已有录像，前后移动时能稳定识别多远，之后用包含距离变化的录像再测。

**现在可以按作业继续。** 下一步先在 rqt 核对 1 号和 2 号正确框的 `LARGE`、`SMALL` 标签，再加帧内编号。

> 怎么加标签识别大小

你前面已经加了在黄框旁显示 `x`、`y` 的代码。**如果也照着加了 `has_armor_size_threshold` 那段，现在只要在 YAML 里填分界值，就能显示大小标签。**

打开 `config/blue_hsv.yaml`，在文件末尾**顶格**加一行，和 `light_pair:` 对齐：

```yaml
armor_size_threshold: 3.75
```

保存，在识别节点的终端按 `Ctrl+C`，然后重新启动：

```bash
roslaunch ft_detector blue_mask.launch
```

程序用这个分界值来标注已经通过配对的黄框：

- **`x >= 3.75`**，标成 `LARGE`。比如你测到的 1 号大板 `x=4.89`。
- **`x < 3.75`**，标成 `SMALL`。比如 2 号小板 `x=2.61`。

如果重启后框旁只有 `x`、`y`，在另一个容器终端执行 `rosparam get /ft_image_input/armor_size_threshold`。能读到 `3.75` 的话，就检查 C++ 里 **`cv::putText(...)` 前面**有没有把大小拼到 `label` 上：

```cpp
if (has_armor_size_threshold) {
  label += pair.x_gap_ratio >= armor_size_threshold ? " LARGE" : " SMALL";
}
```

先用 1 号和 2 号**正对相机的正确框**验收。你之前测到侧身小板的 `x` 偶尔接近 `5.00`，那几帧按这条规则会标成 `LARGE`，可以留作后续改进的样本。

> 改了yaml，用不用先source devel/，。setup.bash

如果你在**原来启动识别节点的终端**里已经执行过 `source devel/setup.bash`，保存 YAML 后，按 `Ctrl+C` 停掉旧的 launch，再运行 `roslaunch ft_detector blue_mask.launch` 就行。

如果是**新开的容器终端**，就按顺序执行：

```bash
cd /root/ros_ws/catkin_ws
source devel/setup.bash
roslaunch ft_detector blue_mask.launch
```

正确写法是 `source devel/setup.bash`。`source` 让当前终端找到 `ft_detector` 包，`roslaunch` 启动时才会读入你刚改的 YAML。

> 显示大小了并且大部分识别正确，但有个问题，刚刚说的小装甲板侧身时x会到4.8-5.4左右这个问题还没解决

这几帧确实还没解决。**侧身小板的 `x=4.8～5.4`，和正常大板的 `x=4.5～5.1` 有重叠。** 在重叠区里，单靠 `x` 选一个分界值，会把一部分正确的大板或小板标错。`3.75` 已经能区分大部分画面，接下来先查小板的 `x` 是怎么跳上去的。

### 把 `x` 拆开看

在画黄框的 `for` 里，紧接 `cv::rectangle(...)`，**用下面这段替换原来生成 `label` 的那条语句**。后面拼接 `LARGE`、`SMALL` 的 `if` 接在这段下面。

```cpp
const cv::RotatedRect& first_light = light_candidates[i];
const cv::RotatedRect& second_light = light_candidates[j];

const double dx = std::abs(first_light.center.x - second_light.center.x);
const double first_length = std::max(first_light.size.width, first_light.size.height);
const double second_length = std::max(second_light.size.width, second_light.size.height);

std::string label = cv::format("x=%.2f y=%.2f dx=%.1f L=%.1f/%.1f",
                                pair.x_gap_ratio, pair.y_offset_ratio,
                                dx, first_length, second_length);
```

`dx` 是两根灯条中心的横向像素距离，`L` 后面是两根灯条各自测出来的长度。`x` 就是 **`dx ÷ 两根灯条的平均长度`**。

重新编译后，暂停对比**同一块 2 号小板**的两帧，一帧标 `SMALL`，另一帧侧身时标成 `LARGE`：

- **`dx` 差不多，`L` 明显变短**：看绿线是不是只圈到灯条的一截。如果是，就优先处理灯条长度的测量问题。
- **`L` 差不多，`dx` 明显变大**：沿黄框两侧看绿线，核对两根灯条是否仍属于同一块板。
- **两根灯条都完整、配对也对，`x` 仍落进大板区间**：这就确认了侧身画面需要另一个判断依据。继续移动 `3.75` 会把一部分正常大板也改标成小板。

这次先用两帧找出是哪一种。**框对了但大小标错，和框本身配错，修的是代码里的两个不同环节。**

> 算了，这里先不修，因为小装甲板侧面错框和大装甲板的正确值太接近了，很难改，但我发现另外一个问题，有极少数帧出现了一个装甲板两个框的情况，这是什么原因造成的
>
> User context
>
> Images:
> - `https://sdmntpraustraliaeast.oaiusercontent.com/files/00000000-f378-81fa-88be-ca3e5a9c50a8/raw?se=2026-11-29T07%3A05%3A47Z&sp=r&sv=2026-06-06&sr=b&scid=be0320c3-ae54-41ce-b857-a5c046ad5f90&skoid=0b778285-7b0b-4cdc-ac3b-fb93e8c3686f&sktid=a48cca56-e6da-484e-a814-9c849652bcb3&skt=2026-11-28T23%3A00%3A48Z&ske=2026-11-29T23%3A00%3A48Z&sks=b&skv=2026-06-06&sig=g0ivm%2BkshmQuwGRWRRLJo4qdlvoGP4Pz1TdPlxS/Ylw%3D`

**这帧最像是两根灯条都被掩膜切成了上下两段。** 截图里的两个黄框主要是上下错开，左右边缘基本贴着同一对灯条。程序可能把「左上段＋右上段」配成了上面的框，又把「左下段＋右下段」配成了下面的框。

这也解释了为什么 `pair_counts` 没拦住。**它统计的是每个轮廓下标用了几次。** 如果真实的两根灯条被提取成了四个轮廓，上下两组就各自使用了不同的下标。四个计数都可以是 `1`，于是两个框都画出来了。

确认时，暂停在这同一帧，**看黑白掩膜里左右灯条的中间有没有断开**。如果两边都断成了上下两块，原因就找到了。如果掩膜里看不出分段，再检查两个黄框分别来自红色还是蓝色掩膜。你当前的红、蓝配对是分别计算的，所以两个颜色各画一个框时，`pair_counts` 也不会把它们视为冲突。

> 所以怎么改，中间看不太清有没有断开，现在放的是红色的bag，也有蓝色掩膜吗

**有。** 即使在播放红色 bag，你的节点也会对每一帧同时生成 `red_mask` 和 `blue_mask`。bag 提供原图，掩膜是你的代码筛出来的。红色录像里如果有像素落进蓝色的 HSV 范围，也会出现在蓝色掩膜里。

先给黄框加 **`R` / `B`**，这样中间看不清时，也能确认两个框分别来自哪张掩膜。**两个都标 `R`，就优先检查红色灯条有没有被切成上下两段。一个 `R`、一个 `B`，就查蓝色掩膜选中了什么。**

### 1. 给黄框标出颜色来源

把原来遍历红蓝掩膜的这一行：

```cpp
for (const cv::Mat& mask : {blue_mask, red_mask}) {
```

换成：

```cpp
const cv::Mat* const masks[] = {&blue_mask, &red_mask};
for (int color_index = 0; color_index < 2; ++color_index) {
  const cv::Mat& mask = *masks[color_index];
  const char* color_prefix = color_index == 0 ? "B " : "R ";
```

然后在现有 `cv::putText(...)` **正上方**加：

```cpp
label.insert(0, color_prefix);
```

这会把颜色加在标签开头，比如 `R x=4.76 y=0.13 LARGE`。

### 2. 如果两个框都是 `R`，试着补短断缝

在找轮廓之前，可以用 OpenCV 的**闭运算**填掉白色灯条中间很短的黑缝。先试一个 **宽 `1`、高 `3` 像素**的窗口。它优先补竖直方向的短缝，适合用你截图里的上下双框做对照。

在 YAML 顶格加 `mask_close_height: 3`。在 `main()` 里、`on_image` 定义之前读这个参数：

```cpp
int mask_close_height = 0;
if (!private_node.getParam("mask_close_height", mask_close_height) ||
    mask_close_height < 1 || mask_close_height % 2 == 0) {
  ROS_FATAL("mask_close_height must be a positive odd integer");
  return 1;
}

const cv::Mat close_kernel = cv::getStructuringElement(
    cv::MORPH_RECT, cv::Size(1, mask_close_height));
```

在 `on_image` 的捕获列表 `[...]` 末尾加 `, &close_kernel`。然后找到双色循环里的 `cv::findContours(mask, ...)`，改成从补缝后的掩膜找轮廓：

```cpp
cv::Mat closed_mask;
cv::morphologyEx(mask, closed_mask, cv::MORPH_CLOSE, close_kernel);
cv::findContours(closed_mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
```

重新编译、回放**同一个双框片段**。这一步通过的表现是：**左右各剩一条连续绿轮廓，两个黄框变回一个，旁边其他板的灯条仍然分得开。** 如果颜色标签一开始就显示一个 `R`、一个 `B`，先查蓝色掩膜的误选，补竖向短缝解决的是同色灯条断开这一种情况。

> 刚刚1.完成后两个都是R，接着按2的步骤来，还是没有解决，跟原本一样，如果实在不行这个问题可以先跳过，这个问题会影响后面吗

**可以先跳过这个偶发双框，继续推进作业。** 两个框都标 `R`，说明它们来自同一张红色掩膜。`1×3` 闭运算没解决，说明这次的小范围补缝没有让对应轮廓连起来。具体是断缝更大、上下段横向错开，还是混进了其他红色轮廓，现有画面还分不清。

**它会影响后面，但不妨碍你先用清楚的帧开发下一节。** 现在两个框只画在调试图上。接上检测消息后，如果把它们都发出去，同一块板就会产生两条检测。如果又用半截灯条的端点做位姿解算，算出的距离也可能偏差很大。后面的跟踪无法可靠地判断这两条检测其实来自同一块板。

建议把这帧截图和出现的片段记下来。如果闭运算只是为了测试这次双框，可以把 `mask_close_height` 设回 `1`，恢复原来的掩膜效果。**现在先完成第 2 节的帧内编号，然后用灯条完整、单框正确的画面验证第 3 节。** 等要把检测结果接入跟踪时，再回放这帧看看重复检测有没有被送下去。

> 2里面还有哪些内容没有完成，“把识别框、ID、大小标记画到 /ft/debug/image 上“这是什么意思

**第 2 节明确还缺的是帧内 ID。** 你已经能画识别框，也能显示 `LARGE` / `SMALL`。大小分类在大部分画面里正确，侧身小板误标和偶发双框是已知问题。补完 ID 后，还要找一段**同一帧有多块板**的画面，确认每块清楚可见的板各有一个框，各自的编号也不同。

### 「画到 `/ft/debug/image` 上」是什么意思？

就是把这些信息**叠加在同一张彩色调试图上**，然后把画好的图发布到 `/ft/debug/image`。你现在已经用 `cv::rectangle` 画了黄框，用 `cv::putText` 写了大小。加完 ID 后，rqt 里每个黄框旁的文字就可以像 `ID=0 R x=4.89 y=0.05 LARGE` 这样。

这里的 **ID 是程序给当前这一帧的检测结果排的号**。一帧有两个框，就可以编号为 `0`、`1`，下一帧重新从 `0` 开始。你素材里板上的「1 号」「2 号」用来人工核对大小。

### 怎么加这个编号？

在 `on_image` 里，创建 `debug_image` **之后、进入红蓝掩膜循环之前**加：

```cpp
int detection_id = 0;
```

然后在**画黄框的 `for` 循环里**，现有的 `cv::putText(...)` 正上方加：

```cpp
label.insert(0, cv::format("ID=%d ", detection_id));
++detection_id;
```

计数器放在红蓝循环**外面**，这样同一帧里红框和蓝框共用一套编号。拿一帧有两个正确框的画面验收，看到两个框分别标 `ID=0` 和 `ID=1`，就确认这项做到了。

> 成功了，这样一来2就完成了把

**可以把第 2 节记为「功能已实现」。** 红蓝灯条都能识别和配对，`/ft/debug/image` 上也已经画出了识别框、帧内 ID 和 `SMALL` / `LARGE` 标签。

如果你刚才已经用**同一帧里有两块真实装甲板**的画面确认每块板各有一个框、两个 ID 不同，那多目标这项也验过了。如果刚才只看到一个 `ID=0`，再找一帧多板画面验证一下。

把**侧身小板偶尔误标、极少数帧双框**记到 README 的已知问题里。现在可以推进第 3 节，先用灯条完整、识别框正确的画面验证位姿解算。

> 学长说可以借助ai工具，但不能整包生成，我们这算整包生成吗

**按考核文档的措辞，我判断目前属于逐步使用 AI 辅助开发。** 文档允许用 AI 查 API、排查报错、写样板和函数实现，要求你审阅代码并能解释。它明确禁止的是「整包让 AI 一次性生成」。最终以学长验收时的认定为准。

我们这次的分工可以如实写进 `ai_usage.md`：

- **AI 提供的内容**包括最初的 catkin 包骨架和最小图像节点，以及后续 HSV 掩膜、轮廓筛选、灯条配对、大小标签和帧内编号的代码片段。
- **你做的工作**包括在自己的 Docker 环境里逐步整合、编译和回放验证，核对每段代码的用途，观察错框和漏检，并根据录像读数调整参数。
- **一个具体的复盘例子**是 AI 建议把 `y` 上限设成 `0.18`，你发现这会漏掉侧身的正常装甲板，再用回放检验放宽后的效果。这能说明你是怎么判断一条建议是否适合自己项目的。

现场验收前，拿你现在的代码走一遍，确认自己能讲清楚**一帧图像怎么进入回调、为什么会画出黄框、改哪个参数会影响结果、哪几类画面仍会出错**。这比笼统写一句「用 AI 辅助学习」更能说明你实际完成了什么。

> 自行创建 Git 远程仓库并提交代码。最终打一个 tag： vision-final-test-submit ，将代码和 tag\
> 都推送到远程仓库。提交历史应能看出你的开发过程，不要只有一个“final”提交。作业要求创建git远程仓库并提交代码，我们现在用不用先创建好仓库提交目前的代码，这样能体现进度

**建议现在就建仓库、提交并推送一次。** 第 1 节的 ROS 图像接入和第 2 节的红蓝识别都已经在录像上跑通，这是一个真实的开发节点。后面的位姿解算、消息发布和跟踪再各自提交，验收时就能看到项目是怎么长出来的。

## 1. 在 Ubuntu 宿主机做第一次提交

你的 `catkin_ws` 里还有以前的包，所以先检查这里是否已经属于某个 Git 仓库：

```bash
cd ~/ros_ws/catkin_ws
git rev-parse --show-toplevel
```

如果显示 `not a git repository`，就可以在当前目录初始化：

```bash
git init -b main
```

如果显示了一个已有仓库路径，先用 `git remote -v` 确认它是哪个项目，再决定考核代码放在哪里。

在 `catkin_ws` 根目录创建或补充 `.gitignore`：

```gitignore
/build/
/devel/
/install/
/logs/
*.bag
*.bag.active
```

然后**只选本次考核的包**做第一次提交。`git add` 是选择这次要提交的文件，第二条命令会列出你选了哪些。

```bash
git add -- .gitignore src/ft_detector
git diff --cached --name-only
git commit -m "跑通 ROS 图像接入与红蓝装甲板识别"
```

提交前看一眼列表，确认里面是 `ft_detector` 的源码、launch、YAML 和包配置。README 和 `ai_usage.md` 如果已经写了，也可以一起加入。

## 2. 创建远程仓库并推送

在你准备用来交作业的平台上创建一个空仓库，例如叫 `vision_final_test`。如果用私有仓库，提交前给评审开访问权限。在同一个宿主机终端执行：

```bash
git remote add origin "你刚创建的远程仓库地址"
git push -u origin main
```

把引号里的内容换成平台给你的克隆地址。推送后，在网页上确认能看到这次提交和 `src/ft_detector`。

**最终验收通过时，再给对应提交打 `vision-final-test-submit` 标签并推送。** 现在这次提交就记录你已经完成的阶段。

> 用来交作业的平台是在github上面吗，之前学长有给过我们一个考核第一阶段的github仓库，我们可以pr作业上去，这里创建远程仓库是自己独立创一个还是在学长给的上面可以创

**这次最终考核，建议用自己的 GitHub 账号创建一个独立仓库**，例如 `你的用户名/vision_final_test`。GitHub 可以作为远程仓库。最终按文档通过邮件提交 ZIP，并附上你的仓库链接和 `vision-final-test-submit` 标签链接。

学长给的仓库是第一阶段的 PR 提交入口。**这次文档写的是「自行创建 Git 远程仓库」**，所以按目前要求，你把自己的代码推到自己账号下的仓库即可。如果学长另行通知最终考核也要提 PR，再按那条通知操作。

在 GitHub 点 **New repository**，`Owner` 选自己的账号。创建好就可以推送目前的阶段提交。若选择私有仓库，记得在提交前给评审开访问权限。

> `你的用户名/vision_final_test`，你写的这个地址是什么意思，我还不太懂git的使用，我是需要先建一个本地仓库，然后再在github上建远程仓库吗，请给我整个操作流程

`你的用户名/vision_final_test` 是 GitHub 上的**「账号名／仓库名」**。假设你的 GitHub 用户名叫 `nick-rm`，仓库叫 `vision_final_test`，网页地址就是 `https://github.com/nick-rm/vision_final_test`。

**你可以先在电脑上建本地仓库、做一次提交，再到 GitHub 建远程仓库，最后把提交推上去。** 三个动作分别是 `git init` 建仓库、`git commit` 保存一个版本、`git push` 把版本上传。下面的命令都在 **Ubuntu 宿主机**执行。

## 1. 建立本地仓库

先进入你的 catkin 工作区，检查这里有没有现成的 Git 仓库：

```bash
cd ~/ros_ws/catkin_ws
git rev-parse --show-toplevel
```

如果提示 `not a git repository`，就执行：

```bash
git init -b main
```

`main` 是你的主分支名。如果检查命令显示了一个已有仓库路径，先用 `git remote -v` 确认它归哪个项目。下面的流程以**新建的考核仓库**为例。

## 2. 提交当前进度

在 `catkin_ws` 根目录创建 `.gitignore`。如果已经有这个文件，就把下面的规则补进去。它告诉 Git 哪些本地文件需要忽略。

```gitignore
/build/
/devel/
/install/
/logs/
*.bag
*.bag.active
```

你这个工作区里还有以前写的包，所以第一次提交**明确选 `src/ft_detector` 和 `.gitignore`**：

```bash
git add -- .gitignore src/ft_detector
git diff --cached --name-only
```

第二条会列出这次准备提交的文件。确认列表里的确是你的考核源码、launch、YAML 和包配置后，执行：

```bash
git commit -m "跑通 ROS 图像接入与红蓝装甲板识别"
```

如果 Git 提示还没设置提交者信息，先在这个仓库里配置一下，再重试 `git commit`：

```bash
git config --local user.name "你的名字"
git config --local user.email "你的 GitHub 邮箱"
```

做到这里，**第一份开发记录已经保存在你电脑上了**。

## 3. 在 GitHub 创建远程仓库

登录 GitHub，点右上角 **`+` → `New repository`**：

- **Owner** 选你自己的账号。
- **Repository name** 填 `vision_final_test`。
- **Visibility** 可以选 `Private`，在交作业前给评审开访问权限。
- 以**空仓库**创建。你已经有本地提交，让首次推送来填充远程仓库即可。

创建后，复制 GitHub 页面给你的 **HTTPS 仓库地址**。

## 4. 连接远程仓库并推送

回到刚才的宿主机终端，把下面引号里的内容替换为你复制的地址：

```bash
git remote add origin "这里粘贴 GitHub 给你的 HTTPS 仓库地址"
git push -u origin main
```

`origin` 是你给这个远程地址起的简称。首次推送成功后，以后在 `main` 上通常直接执行 `git push` 就行。如果终端要求 GitHub 认证，就按提示授权。HTTPS 出现 `Password` 提示时，使用 GitHub 的访问令牌。

**推送成功后刷新 GitHub 页面。** 看到 `src/ft_detector` 和「跑通 ROS 图像接入与红蓝装甲板识别」这条提交，就有了第一份远程进度记录。

## 5. 后面的进度怎样记录

每完成一块并验证通过，就依次做 **`git add` → `git commit` → `git push`**，提交信息写清楚这一步完成了什么。等最终版验收通过、代码已经提交后，再给那一份提交打标签：

```bash
git tag -a vision-final-test-submit -m "视觉组最终考核提交"
git push origin main
git push origin vision-final-test-submit
```

现在先做到 **第 4 步，在 GitHub 网页上看到第一次阶段提交**。最终标签留到提交版确定时再打。

> `.gitignore`是格式吗，那我命名有什么要求吗

**`.gitignore` 是 Git 识别的一个固定文件名。** 它的内容是普通文本，一行写一条忽略规则。

在 VS Code 里进入 `catkin_ws` 根目录，新建文件时，**完整文件名就填 `.gitignore`**。开头的点要写上，全部小写，文件名到 `ignore` 结束。保存后的路径是：

```text
~/ros_ws/catkin_ws/.gitignore
```

比如文件里写 `/build/`，Git 就会忽略工作区根目录里的 `build` 文件夹。在 Ubuntu 文件管理器里，以点开头的文件默认隐藏，按 `Ctrl+H` 就能看到它。

> 我刚刚用touch在catkin_ws创建了.gitignore，但是点进文件夹并没有看到

`.gitignore` 的名字以点开头，Ubuntu 文件管理器默认把它隐藏了。**在 `catkin_ws` 文件夹窗口里按 `Ctrl+H`**，就能切换到显示隐藏文件。

也可以在宿主机终端直接确认文件在不在：

```bash
cd ~/ros_ws/catkin_ws
ls -l .gitignore
```

能列出 `.gitignore` 就说明建好了。如果是刚用 `touch` 新建的，它还是空文件。接下来用 VS Code 打开它，把前面 `/build/`、`/devel/`、`*.bag` 等忽略规则写进去并保存。

> 在这个界面应该按什么
>
> User context
>
> Images:
> - `https://sdmntpraustraliaeast.oaiusercontent.com/files/00000000-5a60-81fa-969a-4bbd2068cfea/raw?se=2026-11-29T07%3A05%3A39Z&sp=r&sv=2026-06-06&sr=b&scid=be0320c3-ae54-41ce-b857-a5c046ad5f90&skoid=0b778285-7b0b-4cdc-ac3b-fb93e8c3686f&sktid=a48cca56-e6da-484e-a814-9c849652bcb3&skt=2026-11-28T23%3A00%3A46Z&ske=2026-11-29T23%3A00%3A46Z&sks=b&skv=2026-06-06&sig=c0I2hLWk68qq%2BCNKCStoWYXuQNaHABcnXlyPOxUGbFg%3D`

点一下紫色终端，然后**按小写 `q`**，就会退出这个查看界面，回到命令提示符。`(END)` 表示你已经看到了文件列表的末尾。

截图里准备提交的是 `.gitignore` 和 `src/ft_detector` 的五个文件，和这次的范围一致。退出后可以执行：

```bash
git commit -m "跑通 ROS 图像接入与红蓝装甲板识别"
```

> &#x20;git commit -m "已跑通 1.ROS 图像接入与2.红蓝装甲板识别"\
> [main （根提交） 5cde189] 已跑通 1.ROS 图像接入与2.红蓝装甲板识别\
> &#x20;6 files changed, 304 insertions(+)\
> &#x20;create mode 100644 .gitignore\
> &#x20;create mode 100644 src/ft_detector/CMakeLists.txt\
> &#x20;create mode 100644 src/ft_detector/config/blue_hsv.yaml\
> &#x20;create mode 100644 src/ft_detector/launch/blue_mask.launch\
> &#x20;create mode 100644 src/ft_detector/package.xml\
> &#x20;create mode 100644 src/ft_detector/src/image_input.cpp\
> 我设置提交者信息没有，我不太确定

**第一次提交已经成功**，提交号是 `5cde189`。这说明 Git 找到了可用的姓名和邮箱，可能沿用了你第一阶段做 PR 时的配置。

在同一个终端执行下面两条。第一条看**这次提交实际写入了什么**，第二条看**当前配置来自哪个文件**。

```bash
git log -1 --format='作者 %an <%ae>%n提交者 %cn <%ce>'
git config --show-origin --get-regexp '^user\.(name|email)$'
```

看到 `~/.gitconfig` 对应的是用户全局配置，看到 `.git/config` 对应的是当前仓库的配置。如果第一条显示的是你想使用的姓名和邮箱，就可以继续推送到 GitHub。

如果姓名或邮箱有误，且**这笔提交还没推送**，可以给当前仓库设置正确的信息，然后更新刚才那笔提交：

```bash
git config --local user.name "你的名字"
git config --local user.email "你想用于提交的邮箱"
git commit --amend --reset-author --no-edit
```

这会更新提交者信息，并生成一个新的提交号。改完可以再用第一条命令核对。

> ❯ git remote add origin "https\://github.com/NickMa8835/vision_final_test.git"\
> ❯ git push -u origin main\
> fatal: 无法访问 'https\://github.com/NickMa8835/vision_final_test.git/'：GnuTLS, handshake failed: The TLS connection was non-properly terminated.\

**本地提交已经成功，失败的是上传到 GitHub 这一步。** `GnuTLS, handshake failed` 表示 Git 在建立 HTTPS 加密连接时被中断了。先核对地址，再测试终端能不能连到 GitHub。

### 1. 核对远程地址

在刚才的宿主机终端执行：

```bash
git remote get-url origin
```

正确的地址应显示为 `https://github.com/NickMa8835/vision_final_test.git`。如果终端里确实显示了 `https\://`，用下面这条修正已有的 `origin`：

```bash
git remote set-url origin "https://github.com/NickMa8835/vision_final_test.git"
```

### 2. 测试连接，再重试上传

```bash
curl -I --max-time 15 https://github.com
```

- **如果能看到 `HTTP/2 200` 或其他 HTTP 状态行**，说明终端这次连到了 GitHub。可以用下面的命令重试，临时让这次 Git 请求使用 HTTP/1.1。
- **如果 `curl` 也报 TLS 错误或超时**，先看 Firefox 能否打开 GitHub。如果 Firefox 能打开而终端失败，就重点检查浏览器和终端是否使用了不同的代理设置。

```bash
git -c http.version=HTTP/1.1 push -u origin main
```

如果还是失败，把 **`curl` 的最后几行和这次 `push` 的报错**贴过来。这样就能判断问题是整个终端的连接，还是 Git 这一条请求。

> ❯ curl -I --max-time 15 https\://github.com\
> HTTP/1.1 200 Connection established\
> \
> curl: (35) TLS connect error: error:0A000126:SSL routines::unexpected eof while reading\
> 这一步显示这样，是不是不能使用代理器，我下一步该怎么做

**GitHub 可以通过代理访问。** `200 Connection established` 是代理返回的，说明终端连上了代理。后面的 TLS 错误说明，加密连接在隧道里还没建好就被断开了。

先在**同一个宿主机终端**测试一次直连：

```bash
curl --noproxy '*' -I --max-time 15 https://github.com
```

根据结果做下一步：

- **直连能返回 `HTTP/2 200`、`HTTP/1.1 200` 或其他 GitHub 的 HTTP 状态**，就临时让这次推送直连：

  ```bash
  git -c remote.origin.proxy= push -u origin main
  ```

- **直连也超时或报错**，就先在代理工具里切换一条线路，再运行原来的测试：

  ```bash
  curl -I --max-time 15 https://github.com
  ```

  走代理时，看 `200 Connection established` **下面**有没有 GitHub 返回的 HTTP 状态。看到第二个 HTTP 状态后，再执行 `git push -u origin main`。

如果 Firefox 能打开 GitHub，而 `curl` 仍然失败，就核对 Firefox 和终端是否用的是同一个代理地址和端口。

> 我开了clash verge，是不是应该关闭，是的话请给我代码告诉我接下来怎么提交

**可以先测试直连，再决定用哪条线路推送。** 你刚才的结果说明终端连上了 Clash 的代理端口，但代理到 GitHub 的加密连接中途断了。换一条可用的代理线路也能完成提交。

### 1. 测试直连

如果 Clash Verge 开启了 **TUN 模式**，先在界面里暂时关掉 TUN。然后在 Ubuntu **宿主机终端**执行：

```bash
cd ~/ros_ws/catkin_ws
curl --noproxy '*' -I --max-time 15 https://github.com
```

如果返回 `HTTP/2 200` 或其他 GitHub 返回的 HTTP 状态，就让这一次推送直连：

```bash
git -c remote.origin.proxy= push -u origin main
```

### 2. 如果直连失败，就换一条代理线路

在 Clash Verge 里换一条线路，查看设置里的 **Mixed Port（混合端口）**。然后在终端执行下面这段，按提示输入你看到的端口号：

```bash
read -r -p '输入 Clash Verge 的混合端口号：' clash_port
clash_proxy="http://127.0.0.1:${clash_port}"
curl --noproxy '' --proxy "$clash_proxy" -I --max-time 15 https://github.com
```

如果在 `200 Connection established` **之后**又看到 GitHub 返回的 HTTP 状态，就在**同一个终端**执行：

```bash
git -c "remote.origin.proxy=$clash_proxy" push -u origin main
```

这两条路径都是推送你**已经做好的本地提交**。如果 Git 弹出 `Username` 和 `Password`，用户名填 `NickMa8835`，密码栏填 GitHub 访问令牌。推送成功后，刷新 GitHub 仓库页面，看到 `src/ft_detector` 和你的提交信息，这一步就完成了。

> 停一下，我觉得现在你很混乱，你跟我的对话并不在一个频道上，刚刚我到这一步“❯ git remote add origin "https\://github.com/NickMa8835/vision_final_test.git"\
> ❯ git push -u origin main\
> fatal: 无法访问 'https\://github.com/NickMa8835/vision_final_test.git/'：GnuTLS, handshake failed: The TLS connection was non-properly terminated.”，你后面说的一堆乱七八糟的测试你没告诉我它们是在干嘛，也没跟我说测试完回到哪一步，输出哪一条代码，我压根不知道要干什么啊，请回到这里，重新来过

刚才我把几个排查分支一起给你，没讲清楚测完怎么回到推送。我们从你贴的报错重来。

**你现在的位置是：本地提交已完成，`origin` 已添加，只有 `git push` 失败了。** 你后来贴的 `curl` 结果已经做完了一次检查：终端连上了 Clash 的代理，但到 GitHub 的加密连接中途断了。

**现在只做一次重试。** 在 Clash Verge 里换一条代理线路，然后回到刚才执行 Git 命令的**同一个 Ubuntu 终端**，运行：

```bash
git push -u origin main
```

这就是回到原来的上传步骤，把已有的本地提交推到 GitHub。

- **成功了**，刷新 GitHub 仓库页面，确认能看到 `src/ft_detector` 和你的阶段提交。
- **还是失败**，只贴这次 `git push` 最后的报错。我们就从那条报错继续，一次做一步。

> 2643006394

> ❯ git push -u origin main\
> Username for 'https\://github.com': NickMa8835\
> Password for 'https\://NickMa8835@github.com':   它让我输username和password，Username我输入了github名字，但后者在终端上无法输入任何值

**现在已经连上 GitHub，进入了身份验证。** `Password` 提示下，终端会隐藏输入，连星号都不会显示，光标看起来也不会移动。这是正常的。

GitHub 的 HTTPS 推送要在这里填写 **个人访问令牌（PAT）**。如果你已经有令牌，按 `Ctrl+U` 清空刚才试输的内容，再按 **`Ctrl+Shift+V`** 粘贴令牌，最后按回车。粘贴后仍然看不到字符。

**如果你还没创建令牌**，先在终端按 `Ctrl+C`，然后：

1. 打开 [GitHub 创建个人访问令牌的页面](https://github.com/settings/personal-access-tokens/new)。
2. `Repository access` 选 **Only select repositories**，选中 `vision_final_test`。
3. 在仓库权限里把 **Contents** 设为 **Read and write**，生成并复制令牌。
4. 回到原来的终端，再执行：

   ```bash
   git push -u origin main
   ```

   `Username` 填 `NickMa8835`，到 `Password` 时粘贴令牌并回车。成功后刷新 GitHub 仓库页面，就能看到刚才的提交。

如果你刚才发到聊天里的数字是账号密码，先去更换密码。令牌在终端的 `Password` 提示处输入即可。

> 仓库权限在哪里设置

<details><summary>2 previous messages</summary>

> 我核对一下令牌页面上的菜单名称，方便你直接找到 `Contents`。
>
> <details><summary>Called 2 tools</summary>
>
> MCP tool call
>
> codex_apps.search_service.web_run
>
> ```json
> {
> "response_length": "short",
> "system2_search_query": [
>  {
>    "q": "site:docs.github.com creating fine-grained personal access token permissions Add permissions Contents Read and write GitHub repository access"
>  }
> ]
> }
> ```
>
> ```text
> {"content":[{"type":"text","text":"Managing your personal access tokens - GitHub Docs (https://docs.github.com/en/authentication/keeping-your-account-and-data-secure/managing-your-personal-access-tokens)\n【turn6search0】 [wordlim: 200] Crawled: today;   * Using fine-grained personal access token to contribute to repositories where the user is an outside or repository collaborator. ... If these options are not possible, and you must create a personal access token, consider using another CLI service to store your token securely. ... Combine multiple permissions in the form `&contents=read&pull_requests=write&...`, using as many as needed. ... You do not need to include both `read` and `write` for a permission in your URL — `write` always includes `read`, and `admin` always includes `write`. ... Instead, you must use a GitHub App, OAuth app, or fine-grained personal access token.\n### Permissions\n\nTo set a permission, use its name as a query parameter, with the value specifying the desired access level. Valid access levels are `read`, `write`, and `admin`, but not every permission supports every level — some are `read`-only, some are `write`-only, and only a few accept `admin`.\n\nCombine multiple permissions in the form `&contents=read&pull_requests=write&...`, using as many as needed.\n\nTip\n\nYou do not need to include both `read` and `write` for a permission in your URL — `write` always includes `read`, and `admin` always includes `write`.\n\n#### Account permissions\n\nImportant\n\nAccount permissions can only be used when the current user is the resource owner.\n\nParameter name  | Display name  | Access levels\n--- | --- | ---\n`blocking`  | Block another user  | `read`, `write`\n`codespaces_user_secrets`  | Codespaces user secrets  | `read`, `write`\n`copilot_messages`  | Copilot Chat  | `read`\n`copilot_editor_context`  | Copilot Editor Context  | `read`\n`copilot_requests`  | Copilot requests  | `write`\n`emails`  | Email addresses  | `read`, `write`\n`user_events`  | Events  | `read`\n`followers`  | Followers  | `read`, `write`\n`gpg_keys`  | GPG keys  | `read`, `write`\n`gists`  | Gists  | `write`\n`keys`  | Git SSH keys  | `read`, `write`\n`interaction_limits`  | Interaction limits  | `read`, `write`\n`knowledge_bases`  | Knowledge bases  | `read`, `write`\n`user_models`  | Models  | `read`\n`plan`  | Plan  | `read`\n`private_repository_invitations`  | Private repository invitations  | `read`\n`profile`  | Profile  | `write`\n`git_signing_ssh_public_keys`  | SSH signing keys  | `read`, `write`\n`starring`  | Starring  | `read`, `write`\n`watching`  | Watching  | `read`, `write`\n\nNote\n\nThe `copilot_requests` permission enables making Copilot requests for the given user. These requests count towards the user's premium request allowance. Additional requests beyond the allowance incur overage billing. For more information about Copilot requests and billing, see Requests in GitHub Copilot (legacy).\n\n## Creating a personal access token (classic)\n\nNote\n\nOrganization owners can restrict the access of personal access token (classic) to their organization. If you try to use a personal access token (classic) to access resources in an organization that has disabled personal access token (classic) access, your request will fail with a 403 response. Instead, you must use a GitHub App, OAuth app, or fine-grained personal access token.\n\nWarning\n\nYour personal access token (classic) can access every repository that you can access. GitHub recommends that you use fine-grained personal access tokens instead, which you can restrict to specific repositories. Fine-grained personal access tokens also enable you to specify fine-grained permissions instead of broad scopes.\n\n  1. Verify your email address, if it hasn't been verified yet.\n\n  2. In the upper-right corner of any page on GitHub, click your profile picture, then click Settings.\n\n  3. In the left sidebar, click Developer settings.\n\n  4. In the left sidebar, under Personal access tokens, click Tokens (classic).\n\n--------------------------------------------------------------------------------\nPermissions required for fine-grained personal access tokens - GitHub Docs (https://docs.github.com/en/rest/authentication/permissions-required-for-fine-grained-personal-access-tokens)\n【turn6search1】 [wordlim: 200] Crawled: today; PUT /repos/{owner}/{repo}/actions/permissions/access  | write  | ... GET /repos/{owner}/{repo}/license  | read  | ... PUT /repos/{owner}/{repo}/contents/{path}  | write  | Multiple permissions are required, or a different permission may be used. ... PUT /user/codespaces/secrets/{secret_name}/repositories/{repository_id}  | write  | Multiple permissions are required, or a different permission may be used.\n## Repository permissions for \"Administration\"\n\nEndpoint  | Access  | Additional permissions\n--- | --- | ---\nPOST /orgs/{org}/repos  | write  | Multiple permissions are required, or a different permission may be used. For more information about the permissions, see the documentation for this endpoint.\nPUT /orgs/{org}/teams/{team_slug}/repos/{owner}/{repo}  | write  | Multiple permissions are required, or a different permission may be used. For more information about the permissions, see the documentation for this endpoint.\nDELETE /orgs/{org}/teams/{team_slug}/repos/{owner}/{repo}  | write  | Multiple permissions are required, or a different permission may be used. For more information about the permissions, see the documentation for this endpoint.\nPATCH /repos/{owner}/{repo}  | write  | \nDELETE /repos/{owner}/{repo}  | write  | \nPUT /repos/{owner}/{repo}/actions/cache/retention-limit  | write  | \nPUT /repos/{owner}/{repo}/actions/cache/storage-limit  | write  | \nPUT /repos/{owner}/{repo}/actions/permissions  | write  | \nPUT /repos/{owner}/{repo}/actions/permissions/access  | write  | \nPUT /repos/{owner}/{repo}/actions/permissions/artifact-and-log-retention  | write  | \nPUT /repos/{owner}/{repo}/actions/permissions/fork-pr-contributor-approval  | write  | \nPUT /repos/{owner}/{repo}/actions/permissions/fork-pr-workflows-private-repos  | write  | \nPUT /repos/{owner}/{repo}/actions/permissions/selected-actions  | write  | \nPUT /repos/{owner}/{repo}/actions/permissions/workflow  | write  | \nGET /repos/{owner}/{repo}/actions/policies  | write  | \nPOST /repos/{owner}/{repo}/actions/policies  | write  | \nGET /repos/{owner}/{repo}/actions/policies/{policy_id}  | write  | \n## Repository permissions for \"Metadata\"\n\nEndpoint  | Access  | Additional permissions\n--- | --- | ---\nGET /orgs/{org}/repos  | read  | \nGET /repos/{owner}/{repo}  | read  | \nGET /repos/{owner}/{repo}/collaborators  | read  | \nGET /repos/{owner}/{repo}/collaborators/{username}  | read  | \nGET /repos/{owner}/{repo}/collaborators/{username}/permission  | read  | \nGET /repos/{owner}/{repo}/comments  | read  | \nGET /repos/{owner}/{repo}/comments/{comment_id}  | read  | \nGET /repos/{owner}/{repo}/comments/{comment_id}/reactions  | read  | \nGET /repos/{owner}/{repo}/commits/{commit_sha}/comments  | read  | \nGET /repos/{owner}/{repo}/contributors  | read  | \nGET /repos/{owner}/{repo}/events  | read  | \nGET /repos/{owner}/{repo}/forks  | read  | \nGET /repos/{owner}/{repo}/hash-algorithm  | read  | \nGET /repos/{owner}/{repo}/issue-types  | read  | \n## Repository permissions for \"Workflows\"\n\nEndpoint  | Access  | Additional permissions\n--- | --- | ---\nPUT /repos/{owner}/{repo}/contents/{path}  | write  | Multiple permissions are required, or a different permission may be used. For more information about the permissions, see the documentation for this endpoint.\nDELETE /repos/{owner}/{repo}/contents/{path}  | write  | Multiple permissions are required, or a different permission may be used. For more information about the permissions, see the documentation for this endpoint.\nPOST /repos/{owner}/{repo}/git/refs  | write  | Multiple permissions are required, or a different permission may be used. For more information about the permissions, see the documentation for this endpoint.\nPATCH /repos/{owner}/{repo}/git/refs/{ref}  | write  | Multiple permissions are required, or a different permission may be used. For more information about the permissions, see the documentation for this endpoint.\n\n--------------------------------------------------------------------------------\nPermissions required for fine-grained personal access tokens - GitHub Docs (https://docs.github.com/en/rest/authentication/permissions-required-for-fine-grained-personal-access-tokens?apiVersion=2026-03-10)\n【turn6search2】 [wordlim: 200] Crawled: 2 months ago; For each permission granted to a fine-grained personal access token, these are the REST API endpoints that the app can use. ... When you create a fine-grained personal access token, you grant it a set of permissions. ... To help you choose the correct permissions, you will receive the `X-Accepted-GitHub-Permissions` header in the REST API response. ... PUT /orgs/{org}/actions/permissions/repositories/{repository_id}  | write  | Multiple permissions are required, or a different permission may be used. ... PUT /repos/{owner}/{repo}/contents/{path}  | write  | Multiple permissions are required, or a different permission may be used.\n\n--------------------------------------------------------------------------------\nPermissions required for fine-grained personal access tokens - GitHub Docs (https://docs.github.com/en/rest/authentication/permissions-required-for-fine-grained-personal-access-tokens?apiVersion=latest)\n【turn6search3】 [wordlim: 200] Crawled: 2 months ago; DELETE /orgs/{org}/actions/permissions/repositories/{repository_id}  | write  | Multiple permissions are required, or a different permission may be used. ... PATCH /orgs/{org}/dependabot/repository-access  | write  | ... GET /repos/{owner}/{repo}/collaborators/{username}/permission  | read  |\n\n--------------------------------------------------------------------------------\nManaging your personal access tokens - GitHub Docs (https://docs.github.com/en/authentication/keeping-your-account-and-data-secure/managing-your-personal-access-tokens?ref=felix-rieseberg)\n【turn6search4】 [wordlim: 200] Crawled: 5 months ago; ## Pre-filling fine-grained personal access token details using URL parameters ...     https://github.com/settings/personal-access-tokens/new ... Try the URL to create a token with `contents:read` and `metadata:read`, with the given name and description and an expiration date 45 days in the future. You'll see an error message indicating `Cannot find the specified resource owner: octodemo` because you're not a member of the `octodemo` organization. ... Permissions can be set to `read`, `write`, or `admin`, but not every permission supports each of those levels. ... Repository permissions work for both user and organization resource owners.\n\n--------------------------------------------------------------------------------\nManaging GitHub Actions settings for a repository - GitHub Docs (https://docs.github.com/en/repositories/managing-your-repositorys-settings-and-features/enabling-features-for-your-repository/managing-github-actions-settings-for-a-repository?algolia-query=fork)\n【turn6search5】 [wordlim: 200] Crawled: 3 weeks ago; Anyone with write access to a repository can modify the permissions granted to the `GITHUB_TOKEN`, adding or removing access as required, by editing the `permissions` key in the workflow file. ... By default, when you create a new repository in your personal account, `GITHUB_TOKEN` only has read access for the `contents` and `packages` scopes.\n\n--------------------------------------------------------------------------------\nManaging your personal access tokens - GitHub Enterprise Cloud Docs (https://docs.github.com/en/enterprise-cloud%40latest/authentication/keeping-your-account-and-data-secure/managing-your-personal-access-tokens)\n【turn6search6】 [wordlim: 200] Crawled: 2 days ago; There is a limit of 50 fine-grained personal access tokens you can create. ... Tokens always include read-only access to all public repositories on GitHub. ... Depending on which resource owner and which repository access you specified, there are repository, organization, and account permissions. ... For an overview of which REST API endpoints a fine-grained personal access token can access with each permission, see Permissions required for fine-grained personal access tokens.\n\n--------------------------------------------------------------------------------\nManaging GitHub Actions settings for a repository - GitHub Enterprise Cloud Docs (https://docs.github.com/en/enterprise-cloud%40latest/repositories/managing-your-repositorys-settings-and-features/enabling-features-for-your-repository/managing-github-actions-settings-for-a-repository)\n【turn6search7】 [wordlim: 200] Crawled: today; Anyone with write access to a repository can modify the permissions granted to the `GITHUB_TOKEN`, adding or removing access as required, by editing the `permissions` key in the workflow file. ... By default, when you create a new repository in your personal account, `GITHUB_TOKEN` only has read access for the `contents` and `packages` scopes.\n\n--------------------------------------------------------------------------------\nREST API endpoints for GitHub Actions permissions - GitHub Docs (https://docs.github.com/en/rest/actions/permissions)\n【turn6search8】 [wordlim: 200] Crawled: today;   * Fine-grained personal access tokens\n\nThe fine-grained token must have the following permission set: ...   * \"Administration\" repository permissions (read) ... `curl -L \\ -X PUT \\ -H \"Accept: application/vnd.github+json\" \\ -H \"Authorization: Bearer <YOUR-TOKEN>\" \\ -H \"X-GitHub-Api-Version: 2026-03-10\" \\ https://api.github.com/repos/OWNER/REPO/actions/permissions/artifact-and-log-retention \\ -d '{\"days\":90}'`\n\n--------------------------------------------------------------------------------\nPermissions required for fine-grained personal access tokens - GitHub Enterprise Cloud Docs (https://docs.github.com/en/enterprise-cloud%40latest/rest/authentication/permissions-required-for-fine-grained-personal-access-tokens)\n【turn6search9】 [wordlim: 200] Crawled: today; For each permission granted to a fine-grained personal access token, these are the REST API endpoints that the app can use. ... When you create a fine-grained personal access token, you grant it a set of permissions. ... PUT /orgs/{org}/actions/permissions/repositories/{repository_id}  | write  | Multiple permissions are required, or a different permission may be used. ... GET /repos/{owner}/{repo}/actions/permissions/artifact-and-log-retention  | read  |\n\n--------------------------------------------------------------------------------\nPermissions required for fine-grained personal access tokens - GitHub Enterprise Cloud Docs (https://docs.github.com/en/enterprise-cloud%40latest/rest/authentication/permissions-required-for-fine-grained-personal-access-tokens?apiVersion=2022-11-28)\n【turn6search10】 [wordlim: 200] Crawled: 3 weeks ago; When you create a fine-grained personal access token, you grant it a set of permissions. ... To help you choose the correct permissions, you will receive the `X-Accepted-GitHub-Permissions` header in the REST API response. ... PUT /repos/{owner}/{repo}/contents/{path}  | write  | Multiple permissions are required, or a different permission may be used. ... PUT /user/codespaces/secrets/{secret_name}/repositories/{repository_id}  | write  | Multiple permissions are required, or a different permission may be used.\n\n--------------------------------------------------------------------------------\nScopes for OAuth apps - GitHub Docs (https://docs.github.com/en/apps/oauth-apps/building-oauth-apps/scopes-for-oauth-apps)\n【turn6search11】 [wordlim: 200] Crawled: today;   * `X-OAuth-Scopes` lists the scopes your token has authorized. ... `repo`  | Grants full access to public and private repositories including read and write access to code, commit statuses, repository invitations, collaborators, deployment statuses, and repository webhooks. ... Personal access tokens will only be able to perform these actions on organization hooks created by a user. ... `write:packages`  | Grants access to upload or publish a package in GitHub Packages.\n\n--------------------------------------------------------------------------------\nGitHub Privacy Statement - FR translation 2020.08.31 (https://docs.github.com/assets/images/help/site-policy/github-privacy-statement%2807.22.20%29%28fr%29.pdf)\n【turn6search12】 [wordlim: 200] Nous partageons avec des tiers certaines informations agrégées qui ne permettent pas l’identification personnelle, concernant la manière dont nos utilisateurs utilisent GitHub collectivement, ou dont nos utilisateurs répondent à nos autres offres, notamment nos conférences ou événements. Par exemple, nous pourrons compiler des statistiques sur l’activité des licences open source dans GitHub.\n"}],"isError":false,"_meta":{"raw_messages":[{"id":"eba50445-56e1-4c34-bf15-c4357bb36f7e","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://docs.github.com/en/authentication/keeping-your-account-and-data-secure/managing-your-personal-access-tokens","domain":"docs.github.com","title":"Managing your personal access tokens - GitHub Docs","text":"【turn6search0】 [wordlim: 200] Crawled: today;   * Using fine-grained personal access token to contribute to repositories where the user is an outside or repository collaborator. ... If these options are not possible, and you must create a personal access token, consider using another CLI service to store your token securely. ... Combine multiple permissions in the form `&contents=read&pull_requests=write&...`, using as many as needed. ... You do not need to include both `read` and `write` for a permission in your URL — `write` always includes `read`, and `admin` always includes `write`. ... Instead, you must use a GitHub App, OAuth app, or fine-grained personal access token.\n### Permissions\n\nTo set a permission, use its name as a query parameter, with the value specifying the desired access level. Valid access levels are `read`, `write`, and `admin`, but not every permission supports every level — some are `read`-only, some are `write`-only, and only a few accept `admin`.\n\nCombine multiple permissions in the form `&contents=read&pull_requests=write&...`, using as many as needed.\n\nTip\n\nYou do not need to include both `read` and `write` for a permission in your URL — `write` always includes `read`, and `admin` always includes `write`.\n\n#### Account permissions\n\nImportant\n\nAccount permissions can only be used when the current user is the resource owner.\n\nParameter name  | Display name  | Access levels\n--- | --- | ---\n`blocking`  | Block another user  | `read`, `write`\n`codespaces_user_secrets`  | Codespaces user secrets  | `read`, `write`\n`copilot_messages`  | Copilot Chat  | `read`\n`copilot_editor_context`  | Copilot Editor Context  | `read`\n`copilot_requests`  | Copilot requests  | `write`\n`emails`  | Email addresses  | `read`, `write`\n`user_events`  | Events  | `read`\n`followers`  | Followers  | `read`, `write`\n`gpg_keys`  | GPG keys  | `read`, `write`\n`gists`  | Gists  | `write`\n`keys`  | Git SSH keys  | `read`, `write`\n`interaction_limits`  | Interaction limits  | `read`, `write`\n`knowledge_bases`  | Knowledge bases  | `read`, `write`\n`user_models`  | Models  | `read`\n`plan`  | Plan  | `read`\n`private_repository_invitations`  | Private repository invitations  | `read`\n`profile`  | Profile  | `write`\n`git_signing_ssh_public_keys`  | SSH signing keys  | `read`, `write`\n`starring`  | Starring  | `read`, `write`\n`watching`  | Watching  | `read`, `write`\n\nNote\n\nThe `copilot_requests` permission enables making Copilot requests for the given user. These requests count towards the user's premium request allowance. Additional requests beyond the allowance incur overage billing. For more information about Copilot requests and billing, see Requests in GitHub Copilot (legacy).\n\n## Creating a personal access token (classic)\n\nNote\n\nOrganization owners can restrict the access of personal access token (classic) to their organization. If you try to use a personal access token (classic) to access resources in an organization that has disabled personal access token (classic) access, your request will fail with a 403 response. Instead, you must use a GitHub App, OAuth app, or fine-grained personal access token.\n\nWarning\n\nYour personal access token (classic) can access every repository that you can access. GitHub recommends that you use fine-grained personal access tokens instead, which you can restrict to specific repositories. Fine-grained personal access tokens also enable you to specify fine-grained permissions instead of broad scopes.\n\n  1. Verify your email address, if it hasn't been verified yet.\n\n  2. In the upper-right corner of any page on GitHub, click your profile picture, then click Settings.\n\n  3. In the left sidebar, click Developer settings.\n\n  4. In the left sidebar, under Personal access tokens, click Tokens (classic).\n","snippet":"  * Using fine-grained personal access token to contribute to repositories where the user is an outside or repository collaborator. ... If these options are not possible, and you must create a personal access token, consider using another CLI service to store your token securely. ... Combine multiple permissions in the form `&contents=read&pull_requests=write&...`, using as many as needed. ... You do not need to include both `read` and `write` for a permission in your URL — `write` always includes `read`, and `admin` always includes `write`. ... Instead, you must use a GitHub App, OAuth app, or fine-grained personal access token.","pub_date":null,"crawl_date":null,"pub_timestamp":null,"crawl_timestamp":1795540402.0,"ref_id":"turn6search0"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"__internal":{"sonic_browser_tool":{"turn_index":1,"successful_turn_index":1,"execution_mode":"stateless","content":{"turn6search0":{"url":"https://docs.github.com/en/authentication/keeping-your-account-and-data-secure/managing-your-personal-access-tokens","result_type":"web","title":"Managing your personal access tokens - GitHub Docs","ref_type":"search","content_type":null,"source_name":"GitHub Docs","anchor":"  * Using fine-grained personal access token to contribute to repositories where the user is an outside or repository collaborator. ... If these options are not possible, and you must create a personal access token, consider using another CLI service to store your token securely. ... Combine multiple permissions in the form `&contents=read&pull_requests=write&...`, using as many as needed. ... You do not need to include both `read` and `write` for a permission in your URL — `write` always includes `read`, and `admin` always includes `write`. ... Instead, you must use a GitHub App, OAuth app, or fine-grained personal access token.","anchor_type":"optional","lineno":null,"pageno":null,"height":null,"offset":null},"turn6search1":{"url":"https://docs.github.com/en/rest/authentication/permissions-required-for-fine-grained-personal-access-tokens","result_type":"web","title":"Permissions required for fine-grained personal access tokens - GitHub Docs","ref_type":"search","content_type":null,"source_name":"GitHub Docs","anchor":"PUT /repos/{owner}/{repo}/actions/permissions/access  | write  | ... GET /repos/{owner}/{repo}/license  | read  | ... PUT /repos/{owner}/{repo}/contents/{path}  | write  | Multiple permissions are required, or a different permission may be used. ... PUT /user/codespaces/secrets/{secret_name}/repositories/{repository_id}  | write  | Multiple permissions are required, or a different permission may be used.","anchor_type":"optional","lineno":null,"pageno":null,"height":null,"offset":null},"turn6search2":{"url":"https://docs.github.com/en/rest/authentication/permissions-required-for-fine-grained-personal-access-tokens?apiVersion=2026-03-10","result_type":"web","title":"Permissions required for fine-grained personal access tokens - GitHub Docs","ref_type":"search","content_type":null,"source_name":"GitHub Docs","anchor":"For each permission granted to a fine-grained personal access token, these are the REST API endpoints that the app can use. ... When you create a fine-grained personal access token, you grant it a set of permissions. ... To help you choose the correct permissions, you will receive the `X-Accepted-GitHub-Permissions` header in the REST API response. ... PUT /orgs/{org}/actions/permissions/repositories/{repository_id}  | write  | Multiple permissions are required, or a different permission may be used. ... PUT /repos/{owner}/{repo}/contents/{path}  | write  | Multiple permissions are required, or a different permission may be used.","anchor_type":"optional","lineno":null,"pageno":null,"height":null,"offset":null},"turn6search3":{"url":"https://docs.github.com/en/rest/authentication/permissions-required-for-fine-grained-personal-access-tokens?apiVersion=latest","result_type":"web","title":"Permissions required for fine-grained personal access tokens - GitHub Docs","ref_type":"search","content_type":null,"source_name":"GitHub Docs","anchor":"DELETE /orgs/{org}/actions/permissions/repositories/{repository_id}  | write  | Multiple permissions are required, or a different permission may be used. ... PATCH /orgs/{org}/dependabot/repository-access  | write  | ... GET /repos/{owner}/{repo}/collaborators/{username}/permission  | read  |","anchor_type":"optional","lineno":null,"pageno":null,"height":null,"offset":null},"turn6search4":{"url":"https://docs.github.com/en/authentication/keeping-your-account-and-data-secure/managing-your-personal-access-tokens?ref=felix-rieseberg","result_type":"web","title":"Managing your personal access tokens - GitHub Docs","ref_type":"search","content_type":null,"source_name":"GitHub Docs","anchor":"## Pre-filling fine-grained personal access token details using URL parameters ...     https://github.com/settings/personal-access-tokens/new ... Try the URL to create a token with `contents:read` and `metadata:read`, with the given name and description and an expiration date 45 days in the future. You'll see an error message indicating `Cannot find the specified resource owner: octodemo` because you're not a member of the `octodemo` organization. ... Permissions can be set to `read`, `write`, or `admin`, but not every permission supports each of those levels. ... Repository permissions work for both user and organization resource owners.","anchor_type":"optional","lineno":null,"pageno":null,"height":null,"offset":null},"turn6search5":{"url":"https://docs.github.com/en/repositories/managing-your-repositorys-settings-and-features/enabling-features-for-your-repository/managing-github-actions-settings-for-a-repository?algolia-query=fork","result_type":"web","title":"Managing GitHub Actions settings for a repository - GitHub Docs","ref_type":"search","content_type":null,"source_name":"GitHub Docs","anchor":"Anyone with write access to a repository can modify the permissions granted to the `GITHUB_TOKEN`, adding or removing access as required, by editing the `permissions` key in the workflow file. ... By default, when you create a new repository in your personal account, `GITHUB_TOKEN` only has read access for the `contents` and `packages` scopes.","anchor_type":"optional","lineno":null,"pageno":null,"height":null,"offset":null},"turn6search6":{"url":"https://docs.github.com/en/enterprise-cloud%40latest/authentication/keeping-your-account-and-data-secure/managing-your-personal-access-tokens","result_type":"web","title":"Managing your personal access tokens - GitHub Enterprise Cloud Docs","ref_type":"search","content_type":null,"source_name":"GitHub Docs","anchor":"There is a limit of 50 fine-grained personal access tokens you can create. ... Tokens always include read-only access to all public repositories on GitHub. ... Depending on which resource owner and which repository access you specified, there are repository, organization, and account permissions. ... For an overview of which REST API endpoints a fine-grained personal access token can access with each permission, see Permissions required for fine-grained personal access tokens.","anchor_type":"optional","lineno":null,"pageno":null,"height":null,"offset":null},"turn6search7":{"url":"https://docs.github.com/en/enterprise-cloud%40latest/repositories/managing-your-repositorys-settings-and-features/enabling-features-for-your-repository/managing-github-actions-settings-for-a-repository","result_type":"web","title":"Managing GitHub Actions settings for a repository - GitHub Enterprise Cloud Docs","ref_type":"search","content_type":null,"source_name":"GitHub Docs","anchor":"Anyone with write access to a repository can modify the permissions granted to the `GITHUB_TOKEN`, adding or removing access as required, by editing the `permissions` key in the workflow file. ... By default, when you create a new repository in your personal account, `GITHUB_TOKEN` only has read access for the `contents` and `packages` scopes.","anchor_type":"optional","lineno":null,"pageno":null,"height":null,"offset":null},"turn6search8":{"url":"https://docs.github.com/en/rest/actions/permissions","result_type":"web","title":"REST API endpoints for GitHub Actions permissions - GitHub Docs","ref_type":"search","content_type":null,"source_name":"GitHub Docs","anchor":"  * Fine-grained personal access tokens\n\nThe fine-grained token must have the following permission set: ...   * \"Administration\" repository permissions (read) ... `curl -L \\ -X PUT \\ -H \"Accept: application/vnd.github+json\" \\ -H \"Authorization: Bearer <YOUR-TOKEN>\" \\ -H \"X-GitHub-Api-Version: 2026-03-10\" \\ https://api.github.com/repos/OWNER/REPO/actions/permissions/artifact-and-log-retention \\ -d '{\"days\":90}'`","anchor_type":"optional","lineno":null,"pageno":null,"height":null,"offset":null},"turn6search9":{"url":"https://docs.github.com/en/enterprise-cloud%40latest/rest/authentication/permissions-required-for-fine-grained-personal-access-tokens","result_type":"web","title":"Permissions required for fine-grained personal access tokens - GitHub Enterprise Cloud Docs","ref_type":"search","content_type":null,"source_name":"GitHub Docs","anchor":"For each permission granted to a fine-grained personal access token, these are the REST API endpoints that the app can use. ... When you create a fine-grained personal access token, you grant it a set of permissions. ... PUT /orgs/{org}/actions/permissions/repositories/{repository_id}  | write  | Multiple permissions are required, or a different permission may be used. ... GET /repos/{owner}/{repo}/actions/permissions/artifact-and-log-retention  | read  |","anchor_type":"optional","lineno":null,"pageno":null,"height":null,"offset":null},"turn6search10":{"url":"https://docs.github.com/en/enterprise-cloud%40lates…7395 chars truncated…pos/{owner}/{repo}/actions/policies  | write  | \nGET /repos/{owner}/{repo}/actions/policies/{policy_id}  | write  | \n## Repository permissions for \"Metadata\"\n\nEndpoint  | Access  | Additional permissions\n--- | --- | ---\nGET /orgs/{org}/repos  | read  | \nGET /repos/{owner}/{repo}  | read  | \nGET /repos/{owner}/{repo}/collaborators  | read  | \nGET /repos/{owner}/{repo}/collaborators/{username}  | read  | \nGET /repos/{owner}/{repo}/collaborators/{username}/permission  | read  | \nGET /repos/{owner}/{repo}/comments  | read  | \nGET /repos/{owner}/{repo}/comments/{comment_id}  | read  | \nGET /repos/{owner}/{repo}/comments/{comment_id}/reactions  | read  | \nGET /repos/{owner}/{repo}/commits/{commit_sha}/comments  | read  | \nGET /repos/{owner}/{repo}/contributors  | read  | \nGET /repos/{owner}/{repo}/events  | read  | \nGET /repos/{owner}/{repo}/forks  | read  | \nGET /repos/{owner}/{repo}/hash-algorithm  | read  | \nGET /repos/{owner}/{repo}/issue-types  | read  | \n## Repository permissions for \"Workflows\"\n\nEndpoint  | Access  | Additional permissions\n--- | --- | ---\nPUT /repos/{owner}/{repo}/contents/{path}  | write  | Multiple permissions are required, or a different permission may be used. For more information about the permissions, see the documentation for this endpoint.\nDELETE /repos/{owner}/{repo}/contents/{path}  | write  | Multiple permissions are required, or a different permission may be used. For more information about the permissions, see the documentation for this endpoint.\nPOST /repos/{owner}/{repo}/git/refs  | write  | Multiple permissions are required, or a different permission may be used. For more information about the permissions, see the documentation for this endpoint.\nPATCH /repos/{owner}/{repo}/git/refs/{ref}  | write  | Multiple permissions are required, or a different permission may be used. For more information about the permissions, see the documentation for this endpoint.\n","snippet":"PUT /repos/{owner}/{repo}/actions/permissions/access  | write  | ... GET /repos/{owner}/{repo}/license  | read  | ... PUT /repos/{owner}/{repo}/contents/{path}  | write  | Multiple permissions are required, or a different permission may be used. ... PUT /user/codespaces/secrets/{secret_name}/repositories/{repository_id}  | write  | Multiple permissions are required, or a different permission may be used.","pub_date":null,"crawl_date":null,"pub_timestamp":null,"crawl_timestamp":1795548211.0,"ref_id":"turn6search1"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn6search1","minimal_str":"Permissions required for fine-grained personal access tokens - GitHub Docs (https://docs.github.com/en/rest/authentication/permissions-required-for-fine-grained-personal-access-tokens)\n【turn6search1】 [wordlim: 200] Crawled: today; ","fetch_request":"{\"q\":\"site:docs.github.com creating fine-grained personal access token permissions Add permissions Contents Read and write GitHub repository access\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":1055,"upsert_skip_copy":true,"source_name":"GitHub Docs","result_type":"web","__internal":{"cot_search_result_score":6.999889850616455,"cot_search_result_score_cutoff":6.999959230422974}},"recipient":"all","channel":"analysis"},{"id":"f572377d-c360-49fd-a4c5-506d2f247cfe","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://docs.github.com/en/rest/authentication/permissions-required-for-fine-grained-personal-access-tokens?apiVersion=2026-03-10","domain":"docs.github.com","title":"Permissions required for fine-grained personal access tokens - GitHub Docs","text":"【turn6search2】 [wordlim: 200] Crawled: 2 months ago; For each permission granted to a fine-grained personal access token, these are the REST API endpoints that the app can use. ... When you create a fine-grained personal access token, you grant it a set of permissions. ... To help you choose the correct permissions, you will receive the `X-Accepted-GitHub-Permissions` header in the REST API response. ... PUT /orgs/{org}/actions/permissions/repositories/{repository_id}  | write  | Multiple permissions are required, or a different permission may be used. ... PUT /repos/{owner}/{repo}/contents/{path}  | write  | Multiple permissions are required, or a different permission may be used.\n","snippet":"For each permission granted to a fine-grained personal access token, these are the REST API endpoints that the app can use. ... When you create a fine-grained personal access token, you grant it a set of permissions. ... To help you choose the correct permissions, you will receive the `X-Accepted-GitHub-Permissions` header in the REST API response. ... PUT /orgs/{org}/actions/permissions/repositories/{repository_id}  | write  | Multiple permissions are required, or a different permission may be used. ... PUT /repos/{owner}/{repo}/contents/{path}  | write  | Multiple permissions are required, or a different permission may be used.","pub_date":null,"crawl_date":null,"pub_timestamp":null,"crawl_timestamp":1789072105.0,"ref_id":"turn6search2"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn6search2","minimal_str":"Permissions required for fine-grained personal access tokens - GitHub Docs (https://docs.github.com/en/rest/authentication/permissions-required-for-fine-grained-personal-access-tokens?apiVersion=2026-03-10)\n【turn6search2】 [wordlim: 200] Crawled: 2 months ago; ","fetch_request":"{\"q\":\"site:docs.github.com creating fine-grained personal access token permissions Add permissions Contents Read and write GitHub repository access\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":222,"upsert_skip_copy":true,"source_name":"GitHub Docs","result_type":"web","__internal":{"cot_search_result_score":6.999425649642944,"cot_search_result_score_cutoff":6.999959230422974}},"recipient":"all","channel":"analysis"},{"id":"eb2595f3-fd31-4b02-9775-4cbe301c8e9f","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://docs.github.com/en/rest/authentication/permissions-required-for-fine-grained-personal-access-tokens?apiVersion=latest","domain":"docs.github.com","title":"Permissions required for fine-grained personal access tokens - GitHub Docs","text":"【turn6search3】 [wordlim: 200] Crawled: 2 months ago; DELETE /orgs/{org}/actions/permissions/repositories/{repository_id}  | write  | Multiple permissions are required, or a different permission may be used. ... PATCH /orgs/{org}/dependabot/repository-access  | write  | ... GET /repos/{owner}/{repo}/collaborators/{username}/permission  | read  |\n","snippet":"DELETE /orgs/{org}/actions/permissions/repositories/{repository_id}  | write  | Multiple permissions are required, or a different permission may be used. ... PATCH /orgs/{org}/dependabot/repository-access  | write  | ... GET /repos/{owner}/{repo}/collaborators/{username}/permission  | read  |","pub_date":null,"crawl_date":null,"pub_timestamp":null,"crawl_timestamp":1789089405.0,"ref_id":"turn6search3"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn6search3","minimal_str":"Permissions required for fine-grained personal access tokens - GitHub Docs (https://docs.github.com/en/rest/authentication/permissions-required-for-fine-grained-personal-access-tokens?apiVersion=latest)\n【turn6search3】 [wordlim: 200] Crawled: 2 months ago; ","fetch_request":"{\"q\":\"site:docs.github.com creating fine-grained personal access token permissions Add permissions Contents Read and write GitHub repository access\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":147,"upsert_skip_copy":true,"source_name":"GitHub Docs","result_type":"web","__internal":{"cot_search_result_score":6.999221086502075,"cot_search_result_score_cutoff":6.999959230422974}},"recipient":"all","channel":"analysis"},{"id":"874e3d34-4d54-4d28-9e08-da153e22c24c","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://docs.github.com/en/authentication/keeping-your-account-and-data-secure/managing-your-personal-access-tokens?ref=felix-rieseberg","domain":"docs.github.com","title":"Managing your personal access tokens - GitHub Docs","text":"【turn6search4】 [wordlim: 200] Crawled: 5 months ago; ## Pre-filling fine-grained personal access token details using URL parameters ...     https://github.com/settings/personal-access-tokens/new ... Try the URL to create a token with `contents:read` and `metadata:read`, with the given name and description and an expiration date 45 days in the future. You'll see an error message indicating `Cannot find the specified resource owner: octodemo` because you're not a member of the `octodemo` organization. ... Permissions can be set to `read`, `write`, or `admin`, but not every permission supports each of those levels. ... Repository permissions work for both user and organization resource owners.\n","snippet":"## Pre-filling fine-grained personal access token details using URL parameters ...     https://github.com/settings/personal-access-tokens/new ... Try the URL to create a token with `contents:read` and `metadata:read`, with the given name and description and an expiration date 45 days in the future. You'll see an error message indicating `Cannot find the specified resource owner: octodemo` because you're not a member of the `octodemo` organization. ... Permissions can be set to `read`, `write`, or `admin`, but not every permission supports each of those levels. ... Repository permissions work for both user and organization resource owners.","pub_date":null,"crawl_date":null,"pub_timestamp":null,"crawl_timestamp":1782230861.0,"ref_id":"turn6search4"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn6search4","minimal_str":"Managing your personal access tokens - GitHub Docs (https://docs.github.com/en/authentication/keeping-your-account-and-data-secure/managing-your-personal-access-tokens?ref=felix-rieseberg)\n【turn6search4】 [wordlim: 200] Crawled: 5 months ago; ","fetch_request":"{\"q\":\"site:docs.github.com creating fine-grained personal access token permissions Add permissions Contents Read and write GitHub repository access\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":209,"upsert_skip_copy":true,"source_name":"GitHub Docs","result_type":"web","__internal":{"cot_search_result_score":6.999065160751343,"cot_search_result_score_cutoff":6.999959230422974}},"recipient":"all","channel":"analysis"},{"id":"acaca2c7-68d3-4703-8f00-171f63ca277f","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://docs.github.com/en/repositories/managing-your-repositorys-settings-and-features/enabling-features-for-your-repository/managing-github-actions-settings-for-a-repository?algolia-query=fork","domain":"docs.github.com","title":"Managing GitHub Actions settings for a repository - GitHub Docs","text":"【turn6search5】 [wordlim: 200] Crawled: 3 weeks ago; Anyone with write access to a repository can modify the permissions granted to the `GITHUB_TOKEN`, adding or removing access as required, by editing the `permissions` key in the workflow file. ... By default, when you create a new repository in your personal account, `GITHUB_TOKEN` only has read access for the `contents` and `packages` scopes.\n","snippet":"Anyone with write access to a repository can modify the permissions granted to the `GITHUB_TOKEN`, adding or removing access as required, by editing the `permissions` key in the workflow file. ... By default, when you create a new repository in your personal account, `GITHUB_TOKEN` only has read access for the `contents` and `packages` scopes.","pub_date":null,"crawl_date":null,"pub_timestamp":null,"crawl_timestamp":1793778122.0,"ref_id":"turn6search5"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn6search5","minimal_str":"Managing GitHub Actions settings for a repository - GitHub Docs (https://docs.github.com/en/repositories/managing-your-repositorys-settings-and-features/enabling-features-for-your-repository/managing-github-actions-settings-for-a-repository?algolia-query=fork)\n【turn6search5】 [wordlim: 200] Crawled: 3 weeks ago; ","fetch_request":"{\"q\":\"site:docs.github.com creating fine-grained personal access token permissions Add permissions Contents Read and write GitHub repository access\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":161,"upsert_skip_copy":true,"source_name":"GitHub Docs","result_type":"web","__internal":{"cot_search_result_score":6.999045133590698,"cot_search_result_score_cutoff":6.999959230422974}},"recipient":"all","channel":"analysis"},{"id":"3b18e487-30d0-4be2-9b68-539a23bf5609","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://docs.github.com/en/enterprise-cloud%40latest/authentication/keeping-your-account-and-data-secure/managing-your-personal-access-tokens","domain":"docs.github.com","title":"Managing your personal access tokens - GitHub Enterprise Cloud Docs","text":"【turn6search6】 [wordlim: 200] Crawled: 2 days ago; There is a limit of 50 fine-grained personal access tokens you can create. ... Tokens always include read-only access to all public repositories on GitHub. ... Depending on which resource owner and which repository access you specified, there are repository, organization, and account permissions. ... For an overview of which REST API endpoints a fine-grained personal access token can access with each permission, see Permissions required for fine-grained personal access tokens.\n","snippet":"There is a limit of 50 fine-grained personal access tokens you can create. ... Tokens always include read-only access to all public repositories on GitHub. ... Depending on which resource owner and which repository access you specified, there are repository, organization, and account permissions. ... For an overview of which REST API endpoints a fine-grained personal access token can access with each permission, see Permissions required for fine-grained personal access tokens.","pub_date":null,"crawl_date":null,"pub_timestamp":null,"crawl_timestamp":1795342897.0,"ref_id":"turn6search6"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn6search6","minimal_str":"Managing your personal access tokens - GitHub Enterprise Cloud Docs (https://docs.github.com/en/enterprise-cloud%40latest/authentication/keeping-your-account-and-data-secure/managing-your-personal-access-tokens)\n【turn6search6】 [wordlim: 200] Crawled: 2 days ago; ","fetch_request":"{\"q\":\"site:docs.github.com creating fine-grained personal access token permissions Add permissions Contents Read and write GitHub repository access\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":163,"upsert_skip_copy":true,"source_name":"GitHub Docs","result_type":"web","__internal":{"cot_search_result_score":6.998353838920593,"cot_search_result_score_cutoff":6.999959230422974}},"recipient":"all","channel":"analysis"},{"id":"19fac568-4edf-451b-9d17-4488db2a3a87","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://docs.github.com/en/enterprise-cloud%40latest/repositories/managing-your-repositorys-settings-and-features/enabling-features-for-your-repository/managing-github-actions-settings-for-a-repository","domain":"docs.github.com","title":"Managing GitHub Actions settings for a repository - GitHub Enterprise Cloud Docs","text":"【turn6search7】 [wordlim: 200] Crawled: today; Anyone with write access to a repository can modify the permissions granted to the `GITHUB_TOKEN`, adding or removing access as required, by editing the `permissions` key in the workflow file. ... By default, when you create a new repository in your personal account, `GITHUB_TOKEN` only has read access for the `contents` and `packages` scopes.\n","snippet":"Anyone with write access to a repository can modify the permissions granted to the `GITHUB_TOKEN`, adding or removing access as required, by editing the `permissions` key in the workflow file. ... By default, when you create a new repository in your personal account, `GITHUB_TOKEN` only has read access for the `contents` and `packages` scopes.","pub_date":null,"crawl_date":null,"pub_timestamp":null,"crawl_timestamp":1795531912.0,"ref_id":"turn6search7"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn6search7","minimal_str":"Managing GitHub Actions settings for a repository - GitHub Enterprise Cloud Docs (https://docs.github.com/en/enterprise-cloud%40latest/repositories/managing-your-repositorys-settings-and-features/enabling-features-for-your-repository/managing-github-actions-settings-for-a-repository)\n【turn6search7】 [wordlim: 200] Crawled: today; ","fetch_request":"{\"q\":\"site:docs.github.com creating fine-grained personal access token permissions Add permissions Contents Read and write GitHub repository access\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":160,"upsert_skip_copy":true,"source_name":"GitHub Docs","result_type":"web","__internal":{"cot_search_result_score":6.998044490814209,"cot_search_result_score_cutoff":6.999959230422974}},"recipient":"all","channel":"analysis"},{"id":"875c457c-f0f6-46d5-980b-aa69abaf3055","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://docs.github.com/en/rest/actions/permissions","domain":"docs.github.com","title":"REST API endpoints for GitHub Actions permissions - GitHub Docs","text":"【turn6search8】 [wordlim: 200] Crawled: today;   * Fine-grained personal access tokens\n\nThe fine-grained token must have the following permission set: ...   * \"Administration\" repository permissions (read) ... `curl -L \\ -X PUT \\ -H \"Accept: application/vnd.github+json\" \\ -H \"Authorization: Bearer <YOUR-TOKEN>\" \\ -H \"X-GitHub-Api-Version: 2026-03-10\" \\ https://api.github.com/repos/OWNER/REPO/actions/permissions/artifact-and-log-retention \\ -d '{\"days\":90}'`\n","snippet":"  * Fine-grained personal access tokens\n\nThe fine-grained token must have the following permission set: ...   * \"Administration\" repository permissions (read) ... `curl -L \\ -X PUT \\ -H \"Accept: application/vnd.github+json\" \\ -H \"Authorization: Bearer <YOUR-TOKEN>\" \\ -H \"X-GitHub-Api-Version: 2026-03-10\" \\ https://api.github.com/repos/OWNER/REPO/actions/permissions/artifact-and-log-retention \\ -d '{\"days\":90}'`","pub_date":null,"crawl_date":null,"pub_timestamp":null,"crawl_timestamp":1795569164.0,"ref_id":"turn6search8"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn6search8","minimal_str":"REST API endpoints for GitHub Actions permissions - GitHub Docs (https://docs.github.com/en/rest/actions/permissions)\n【turn6search8】 [wordlim: 200] Crawled: today; ","fetch_request":"{\"q\":\"site:docs.github.com creating fine-grained personal access token permissions Add permissions Contents Read and write GitHub repository access\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":169,"upsert_skip_copy":true,"source_name":"GitHub Docs","result_type":"web","__internal":{"cot_search_result_score":6.997544169425964,"cot_search_result_score_cutoff":6.999959230422974}},"recipient":"all","channel":"analysis"},{"id":"082e5c77-ce3c-47c5-ad83-151632c0f578","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://docs.github.com/en/enterprise-cloud%40latest/rest/authentication/permissions-required-for-fine-grained-personal-access-tokens","domain":"docs.github.com","title":"Permissions required for fine-grained personal access tokens - GitHub Enterprise Cloud Docs","text":"【turn6search9】 [wordlim: 200] Crawled: today; For each permission granted to a fine-grained personal access token, these are the REST API endpoints that the app can use. ... When you create a fine-grained personal access token, you grant it a set of permissions. ... PUT /orgs/{org}/actions/permissions/repositories/{repository_id}  | write  | Multiple permissions are required, or a different permission may be used. ... GET /repos/{owner}/{repo}/actions/permissions/artifact-and-log-retention  | read  |\n","snippet":"For each permission granted to a fine-grained personal access token, these are the REST API endpoints that the app can use. ... When you create a fine-grained personal access token, you grant it a set of permissions. ... PUT /orgs/{org}/actions/permissions/repositories/{repository_id}  | write  | Multiple permissions are required, or a different permission may be used. ... GET /repos/{owner}/{repo}/actions/permissions/artifact-and-log-retention  | read  |","pub_date":null,"crawl_date":null,"pub_timestamp":null,"crawl_timestamp":1795553813.0,"ref_id":"turn6search9"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn6search9","minimal_str":"Permissions required for fine-grained personal access tokens - GitHub Enterprise Cloud Docs (https://docs.github.com/en/enterprise-cloud%40latest/rest/authentication/permissions-required-for-fine-grained-personal-access-tokens)\n【turn6search9】 [wordlim: 200] Crawled: today; ","fetch_request":"{\"q\":\"site:docs.github.com creating fine-grained personal access token permissions Add permissions Contents Read and write GitHub repository access\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":177,"upsert_skip_copy":true,"source_name":"GitHub Docs","result_type":"web","__internal":{"cot_search_result_score":6.997465491294861,"cot_search_result_score_cutoff":6.999959230422974}},"recipient":"all","channel":"analysis"},{"id":"7c8a276e-9aed-4cf4-9178-bdc5d6ad4fc4","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://docs.github.com/en/enterprise-cloud%40latest/rest/authentication/permissions-required-for-fine-grained-personal-access-tokens?apiVersion=2022-11-28","domain":"docs.github.com","title":"Permissions required for fine-grained personal access tokens - GitHub Enterprise Cloud Docs","text":"【turn6search10】 [wordlim: 200] Crawled: 3 weeks ago; When you create a fine-grained personal access token, you grant it a set of permissions. ... To help you choose the correct permissions, you will receive the `X-Accepted-GitHub-Permissions` header in the REST API response. ... PUT /repos/{owner}/{repo}/contents/{path}  | write  | Multiple permissions are required, or a different permission may be used. ... PUT /user/codespaces/secrets/{secret_name}/repositories/{repository_id}  | write  | Multiple permissions are required, or a different permission may be used.\n","snippet":"When you create a fine-grained personal access token, you grant it a set of permissions. ... To help you choose the correct permissions, you will receive the `X-Accepted-GitHub-Permissions` header in the REST API response. ... PUT /repos/{owner}/{repo}/contents/{path}  | write  | Multiple permissions are required, or a different permission may be used. ... PUT /user/codespaces/secrets/{secret_name}/repositories/{repository_id}  | write  | Multiple permissions are required, or a different permission may be used.","pub_date":null,"crawl_date":null,"pub_timestamp":null,"crawl_timestamp":1793773014.0,"ref_id":"turn6search10"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn6search10","minimal_str":"Permissions required for fine-grained personal access tokens - GitHub Enterprise Cloud Docs (https://docs.github.com/en/enterprise-cloud%40latest/rest/authentication/permissions-required-for-fine-grained-personal-access-tokens?apiVersion=2022-11-28)\n【turn6search10】 [wordlim: 200] Crawled: 3 weeks ago; ","fetch_request":"{\"q\":\"site:docs.github.com creating fine-grained personal access token permissions Add permissions Contents Read and write GitHub repository access\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":205,"upsert_skip_copy":true,"source_name":"GitHub Docs","result_type":"web","__internal":{"cot_search_result_score":6.996359348297119,"cot_search_result_score_cutoff":6.999959230422974}},"recipient":"all","channel":"analysis"},{"id":"b5348ccb-a510-4f03-98fd-e2f5066b27b2","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://docs.github.com/en/apps/oauth-apps/building-oauth-apps/scopes-for-oauth-apps","domain":"docs.github.com","title":"Scopes for OAuth apps - GitHub Docs","text":"【turn6search11】 [wordlim: 200] Crawled: today;   * `X-OAuth-Scopes` lists the scopes your token has authorized. ... `repo`  | Grants full access to public and private repositories including read and write access to code, commit statuses, repository invitations, collaborators, deployment statuses, and repository webhooks. ... Personal access tokens will only be able to perform these actions on organization hooks created by a user. ... `write:packages`  | Grants access to upload or publish a package in GitHub Packages.\n","snippet":"  * `X-OAuth-Scopes` lists the scopes your token has authorized. ... `repo`  | Grants full access to public and private repositories including read and write access to code, commit statuses, repository invitations, collaborators, deployment statuses, and repository webhooks. ... Personal access tokens will only be able to perform these actions on organization hooks created by a user. ... `write:packages`  | Grants access to upload or publish a package in GitHub Packages.","pub_date":null,"crawl_date":null,"pub_timestamp":null,"crawl_timestamp":1795591649.0,"ref_id":"turn6search11"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web","result_source":"labrador","ref_id":"turn6search11","minimal_str":"Scopes for OAuth apps - GitHub Docs (https://docs.github.com/en/apps/oauth-apps/building-oauth-apps/scopes-for-oauth-apps)\n【turn6search11】 [wordlim: 200] Crawled: today; ","fetch_request":"{\"q\":\"site:docs.github.com creating fine-grained personal access token permissions Add permissions Contents Read and write GitHub repository access\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":158,"upsert_skip_copy":true,"source_name":"GitHub Docs","result_type":"web","__internal":{"cot_search_result_score":6.995055079460144,"cot_search_result_score_cutoff":6.999959230422974}},"recipient":"all","channel":"analysis"},{"id":"1ebeee3f-e34b-40a3-91ae-b910d429cf96","author":{"role":"tool","name":"web.run","metadata":{"real_author":"tool:web.run"}},"create_time":null,"update_time":null,"content":{"content_type":"sonic_webpage","url":"https://docs.github.com/assets/images/help/site-policy/github-privacy-statement%2807.22.20%29%28fr%29.pdf","domain":"docs.github.com","title":"GitHub Privacy Statement - FR translation 2020.08.31","text":"【turn6search12】 [wordlim: 200] Nous partageons avec des tiers certaines informations agrégées qui ne permettent pas l’identification personnelle, concernant la manière dont nos utilisateurs utilisent GitHub collectivement, ou dont nos utilisateurs répondent à nos autres offres, notamment nos conférences ou événements. Par exemple, nous pourrons compiler des statistiques sur l’activité des licences open source dans GitHub.\n","snippet":"Nous partageons avec des tiers certaines informations agrégées qui ne permettent pas l’identification personnelle, concernant la manière dont nos utilisateurs utilisent GitHub collectivement, ou dont nos utilisateurs répondent à nos autres offres, notamment nos conférences ou événements. Par exemple, nous pourrons compiler des statistiques sur l’activité des licences open source dans GitHub.","pub_date":null,"crawl_date":null,"pub_timestamp":null,"crawl_timestamp":null,"ref_id":"turn6search12"},"status":"finished_successfully","end_turn":null,"weight":1.0,"metadata":{"debug_sonic_thread_id":null,"search_engine":"system2-web-pdf","result_source":"labrador","ref_id":"turn6search12","minimal_str":"GitHub Privacy Statement - FR translation 2020.08.31 (https://docs.github.com/assets/images/help/site-policy/github-privacy-statement%2807.22.20%29%28fr%29.pdf)\n【turn6search12】 [wordlim: 200] ","fetch_request":"{\"q\":\"site:docs.github.com creating fine-grained personal access token permissions Add permissions Contents Read and write GitHub repository access\",\"recency\":null,\"domains\":null,\"ignore_domains\":null,\"caller\":null,\"per_engine_overrides\":null}","n_tokens":139,"upsert_skip_copy":true,"result_type":"web-pdf","__internal":{"cot_search_result_score":4.540172576904297,"cot_search_result_score_cutoff":6.999959230422974}},"recipient":"all","channel":"analysis"}],"error":null,"_codex_apps":{"resource_uri":"/connector_openai_search_service/implicit_link::connector_openai_search_service/web_run"}}}
> ```
>
> MCP tool call
>
> codex_apps.search_service.web_run
>
> ```json
> {
> "find": [
>  {
>    "pattern": "Under Permissions",
>    "ref_id": "turn6search0"
>  },
>  {
>    "pattern": "Add permissions",
>    "ref_id": "turn6search0"
>  }
> ],
> "response_length": "short"
> }
> ```
>
> ```text
> Managing your personal access tokens - GitHub Docs (https://docs.github.com/en/authentication/keeping-your-account-and-data-secure/managing-your-personal-access-tokens)
> 【turn7view0】 [wordlim: 200] Crawled: today; Content type: text/html; Source: find({"ref_id":"turn6search0","pattern":"Under Permissions"}); Total lines: 334
> L77: #### 【18†Personal access tokens (classic)】
> L78: 
> L79: Personal access tokens (classic) are less secure. However, some features currently will only work with personal access tokens (classic):
> L80:   * Only personal access tokens (classic) have write access for public repositories that are not owned by you or an organization that you are not a member of.
> L81:   * Outside collaborators can only use personal access tokens (classic) to access organization repositories that they are a collaborator on.
> L82:   * A few REST API endpoints are only available with a personal access tokens (classic). To check whether an endpoint also supports fine-grained personal access tokens, see the documentation for that endpoint, or see 【19†Endpoints available for fine-grained personal access tokens】.
> L83: If you choose to use a personal access token (classic), keep in mind that it will grant access to all repositories within the organizations that you have access to, as well as all personal repositories in your personal account.
> L84: 
> L85: As a security precaution, GitHub automatically removes personal access tokens that haven't been used in a year. To provide additional security, we highly recommend adding an expiration to your personal access tokens.
> L86: ### 【10†Keeping your personal access tokens secure】
> L87: 
> L88: Personal access tokens are like passwords, and they share the same inherent security risks. Before creating a new personal access token, consider if there is a more secure method of authentication available to you:
> L89:   * To access GitHub from the command line, you can use 【20†GitHub CLI】 or 【21†Git Credential Manager†github.com】 instead of creating a personal access token.
> L90:   * When using a personal access token in a GitHub Actions workflow, consider whether you can use the built-in `GITHUB_TOKEN` instead. For more information, see 【22†Use GITHUB_TOKEN for authentication in workflows】.
> L91: If these options are not possible, and you must create a personal access token, consider using another CLI service to store your token securely.
> L92: When using a personal access token in a script, you can store your token as a secret and run your script through GitHub Actions. For more information, see 【23†Using secrets in GitHub Actions】. You can also store your token as a Codespaces secret and run your script in Codespaces. For more information, see 【24†Managing your account-specific secrets for GitHub Codespaces】.
> L93: 
> L94: For more information about best practices, see 【25†Keeping your API credentials secure】.
> L95: ## 【4†Creating a fine-grained personal access token】
> L96: 
> L97: Note
> L98: 
> L99: There is a limit of 50 fine-grained personal access tokens you can create. If you require more tokens or are building automations, consider using a GitHub App for better scalability and management. For more information, see 【26†Deciding when to build a GitHub App】.
> L100: 
> L101:   1. 【27†Verify your email address】, if it hasn't been verified yet.
> L102: 
> L103:   2. In the upper-right corner of any page on GitHub, click your profile picture, then click Settings.
> L104:   3. In the left sidebar, click Developer settings.
> L105: 
> L106:   4. In the left sidebar, under Personal access tokens, click Fine-grained tokens.
> L107: 
> L108:   5. Click Generate new token.
> L109: 
> L110:   6. Under Token name, enter a name for the token.
> L111: 
> L112:   7. Under Expiration, select an expiration for the token. Infinite lifetimes are allowed but may be blocked by a maximum lifetime policy set by your organization or enterprise owner. For more information, See 【28†Enforcing a maximum lifetime policy for personal access tokens】.
> L113:   8. Optionally, under Description, add a note to describe the purpose of the token.
> L114: 
> L115:   9. Under Resource owner, select a resource owner. The token will only be able to access resources owned by the selected resource owner. Organizations that you are a member of will not appear if the organization has blocked the use of fine-grained personal access tokens. For more information, see 【29†Setting a personal access token policy for your organization】.
> L116:   10. Optionally, if the resource owner is an organization that requires approval for fine-grained personal access tokens, below the resource owner, in the box, enter a justification for the request.
> L117: 
> L118:   11. Under Repository access, select which repositories you want the token to access. You should choose the minimal repository access that meets your needs. Tokens always include read-only access to all public repositories on GitHub.
> L119:   12. If you selected Only select repositories in the previous step, under the Selected repositories dropdown, select the repositories that you want the token to access.
> L120: 
> L121:   13. Under Permissions, select which permissions to grant the token. Depending on which resource owner and which repository access you specified, there are repository, organization, and account permissions. You should choose the minimal permissions necessary for your needs.
> L122: The REST API reference document for each endpoint states whether the endpoint works with fine-grained personal access tokens and states what permissions are required in order for the token to use the endpoint. Some endpoints may require multiple permissions, and some endpoints may require one of multiple permissions. For an overview of which REST API endpoints a fine-grained personal access token can access with each permission, see 【30†Permissions required for fine-grained personal access tokens】.
> L123:   14. Click Generate token.
> L124: If you selected an organization as the resource owner and the organization requires approval for fine-grained personal access tokens, then your token will be marked as `pending` until it is reviewed by an organization administrator. Your token will only be able to read public resources until it is approved. If you are an owner of the organization, your request is automatically approved. For more information, see 【31†Reviewing and revoking personal access tokens in your organization】.
> L125: ## 【5†Pre-filling fine-grained personal access token details using URL parameters】
> L126: 
> L127: You can share templates for a fine-grained personal access token via links. By directing users to token creation with relevant fields already completed, you make it easier to automate workflows and improve their developer experience.
> L128: Each supported field can be set using a specific query parameter. All parameters are optional and validated by the token generation form to ensure that the combinations of permissions and resource owner make sense.
> L129: 
> L130: Here is an example URL template, with line breaks for legibility:
> L131: HTTP
> L132: 
> L133:     https://github.com/settings/personal-access-tokens/new
> L134:       ?name=Repo-reading+token
> L135:       &description=Just+contents:read
> L136:       &target_name=octodemo
> L137:       &expires_in=45
> L138:       &contents=read
> L139: 
> L140: 
> L141:     `https://github.com/settings/personal-access-tokens/new
> L142:       ?name=Repo-reading+token
> L143:       &description=Just+contents:read
> L144:       &target_name=octodemo
> L145:       &expires_in=45
> L146:       &contents=read
> L147:     `
> L148: Try the URL to create a token with `contents:read` and `metadata:read`, with the given name and description and an expiration date 45 days in the future. You'll see an error message indicating `Cannot find the specified resource owner: octodemo` because you're not a member of the `octodemo` organization.
> L149: 
> L150: Below are some example URLs that generate the tokens we see most often:
> L151:   * 【32†Read repository contents†github.com】
> L152:   * 【33†Push access to repositories†github.com】
> L153:   * 【34†Update code and open a pull request†github.com】
> L154:   * 【35†Manage Copilot licenses in an organization†github.com】
> L155:   * 【36†Make Copilot requests†github.com】
> L156: ### 【37†Supported query parameters】
> L157: 
> L158: To create your own token template, follow the query parameter details provided in this table:
> L159: Parameter  | Type  | Example Value  | Valid Values  | Description
> L160: --- | --- | --- | --- | ---
> L161: `name`  | string  | `Deploy%20Bot`  | ≤ 40 characters, URL-encoded  | Pre-fills the token's display name.
> L162: `description`  | string  | `Used+for+deployments`  | ≤ 1024 chars, URL-encoded  | Pre-fills the description for the token.
> L163: `target_name`  | string  | `octodemo`  | User or organization slug  | Sets the token's resource target. This is the owner of the repositories that the token will be able to access. If not provided, defaults to the current user's account.
> L164: `expires_in`  | integer  | `30` or `none`  | Integer between 1 and 366, or `none`  | Days until expiration or `none` for non-expiring. If not provided, the default is 30 days, or less if the target has a token lifetime policy set.
> L165: `<permission>`  | string  | `contents=read`  | A series of permission and access levels.  | The permissions the token should have. Permissions can be set to `read`, `write`, or `admin`, but not every permission supports each of those levels.
> L166: ### 【38†Permissions】
> L167: 
> L168: To set a permission, use its name as a query parameter, with the value specifying the desired access level. Valid access levels are `read`, `write`, and `admin`, but not every permission supports every level — some are `read`-only, some are `write`-only, and only a few accept `admin`.
> L169: 
> L170: Combine multiple permissions in the form `&contents=read&pull_requests=write&...`, using as many as needed.
> L171: 
> L172: Tip
> L173: You do not need to include both `read` and `write` for a permission in your URL — `write` always includes `read`, and `admin` always includes `write`.
> L174: #### 【39†Account permissions】
> L175: 
> L176: Important
> L177: 
> L178: Account permissions can only be used when the current user is the resource owner.
> L179: Parameter name  | Display name  | Access levels
> L180: --- | --- | ---
> L181: `blocking`  | Block another user  | `read`, `write`
> L182: `codespaces_user_secrets`  | Codespaces user secrets  | `read`, `write`
> L183: `copilot_messages`  | Copilot Chat  | `read`
> L184: `copilot_editor_context`  | Copilot Editor Context  | `read`
> L185: `copilot_requests`  | Copilot requests  | `write`
> L186: `emails`  | Email addresses  | `read`, `write`
> L187: `user_events`  | Events  | `read`
> L188: `followers`  | Followers  | `read`, `write`
> L189: `gpg_keys`  | GPG keys  | `read`, `write`
> L190: `gists`  | Gists  | `write`
> L191: `keys`  | Git SSH keys  | `read`, `write`
> L192: `interaction_limits`  | Interaction limits  | `read`, `write`
> L193: `knowledge_bases`  | Knowledge bases  | `read`, `write`
> L194: `user_models`  | Models  | `read`
> L195: `plan`  | Plan  | `read`
> L196: `private_repository_invitations`  | Private repository invitations  | `read`
> L197: `profile`  | Profile  | `write`
> L198: `git_signing_ssh_public_keys`  | SSH signing keys  | `read`, `write`
> L199: `starring`  | Starring  | `read`, `write`
> L200: `watching`  | Watching  | `read`, `write`
> L201: Note
> L202: 
> L203: The `copilot_requests` permission enables making Copilot requests for the given user. These requests count towards the user's premium request allowance. Additional requests beyond the allowance incur overage billing. For more information about Copilot requests and billing, see 【40†Requests in GitHub Copilot (legacy)】.
> L204: #### 【41†Repository permissions】
> L205: 
> L206: Repository permissions work for both user and organization resource owners.
> L207: Parameter name  | Display name  | Access levels
> L208: --- | --- | ---
> L209: `actions`  | Actions  | `read`, `write`
> L210: `administration`  | Administration  | `read`, `write`
> L211: `artifact_metadata`  | Artifact metadata  | `read`, `write`
> L212: `attestations`  | Attestations  | `read`, `write`
> L213: `code_quality`  | Code quality  | `read`, `write`
> L214: `security_events`  | Code scanning alerts  | `read`, `write`
> L215: `codespaces`  | Codespaces  | `read`, `write`
> L216: `codespaces_lifecycle_admin`  | Codespaces lifecycle admin  | `read`, `write`
> L217: `codespaces_metadata`  | Codespaces metadata  | `read`
> L218: `codespaces_secrets`  | Codespaces secrets  | `write`
> L219: `statuses`  | Commit statuses  | `read`, `write`
> L220: `contents`  | Contents  | `read`, `write`
> L221: `repository_custom_properties`  | Custom properties  | `read`, `write`
> L222: `vulnerability_alerts`  | Dependabot alerts  | `read`, `write`
> L223: `dependabot_secrets`  | Dependabot secrets  | `read`, `write`
> L224: `deployments`  | Deployments  | `read`, `write`
> L225: `discussions`  | Discussions  | `read`, `write`
> L226: `environments`  | Environments  | `read`, `write`
> L227: `issues`  | Issues  | `read`, `write`
> L228: `merge_queues`  | Merge queues  | `read`, `write`
> L229: `metadata`  | Metadata  | `read`
> L230: `pages`  | Pages  | `read`, `write`
> L231: `pull_requests`  | Pull requests  | `read`, `write`
> L232: `repository_advisories`  | Repository security advisories  | `read`, `write`
> L233: `secret_scanning_alerts`  | Secret scanning alerts  | `read`, `write`
> L234: `secrets`  | Secrets  | `read`, `write`
> L235: `actions_variables`  | Variables  | `read`, `write`
> L236: `repository_hooks`  | Webhooks  | `read`, `write`
> L237: `workflows`  | Workflows  | `write`
> L238: #### 【42†Organization permissions】
> L239: 
> L240: Important
> L241: 
> L242: Organization permissions can only be used if the resource owner is an organization.
> L243: Parameter name  | Display name  | Access levels
> L244: --- | --- | ---
> L245: `organization_api_insights`  | API Insights  | `read`
> L246: `organization_administration`  | Administration  | `read`, `write`
> L247: `organization_user_blocking`  | Blocking users  | `read`, `write`
> L248: `organization_campaigns`  | Campaigns  | `read`, `write`
> L249: `organization_custom_org_roles`  | Custom organization roles  | `read`, `write`
> L250: `organization_custom_properties`  | Custom repository properties  | `read`, `write`, `admin`
> L251: `organization_custom_roles`  | Custom repository roles  | `read`, `write`
> L252: `organization_events`  | Events  | `read`
> L253: `organization_copilot_seat_management`  | GitHub Copilot Business  | `read`, `write`
> L254: `issue_types`  | Issue Types  | `read`, `write`
> L255: `organization_knowledge_bases`  | Knowledge bases  | `read`, `write`
> L256: `members`  | Members  | `read`, `write`
> L257: `organization_models`  | Models  | `read`
> L258: `organization_network_configurations`  | Network configurations  | `read`, `write`
> L259: `organization_announcement_banners`  | Organization announcement banners  | `read`, `write`
> L260: `organization_codespaces`  | Organization Codespaces  | `read`, `write`
> L261: `organization_codespaces_secrets`  | Organization Codespaces secrets  | `read`, `write`
> L262: `organization_codespaces_settings`  | Organization Codespaces settings  | `read`, `write`
> L263: `organization_dependabot_secrets`  | Organization Dependabot secrets  | `read`, `write`
> L264: `organization_code_scanning_dismissal_requests`  | Organization dismissal requests for code scanning  | `read`, `write`
> 
> --------------------------------------------------------------------------------
> Managing your personal access tokens - GitHub Docs (https://docs.github.com/en/authentication/keeping-your-account-and-data-secure/managing-your-personal-access-tokens)
> 【turn7view1】 [wordlim: 200] Crawled: today; Content type: text/html; Source: find({"ref_id":"turn6search0","pattern":"Add permissions"}); Total lines: 334
> No matching text found for "Add permissions"
> ```
>
> </details>
> </details>

在 **GitHub 创建 Fine-grained token 的页面**，往下滚到 **Repository access** 下方的 **Permissions** 区域。

1. **Resource owner** 选 `NickMa8835`。
2. **Repository access** 选 **Only select repositories**，勾选 `vision_final_test`。
3. 在 **Permissions** 里点 **Add permissions**，找 **Contents**，把访问级别设为 **Read and write**。 [GitHub 官方说明](https://docs.github.com/en/authentication/keeping-your-account-and-data-secure/managing-your-personal-access-tokens#creating-a-fine-grained-personal-access-token)

也可以打开[预填了 Contents 写入权限的令牌页面](https://github.com/settings/personal-access-tokens/new?name=vision-final-test&contents=write)，再手动选中你的仓库。

确认后点 **Generate token**。复制令牌，回到原来的终端执行 `git push -u origin main`，在 `Password` 提示处粘贴令牌。

> ❯ git push -u origin main\
> Username for 'https\://github.com': NickMa8835\
> Password for 'https\://NickMa8835@github.com': \
> To https\://github.com/NickMa8835/vision_final_test.git\
> &#x20;! [rejected]        main -> main (fetch first)\
> error: 无法推送一些引用到 'https\://github.com/NickMa8835/vision_final_test.git'\
> hint: Updates were rejected because the remote contains work that you do not\
> hint: have locally. This is usually caused by another repository pushing to\
> hint: the same ref. If you want to integrate the remote changes, use\
> hint: 'git pull' before pushing again.\
> hint: See the 'Note about fast-forwards' in 'git push --help' for details.                  如果令牌就是图片里可以复制的这串指令的话，我把它复制到终端里Password这行，但依然是空白的没有显示任何东西，我直接按回车出现这两行报错i
>
> User context
>
> Images:
> - `https://sdmntprindiasocentral.oaiusercontent.com/files/00000000-8028-8211-93ec-4278fa4bf2a9/raw?se=2026-11-29T07%3A05%3A32Z&sp=r&sv=2026-06-06&sr=b&scid=be0320c3-ae54-41ce-b857-a5c046ad5f90&skoid=0b778285-7b0b-4cdc-ac3b-fb93e8c3686f&sktid=a48cca56-e6da-484e-a814-9c849652bcb3&skt=2026-11-29T01%3A16%3A19Z&ske=2026-11-30T01%3A16%3A19Z&sks=b&skv=2026-06-06&sig=Ztfb7gbQunHW30uJpMWr/n9vdvlDnt%2BAIZfi0dUWKec%3D`

**绿色框里那串可复制的字符就是令牌，终端在 `Password` 处隐藏输入是正常的。** 这次推送被拒绝的原因是 `fetch first`，意思是 GitHub 上的 `main` 已经有你本地没有的提交。

**先撤销截图里露出的令牌。** 回到 GitHub 令牌页面，点截图中上方 **`Nick`** 那一行的 **Delete**，再为 `vision_final_test` 生成新令牌，权限仍选 **Contents → Read and write**。

然后回到原来的 Ubuntu 终端，执行：

```bash
git -c credential.helper= fetch origin
git ls-tree --name-only origin/main
```

`fetch` 会把远程提交下载下来。第二条会列出远程仓库里的文件，帮你确认 GitHub 那边已经有什么。若提示输入密码，在终端粘贴**新令牌**。

如果列表里只有建仓时生成的 `README.md` 等初始文件，就先合并两边的提交，再回到原来的上传步骤：

```bash
git merge --allow-unrelated-histories --no-edit origin/main
git -c credential.helper= push -u origin main
```

**合并成功后再执行推送。** 这样你本地的阶段提交和 GitHub 上的初始提交都会保留。如果出现 `CONFLICT`，先停在合并这一步，把冲突提示贴过来。

> ❯ git -c credential.helper= fetch origin\
> git ls-tree --name-only origin/main\
> Username for 'https\://github.com': NickMa\
> Password for 'https\://NickMa@github.com': \
> remote: Enumerating objects: 3, done.\
> remote: Counting objects: 100% (3/3), done.\
> remote: Total 3 (delta 0), reused 0 (delta 0), pack-reused 0 (from 0)\
> 展开对象中: 100% (3/3), 863 字节 | 863.00 KiB/s, 完成.\
> 来自 https\://github.com/NickMa8835/vision_final_test\
> &#x20;\* [新分支]          main       -> origin/main\
> README.md\

`fetch` 成功了，GitHub 上的 `main` 目前只有 `README.md`。现在把这份 README 合并到你的本地分支，两边的提交记录都会保留。

**先在原来的终端执行合并：**

```bash
git merge --allow-unrelated-histories --no-edit origin/main
```

**合并成功后，再回到上传步骤：**

```bash
git -c credential.helper= push -u origin main
```

如果终端询问身份，`Username` 填 `NickMa8835`，`Password` 粘贴新令牌后按回车。推送成功后，刷新 GitHub 仓库页面。看到 `README.md` 和 `src/ft_detector`，就说明这次阶段提交已经上传。

> 现在开始第三节的内容吧，你先给我梳理一下第三节主要是在做什么，要通过哪些文件来完成，有什么注意事项

**第 3 节做的是位姿解算。** 第 2 节的黄框告诉你装甲板在图像的哪个位置。第 3 节要进一步算出它**相对相机的位置和朝向**，再用 rqt 和 RViz 验证结果。

## 第 3 节怎么做

1. **从每对灯条取四个像素点。** 建议沿用你已经检测到的左右灯条，取每根灯条长轴的两个端点。先在原图上标成 `0、1、2、3`，固定顺序为**左上 → 右上 → 右下 → 左下**。黄框可以继续用来显示识别结果，解算用的是这四个实际特征点。
2. **用 `cv::solvePnP` 解算。** 它需要四个图像点、这四个点在真实装甲板上的位置，以及之前从 `CameraInfo` 缓存的相机内参 `K` 和畸变系数 `D`。它会返回 `tvec` 和 `rvec`，分别表示**装甲板坐标系原点的位置**和**装甲板的旋转**。如果把板的中心定为原点，`tvec` 就表示板中心相对相机的位置。
3. **验证，再发布 TF。** 用 `cv::projectPoints` 把算出的三根坐标轴画回 `/ft/debug/image`，检查轴是否贴在板上、是否跟着板转。再发布 `camera_optical_frame → armor_<id>` 的 TF，让 RViz 能画出装甲板坐标系。这里的 TF 就是两个坐标系之间的平移和旋转关系。

## 会用到哪些文件

| 文件                                              | 要做的事                                                     |
| ------------------------------------------------- | ------------------------------------------------------------ |
| `src/ft_detector/src/image_input.cpp`             | 在配对通过之后取四点、读 `CameraInfo`、解算位姿、画坐标轴并发布 TF。 |
| `src/ft_detector/config/blue_hsv.yaml`            | 可以先沿用这个 YAML，增加大小板各自的几何参数。现有 `blue_mask.launch` 已经会加载它。 |
| `src/ft_detector/CMakeLists.txt` 和 `package.xml` | 增加位姿解算和 TF 用到的依赖。CMake 的 OpenCV 模块列表加 `calib3d`，ROS 侧会用到 `tf2_ros` 和 `geometry_msgs` 等。 |
| `README.md`                                       | 记录四点顺序、尺寸来源、位置单位，以及相机和装甲板坐标系的轴向。 |

## 最容易出错的地方

- **像素点和实物尺寸要一一对应。** 如果选的是灯条端点，就用大小板各自的**灯条中心距和发光长度**。考核第 3 节列的板体尺寸适用于对应的板体选点，灯条端点方案要核对实测值。构造三维点时统一用**米**，这样 `tvec` 也直接以米为单位。
- **时间戳沿用输入图像。** TF 的父坐标系按题目从 `CameraInfo.header.frame_id` 取。你当前素材里是 `camera_optical_frame`，其 `x` 向右、`y` 向下、`z` 向前。
- **先用清楚的单框验收。** 侧身小板误标、半截灯条和双框都会影响解算。先找灯条完整、大小标签正确、比较正对相机的一帧，检查 `z` 为正、量级合理，再慢慢放到转动的画面里看。

**第一小步只做四点标号。** 先在 rqt 里看到 `0、1、2、3` 稳定地落在左右灯条的四个端点上。选点顺序确认后，再接 `solvePnP`，这样报错或结果不对时，能先排除「四点给错了」这个原因。

> 像素点就选灯条端点，采用左上 → 右上 → 右下 → 左下顺序，请为我编写接下来的内容

先做第 3 节的第一步：**从已配对的两根灯条取出四个像素端点，并在 rqt 里标出 `0、1、2、3`。** 这一步沿用你已有的 `cv::RotatedRect`。一根灯条的长轴穿过旋转矩形两条短边的中点，所以那两个中点就是我们要取的端点。

## 1. 在 `image_input.cpp` 里加取端点的函数

把下面的函数放在 **头文件之后、`int main(...)` 之前**。用到 `std::pair` 和 `std::swap`，文件顶部要有 `#include <utility>`。

```cpp
// 返回一根灯条的两个端点，first 是上端，second 是下端。
std::pair<cv::Point2f, cv::Point2f> get_light_endpoints(
    const cv::RotatedRect& light) {
  cv::Point2f corners[4];
  light.points(corners);

  // 相邻的两条边中，较短的一条就是灯条的短边。
  const double edge_01 = cv::norm(corners[1] - corners[0]);
  const double edge_12 = cv::norm(corners[2] - corners[1]);

  cv::Point2f top;
  cv::Point2f bottom;
  if (edge_01 <= edge_12) {
    top = (corners[0] + corners[1]) * 0.5f;
    bottom = (corners[2] + corners[3]) * 0.5f;
  } else {
    top = (corners[1] + corners[2]) * 0.5f;
    bottom = (corners[3] + corners[0]) * 0.5f;
  }

  // 图像的 y 向下增大，所以 y 较小的端点在上面。
  if (top.y > bottom.y) {
    std::swap(top, bottom);
  }
  return {top, bottom};
}
```

`(点 A + 点 B) * 0.5f` 就是分别对两个点的 `x`、`y` 取平均，得到这条边的中点。

## 2. 在画黄框的循环里取四点并标号

找到你现有的 `for (const auto& pair : candidate_pairs)`。在这个循环里，**紧接 `cv::rectangle(...)` 之后、生成 `label` 之前**加：

```cpp
// 用两根灯条中心的 x 判断左右。图像里 x 越小，位置越靠左。
const bool first_is_left = light_candidates[i].center.x <
                           light_candidates[j].center.x;

const auto left_endpoints =
    get_light_endpoints(light_candidates[first_is_left ? i : j]);
const auto right_endpoints =
    get_light_endpoints(light_candidates[first_is_left ? j : i]);

// 每根灯条的 first 是上端，second 是下端。
const std::vector<cv::Point2f> image_points = {
    left_endpoints.first,    // 0：左上
    right_endpoints.first,   // 1：右上
    right_endpoints.second,  // 2：右下
    left_endpoints.second    // 3：左下
};

for (std::size_t point_id = 0; point_id < image_points.size(); ++point_id) {
  const cv::Point2f& point = image_points[point_id];
  const cv::Point pixel(cvRound(point.x), cvRound(point.y));

  cv::circle(debug_image, pixel, 3, cv::Scalar(255, 0, 255), cv::FILLED);
  cv::putText(debug_image, std::to_string(point_id), pixel + cv::Point(5, 8),
              cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(255, 0, 255), 1);
}
```

这里的 `point_id` 是**一个框内的端点编号**，所以每个框都有 `0～3`。黄框旁原来的 `ID=` 仍表示这一帧里的检测编号。`image_points` 保存浮点坐标，画图时才用 `cvRound` 取整，后面解算可以直接用这组浮点坐标。

## 3. 在 rqt 里验收

保存、`catkin_make`，编译成功后重启 `roslaunch ft_detector blue_mask.launch`。在 `/ft/debug/image` 暂停几帧灯条完整的画面，确认 **左灯上端是 `0`、右灯上端是 `1`、右灯下端是 `2`、左灯下端是 `3`**。再看板略微倾斜的画面，确认编号没有交换。

四个编号都对上后，下一步就能给这四个像素点配上**同顺序的实物点**，再接入 `solvePnP`。

> “这一步沿用你已有的 `cv::RotatedRect`。一根灯条的长轴穿过旋转矩形两条短边的中点，所以那两个中点就是我们要取的端点。“关于你说的这里的内容我不是很懂，首先请给我解释一`cv::RotatedRect`这个是什么，作用是什么，然后解释后面的，灯条的长轴是什么，是不是**两根灯条取出四个像素端点，所以**一根灯条取两个点，分别是上下中心的点

**对，你理解对了。一根灯条取两个点，分别是它上端和下端的中心。两根灯条一共取四个点。** 这里的「上下中心」具体指旋转矩形**两条短边的中点**。

### `cv::RotatedRect` 是什么？

它是 OpenCV 用来表示**可以倾斜的矩形**的类型，里面记录了矩形的**中心坐标、两条边的长度和旋转角度**。你之前已经有这一行：

```cpp
const cv::RotatedRect box = cv::minAreaRect(contours[i]);
```

`contours[i]` 是第 `i` 条绿色轮廓。`cv::minAreaRect` 给它套一个面积最小的矩形。灯条斜着时，矩形也可以斜着，这样就能从矩形里读出这根灯条的方向和长度。

### 长轴和端点在哪里？

**长轴就是穿过灯条中心、沿灯条长度方向的那条线。** 它和矩形的两条长边平行，刚好在两个端头分别穿过一条短边的中点。下面把两根灯条画直，方便看编号：

```text
  左灯条         右灯条
  ┌─0─┐         ┌─1─┐
  │ │ │         │ │ │
  │ │ │         │ │ │
  └─3─┘         └─2─┘
```

每根灯条**中间的竖线**就是长轴，数字标在长轴和短边相交的位置。灯条倾斜时，矩形、长轴和两个端点一起倾斜。代码分别取出左右灯条的上、下端点，再按你选定的顺序排列为 **`0` 左上 → `1` 右上 → `2` 右下 → `3` 左下**。

> root@LEGION:\~/ros_ws/catkin_ws# roslaunch ft_detector blue_mask.launch\
> RLException: [blue_mask.launch] is neither a launch file in package [ft_detector] nor is [ft_detector] a launch file name\
> The traceback for the exception was written to the log file\
> 这是怎么回事

这个报错卡在**查找启动文件**这一步。`roslaunch` 要先找到 `ft_detector` 包，再找里面的 `blue_mask.launch`。最常见的原因是，当前终端虽然已经 `cd` 到了 `catkin_ws`，但还没加载这个工作区的 ROS 环境。

**先在你刚才的容器终端执行：**

```bash
source /opt/ros/noetic/setup.bash
source /root/ros_ws/catkin_ws/devel/setup.bash
roslaunch ft_detector blue_mask.launch
```

`cd` 只会切换当前目录，`source devel/setup.bash` 才会让这一个终端找到你自己写的 `ft_detector` 包。

如果 `source` 提示 `devel/setup.bash` 不存在，就先在 `/root/ros_ws/catkin_ws` 里运行 `catkin_make`，编译成功后再执行上面三条。如果 `source` 成功、`roslaunch` 仍然报同样的错，就执行下面两条，把输出贴过来：

```bash
rospack find ft_detector
ls -l /root/ros_ws/catkin_ws/src/ft_detector/launch/blue_mask.launch
```

第一条看 ROS 实际找到了哪个包目录，第二条看启动文件在不在我们预期的位置。

> ok，已经成功**已配对的两根灯条取出四个像素端点，并在 rqt 里标出 `0、1、2、3`了，并且顶点顺序也稳定，接下来该怎么解算和验证**

**四点顺序已经验证，接下来就把四个像素点和四个实物点一一对应，交给 `cv::solvePnP`。** 这轮跑通的标志是：rqt 里能看到画回板上的三根坐标轴，以及 `z=...m` 和 `err=...px` 两个读数。先用灯条完整、大小标签正确的单框画面验收。

## 1. 给四个像素点配上实物尺寸

你选的是灯条长轴的端点，所以每种板需要两个尺寸：

- **`W`** 是左右两根灯条的中心距。
- **`L`** 是一根灯条两个端点之间的长度，对应你图像里标出的上、下点。

把下面这段加到 `config/blue_hsv.yaml`，将 `0.0` 替换成对应的**实测米数**。可以先填一种板，先验收这一种。`0.0` 表示尺寸待填，代码会跳过该种板的解算。

```yaml
armor_geometry:
  small: [0.0, 0.0]  # [灯条中心距 W, 灯条长度 L]，单位 m
  large: [0.0, 0.0]
```

把板中心选为原点，板上向右为 `+X`、向下为 `+Y`，四个实物点就都是 `Z=0`。顺序和你刚验证的像素点一致：

| 编号 | 对应位置 | 实物坐标          |
| ---- | -------- | ----------------- |
| `0`  | 左上     | `(-W/2, -L/2, 0)` |
| `1`  | 右上     | `(+W/2, -L/2, 0)` |
| `2`  | 右下     | `(+W/2, +L/2, 0)` |
| `3`  | 左下     | `(-W/2, +L/2, 0)` |

## 2. 加解算和画轴的函数

`CMakeLists.txt` 里把原来的 OpenCV 模块列表改成 `core imgproc calib3d`，`image_input.cpp` 顶部加 `#include <opencv2/calib3d.hpp>`。

把这个函数放在 **`get_light_endpoints` 后面、`main()` 前面**：

```cpp
std::string draw_armor_pose(const std::vector<cv::Point2f>& image_points,
                            double width_m,
                            double light_length_m,
                            const sensor_msgs::CameraInfo& info,
                            cv::Mat& debug_image) {
  // K[0] 和 K[4] 对应 fx、fy。四点需要围成一个凸四边形。
  if (info.K[0] <= 0.0 || info.K[4] <= 0.0 ||
      !cv::isContourConvex(image_points)) {
    return " PnP invalid";
  }

  const float half_width = static_cast<float>(width_m / 2.0);
  const float half_length = static_cast<float>(light_length_m / 2.0);
  const std::vector<cv::Point3f> object_points = {
      {-half_width, -half_length, 0.0f},
      { half_width, -half_length, 0.0f},
      { half_width,  half_length, 0.0f},
      {-half_width,  half_length, 0.0f}
  };

  // CameraInfo 的 K 是按行存放的 9 个数，D 是畸变系数。
  const cv::Matx33d camera_matrix(info.K.data());
  const cv::Mat distortion(info.D, true);

  // IPPE 适用于这里的平面四点。tvec 的单位随实物点，这里是米。
  cv::Vec3d rvec, tvec;
  if (!cv::solvePnP(object_points, image_points, camera_matrix, distortion,
                    rvec, tvec, false, cv::SOLVEPNP_IPPE) ||
      !cv::checkRange(rvec) || !cv::checkRange(tvec) || tvec[2] <= 0.0) {
    return " PnP invalid";
  }

  // 从板的原点出发，沿 X、Y、Z 各画一段 3 cm 的轴。
  const std::vector<cv::Point3f> axis_points = {
      {0.0f, 0.0f, 0.0f},
      {0.03f, 0.0f, 0.0f},
      {0.0f, 0.03f, 0.0f},
      {0.0f, 0.0f, 0.03f}
  };
  std::vector<cv::Point2f> axis_pixels;
  cv::projectPoints(axis_points, rvec, tvec, camera_matrix, distortion,
                   axis_pixels);

  // BGR 顺序下分别是红、绿、蓝，对应 X、Y、Z。
  const cv::Scalar colors[] = {{0, 0, 255}, {0, 255, 0}, {255, 0, 0}};
  for (int axis = 0; axis < 3; ++axis) {
    cv::line(debug_image, axis_pixels[0], axis_pixels[axis + 1],
             colors[axis], 2, cv::LINE_AA);
  }

  // 把实物四点投回图像，算它们与检测点之间的均方根像素误差。
  std::vector<cv::Point2f> projected_points;
  cv::projectPoints(object_points, rvec, tvec, camera_matrix, distortion,
                   projected_points);
  const double error_px =
      cv::norm(image_points, projected_points, cv::NORM_L2) /
      std::sqrt(static_cast<double>(image_points.size()));

  return cv::format(" z=%.2fm err=%.1fpx", tvec[2], error_px);
}
```

## 3. 接到现有的黄框循环

在 `main()` 中、`on_image` 定义**之前**读取 YAML：

```cpp
std::vector<double> small_geometry;
std::vector<double> large_geometry;
private_node.getParam("armor_geometry/small", small_geometry);
private_node.getParam("armor_geometry/large", large_geometry);
```

在 `on_image` 的捕获列表 `[...]` 末尾加 `, &small_geometry, &large_geometry`。

然后在**画黄框的 `for` 循环里**，找到给 `label` 拼入 `LARGE` / `SMALL` 的地方。把下面这段放在它的**下方、最后显示黄框标签的 `cv::putText(...)` 上方**。前面画紫色 `0～3` 的代码已经生成了 `image_points`，这里直接用它。

```cpp
if (latest_camera_info && has_armor_size_threshold) {
  const bool is_large = pair.x_gap_ratio >= armor_size_threshold;
  const auto& geometry = is_large ? large_geometry : small_geometry;

  if (geometry.size() == 2 && geometry[0] > 0.0 && geometry[1] > 0.0) {
    label += draw_armor_pose(image_points, geometry[0], geometry[1],
                             *latest_camera_info, debug_image);
  } else {
    label += " PnP: geometry pending";
  }
}
```

## 4. 在 rqt 里验证

保存、`catkin_make`，编译成功后重启 `roslaunch ft_detector blue_mask.launch`。先暂停在一帧清楚的画面，按这个顺序看：

1. **轴的原点在板中心附近。** 接近正对时，红轴沿板向右，绿轴沿板向下。蓝轴指向深度方向，正对时投影可能很短，轻微侧转时更容易看。
2. **`err` 较小，轴会随板转动。** `err` 是实物四点投回原图后，与检测到的四点之间的像素误差。先在几帧清楚的画面间比较。如果误差突然增大，回看编号和灯条端点。
3. **用已知距离核对 `z`。** `z` 是沿相机正前方的深度。板大致位于画面中央时，可以和相机到板中心的已知距离比较。**`err` 小只能说明像素投影能对上，米制距离还取决于你填的 `W`、`L` 是否准确。**

这轮先把**一类板的四点、坐标轴和深度**对上。验证通过后，再把同一份 `rvec`、`tvec` 接到 TF。

> 我有几个问题，第一，这里第1部分yaml的wl要填写实测米数，这怎么测量，说的是大小装甲板灯条的实际尺寸还是在录像中画面上灯条的尺寸，第二，我一直很疑惑求位姿，要怎么得到空间距离，我们前面的尺寸都是在已有画面求得的，都是平面尺寸，难道说solvePnp或者projectpoints会根据实际尺寸与画面尺寸，通过比例求空间距离吗，顺便请解释一下这两个分别是做什么的

**YAML 里的 `W` 和 `L` 填装甲板实物的尺寸，单位用米。** 录像里的端点坐标和灯条长度用像素表示。这两套数据一起用，`solvePnP` 才能把画面里的位置换算成有实际尺度的空间位置。

## 1. `W` 和 `L` 怎么量？

你在图像上取的是灯条长轴的两个端点，所以要量实物上对应的距离。

| 参数           | 在实物上量哪里                                               |
| -------------- | ------------------------------------------------------------ |
| `W` 灯条中心距 | 从左灯条**发光区域的中心线**量到右灯条的中心线。尺沿着板面横放。 |
| `L` 灯条长度   | 沿着同一根灯条量，从发光区域**上端的中点**量到**下端的中点**。这两个位置对应你在 rqt 里标出的端点。 |

大小板各量一组，按 `[W, L]` 写进 YAML。尺子如果读出 `50 mm`，写进 YAML 就是 `0.050`。如果手头只有 bag，可以向学长要这批板对应的实测尺寸或标注了侧灯的图纸。**同一帧的像素坐标本身无法给出毫米尺寸。**

## 2. 平面上的四点怎么得到空间距离？

你的比例理解是对的。最简单的情况是板正对相机，两根灯条到相机的深度相同。此时可以近似理解为：

\[
\text{深度 } Z \approx \frac{\text{相机焦距 } f_x\text{（像素）}\times \text{实物灯条中心距 } W\text{（米）}}{\text{图像上的灯条中心距 } w\text{（像素）}}
\]

举个例子，假设 `fx = 1800 px`，实物中心距是 `0.10 m`，图像里相距 `90 px`，算出的深度就是 `1800 × 0.10 ÷ 90 = 2 m`。

这里有两个坐标系。**四个实物点在装甲板自己的坐标系中都满足 `Z=0`**，因为它们都在板面上。整块板可以在相机前方两米处，也可以斜着放。`solvePnP` 求的就是**这张平面在相机坐标系里摆在哪里、朝哪个方向**。板斜过来时，画面宽度也会缩短，所以程序一起看四个点的投影，估计距离和朝向。

## 3. `solvePnP` 和 `projectPoints` 分别做什么？

- **`solvePnP` 是从图像反推位姿。** 输入实物四点、图像四点、相机内参 `K` 和畸变 `D`，得到旋转 `rvec` 和平移 `tvec`。我们把板中心设为原点，所以 `tvec` 表示板中心在相机坐标系里的位置。`tvec[2]` 是沿相机正前方的**深度**。
- **`projectPoints` 是用已有位姿预测像素位置。** 把实物四点和刚算出的位姿给它，它会告诉你这四点应该落在原图哪里。我们把它们与检测点比较，得到 `err`。同样也能把坐标轴的端点投到图上，让你在 rqt 里看轴有没有贴着板转。

**验收时，`err` 和 `z` 要分别检查。** 假如把 `W` 和 `L` 同时填成实际值的两倍，程序可能算出约两倍的深度，四点投回画面却依然能对齐。`err` 用来检查投影是否对得上，`z` 的米制准确性要靠正确的实物尺寸和已知距离来核对。

> 我们学长有给solvepnp配置文件尺寸
>
> User context
>
> Images:
> - `https://sdmntpraustraliaeast.oaiusercontent.com/files/00000000-e750-81fa-8fa3-094e5e786d33/raw?se=2026-11-29T07%3A05%3A27Z&sp=r&sv=2026-06-06&sr=b&scid=be0320c3-ae54-41ce-b857-a5c046ad5f90&skoid=0b778285-7b0b-4cdc-ac3b-fb93e8c3686f&sktid=a48cca56-e6da-484e-a814-9c849652bcb3&skt=2026-11-28T20%3A58%3A19Z&ske=2026-11-29T20%3A58%3A19Z&sks=b&skv=2026-06-06&sig=OAn3V1%2BeZ4Pr7xOp63Eb1gnhKMB7KpVMQIoO3VEktu0%3D`

这份配置可以作为你这一步的尺寸来源。**先核对学长的 `width` 和 `height` 是否对应你选的四个灯条端点**：`width` 是左右灯条的中心距，`height` 是同一根灯条的上、下端点距离。截图只显示了参数名和值，具体选点可以对照学长代码里定义四个实物点的地方。

如果选点定义一致，就把 `config/blue_hsv.yaml` 里的占位值替换成：

```yaml
armor_geometry:
  small: [0.135, 0.060]  # [灯条中心距 W, 灯条长度 L]，单位 m
  large: [0.230, 0.060]
```

图里的 `pnp_method: 6` 对应 OpenCV 的 `SOLVEPNP_IPPE`，和我们代码里选的方法一致。

如果你已经编译过解算代码，保存 YAML 后重启 `roslaunch ft_detector blue_mask.launch` 即可。**先暂停在灯条完整、大小标签正确的一帧**，看 rqt 里是否画出了坐标轴，标签上是否出现 `z=...m` 和 `err=...px`。`err` 用来看四点投影贴不贴合，`z` 再用已知距离核对。README 的尺寸来源可以写「学长提供的 `solvePnP` 配置」。

> 可是文档里给的小装甲板尺寸才120\*125,这里怎么会出现135

**`120 × 125 mm` 是考核文档列出的小板尺寸，`135 × 60 mm` 是学长在 `solvePnP` 配置里用的四点模型尺寸。** 要弄清差异，得看这两组数各自是从哪两个点量到哪两个点。

考核文档给了两种取点方式。取**板体四角**时，宽和高对应板体四角之间的距离。取**左右灯条的四个端点**时，宽对应两根灯条的中心距，高对应一根灯条的上、下端点距离。文档也把这种取法的灯条中心距 `W` 单独标成了「实测」。

学长配置里的高度是 **60 mm**，很像是给灯条端点模型用的。**但截图只有参数名和值，还看不出他的四个像素点具体取在哪里。** 最直接的是看他传给 `solvePnP` 的 `image_points`，或者问他一句：「小板的 `0.135` 是两根灯条的中心距，`0.060` 是发光段的长度吗？」

如果确认是，你用 `[0.135, 0.060]` 就和当前 rqt 里的四个灯条端点对上了。**判断该填哪组值，关键是实物尺寸和像素点量的是同一段距离。**

> `CMakeLists.txt` 里把原来的 OpenCV 模块列表改成 `core imgproc calib3d`这样改opencv的内容还能正常catkin_make

**可以，照常用 `catkin_make`。** 这次是在原来的 `core` 和 `imgproc` 后面加上 `calib3d`。`calib3d` 是 OpenCV 里提供 `solvePnP` 和 `projectPoints` 的模块。

在 `CMakeLists.txt` 里，把原有的 `find_package(OpenCV ...)` 写成：

```cmake
find_package(OpenCV 4 REQUIRED COMPONENTS core imgproc calib3d)
```

你原来的 `target_link_libraries` 已经用了 `${OpenCV_LIBRARIES}`，CMake 查到 `calib3d` 后会通过这个变量把它链接进节点。C++ 文件顶部也要加 `#include <opencv2/calib3d.hpp>`，让编译器认识这两个函数。

保存后在容器里照常执行：

```bash
cd /root/ros_ws/catkin_ws
catkin_make
```

你容器里的 OpenCV 4.2 开发包通常包含这个模块。如果报错明确说找不到 `calib3d`，再用 `dpkg-query -W libopencv-calib3d-dev` 检查该开发包是否安装。

> 现在rqt 里能看到画回板上的三根坐标轴，以及 `z=...m` 和 `err=...px` 两个读数。请给我讲解一下这两个读数分别是什么，它们的意义，然后给我理清楚下一步做什么

**第 3 节的位姿解算和画轴已经跑通。** 现在的两个读数分别回答「板在相机前方多深」和「算出的位姿能把四个点投得多准」。

| 读数        | 含义                                                         | 怎么判断                                                     |
| ----------- | ------------------------------------------------------------ | ------------------------------------------------------------ |
| `z=2.00m`   | 装甲板中心沿相机光轴向前的**深度**，就是 `tvec[2]`。         | 板靠近画面中央时，可以和相机到板中心的已知距离比较。板在画面边缘时，还有横向和纵向偏移，直线距离会比 `z` 大。 |
| `err=2.0px` | 把四个实物点按算出的位姿投回图像，再和你检测到的 `0～3` 四点比较，得到的**均方根像素误差**。 | 值越小，整体对得越贴合。个别点仍可能偏得更多，所以也要看原图里的端点和坐标轴。 |

**`err` 小，`z` 也值得单独核对。** 假如填入的灯条中心距和长度都放大了一倍，算出的深度也可能接近两倍，而四点投回图像仍能对齐。`err` 检查的是图像上的吻合程度，`z` 的米制准确性取决于实物尺寸和相机标定。

## 下一步的顺序

1. **先用清楚的正对帧和轻微侧转帧验位姿。** 看轴的原点是否在板中心附近、侧转时轴是否跟着转，以及 `z` 是否为正、有没有突然跳变。有已知距离时，用靠近画面中央的帧核对 `z`。如果这份 bag 没有距离记录，就先把实际距离精度记作待验证。
2. **把同一份位姿发布成 TF。** 现在 `rvec`、`tvec` 在画轴函数里，下一步要把成功解算的结果取出来。`tvec` 用作平移，`rvec` 转成四元数表示旋转。父坐标系取 `CameraInfo.header.frame_id`，子坐标系用 `armor_<id>`，时间戳沿用输入图像的 `header.stamp`。
3. **在 RViz 验证 TF。** 把 `Fixed Frame` 设为 `camera_optical_frame`，添加 `TF` 显示，观察 `armor_0` 的位置和三根轴是否与 rqt 的结果一致。到这里，第 3 节就可以验收；之后再做第 4 节的 `/ft/detection` 消息。

你现在可以先暂停两种清楚的帧对照一下。**轴的位置、朝向和 `z` 的量级合理后，下一次改代码就接 TF。**

> 现在轴的原点是在板中心附近、侧转时轴是跟着转,Z正面看的值也正常，接着就是发布TF

对，**现在可以发布 TF 了**。我们会用刚才在 rqt 验证过的同一组 `rvec`、`tvec`。`tvec` 直接提供平移，`rvec` 先转成旋转矩阵，再转成 ROS 使用的四元数。

这一轮的验收目标是，**在 RViz 里看到 `camera_optical_frame → armor_0`，它的深度与 rqt 上的 `z` 对得上。**

## 1. 加 ROS 依赖

在 `CMakeLists.txt` 的 `find_package(catkin REQUIRED COMPONENTS ...)` 列表里加上：

```cmake
geometry_msgs
tf2
tf2_ros
```

在 `package.xml` 的 `<package>` 内加上：

```xml
<depend>geometry_msgs</depend>
<depend>tf2</depend>
<depend>tf2_ros</depend>
```

在 `image_input.cpp` 顶部加：

```cpp
#include <geometry_msgs/TransformStamped.h>
#include <tf2/LinearMath/Matrix3x3.h>
#include <tf2/LinearMath/Quaternion.h>
#include <tf2_ros/transform_broadcaster.h>
```

`TransformStamped` 是一条带时间戳的坐标变换消息。`TransformBroadcaster` 负责把它发布到 `/tf`。

## 2. 让画轴函数把位姿交回给调用方

现在 `rvec` 和 `tvec` 都是 `draw_armor_pose` 里的局部变量。先在**这个函数正上方**加一个结构体，把成功解算的结果装在一起：

```cpp
struct ArmorPose {
  cv::Vec3d rvec;
  cv::Vec3d tvec;
  double error_px;
};
```

把函数签名改成下面这样。最后一个参数 `pose` 是引用，函数算成功后就把结果写进去：

```cpp
bool draw_armor_pose(const std::vector<cv::Point2f>& image_points,
                     double width_m,
                     double light_length_m,
                     const sensor_msgs::CameraInfo& info,
                     cv::Mat& debug_image,
                     ArmorPose& pose) {
```

在函数内部做两处修改：

- 原来两处 `return " PnP invalid";` 都改成 `return false;`。
- 函数末尾原来返回 `cv::format(...)` 的地方，换成下面两行：

```cpp
pose = {rvec, tvec, error_px};
return true;
```

这样调用方拿到 `true` 时，就有一份经过检查的位姿，可以继续显示数值和发布 TF。

## 3. 在画黄框的循环里发布 TF

先在 `main()` 里、**`on_image` 定义之前**创建发布器：

```cpp
tf2_ros::TransformBroadcaster tf_broadcaster;
```

在 `on_image` 的捕获列表 `[...]` 末尾补上 **`, &tf_broadcaster`**。

然后找到画黄框的循环。在检查 `geometry` 有效的 `if` 里面，把原来这句 `label += draw_armor_pose(...);` **替换**成：

```cpp
ArmorPose pose{};
if (draw_armor_pose(image_points, geometry[0], geometry[1],
                    *latest_camera_info, debug_image, pose)) {
  label += cv::format(" z=%.2fm err=%.1fpx", pose.tvec[2], pose.error_px);

  // rvec → 3×3 旋转矩阵 → ROS 四元数。
  cv::Matx33d rotation_matrix;
  cv::Rodrigues(pose.rvec, rotation_matrix);

  const tf2::Matrix3x3 tf_rotation(
      rotation_matrix(0, 0), rotation_matrix(0, 1), rotation_matrix(0, 2),
      rotation_matrix(1, 0), rotation_matrix(1, 1), rotation_matrix(1, 2),
      rotation_matrix(2, 0), rotation_matrix(2, 1), rotation_matrix(2, 2));

  tf2::Quaternion rotation;
  tf_rotation.getRotation(rotation);
  rotation.normalize();

  geometry_msgs::TransformStamped transform;
  transform.header.stamp = msg->header.stamp;
  transform.header.frame_id = latest_camera_info->header.frame_id;
  transform.child_frame_id = "armor_" + std::to_string(detection_id);

  transform.transform.translation.x = pose.tvec[0];
  transform.transform.translation.y = pose.tvec[1];
  transform.transform.translation.z = pose.tvec[2];
  transform.transform.rotation.x = rotation.x();
  transform.transform.rotation.y = rotation.y();
  transform.transform.rotation.z = rotation.z();
  transform.transform.rotation.w = rotation.w();

  tf_broadcaster.sendTransform(transform);
} else {
  label += " PnP invalid";
}
```

这段要放在 **`++detection_id` 之前**。这样 rqt 里标为 `ID=0` 的框就对应 TF 里的 `armor_0`。时间戳取的是**这一帧原图的时间戳**，父坐标系取的是 `CameraInfo` 里的相机坐标系。

## 4. 验证发布结果

保存后，在容器的 `/root/ros_ws/catkin_ws` 里执行 `catkin_make`，成功后重启 `roslaunch ft_detector blue_mask.launch`，保持 bag 回放。另开一个容器终端执行：

```bash
source /opt/ros/noetic/setup.bash
rosrun tf tf_echo camera_optical_frame armor_0
```

先用只有一个清楚框的片段验证。终端的 `Translation` 会显示 `[x, y, z]`，其中第三个值应和 rqt 的 `z=...m` 大致一致。再打开 RViz，把 **Fixed Frame** 设为 `camera_optical_frame`，点 **Add → TF**，观察 `armor_0` 的三根轴是否跟着装甲板转。两处都能对上，就完成了第 3 节的 TF 验收。

> “物体点和图像点必须一一对应，顺序错了位姿会完全离谱；先用一张正对装甲板的图检查 z“这句话是什么意思，是要检查z值是否错乱吗

**对，第二句是在检查 `z` 是否合理。** 整句话其实有两项检查，一项看四个点有没有对上，一项看算出来的深度对不对。

**「物体点和图像点一一对应」**，意思是两个数组的同一下标必须指向同一个灯条端点。比如 `object_points[0]` 是实物上左灯条的上端，`image_points[0]` 就必须是画面里那个端点的像素坐标。你现在两组都按 **左上 → 右上 → 右下 → 左下** 排列。即使 `z` 看起来正常，点序错了也可能让坐标轴朝向反过来，所以还要看 rqt 里的 `0～3` 和轴的方向。

**「先用一张正对的图检查 `z`」**，就是挑一帧灯条完整、板靠近画面中央的图，看 `z` 是否为正、数值是否和已知距离接近。比如实物在相机正前方约 `2 m`，就期望 `z` 也在 `2 m` 附近。如果 bag 没有实际距离记录，这一步可以确认正负和量级，精确度要等有已知距离的画面再验证。

你已经确认了**四点编号稳定、坐标轴跟着转、正对时 `z` 的量级正常**。这就达到了接入 TF 前的初步检查目的。

> std::string draw_armor_pose(const std::vector\<cv::Point2f>& image_points,\
> &#x20;                           double width_m,\
> &#x20;                           double light_length_m,\
> &#x20;                           const sensor_msgs::CameraInfo& info,\
> &#x20;                           cv::Mat& debug_image) {             原本的drawarmorpose函数不是string吗，为什么这里改成bool了

对，原来的 `draw_armor_pose` 返回 `std::string`，因为调用它的地方只需要一段要显示在 rqt 上的文字，比如 `z=2.00m err=1.2px`。

**加了 TF 后，调用方需要知道两件事：解算有没有成功，以及算出的位姿数值是多少。** 所以新接口用两个地方交回信息：

- **`bool` 返回值**告诉调用方成没成功。`true` 表示这次可以使用位姿，`false` 表示这次跳过。
- **`ArmorPose& pose`** 把 `rvec`、`tvec` 和误差交回去。这里的 `&` 表示引用，函数写入的是调用方创建的那份 `pose`。

例如函数末尾：

```cpp
pose = {rvec, tvec, error_px};
return true;
```

外面的 `if (draw_armor_pose(..., pose))` 拿到 `true` 后，就能从 `pose.tvec[2]` 取出 `z` 来拼标签，也能用这份 `pose` 发布 TF。**可以记成 `bool` 回答「算成功了吗」，`pose` 回答「算出了什么」。**

> 那原本在`label += draw_armor_pose(...);`后面的else {\
> &#x20;       label += " PnP: geometry pending";\
> &#x20;     }保留吗

**要保留。** `geometry pending` 的 `else` 属于外层的**尺寸检查**，`PnP invalid` 的 `else` 属于内层的**解算结果检查**。这一段的结构应当是：

```cpp
if (geometry.size() == 2 && geometry[0] > 0.0 && geometry[1] > 0.0) {
  ArmorPose pose{};
  if (draw_armor_pose(image_points, geometry[0], geometry[1],
                      *latest_camera_info, debug_image, pose)) {
    label += cv::format(" z=%.2fm err=%.1fpx", pose.tvec[2], pose.error_px);
    // 在这里放前面给你的 TF 发布代码。
  } else {
    label += " PnP invalid";
  }
} else {
  label += " PnP: geometry pending";
}
```

**尺寸还没填好**时，显示 `geometry pending`。**尺寸已填好，但这帧解算失败**时，显示 `PnP invalid`。解算成功才显示深度和误差，并发布 TF。

> catkin_make报错了/root/ros_ws/catkin_ws/src/ft_detector/src/image_input.cpp: In function ‘bool draw_armor_pose(const std::vector\<cv::Point\_\<float> >&, double, double, const CameraInfo&, cv::Mat&, ArmorPose&)’:\
> /root/ros_ws/catkin_ws/src/ft_detector/src/image_input.cpp:112:16: error: cannot convert ‘ArmorPose’ to ‘bool’ in return\
> &#x20; 112 |    return pose = {rvec, tvec, error_px};\
> &#x20;     \|           \~\~\~\~\~^\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\
> &#x20;     \|                |\
> &#x20;     \|                ArmorPose\
> make[2]\: \*\*\* [ft_detector/CMakeFiles/ft_image_input.dir/build.make:63: ft_detector/CMakeFiles/ft_image_input.dir/src/image_input.cpp.o] Error 1\
> make[1]\: \*\*\* [CMakeFiles/Makefile2:2227: ft_detector/CMakeFiles/ft_image_input.dir/all] Error 2\
> make[1]\: \*\*\* Waiting for unfinished jobs....\
> [ 95%] Linking CXX executable /root/ros_ws/catkin_ws/devel/lib/smb_highlevel_controller/obstacle_monitor\
> [ 95%] Built target obstacle_monitor\
> make: \*\*\* [Makefile:141: all] Error 2\
> Invoking "make -j32 -l32" failed\

**第 112 行要拆成两行。** 把 `return pose = {rvec, tvec, error_px};` 换成：

```cpp
pose = {rvec, tvec, error_px};
return true;
```

第一行把解算结果写进调用方传进来的 `pose`。第二行返回 `true`，告诉调用方这次解算成功。原来的写法是把赋值结果 `ArmorPose` 拿来返回，但函数声明的返回类型是 `bool`，所以编译器报错。

按 `Ctrl+S` 保存，再运行 `catkin_make`。

> 先用只有一个清楚框的片段验证。这一步具体怎么操作，我现在代码更新完roulaunch后也开rosrun tf tf_echo camera_optical_frame armor_0了，一直输出“Failure at 1777612216.724327181\
> Exception thrown:"armor_0" passed to lookupTransform argument source_frame does not exist. \
> The current list of frames is:\
> Frame armor_1 exists with parent camera_optical_frame.\
> Frame armor_2 exists with parent camera_optical_frame.\
> Frame armor_3 exists with parent camera_optical_frame.\
> Frame armor_4 exists with parent camera_optical_frame.\
> Frame armor_5 exists with parent camera_optical_frame.\
> Frame armor_6 exists with parent camera_optical_frame.“\

**你的节点已经发布了 TF。** 日志里 `armor_1` 到 `armor_6` 的父坐标系都是 `camera_optical_frame`。当前这条 `tf_echo` 报错，是因为它在查 `armor_0`，而它收到的坐标系里没有这个名字。

### 1. 先查一个已经出现的坐标系

保持 bag 回放。在 **`tf_echo` 的终端**按 `Ctrl+C`，然后执行：

```bash
rosrun tf tf_echo camera_optical_frame armor_1
```

看到 `Translation: [x, y, z]` 和 `Rotation`，就确认 TF 已经能被读到了。`Translation` 的第三个数就是 `z`。

### 2. 再用 rqt 对照一个清楚的框

1. 切到 **bag 回放终端**，按空格暂停，按 `s` 单步前进，找一帧**只有一个清楚的黄框，而且标签上有 `z=...m`** 的画面。如果很难停在那一段，可以在原回放命令里加 `-r 0.25`。
2. 看这个框的 `ID`。比如它写的是 `ID=1`，就查 `armor_1`。如果要换一个 ID，**先启动对应的 `tf_echo`，再恢复回放或单步到下一帧图像**，让它收到新的 TF。
3. 对照相近时刻的 rqt 标签和终端输出，看看两边的 `z` 是否接近。挑单框画面的目的就是方便确认比的是**同一块板**。

如果 rqt 显示 **`ID=0` 且有 `z`**，回放时却一直没有 `armor_0`，就检查代码的顺序。**设置 `transform.child_frame_id` 和拼接 rqt 的 `ID=` 都应在 `++detection_id` 之前**，这样两处会读到同一个编号。如果 `ID=0` 的框显示的是 `PnP invalid` 或 `geometry pending`，这个框没有成功解算，跳过它的 TF 是预期结果。

> rqt明明显示ID=0，且有z但回放一直没有armor_0,你帮我看看代码哪里有问题

<details><summary>2 previous messages</summary>

> 我看一下你上传的 C++ 文件，核对 rqt 标签和 TF 子坐标系取 ID 的顺序。
>
> <details><summary>Explored a file, a search</summary>
>
> - Searched for `detection_id|child_frame_id|sendTransform|draw_armor_pose\(` in `image_input.cpp`
> - Read `./attachments/fdd3b185-3a74-420a-bce3-bcfcdeaa41b8/image_input.cpp`
>
> </details>
> </details>

找到原因了。**第 352 行的 `++detection_id` 执行得太早。** 第 351 行先用 `0` 生成 rqt 标签，紧接着第 352 行把编号加到 `1`，所以第 379 行发布出来的是 `armor_1`。这就解释了为什么 rqt 明明显示 `ID=0` 和 `z`，却查不到 `armor_0`。

**把第 352 行剪切，移到原第 400 行 `cv::putText(...)` 结束之后、第 401 行的 `}` 之前。** 移完后，画黄框的循环末尾应该是：

```cpp
cv::putText(debug_image, label,
            cv::Point(std::max(0, pair_box.x), std::max(16, pair_box.y - 4)),
            cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(0, 255, 255), 1);
++detection_id;
}  // 结束画黄框的循环
```

这样，同一个框的标签和 TF 都用当前编号，处理完整个框后才给下一个框加号。

保存、重新 `catkin_make` 并重启 `blue_mask.launch`。保持 bag 回放，再执行 `rosrun tf tf_echo camera_optical_frame armor_0`。rqt 出现带 `z` 的 `ID=0` 时，终端应能读到它的 TF。

> At time 1777612241.832\
> \- Translation: [0.182, -0.028, 2.204]\
> \- Rotation: in Quaternion [0.407, 0.038, 0.004, 0.913]\
> &#x20;           in RPY (radian) [0.840, 0.067, 0.038]\
> &#x20;           in RPY (degree) [48.129, 3.860, 2.179]\
> At time 1777612242.332\
> \- Translation: [0.328, -0.072, 3.102]\
> \- Rotation: in Quaternion [-0.085, 0.067, 0.003, 0.994]\
> &#x20;           in RPY (radian) [-0.170, 0.135, -0.005]\
> &#x20;           in RPY (degree) [-9.751, 7.736, -0.274]\
> [WARN] [1795785480.376057633, 1777612197.637838044]\: Detected jump back in time of 44.7034s. Clearing TF buffer.\
> Warning: TF_OLD_DATA ignoring data from the past (Possible reasons are listed at http\://wiki.ros.org/tf/Errors%20explained) for frame armor_0 (parent camera_optical_frame) at time 1777612197.632962 according to authority unknown_publisher\
> &#x20;        at line 277 in /tmp/binarydeb/ros-noetic-tf2-0.7.10/src/buffer_core.cpp\
> Warning: TF_OLD_DATA ignoring data from the past (Possible reasons are listed at http\://wiki.ros.org/tf/Errors%20explained) for frame armor_0 (parent camera_optical_frame) at time 1777612197.644990 according to authority unknown_publisher\
> &#x20;        at line 277 in /tmp/binarydeb/ros-noetic-tf2-0.7.10/src/buffer_core.cpp\
> Warning: TF_OLD_DATA ignoring data from the past (Possible reasons are listed at http\://wiki.ros.org/tf/Errors%20explained) for frame armor_0 (parent camera_optical_frame) at time 1777612197.657027 according to authority unknown_publisher\
> &#x20;        at line 277 in /tmp/binarydeb/ros-noetic-tf2-0.7.10/src/buffer_core.cpp\
> Warning: TF_OLD_DATA ignoring data from the past (Possible reasons are listed at http\://wiki.ros.org/tf/Errors%20explained) for frame armor_0 (parent camera_optical_frame) at time 1777612197.669083 according to authority unknown_publisher\
> &#x20;        at line 277 in /tmp/binarydeb/ros-noetic-tf2-0.7.10/src/buffer_core.cpp这是怎么回事\

**`armor_0` 已经能读到了。** 前两段 `Translation` 和 `Rotation` 就是它的 TF。后面的警告出现在 **bag 循环回到片头**时：时间从 `1777612242` 附近跳回了 `1777612197` 附近，正好倒退约一个 bag 的长度（44.7 秒）。

你的回放用了 `--clock -l`。`--clock` 让 ROS 使用录像时间，`-l` 让录像反复播放。回到片头时，TF 监听器会清理缓存，切换期间也可能把片头的消息当作过旧的数据拒收，于是打印 `TF_OLD_DATA`。**TF 继续用原图的时间戳即可**，这是考核要求。

### 怎么做一次清楚的 TF 验收

1. 在 **bag 回放终端**和 **`tf_echo` 终端**分别按 `Ctrl+C`。识别节点保持运行。
2. 重新启动 `rosrun tf tf_echo camera_optical_frame armor_0`。
3. 在回放终端用下面这条命令**只播一遍**。这是你的蓝色 bag，如果当前想测红色，就换成对应的带引号文件路径。

   ```bash
   rosbag play --clock /root/ros_ws/bags/blue_1.bag \
     --topics /hk_camera/image_raw/compressed /hk_camera/camera_info
   ```

播放时，找一帧清楚的 `ID=0`，对照 rqt 的 `z` 和 `Translation` 的第三个数。你贴的 `2.204` 和 `3.102` 来自不同时间，而且 `armor_0` 是**帧内编号**，两次读数可能对应不同的板。**同一时刻对得上，单次播放期间也没有回跳警告**，终端验证这一步就通过了，接下来可以在 RViz 看 TF 坐标轴。

> rorun tf应该不是每一帧都放的吧，现在输出的translation第三个数大部分都是在3上下浮动，和rqt图像里相一致，但我该怎么找同一时刻的rqt与translation来验证

对。**`tf_echo` 会隔一段时间查询一次最新的 TF**，所以终端上看到的只是部分帧。识别节点在每次成功解算时发布 TF，rqt 则显示收到的调试图。要核对同一帧，**直接比较这两条消息的时间戳**最稳妥。

### 用单步回放核对一帧

1. 在 **bag 回放终端**按空格暂停，尽量停在一个有 `ID=0` 和 `z=...m` 的清楚片段。
2. 在一个容器终端执行下面这条，等下一帧调试图的消息头：

   ```bash
   rostopic echo -n 1 /ft/debug/image/header
   ```

3. 在另一个容器终端执行下面这条，等下一条包含 `armor_0` 的 TF：

   ```bash
   rostopic echo -n 1 --filter 'any(t.child_frame_id == "armor_0" for t in m.transforms)' /tf
   ```

4. 回到 **bag 回放终端**，每次按一次 `s`，等一下再看 rqt。`s` 推进一条 ROS 消息，遇到 `CameraInfo` 时画面可能还没动。**rqt 更新到清楚的 `ID=0` 画面、两条命令都输出后，就停下来对照。**

先看两份输出的 **`stamp.secs` 和 `stamp.nsecs` 是否完全相同**。相同就确认是同一帧，再比 TF 的 `translation.z` 和 rqt 的 `z`。比如 TF 是 `3.102`、rqt 是 `3.10 m`，这两个就对上了。如果时间戳不同，就在下一个清楚片段重新挂起这两条命令，再单步取一次。

> 1.『rostopic echo -n 1 /ft/debug/image/headerseq: 7057\
> stamp: \
> &#x20; secs: 1777612204\
> &#x20; nsecs: 310478083\
> frame_id: "camera_optical_frame"\
> \---\
> 』2.『transforms: \
> &#x20; \- \
> &#x20;   header: \
> &#x20;     seq: 0\
> &#x20;     stamp: \
> &#x20;       secs: 1777612204\
> &#x20;       nsecs: 310478083\
> &#x20;     frame_id: "camera_optical_frame"\
> &#x20;   child_frame_id: "armor_0"\
> &#x20;   transform: \
> &#x20;     translation: \
> &#x20;       x: 0.22572328803591882\
> &#x20;       y: -0.06354624787230109\
> &#x20;       z: 3.0549124250664663\
> &#x20;     rotation: \
> &#x20;       x: 0.08424955304420383\
> &#x20;       y: 0.03654860175407491\
> &#x20;       z: -0.02968188149192357\
> &#x20;       w: 0.9953317027166237\
> \---\
> 』两份的输出显示如上，rqt上此时z=3.05,对上了，你看看其他有没有什么问题，另外你前面说到在RViz，把 **Fixed Frame** 设为 `camera_optical_frame`，这是什么意思

**这帧的 TF 核对通过了。** 调试图和 TF 的时间戳都是 `1777612204.310478083`，所以比的是同一帧。TF 里的 `z=3.054912... m` 保留两位小数就是 rqt 上的 `3.05 m`。

其他字段也合理。父坐标系是 `camera_optical_frame`，子坐标系是 `armor_0`。按相机光学坐标系的约定，`x=0.226 m` 表示板中心在相机右侧，`y=-0.064 m` 表示在相机上方，`z=3.055 m` 表示在相机前方。旋转四元数的长度约为 `1`，符合单位四元数的要求。两条消息的 `seq` 可以不同，**对帧看的是时间戳**。

## RViz 的 `Fixed Frame` 是什么？

**它是 RViz 画三维场景时选用的参考坐标系。** 设为 `camera_optical_frame`，就是让 RViz 以相机为原点，把 `armor_0` 画在上面算出的「右边一点、上方一点、前方约三米」的位置。

在能开 rqt 的容器终端运行 `rosrun rviz rviz`，然后在 RViz 里：

1. 在左侧 **Global Options → Fixed Frame** 选 `camera_optical_frame`。
2. 点 **Add → TF → OK**，添加坐标系显示。
3. 开始或恢复 bag 回放，在 **TF** 列表里找 `armor_0`，看它的三根轴是否随画面中的板一起转。

你已经验过**同帧时间戳和深度一致**。现在 RViz 这一步主要验的是，**同一份 TF 能否把板的坐标系画到正确的位置和朝向上**。

> 在 TF 列表里找 armor_0，看它的三根轴是否随画面中的板一起转。这一步是什么意思，怎么做

这一步是要看 **`armor_0` 这组三维坐标轴，会不会跟着你在 rqt 里看到的同一块板改变方向**。rqt 显示相机画面和投影上去的轴，RViz 显示的是 `/tf` 里的三维轴。**RViz 里看到一组三色箭头就够了**，那组三色箭头就是板的坐标系。

### 在 RViz 里操作

1. 保持 rqt 开着，在另一个能打开图形窗口的容器终端执行 `rosrun rviz rviz`。
2. 在 RViz 左侧 **Global Options → Fixed Frame** 选 `camera_optical_frame`，让视图以相机为参考。
3. 点左下角 **Add → TF → OK**。展开左侧新增的 **TF**，勾选 **Show Axes** 和 **Show Names**，再展开下面的 **Frames**，找到并勾选 `armor_0`。
4. 回放 bag。在 rqt 里找一段**同一块板持续显示 `ID=0` 且有 `z`** 的片段。用空格暂停，再按 `s` 单步，先看板接近正对的一帧，再看它稍微侧转的一帧。

在 RViz 里，看标着 `armor_0` 的**那组三色箭头**。切到侧转帧后，这组箭头应当随板改变朝向，而 `camera_optical_frame` 是你的观察基准。**清楚的正对帧和侧转帧都能显示 `armor_0`，并能看到它的轴随板转动**，就完成了这项可视化验收。

> root@LEGION:\~/ros_ws# rosbag play --clock -l /root/ros_ws/bags/blue_1.bag \\\
> \> >   --topics /hk_camera/image_raw/compressed /hk_camera/camera_info\
> [FATAL] [1795790239.030118349]\: Error opening file: /hk_camera/image_raw/compressed\
> 这是怎么回事

你第二行多输入了一个 `>`。**行首第一个 `>` 是 Bash 自动显示的续行提示**，后面那个 `>` 被 Bash 当成了输出重定向，把 `--topics` 当成了输出文件名。于是 `rosbag` 收到 `/hk_camera/image_raw/compressed` 时，把它当成了另一个 bag 文件来打开。

直接在容器终端**整行复制下面这条**，按回车：

```bash
rosbag play --clock -l /root/ros_ws/bags/blue_1.bag --topics /hk_camera/image_raw/compressed /hk_camera/camera_info
```

看到 `Opening /root/ros_ws/bags/blue_1.bag`，接着播放时间开始走，就恢复正常了。以后用反斜杠 `\` 分行时，看到自动出现的 `>`，直接接着输入 `--topics` 即可。

> ok可以了，接下来第三部分还有什么要做的吗

**第 3 节的代码已经跑通，剩下 RViz 验收和 README 记录。** 你已经验证了四点顺序、rqt 上的坐标轴，以及同一帧里 TF 的 `z=3.0549 m` 与 rqt 的 `3.05 m` 一致。

1. **在 RViz 看一次正对和一次侧转。** 把 **Fixed Frame** 设为 `camera_optical_frame`，添加 **TF** 显示，找到 `armor_0`。选同一块板持续标为 `ID=0` 的片段，确认它的三根轴随板转动。如果你已经亲眼看到这个效果，这项就验完了。
2. **在 README 记录你的约定。** 写明四点是左右灯条长轴的端点，顺序是**左上 → 右上 → 右下 → 左下**。装甲板坐标系以板中心为原点，`X` 沿板向右、`Y` 沿板向下、`Z` 按右手定则指向板背一侧。尺寸注明来自学长提供的配置，单位是米。如果录像没有已知距离，把「实际距离精度待实测」记下来。

这两项收尾后，就可以进入**第 4 节 `/ft/detection` 消息发布**，把已经算好的每帧检测结果发给其他节点使用。

> 我记得在git上传时，我在github仓库建了一个readme，然后把github仓库上的内容更新到本地了，那按道理我本地是不是应该有一个readme，但我怎么找不到

**如果当时执行了 `git merge` 并且成功，本地就应该有 `README.md`。** 它在 Git 仓库根目录 `catkin_ws` 里，和 `.gitignore` 同一层。你如果在 VS Code 里只打开了 `src/ft_detector`，就看不到这一层。

先在**之前做 Git 提交的宿主机终端**执行：

```bash
cd ~/ros_ws/catkin_ws
ls -l README.md
```

如果能列出来，直接打开 `~/ros_ws/catkin_ws/README.md` 就可以。容器内对应的路径是 `/root/ros_ws/catkin_ws/README.md`。

如果提示文件不存在，再执行：

```bash
git ls-tree --name-only HEAD -- README.md
git ls-tree --name-only origin/main -- README.md
```

第一条查**本地当前提交**里有没有 README，第二条查**上次从 GitHub 下载的远程提交**。我们之前已经确认第二条能找到它。`git fetch` 会把远程提交下载到 `origin/main`，`git merge` 才会把 README 带进你正在编辑的本地目录。

- **只有第二条输出 `README.md`**，就执行之前的合并命令，再用 `ls -l README.md` 确认：

  ```bash
  git merge --allow-unrelated-histories --no-edit origin/main
  ```

- **第一条也输出 `README.md`，但 `ls` 仍找不到**，说明本地提交里有它，只是当前目录中的文件被删掉了。可以从本地提交恢复这一份文件：

  ```bash
  git restore --source=HEAD -- README.md
  ```

> 找到了并且修改好了，我现在catkin_ws和readme.md同级还有一个.git文件，请问这是干什么的，我还是一直搞不懂git的上传逻辑，可以把整条链路完整1清晰讲一遍吗

**`.git` 是 Git 用来保存本地仓库记录的隐藏目录。** 你当时运行 `git init`，Git 就在 `catkin_ws` 里创建了它。里面保存了提交历史、分支、暂存信息，以及 `origin` 指向哪个 GitHub 仓库。平时你编辑的是 `README.md` 和 `src/` 里的代码，Git 会自动维护 `.git`。

```text
catkin_ws/
├── .git/        Git 的本地记录
├── .gitignore   你写的忽略规则
├── README.md    你刚改好的文档
└── src/         源码
```

## 一次上传是怎么走的

```text
你编辑的文件 ── git add ──→ 暂存区 ── git commit ──→ 本地 main ── git push ──→ GitHub 的 main
```

以你刚修改的 `README.md` 为例：

1. **编辑并保存**。现在新内容在你电脑上的文件里，Git 能看到文件有修改。
2. **`git add -- README.md`**。把这个文件**此刻的内容**选入下一次提交。`add` 之后如果又改了文件，想提交最新版就再 `add` 一次。
3. **`git commit`**。把暂存的修改写进一个本地版本，生成提交号和提交说明。到这一步，进度已经记录在你电脑上的 `.git` 里。
4. **`git push`**。把本地 `main` 上 GitHub 还没有的**提交**上传，让 GitHub 上的 `main` 更新到你的进度。`origin` 就是你之前给这个 GitHub 仓库地址起的简称。

**`git add` 决定这次提交包含哪些改动，`git push` 上传的是已经创建的提交。** 所以编辑完文件、只运行 `git push`，GitHub 页面上看到的仍是上次提交的版本。

## 你之前从 GitHub 拿 README 又是怎么回事？

那次 GitHub 上已经有一个创建 README 的提交，你电脑上也有一个提交代码的版本。`git fetch origin` 把 GitHub 的提交下载到本地，并更新 `origin/main`。你再把 `origin/main` **合并**到本地 `main`，README 才进入你正在编辑的 `catkin_ws` 目录。合并后的版本同时包含最初的 README 和你的代码提交。

## 现在提交刚改好的 README

在 **Ubuntu 宿主机**的 `catkin_ws` 终端执行：

```bash
cd ~/ros_ws/catkin_ws
git add -- README.md
git diff --cached --name-only
```

如果这次只想提交文档，确认列表里只有 `README.md`，然后执行：

```bash
git commit -m "记录装甲板位姿解算与 TF 验证"
git push -u origin main
```

推送成功后刷新 GitHub，打开 `README.md`，能看到你刚补的第 3 节内容，这条链路就走完了。

> 现在还有一个问题，前面我们在调试yaml里lightpair的xy ratio时用的是红灯bag，刚刚我放蓝灯bag发现画面中拍到了杂物，有几条很小的缝隙也被框住了，x在1.15-1.50左右，所以现在应该稍微改一下xratio，你觉得应该怎么改比较好

建议先把 **`min_x_gap_ratio` 调到 `1.60`**。你看到的蓝色杂物框 `x` 在 `1.15～1.50`，属于两根候选灯条靠得太近，所以该调的是**横向间距下限**。

在 `blue_hsv.yaml` 的 `light_pair:` 下，找到已有的这一项，把值改成：

```yaml
  min_x_gap_ratio: 1.60
```

`1.60` 表示两根灯条的横向中心距至少要达到**平均灯条长度的 1.6 倍**。它比你观察到的杂物框上沿 `1.50` 略高，也低于你之前测到的正对小板范围 `2.40～3.00`。

保存后重启 `roslaunch ft_detector blue_mask.launch`。**先回放蓝色 bag 的同一段，确认缝隙上的框消失，再检查红蓝录像里原本能框对的侧身小板。** 如果侧身小板开始漏检，就量一下这些正确框的最小 `x`，再看能否在它和杂物的 `1.50` 之间留出一个分界。

> 我改yaml的值需要进行devel/setup.bash、或者catkin_make吗，请告诉我分别是在修改了什么文件才需要运行这两个指令

**这次只改了 YAML 里的 `min_x_gap_ratio`。** 在原来启动识别节点的终端里，保存文件、按 `Ctrl+C` 停掉旧节点，然后重新运行 `roslaunch ft_detector blue_mask.launch` 就够了。节点会在启动时读入新的阈值。

## 什么时候运行 `catkin_make`？

`catkin_make` 负责**编译代码和生成构建产物**。

| 改了什么                                                     | 接下来怎么做                                                 |
| ------------------------------------------------------------ | ------------------------------------------------------------ |
| `.yaml` 参数、`.launch` 启动配置                             | 保存后重启 `roslaunch`。                                     |
| `.cpp`、`.h`、`.hpp`                                         | 在 `catkin_ws` 根目录运行 `catkin_make`，编译成功后重启节点。 |
| `CMakeLists.txt`、`package.xml` 里的构建依赖，或 `.msg` 消息定义 | 从 `catkin_ws` 根目录运行 `catkin_make`，让构建系统重新处理配置或生成消息代码。 |
| `README.md`、`.gitignore`                                    | 保存文件即可。                                               |

## 什么时候运行 `source devel/setup.bash`？

**主要看你用的是哪个终端。** `source` 给**当前终端**加载工作区环境，让 `roslaunch` 等命令能找到你的 `ft_detector` 包。在原来已经加载过的终端里，可以直接重启 launch。新开的容器终端可以按下面的顺序启动：

```bash
cd /root/ros_ws/catkin_ws
source devel/setup.bash
roslaunch ft_detector blue_mask.launch
```

如果是第一次编译这个工作区，先运行 `catkin_make` 生成 `devel/setup.bash`，再 `source`。**记住三个动作就行：改代码要编译，新终端要加载环境，改 YAML 要重启节点。**

> 现在这里有两个问题，1.min_x_gap_ratio现在1.6了，杂物框减少了很多，只剩下极少数x=1.8-2.2，x还能再微调一下吗。2.有其中一块装甲板，从侧身转过开-正面-侧身转走的过程中只有极少数帧正确检测且框住了，出现时大部分帧没有检测到，从框住的几帧看，xy值都正常，所以应该角度问题，请指导我调整一下

**建议先排查那块板为什么漏检，再微调 `x` 下限。** 如果它在侧转时本来就因为两根灯条靠得太近而被筛掉，先提高下限会让漏检更明显，也会干扰你判断角度参数有没有用。

## 先查漏检，再决定是否放宽角度

在 rqt 里暂停到**原图灯条清楚、却没有黄框**的一帧，看两根灯条上的绿色轮廓。

- **缺一条绿轮廓，或者只圈到半截**，问题先出在 HSV、轮廓或面积筛选。放宽配对角度也找不回缺掉的灯条。
- **两根灯条的绿轮廓都完整**，才试配对角度。你看到的正常 `x`、`y` 来自**已经成功画框的几帧**，漏检帧仍可能卡在别的条件上。

`max_angle_difference_deg` 限制的是**两根灯条彼此的方向差**。比如两根灯条都朝同一方向斜了 `30°`，它们的方向差仍是 `0°`。如果你现在用的是 `20.0`，可以先在 `light_pair` 下**只改这一项**做对照：

```yaml
  max_angle_difference_deg: 30.0
```

保存、重启 launch，回放同一个片段。如果原先漏掉的正确框恢复了，再试 `25.0`，看能否保住这些框，同时避免红色 bag 里之前的跨板错配。如果 `30.0` 也没明显改善，就恢复 `20.0`，下一步查**没画框时是哪项配对条件失败，还是两个候选对共用了灯条**。

## 再试横向间距下限 `2.25`

剩余杂物框的 `x` 上沿是 `2.20`，而你之前测到的正对小板下沿约是 `2.40`。**`2.25` 是适合先试的值**：

```yaml
  min_x_gap_ratio: 2.25
```

用同一段蓝色录像确认杂物框有没有消失，再检查**原来能框对的侧身小板**能不能留下。正对小板的读数支持这次试调，侧身小板实测能不能保住，才决定 `2.25` 能否留下。两次试验都只改 YAML，**保存后重启 launch 即可**。

> ok，可以了，我想先记录一下目前为止的进度该怎么做，commit就好还是得push，如果我开发过程一直commit最后再push会完整记录每个阶段吗

**记录进度时，`commit` 就够了，它会把这个阶段保存在本地。最后一次 `push` 会把 `main` 上所有尚未上传的提交一起推到 GitHub，每个阶段的提交号和说明都能看到。** 所以你可以开发时多次 `commit`，最后统一 `push`。

不过，**这次建议提交后顺手推送**。你已经验过第 3 节的位姿解算和 TF，这是一个适合保存到远程的阶段。

在 **Ubuntu 宿主机**执行：

```bash
cd ~/ros_ws/catkin_ws
git status --short
git add -- src/ft_detector README.md
git diff --cached --name-only
```

确认最后一条列出的是这次要记录的源码、YAML、构建配置和 README，再执行：

```bash
git commit -m "完成装甲板位姿解算与 TF 发布验证"
git push -u origin main
```

推送后，在 GitHub 仓库的 **Commits** 页面确认能看到之前的「图像接入与红蓝装甲板识别」和这次的「位姿解算与 TF」两笔阶段提交。

以后记住这个分工就行：**每做完一个可验证的阶段就 `commit`，想同步到 GitHub 时就 `push`。** 最终提交版确定后，再给对应的提交打 `vision-final-test-submit` 标签并推送。

> 现在，请你给我讲一下第四部分的任务，是需要编写新节点吗

**第 4 节继续用现有的 `ft_image_input` 节点。** 你已经能在 rqt 看识别结果，也能在 RViz 看 TF。现在给同一个节点加一个发布者，把**每帧的检测结果整理成 ROS 消息**，发布到 `/ft/detection`。第 6 节才会新建跟踪节点，让它订阅这条话题。

## `/ft/detection` 要发什么？

一条消息对应一帧图像，里面有一个 `header` 和一组 `detections`。同一帧识别到两块板，数组里就有两条记录。

| 字段                              | 从你现有代码哪里取                                           |
| --------------------------------- | ------------------------------------------------------------ |
| `header.stamp`、`header.frame_id` | 输入图像的时间戳和相机坐标系。                               |
| `id`                              | 你已在 rqt 里画出的帧内编号，和 `armor_<id>` 对应。          |
| `is_red`                          | 当前这对灯条来自红色还是蓝色掩膜。                           |
| `is_large_armor`                  | 当前的 `LARGE` / `SMALL` 判断。                              |
| `pose`                            | 第 3 节已经算出的位姿。位置用米，姿态用你发布 TF 时算出的四元数。 |

**关键是每帧发一次。** 处理红、蓝掩膜时，把解算成功的板逐个加入数组。等两种颜色都处理完，再把整帧的结果发布出去。如果这一帧没有有效位姿，就发布一个带时间戳的空数组。将来的跟踪节点收到它，就知道这一帧没有观测。

## 要改哪些文件？

1. **在 `ft_detector/msg/` 新建两个消息定义。** 一个表示单块板的检测结果，例如 `ArmorDetection.msg`。另一个表示整帧结果，例如 `ArmorDetections.msg`。
2. **改 `CMakeLists.txt` 和 `package.xml`。** 配置 catkin 根据 `.msg` 生成 C++ 能用的消息类型。
3. **改 `image_input.cpp`。** 创建 `/ft/detection` 发布者，在现有的位姿成功分支里填好每块板的数据，在红蓝循环结束后发布。现有调试图也能用来对照这些字段。

**验收时**，用 `rostopic echo /ft/detection` 看消息。先暂停在清楚的单板画面，核对消息里的 `id`、颜色、大小和 `position.z` 是否和 rqt 对上，再用多板画面检查数组里能否同时收到多条记录。

下一小步先写两个 `.msg` 文件，让 catkin 把消息类型生成出来。

> 请为我提供第四部分的代码修改指导

第 4 节就在现有的 `ft_image_input` 里加 `/ft/detection` 发布者。**每次位姿解算成功，就把这块板加入数组。等红蓝两种掩膜都处理完，再把整帧的结果发一次。** 位置和姿态直接取你刚才验证过的 TF 数据。

## 1. 创建两个 `.msg` 文件

在 `src/ft_detector/` 下创建 `msg/` 目录。先创建 `msg/ArmorDetection.msg`，它描述**一块板**：

```text
int32 id
bool is_red
bool is_large_armor
geometry_msgs/Pose pose
```

再创建 `msg/ArmorDetections.msg`，它描述**一帧图像的检测结果**：

```text
std_msgs/Header header
ft_detector/ArmorDetection[] detections
```

`[]` 表示数组。一帧识别出两块板，`detections` 就装两条记录。`header` 统一记录这一帧图像的时间戳和相机坐标系。

## 2. 配置 catkin 生成消息类型

在 `package.xml` 的 `<package>` 内补上这三项。你发布 TF 时已经加过 `geometry_msgs`。

```xml
<depend>std_msgs</depend>
<build_depend>message_generation</build_depend>
<exec_depend>message_runtime</exec_depend>
```

在 `CMakeLists.txt` 已有的 `find_package(catkin REQUIRED COMPONENTS ...)` 列表里加上 `std_msgs` 和 `message_generation`。然后把原来的 `catkin_package()` 换成：

```cmake
add_message_files(FILES
  ArmorDetection.msg
  ArmorDetections.msg
)

generate_messages(DEPENDENCIES
  std_msgs
  geometry_msgs
)

catkin_package(CATKIN_DEPENDS
  message_runtime
  std_msgs
  geometry_msgs
)
```

再在现有的 `add_executable(ft_image_input src/image_input.cpp)` **正下方**加：

```cmake
add_dependencies(ft_image_input
  ${${PROJECT_NAME}_EXPORTED_TARGETS}
  ${catkin_EXPORTED_TARGETS}
)
```

这行告诉 `catkin_make` **先从 `.msg` 生成 C++ 头文件，再编译 `ft_image_input`**。下面的 C++ 就会用到这些生成的头文件。

## 3. 在 `image_input.cpp` 里组装并发布

**文件顶部**加：

```cpp
#include <ft_detector/ArmorDetection.h>
#include <ft_detector/ArmorDetections.h>
```

**在 `main()` 里、`on_image` 定义之前**，可以紧挨 `tf_broadcaster` 创建发布者：

```cpp
const ros::Publisher detection_pub =
    node.advertise<ft_detector::ArmorDetections>("/ft/detection", 1);
```

在 `on_image` 的捕获列表 `[...]` 末尾加 `, &detection_pub`。

**在 `on_image` 内，找到 `int detection_id = 0;`。** 在它的下方、进入红蓝掩膜循环之前加：

```cpp
// 每次收到一帧图像，就创建一份新的检测结果。
ft_detector::ArmorDetections frame_detections;
frame_detections.header = msg->header;
```

**找到发布 TF 的 `tf_broadcaster.sendTransform(transform);`。** 在这行正下方加下面的代码。这个位置还在**位姿解算成功的分支里**，也在 `++detection_id` 之前，所以消息、rqt 标签和 TF 会用同一个 ID。

```cpp
ft_detector::ArmorDetection detection;
detection.id = detection_id;
detection.is_red = (color_index == 1);  // 当前循环中 0 是蓝色，1 是红色。
detection.is_large_armor = is_large;

// TF 和检测消息共用同一份位置和四元数。
detection.pose.position.x = transform.transform.translation.x;
detection.pose.position.y = transform.transform.translation.y;
detection.pose.position.z = transform.transform.translation.z;
detection.pose.orientation = transform.transform.rotation;

frame_detections.header.frame_id = transform.header.frame_id;
frame_detections.detections.push_back(detection);
```

**最后找到发布调试图的 `debug_pub.publish(output_image.toImageMsg());`。** 在它正下方加：

```cpp
detection_pub.publish(frame_detections);
```

这个位置已经在红蓝循环外面。**一帧有几块板就发几条记录，解算成功的板为零时就发一个空数组。** 两种情况下，消息都保留这帧图像的时间戳。

## 4. 编译和验收

保存文件，在容器内运行：

```bash
cd /root/ros_ws/catkin_ws
catkin_make
```

编译成功后，停掉旧的识别节点，在该工作区执行：

```bash
source devel/setup.bash
roslaunch ft_detector blue_mask.launch
```

保持 bag 回放。在另一个**容器终端**执行：

```bash
source /root/ros_ws/catkin_ws/devel/setup.bash
rostopic echo -n 1 --filter 'len(m.detections) > 0' /ft/detection
```

先用清楚的单板片段核对 **`id`、`is_red`、`is_large_armor` 和 `pose.position.z`**。例如 rqt 显示 `ID=0 R ... LARGE z=3.05m`，对应消息应读到 `id: 0`、`is_red: True`、`is_large_armor: True`，以及约 `3.05` 的 `z`。再找一帧有两块板的画面，确认**同一条消息的 `detections` 里包含两条不同 ID 的记录**。

> 这里开头创建的两个msg是被image_input.cpp订阅吗，我以为是cpp测得数据再向外发送msg

**你的理解是对的。`image_input.cpp` 先算出检测结果，再把结果发到 `/ft/detection`。**

两个 `.msg` 文件规定的是**消息格式**。`ArmorDetection.msg` 规定一块板要有哪些字段，`ArmorDetections.msg` 规定一帧要带一个消息头和一组检测结果。`catkin_make` 会根据它们生成 C++ 类型，`image_input.cpp` 通过 `#include` 使用这些类型。

比如一帧里检测到两块板，C++ 会填好两个 `ArmorDetection` 对象，把它们放进同一个 `ArmorDetections` 对象的 `detections` 数组，最后用 `detection_pub.publish(frame_detections)` **发一次**。

```text
图像和 CameraInfo
    ↓ image_input.cpp 订阅并接收
识别、配对、解算位姿
    ↓ 按 .msg 定义填入数据
发布整帧结果到 /ft/detection
    ↓
rostopic echo 接收并显示
```

所以，**你的节点是图像和相机参数的订阅者，也是 `/ft/detection` 的发布者**。现在用 `rostopic echo` 接收来验收，第 6 节再让跟踪节点订阅这条话题。

> 这里的msg需要写什么，写你给我的纯文本吗，可是你的文本直接规定了red和large

对，**把下面的纯文本直接写进对应的 `.msg` 文件**。`bool is_red` 的意思是「这条记录有一个名叫 `is_red` 的布尔字段」，和在 C++ 结构体里声明成员类似。**具体填 `true` 还是 `false`，由 C++ 处理每一帧时决定。**

`msg/ArmorDetection.msg` 写这四行：

```text
int32 id
bool is_red
bool is_large_armor
geometry_msgs/Pose pose
```

`msg/ArmorDetections.msg` 写这两行：

```text
std_msgs/Header header
ft_detector/ArmorDetection[] detections
```

然后在 `image_input.cpp` 里给每条检测填值：

```cpp
detection.is_red = (color_index == 1);
detection.is_large_armor = is_large;
```

按我们代码的约定，红板的 `is_red` 是 `true`，蓝板是 `false`。大板的 `is_large_armor` 是 `true`，小板是 `false`。比如同一帧里有一块红色大板和一块蓝色小板，它们就会用**同一个消息格式**，各自填上不同的值。

> **`int detection_id = 0`是做什么的，为什么直接让id为0,而且没看到对它的++**

`int detection_id = 0;` 是**这一帧的编号计数器**。它在 `on_image` 回调里，所以每收到一帧新图像，就从 `0` 开始编号。第一个框用 `0`，处理完加 `1`，第二个框就用 `1`。红蓝循环共用这个计数器，所以同一帧的编号不会重复。

**`++detection_id` 在后面画黄框的循环末尾。** 之前修 `armor_0` 查不到的问题时，我们把它移到了 `cv::putText(...)` 后面。第 4 节的代码只是在现有流程中加消息发布，所以没再写一次 `++`。

你可以按 `Ctrl+F` 搜 `++detection_id`。这一对灯条的处理顺序应该是：

```text
用当前 ID 填 TF 和检测消息
          ↓
用同一个 ID 画 rqt 标签
          ↓
++detection_id，给下一个框用
```

如果文件里确实没搜到，就在画黄框的循环内，**最终显示 `label` 的 `cv::putText(...)` 后面、循环结束的 `}` 前面**补上一行 `++detection_id;`。保留在这个位置，三个输出的编号就能对上。

> root@LEGION:\~/ros_ws# rostopic echo -n 1 --filter 'len(m.detections) > 0' /ft/detection\
> header: \
> &#x20; seq: 1664\
> &#x20; stamp: \
> &#x20;   secs: 1777612238\
> &#x20;   nsecs: 806748421\
> &#x20; frame_id: "camera_optical_frame"\
> detections: \
> &#x20; \- \
> &#x20;   id: 0\
> &#x20;   is_red: False\
> &#x20;   is_large_armor: False\
> &#x20;   pose: \
> &#x20;     position: \
> &#x20;       x: 0.36168408016539805\
> &#x20;       y: -0.027389154951619428\
> &#x20;       z: 2.0102616299143814\
> &#x20;     orientation: \
> &#x20;       x: 0.4347169412393313\
> &#x20;       y: 0.07482886006004329\
> &#x20;       z: -0.06741281826220022\
> &#x20;       w: 0.894917501580778\

**第 4 节的单板消息已经发布成功。** 这条 `/ft/detection` 表示程序在这一帧报出了 **`ID=0` 的蓝色小板**，相机坐标系是 `camera_optical_frame`，中心深度约 **`2.01 m`**，姿态四元数的长度也约为 `1`。

如果你刚才是单步到这一帧，rqt 上的同一个框应标着 `ID=0 B ... SMALL z=2.01m`。这就能核对出：**图上显示的结果和发给其他节点的消息一致。**

接下来验**一帧有多块板**的情况。保持 bag 回放，在容器终端执行：

```bash
rostopic echo -n 1 --filter 'len(m.detections) >= 2' /ft/detection
```

它会等到一条至少有两项检测的消息。暂停看对应画面，确认**两项的 `id` 不同，而且分别对应画面上两块真实的板**。这样也能排除把同一块板的偶发双框误当成多板验收。单板和多板都对上后，第 4 节就可以收尾了。

> 好了，现在第四节是不是就算完成了，我刚刚看了文档作业要求，这里面的参数都是什么“要求： header.stamp 用图像时间戳， frame_id 用相机 frame；不能有 NaN；单位统一米；\
> rostopic echo /ft/detection 能看到合理字段；用 rqt_image_view 看 debug 图。”

**按你刚才的验证，第 4 节可以收尾了。** `/ft/detection` 已经有数据，你也验过了单板和多板。文档这几句讲的是**消息字段的要求和验收方法**。

| 要求                            | 在你项目里是什么意思                                         |
| ------------------------------- | ------------------------------------------------------------ |
| `header.stamp` 用图像时间戳     | **这一条检测来自哪一帧，就用哪一帧的时间。** 你的 `frame_detections.header = msg->header;` 会把输入图像的时间戳复制过来。 |
| `frame_id` 用相机 frame         | 说明 `pose.position` 的 `x、y、z` **是以哪个坐标系为参考**。你这里是 `camera_optical_frame`。黄框上的 `ID=0` 则是当前帧里的检测编号。 |
| 不能有 `NaN`                    | `NaN` 表示计算得到的值无效。位置和四元数都应是有限数值。你现在只把解算成功的位姿加入 `detections`。 |
| 单位统一米                      | `pose.position.x/y/z` 都用米，例如你贴的 `z=2.01026...`，表示沿相机光轴向前约 `2.01 m`。四元数没有单位，调试图上的 `err` 仍用像素。 |
| `rostopic echo` 能看到合理字段  | 终端读到的编号、颜色、大小和位姿应与对应画面对得上。你贴的那条表示 `ID=0`、蓝色、小板、`z≈2.01 m`。 |
| 用 `rqt_image_view` 看 debug 图 | 在 rqt 选 `/ft/debug/image`，看同一帧的识别框、ID、大小、端点和坐标轴。 |

如果想按文档再做一次**同帧核对**，就用你第 3 节已经跑过的单步方法，把查看 `/tf` 的那条命令换成查看 `/ft/detection`。对照 `/ft/debug/image/header`，**两边的 `secs`、`nsecs` 完全一致，且消息的 `z` 和 rqt 显示一致**，就验到了这一节最重要的数据对应关系。

> 那现在开始第五节，请你先告诉我第五节主要是在做什么，目的是什么，和前后节的关联是什么，我们前面写过yaml了，为什么现在又要写，然后跟踪的 Q/R（或 alpha/beta）、数据关联门限、提前量 T这几个量是什么

**第 5 节做的是参数化和动态调参。** 目的是让你能用 YAML 保存一套可复现的设置，也能在识别运行时调阈值，边调边看 rqt 里的黄框怎么变。

## 为什么已经有 YAML，还要做第 5 节？

**你前面其实已经做完了一部分。** 红蓝 HSV、最小轮廓面积、灯条配对条件、大小分界和几何尺寸，都已经从 YAML 读进节点了。你刚才调 `min_x_gap_ratio`，保存 YAML、重启 launch 就能生效，这就是参数化。

现在沿用这份 YAML，补齐两件事：

1. **把剩余的设置也交给配置管理。** 逐项核对题目里的话题名、队列长度、轮廓形状条件等。比如你现在写在 C++ 里的 `"/ft/detection"` 和队列长度 `1`，也属于可以从配置指定的设置。
2. **让识别阈值能在线修改。** 现在 `getParam` 在节点启动时读一次。第 5 节要求接入 ROS 1 的 `dynamic_reconfigure`，让节点运行时也能收下新值。验收时，你在 **`rqt_reconfigure`** 拖动 HSV、最小面积或配对阈值的滑块，同时在 **`rqt_image_view`** 看 `/ft/debug/image` 上的结果是否立即变化。YAML 仍提供启动时的一套默认值。

## 它和前后两节怎么接起来？

**第 4 节已经把每一帧的检测结果发到 `/ft/detection`。** 第 5 节让你能更方便地调这条检测链，减少错框和漏检。第 6 节再新建跟踪节点，用 `/ft/detection` 里的位置和时间戳，把相邻帧的观测连成一条轨迹，估计位置和速度。

你问的这几个量，是**第 6 节跟踪节点要读取的参数**：

| 参数                 | 是什么                                                       | 调大后有什么影响                                             |
| -------------------- | ------------------------------------------------------------ | ------------------------------------------------------------ |
| **`Q`**              | 卡尔曼滤波里的**过程噪声**，表示你认为匀速模型的预测可能有多大偏差。 | 在其他设置相同时，滤波通常会更快跟上新观测，运动突然变化时反应更快。 |
| **`R`**              | 卡尔曼滤波里的**观测噪声**，表示你认为每帧 PnP 测出来的位置有多抖。 | 滤波通常会更依赖自己的预测，结果更平滑，跟上真实变化也可能更慢。 |
| **`alpha` / `beta`** | 如果选 **α-β 滤波**，`alpha` 控制用新观测修正多少**位置**，`beta` 控制用同样的偏差修正多少**速度**。 | 对应的修正会更积极。第 6 节选卡尔曼就配 `Q/R`，选 α-β 就配 `alpha/beta`。 |
| **数据关联门限**     | 跟踪器先预测目标**这一帧**应该在哪里，再看新检测离预测位置有多远。距离在门限内，才考虑把这条检测接到这条轨迹上。 | 更容易接纳偏得较远的观测，也更容易把旁边的板接进来。这个距离用米。 |
| **提前量 `T`**       | 决定把当前估计的位置**往未来推多久**，单位是秒。题目默认 `0.1 s`。匀速模型用「当前位置 + 速度 × `T`」算预测点。 | 预测点沿速度方向推得更远。`T` 由配置给出，跟踪用的帧间隔 `dt` 则从两帧图像的时间戳算出来。 |

**当前先做识别节点的参数化和在线调参。** 你已有的 HSV 和配对 YAML 就是基础。最直接的第一步，是先让**一个现有参数**（比如最小轮廓面积）在 `rqt_reconfigure` 里能滑动并立即生效。跑通这个过程后，再用同样的方式接其余识别阈值。

> 那请告诉我第五节具体怎么操作

第 5 节分两步做。**先在现有识别节点里跑通在线调参，再检查还有哪些写死在 C++ 里的设置需要搬到 YAML。** 现有的 `blue_hsv.yaml` 继续作为启动配置，之前调好的红蓝阈值和配对参数都可以沿用。

## 一、接入在线调参

### 1. 创建 `cfg/Detector.cfg`

在宿主机的 `src/ft_detector/` 里创建 `cfg/` 目录，再创建 `Detector.cfg`。这个文件告诉 ROS 要在调参界面显示哪些参数、每个滑块的取值范围是多少。

```python
#!/usr/bin/env python3

from dynamic_reconfigure.parameter_generator_catkin import (
    ParameterGenerator, int_t, double_t
)

PACKAGE = "ft_detector"
gen = ParameterGenerator()

def add_hsv_range(prefix, lower, upper):
    for i, (channel, limit) in enumerate((("h", 179), ("s", 255), ("v", 255))):
        gen.add(f"{prefix}_{channel}_min", int_t, 0,
                f"{prefix} {channel.upper()} lower", lower[i], 0, limit)
        gen.add(f"{prefix}_{channel}_max", int_t, 0,
                f"{prefix} {channel.upper()} upper", upper[i], 0, limit)

add_hsv_range("blue", [90, 60, 80], [135, 255, 255])
add_hsv_range("red_low", [0, 60, 80], [10, 255, 255])
add_hsv_range("red_high", [170, 60, 80], [179, 255, 255])

gen.add("min_contour_area", double_t, 0,
        "Minimum contour area in pixels squared", 12.0, 0.0, 2000.0)
gen.add("max_x_gap_ratio", double_t, 0,
        "Maximum horizontal gap ratio", 6.0, 0.0, 20.0)
gen.add("max_angle_difference_deg", double_t, 0,
        "Maximum light angle difference in degrees", 20.0, 0.0, 90.0)

exit(gen.generate(PACKAGE, "ft_detector", "Detector"))
```

保存后，在宿主机执行 `chmod +x ~/ros_ws/catkin_ws/src/ft_detector/cfg/Detector.cfg`。

### 2. 改构建配置

- 在 `package.xml` 加 `<depend>dynamic_reconfigure</depend>`。
- 在 `CMakeLists.txt` 的 `find_package(catkin REQUIRED COMPONENTS ...)` 列表里加 `dynamic_reconfigure`。
- 在 `catkin_package(...)` **前面**加下面这行。第 4 节已经给 `ft_image_input` 写过 `add_dependencies(...)`，它也会让这里生成的头文件先于节点编译。

```cmake
generate_dynamic_reconfigure_options(cfg/Detector.cfg)
```

### 3. 在 C++ 里接收滑块更新

在 `image_input.cpp` 顶部添加：

```cpp
#include <cstdint>
#include <dynamic_reconfigure/server.h>
#include <ft_detector/DetectorConfig.h>
```

找到定义 `blue_lower` 和 `blue_upper` 的两行，把它们的类型从 `const cv::Scalar` 改成 `cv::Scalar`。这样收到滑块更新时就能给它们赋新值。

下面这一整段放在 **`main()` 中读取完 `pair_params` 后、定义 `on_image` 之前**。前半段把你现有 YAML 里的值送到调参界面，后半段把滑块更新写回你已经在用的变量。

```cpp
dynamic_reconfigure::Server<ft_detector::DetectorConfig> config_server(private_node);

ft_detector::DetectorConfig initial = ft_detector::DetectorConfig::__getDefault__();
initial.blue_h_min = blue_lower[0];
initial.blue_s_min = blue_lower[1];
initial.blue_v_min = blue_lower[2];
initial.blue_h_max = blue_upper[0];
initial.blue_s_max = blue_upper[1];
initial.blue_v_max = blue_upper[2];

initial.red_low_h_min = red_low_lower[0];
initial.red_low_s_min = red_low_lower[1];
initial.red_low_v_min = red_low_lower[2];
initial.red_low_h_max = red_low_upper[0];
initial.red_low_s_max = red_low_upper[1];
initial.red_low_v_max = red_low_upper[2];

initial.red_high_h_min = red_high_lower[0];
initial.red_high_s_min = red_high_lower[1];
initial.red_high_v_min = red_high_lower[2];
initial.red_high_h_max = red_high_upper[0];
initial.red_high_s_max = red_high_upper[1];
initial.red_high_v_max = red_high_upper[2];

initial.min_contour_area = min_contour_area;
initial.max_x_gap_ratio = pair_params.max_x_gap_ratio;
initial.max_angle_difference_deg = pair_params.max_angle_difference_deg;
config_server.updateConfig(initial);

config_server.setCallback(
    [&](ft_detector::DetectorConfig& config, std::uint32_t) {
      blue_lower = cv::Scalar(config.blue_h_min, config.blue_s_min, config.blue_v_min);
      blue_upper = cv::Scalar(config.blue_h_max, config.blue_s_max, config.blue_v_max);
      red_low_lower = cv::Scalar(config.red_low_h_min, config.red_low_s_min,
                                config.red_low_v_min);
      red_low_upper = cv::Scalar(config.red_low_h_max, config.red_low_s_max,
                                config.red_low_v_max);
      red_high_lower = cv::Scalar(config.red_high_h_min, config.red_high_s_min,
                                 config.red_high_v_min);
      red_high_upper = cv::Scalar(config.red_high_h_max, config.red_high_s_max,
                                 config.red_high_v_max);
      min_contour_area = config.min_contour_area;
      pair_params.max_x_gap_ratio = config.max_x_gap_ratio;
      pair_params.max_angle_difference_deg = config.max_angle_difference_deg;
    });
```

这里 `[&]` 让调参回调按引用更新 `main()` 里的变量。`on_image` 已经按引用使用这些变量，所以**下一帧**就会用新的阈值。`.cfg` 的数字用于声明滑块默认值和范围，`updateConfig(initial)` 则让你这次启动时用上当前 YAML 里调好的值。

### 4. 验证滑块在线生效

保存所有文件，在容器的 `/root/ros_ws/catkin_ws` 里运行 `catkin_make`，成功后重启 `blue_mask.launch`。保持 bag 回放和已有的 `rqt_image_view`，再从能开图形窗口的容器终端执行：

```bash
rosrun rqt_reconfigure rqt_reconfigure
```

在左侧选 `/ft_image_input`。**先看滑块初值是否和 YAML 一致，再把 `min_contour_area` 临时调大。** 如果 `/ft/debug/image` 上一些轮廓立刻消失，调回后又出现，就证明在线调参跑通了。再分别试一个 HSV 下限和最大角度差。想让下一次 launch 也沿用调好的数值，就把它们写回 YAML。

## 二、核对剩余的 YAML 项

在线调参通过后，再逐项对照题目补齐配置：

| 要核对的项               | 在你当前代码里查哪里                                         |
| ------------------------ | ------------------------------------------------------------ |
| **话题名、队列长度**     | 查 `advertise(...)` 和 `subscribe(...)`。把图像、`CameraInfo`、调试图、检测结果的话题名和队列长度读成变量，再传给这几处调用。 |
| **长宽比、填充率**       | 查轮廓筛选循环。长宽比是旋转矩形长边除以短边，填充率是 `cv::contourArea(...)` 除以旋转矩形面积。先确认 YAML 里的条件在 C++ 中实际参与筛选。 |
| **大小板尺寸、配对条件** | 查 `armor_geometry` 和 `light_pair`。你已经从 YAML 读取了这些，逐项核对实际使用的值即可。 |
| **跟踪参数**             | 等第 6 节建跟踪节点时，在跟踪节点的 YAML 里配置 `Q/R` 或 `alpha/beta`、关联门限和 `T`，由跟踪节点读取。 |

**先完成第一轮验收：启动时滑块值和 YAML 对得上，拖动滑块后 rqt 的识别结果立即变化。** 再整理话题名和轮廓条件。这样一次只改变一个环节，出了问题也容易定位。

> catkin_make报错了make: \*\*\* [Makefile:2126: cmake_check_build_system] Error 1\
> Invoking "make cmake_check_build_system" failed\

这两行是**构建失败的总结**。它们说明 CMake 检查失败了，具体原因通常在终端输出的上方。

先往上翻，找**第一处 `CMake Error`**，把那一行和后面约 **10 行**贴过来。那段通常会指出出错的文件、行号或缺少的依赖。

如果找不到前面的输出，就在**容器内**重新跑一次：

```bash
cd /root/ros_ws/catkin_ws
catkin_make --force-cmake 2>&1 | tee /tmp/ft_catkin_make.log
```

`--force-cmake` 会重新读取构建配置，`tee` 会把完整输出同时显示在终端并存到 `/tmp/ft_catkin_make.log`。**贴第一处实际报错及其后面的说明**，我们就能定位是 `Detector.cfg`、依赖，还是 `CMakeLists.txt` 的配置问题。

> \-- Configuring incomplete, errors occurred!\
> See also "/root/ros_ws/catkin_ws/build/CMakeFiles/CMakeOutput.log".\
> See also "/root/ros_ws/catkin_ws/build/CMakeFiles/CMakeError.log".\
> make: \*\*\* [Makefile:2126: cmake_check_build_system] Error 1\
> Invoking "make cmake_check_build_system" failed

这几行仍是日志末尾的总结。我们直接用命令把**第一处具体报错**找出来。在容器终端依次执行：

```bash
cd /root/ros_ws/catkin_ws
catkin_make --force-cmake > /tmp/ft_catkin_make.log 2>&1
grep -n -m 1 -A 15 -E 'CMake Error|Traceback|Error parsing' /tmp/ft_catkin_make.log
```

第二条会把完整编译输出存到文件里，**运行时终端暂时没有输出是正常的**。等命令提示符回来，再执行第三条。它会找第一处具体错误，并带上后面的 15 行。

**把第三条命令的输出贴过来就行。** 如果它没有输出，也告诉我这一点。

> root@LEGION:\~/ros_ws/catkin_ws# catkin_make\
> Base path: /root/ros_ws/catkin_ws\
> Source space: /root/ros_ws/catkin_ws/src\
> Build space: /root/ros_ws/catkin_ws/build\
> Devel space: /root/ros_ws/catkin_ws/devel\
> Install space: /root/ros_ws/catkin_ws/install\
> \####\
> \#### Running command: "make cmake_check_build_system" in "/root/ros_ws/catkin_ws/build"\
> \####\
> \-- Using CATKIN_DEVEL_PREFIX: /root/ros_ws/catkin_ws/devel\
> \-- Using CMAKE_PREFIX_PATH: /root/ros_ws/catkin_ws/devel;/opt/ros/noetic\
> \-- This workspace overlays: /root/ros_ws/catkin_ws/devel;/opt/ros/noetic\
> \-- Found PythonInterp: /usr/bin/python3 (found suitable version "3.8.10", minimum required is "3") \
> \-- Using PYTHON_EXECUTABLE: /usr/bin/python3\
> \-- Using Debian Python package layout\
> \-- Using empy: /usr/lib/python3/dist-packages/em.py\
> \-- Using CATKIN_ENABLE_TESTING: ON\
> \-- Call enable_testing()\
> \-- Using CATKIN_TEST_RESULTS_DIR: /root/ros_ws/catkin_ws/build/test_results\
> \-- Forcing gtest/gmock from source, though one was otherwise available.\
> \-- Found gtest sources under '/usr/src/googletest': gtests will be built\
> \-- Found gmock sources under '/usr/src/googletest': gmock will be built\
> \-- Found PythonInterp: /usr/bin/python3 (found version "3.8.10") \
> \-- Using Python nosetests: /usr/bin/nosetests3\
> \-- catkin 0.8.12\
> \-- BUILD_SHARED_LIBS is on\
> \-- BUILD_SHARED_LIBS is on\
> \-- \~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\
> \-- \~\~  traversing 6 packages in topological order:\
> \-- \~\~  - my_pkg_1\
> \-- \~\~  - smb_control\
> \-- \~\~  - smb_highlevel_controller\
> \-- \~\~  - ft_detector\
> \-- \~\~  - smb_gazebo\
> \-- \~\~  - smb_description\
> \-- \~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\~\
> \-- +++ processing catkin package: 'my_pkg_1'\
> \-- ==> add_subdirectory(my_pkg_1)\
> \-- +++ processing catkin package: 'smb_control'\
> \-- ==> add_subdirectory(smb_control)\
> \-- +++ processing catkin package: 'smb_highlevel_controller'\
> \-- ==> add_subdirectory(smb_highlevel_controller)\
> \-- Using these message generators: gencpp;geneus;genlisp;gennodejs;genpy\
> \-- smb_highlevel_controller: 1 messages, 1 services\
> \-- +++ processing catkin package: 'ft_detector'\
> \-- ==> add_subdirectory(ft_detector)\
> \-- Using these message generators: gencpp;geneus;genlisp;gennodejs;genpy\
> \-- ft_detector: 2 messages, 0 services\
> CMake Error at /opt/ros/noetic/share/dynamic_reconfigure/cmake/dynamic_reconfigure-macros.cmake:3 (message):\
> &#x20; generate_dynamic_reconfigure_options() must be called before\
> &#x20; catkin_package() in project 'ft_detector'\
> Call Stack (most recent call first):\
> &#x20; ft_detector/CMakeLists.txt:34 (generate_dynamic_reconfigure_options)\
> \
> \
> \-- Configuring incomplete, errors occurred!\
> See also "/root/ros_ws/catkin_ws/build/CMakeFiles/CMakeOutput.log".\
> See also "/root/ros_ws/catkin_ws/build/CMakeFiles/CMakeError.log".\
> make: \*\*\* [Makefile:2126: cmake_check_build_system] Error 1\
> Invoking "make cmake_check_build_system" failed\

报错定位到了。**`ft_detector/CMakeLists.txt` 第 34 行调用 `generate_dynamic_reconfigure_options(...)` 的顺序太晚了。**

把这一行**剪切**：

```cmake
generate_dynamic_reconfigure_options(cfg/Detector.cfg)
```

然后贴到 `catkin_package(...)` 的**开头那一行正上方**。改完后，这三段的顺序应该是：

```cmake
generate_messages(DEPENDENCIES std_msgs geometry_msgs)

generate_dynamic_reconfigure_options(cfg/Detector.cfg)

catkin_package(CATKIN_DEPENDS
  message_runtime
  std_msgs
  geometry_msgs
)
```

原因是 `generate_dynamic_reconfigure_options` 要先登记由 `Detector.cfg` 生成的 C++ 头文件和构建目标，`catkin_package` 随后才能汇总这些信息。

按 `Ctrl+S` 保存，在当前的 `catkin_ws` 容器终端重新运行 `catkin_make`。

> roslaunch有一行warn，需要注意吗[WARN] [1795835545.520204802]\: updateConfig() called on a dynamic_reconfigure::Server that provides its own mutex. This can lead to deadlocks if updateConfig() is called during an update. Providing a mutex to the constructor is highly recommended in this case. Please forward this message to the node author.\

**按你现在的代码顺序，这条 WARN 可以先继续测试。** `updateConfig(initial)` 只在 `main()` 启动时调用一次，把 YAML 的值送进调参界面。它在 `ros::spin()` 前执行，当时节点还没有开始处理滑块更新。警告提醒的是，在服务器已经处理一次调参时再调用 `updateConfig()`，有可能发生锁等待。

如果想消掉这条警告，在 `image_input.cpp` 顶部加：

```cpp
#include <boost/thread/recursive_mutex.hpp>
```

然后把原来创建 `config_server` 的那一行替换成：

```cpp
boost::recursive_mutex config_mutex;
dynamic_reconfigure::Server<ft_detector::DetectorConfig> config_server(
    config_mutex, private_node);
```

`config_mutex` 是调参服务器用来保护配置的**锁**，放在服务器之前声明，让它在服务器使用期间一直有效。`updateConfig(initial)` 继续放在启动阶段。

改了 C++ 就保存、`catkin_make`、重启 launch。**验收时重点看滑块初值是否和 YAML 一致，以及拖动后下一帧的识别结果是否变化。**

> **现在启动时滑块值和 YAML 对得上，拖动滑块后 rqt 的识别结果立即变化，我给你cpp文件，你直接筛查话题名和条件**

<details><summary>2 previous messages</summary>

> 我会对照第 5 节检查这份 C++，找出写死的话题名和队列长度，再核对哪些轮廓、配对条件实际参与了筛选。
>
> <details><summary>Explored a file, 2 searches, a list, ran a command</summary>
>
> <details><summary>Explored a file, 2 searches, a list</summary>
>
> - Listed files in `attachments`
> - Searched for `考核.*\.pdf$`
> - Searched for `advertise|subscribe|sendTransform|[Pp]air[ _]|getParam|min_contour|aspect|fill|mask|initial\.|on_image|catkin` in `image_input.cpp`
> - Read `./attachments/dd8368eb-18b4-44b9-80e5-7b62f007466d/image_input.cpp`
>
> </details>
>
> - Ran `pdftotext -layout /workspace/attachments/f74e8fcb-cb5f-46c5-91cc-d300c8461ffd/视觉组最终考核.pdf - | rg -n -A13 '参数化与动态调参'`
>
> </details>
> </details>

查过你上传的 `image_input.cpp`。**在线调参已经接到了实际筛选。第 5 节现在主要还差两项：把四条话题名和队列长度放进 YAML，以及让长宽比、填充率参与轮廓筛选。**

| 源码位置                 | 查到的情况                                                   |
| ------------------------ | ------------------------------------------------------------ |
| 第 165、214～215 行      | `/ft/debug/image`、`/ft/detection` 写在 C++ 里，发布队列都是 `1`。 |
| 第 172～173、486～488 行 | 输入用 `camera_info_in` 和 `image_in` 两个别名，由你前面的 launch 重映射。订阅队列也都写成了 `1`。 |
| 第 307～314 行           | 轮廓通过**面积**检查后就进入候选列表。**长宽比和填充率还没参与筛选。** |
| 第 343～359 行           | 灯条长度比例、上下偏移、横向间距上下限、角度差都实际参与了配对。红蓝 HSV、最小面积、最大间距和最大角度差也都接上了在线回调。 |

以下行号是你**上传这份文件时的行号**。插入代码后，按原语句定位。

## 1. 把话题和队列放进 YAML

在 `blue_hsv.yaml` 里加一组顶格参数。这里用**一个共用队列长度**，对应你当前四处都是 `1` 的设置。

```yaml
topics:
  image: /hk_camera/image_raw
  camera_info: /hk_camera/camera_info
  debug_image: /ft/debug/image
  detection: /ft/detection
queue_size: 1
```

在 `main()` 中，紧接 `ros::NodeHandle private_node("~");` 后读取：

```cpp
std::string image_topic, camera_info_topic, debug_image_topic, detection_topic;
int queue_size = 0;
if (!private_node.getParam("topics/image", image_topic) ||
    !private_node.getParam("topics/camera_info", camera_info_topic) ||
    !private_node.getParam("topics/debug_image", debug_image_topic) ||
    !private_node.getParam("topics/detection", detection_topic) ||
    !private_node.getParam("queue_size", queue_size) || queue_size < 1) {
  ROS_FATAL("Missing topic parameters or invalid queue_size");
  return 1;
}
```

然后在原来四个调用的位置替换参数：

| 原来的调用                                                   | 参数改成                                                     |
| ------------------------------------------------------------ | ------------------------------------------------------------ |
| `transport.advertise("/ft/debug/image", 1)`                  | `transport.advertise(debug_image_topic, queue_size)`         |
| `node.subscribe<sensor_msgs::CameraInfo>("camera_info_in", 1, on_camera_info)` | `node.subscribe<sensor_msgs::CameraInfo>(camera_info_topic, queue_size, on_camera_info)` |
| `node.advertise<ft_detector::ArmorDetections>("/ft/detection", 1)` | `node.advertise<ft_detector::ArmorDetections>(detection_topic, queue_size)` |
| 图像订阅的前两个参数 `node.resolveName("image_in"), 1`       | `node.resolveName(image_topic), queue_size`                  |

图像配置写**基础话题** `/hk_camera/image_raw`，`compressed` 插件会接到末尾带 `/compressed` 的话题。如果 launch 里还有原来的 `image_in`、`camera_info_in` 两条 `<remap>`，这次可以一起删掉，因为输入名现在直接来自 YAML。

## 2. 让长宽比和填充率实际生效

在 YAML 里确认有下面两项。已有 `min_contour_aspect_ratio` 的话，用原有那一行。这里的 `2.0` 和 `0.20` 是**试值**，还要用你的录像验证。

```yaml
min_contour_aspect_ratio: 2.0
min_contour_fill_ratio: 0.20
```

在 `main()` 里、`on_image` 定义之前读入：

```cpp
double min_contour_aspect_ratio = 0.0;
double min_contour_fill_ratio = 0.0;
if (!private_node.getParam("min_contour_aspect_ratio", min_contour_aspect_ratio) ||
    !private_node.getParam("min_contour_fill_ratio", min_contour_fill_ratio)) {
  ROS_FATAL("Missing contour shape parameters");
  return 1;
}
```

在 `on_image` 捕获列表末尾加 `, &min_contour_aspect_ratio, &min_contour_fill_ratio`。然后在**原第 311 行 `cv::minAreaRect(...)` 之后、`light_candidates.push_back(box);` 之前**加：

```cpp
const double long_side = std::max(box.size.width, box.size.height);
const double short_side = std::min(box.size.width, box.size.height);
if (short_side <= 0.0) {
  continue;
}

const double aspect_ratio = long_side / short_side;
const double fill_ratio = area / (long_side * short_side);
if (aspect_ratio < min_contour_aspect_ratio ||
    fill_ratio < min_contour_fill_ratio) {
  continue;
}
```

**长宽比**看轮廓够不够细长，**填充率**看轮廓围住的面积占旋转矩形面积的多少。如果加完后清楚的灯条消失了，先用同一段录像回调这两个值，确认是哪项筛掉的。

改完保存、`catkin_make`、重启 launch。用 `rosnode info /ft_image_input` 核对话题，再看 rqt 里的红蓝正常框和滑块是否仍能工作。**这次依据的是你上传的 C++ 和考核文档；跟踪的滤波、关联门限和 `T` 等第 6 节建好跟踪节点后，再在它的 YAML 里接入。**

> &#x20;第 307～314 行轮廓通过**面积**检查后就进入候选列表。**长宽比和填充率还没参与筛选。**&#x7B2C; 343～359 行灯条长度比例、上下偏移、横向间距上下限、角度差都实际参与了配对。红蓝 HSV、最小面积、最大间距和最大角度差也都接上了在线回调。这两部分要怎么改，我没看懂

**这次只补前一段的长宽比和填充率。** 第 343～359 行的配对检查已经做好，可以直接用。两段代码检查的是不同的东西：

- **第 307～314 行附近一次检查一根灯条**。它的面积够不够、形状够不够细长、轮廓填得够不够满。
- **第 343～359 行一次检查两根灯条**。两根的长度是否接近、间距和方向差是否合理。这里的 `height_ratio` 是**两根灯条的长度之比**，前面要补的 `aspect_ratio` 是**一根灯条的长边除以短边**。

## 1. 在 YAML 写下两个下限

在 `blue_hsv.yaml` 顶格写下面两项。如果已经有 `min_contour_aspect_ratio`，就找到原来的那一行。这里用 `2.0` 和 `0.20` 做第一次试验。

```yaml
min_contour_aspect_ratio: 2.0
min_contour_fill_ratio: 0.20
```

`2.0` 表示长边至少是短边的两倍。`0.20` 表示轮廓围住的面积至少要占外接矩形面积的 20%。

## 2. 在 `main()` 读入这两个值

放在 `on_image` 定义**之前**，例如紧接原来读取 `min_contour_area` 的代码：

```cpp
double min_contour_aspect_ratio = 0.0;
double min_contour_fill_ratio = 0.0;

if (!private_node.getParam("min_contour_aspect_ratio", min_contour_aspect_ratio) ||
    !private_node.getParam("min_contour_fill_ratio", min_contour_fill_ratio)) {
  ROS_FATAL("Missing contour shape parameters");
  return 1;
}
```

然后在 `on_image` 的捕获列表 `[...]` 末尾加：

```cpp
, &min_contour_aspect_ratio, &min_contour_fill_ratio
```

## 3. 把形状检查插到 `push_back` 之前

在你上传的文件里，原第 311～312 行是：

```cpp
const cv::RotatedRect box = cv::minAreaRect(contours[i]);
light_candidates.push_back(box);
```

**把这两行替换成下面整段**。它在遍历轮廓的 `for` 里面，前面已经算好了 `area`。

```cpp
const cv::RotatedRect box = cv::minAreaRect(contours[i]);

const double long_side = std::max(box.size.width, box.size.height);
const double short_side = std::min(box.size.width, box.size.height);
if (short_side <= 0.0) {
  continue;
}

const double aspect_ratio = long_side / short_side;
const double fill_ratio = area / (long_side * short_side);

if (aspect_ratio < min_contour_aspect_ratio ||
    fill_ratio < min_contour_fill_ratio) {
  continue;
}

light_candidates.push_back(box);
```

这样，这段的顺序就是**先过面积检查，再过形状检查，最后存入候选列表**。后面的配对循环会自动使用筛过的候选。保存、`catkin_make`、重启 launch，然后用同一段录像看**清楚的两根灯条是否仍有绿轮廓，原来正确的黄框是否还在**。

> 你检查一下是否已经改好，有无错漏

<details><summary>2 previous messages</summary>

> 我会核对新版 C++ 里话题、队列和形状阈值的读取，以及它们是否用在了正确的订阅、发布和筛选位置。
>
> <details><summary>Explored a file, 2 searches, ran a command</summary>
>
> <details><summary>Explored a search</summary>
>
> - Searched for `topics/|queue_size|contour_aspect|contour_fill|advertise|subscribe|long_side|short_side|config_server|pair_params\.|cv::Exception|ROS_FATAL` in `image_input.cpp`
>
> </details>
>
> - Ran `diff -u '/workspace/attachments/dd8368eb-18b4-44b9-80e5-7b62f007466d/image_input.cpp' '/workspace/attachments/6f86cb94-a006-4a45-8f3a-55882a65fe27/image_input.cpp'`
>
> <details><summary>Explored a file, a search</summary>
>
> - Searched for `image_topic|camera_info_topic|debug_image_topic|detection_topic|queue_size` in `image_input.cpp`
> - Read `./attachments/6f86cb94-a006-4a45-8f3a-55882a65fe27/image_input.cpp`
>
> </details>
>
> </details>
> </details>

查过新版 `image_input.cpp`。**长宽比和填充率已经接好了，还漏了话题名和队列长度的声明与读取。** 你在第 165、173、215 和 507 行已经换成了变量，但文件里还没有定义这些变量。直接编译会报变量未声明。

在 **第 124 行 `ros::NodeHandle private_node("~");` 正下方**、`std::vector<int> lower_hsv;` 之前，加上：

```cpp
std::string image_topic, camera_info_topic, debug_image_topic, detection_topic;
int queue_size = 0;

if (!private_node.getParam("topics/image", image_topic) ||
    !private_node.getParam("topics/camera_info", camera_info_topic) ||
    !private_node.getParam("topics/debug_image", debug_image_topic) ||
    !private_node.getParam("topics/detection", detection_topic) ||
    !private_node.getParam("queue_size", queue_size) || queue_size < 1) {
  ROS_FATAL("Missing topic parameters or invalid queue_size");
  return 1;
}
```

确认 `blue_hsv.yaml` 里的键名与上面一致：

```yaml
topics:
  image: /hk_camera/image_raw
  camera_info: /hk_camera/camera_info
  debug_image: /ft/debug/image
  detection: /ft/detection
queue_size: 1
```

**形状筛选的位置是对的。** 第 264～272 行已经读取并捕获两个阈值，第 319～332 行在 `push_back(box)` 前检查了长宽比和填充率。两条条件通过后，轮廓才会进入配对。

这次核对的是上传的 C++ 源码。补完后保存、`catkin_make`、重启 launch。用 `rosnode info /ft_image_input` 确认订阅和发布话题正确，再用 rqt 看清楚的灯条和正常黄框是否保留。

> 怎么用 `rosnode info /ft_image_input` 确认订阅和发布话题正确

让**重新编译并启动后的识别节点**和 bag 都保持运行，在另一个容器终端执行：

```bash
rosnode info /ft_image_input
```

只看输出里的两栏。下面这四条能对上，说明节点接对了话题：

```text
Publications:
 * /ft/debug/image [sensor_msgs/Image]
 * /ft/detection [ft_detector/ArmorDetections]

Subscriptions:
 * /hk_camera/image_raw/compressed [sensor_msgs/CompressedImage]
 * /hk_camera/camera_info [sensor_msgs/CameraInfo]
```

**`Publications` 是节点发出去的，`Subscriptions` 是节点接进来的。** YAML 里写的是基础话题 `/hk_camera/image_raw`，而这里显示带 `/compressed` 的完整名，是因为压缩插件会加上这个后缀。看到额外的 `/tf`、`/clock` 或调参话题也正常。

如果这四条都对上，再看一眼 rqt 的 `/ft/debug/image` 是否随录像更新，就能确认**话题名接对了，图像数据也实际跑起来了**。

> 这样第五部分完成了吗，“提示：动态参数默认值和 YAML 保持一致；调参时记录“改了哪个值、效果怎么变”，后面 README 要用。”这里调参写readme你觉得现在要不要先调先写，还是等整个程序完成再来调

**如果你已经补上话题和队列的读取、重新编译，并用 `rosnode info` 和 rqt 验过， 第 5 节的检测部分就完成了。** 在线滑块的初值和 YAML 一致、拖动后立即生效，这一项你已经验证过。跟踪的滤波参数、关联门限和 `T`，等第 6 节建好跟踪节点时再接到它的 YAML。

**README 现在就可以写，参数等整条链路跑完再统一复测。** 你已经有两次实际观察，可以直接记下来：

| 调参记录                                   | 观察到的效果                                               |
| ------------------------------------------ | ---------------------------------------------------------- |
| 蓝色 bag 的 `min_x_gap_ratio` 调到 `1.60`  | 窄缝上的杂物框明显减少，仍有极少数 `x=1.8～2.2` 的杂物框。 |
| `max_y_offset_ratio` 从 `0.50` 降到 `0.18` | 条件太严，侧身时丢掉了不少原本能正确框住的板。             |

记录里可以同时保留**试过的值**和**最终采用的值**，后者以你实际保存的 YAML 为准。比如 `0.18` 虽然没留下，但它很能说明你为什么要给侧身画面留出余量。

「**动态参数默认值和 YAML 保持一致**」也可以分两处验。你已经确认了 **launch 启动后的滑块初值**来自 YAML。最终定稿时，再把 `Detector.cfg` 里对应的**默认数字**同步到最终 YAML，这样界面里恢复默认时也会回到你提交的那套参数。

现在先把已有调参记录写进 README，就可以继续第 6 节。

> 接下来请为我分析第六节的流程、目的

**第 6 节做的是单目标跟踪。** 第 4 节的 `/ft/detection` 给你的是**这一帧看到了哪些板、各在哪里**。现在要新建一个跟踪节点，把连续几帧里属于**同一块板**的位置连起来，估计它的速度，并在偶尔漏检时短暂维持轨迹。

```text
/ft/detection
  → 跟踪节点判断哪条检测属于当前轨迹
  → 更新这块板的位置和速度
  → /ft/track 发布跟踪结果，RViz 显示预测点
```

## 每收到一帧，跟踪节点怎么处理？

1. **第一次看到目标，建立轨迹。** 从有效检测中选一块板，用测到的三维位置初始化，速度可以先设为零，并分配一个轨迹 ID。第 4 节的 `ID=0` 是帧内编号，每帧都会重新排。跟踪节点要维持自己的轨迹 ID。
2. **下一帧先预测，再找对应的检测。** 从两帧图像时间戳算出间隔 `dt`，用上次的位置和速度预测目标现在应该在哪里。再比较这一帧各个检测离预测点有多远，从关联门限内选最接近的一项。这个过程就是**数据关联**。
3. **关联成功，用观测修正位置和速度。** 可以用 α–β 滤波或卡尔曼滤波。比如预测目标在 `x=1.00 m`，实际测到 `x=1.10 m`，这个 `0.10 m` 的偏差就用来修正位置和速度。当前帧有观测命中时，发布 `tracking=true`。
4. **短时漏检，继续预测。** 你在第 4 节已经会发带时间戳的空 `detections`，跟踪节点收到它就知道这一帧没看到板。此时仍发布预测状态，但标记 `tracking=false`。距上次命中**超过 `0.5 s`**，就结束旧轨迹，等待重新捕获。
5. **另外算一个未来预测点。** 用滤波后的「当前位置 + 速度 × `T`」得到 `position_predict`，其中 `T` 默认是 `0.1 s`，从 YAML 读取。**`dt` 用来把轨迹推进到这一帧，`T` 用来从这一帧继续往未来看**。预测点用 RViz Marker 显示。

## 做到什么算通过？

用 `red_4.bag` 接你自己的 `/ft/detection` 验证。`/ft/track` 要能看到图像时间戳、轨迹 ID、`tracking`、滤波后的位置和速度，以及预测位置。重点看三个场景：

- **连续看得见时**，轨迹 ID 稳定，位置和速度能随着观测更新。
- **短时遮挡时**，`tracking` 变成 `false`，预测位置仍会更新。超时后旧轨迹结束。
- **板在移动时**，RViz 的预测点沿运动方向比当前位置领先一段。bag 循环回到片头时，要识别时间戳倒退，从新的时间重新建立轨迹。

**第一小步先验证新节点能订阅 `/ft/detection`。** 用一段单板画面，确认它能读到图像时间戳和 `pose.position`；下一步再加轨迹状态、关联和滤波。

> 我们在yaml里写的参数是不是初始参数，只要不去yaml里改就没事，而在rqt滑块调整的参数是程序运行实时参数

**对。YAML 里的值是节点启动时的初始值，rqt 滑块改的是当前运行中的值。**

比如 YAML 里 `min_contour_area` 写的是 `12`：

- **启动节点时**，识别从 `12` 开始。
- **在 `rqt_reconfigure` 里调到 `30`**，下一帧就按 `30` 筛轮廓。关掉调参窗口后，节点这一轮仍会用 `30`。
- **重启 launch 时**，节点重新读取 YAML，又从 `12` 开始。想让以后启动也用 `30`，就把它写回 YAML。

只有接入了滑块的参数才能在线改。比如你现在的 `min_x_gap_ratio` 和 `max_y_offset_ratio` 仍然是**改 YAML、重启 launch**后生效。

> 请教我怎么编写第六节参数

> 请教我怎么编写第六节程序

第 6 节先用 **α–β 滤波**做单目标跟踪。它比卡尔曼滤波更容易对照代码理解。我们在现有 `ft_detector` 包里加一个独立运行的 **`ft_tracker` 节点**，直接订阅你自己发布的 `/ft/detection`，输出 `/ft/track`，并在 RViz 里显示预测点。

这版的核心是：**每帧先根据时间戳预测当前位置，再找最近的观测来修正。** 有观测命中时 `tracking=true`，短时没命中时继续预测并标记 `false`，超过 `0.5 s` 就结束旧轨迹。

## 1. 写消息和参数

在 `ft_detector/msg/` 下创建 `ArmorTrack.msg`：

```text
std_msgs/Header header
int32 id
bool tracking
geometry_msgs/Point position
geometry_msgs/Vector3 velocity
geometry_msgs/Point position_predict
```

`id` 由跟踪节点分配，一条轨迹存活期间保持同一个号。`position`、`position_predict` 用米，`velocity` 用米每秒。

在 `ft_detector/config/` 下创建 `tracker.yaml`：

```yaml
detection_topic: /ft/detection
track_topic: /ft/track
marker_topic: /ft/debug/marker
queue_size: 1

alpha: 0.60
beta: 0.05
association_distance_m: 0.40
lost_timeout_s: 0.50
prediction_time_s: 0.10
```

`alpha`、`beta` 和 `0.40 m` 是第一轮试值，后面用 `red_4.bag` 验证。`lost_timeout_s` 对应题目的丢失上限，`prediction_time_s` 就是之前讨论的 `T`。

## 2. 改构建配置

在 `package.xml` 加 `<depend>visualization_msgs</depend>`。在 `CMakeLists.txt` 的 `find_package(catkin REQUIRED COMPONENTS ...)` 里加 `visualization_msgs`，在现有 `add_message_files(FILES ...)` 里加 `ArmorTrack.msg`。

再在文件末尾加新的可执行程序。它和 `ft_image_input` 一样，需要先生成消息头文件。

```cmake
add_executable(ft_tracker src/tracker_node.cpp)
add_dependencies(ft_tracker
  ${${PROJECT_NAME}_EXPORTED_TARGETS}
  ${catkin_EXPORTED_TARGETS}
)
target_include_directories(ft_tracker PRIVATE ${catkin_INCLUDE_DIRS})
target_link_libraries(ft_tracker ${catkin_LIBRARIES})
```

## 3. 写 `src/tracker_node.cpp`

读代码时可以先抓住 `state`。它存着当前这条轨迹的位置、速度、上次更新时间和上次命中时间。这里用 `tf2::Vector3` 同时对 `x、y、z` 做加减和乘法。

```cpp
#include <cmath>
#include <string>

#include <ft_detector/ArmorDetections.h>
#include <ft_detector/ArmorTrack.h>
#include <geometry_msgs/Point.h>
#include <ros/ros.h>
#include <tf2/LinearMath/Vector3.h>
#include <visualization_msgs/Marker.h>

// 把内部计算用的三维向量转成 ROS 消息里的 Point。
geometry_msgs::Point to_point(const tf2::Vector3& value) {
  geometry_msgs::Point point;
  point.x = value.x();
  point.y = value.y();
  point.z = value.z();
  return point;
}

struct TrackState {
  bool active = false;
  int id = 0;
  tf2::Vector3 position{0.0, 0.0, 0.0};
  tf2::Vector3 velocity{0.0, 0.0, 0.0};
  ros::Time last_update;
  ros::Time last_observation;
  std::string frame_id;
};

int main(int argc, char** argv) {
  ros::init(argc, argv, "ft_tracker");
  ros::NodeHandle node;
  ros::NodeHandle private_node("~");

  // 从 tracker.yaml 读话题、队列和滤波参数。
  std::string detection_topic, track_topic, marker_topic;
  int queue_size = 0;
  double alpha = 0.0, beta = 0.0, association_distance_m = 0.0;
  double lost_timeout_s = 0.0, prediction_time_s = 0.0;

  if (!private_node.getParam("detection_topic", detection_topic) ||
      !private_node.getParam("track_topic", track_topic) ||
      !private_node.getParam("marker_topic", marker_topic) ||
      !private_node.getParam("queue_size", queue_size) ||
      !private_node.getParam("alpha", alpha) ||
      !private_node.getParam("beta", beta) ||
      !private_node.getParam("association_distance_m", association_distance_m) ||
      !private_node.getParam("lost_timeout_s", lost_timeout_s) ||
      !private_node.getParam("prediction_time_s", prediction_time_s) ||
      queue_size < 1 || alpha < 0.0 || alpha > 1.0 || beta < 0.0 ||
      association_distance_m <= 0.0 || lost_timeout_s <= 0.0 ||
      prediction_time_s < 0.0) {
    ROS_FATAL("Missing or invalid tracker parameters");
    return 1;
  }

  const auto track_pub =
      node.advertise<ft_detector::ArmorTrack>(track_topic, queue_size);
  const auto marker_pub =
      node.advertise<visualization_msgs::Marker>(marker_topic, queue_size);

  TrackState state;
  int next_track_id = 0;

  const auto on_detections = [&](const ft_detector::ArmorDetections::ConstPtr& msg) {
    const ros::Time stamp = msg->header.stamp;

    visualization_msgs::Marker marker;
    marker.header = msg->header;
    marker.ns = "track_prediction";
    marker.id = 0;  // RViz 始终用同一个标记位置来画预测点。

    // 时间倒退、坐标系变化或丢失超时，都结束旧轨迹。
    if (state.active &&
        (stamp < state.last_update ||
         msg->header.frame_id != state.frame_id ||
         (stamp - state.last_observation).toSec() > lost_timeout_s)) {
      state.active = false;
      marker.action = visualization_msgs::Marker::DELETE;
      marker_pub.publish(marker);
    }

    // 同一时间戳到两次时只处理一次，避免后面除以零。
    if (state.active && stamp == state.last_update) {
      return;
    }

    const double dt = state.active ? (stamp - state.last_update).toSec() : 0.0;
    const tf2::Vector3 predicted = state.position + state.velocity * dt;

    bool matched = false;
    tf2::Vector3 measurement{0.0, 0.0, 0.0};
    double best_distance_sq = association_distance_m * association_distance_m;

    for (const auto& detection : msg->detections) {
      const auto& point = detection.pose.position;
      if (!std::isfinite(point.x) || !std::isfinite(point.y) ||
          !std::isfinite(point.z)) {
        continue;
      }

      const tf2::Vector3 observed(point.x, point.y, point.z);

      // 建轨时取第一个有效观测。已有轨迹时，找门限内离预测点最近的。
      if (!state.active) {
        measurement = observed;
        matched = true;
        break;
      }

      const double distance_sq = (observed - predicted).length2();
      if (distance_sq <= best_distance_sq) {
        best_distance_sq = distance_sq;
        measurement = observed;
        matched = true;
      }
    }

    if (!state.active) {
      if (!matched) {
        return;
      }

      state.active = true;
      state.id = next_track_id++;
      state.position = measurement;
      state.velocity = tf2::Vector3(0.0, 0.0, 0.0);
      state.frame_id = msg->header.frame_id;
    } else {
      state.position = predicted;
      if (matched) {
        // residual 是实际测量位置减去预测位置。
        const tf2::Vector3 residual = measurement - predicted;
        state.position += residual * alpha;
        state.velocity += residual * (beta / dt);
      }
    }

    state.last_update = stamp;
    if (matched) {
      state.last_observation = stamp;
    }

    ft_detector::ArmorTrack track;
    track.header = msg->header;
    track.id = state.id;
    track.tracking = matched;
    track.position = to_point(state.position);
    track.velocity.x = state.velocity.x();
    track.velocity.y = state.velocity.y();
    track.velocity.z = state.velocity.z();
    track.position_predict = to_point(
        state.position + state.velocity * prediction_time_s);
    track_pub.publish(track);

    marker.type = visualization_msgs::Marker::SPHERE;
    marker.action = visualization_msgs::Marker::ADD;
    marker.pose.position = track.position_predict;
    marker.pose.orientation.w = 1.0;
    marker.scale.x = marker.scale.y = marker.scale.z = 0.05;
    marker.color.g = 1.0;
    marker.color.b = 1.0;
    marker.color.a = 1.0;
    marker_pub.publish(marker);
  };

  const auto detection_sub = node.subscribe<ft_detector::ArmorDetections>(
      detection_topic, queue_size, on_detections);
  ros::spin();
  return 0;
}
```

**最值得理解的是 `residual` 后面的两行。** 假如预测比测量少了 `0.10 m`，`alpha=0.60` 就把当前位置向测量方向补 `0.06 m`。速度修正要再除以 `dt`，把「米」换成「米每秒」再乘 `beta`。这帧如果没找到观测，就沿用预测的位置。最后的 `position_predict` 只用来输出和画点，下一帧的起点仍是 `state.position`。

## 4. 启动并按顺序验收

在 `ft_detector/launch/` 下创建 `tracker.launch`：

```xml
<launch>
  <node pkg="ft_detector" type="ft_tracker" name="ft_tracker" output="screen">
    <rosparam command="load" file="$(find ft_detector)/config/tracker.yaml" />
  </node>
</launch>
```

保存后，在容器内编译：

```bash
cd /root/ros_ws/catkin_ws
catkin_make
```

编译成功后，**保持你自己的识别节点运行**，用 `red_4.bag` 回放相机话题。在另一个容器终端启动跟踪：

```bash
source /root/ros_ws/catkin_ws/devel/setup.bash
roslaunch ft_detector tracker.launch
```

再在检查终端运行 `rostopic echo /ft/track`。先验消息，再看 RViz：

1. **清楚的连续帧**里，`id` 持续相同，`tracking=true`，移动时 `velocity` 能跟着变化。
2. **短时漏检**时，仍有同一个 `id` 的预测输出，`tracking` 变成 `false`。超过 `0.5 s` 后旧轨迹结束，下次捕获会拿到新 ID。
3. **RViz** 里用 `camera_optical_frame` 作 Fixed Frame，点 **Add → Marker**，把话题设成 `/ft/debug/marker`。板移动时，青色小球应沿估计的运动方向比当前位置领先一段。

**先确认 `/ft/track` 持续有数据、同一块清楚的板能维持同一个 ID，再调参数。** 如果第一步就频繁换 ID，先查 `/ft/detection` 的位置是否突然跳动，以及相邻两帧是否通过关联门限。

> 我刚刚放了red_4.bag，出现了这个画面，地面上灯条的倒影被检测出来并被框住，而装甲板上实际需要检测的灯条却被忽略，这是怎么回事，到底是黑白掩模出问题了，还是hsv红绿的掩膜出问题
>
> User context
>
> Images:
> - `https://sdmntpraustraliaeast.oaiusercontent.com/files/00000000-6194-81fa-a180-0026d756a71d/raw?se=2026-11-29T07%3A04%3A56Z&sp=r&sv=2026-06-06&sr=b&scid=be0320c3-ae54-41ce-b857-a5c046ad5f90&skoid=0b778285-7b0b-4cdc-ac3b-fb93e8c3686f&sktid=a48cca56-e6da-484e-a814-9c849652bcb3&skt=2026-11-29T00%3A25%3A31Z&ske=2026-11-30T00%3A25%3A31Z&sks=b&skv=2026-06-06&sig=cy73n7n1TzgHUj2j7q7PyFLMj5OjID1enWGix/ZfJwo%3D`

<details><summary>2 previous messages</summary>

> 我先根据这帧的绿轮廓和黄框判断问题出在哪一步，再给你一个能确认真灯条是否通过 HSV 的办法。
>
> <details><summary>Explored a search</summary>
>
> - Searched for `bitwise_or|morphologyEx|contourArea|aspect_ratio <|drawContours\(|CvImage output_image|debug_pub\.publish\(` in `image_input.cpp`
>
> </details>
> </details>

**这帧能确定两件事。** 地面倒影通过了红色 HSV 筛选和灯条配对，所以出现了带 `R` 的黄框。车身上真正的灯条没有绿色轮廓，说明它们在进入配对之前就被筛掉了。具体卡在 HSV 还是轮廓筛选，单看这张彩色图还分不清。

**红色 HSV 筛出来的结果就是一张黑白掩膜。** 白色表示该像素符合红色阈值。你图里看到的绿色，是代码给**通过面积、长宽比和填充率检查的轮廓**画的线。

### 直接看同一帧的红色掩膜

在 `image_input.cpp` 末尾找到创建并发布 `output_image` 的两句，临时改成下面这样，让 rqt 显示形态学处理前的 `red_mask`：

```cpp
const cv_bridge::CvImage output_image(
    msg->header, sensor_msgs::image_encodings::MONO8, red_mask);
debug_pub.publish(output_image.toImageMsg());
```

重新编译、启动，回放到这个片段，**先看车身上两根真灯条所在的位置**。

- **真灯条是黑的，或只剩零星白点**，先查 HSV。这帧真灯条看起来偏橙，可以先用 `rqt_reconfigure` 小幅提高 `red_low_h_max`，再单步看真灯条能否变成连续白条。
- **真灯条已经是连续白条**，接着查闭运算后的 `closed_mask` 和面积、长宽比、填充率。先看白条在处理后是否仍然独立，再看是哪条条件把它筛掉了。

倒影框上的 `err=2.4px` 表示那四个点也能拟合出一个矩形位姿。**排查顺序先让真灯条出现在候选里，再看怎样去掉倒影。**

> 先给我讲一下我们的程序轮廓筛选的流程

你的程序是**先从黑白掩膜里找白块的边界，再逐个判断这些边界像不像一根灯条**。通过筛选的轮廓才会画成绿线，之后才轮到两根灯条配对、画黄框。

```text
彩色原图 → HSV 筛选 → 红、蓝两张黑白掩膜
        → 补短缝 → 找白块边界 → 筛选单根灯条（绿线）
        → 两两配对（黄框）
```

### 一条轮廓是怎么筛的？

1. **准备黑白图。** `cv::inRange` 把符合颜色条件的像素变成白色。红色分两段筛，合成一张 `red_mask`；蓝色生成一张 `blue_mask`。两种颜色各自走一遍后面的流程。
2. **补短缝、找边界。** `cv::morphologyEx` 尝试填上白色区域里很短的断缝。然后 `cv::findContours` 找出相连白块的外边界。此时灯条、倒影和杂点都可能在轮廓列表里。
3. **检查面积。** `cv::contourArea` 算出轮廓围住的面积。如果小于 `min_contour_area`，就跳过。这一步最容易筛掉只剩几像素的小块。
4. **检查长宽比和填充率。** 用 `cv::minAreaRect` 给轮廓套一个旋转矩形。假设矩形的长边是 `20 px`、短边是 `5 px`，轮廓围住了 `70 px²`，那么：
   - **长宽比**是 `20 ÷ 5 = 4`，回答「它有多细长」。
   - **填充率**是 `70 ÷ (20 × 5) = 0.70`，回答「轮廓占了这个矩形多少面积」。

三项检查通过后，代码才把这条轮廓存入 `light_candidates`，同时在图上画绿线。后面的配对再比较**两根**候选灯条的长度、间距和角度，合格才画黄框。

所以回到你刚才那帧，**地面有绿线和黄框，说明倒影同时通过了单条筛选和配对。车身真灯条没有绿线，问题就出在画绿线之前。** 看一眼同一帧的 `red_mask`，就能区分是真灯条一开始没变白，还是变白后又在轮廓阶段被筛掉了。

> 我把min_countour_area调成0,车身真灯条就出现了绿线，这里的z=6左右，离得比较远，我们在这里使用面积筛查，会不会导致目标稍微拉远就失效

<details><summary>1 previous message</summary>

> Context compaction
>
> Source: automatic
> Status: completed
> </details>

会。`min_contour_area` 是用**图像上的像素面积**筛轮廓。车离相机越远，同一根灯条在图像里就越小。小到低于门限时，即使 HSV 掩膜里已经有白色灯条，程序也会在面积检查时把它跳过，后面就不会画绿线，也不会拿它去配对。

如果你对比的是同一帧，且只把 `min_contour_area` 调成了 `0`，真灯条就出现了绿线，那就能确认**这帧的真灯条是被原来的面积门限筛掉的**。绿线出现说明单根灯条通过了轮廓筛选，接下来还要看两根真灯条能否配成一个正确的黄框。

面积缩小得比你直觉上可能更快。假设朝向和成像条件相近，距离从 **3 米变到 6 米**，灯条的像素宽度和高度大致各减半，面积就只剩约 **四分之一**。比如原来是 `24 px²`，到远处可能只剩 `6 px²`，这时 `12 px²` 的门限就会把它筛掉。这个例子只说明比例，你那一帧的实际轮廓面积还没测过。

**下一步先只调面积。** 用 `red_4.bag` 重播这段远距离画面，从原门限的一半开始试，观察两根真灯条能否在连续多帧里保留绿线、配成黄框，再看杂物有没有明显增多。选一个能稳定保留远处真灯条、同时还能滤掉小碎点的门限。`0` 可以作为排查时的对照。地面倒影原本就通过了面积筛选，降低门限也不会靠这一关把它去掉。

> 我还有个问题，地面上的灯条投影是真实装甲板的印射，所以从角度、x gap、y offest上，在做到不影响正确检测的前提下，都没办法筛掉这些错误条，那有没有其他方法或者筛查条件可以考虑

有。角度差、`x_gap_ratio` 和 `y_offset_ratio` 只描述**两根灯条之间的相对形状**。倒影可能保留足够相似的形状，所以继续收紧这些门限，很容易连侧身或远处的真灯条一起筛掉。可以换三个角度判断。

| 方法                        | 具体看什么                                                   | 适用情况                                                     |
| --------------------------- | ------------------------------------------------------------ | ------------------------------------------------------------ |
| **限制图像检测区域（ROI）** | ROI 就是图像里允许参与检测的区域。如果整段录像里真灯条始终在上方、倒影始终在下方，就可以排除下方那片区域。 | 最容易在 `red_4.bag` 上验证。相机俯仰变化或真灯条进入画面下方时，固定区域也可能漏检。 |
| **比较亮度和局部对比度**    | 在**原始彩色图**上，比较灯条内部的亮度与它周围背景的亮度。先取几帧，同时看远处真灯和倒影能不能分开。 | 如果两者的读数有明显差别，就能辅助筛选。直接提高 HSV 的 `V` 下限也可能把远处真灯一起去掉。 |
| **用 PnP 结果检查离地高度** | 把候选框的三维位置从相机坐标系变换到已知地面高度的坐标系，再看它是否处于真实装甲板可能出现的高度范围。 | 相机姿态变化时也能用，前提是知道相机相对地面的位姿，并验证远处的 PnP 估计够稳定。你画面上的 `z` 是沿相机光轴的深度，不能直接当离地高度。 |

**按你现在的进度，我会先验证 ROI 有没有用。** 在 `red_4.bag` 里看几帧，尤其是 **约 6 米的远处画面**和车靠近时的画面。看能否画一条分界线，让两根真灯条都在线上方、倒影都在线下方。如果有分界，就有一个简单的办法，同时保留你刚刚通过降低面积门限找回的远处灯条。如果两者在画面高度上有重叠，就别硬设一条线，接着比较原图里的局部亮度。

第六节的跟踪也会受这个问题影响。偶尔一帧错框，已有轨迹可能通过关联门限把它拒掉。但如果倒影连续多帧都被检测出来，跟踪器也可能稳定地跟着倒影走。这个现象最好先在检测这一层判断。

> 机器人会前后移动，装甲板随机器人也一直前后动，那分界线很容易被打破呀，还是说分界线也能移动、

可以移动。你的判断是对的：**固定分界线要在整段录像里都成立，动态分界线只需要在当前帧成立。** 远处真灯条和近处倒影可能出现在同一个像素高度，所以即使每一帧都能看到「真灯在上、倒影在下」，也未必能用同一条横线分开。

一种做法是让分界线**跟着车身走**。如果能从原图里找到车身或轮胎接地的位置，就可以用它作为参照，每帧重新确定检测区域，只在车身范围内找灯条。车前后移动时，检测区域的位置和大小都跟着更新。这就叫**动态 ROI**。

这里有个关键点：**车身位置得从独立的线索得到。** 如果拿当前的灯条黄框来决定下一帧搜哪里，一旦第一帧框住的是倒影，后续就可能一直在倒影附近找，反而把真灯条排除在外。

就你现在的 `red_4.bag`，可以先暂停在一帧远处和一帧近处，分别看**轮胎接地处附近能不能把真灯条和倒影分开**。如果两帧都能分开，说明跟随车身的区域值得试。要是远处车身已经暗到很难稳定定位，动态 ROI 就会多出一个容易漏检的环节，可以先用现有画面比较真灯和倒影的局部亮度。

> 那是不是需要摄像机离地尺寸和机器人实际尺寸，这些考核文件里好像没有，如果没有就先不考虑这些，我们写进readme里就好，写出我们考虑了这个想法但受限，目前主要任务是完整完成考核内容

<details><summary>2 previous messages</summary>

> 我先核对考核文档有没有提供地面标定数据，再看当前工作区能否直接修改 README。
>
> <details><summary>Explored a list, ran 3 commands</summary>
>
> - Ran `pwd && rg --files --hidden -g '!.git/**' -g 'README*' -g '*.pdf' -g '*AGENTS.md'`
>
> - Ran `git rev-parse --show-toplevel && git status --short`
>
> <details><summary>Explored a list</summary>
>
> - Listed files in `catkin_ws`
>
> </details>
>
> - Ran `pdftotext -layout 'attachments/f74e8fcb-cb5f-46c5-91cc-d300c8461ffd/视觉组最终考核.pdf' - | rg -n -C 3 '地面|离地|倒影|外参|内参|标定|尺寸|world|gimbal|rosbag|附件|TF|tf2|第六|跟踪|交付'`
>
> </details>
> </details>

我核对了考核 PDF。文档给了大、小装甲板的尺寸，要求从 `CameraInfo` 读取相机内参和畸变，但没有给出相机相对地面的安装高度、朝向或灯条的离地高度。**按离地高度筛查倒影**需要这些信息，测量整台机器人的尺寸没有必要。**动态 ROI** 可以只用图像，但需要先验证能否独立、稳定地定位车身。这两种方案都先记下来，继续做必做项。

当前工作区访问不到你电脑上的 `README.md`。可以把下面这段放到 README 的「已知问题」里：

```markdown
### 地面倒影误检

回放 `red_4.bag` 时，部分地面倒影会通过 HSV、轮廓筛选和灯条配对，形成误检框。机器人前后移动时，真灯条和倒影在图像中的位置随之变化，固定分界线有漏检风险。

考虑过两种改进：根据每帧车身位置更新检测区域，以及根据候选装甲板的离地高度过滤倒影。前者需要验证车身在远距离和低亮度下能否稳定定位，后者需要补充相机相对地面的标定和灯条的离地高度范围。本次暂未实现，将地面倒影误检作为已知局限记录。
```

接下来回到第六节，用自己的 `/ft/detection` 验证跟踪节点能输出 `/ft/track`，并在 RViz 里显示预测点。跑通后再做第七节的一键启动和演示。

> 我知道卡尔曼滤波是通过权重把传感器测量值与模型预测值结合得到数据，那α–β 滤波是什么，有什么区别，你说它比卡尔曼滤波更容易对照代码理解，请告诉我为什么

**α–β 滤波和你理解的卡尔曼滤波有一个共同点：先用模型预测，再用测量修正。** α–β 滤波把两种修正的权重直接设成参数。`α` 决定位置往测量值靠多少，`β` 决定速度要跟着修正多少。

### 对照第六节代码看

你这节的测量值是 `/ft/detection` 里 PnP 算出的位置。跟踪节点还记着上一帧估计的位置 `position` 和速度 `velocity`。匹配到当前帧的检测后，主要就做这四行：

```cpp
predicted_position = position + velocity * dt;
residual = measured_position - predicted_position;
position = predicted_position + alpha * residual;
velocity = velocity + (beta / dt) * residual;
```

- **第一行预测位置。** `dt` 是两帧图像之间隔了多少秒。假设这段时间内速度不变，用「速度 × 时间」算出移动距离。
- **第二行计算残差。** 残差就是测量位置和预测位置相差多少。
- **第三行修正位置。** 如果 `α = 0.6`，就沿着残差的方向修正 60%。
- **第四行修正速度。** 如果这一帧测得的位置比预测更靠前，就稍微调高速度，下次会预测得更远。残差的单位是米，除以 `dt` 后变成米每秒，再乘 `β` 控制修正幅度。

只看一个方向。上一帧位置是 `3.00 m`，速度是 `1.00 m/s`，过了 `0.10 s` 后预测位置是 `3.10 m`，实际测得 `3.30 m`。残差就是 `+0.20 m`。用 `α = 0.60`、`β = 0.05`，位置修正为 **`3.22 m`**，速度修正为 **`1.10 m/s`**。你能直接看到，同一个位置残差同时拉动了位置和速度。

### 为什么比卡尔曼滤波更容易读代码

|                | α–β 滤波                                                     | 卡尔曼滤波                                                   |
| -------------- | ------------------------------------------------------------ | ------------------------------------------------------------ |
| 修正权重从哪来 | 直接从 YAML 读 `α` 和 `β`，运行时按这两个参数修正            | 根据模型噪声 `Q`、测量噪声 `R` 和当前估计的不确定性，计算卡尔曼增益 |
| 每帧要维护什么 | 位置和速度                                                   | 位置和速度，以及描述估计不确定性的协方差矩阵                 |
| 调参时怎么理解 | `α` 调大，位置更贴近这一帧测量。`β` 调大，速度更快响应位置偏差 | 改 `Q` 或 `R` 会影响滤波器对预测和测量的信任程度，再通过增益影响修正幅度 |

所以读 α–β 滤波时，顺着**预测 → 算残差 → 修正位置和速度**就能手算一帧。第六节里的**提前量 `T`**用在这之后：先估计目标在当前帧的位置和速度，再用 `position + velocity * T` 算出未来的预测点。`dt` 是已经过去的帧间时间，`T` 是你想往未来看多久。

> ❯ touch tracker.yaml\
> touch: cannot touch 'tracker.yaml': Permission denied\
> 我的config文件夹图表右上角有一个锁，我没办法创建yaml，请问怎么解决

这个锁通常表示你当前的 Ubuntu 用户没有 `config` 目录的写权限。你的工作区挂载给了 Docker，如果之前在容器里用 `root` 创建 `config`，宿主机就可能看到这个目录归 `root` 所有。

**在宿主机 Ubuntu 的终端里**，先检查目录归谁：

```bash
config_dir="$HOME/ros_ws/catkin_ws/src/ft_detector/config"
ls -ld "$config_dir"
```

如果看到 `root root`，就在**同一个终端**运行下面两条。第一条把 `config` 目录的所有者改成你当前登录的用户，第二条以你的用户身份创建文件。这样之后也能用 VS Code 编辑它。

```bash
sudo chown "$(id -u):$(id -g)" "$config_dir"
touch "$config_dir/tracker.yaml"
```

`touch` 没有输出就是正常的。用 `ls -l "$config_dir/tracker.yaml"` 确认文件已经创建，然后就可以写第六节的跟踪参数了。以后在这个挂载目录里新建源码或配置文件，直接从宿主机的 VS Code 创建即可，容器里也能看到。

> launch文件夹也是，该怎么改权限

和 `config` 一样，在**宿主机 Ubuntu 的终端**里，把 `launch` 目录的所有者改成你的用户：

```bash
launch_dir="$HOME/ros_ws/catkin_ws/src/ft_detector/launch"
sudo chown "$(id -u):$(id -g)" "$launch_dir"
ls -ld "$launch_dir"
```

最后一条显示目录的所有者是 `nick` 后，就可以在 VS Code 里新建 `tracker.launch`，或在同一个终端运行：

```bash
touch "$launch_dir/tracker.launch"
```

> 我截取了部分rostopic echo反馈给你，绝大部分时间是false，你看看数据正不正常

<details><summary>3 previous messages</summary>

> 我先看这段输出里 `tracking` 是在什么时候变成 `False` 的，再对照时间戳、轨迹 ID 和位置变化，判断是短时漏检还是关联没接上。
>
> <details><summary>Explored a file, a list</summary>
>
> - Listed files
> - Read `./attachments/27e2b297-7fe1-4239-bdad-1ef23387807f/已粘贴的文本.txt`
>
> </details>
>
> <details><summary>Ran 2 commands</summary>
>
> - Ran `python3 - <<'PY'
> from pathlib import Path
> from collections import Counter
> import itertools, re, math
> txt = Path("attachments/27e2b297-7fe1-4239-bdad-1ef23387807f/已粘贴的文本.txt").read_text()
> blocks = txt.split('---')
> print('blocks:', len(blocks))
> print('status in complete and partial records:', Counter(re.findall(r'(?:tracking|king): (True|False)', txt)))
> print('partial first',repr(blocks[0][:30]),'partial last',repr(blocks[-1][-150:]))
> records=[]
> for block in blocks:
>     head = re.search(r'seq: (\d+)\s+stamp:\s+secs: (\d+)\s+nsecs: (\d+)\s+frame_id: "([^"]+)"\s+id: (\d+)\s+tracking: (True|False)',block)
>     vector_matches = re.findall(r'\n  x: (\S+)\s+  y: (\S+)\s+  z: (\S+)',block)
>     if head and len(vector_matches)==3:
>         seq,sec,nsec,frame,track,status=head.groups()
>         records.append((int(seq),int(sec)*10**9+int(nsec),frame,int(track),status=='True',*(tuple(map(float,v)) for v in vector_matches)))
> print('complete records:',len(records),'status:',Counter(r[4] for r in records),'track:',Counter(r[3] for r in records),'frames:',Counter(r[2] for r in records))
> for kind,group in itertools.groupby(records,key=lambda r:(r[3],r[4])):
>     group=list(group)
>     a=group[0]
>     b=group[-1]
>     print('run id',kind,'seq',a[0],b[0],'n',len(group),'span', (b[1]-a[1])/1e9,'time',divmod(a[1],10**9),divmod(b[1],10**9),'pos y', a[5][1],b[5][1],'v',a[6])
> pred_errs=[math.dist(p, tuple(a+b*.1 for a,b in zip(x,v))) for _,_,_,_,_,x,v,p in records]
> coast=[]
> for a,b in zip(records,records[1:]):
>     if not b[4] and b[3]==a[3]:
>         dt=(b[1]-a[1])/1e9
>         coast.append(math.dist(b[5], tuple(x+v*dt for x,v in zip(a[5],a[6]))))
> print('max future error',max(pred_errs),'max coast error',max(coast))
> PY`
> - Ran `python3 - <<'PY'
> from pathlib import Path
> from math import dist, isfinite
> import re
> from statistics import median
> path=Path("attachments/27e2b297-7fe1-4239-bdad-1ef23387807f/已粘贴的文本.txt")
> records=[]
> for block in path.read_text().split('---'):
>     match=re.search(r'seq: (\d+).*?nsecs: (\d+).*?tracking: (\w+)', block, re.S)
>     points=re.findall(r'\n  x: (\S+)\s+  y: (\S+)\s+  z: (\S+)',block)
>     if match and len(points)==3:
>         records.append((int(match[1]),int(match[2]),match[3],*(tuple(map(float,point)) for point in points)))
> print("all finite",all(isfinite(value) for row in records for point in row[3:] for value in point))
> for row in records:
>     if row[0] in (4514,4523):
>         print(row)
> for a,b in zip(records,records[1:]):
>     if b[2] == "True":
>         dt=(b[1]-a[1])/1e9
>         difference=dist(b[3], [x+v*dt for x,v in zip(a[3],a[4])])
>         print(b[0], "correction (m)",round(difference,6), "inferred innovation (m), if alpha=.60:",round(difference/.60,6))
> PY`
>
> </details>
> </details>

**这段输出的匀速外推正常，但测量更新确实偏少。** 你贴出的 27 条完整消息里，只有 4 条 `tracking: True`，其余 23 条都是 `False`，约占 85%。最长连续 10 条 `False`，这段前后两次成功更新相隔约 `0.144 s`。这个比例只代表你截取的片段。

`False` 表示这一帧**没有成功关联到可用的检测结果**。这时程序保留上一次估计的速度，继续往前推位置。我对过数据，这段的轨迹 ID 始终是 `59`，`False` 期间速度保持恒定，位置按图像时间戳推进，`position_predict` 也都等于当前位置加上 `0.1 s` 的位移。这些都符合你写的逻辑。现在要查的是，**检测节点没给出结果，还是给出了结果但跟踪节点没用上**。

先在容器的另一个终端运行下面这条，再回放同一段 bag。它只看刚才连续 `False` 的那段时间里，检测节点实际发了什么：

```bash
rostopic echo --filter 'm.header.stamp.secs == 1792940255 and 690226420 <= m.header.stamp.nsecs <= 798985755' /ft/detection
```

- **如果大多是 `detections: []`**，这一段主要要查检测端，看看是灯条没配成对，还是位姿没有成功输出。
- **如果有 `detections`**，先在 `rqt` 里确认框住的是真灯条还是倒影。如果确实是真目标，再比较检测位置与跟踪预测位置的三维距离，看看是否超出了关联门限。

把这段 `/ft/detection` 的输出贴过来就能接着判断。先保留当前的 `α`、`β` 和关联门限，方便和这次结果对照。

> 这里的`rostopic echo /ft/track`是不是截取的帧数很多，不像我们前面的隔一定时间才截取一次？这个bag中，机器人一开始在较远的地方，此时还只能检测地面的反光，也就是我们前面调参遇到的地面反光很难去除以及距离远很难识别，随后机器人才向镜头方向前进，所以有大段时间检测不到应该是正常的

对。`rostopic echo /ft/track` 会连续打印收到的消息。跟踪节点在轨迹有效时，处理一帧就可以发一条，即使这一帧只有预测也会发。你上次贴的 **27 条消息只覆盖了约 0.34 秒的图像时间**，所以终端上看起来很长。前面用的 `rostopic echo -n 1` 只取一条，`tf_echo` 则按自己的频率查询 TF。

你对这段录像的判断也合理。机器人还在远处时，**检测节点没识别出真灯条，跟踪节点就没有真目标的测量可用**。已有轨迹会先靠匀速模型外推，输出 `tracking: False`。连续 `0.5 s` 没有关联成功后，按你这版逻辑，轨迹会结束，终端可能暂时没有新输出。还有一种情况是倒影被当成检测结果并成功关联，这时也可能显示 `True`。所以要结合 `rqt` 的画面判断它跟上了什么。

验收第六节时，**重点看机器人靠近、真灯条已经能稳定配成黄框的那一段**。此时应该能看到同一个轨迹 ID 多次输出 `True`；偶尔漏一帧出现 `False`，随后能用同一个 ID 接上。如果这段仍然大多是 `False`，才值得按同一时间戳对照 `/ft/detection` 查关联。远处那段可以继续作为已知的检测局限记录。

> 我对照了一下，有一段时间装甲板离镜头很近且正对镜头静止不动，但灯条绿框一直失灵或者截住半截灯条，导致黄框近乎是在不停闪烁，且出现xyz的值也在小幅度变化，明明静止不动，其中一帧数据为x=2.83,y=0.25,z=2.26，这是为什么请分析一下，我只能确定是绿框的问题

<details><summary>3 previous messages</summary>

> 我会对照检测代码里画绿线和黄框的条件，看看半截灯条会在哪一步影响配对，以及画面的 `x`、`y`、`z` 各表示什么。
>
> <details><summary>Explored 2 lists</summary>
>
> - Listed files in `attachments`
> - Listed files
>
> </details>
>
> <details><summary>Explored 2 files, a search</summary>
>
> - Searched for `cv::solvePnP|reproj|z=|min_contour|mask_close|red_hsv|endpoints|armor_size_threshold` in `image_input.cpp`
> - Read `./attachments/6f86cb94-a006-4a45-8f3a-55882a65fe27/image_input.cpp`
> - Read `./attachments/6f86cb94-a006-4a45-8f3a-55882a65fe27/image_input.cpp`
>
> </details>
> </details>

你已经把问题缩小到**灯条检测这一步**了。按你上传的代码，绿线画的是通过面积、长宽比和填充率检查的轮廓。只画到半截，说明那一帧进入配对的候选只有半截。接下来要分清，灯条是在原图里就不完整，还是在生成掩膜或筛选轮廓时丢掉了一部分。

**为什么车静止，黄框还是会闪？** 假设两根灯条原本都是 `40 px` 长，其中一根有一帧只留下 `20 px`。两根灯条的长度比就从 `1.0` 变成 `0.5`，短的那根中心也会偏向保留下来的那半截。这一帧可能因为长度比太低或上下偏移太大而配对失败，下一帧灯条恢复完整，黄框就又出现了。

如果你读的是 **rqt 黄框上的标签**，这三个值的含义分别是：

- `x=2.83` 表示两根灯条中心的横向间距是它们平均长度的 `2.83` 倍。
- `y=0.25` 表示两根灯条中心的上下偏移是它们平均长度的 `25%`。
- `z=2.26 m` 是 `solvePnP` 根据四个灯条端点估计的相机方向上的深度。灯条截短时，紫色端点会跟着移动，即使车没动，估计出的 `z` 也会抖。

**下一步只看黄框闪烁那一帧的原图和 `red_mask`。** 有三种结果：

- **原图里灯条就少了半截**，问题在录像里的成像。先看缺失段是否变暗，或亮到发白、边界难以分辨。
- **原图完整、掩膜只剩半截**，先查 HSV。比如缺失段在原图里偏白，就优先检查那一段的饱和度 `S` 是否低于当前下限。
- **原图和掩膜都完整、绿线仍缺失或只剩半截**，再看闭运算后的轮廓，检查灯条是否和旁边的区域连成一块，以及是哪项轮廓条件让它被筛掉。

先做这个对照，再决定调哪项参数。放宽配对门限可能让半截灯条也能画出黄框，但拿这组端点算出的深度仍然容易抖。

> 怎么**只看黄框闪烁那一帧的原图和 `red_mask`**

最方便的是把 `/ft/debug/image` 临时改成**同一帧的三张图并排显示**。左边放原图，中间放 `red_mask`，右边放现在的绿线和黄框。用右边找到出问题的那一帧，再看左边和中间。

### 1. 改 `image_input.cpp` 里发布调试图的两行

在 `on_image` 回调末尾，找到 `detection_pub.publish(frame_detections);` 上面的这两行：

```cpp
const cv_bridge::CvImage output_image(
    msg->header, sensor_msgs::image_encodings::BGR8, debug_image);
debug_pub.publish(output_image.toImageMsg());
```

把它们替换成下面这段：

```cpp
// 掩膜是单通道，先转成三通道，才能和两张彩色图拼在一起。
// 黑色还是黑色，白色还是白色。
cv::Mat mask_view;
cv::cvtColor(red_mask, mask_view, cv::COLOR_GRAY2BGR);

// 从左到右依次是原图、HSV 红色掩膜、带绿线和黄框的调试图。
cv::Mat comparison_image;
cv::hconcat(
    std::vector<cv::Mat>{image->image, mask_view, debug_image},
    comparison_image);

const cv_bridge::CvImage output_image(
    msg->header, sensor_msgs::image_encodings::BGR8, comparison_image);
debug_pub.publish(output_image.toImageMsg());
```

保存后，在容器里的 `/root/ros_ws/catkin_ws` 运行 `catkin_make`，重启检测节点。`rqt_image_view` 继续选 `/ft/debug/image`。

### 2. 慢放，到坏帧时暂停

在播放 bag 的终端运行：

```bash
rosbag play --clock -r 0.2 /root/ros_ws/bags/red_4.bag \
  --topics /hk_camera/image_raw/compressed /hk_camera/camera_info
```

`-r 0.2` 是五分之一速度。到了机器人近距离静止的那段，**在播放 bag 的终端按空格暂停，再按 `s` 单步**。`s` 每次推进一条 ROS 消息，遇到 `camera_info` 时画面可能不动，再按一次即可。

当**右边的绿线只画了半截，或者黄框刚消失**时，就停在这一帧。看左边原图里的整根灯条，再看中间同一位置的白色区域。**左边完整、中间断掉，就查 HSV。中间完整、右边仍然断掉，就查闭运算和轮廓筛选。**

> 你能解析视频吗，同时播放三个画面每个画面太小了，我很难用肉眼判断

<details><summary>10 previous messages</summary>

> 可以。我会从录屏里逐帧找绿线截短或黄框消失的时刻，再把原图、掩膜和调试图里的同一块灯条区域放大对照。
>
> <details><summary>Ran 4 commands</summary>
>
> - Ran `ls -ld /mnt/data /workspace/work && python3 -c 'import cv2, PIL; print(cv2.__version__)'`
> - Ran `ffprobe -v error -show_entries format=duration:stream=codec_name,width,height,r_frame_rate -of default=noprint_wrappers=1 'attachments/dcbf7970-44cc-4c16-8c4c-b68f3a5eeb0a/录屏 2026-11-28 22-15-35.webm'`
> - Ran `python3 -c 'import cv2, PIL; print(cv2.__version__)' && pwd && ls -d /workspace/output /codex/browser/*/*/output`
> - Ran `mkdir -p work/video-mask-analysis && ffmpeg -hide_banner -loglevel error -i 'attachments/dcbf7970-44cc-4c16-8c4c-b68f3a5eeb0a/录屏 2026-11-28 22-15-35.webm' -vf 'fps=1,scale=820:-2,tile=2x4:padding=6:margin=6' -frames:v 3 work/video-mask-analysis/overview-%d.png`
>
> </details>
>
> Viewed 3 images
>
> <details><summary>Ran 6 commands</summary>
>
> - Ran `ffmpeg -hide_banner -loglevel error -ss 21.0 -i 'attachments/dcbf7970-44cc-4c16-8c4c-b68f3a5eeb0a/录屏 2026-11-28 22-15-35.webm' -filter_complex '[0:v]split=3[a][b][c];[a]crop=360:205:135:210[a1];[b]crop=360:205:954:210[b1];[c]crop=360:205:1773:210[c1];[a1][b1][c1]hstack,scale=1620:-2:flags=neighbor' -frames:v 1 work/video-mask-analysis/zoom-21.png`
> - Ran `python3 -c 'import PIL, numpy; print(PIL.__version__, numpy.__version__)' && ls -d /workspace/output /codex/browser/*/*/output /mnt/data`
> - Ran `ffmpeg -hide_banner -loglevel error -ss 19.5 -i 'attachments/dcbf7970-44cc-4c16-8c4c-b68f3a5eeb0a/录屏 2026-11-28 22-15-35.webm' -t 3.2 -vf 'fps=8' work/video-mask-analysis/frame-%02d.png`
> - Ran `ls -ld /mnt /workspace /codex /workspace/work && fc-list :lang=zh | head -4`
> - Ran `ffmpeg -hide_banner -loglevel error -i 'attachments/dcbf7970-44cc-4c16-8c4c-b68f3a5eeb0a/录屏 2026-11-28 22-15-35.webm' -vf 'fps=8,trim=start=19.5:end=22.75,setpts=PTS-STARTPTS' work/video-mask-analysis/frame-%02d.png`
> - Ran `ffmpeg -hide_banner -loglevel error -i work/video-mask-analysis/frame-%02d.png -filter_complex "select='not(mod(n,4))',format=rgb24,split=3[a][b][c];[a]crop=310:165:145:240[a1];[b]crop=310:165:964:240[b1];[c]crop=310:165:1783:240[c1];[a1][b1][c1]hstack=inputs=3,tile=1x7:padding=4:margin=4" -frames:v 1 work/video-mask-analysis/close-grid.png`
>
> </details>
>
> Viewed an image
>
> <details><summary>Ran 3 commands</summary>
>
> - Ran `python3 - <<'PY'
> from PIL import Image
> import numpy as np
> from colorsys import rgb_to_hsv
> from pathlib import Path
> for idx in [5,9,13,17,21]:
>     arr=np.asarray(Image.open(Path(f'work/video-mask-analysis/frame-{idx:02}.png')).convert('RGB'))
>     farr=arr.astype(float)
>     errors=[]
>     for d in range(1629,1646):
>         a=farr[205:393,135:420]
>         b=farr[205:393,135+d:420+d]
>         errors.append((np.median(abs(a-b)),d))
>     print("frame index, time, offset",idx,19.5+(idx-1)/8,min(errors))
>     for left,right in [(247,266),(315,339)]:
>         lamp=arr[270:331,left:right]
>         br=np.min(lamp,axis=2)
>         cols=br.max(axis=0)
>         x=left+cols.argmax()
>         top,bottom=np.where(br.max(axis=1)>150)[0][[0,-1]]+270
>         print('  peak x, bright y bounds',x,top,bottom)
>         for y in [top+2, int((top+bottom)/2),bottom-2]:
>             print(y,[(sx,tuple(map(int,arr[y,sx])),(round(h*180),round(s*255),round(v*255)),int(arr[y,sx+819,0])) for sx in range(x-4,x+5) for h,s,v in [rgb_to_hsv(*(p/255 for p in arr[y,sx]))]])
> PY`
> - Ran `ls -la /mnt /workspace/work/video-mask-analysis | head -12 && printenv | cut -d= -f1 | rg 'OUTPUT|ARTIFACT|WORKSPACE|SANDBOX'`
> - Ran `ffmpeg -hide_banner -filters 2>/dev/null | rg 'drawtext|hstack|vstack' && fc-match 'DejaVu Sans'`
>
> </details>
>
> 录屏约 20 秒处有一帧很典型：原图里两根灯条都亮着，红色掩膜却主要留下了细边，右侧的绿线也只剩一截。我正在把这一帧和随后有黄框的一帧裁到同样大小，方便直接对照。
>
> <details><summary>Ran a command</summary>
>
> - Ran `ffmpeg -y -hide_banner -loglevel error -i work/video-mask-analysis/frame-05.png -i work/video-mask-analysis/frame-17.png -filter_complex "[0:v]format=rgb24,split=3[a0][b0][c0];[a0]crop=148:88:218:257[a0crop];[b0]crop=148:88:1037:257[b0crop];[c0]crop=148:88:1856:257[c0crop];[a0crop][b0crop][c0crop]hstack=inputs=3,scale=1332:264:flags=neighbor,pad=1332:306:0:38:color=0x171717,drawtext=text='20.0 s  |  Original':x=16:y=10:fontsize=21:fontcolor=white,drawtext=text='20.0 s  |  Red HSV mask':x=460:y=10:fontsize=21:fontcolor=white,drawtext=text='20.0 s  |  Detection overlay':x=904:y=10:fontsize=21:fontcolor=white[row0];[1:v]format=rgb24,split=3[a1][b1][c1];[a1]crop=148:88:218:257[a1crop];[b1]crop=148:88:1037:257[b1crop];[c1]crop=148:88:1856:257[c1crop];[a1crop][b1crop][c1crop]hstack=inputs=3,scale=1332:264:flags=neighbor,pad=1332:306:0:38:color=0x171717,drawtext=text='21.5 s  |  Original':x=16:y=10:fontsize=21:fontcolor=white,drawtext=text='21.5 s  |  Red HSV mask':x=460:y=10:fontsize=21:fontcolor=white,drawtext=text='21.5 s  |  Detection overlay':x=904:y=10:fontsize=21:fontcolor=white[row1];[row0][row1]vstack" -frames:v 1 work/video-mask-analysis/red-mask-comparison.png`
>
> </details>
>
> Viewed an image
>
> <details><summary>Ran a command</summary>
>
> - Ran `rm -- work/video-mask-analysis/overview-{1,2,3}.png work/video-mask-analysis/frame-[0-9][0-9].png work/video-mask-analysis/close-grid.png && ls -lh work/video-mask-analysis/red-mask-comparison.png`
>
> </details>
> </details>

能。我逐帧看了录屏，**灯条在原图里是完整的，到了 `red_mask` 里就只剩细边和碎段。** 这是这段黄框闪烁的上游原因。

我把两帧的灯条区域放大了三倍。每行从左到右是原图、红色掩膜、检测结果。[查看放大对照图](/workspace/work/video-mask-analysis/red-mask-comparison.png)

- **约 20.0 秒**，数字 `4` 两侧的灯条在原图里都完整发亮，但掩膜只留下空心、断续的边缘。右灯条只画出半截绿线，这一帧没有黄框。
- **约 21.5 秒**，两根灯条的掩膜仍然是空心的，但留下的轮廓足够长，这一帧又配出了黄框。

**先检查 `red_low_h_max`，也就是红色低段的色相上限。** 我从录屏里抽样了几个灯芯像素，它们偏黄，按 OpenCV 的量纲估算 `H` 约在 `25–33`。这个范围受录屏缩放和压缩影响，用来判断优先查哪个参数。若你当前的上限还是 `10`，可以在 `rqt_reconfigure` 里小步调高这一项，回放同一段，看**右灯条的白色区域能否连起来，黄框能否连续出现**。

> &#x20; low:\
> &#x20;   lower: [0, 60, 80]\
> &#x20;   upper: [10, 255, 255]\
> &#x20; high:\
> &#x20;   lower: [170, 60, 80]\
> &#x20;   upper: [179, 255, 255]应该怎么改，改low-upper第一个值吗

对，改 `red_hsv.low.upper` 的**第一个值**。这三个数按 `[H, S, V]` 排列，所以改的是红色低段的**色相上限**。第一轮可以把 `10` 改成 `20`：

```yaml
red_hsv:
  low:
    lower: [0, 60, 80]
    upper: [20, 255, 255]
  high:
    lower: [170, 60, 80]
    upper: [179, 255, 255]
```

建议先在 `rqt_reconfigure` 里把对应的 **`red_low_h_max`** 滑块拉到 `20`，回放刚才那段，看右灯条在掩膜里是否更连贯、黄框是否少闪。如果 `20` 还有明显断裂，再试 `25`，同时留意地面倒影和其他杂物有没有更多地进入掩膜。

选一个能稳定保住两根灯条的较小值，再写进 YAML。**只改 YAML，保存后重启 `roslaunch` 就能生效。**

> 改成20好了很多，挺稳定的，我决定先把另外一个red包测完然后测蓝包，但为什么会这样root@LEGION:\~/ros_ws# rosbag play --clock -l /root/ros_ws/bags/red_1&3.bag --topics /hk_camera/image_raw/compressed /hk_camera/camera_info\
> [1] 10137\
> bash: 3.bag: command not found\
> root@LEGION:\~/ros_ws# [INFO] [1795883471.240562578]\: Opening /root/ros_ws/bags/red_1\

文件名 `red_1&3.bag` 里的 `&` 被 Bash 当成了「把前面的命令放到后台运行」。所以 `rosbag` 只收到了 `/root/ros_ws/bags/red_1`，而 Bash 又把后面的 `3.bag` 当成另一条命令执行。

**给完整的 bag 路径加引号**，就可以直接重跑：

```bash
rosbag play --clock -l '/root/ros_ws/bags/red_1&3.bag' \
  --topics /hk_camera/image_raw/compressed /hk_camera/camera_info
```

`[1] 10137` 是刚才启动的后台任务。可以在同一个终端运行 `jobs`，如果它还显示为运行中，就先用 `kill %1` 停掉，再执行上面的命令。

> 我截取了这个包部分echo，这个包有两个机器人，所以同时可能有两个甚至以上检测到的装甲板，你检查一下，**先确认 `/ft/track` 持续有数据、同一块清楚的板能维持同一个 ID，看看会不会频繁换ID**

<details><summary>2 previous messages</summary>

> 我先统计这段 `/ft/track` 的消息间隔和 ID 变化，再看 ID 变化前有没有丢失观测，以及位置是否突然跳到另一处。
>
> <details><summary>Explored a file, a search, ran 2 commands</summary>
>
> <details><summary>Explored a file, a search</summary>
>
> - Read `./attachments/1ce4a200-6c78-4fa2-be89-f86d99c0877e/已粘贴的文本.txt`
> - Searched for `WARNING|WARN|^id:|^tracking:|^  seq:|^  frame_id:` in `已粘贴的文本.txt`
>
> </details>
>
> - Ran `python3 - <<'PY'
> from pathlib import Path
> from collections import Counter
> from itertools import groupby
> from math import dist
> from statistics import median
> path=Path('attachments/1ce4a200-6c78-4fa2-be89-f86d99c0877e/已粘贴的文本.txt')
> parts=path.read_text().split('---')
> import re
> rows=[]
> for part in parts:
>     head=re.search(r'seq: (\d+)\s+stamp:\s+secs: (\d+)\s+nsecs: (\d+)\s+frame_id: "([^"]+)"\s+id: (\d+)\s+tracking: (True|False)',part)
>     points=re.findall(r'\n  x: (\S+)\s+  y: (\S+)\s+  z: (\S+)',part)
>     if head and len(points)==3:
>         n,sec,nsec,frame,track,flag=head.groups()
>         rows.append((int(n),int(sec)*10**9+int(nsec),frame,int(track),flag=='True',*(tuple(map(float,p)) for p in points)))
> print("complete",len(rows),"stats",Counter((r[3], r[4]) for r in rows),"span",(rows[-1][1]-rows[0][1])/1e9)
> print("seq",rows[0][0],rows[-1][0])
> all_dt=[(b[1]-a[1])/1e9 for a,b in zip(rows,rows[1:])]
> print("dt min median max",min(all_dt),median(all_dt),max(all_dt),"seq_gaps",[(a[0],b[0]) for a,b in zip(rows,rows[1:]) if b[0] != a[0]+1])
> for id_,g in groupby(rows,key=lambda r:r[3]):
>     g=list(g)
>     print("track ID",id_,"span",(g[-1][1]-g[0][1])/1e9,"first",g[0],"last",g[-1])
>     print("max position step", max(dist(a[5],b[5]) for a,b in zip(g,g[1:])))
> for a,b in zip(rows,rows[1:]):
>     if a[3]!=b[3]:
>         print("change",a[0],b[0],"dt", (b[1]-a[1])/1e9,"jump",dist(a[5],b[5]))
> prd=[dist(r[7], [p+.1*v for p,v in zip(r[5],r[6])]) for r in rows]
> print("max forecast error",max(prd))
> PY`
>
> <details><summary>Explored a file</summary>
>
> - Read `./attachments/1ce4a200-6c78-4fa2-be89-f86d99c0877e/已粘贴的文本.txt`
>
> </details>
>
> - Ran `python3 - <<'PY'
> from pathlib import Path
> from collections import Counter
> from itertools import groupby
> from math import dist, isfinite
> from statistics import median
> import re
> blocks=Path('attachments/1ce4a200-6c78-4fa2-be89-f86d99c0877e/已粘贴的文本.txt').read_text().split('---')
> rows=[]
> for block in blocks:
>     head=re.search(r'seq:\s*(\d+)\s+stamp:\s+secs:\s*(\d+)\s+nsecs:\s*(\d+)\s+frame_id:\s*"([^"]+)"\s+id:\s*(\d+)\s+tracking:\s*(True|False)',block)
>     points=re.findall(r'\n  x:\s*(\S+)\s+  y:\s*(\S+)\s+  z:\s*(\S+)',block)
>     if not head or len(points)!=3: continue
>     n,sec,nsec,frame,track,flag=head.groups()
>     rows.append((int(n),int(sec)*10**9+int(nsec),frame,int(track),flag=='True',*(tuple(map(float,p)) for p in points)))
> print('blocks',len(blocks),'complete',len(rows),'counts',Counter((r[3],r[4]) for r in rows),'span',(rows[-1][1]-rows[0][1])/1e9)
> for id_,g in groupby(rows,key=lambda r:r[3]):
>     g=list(g)
>     print(id_,len(g),g[0][0],g[-1][0],(g[-1][1]-g[0][1])/1e9, g[0][5], g[-1][5], 'max step',max(dist(a[5],b[5]) for a,b in zip(g,g[1:])))
> intervals=[(b[1]-a[1])/1e9 for a,b in zip(rows,rows[1:])]
> steady=[dt for dt,(a,b) in zip(intervals,zip(rows,rows[1:])) if a[3]==b[3]]
> print('usual dt min med max',min(steady),median(steady),max(steady),'missing seq',[(a[0],b[0]) for a,b in zip(rows,rows[1:]) if b[0]!=a[0]+1])
> for a,b in zip(rows,rows[1:]):
>     if a[3]!=b[3]: print('switch dt',(b[1]-a[1])/1e9,'step',dist(a[5],b[5]),'new velocity',b[6])
> print('all finite',all(isfinite(v) for r in rows for p in r[5:] for v in p))
> PY`
>
> </details>
> </details>

**这段 `/ft/track` 有连续输出，截取范围内只换了 1 次 ID。** 我数了 24 条完整消息，覆盖约 `0.675 s` 的图像时间。

| 轨迹 ID | 输出情况                                                     |
| ------- | ------------------------------------------------------------ |
| `7015`  | 连续 8 条都是 `False`。速度保持恒定，位置继续按匀速模型外推。 |
| `7016`  | 连续 16 条都是 `True`，约 `0.325 s` 内每次都匹配到了观测，ID 一直是 `7016`。 |

换 ID 时，位置相差约 **`2.44 m`**，而且 `7016` 的第一条消息速度从零开始，符合**旧轨迹结束后，重新建立了一条轨迹**的表现。你截取的开头已经是 `False`，所以还需要前面最后一条 `True` 的时间戳，才能核实是否满了 `0.5 s` 才丢轨。

**这段可以确认 ID 没有来回切换。** `7016` 段内相邻输出的位置最多变动约 `2.8 cm`，轨迹看起来连续。要确认它一直跟着**同一块实体装甲板**，可以挑两块板同时清楚可见的几秒，在 RViz 里看预测点是否始终跟着同一块板移动，同时用 `rostopic echo /ft/track/id` 看编号是否保持一致。

> 怎么看RViz，我前面把它关闭了

新开一个终端把 RViz 打开即可。保持 bag 回放、检测节点和跟踪节点运行。

**在宿主机 Ubuntu 的新终端里**，给容器里的 `root` 显示权限，然后进入容器：

```bash
xhost +SI:localuser:root
docker exec -it -e DISPLAY="$DISPLAY" ros_noetic_env bash
```

**进入容器后**运行：

```bash
cd /root/ros_ws/catkin_ws
source devel/setup.bash
rosrun rviz rviz
```

RViz 打开后，在左侧 **Displays** 配置三项：

1. **Global Options → Fixed Frame** 设为 `camera_optical_frame`。这是你刚才 `/ft/track` 输出里的坐标系。
2. 点左下角 **Add → Marker**，展开新增的 **Marker**，把 **Marker Topic** 选为 `/ft/debug/marker`。球形标记就是跟踪节点输出的预测位置。
3. 再点 **Add → TF**。`armor_*` 的坐标轴表示检测到的装甲板位置，可以和预测球对照。

挑两块板同时清晰可见的那一段，观察**预测球是否持续跟着同一组坐标轴移动**。预测球可能沿运动方向稍微领先，因为它显示的是 `0.1 s` 后的估计位置。

> 这一步是不是得把tracker节点launch，我刚刚把它关闭了

对，先把跟踪节点启动起来。`/ft/debug/marker` 是它发布的，节点关掉后，RViz 的下拉列表里可能就找不到这个话题了。

在容器里新开一个终端运行：

```bash
cd /root/ros_ws/catkin_ws
source devel/setup.bash
roslaunch ft_detector tracker.launch
```

让这个终端保持运行，然后切回 RViz，在 **Marker Topic** 选 `/ft/debug/marker`。检测节点和 bag 也在运行时，等跟踪节点匹配到一块板，RViz 就会显示预测球。

> 这个青球是ID=0的情况吗，图中有多个框但只有一个球是正常的吧，正常的话我换一个单个机体的包试试

**多个黄框、一个青球是正常的。** 检测节点可以给同一帧里的多块板画黄框，跟踪节点只锁定其中一块，青球显示这条轨迹提前 `0.1 s` 的预测位置。

黄框旁的 **`ID=0` 是当前帧的检测编号**，每帧会重新编号。青球对应的是 **`/ft/track` 里的轨迹 ID**，比如你刚才看到的 `7016`。同一条轨迹在这一帧可能对应黄框 `ID=0`，下一帧也可能对应 `ID=1`。

可以换回单车的 `red_4.bag`。你之前这个包的跟踪消息里 `frame_id` 是 `hk_camera_ca`，所以换包后也把 RViz 的 **Fixed Frame** 切到 `hk_camera_ca`。重点看车靠近、真灯条能稳定形成黄框的那一段，观察青球是否跟着那块板走，同时用 `rostopic echo /ft/track/id` 确认轨迹编号是否保持一致。

> 请帮我整理最后验收的要点

<details><summary>2 previous messages</summary>

> 我先核对第七节的原文，再用你已经跑通的检测和跟踪 launch 拼一个总入口，按保存 RViz 配置、编写 launch、回放验收的顺序来。
>
> <details><summary>Explored a list, ran 3 commands</summary>
>
> <details><summary>Explored a list</summary>
>
> - Listed files
>
> </details>
>
> - Ran `pdftotext -layout 'attachments/f74e8fcb-cb5f-46c5-91cc-d300c8461ffd/视觉组最终考核.pdf' - | sed -n '145,192p;257,310p'`
>
> - Ran `python3 - <<'PY'
> from xml.etree import ElementTree
> doc = """<launch>
>   <arg name="fixed_frame" default="camera_optical_frame"/>
>   <param name="/use_sim_time" value="true" type="bool"/>
>   <include file="$(find ft_detector)/launch/blue_mask.launch"/>
>   <include file="$(find ft_detector)/launch/tracker.launch"/>
>   <node pkg="rviz" type="rviz" name="ft_demo_rviz"
>         args="-d $(find ft_detector)/config/ft_demo.rviz -f $(arg fixed_frame)"/>
> </launch>"""
> root = ElementTree.fromstring(doc)
> assert [element.tag for element in root] == ['arg', 'param', 'include', 'include', 'node']
> print('Launch XML parses successfully.')
> PY`
>
> - Ran `curl -fsSL --max-time 8 https://raw.githubusercontent.com/ros-visualization/rviz/noetic-devel/src/rviz/visualizer_app.cpp | rg -n -C 2 'fixed-frame|display-config'`
>
> </details>
> </details>

第七节要把你已经跑通的链路接成**一个启动入口**。先用一条 `roslaunch` 启动检测、跟踪和 RViz，再用 `rosbag play` 给它们送图像。按你现在的目录，在 `ft_detector` 包里准备 `config/ft_demo.rviz` 和 `launch/demo.launch` 就可以。

### 1. 保存 RViz 配置

在已经能看到青球的 RViz 里，确认左侧有 **TF** 和 **Marker**，其中 **Marker Topic** 是 `/ft/debug/marker`。演示先用 `blue_1.bag`，所以把 **Fixed Frame** 设成 `camera_optical_frame`。调整视角，让你能同时看清装甲板坐标轴和预测球。

然后点 **File → Save Config As**，保存到容器里的这个路径：

```text
/root/ros_ws/catkin_ws/src/ft_detector/config/ft_demo.rviz
```

`.rviz` 是 RViz 保存的显示配置。以后启动时加载它，就能恢复你这次选好的话题、坐标系和视角。

### 2. 编写总启动文件

在 VS Code 的 `src/ft_detector/launch/` 下新建 `demo.launch`：

```xml
<launch>
  <!-- 默认演示 blue_1.bag，换包时可以传入对应的相机坐标系。 -->
  <arg name="fixed_frame" default="camera_optical_frame"/>

  <!-- ROS 节点使用 rosbag play --clock 发布的录像时间。 -->
  <param name="/use_sim_time" type="bool" value="true"/>

  <!-- 复用已经验证过的启动文件，由它们各自加载 YAML。 -->
  <include file="$(find ft_detector)/launch/blue_mask.launch"/>
  <include file="$(find ft_detector)/launch/tracker.launch"/>

  <!-- -d 加载刚保存的 RViz 配置，-f 指定参考坐标系。 -->
  <node pkg="rviz" type="rviz" name="ft_demo_rviz"
        args="-d $(find ft_detector)/config/ft_demo.rviz -f $(arg fixed_frame)"/>
</launch>
```

这里的 `<include>` 相当于把已有的两个 launch 接进总入口。`$(find ft_detector)` 会让 ROS 找到 `ft_detector` 包的位置，所以别人把工作区放在不同目录，也可以用这份 launch。

### 3. 跑一次完整验收

先停止之前单独启动的检测、跟踪和 RViz。在**能打开图形窗口的容器终端**里运行：

```bash
source /root/ros_ws/catkin_ws/devel/setup.bash
roslaunch ft_detector demo.launch
```

看到两个节点启动、RViz 自动打开后，在另一个容器终端播放：

```bash
rosbag play --clock /root/ros_ws/bags/blue_1.bag \
  --topics /hk_camera/image_raw/compressed /hk_camera/camera_info
```

按考核要求确认这几项：

- **检测与跟踪有输出**。`rostopic echo -n 1 /ft/detection` 和 `rostopic echo -n 1 /ft/track` 都能收到消息。到了清楚的片段，能看到检测列表有内容、跟踪为 `True`。
- **两处可视化正常**。`rqt_image_view` 选 `/ft/debug/image` 能看见检测框，RViz 能看见装甲板的 TF 坐标轴和青色预测球。
- **动态调参实时生效**。在 `rqt_reconfigure` 里调高 `min_contour_area`，观察较小的轮廓是否消失，再调回原值确认效果恢复。

这三项通过后，就按**一键启动 → 回放 → 展示检测、跟踪和预测球 → 演示一次在线调参**的顺序录制 2–3 分钟视频。上面的 launch 已检查过 XML 语法，实际启动要以你容器里的两个 launch 文件和保存好的 `.rviz` 配置为准。
