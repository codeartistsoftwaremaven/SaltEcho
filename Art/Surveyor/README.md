# 测绘员与旧港门 · 美术重建

## 林的野外装备

0.15 从 MakeHuman 完整成年女性拓扑生成带权重的量体参考。13,380 个参考点保留在 Blender 隐藏对象中。上衣裁自躯干和双臂的 2,335 个点，肩缝与袖子共用拓扑。重新分配腋下的蒙皮权重后，布料表面细分到 36,442 个点。导出只选着装角色和骨架，避免叠加一层被衣物遮住的全身皮肤。

[制作脚本](../../Tools/Tailor.py) 输出厘米制网格，61,203 个蒙皮顶点、118,090 个三角面、40 根骨骼、九个材质槽。UV0 负责表面细节，UV1/2 携带线性颜色。皮肤独立计算色泽和粗糙度。背包使用 Hessian 230，冲锋衣使用 Terlenka。手套、长裤和改制的登山靴沿用 [MakeHuman 服装数据](../Field12/README.md)。

| 来源 | 使用位置 |
|---|---|
| [MakeHuman 核心资产](https://static.makehumancommunity.org/about/license.html) | 全身量体、躯干与上臂裁片、头脸及耳部形态 |
| [Terlenka](https://polyhaven.com/a/terlenka) 与 [Brown Leather](https://polyhaven.com/a/brown_leather) | 冲锋衣、手套、靴子，法线与粗糙度。背包另用 Hessian 230 |
| [Rock 06](https://polyhaven.com/a/rock_06) 与 [Red Sandstone Wall](https://polyhaven.com/a/red_sandstone_wall) | 单石 1.5 m 和砌墙 2 m 贴图，底色、法线、粗糙度 |

本轮引入的数据为 CC0。逐文件作者、用途、源地址、字节数和 SHA-256 见 [manifest.json](manifest.json)。[Poly Haven 许可](https://polyhaven.com/license) 适用于素材本身。动作与新增美术的许可见[单独清单](../Field12/manifest.json)。旧有的岩石、木板、篮筐等仍按原清单单独管理。

### 运动驱动

[C++ 运行时重定向](../../Source/SaltEchoGame/Lin.cpp) 将角色组件变换转换到肩线校准后的骨架空间。旧 17 个节点继续计算目标，新路径在生成原网格前返回。保持原碰撞胶囊、步高、角色移动和任务时钟。待机、行走、慢跑使用 Quaternius 的重定向曲线。攀爬、调查仍由状态和约束实时求解。

| 参考节点 | 目标骨 |
|---|---|
| 0 | Root、Pelvis、Chest、Neck、ClavicleL/R、Transit。另叠加胸部扭转和仪器抬升 |
| 1/5、2/6、9/10 | Thigh、Shin、Foot 左右各一 |
| 3/7、4/8、12/13 | Arm、Forearm、Palm、Tip0 左右各一 |
| 15/16 | Digits、Tip1…4 左右各一 |
| 11、14 | Head、Tie、Harness，眼球和眼睑随头部运动，附加视线和眨眼 |

### 服务器构建

在仓库根目录设置 UE_ROOT。首次构建和完整蒙皮测试使用 Blender 2.93.18，命令名为 `blender` 或用 `BLENDER` 指定可执行文件。0.15 构建读取 `Saved/Surveyor/Lin.fbx`，编辑文件写入同一目录。`Art/Surveyor` 下的历史二进制不参与构建。不要用 36 骨模型覆盖 40 骨版本。

```bash
python3 Tools/SurveyAssets.py --fit
python3 Tools/InspectLin.py
python3 Tests/Transfer.py
```

量体与发片贴合需要 base.obj、head.target.gz、八份局部面部形态和马尾、眉毛、睫毛三组 OBJ、MHClO、PNG，共十九份输入。服装 OBJ 已在仓库内。离线重建请先准备十九份清单输入，再使用 `--fit --offline`。完整 UE 构建还需要其他材质。见[0.15 人物与双腿覆盖检查](../../Docs/Build015.md)。

如有建筑更改，编辑 [layout.json](../PortKit/layout.json) 后运行生成器。下列命令在已配置的 Linux UE 5.4.4 环境执行。

```bash
python3 Tools/PortLayout.py
bash Tools/check.sh
bash Tools/ue.sh check
bash Tools/ue.sh build
python3 Tools/SurveyAssets.py --ready
bash Tools/ue.sh smoke
bash Tools/package.sh
bash Tools/trial_bundle.sh Saved/StagedBuilds/Linux Saved/FirstPlay013.tar.gz
```

[LinImport.py](../../Tools/LinImport.py) 由 UE 命令行触发，单独保存骨架。构建检查 FBX、生成脚本、清单与 20 份编辑器资产的内容摘要。只生成传统资源的构建可设置 SALT_ECHO_ART11=0 跳过导入，已有缓存仍可被加载。运行时用 -SurveyorPass=0 或 -PortKitPass=0 明确关闭。查看 SALT_SURVEYOR、SALT_PORT、SALT_SHORE 判别实际资源状态。

## 港墙

[PortKit.h](../../Plugins/SaltEcho/Source/SaltEcho/Private/PortKit.h) 仅生成可见层，吸收旧拱石、立柱及既有损伤形状。坐标单位为米，面向湖面的外法向为 −X。Moor 的 H 是墩顶，W 为完整标记。Wing 从 Y 至 H，W 为顶高。Pier 的 H 和 W 为柱高和柱宽。Axle 的 H 和 W 是环心高度及半径。Shoulder 指定四道外拱的纵深、起拱高度、内半径和圈数。Buttress 指定高扶壁的起点、间距与每侧数量。旧闸岩根在 ShorePass.cpp 按原岩面占地补承托。

单块承重石与有灰缝的填充面共用按世界高度计算的 8 米盐带。接触面的磨损沿用承力下弧，盐晶垂挂集中在盐带下口。新旧批次使用独立随机状态。退役表面只有相机阻挡三角形继续有效。自动测试按坐标排序逐项比较所有相机面、碰撞体、随机序列及视线。

- A 取出生点，B 取第一座完整系缆墩，C 取外钟正面，D 为错位石屏，E 为旧闸，F 为内港。
- -PortKitPass=2 仅加载样板，1 是整段。-ShorePass=2 固定旧扫描层。
- -SaltPlates 仅用于独占的临时盲测实例，搭配 LIN_PLATES=1。-SaltLookbook 与 LIN_TURNTABLE=1 用于转台，SALT_CAPTURE_HD=1 可选 1080p。正常试玩不得加这两个机位参数。
- Stream/check_art.py、check.py、check_quarter.py、check_shore.py 均会重置进度。只在空闲的专用副本设置 SALT_ECHO_PORT，逐一运行。LIN_MOVIE=1 逐帧记录一次连续运动和对应时间。
