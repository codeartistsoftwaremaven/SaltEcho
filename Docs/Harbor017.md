# 0.17.0 预览 · 巨门初见

0.16.1 的入口把城市塔顶、计量构件和主闸挤在同一层。这一版的主门降低到约 30 米。凿入左岸的六间尖拱洞沿岸展开，廊上保留吊装和计货空间。水渠放到对岸，转身和登高时才看清。岸线以 8 米白色盐析带连接。9.55 米平台比旧水面高 1.55 米。

## 编辑

使用 Blender 4.3.2 打开私有交付中的 SaltEcho-Harbor-017.blend。原研究 A、B 保留。编辑 C 场景，先另存为自己的副本。帧 1 是步行出生点，2 是窄角试镜，3 沿岸，4 石梯，5 高台，6 鸟瞰，7 船头广角。附加的 UE 相机集合按回放记录布置。Survey 集合默认隐藏，开启可查看 428 个场地碰撞盒（含巨环石座凸出的基脚，另有独立码头碰撞盒）、17 点旧航线和定位标。不要把研究包的占位人物导出。

Blender 坐标为游戏米制 (x, -y, z)。UE 构造网格时转为厘米。船头游戏坐标 (-12.42, 17.70, 2.20) 对应 Blender (-12.42, -17.70, 2.20)，升至 UE (-1242, 1770, 220)。外钟 (27, 0)，内钟 (94, 31)。脚本逐点做坐标往返断言。新物件按所在区域设置字符串属性 region，材质沿用 C 场景带 salt_id 的材质，面属性 Exposure 控制亮度。所有区域共享原点，导出时应用对象世界变换、三角化、转换 Y 轴与绕序。UE 按世界投影生成 UV，保留补板长纹的特殊映射。碰撞位置、机关与动画仍由 C++ 决定。手工移动大块可达几何时也要更新行走盒和对应的路径测试。

## 从现有项目重建

仅重建 C 场景需要 Linux、G++ 和 Blender 4.3.2。从项目根目录执行，输出目录须尚未存在。公开模式使用回放机位和鸟瞰机位，不依赖私有研究包。脚本生成的静态区域可用下文的验证程序复测。

~~~sh
BLENDER=/opt/blender/blender bash Tools/rebuild017.sh --public /tmp/harbor-test
~~~

如需同时保留原始研究 A、B 和原画构图机位，解压已有的 SaltEcho_Harbor_Study.zip，改用下列命令。UE 实机还需 0.16.1 的已烹制资产，或先按 Build016.md 等说明重建材质和角色。

~~~sh
BLENDER=/opt/blender/blender bash Tools/rebuild017.sh /path/to/SaltEcho_Harbor_Study.blend /tmp/harbor-test
~~~

脚本从同一版本的 HarborScene.cpp 导出保留的几何、路径和碰撞基准，创建 A、B 之外的 C 场景，输出 final/SaltEcho_Master017.blend、七个 JPEG 和 final/Harbor017。C 场景包含静态地表。UE 另外实例化扫描石、天空、测绘员、动态水面和船。离线预览采用简化材质。

如已在 Blender 完成手工调整，只执行导出。为防覆盖已有手工版本，使用不存在的目录。

~~~sh
blender -b --disable-autoexec --python-exit-code 1 /path/to/edit.blend -P Tools/Export017.py -- /tmp/harbor-revised
/tmp/harbor-test/verify /tmp/harbor-revised
~~~

将验证通过的输出部署到工程根目录 Harbor017，保存已有目录的备份。编译 SaltEchoGame Linux Development。Tools/package.sh 在 UAT 完成后将数据作为普通文件复制到 Linux/SaltEchoGame/Harbor017，与 Content 同级。也可以将交付包的 Harbor017 原样放到**已重编译**的 Linux/SaltEchoGame 目录。游戏启动时使用 -PortKitPass=1 -ShorePass=2。看日志 SALT_017 loaded=1、SALT_CITY gate=0。无需把原 Blender 工程放入 Content。

每个 .sem 为连续的小端记录。九个 float32 对应三个游戏米制顶点，随后是 int32 材质和 float32 明度。生成时附文件 SHA-256 和区域对象清单。只加载自己验证过的本地输出，不接受远端客户端传入的文件。Strand 湖床、船体和钟，Landing 既有可玩码头，Lock 门组，Berths 左岸洞廊与系船设备，Coast 岩层与引水设施，Kunlun 远山，Brine 浅水。运行时按材质和碰撞合并成四组程序网格。主闸旧静态组件和旧可见面整套替换。未部署、文件缺失或读取结构不合法时整套回退，亦可用 -SaltLegacy 检查原布局。该开关使用当前照明和小修，完整旧版另行保留。未实现按区流式加载。

## 实际验证

- Blender 4.3.2 保留研究场景。低门楣和高双塔使用同一镜头与光向，初版低门楣先在游戏中走查。第二轮退回悬出的扫描岩石，末轮修正镜面、山脊、侧岸岩脚和旧桥挑台。完整重建、重开主文件导出，两次都与游戏使用的七个文件及清单逐字节一致。
- UE 5.4.4 Linux Development Vulkan SM5，Tesla P100。重新编译游戏可执行文件，复用原已烹制内容。没有重跑全量 UAT 和 Windows 打包。实测为独立运行的 offscreen 游戏，未在 UE 编辑器内验收。
- 525,078 个静态三角面，不含 UE 的额外扫描实例。Tests/Harbor017.cpp 读取实际区域并检查损坏记录、2,880 个 WornBlock 封口、4,001 个船位和连续航段对三角面包围盒净距，最小约 0.177 米。吊机承台降低 4 厘米以避开甲板共面。扫描实例不计入航道数值证明。标准测试覆盖高台 7,179 个碰撞采样。GCC、v22、ASan/UBSan、Python 与浏览器逻辑通过。不能由此推断所有自由相机角度都无穿模。
- 在闲置隔离实例运行 Stream/check_art.py，分别设置 LIN_HARBOR=1、LIN_UPPER_QUAY=1、LIN_WALK=1。第一条配合 LIN_FILM=1 记录登船回响，第三条记录往返。另用 -SaltAtlas 和 LIN_ATLAS=1 在 FirstPlay 调试实例拍鸟瞰。地面视角由按键回放到达，鸟瞰仅供空间校核。两次完整走查和计货室 Q 特写分开拍摄。另跑 check_shore.py、check.py 及其地下流程，实测双钟、升降台、旧居和工坊复原、第五泊位及返回。试验隔离正式存档，没有改写玩家的存档。
- 默认主光俯角 20°，方位 -24°。0.16.1 基线为 24° 和 -28°。横向视场步行 86°、船头 78°、鸟瞰 65°。首视钟门间距约 5.6% 画宽，船头约 12.5%，未达到原画的约 18%。保留自由视角。旧版鸟瞰来自当前程序切回旧几何。相机详情见评审包 cameras.csv。
- 30 fps 上限。1080p 两趟游戏平均 29.97、29.99 fps，帧间隔 P95 均为 34 ms。固定机位 720p、1080p 正反序异步回读发布均为 30 fps。720p 两段游戏平均 29.98、29.92 fps，同机 WebSocket 收到 22.50、21.72 fps，接收间隔 P95 约 96 ms。两段无声 MP4 以接收时间重采样到 24 fps，未插入镜头切换。不能据此推断公网或浏览器终端帧率。部分 RHI 计数为零，不据此估算 GPU 时间。

## 来源与限制

两张原画、研究文件以及机位来自用户本轮提供的 SaltEcho_Harbor_Study.zip，仅用于本项目私有制作和评审，未重新授权。闸墙、拱券、山体、浅滩、缆桩和渠桥由本项目制作。未下载新的第三方美术包。沿用 Poly Haven 的 CC0 Rock Face 02、Boulder 01、Stone 01、Dry Ground 01、Weathered Brown Planks、Sandstone Blocks 04、Rock 06、Red Sandstone Wall、Modular Fort 01 与高原天空贴图，以及 ambientCG CC0 Metal 058 C。作者、获取地址与校验值按项目已有 Art/Shore、Art/AncientHarbor、Art/Field12 和 Art/Surveyor 中的 manifest.json 与 Art/Quarter/README.md 追溯。UE 引擎、扫描原件和安装包未随美术工程分发。

远处街区和水渠仍是环境布景。尖峰轮廓、部分石材重复、岩缝冷光与侧逆光亮度仍需精调。未进行真人盲测或其他显卡的帧率测试。
