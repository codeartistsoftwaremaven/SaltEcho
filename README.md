# 盐海回声 · Salt Echo 0.5.0 预览一 · 失落之城

**第一章《最后一班渡船》** · Unreal Engine 5.4.4 · Linux x86_64 · 第三人称科幻考古探索原型

昆仑山北麓，一座高原盐湖退水后的第十七天。你独自走上湖床，手里的测绘任务只有一行字——找到旧船坞。

盐壳上的铜钟还能响。试着拉动钟绳，抬头看看船从哪里经过。

![盐面以下一百四十五米，走出岩缝](Docs/Proof/050/opening.jpg)

**山腹支线**　等到第一章片尾字幕结束，在内钟旁退出沙盘视角，按 E 下行。也可以在出生点附近按 V 直达。侧身穿过岩缝时，用手电照一照左壁的水纹。走出裂缝后，镜头会拉远，方向仍由你控制。

沿崖边走到青铜闸台。按 E 在四档水位间切换，浮标停稳后按住 F 约 1.2 秒合闸。按 V 回到下行前的位置。本次开放裂缝、崖台与水闸，对岸的楼群暂时只能远望。

[失落之城实机图与测试记录，含解谜结果](Docs/Proof/050/README.md)

[查看八张船头测绘实机图](Docs/Proof/041/README.md)

右侧货船的断板上有三道白痕。站到踏木前按 E，翻上船头后按住 Q。用鼠标把十字线对准船徽中央，稳住约半秒。镜圈变青后松开 Q，按 E 下船。拉响铜钟后留意水位标。进入旧航道时，靠近左边的裂缝，沿墙向前即可侧身通过。也可从盐滩直达铜钟，走宽阔的主航道。

[古港前后对照](Docs/Proof/040/README.md) · [第五格与沙盘机位（含结尾）](Docs/Proof/031/README.md) · [美术概念图](Docs/ArtDirection.png)

从盐湖退水后的岸线进入港口。左侧是向湖心倾倒的装卸拱廊，右侧的木船只剩一副肋骨。越过旧水位，青铜环上留着系缆的磨痕。进入山体时，留意断链下面的船徽。

本次预览保留第一章「失踪的第五艘船」的线索和结局。角色使用 11 个程序化关节，腿部采用两段式逆向运动学。角色和场景仍处于原型阶段。

## 试玩

| 按键 | 动作 |
| --- | --- |
| W、A、S、D | 行走。平地上保持固定镜距和朝向 |
| 移动鼠标 | 自由环视，无需按住鼠标键。串流版在开始或继续探索时自动请求锁定指针 |
| 左 Shift | 奔跑 |
| 按住 Q | 在船头架起测绘镜。松开后保留原来的第三人称视角 |
| E | 在白痕附近登船，在船头下船。观察货架浮雕、水位标和船牌。靠近铜钟时拉动钟绳 |
| 按住 F | 在渡船回响前半段主动跟船。松开即停，保留当前朝向。移动或手动转向也会退出跟随 |
| F（内钟响后） | 切换沙盘视角。静止等候将自动俯视一次，走动或主动转向随时取消，微小鼠标抖动不会打断 |
| V | 在出生点附近预览地下城。在山腹内按 V 返回地表 |
| E、按住 F | 在崖边闸台调水位、合闸 |
| 方向键、C | 串流版转动视角、恢复平视 |
| Esc 或 P、R | 串流版暂停、重玩 |

仓库包含第一章的 UE 工程、C++ 插件、五份项目材质（含旧版回退材质）、两段钟声、关卡资料、测试和可选的[浏览器串流服务](Stream/README.md)。引擎和 SDK 需另行准备。仓库发布源码和项目资产。Linux 开发包可在服务器上构建。

## 在 Linux 上运行

使用普通用户和可写的项目目录。先准备已授权的 [Unreal Engine 5.4.4 Linux 安装](https://www.unrealengine.com/en-US/linux)。将 `UE_ROOT` 指向包含 `Engine` 子目录的安装目录。

```bash
git clone https://github.com/codeartistsoftwaremaven/SaltEcho.git
cd SaltEcho
export UE_ROOT=/path/to/UE_5.4.4
bash Tools/ue.sh check
bash Tools/ue.sh build
```

- **图形窗口**　有图形桌面和 Vulkan SM5 环境时，执行 `bash Tools/ue.sh play`。使用 `/Engine/Maps/Entry` 作为入口，开始游戏时由 `AEchoGameMode` 生成角色、港口和光照。
- **无窗口测试**　执行 `bash Tools/ue.sh smoke`。测试会模拟两次敲钟并检查渡船、双响和沙盘。成功标记为 `SALT_ECHO_SMOKE_PASS`，日志保存在 `Saved/Logs`。
- **浏览器串流**　参照[串流运行说明](Stream/README.md)。UE5 原生模式直接串流 Vulkan 游戏视口。无可用 Vulkan 设备时可使用 CPU 预览。平时由玩家控制视角，只有内钟后的沙盘有一次可取消的升镜。

- **Linux 独立包**　完成编辑器构建后运行 `bash Tools/package.sh`。在支持 Vulkan 的 Linux 桌面运行 `Saved/Archive/Linux/SaltEchoGame.sh`。脚本构建 Development 版本，输出目录不纳入 Git。

已验证 Linux 打包、Vulkan 离屏启动和串流通关。GPU 串流输出 1280 × 720 画面。硬件扬声器的空间定位和图形桌面的键鼠手感仍待试听、试玩。详见[本版验证](Docs/Proof/031/README.md)。

## 源码与验证

```bash
bash Tools/check.sh
python3 -B Tests/Preflight.py -v
python3 -B Stream/test_vertical_look.py -v
```

上述测试使用 Bash、C++14 编译器和 Python 3.6+，无需启动引擎。可选用 `SANITIZE=1 bash Tools/check.sh` 检查内存问题。安装 Epic v22 Linux SDK 后，将 `UE_SDK_V22` 指向工具链的 `x86_64-unknown-linux-gnu` 目录并运行 `bash Tools/check.sh v22`。

- [玩家、相机与 HUD](Source/SaltEchoGame) 负责移动、输入、碰撞和提示。
- [航线与事件时序](Plugins/SaltEcho/Source/SaltEcho/Public/HarborLogic.h) 供 UE、独立测试和串流程序共用。
- [港口插件](Plugins/SaltEcho/Source/SaltEcho/Private) 生成遗迹、湖面和渡船，处理回响、钟声和沙盘。
- [材质生成脚本](Tools/Materials.py) 由构建脚本在缺少项目材质时调用。

<details>
<summary>关卡设计与验收路线（含谜底）</summary>

[第一章设计](Docs/FirstChapter.md) · [古港平面图](Docs/HarborPlan.svg)。早期设计与现有实现有差异，实际航线以代码为准。


1. 出生点朝 +X。在白色湖床上能看清红色巨门、悬空铜环和钟绳，远处按 E 无效。近距离检查脚底接触、相机碰撞和中文字体。
2. 外钟在 (27, 0) 米。敲钟后湖面于 8 米高处渐显，船在约 2.68 秒后过钟顶。回响共 18 秒，观察右转时的船帆对比度与水面透明度。连按不应叠加，结束后可再次敲钟。
3. 经过 (55, 38) 米绕开错位岩壁，从侧面看见暗航道。不开回响也能进坞。接近门边时检查镜头是否穿过无碰撞的装饰岩层。
4. 观察货架与水位标可获得额外比对线索。无需收集物品，也可直接走到 (94, 31) 米的内钟。
5. 拉动内钟，在 1.60 秒与 2.45 秒的剧情节点听到两声回应。看右岸船徽下的最后一格，等镜头升起。航线在 9.05 秒抵达船坞，9.62 秒再出发，11 秒亮至山内。
6. 在等待期间移动，验证相机保持手动。留在内钟附近按 F，可重新查看沙盘。现阶段没有战斗、存档、完整地下城市和后续章节。
