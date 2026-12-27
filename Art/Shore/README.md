# 深入盐海 · 扫描资产

八项作品来自 [Poly Haven](https://polyhaven.com/license)，按 CC0 1.0 使用。[清单](manifest.json) 逐项记录作者分工、作品页、下载地址、字节数和 SHA-256。仅收录项目选用的文件信息，不包含站点预览图、其他平台的素材或引擎。

| 作品 | 贡献者 | 处理和用途 |
| --- | --- | --- |
| [Rock Face 02](https://polyhaven.com/a/rock_face_02) | Dario Barresi、Rico Cilliers | 岩层按亮度向红褐色偏移，按世界高度叠加旧盐线 |
| [Boulder 01](https://polyhaven.com/a/boulder_01) | Rico Cilliers | 柱基、崩塌面半埋的巨石 |
| [Stone 01](https://polyhaven.com/a/stone_01) | Dario Barresi、Rico Cilliers | 地表碎石群与工坊两侧 72 块碎屑 |
| [Dry Ground 01](https://polyhaven.com/a/dry_ground_01) | Rob Tuytel | 仅干区使用裂纹法线、粗糙度。保留盐白底色与积水反射 |
| [Wicker Basket 01](https://polyhaven.com/a/wicker_basket_01) | Kuutti Siitonen | 取代旧居搁板上两只陶罐，避开调查点 |
| [Wooden Bucket 01](https://polyhaven.com/a/wooden_bucket_01) | James Ray Cock | 残留蓝染的池子旁，干池内的桶。按金属遮罩加入铜绿 |
| [Rough Linen](https://polyhaven.com/a/rough_linen) | colormass、Rico Cilliers | 工坊实物布料的细纤维。投影和渡船信号保留原发光图案 |
| [Hessian 230](https://polyhaven.com/a/hessian_230) | colormass、Rico Cilliers | 测绘员织带的粗织纹，沿用装备配色 |

## 在 UE 5.4.4 中复现

运行 `bash Tools/ue.sh build`。也可先运行 `python3 Tools/FetchShore.py` 下载，再运行 `python3 Tools/FetchShore.py --offline` 逐文件校验。原始缓存含 5 份 FBX 和 21 份 JPEG，岩壁与干裂地表采用 2K 级纹理，其余采用 1K 级。颜色贴图按 sRGB 读取，ARM、粗糙度和 DirectX 法线按线性数据读取。

`Tools/Shore.py` 通过编辑器 Python 命令行导入，生成 5 个静态网格、21 张纹理和 8 份材质。项目通过 `/Game/Harbor` 目录烘焙。资源缓存和生成文件不进入 Git。`python3 Tools/FetchShore.py --ready` 独立检查这 34 个文件是否存在且非空。它不能判断手工改动过的材质图是否仍然有效。

- 静态网格按实际边界修正 FBX 原点。同类碎石按场景分组实例化，切换升降台时同步切换显隐。导入时打开实例化材质用途，避免打包版使用缺省灰材质。
- 新网格不加入导航、角色碰撞、相机阻挡或交互检测。保留原关卡的通行约束。装饰外沿和碰撞边界存在差异。
- `-ShorePass=0` 关闭扫描资产。`-ShorePass=1` 只显示地表岩石。默认值 `2` 同时启用盐壳、地下道具与纤维。`SALT_ECHO_SHORE=0` 只跳过导入，不会移除已有资产。
- CPU 预览继续使用原低开销几何和材质。可测试玩法，画面验收看 [Linux Vulkan 截图](../../Docs/Proof/010/README.md)。
