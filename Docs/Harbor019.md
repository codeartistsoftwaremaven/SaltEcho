# 0.19.0 预览 · 岁月的痕迹

## 在残船上试镜

从盐滩走向右侧残船，按 E 登船。正常船头视场为 78°。按住 F 架起观景镜，移动鼠标可以微调，松开回到原视角。Q 手动测绘不变，陆地行走仍为 86°。这一轮没有扩展地图边界或改动剧情存档。

在同一旧场景上先用真实 UE 角色比较 6.70°、3.232°、1.192° 三个仰角。第一种把人物压到画面下缘，第三种裁掉大半雪峰。新场景改用 62° 水平视场、−18.96° 方位、3.30° 仰角，取景点为 (−15.144, 19.9892, 4.2315) 米。最终实机图缩到 960 × 540 后，用钟的绿色和门盘金色像素中位数定位。两者距画顶分别为 62.41% 与 43.70%，水平间隔为画宽的 17.08%。这是图像估计，受曝光和遮挡影响。

## 重建与编辑

项目采用 Linux、UE 5.4.4、Blender 4.3.2。林的服装和骨架沿用独立 Blender 2.93.18 工具链。两个版本用不同进程运行。

```bash
# 在仓库根目录运行，目标必须是新目录
BLENDER=/path/to/blender-4.3.2/blender bash Tools/rebuild019.sh --public /tmp/salt019
# 如有 D 母版，改用这条命令，保留文件中的 A、B、C、D 和试镜
BLENDER=/path/to/blender-4.3.2/blender bash Tools/rebuild019.sh /path/to/SaltEcho_Master018.blend /tmp/with-D
# 手工精修过 E 场景后直接导出。不要再运行建模脚本覆盖手工修改
/path/to/blender-4.3.2/blender -b --factory-startup --disable-autoexec --python-exit-code 1 \
  /tmp/salt019/patina/SaltEcho_Master019.blend -P Tools/Export019.py -- /tmp/reexport019
```

新场景名称以 E | 开头。模型按 Strand、Landing、Lock、Berths、Coast、Kunlun、Brine 分组，保留 region 属性、材质 salt_id 与可选面属性 Exposure。摄影测量网格已嵌入 E 场景，单独导出无需联网。两份原始 FBX 走 [下载器](../Tools/FetchPatina.py) 和 [素材清单](../Art/Patina/manifest.json)，支持 --offline 校验。公开重建从 0.18 脚本生成的底稿开始，不含私有试镜附件。Blender 预览包含简化材质，角色、动态湖面和其余扫描实例由游戏生成。

将 patina/Harbor019 整个目录复制到 .uproject 旁，保留 manifest.json 和七份 .sem。替换旧目录前先备份。关卡选择完整版本的优先顺序为 019、018、017，识别以 Strand.sem 为准。选中的版本缺任意分区就回到基础网格，不跨代混用。打包脚本将整组文件置于 Linux/SaltEchoGame/ 下，与 Content 同级。在已打包的旧客户端只替换 .sem 无法获得当前镜头、角色和材质。

### 从旧工程升级

关掉编辑器，备份工程及存档。把已生成的 Content/Harbor/Shore/M_Evaporite.uasset 移到工程外的备份目录再导入，旧版同名材质会被导入器保留。检查本地定制过的 Surveyor 和 PortKit 材质，重新导入将更新这些图和 Lin 骨骼网格。建议使用干净的生成目录。0.16 之前的岩壁材质升级见 [0.16 记录](Build016.md)。

```bash
export BLENDER=/path/to/blender-2.93.18/blender
export UE_ROOT=/path/to/UE_5.4.4
bash Tools/ue.sh build
python3 Tools/SurveyAssets.py --ready
python3 Tools/FetchShore.py --ready
bash Tools/package.sh
```

先检查运行日志 SALT_019 patina=1 以及 SALT_017 loaded=1。旧日志键继续报告实际分区数。水膜使用 M_Film019 和屏幕空间反射，缺图时使用 M_Site。视野外的物体不能保证出现在反射中。角色保留 40 骨骼与九个材质槽，63,981 个加权顶点、123,538 个三角面。背部加装卷图布、皮边、铜扣和回绕背带，护腕随前臂。保留原动作与现有发片，未增加动作捕捉或实时布料模拟。

## 实测与复现

本次从提供的 D 工程制作 E，先复核 D 导出与提供的文件一致。重开 E 后重新导出，七区和清单逐字节一致，合计 1,002,186 个三角面。对照镜头、UE5 录制和模型母版留在私有评审包。没有从空白环境重跑所有旧版资源下载。

- 第一轮出现岩面侵入旧航道，最差余量 −1.09 米。将该段扫描岩壁退到岸后并收窄，第二轮调整逆光能见度和主峰留白，最后移除门顶四个重复的扫描实例。新旧场景都保留旧航道和步行碰撞。
- 运行 Tests/Harbor017.cpp，2,880 个顶盖、428 个实体、4,001 个船位，离散碰撞和连续三角边界余量均为 0.177 米。左岸行走测试覆盖 7,179 个胶囊位置。低位调查衣物相交 0/123，手套 56,248 个姿势、腿靴两组各 1,329 个姿势未命中。几何探针不代表所有动作都经过肉眼检查。
- python3 Tests/West019.py Harbor019 Harbor018 在 (−29, 12) 沿 (−1, −0.4) 左右各 43° 逐度测试静态导出几何。高度 2.60 米时 D 和 E 的 87 射线中位数均为 120.881 米，中央 132.246 米，46 条超过 100 米，32 条超过 200 米。1.65 米时两版中位数均为 94.914 米。这不是可行走距离。
- python3 Tests/Horizon019.py Harbor019 /path/to/focus.jpg 检查七区哈希、雪线及实机位置，需要 ffmpeg。Stream/check_art.py 的 LIN_HARBOR 回放还检查 F 角度、微调、释放及 Q。回放会重置进度，仅对独立空闲测试实例使用。
- 主机 GCC、引擎 Clang、ASan/UBSan、串流输入及回退测试通过。Linux Vulkan 的独立测试实例完成登船、两间计货室、铜环底座、双钟、升降台、地下街区、两处复原和第五泊位。自动回放没有真人盲测数据。

|P100，30 FPS 上限|游戏平均 FPS|游戏帧间隔 P95|接收平均 FPS|
|---|---:|---:|---:|
|1080p 船头|29.99|34 ms|未连续录制|
|1080p 卸货廊|29.98|34 ms|未连续录制|
|720p 登船录制|29.98|34 ms|21.97|
|720p 左岸录制|29.96|34 ms|25.39|

按 SALT_MS 时间戳去除开头 20 条和末尾 5 条计算游戏间隔。RHI_GPU 采样为零，无法据此给出 GPU 耗时。录制端按实际接收时间编码为 24 FPS 静音视频，包含重复帧或丢帧，网络条件会影响体验。

UE 导入和 467 个包的 Cook 完成。标准 UAT Stage 在复制 Vulkan 校验库时空间不足，私有预览使用同版 Linux 引擎运行文件、最新客户端和新烘焙内容组装并实测，未验收独立分发包。一次 720p 首帧在 VulkanCommandBuffer.cpp 的等待断言失败，随后同配置重试通过，未查明根因。部分远岸仍有切面感，湿地反射边缘和石阶近看的雕刻对比度仍可改进。
