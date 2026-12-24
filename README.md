# 盐海回声 · Salt Echo 0.3.0-preview.1

**第一章《最后一班渡船》** · Unreal Engine 5.4.4 · Linux x86_64 · 第三人称科幻考古探索原型

昆仑山北麓，一座高原盐湖退水后的第十七天。你独自走上湖床，手里的测绘任务只有一行字——找到旧船坞。

盐壳上的铜钟还能响。试着拉动钟绳，抬头看看船从哪里经过。

![货架旁的搬运浮雕](Docs/Proof/030/bearers-new.jpg)

[本轮改动、同机位对照与验证记录](Docs/Proof/030/README.md)

*上图由独立预览程序根据关卡网格生成。角色、建筑和材质仍在原型阶段。另见[美术概念图](Docs/ArtDirection.png)。*

## 试玩

| 按键 | 动作 |
| --- | --- |
| W、A、S、D 和鼠标 | 行走、环视 |
| 左 Shift | 奔跑 |
| E | 靠近铜钟后拉动钟绳。回响结束后可再次敲响 |
| 行走或明显转动鼠标 | 接管跟随渡船的镜头，轻微抖动不打断引导 |
| 方向键、C | 串流版转动视角、恢复平视 |
| Esc 或 P、R | 串流版暂停、重玩 |

仓库包含第一章的 UE 工程、C++ 插件、四份项目材质、两段钟声、关卡资料、测试和可选的[浏览器串流服务](Stream/README.md)。引擎和 SDK 需另行准备。目前提供源码，尚未打包发布可执行游戏。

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
- **浏览器串流**　参照[串流运行说明](Stream/README.md)。UE 负责角色、碰撞和剧情，CPU 绘制共享网格，浏览器显示画面并播放钟声。

已在 Linux 上完成 UE 5.4.4 编辑器目标构建、无窗口测试和软件串流路线测试。UE 原生 Vulkan 画面、空间音效和独立打包仍待验证。上一版记录见[引擎构建记录](Docs/Proof/Engine54.txt)和[独立测试记录](Docs/Proof/Checks.txt)。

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
4. 在 (94, 31) 米敲响内钟，核对 1.60 秒和 2.45 秒的两声回应，转头辨认来声方位。沙盘水路在 5.8 秒时延伸至山内，随后出现“那里还有人。”和章末字幕。结束后可继续观察。
5. 在 UE 中实测材质编译、声音衰减、长帧应答、帧率、重复开局及打包后的资源加载。现阶段没有战斗、存档、完整地下城市和后续章节。

</details>
