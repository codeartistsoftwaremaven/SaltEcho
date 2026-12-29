# 0.16.0　盐海之城

从盐滩看，双塔之间的青铜盘指向旧船坞。沿左侧盐线走，石阶在旧水面附近换成了木板。登上高台回头，钟架在脚下，门上的白线比站立面低 1.55 米。计货间可以按住 Q 俯察，松开后回到原来的视角。

## 港城剖面

| 层次 | 设计与制作 |
| --- | --- |
| 湖床前场 | 湖床为零点。铜钟前的断环标记测深位置。铜条压入石座，钟绳周围保持通行。仅在引擎启动图隐藏原有 BSP 平台并关闭它的碰撞。 |
| 西岸货道 | 40 级石阶，四级补板，8 米水线，9.55 米高台。靠岸一侧做了扫描岩壁、碎石坡、泄水盐痕、踏步护边、磨损石柱和货物滑轮。短残拱留出俯瞰门盘的视线。 |
| 港门 | 中轴沿 +X，门组锚点为 (64, 0, 0) 米。叠券包着刻度、辐条和铜叶，双塔上的标尺接到上层水道。门楼东西两侧采用 6.4 米跨距。西侧缺两跨，东侧保留较完整的支撑。 |
| 山腰 | 三道高架引水桥、三排阶地建筑、七座观察塔基和六座塔顶仪器亭。桥墩不堵西翼缺口，后排中央留低谷，塔群避开门盘中轴。远景暂时无法进入。 |
| 远山 | 叠加起伏山脊、迎风坡积雪、裸岩沟槽和高空云层。远山为三维表面。天空只采样全景上部，低速移动。 |

[剖面参数](../Art/AncientHarbor/section.json)控制塔位、桥线与门翼。旧码头平面仍由 [PortKit](../Art/PortKit/layout.json) 管理。设计草模展示比例和高差。可编辑门组含 18 个对象、278,100 个三角面。FBX 在导入时合批，使用五个材质槽。门楼、前场和梯边的装饰采用同一局部坐标，C++ 负责可走地面、碰撞、平台、拱室、城市远景和运行时组合。修改塔、门、铜环和梯边时也应核对碰撞。

## 来源与重建

本版新增两组 Poly Haven [CC0](https://polyhaven.com/license) 输入。下载地址、作者和 SHA-256 见 [门墙清单](../Art/Surveyor/manifest.json) 和 [天空清单](../Art/AncientHarbor/manifest.json)。

- Rob Tuytel 的 [Sandstone Blocks 04](https://polyhaven.com/a/sandstone_blocks_04) 提供 2K 颜色、DirectX 法线、粗糙度和高度。高度参与色调遮蔽，不做几何位移。
- Greg Zaal 的 [Kloofendal 48d Partly Cloudy](https://polyhaven.com/a/kloofendal_48d_partly_cloudy) 提供天空 JPG，作为自发光背景使用。太阳、环境光和雾单独配置。
- [扫描岩石与地表](../Art/Shore/README.md)复用 Rock Face 02、Boulder 01、Stone 01、Dry Ground 01。[旧木板](../Art/Quarter/README.md)沿长边取样，修补板从木纹带中裁出，避免横向重复板缝。铜、纤维和角色素材沿用已有清单。

在 Linux 项目根目录按 [构建说明](../README.md) 配置 UE 5.4.4 和 Blender 2.93.18。使用普通用户，设置 UE_ROOT 和 BLENDER。首次构建需联网或按清单预置源文件。项目中的历史 Lin 文件保留做归档。新版 40 骨角色从输入文件重新生成到 Saved/Surveyor。首次更新已有的 0.15 工程时，请把 Content/Harbor/Shore 中生成的 M_rock_face_02、M_boulder_01、M_stone_01 三个 uasset 移到 Content 外备份，再运行构建。导入器保留已有材质图，干净检出不需要这一步。

```bash
python3 Tools/CityAssets.py --layout
bash Tools/ue.sh build
python3 Tools/CityAssets.py --ready
"$BLENDER" -b --factory-startup --python-exit-code 1 -P Tests/CityModel.py
bash Tools/package.sh
```

[生成器](../Tools/AncientHarbor.py)按米设计，把 Y 映射到 Blender 负 Y，模型单位为厘米。脚本写入 Saved/AncientHarbor/GaugeGate.blend 和 GaugeGate.fbx。可在生成后运行下列命令复查独立门组和场景草模。草模读取保存的门组，只有比例占位。要保留手工修改，请另存源文件，避免下次脚本执行覆盖生成物。

```bash
"$BLENDER" -b --factory-startup --python-exit-code 1 -P Tools/AncientHarbor.py -- --preview
"$BLENDER" -b --factory-startup --python-exit-code 1 -P Tools/CityStudy.py
```

[导入脚本](../Tools/CityImport.py)将模型和天空写入 /Game/Harbor/Ancient，主网格为 SM_SaltCity。脚本校验生成签名。手改剖面后先更新 C++ 布局再编译。程序运行时使用默认参数 -PortKitPass=1 -ShorePass=2。另加 -SaltAmber 即可切换同场景低角度暖光方案。默认采用 24° 斜光，暖光降到 15°，前者更容易看清左岸石梯和门框。静态模型和材质相同。使用 Vulkan SM5、TAA、屏幕空间反射、直接光和辅助补光，未启用 Lumen 或硬件光追。

## 验证与取舍

- 比例草模暴露了屋顶与门冠齐平的问题。压低中央住区，增加两侧塔亭。断拱近景发现悬空券石，移除无支撑的部分。复跑时引水桥曾伸进左翼缺口，向山内退 6 米。两处遮挡分别在 Blender 和 C++ 检查。
- 独立版实机比较了 23 个视点，另有 6 组同场景灯光比较。出生点和原地仰望机位相同，步行机位由相同路线停步，相机最大位置差 0.213 米。高台回望第一轮被近处断拱遮住，缩短后可看到门盘。最终还清除了启动地图自带的灰色平台。
- Linux Development 通过 BuildCookRun，随后重新链接启动平台修正并复测。双钟、回响、升降台、旧居、工坊、第五泊位、回程和试玩隔离已通过输入回放。第三人称往返连续录制，使用串流按键、鼠标和正常 F 跟船，截取前 119.83 秒，无声。非真人盲测。未新做真人试听、Windows 打包或跨硬件验证。
- GCC、Epic v22 Clang、ASan/UBSan 和串流测试通过。426 个碰撞实体，7,179 次高台胶囊采样，4,001 次航线检查，21 个近墙方向。远山基部细分改变后，相机测试计数为 64,557，实际净空判定不变。
- 复测命令为 `bash Tools/check.sh`、`bash Tools/check.sh v22`、`SANITIZE=1 bash Tools/check.sh`。先生成角色，再用带 NumPy、SciPy 的 Python 执行 `python3 Tests/ClimbCoverage.py --all` 和 `python3 Tests/ClimbStrain.py`。两种对角线的 1,001 个上攀姿势均未检出衣摆或躯干穿插。原裤缝问题边在 62.7% 时由 0.666 厘米延到 2.042 厘米，静止长度至少 2.5 毫米的边最大拉伸 4.253 倍。55% 姿势仍有 90 条边超过三倍。
- 在**独立、可重置的试玩实例**中运行 `Stream/check_art.py`。设置 SALT_ECHO_PORT，并分别设置 LIN_CITY=full、LIN_CITY=lights、LIN_UPPER_QUAY=1、LIN_WALK=1。每轮使用独立的 Saved 目录。脚本会重置试玩进度。录像原帧写入 Saved/Stream/motion，时间戳来自收帧端。正式存档没有参与。
- 新增二进制素材和评审文件保留在私有交付中，公开仓库提供源代码、清单、模型生成与测试脚本。

### 性能记录

Tesla P100 16 GB，UE5.4.4 Linux Vulkan，目标上限 30 fps。按 SALT_MS 日志时间计算，去掉首 20 帧与尾 5 帧。帧间隔按中位数和 P95 列出，包含串流采集成本。两版各一次回放，不代表硬件基准。

| 线路 | 分辨率 | 平均 fps | 帧间隔 ms |
| --- | --- | ---: | ---: |
| 0.15 门前 | 1080p | 21.17 | 47 / 50 |
| 0.16 门前 | 1080p | 20.03 | 50 / 54 |
| 0.16 左岸往返 | 1080p | 19.94 | 50 / 55 |
| 0.16 连续探索 | 720p | 23.28 | 43 / 47 |

连续探索的 170 次进程采样中，显存峰值 775 MiB，RSS 峰值 1,380.3 MiB。录制端实收 17.37 fps，收帧间隔 P95 为 96.07 ms。未达到稳定 30 fps。岩壁和远山的切面、连续拱廊的重复感以及近景衣料变形仍需改进。
