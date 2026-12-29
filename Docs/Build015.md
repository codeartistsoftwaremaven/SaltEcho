# 第七笔工钱 · 0.15.0 预览

## 第一次走近左岸

以完整港区启动。面对旧港门往左走，从旧石梯上到离湖床 9.55 米的卸货廊。原来的四级补板使用 [M_Boards](../Art/Quarter/README.md) 的旧木纹、法线和粗糙度。石梯外侧墙有沉降与排水痕。断跨上能看到错缝内墙、断开的大梁和下方碎块，完整拱室保留原来的承重跨度。通行表面和护栏独立于装饰。

第一间的上排有七个货印，下排只有六个完整的工钱印，末笔仅留一道浅刻。隔壁台面有六圈碗底留下的痕迹，最后一碗结了盐晶。走到桌边按住 Q 近看，鼠标仍可调整视角。松开 Q 即可回到第三人称。两条观察字幕互相呼应。玩家可以自行猜想工人去了哪里。无需收集或解锁，主线与存档格式未变。

## 重建人物

在配置好 Blender 2.93.18、Python 3、C++14 的 Linux 环境中，从项目根目录运行。完整构建见 [主说明](../README.md)。可用 BLENDER 环境变量指定 Blender 可执行文件。

```bash
python3 -B Tests/FieldAssets.py
python3 -B Tools/SurveyAssets.py --fit
python3 -B Tools/InspectLin.py
python3 -B Tests/Hem.py --strict
python3 -B Tests/Transfer.py
bash Tools/check.sh
```

[MakeHuman 系统资产](https://static.makehumancommunity.org/assets/assetpacks/makehuman_system_assets.html)中的 ponytail01、eyebrow005、eyelashes01 为 CC0。本版使用每组的 OBJ、MHClO 和带透明通道的 PNG，共九个文件。见[清单](../Art/Surveyor/manifest.json)。制作用的下载器校验原压缩包与每个选定成员的 SHA-256。只读取这九个成员，原包缓存在 Saved/Surveyor 下。离线重建时，提前将这九个输入和原有十个量体输入放入 Art/Surveyor，再加上 `--offline`。完整 UE 导入还需要清单中的材质资源。

- [Tailor.py](../Tools/Tailor.py) 将发片的附着点映射到林的头部，调整发尾曲线避开衣领。眉毛与睫毛跟随面部及眼睑，眼球用独立材质。缝线、双列拉链与肩带压痕沿用原服装配色。
- [LinImport.py](../Tools/LinImport.py) 将透明贴图连接到遮罩，并保留角色靠近镜头时的渐隐。皮肤使用表面细节、粗糙度变化和次表面散射。眼球、眉毛、睫毛各自独立。
- 生成的 Lin.blend 与 Lin.fbx 位于 Saved/Surveyor，含 61,203 个加权顶点、118,090 个三角面、40 根骨骼、9 个材质槽。保留历史二进制。旧六材质、40 骨模型可回退显示，但验收时请确认日志中是九个材质。

```bash
bash Tools/ue.sh check
bash Tools/ue.sh build
python3 Tools/SurveyAssets.py --ready
bash Tools/ue.sh smoke
```

## 扩大攀爬覆盖

另需 NumPy 和 SciPy。仅运行 0.14 评审附件会使用旧的右腿公式。0.15 让右膝在卸力后向外转，左右腿独立侧移，后衣片随抬腿收拢。使用新版报告工具同时检查 C++ 骨骼变换和独立的向量计算。

```bash
export OPENBLAS_NUM_THREADS=1
python3 -B Tests/ClimbCloth.py
python3 -B Tests/ClimbCoverage.py 450 500 550 600
python3 -B Tests/ClimbCoverage.py --all
```

要导出逐帧记录，添加 `--csv` 和一个尚不存在的文件路径。原脚本按骨骼权重筛选单腿边，重刷权重后从 846 条变为 533 条。比较不同版本时请使用覆盖测试。它按完整裤装连通面选择静止高度超过 25 厘米的区域，包含跨裆和混合蒙皮，重刷权重前后均为 2,246 条边。两种四边形剖分各采样 1,001 个姿势，表内的数值是有相交的姿势数。

| 项目 | 0.14 | 0.15 |
|---|---:|---:|
| 双腿与裤腰对上衣躯干 | 211 | 0 |
| 双腿与裤腰对活动下摆 | 424 | 0 |
| 55% 处穿过上衣的边数 | 63 | 0 |

低位调查另测 123 帧。两个断渠起点分别测试 1,329 个姿势，石梯、房间与往返路线覆盖 7,179 个胶囊采样点。覆盖测试只测标准上攀时的指定表面，不测所有布料自碰撞。右侧慢放在专用回放实例中同时启用 `-SaltEchoClimbProfile -SaltClimbRight`，正式视角不受影响。

## 私有盲测

沿用自愿开启、手工导出 JSON 的流程。观察者用 [记录表](FirstPlayPilot.csv) 区分玩家自己看见楼梯、读到提示、观察者指路三种情况。开始前不要展示评审页或告知楼梯方向。试玩后可问“你觉得这两间屋子里发生过什么？” 记录玩家的原话，不提示数量。

0.15 只在首次重开或预览之前记录左岸提示、上梯、登顶、刻度间、盐碗间这五项首次出现的相对用时。不会导出行走轨迹。离线运行 `python3 Tools/trial_report.py --first-attempt path/to/records/*.json`，按版本分开统计。字幕出现只表示有机会看见提示，进入房间不能证明玩家理解了刻度。A/B 仍只区分内钟后的引导。自动回放与合成记录不计入真人样本。
