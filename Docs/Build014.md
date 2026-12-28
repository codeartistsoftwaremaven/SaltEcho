# 高处的遗民 · 0.14.0 预览

## 走到旧水线之上

从盐滩出生点面向巨门，先沿湖床向左岸横穿。找到两段用横木补过的石梯，转回巨门方向上行。第 40 级踏面与卸货廊齐平，高出湖床 9.55 米。朝巨门走，左手前两间拱室可以进去。第一间能看到记货重与工钱的刻度，第二间是吊绳旁积满盐的小碗。观察文字随接近出现。走到断廊，沿原路下梯，回到铜钟。

这条路可选，沿途没有任务道具，也不改变原来的剧情和存档。完整港区使用 [高台与阶梯](../Plugins/SaltEcho/Source/SaltEcho/Private/HighQuay.inl) 和 [上层拱廊](../Plugins/SaltEcho/Source/SaltEcho/Private/QuayGallery.inl)。只有左岸两间拱室开放。切换为旧建筑或单墩样板时不应出现上层游览提示。

## 重建林

在 Linux 下准备 C++14 编译器、Python 3 和 Blender 2.93.18。把 Blender 可执行文件加入 PATH，或把环境变量 BLENDER 设为它的完整路径。在仓库根目录运行下列命令。

```bash
python3 -B Tests/FieldAssets.py
python3 -B Tools/SurveyAssets.py --fit
python3 -B Tools/InspectLin.py
python3 -B Tests/Hem.py --strict
python3 -B Tests/Transfer.py
OPENBLAS_NUM_THREADS=1 python3 -B Tests/ClimbCloth.py
bash Tools/check.sh
```

1. [输入清单](../Art/Surveyor/manifest.json)中的 base.obj、head.target.gz 和八份局部形态数据来自 MakeHuman MPFB 核心资产。head 是成年女性全身体型，另外八份用于眉弓、脸颊、唇线等局部。每个输入校验长度与 SHA-256。已缓存这十份输入时可运行 `python3 Tools/SurveyAssets.py --fit --offline`。完整 UE 美术构建另需材质和海岸数据。
2. [量体脚本](../Tools/Tailor.py)在同一拓扑上调整五官、面部色彩过渡、发束和袖褶。输出为 `Saved/Surveyor/Lin.blend` 和 `Saved/Surveyor/Lin.fbx`，包含 65,454 个蒙皮顶点、128,696 个三角面和 40 根骨骼。请保留 Art 目录中的历史文件。两个版本可能有相同的骨骼数，不能据此确认脸型更新。输入摘要与局部形态权重都参与缓存判断。
3. 在 [UE 5.4.4 环境](../README.md)中使用下列命令。使用默认的角色与海岸导入流程。导入完成后再打包，避免复用旧角色。

```bash
bash Tools/ue.sh check
bash Tools/ue.sh build
python3 Tools/SurveyAssets.py --ready
bash Tools/ue.sh smoke
```

启动日志中应出现 `SALT_SURVEYOR on Lin bones=40 materials=6`。用人物转台检查脸部、正面、背面、架镜及近身调查五个机位。

## 验证动作与路线

[上攀检测](../Tests/ClimbCloth.py)另需 NumPy 和 SciPy。它沿用 0.13 评审中的左裤腿选边和线段与三角形相交判据，从 [C++ 测试](../Tests/Ankle.cpp) 的 `--cloth` 输出读取三维转膝、侧移和前衣片驱动。旧脚本仅重放平面屈伸，适合检查 0.13 基线。对新版请使用仓库里的检测脚本。

| 检查 | 预览构建记录 |
|---|---|
| 0.13 上攀基线 | 264 / 1,001，峰值 71 条边，进度 39.3% 至 65.6% |
| 0.14 左裤腿对上衣及活动下摆 | 两种三角剖分各 1,001 个姿势，两个区域均为零命中 |
| 前衣片相邻采样点 | 每 0.1% 取样，驱动位移最大约 0.431 厘米 |
| 低位调查 | 123 个采样姿势，零命中 |
| 左踝 48.2% 至 53.1% | 前移 13.20 厘米，抬腿阶段峰速 4.86 米 / 秒 |
| 双向攀爬腿靴与断渠 | 两个起点，各 1,329 个姿势，零命中 |
| UE 侧后两次回放 | 支撑期共 54 个采样，靴底与台面最大间隙约 3.62 毫米 |
| 高台步行 | 三条走线，7,179 个胶囊采样点，走进两间计货间并折返 |

几何检测针对指定网格、动作和走线。它没有覆盖全身布料自碰撞、所有相机方向或所有可达姿态。实机录像可用于另行评价动作的重量感与流畅度。

在无玩家的独立测试实例中，启动完整港区、林和 UE 原生串流。把 SALT_ECHO_PORT 指向该测试实例，再运行 `LIN_UPPER_QUAY=1 python3 -B Stream/check_art.py`。该脚本会重开测试局，从出生点发送实际移动输入，验证梯顶、两间室内的角色高度及下行返回。不要在有玩家的试玩实例上运行。原主线另行回放，覆盖内钟、下行、点灯、旧居、工坊、登记所和第五泊位。上述记录均为自动化测试。
