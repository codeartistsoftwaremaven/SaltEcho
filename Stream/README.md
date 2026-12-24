# 《盐海回声》浏览器串流

单人试玩，适用于没有 Vulkan 图形驱动的 Linux 计算节点。UE 5.4.4 以 `-game -nullrhi -SaltEchoStream` 运行，负责移动、碰撞、第三人称相机与剧情。软件渲染器读取 UE 输出的视点、人物动作和事件时间，复用港口、渡船和湖面网格，输出 896 × 504 的 JPEG。浏览器播放项目自带的两段 WAV。当前画面使用预览材质和光照，未启用 UE 原生 Pixel Streaming。

## 运行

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

使用 [画面对照](http://127.0.0.1:17954/compare) 查看三个机位。要运行并行测试，请使用独立工作目录，并在服务器和测试进程中设置相同的 SALT_ECHO_PORT 环境变量，同时调整 SSH 转发端口。

## 操作和测试

WASD 移动，Shift 奔跑，鼠标或方向键环视，E 拉钟绳。C 恢复平视，Esc 或 P 暂停，R 重玩。浏览器未锁定鼠标时可按住左键拖动。手动俯仰范围为下视 18° 到上视 66°，单个常规输入包最多改变 5.22°。UE 与串流使用相同出生点，面向第一口钟。

```bash
python3 -B Stream/test_vertical_look.py -v
```

以下端到端测试会操作正在运行的游戏并重置进度。先关闭试玩标签页，确认状态页中的 `connected` 为 false。测试通过 WebSocket 模拟按键走完航线，验证两声回应和片尾，再回到出生点。抓取的帧保存在 `Saved/Stream`。

```bash
python3 -B Stream/check.py
```
