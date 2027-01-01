# 0.18.0 预览 · 消失的海

**从残船回望退水后的昆仑。** 沿右侧船肋走到断板，按 E 登船。自由转动时保留原有步行和船头镜头。在船头按住 F 看巨门，用鼠标微调，松手回到先前的朝向。按住 Q 仍是手动测绘，按 E 原路下船。F 在渡船回响时仍用于跟船。前往左侧石阶，在卸货廊上回看旧水位和远岸。

## 范围

D 场景以 C 的闸门和码头为基底，移除封住西侧湖面的高墙，重排地平线和远岸。退水后的远景包括残损栈桥、吊梁、不同高度的冲积坡、浅滩和两重雪岭。建模的最外层约在 800 米处，玩家仍在原港区内移动，远景建筑没有开放。原来的航道、水位线、调查、聚落和剧情未扩展。

静态层分为 Strand、Landing、Lock、Berths、Coast、Kunlun 和 Brine。UE 加载时叠加扫描岩块、可控角色、回响、交互与光照。为了保留编辑性，前桅与绞缆、岸堤、拱门压顶、盐滩、冲沟和冰川各为独立网格。原有 A/B/C 对照与 D 分开保存于同一个私有工程。Blender 的平涂预览只用于检查造型。观察视角在场景 D 第 2 帧，普通船头在第 7 帧，西侧在第 9 帧。

## 从源码重建

使用 Blender 4.3.2（自带 NumPy）、Linux、Bash、C++17 和 Python 3。以下输出目录必须尚不存在。

```bash
export BLENDER=/path/to/blender
bash Tools/rebuild018.sh --public /tmp/salt018
python3 Tests/Horizon018.py /tmp/salt018/sea/Harbor018
```

该流程先从源码构建 C 和测绘基准，再生成 D。无需下载评审包。若已有完整的 A/B/C 研究文件，第一行命令的 --public 也可换为该 0.17 .blend 文件的路径。不要把已经含 D 的文件交给生成器。手工编辑 D 时保留物件的 region、材质 salt_id 与面属性 Exposure，使用以下命令单独导出和复核。

```bash
"$BLENDER" -b --factory-startup --disable-autoexec --python-exit-code 1 \
  /tmp/salt018/sea/SaltEcho_Master018.blend -P Tools/Export018.py -- /tmp/edited018
/tmp/salt018/verify /tmp/edited018
python3 Tests/Horizon018.py /tmp/edited018
```

按 [0.17 构建说明](Harbor017.md) 准备同一套 UE 材质、角色、扫描资产及依赖。在工程根放置完整的 Harbor018 目录，检查 manifest.json 和全部七个 .sem，随后执行 Tools/package.sh。Linux 游戏也可在已编译 0.18 可执行文件的项目 Content 同级部署 Harbor018。启动日志应出现 `SALT_018 sea=1`。没有 Harbor018 时保留 0.17 环境选择；若所选地区读取失败，按原逻辑退回旧环境。升级时请使用独立输出目录，避免残留的版本被误选。

## 复测与限制

- 服务器使用 UE 5.4.4 Linux Vulkan Development 与此前已烘焙的兼容内容。只重编译了原生游戏目标，未做一次全量重烘焙。主工程关闭自动执行，重开后直接导出、从源码重建、从 A/B/C 重建所得七个文件与清单一致。静态三角面共 632,792，不含引擎追加的扫描网格与动态对象。
- Tests/Harbor017.cpp 检查 428 个基础碰撞盒、三条系船环基脚探线和 4,001 次航线采样。另按航线各连续线段检查静态三角形包围盒与船体包围圆，最小余量 0.177 米。场景单位为米。可视轮廓不等于逐三角面物理碰撞。
- 在隔离的无正式存档试玩实例上运行 Stream/check_art.py。环境变量 LIN_HARBOR=1 测登船、F、Q、下船、钟声与回望，LIN_UPPER_QUAY=1 测上楼、两个房间和返回，LIN_MOOR=1 从三条路径接近基脚并回头，LIN_ATLAS=1 配合 -SaltAtlas 取鸟瞰。回放会重置该实例的进度，勿对玩家会话执行。
- `FFMPEG=/path/to/ffmpeg python3 Tests/Horizon018.py Harbor018 /path/to/focus.jpg` 检查 16∶9 画面中的铜钟与门盘。旧投影沿用 4∶3 基准，虽然回报 62°，截图仅分开约 13% 画宽。现在按住 F 时按实际视口修正基准，两次捕获分别为 16.98% 和 17.08%。检测器只适用于固定曝光及此构图。其他宽高比未经实测。
- 同一轮实际输入回放通过从地表双钟、升降台、旧居、工坊、登记所到第五泊位的流程。属于自动回放，尚未进行真人盲测。评审视频为无声采集。仪器帧率和 WebSocket 接收帧率分别统计，采集端在服务器本机，未包含玩家公网链路。

## 素材来源

本轮使用项目既有的扫描岩石与板材，不增加对外部下载的依赖。Poly Haven 的 [Rock Face 02](https://polyhaven.com/a/rock_face_02)、[Boulder 01](https://polyhaven.com/a/boulder_01)、[Stone 01](https://polyhaven.com/a/stone_01) 和 [Weathered Brown Planks](https://polyhaven.com/a/weathered_brown_planks) 沿用项目中的 CC0 资产与清单。生成脚本新增山体、堤岸、甲板、绳具与远岸结构。0.17 评审工程和石座修正来自本轮用户提供的研究包与补丁，原研究资料与录屏仅供私有评审。

## 本次实机样本

测试环境为 Tesla P100，30 fps 帧率上限。1080p 船头路线、左岸路线的游戏线程计时样本平均分别为 30.00 和 29.68 fps。720p 登船和左岸两段连续录像分别长约 104 秒与 121 秒，游戏帧率 29.93 和 30.00 fps，录制端实际收到 22.16 和 25.30 帧/秒。metrics.json 中各耗时数组按中位数、P95、最大值排列，单位为毫秒。RHI_GPU 全零表示该通道没有可用的硬件计时数据。

地平线上的高山近看仍有分面，浅水受屏幕空间反射覆盖范围限制。场地未增加独立的远岸可玩内容。未经手工逐点检查的岩块、绳索、脚印为视觉道具。
