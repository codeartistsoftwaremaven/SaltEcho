# 《沉没之城》0.13 源码版

本次公开源码、配置、资产清单、制作工具与测试。新角色二进制、实机图和录像暂未随源码发布。旧港门增加了连续拱廊、吊货平台和断阶。高处结构用于远景，第一章的路线与剧情维持原样。

## 角色兼容性

| 路径 | 用途 | 骨骼 | 蒙皮顶点 |
| --- | --- | ---: | ---: |
| `Art/Surveyor/Lin.fbx` | 0.12.1 历史文件 | 36 | 22,184 |
| `Saved/Surveyor/Lin.fbx` | 0.13 UE 导入输入 | 40 | 65,454 |

新版增加左右眼球和眼睑驱动。历史 FBX 不能直接驱动这四根骨骼。保留 `Art/Surveyor` 下的旧文件，不要手动复制到 `Saved` 或覆盖历史文件。运行时会检查骨骼和材质数量，不符合时使用备用角色。排查时请检查游戏日志是否包含 `SALT_SURVEYOR on Lin bones=40 materials=6`。

## 从公开数据重建

在 Linux 仓库根目录执行。准备 Python 3、C++14 编译器及 Blender 2.93.18。若 Blender 不在 PATH，用 `export BLENDER=/path/to/blender` 指定其可执行文件。以下步骤不依赖 UE。

```bash
python3 Tests/FieldAssets.py
python3 Tools/SurveyAssets.py --fit
python3 Tools/InspectLin.py
python3 -B Tests/Hem.py --strict
python3 -B Tests/Transfer.py
bash Tools/check.sh
```

1. 首次量体读取[来源清单](../Art/Surveyor/manifest.json)中的 `base.obj` 和 `head.target.gz`。旧文件名中的 head 指完整的成年女性形态数据。脚本按大小与 SHA-256 校验。离线环境可以把这两份原始数据放入 `Art/Surveyor/`，将第二条命令改成 `python3 Tools/SurveyAssets.py --fit --offline`。
2. [裁剪和绑定脚本](../Tools/Tailor.py)使用完整量体参考和[仓库内服装网格](../Art/Field12/README.md)，输出 `Saved/Surveyor/Lin.blend` 和 `Saved/Surveyor/Lin.fbx`。量体参考在 Blender 中隐藏，导出只包含着装角色及骨架。`pattern.json` 记录复用缓存的条件。
3. [模型检查](../Tools/InspectLin.py)核对顶点、骨骼、权重与 UV，并生成腿靴和手套采样。完整回归包含衣摆、踝速、五座岩柱封顶、镜头与航线检查。模型测试验证几何关系，无法直接测量受力或评价表演自然度。

## 在 UE 中验证

按[主说明](../README.md)配置 UE 5.4.4 环境。正式构建还需要按清单获取材质与海岸素材，单独执行 `--fit` 只准备角色。升级已有工程时启用默认美术导入，避免沿用旧缓存。

```bash
bash Tools/ue.sh check
bash Tools/ue.sh build
python3 Tools/SurveyAssets.py --ready
bash Tools/ue.sh smoke
```

进入关卡检查肩线、眼睑、背包与断渠动作。上攀进度 48.2% 至 53.1% 的离线测量中，左踝前移从 46.53 厘米降至 14.31 厘米，脚已越过边缘开始回落。低位调查共测 123 帧，未检出裤边与衣摆相交。
