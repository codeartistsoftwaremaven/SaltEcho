# 《盐海回声》浏览器串流

单人串流支持两种渲染方式。UE5 原生模式直接采集 Vulkan 游戏视口，软件模式使用独立的 CPU 预览程序。两种方式都由 UE 负责角色、碰撞、镜头与剧情，浏览器通过 WebSocket 收取 JPEG、同步字幕和播放两段钟声。

## UE5 原生 GPU 模式

使用有 Vulkan SM5 设备和驱动的 Linux 主机，按[工程说明](../README.md)构建 UE 5.4.4 项目。用有项目写权限的普通用户运行，需要 flock、Python 3 和 Tornado。两个终端都在项目根目录运行。第一个启动游戏，第二个在首帧出现后启动网页服务。

```bash
bash Stream/gpu.sh
```

```bash
SALT_ECHO_VIEWPORT=1 SALT_ECHO_PORT=17960 python3 -u Stream/server.py
```

使用打包后的 Development 程序时，将项目中的 `Stream`、`Docs/Proof/030`、`Docs/Proof/031` 和 `Docs/Proof/040` 按相对路径复制到 `Linux/SaltEchoGame`。以这个目录作为项目根目录，使用相同的命令。GPU 模式无需编译或启动软件渲染器。UE 以 1280 × 720 离屏绘制，帧率上限 30，实际帧率取决于主机和连接。硬件负责场景绘制，画面仍以 JPEG 传输。

使用 SSH 转发 `127.0.0.1:17960` 后访问 [GPU 试玩入口](http://127.0.0.1:17960/)。[状态页](http://127.0.0.1:17960/health) 应显示 `viewport` 为 `UE5`，`ue` 和 `renderer` 均为 true。安装 Pillow 后可运行 `python3 -B Stream/check_viewport.py` 检查画面新鲜度、尺寸、像素和 19 个状态字段。下文的路线测试在此模式下需设置 `SALT_ECHO_PORT=17960`。

## 软件预览模式

不设置 `SALT_ECHO_VIEWPORT` 时，以下命令使用 896 × 504 软件渲染。两种模式同时运行时应分开使用项目目录和端口。

先按[工程说明](../README.md)准备 Linux UE 5.4.4，设置 `UE_ROOT`，构建编辑器目标和材质。还需 g++、OpenMP、libjpeg 开发库、flock、Python 及 Tornado。已验证的环境使用 Python 3.6 和 Tornado 5。以下命令都在项目根目录运行，使用有权读写工程的普通用户。

第一个终端构建软件渲染器并启动 UE。首次加载可能需要数分钟。

```bash
bash Stream/build.sh
bash Stream/game.sh
```

第二个终端启动串流服务。

```bash
python3 -u Stream/server.py
```

在同机浏览器访问 [试玩入口](http://127.0.0.1:17954/)，或通过 SSH 将该端口转发到自己的电脑。使用实际的登录名和主机名替换示例。

```bash
ssh -N -L 127.0.0.1:17954:127.0.0.1:17954 user@server
```

服务仅监听回环地址，由 SSH 负责远程访问控制。请勿将串流端口直接开放到公网。访问 [状态页](http://127.0.0.1:17954/health) 时，`ue` 和 `renderer` 都为 true 表示服务已就绪。仅支持一名玩家。关闭页面暂停，结束 UE 进程会丢失进度。

使用 [画面对照](http://127.0.0.1:17954/compare) 查看三组 UE5 原生画面和八组历史软件预览对照。要运行并行测试，请使用独立工作目录，并在服务器和测试进程中设置相同的 SALT_ECHO_PORT 环境变量，同时调整 SSH 转发端口。

## 操作和测试

选择「开始探索」或「继续探索」后直接移动鼠标即可环视，无需再点画面。允许浏览器锁定指针后可连续转圈。按 Esc 或 P 暂停并释放指针，切换到其他窗口也会暂停。若浏览器拒绝锁定，移动画面内的光标仍可转向，触及窗口边缘时可用方向键继续。

WASD 移动，Shift 奔跑，移动鼠标或使用方向键环视。E 观察考古物件或拉钟绳，回响前半段按住 F 才会跟船，松开后保留当前朝向。走动、明显移动鼠标或按方向键都可以退出跟随。内钟响后静候可俯视沙盘，按 F 切换，走动或主动转向立即退出，轻微抖动会被过滤。C 恢复平视，R 重玩。碰到墙壁时镜头仍会缩短，离开后恢复。手动俯仰范围为下视 18° 到上视 66°，单个常规输入包最多改变 5.22°。UE 与串流使用相同出生点，面向第一口钟。

```bash
python3 -B Stream/test_vertical_look.py -v
node Stream/test_mouse_look.js
node Stream/test_spatial.js
```

以上三项测试不需要游戏实例。第二项使用 Node.js 16 或更高版本模拟鼠标和焦点事件，检查浏览器客户端发出的控制数据。第三项检查原有两声回应的左右声道、随朝向变化的声像与距离衰减。串流版在浏览器端播放原始录音，未采集 UE 混音输出。

以下两项端到端测试会操作正在运行的游戏并重置进度。先关闭试玩标签页，确认状态页中的 `connected` 为 false。使用独立测试实例，把下面的端口改为其实际端口。第一项在出生点左右各转 744°，检查跨越 ±180° 时的方向、相机位置、俯仰限位、反向响应和暂停恢复。第二项通过 WebSocket 模拟按键走完航线，检查两条观察线索，刻意延迟第一声的画面确认，再验证第二声、第五格亮起后的暂停恢复、重复画面确认、背对钟体的升镜、沙盘俯视与退出、片尾，再回到出生点。抓取的帧保存在 `Saved/Stream`。

```bash
export SALT_ECHO_PORT=17961
python3 -B Stream/check_orbit.py
python3 -B Stream/check.py
```
