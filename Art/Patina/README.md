# 北岸资产规范

|来源|具体使用|许可和出处|
|---|---|---|
|Mountainside|12 处崖冠和背坡，采用作者提供的 LOD3|[Poly Haven](https://polyhaven.com/a/mountainside) · CC0|
|Rock Face 01|6 处岸脚和峡口岩棚|[Poly Haven](https://polyhaven.com/a/rock_face_01) · CC0|
|原港扫描实例、干土地表|岩层、碎石、盐壳法线和粗糙度|[Shore](../Shore/README.md)|
|林与石材|MakeHuman 发片、人体、服装，Poly Haven 织物和砂岩，ambientCG 铜材|[Surveyor](../Surveyor/manifest.json)|
|木料与建筑|既有木板、码头、石砌结构|[Quarter](../Quarter/README.md) · [PortKit](../PortKit/) |

新增扫描件按 [Poly Haven CC0](https://polyhaven.com/license) 使用。清单记录原文件 URL 和 SHA-256。只用扫描几何，重新定向、按地层和盐线分配本项目材质，没有引入新的第三方纹理或人物。船徽浅浮雕、断桅劈裂、晶簇、缆桩、服装修饰和盐壳着色由本项目制作。

- 以米建模，游戏 X 向巨门，Y 正向为右岸。Blender 反转 Y。静态湖床 z=0，旧水位 z=8，平台 z=9.55。色带沿世界高度连续，受局部毛细沉积扰动。
- 山体以扫描轮廓接缝，背坡藏入已有山脊。统一赭色矿物基调，阴面偏冷。暗绿只用于青铜渗痕，暖金优先给门盘和承重金属。大面积色调依靠粗糙度和颗粒变化区分。
- 雕刻随承重节点布置。冲刷向下，踩踏磨损集中于踏面中部，木补丁避开石梯磨损。船桅劈裂顺木纹，盐晶在背风侧聚集，拖痕指向搁浅点。
- 角色采用灰绿帆布、氧化铜件、褪色橙防风层。附着装备跟随原骨架，保留关节和拾取基准。
- 验收固定船头、石梯、平台回望、门侧与西望。每次修改崖体都要检查静态三角面与渡船航迹，不能只测步行碰撞。
