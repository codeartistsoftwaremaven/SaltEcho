# 风化与行者 · 输入与改造

![原始裤装、单靴、单手套与绑定后的林](../../Docs/Proof/012/tailoring.jpg)

左侧三个展品保留原始表面，不同物件单独缩放。右侧读取提交的 Lin.blend 绑定姿态，用网格上的染色值渲染。这个对照由 Blender 生成。[UE 5.4.4 实机与接触测试在此](../../Docs/Proof/012/README.md)。

| 原始数据 | 本次取用与改造 | 运行时检查位置 |
|---|---|---|
| MargaretToigo 的 [羊毛裤](https://static.makehumancommunity.org/assets/assetpacks/pants01.html) · [OBJ](pants_wool.obj) | 拟合髋膝踝，重新分配蒙皮权重，收进外套，保留工装侧袋 | 角色转台、断渠 |
| 同作者的 [女式短靴](https://static.makehumancommunity.org/assets/assetpacks/shoes01.html) · [OBJ](boots_ankle.obj) | 适配足长、鞋底高和踝骨，按高度分皮革与鞋底 | 侧面、断渠 |
| 同作者的 [短手套](https://static.makehumancommunity.org/assets/assetpacks/gloves01.html) · [OBJ](gloves_hand.obj) | 将斜伸姿态转为垂臂，掌、指双权重，支撑时对齐台面 | 下摆、悬挂 |
| [Quaternius Universal Animation Library Standard](https://quaternius.com/packs/universalanimationlibrary.html) · [GLB](library.glb) | 取待机、行走、慢跑。源 GLB 含 43 段动作，文件来自[标明来源与转换方式的镜像](https://github.com/Seyamalam/blood-league-kickoff/blob/main/docs/ASSET_CREDITS.md) | 起步、转向与跑动 |
| Rico Cilliers 的 [Modular Fort 01](https://polyhaven.com/a/modular_fort_01) · [FBX](fort.fbx) | 仅取厚直墙 01 的 1,196 个顶点、2,340 个三角面，按 PortKit 墙跨嵌入崖顶，复用旧港砂岩与墙体色差 | 旧港门上缘 |
| [ambientCG Metal 058 C](https://ambientcg.com/view?id=Metal058C) · [底色](copper_diff_1k.jpg) · [法线](copper_nor_dx_1k.jpg) · [粗糙度](copper_rough_1k.jpg) | 压板、铜环、氧化流痕使用独立材质，保留原铜质磨损色 | 系缆墩 |
| [Hessian 230](https://polyhaven.com/a/hessian_230) | 复用海岸清单的法线与粗糙度，分离帆布与冲锋衣 | 转台背面 |

[本目录清单](manifest.json)固定 8 个 CC0 文件的下载地址、包内路径、长度和 SHA-256。[Poly Haven 许可](https://polyhaven.com/license) · [ambientCG 许可](https://docs.ambientcg.com/license/)。只使用文件元数据与发布页一致的三件 MakeHuman 衣物。旧有的 [MPFB 头部和衣料](../Surveyor/manifest.json)及[海岸素材](../Shore/manifest.json)仍各自管理。

## 重建

日常构建使用仓库中的 FBX 和已采样数据。下面是服务器上从源资产重新生成的步骤，使用 Blender 2.93.18。每次 Blender 进程相互独立。

```bash
python3 Tests/FieldAssets.py
python3 Tools/FetchShore.py
python3 Tools/SurveyAssets.py
blender -b --factory-startup --python-exit-code 1 -P Tools/Tailor.py
cp Saved/Surveyor/Lin.blend Saved/Surveyor/Lin.fbx Art/Surveyor/
blender -b --factory-startup --python-exit-code 1 -P Tools/FieldGallery.py
blender -b --factory-startup --python-exit-code 1 -P Tools/Retarget.py
blender -b --factory-startup --python-exit-code 1 -P Tools/Quarry.py
bash Tools/check.sh
bash Tools/ue.sh build
bash Tools/package.sh
```

[重定向](../../Tools/Retarget.py)按每周期 48 帧读取源骨架，提取双侧大腿、小腿、上臂、前臂的矢状面角度。运行时按行进距离插值，手臂混合 74%，腿部只在摆动阶段混合，最高 26%。支撑期保留脚底约束。角色 FBX 仍是绑定姿态，不包含独立的 UE AnimSequence。断渠攀爬使用专门的双臂 IK 和重心曲线。角色头面与装备、外套、调查动作保留原型方案，未接入全身扫描、布料模拟或攀爬动捕。
