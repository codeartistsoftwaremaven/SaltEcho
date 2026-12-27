# 0.11.0 预览一 · 测绘员与旧港门

![盐滩上，一名测绘员走到旧水面下方](both-bollard.jpg)

[九秒连续动作视频](motion.mp4) · [巨门上下对照](gate-comparison.jpg) · [美术来源和服务器重建步骤](../../../Art/Surveyor/README.md)

## 同机位检查

UE 5.4.4 Linux Development，Vulkan SM5，Tesla P100 16 GB，驱动 460.106.00。所有列都开启 ShorePass=2，1280 × 720，水平视场 86°。用临时实例固定机位，四列均来自同一打包版本，旧路径单独通过开关回退。基线源码取自 4fd1d00。没有调整曝光、补绘物件或换背景。点开任一缩略图可查看原帧。

| 机位 | 旧角色旧建筑 | 新角色旧建筑 | 旧角色新建筑 | 两者同时启用 |
|---|---|---|---|---|
| A 出生点 | [![old-arrival](old-arrival.jpg)](old-arrival.jpg) | [![lin-arrival](lin-arrival.jpg)](lin-arrival.jpg) | [![walls-arrival](walls-arrival.jpg)](walls-arrival.jpg) | [![both-arrival](both-arrival.jpg)](both-arrival.jpg) |
| B 系缆墩 | [![old-bollard](old-bollard.jpg)](old-bollard.jpg) | [![lin-bollard](lin-bollard.jpg)](lin-bollard.jpg) | [![walls-bollard](walls-bollard.jpg)](walls-bollard.jpg) | [![both-bollard](both-bollard.jpg)](both-bollard.jpg) |
| C 外钟 | [![old-gate](old-gate.jpg)](old-gate.jpg) | [![lin-gate](lin-gate.jpg)](lin-gate.jpg) | [![walls-gate](walls-gate.jpg)](walls-gate.jpg) | [![both-gate](both-gate.jpg)](both-gate.jpg) |
| D 向右看 | [![old-screen](old-screen.jpg)](old-screen.jpg) | [![lin-screen](lin-screen.jpg)](lin-screen.jpg) | [![walls-screen](walls-screen.jpg)](walls-screen.jpg) | [![both-screen](both-screen.jpg)](both-screen.jpg) |

A 的相机坐标为 (−28.6962, 14.7075, 1.8715) 米，偏航 −14.036°、仰角 5°。B 在 (10, −13.84, 1.8715)，仰角 6.8°。C 在 (20.4122, 1.407, 1.8715)，仰角 5°。D 在同一站位右转 23°。[第一座墩与局部墙段的样板](prototype.jpg) 先于整段验收。

## 人物与动作

[正面](face.jpg) · [背面](back.jpg) · [侧面](side.jpg) · [背侧 45°](rear45.jpg) · [手套](hand.jpg) · [测绘镜](lens.jpg)

转台采用 1920 × 1080 诊断相机。连续视频来自普通第三人称串流的 147 张原始画面。按接收时间戳编码为 30 fps H.264，无声，无插帧合成。起步后转向、跑动、停步、举镜、收镜，中途没有切换机位。人物仍是实时曲线和双骨 IK 驱动的原创蒙皮原型。近距离能看出外套和裤腿折线，表情、衣料和手指接触仍有提升空间。收镜前后的掌指位置不能作为真实动捕精度的证明。

| 上攀约 14% | 32% | 40% | 61% | 81% |
|---|---|---|---|---|
| ![14](climb14.jpg) | ![32](climb32.jpg) | ![40](climb40.jpg) | ![61](climb61.jpg) | ![81](climb81.jpg) |

[横移](hang.jpg) · [横移到边界](left.jpg) · [侧视下攀 1](reverse20.jpg) · [侧视下攀 2](reverse30.jpg) · [旧居调查](kneel.jpg) · [盐霜](brush.jpg) · [渡船](boat.jpg) · [沙盘](chart.jpg)

[接触点世界坐标](contacts.csv) 来自 -SaltContacts，单位厘米。掌部以实际姿态变换局部探针，在稳定横移窗口按轨道 X、Z 计算距离。正常视角有 470 个左右手样本，最大误差小于 0.001 cm，横移距离 232 cm。该值仅衡量驱动目标，不代表手套表面误差。上翻中后段离开握持窗口，侧面仍能看见手臂提前伸直的瞬间。另用 2,308 个 FBX 腿部顶点的真实绑定权重测量断渠壁、铜箍和地面，两个起点各 1,329 个姿态没有触发穿插判定。首尾部分侧视镜头会被渠壁遮挡。背包保留位置轨迹，未对所有顶点做动态碰撞检测。

## 性能与复验

[原始分趟汇总](frame.csv) 的 0/1 分别表示同时关闭和同时开启新角色、新港墙。每次启动一次独立实例，预热后从出生点跑到 X=22，基线与新版交替各三趟。记录 GGameThreadTime、GRenderThreadTime 的周期换算及串流端连续收包时间。下表取三趟各统计量的中位数，单位毫秒。

| 指标 | 原路径中位数 | 原路径 P95 | 新路径中位数 | 新路径 P95 |
|---|---:|---:|---:|---:|
| 游戏线程 | 19.72 | 21.97 | 19.32 | 20.94 |
| 渲染线程 | 39.72 | 49.29 | 37.17 | 48.65 |
| 串流收包 | 60.33 | 72.74 | 59.95 | 72.46 |

进程显存每 250 ms 采样一次，峰值从 664 MiB 到 683 MiB。Vulkan 接口本次返回 0，GPU 帧耗时记作 NA，无法判定 GPU P95 是否增加 15%。串流数据只覆盖服务器回环链路。

- 旧构建目录完成编辑器构建、游戏链接和打包。另从 Git 暂存树导出新目录，共用经过校验的编辑器资产和下载缓存，单独编译 26 个任务。没有在完全空白的磁盘上重新联网下载所有历史资源。
- GCC、UE v22 Clang、ASan、UBSan、Python 与 Node 检查通过。样板、全段相机阻挡面均为 67,041 个，426 个实体和原随机状态保持一致。船头视线依旧是 18/117、117/117、0/117。
- [选录日志](checks.txt) 来自打包实例。试玩与正式存档测试使用不同副本。双钟、升降台、水闸、断渠往返、双复原、返航簿、第五泊位和重开通过。正常模式快速 L 恢复六件证据、两处复原及额外记录。没有采集真人试玩数据。
- 测试过分别关闭两条渲染路径，未模拟删除一半资源的损坏包。脚步、呼吸和音效的主观听感仍需真人验收。

私有试玩包大小 230,537,880 字节，SHA-256 为 `bdc0c4b71070e7bdc29a85e7564e5014e0558d395b5feb347a48afda91f38f02`。引擎二进制、任何存档、个人数据和盲测样本均未提交。
