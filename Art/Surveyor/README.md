# 测绘员与旧港门 · 美术重建

## 林的野外装备

[Lin.blend](Lin.blend) 和 [Lin.fbx](Lin.fbx) 是同一次 Blender 2.93.18 导出的编辑源与运行输入。仅使用 MakeHuman 核心数据里的成年女性头脸、耳部和形态变换。短靴、长裤、手套取自 [MakeHuman 服装网格](../Field12/README.md)。外套、低马尾、背包、折叠脚架和黄铜测绘镜由 [Tailor.py](../../Tools/Tailor.py) 生成。单网格 18,724 个源顶点、36,564 个三角面，厘米制。FBX 分成六个材质槽。UV0 覆盖皮革和衣料细节，UV1/2 携带线性 RGB，避免烘焙后 GPU 蒙皮路径丢失顶点色。仓库内含用于重定向的 CC0 动作库。

| 来源 | 使用位置 |
|---|---|
| [MakeHuman 核心资产](https://static.makehumancommunity.org/about/license.html) | 仅提取头部网格并套用成年面部形态 |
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
| 11、14 | Head、Tie、Harness |

### 服务器构建

在仓库根目录设置 UE_ROOT。通常直接使用已提交的 FBX。首次构建需联网，或按清单将经过验证的下载结果预置到对应 Art 目录。重新设计模型时，先下载源数据，再执行以下可选步骤。

```bash
python3 Tools/SurveyAssets.py
blender -b -t 4 --factory-startup --python-exit-code 1 -P Tools/Tailor.py
cp Saved/Surveyor/Lin.{blend,fbx} Art/Surveyor/
```

如有建筑更改，编辑 [layout.json](../PortKit/layout.json) 后运行生成器。下列命令在已配置的 Linux UE 5.4.4 环境执行。

```bash
python3 Tools/PortLayout.py
bash Tools/check.sh
bash Tools/ue.sh check
bash Tools/ue.sh build
python3 Tools/SurveyAssets.py --ready
bash Tools/ue.sh smoke
bash Tools/package.sh
bash Tools/trial_bundle.sh Saved/StagedBuilds/Linux Saved/FirstPlay011.tar.gz
```

[LinImport.py](../../Tools/LinImport.py) 由 UE 命令行触发，单独保存骨架。构建检查 FBX、生成脚本、清单与 20 份编辑器资产的内容摘要。只生成传统资源的构建可设置 SALT_ECHO_ART11=0 跳过导入，已有缓存仍可被加载。运行时用 -SurveyorPass=0 或 -PortKitPass=0 明确关闭。查看 SALT_SURVEYOR、SALT_PORT、SALT_SHORE 判别实际资源状态。

## 港墙

[PortKit.h](../../Plugins/SaltEcho/Source/SaltEcho/Private/PortKit.h) 仅生成可见层，吸收旧拱石、立柱及既有损伤形状。坐标单位为米，面向湖面的外法向为 −X。Moor 的 H 是墩顶，W 为完整标记。Wing 从 Y 至 H，W 为顶高。Pier 的 H 和 W 为柱高和柱宽。Axle 的 H 和 W 是环心高度及半径。Shoulder 指定四道外拱的纵深、起拱高度、内半径和圈数。Buttress 指定高扶壁的起点、间距与每侧数量。旧闸岩根在 ShorePass.cpp 按原岩面占地补承托。

单块承重石与有灰缝的填充面共用按世界高度计算的 8 米盐带。接触面的磨损沿用承力下弧，盐晶垂挂集中在盐带下口。新旧批次使用独立随机状态。退役表面只有相机阻挡三角形继续有效。自动测试按坐标排序逐项比较所有相机面、碰撞体、随机序列及视线。

- A 取出生点，B 取第一座完整系缆墩，C 取外钟正面，D 为错位石屏，E 为旧闸，F 为内港。
- -PortKitPass=2 仅加载样板，1 是整段。-ShorePass=2 固定旧扫描层。
- -SaltPlates 仅用于独占的临时盲测实例，搭配 LIN_PLATES=1。-SaltLookbook 与 LIN_TURNTABLE=1 用于转台，SALT_CAPTURE_HD=1 可选 1080p。正常试玩不得加这两个机位参数。
- Stream/check_art.py、check.py、check_quarter.py、check_shore.py 均会重置进度。只在空闲的专用副本设置 SALT_ECHO_PORT，逐一运行。LIN_MOVIE=1 逐帧记录一次连续运动和对应时间。
