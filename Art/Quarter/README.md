# 街区表面材质

两套素材来自 Poly Haven，采用 [CC0 许可](https://polyhaven.com/license)。保留原下载的 1K JPEG 颜色、DirectX 法线与粗糙度贴图。无需联网即可重新生成。

| 材质 | 原始资源 | 用途 |
| --- | --- | --- |
| M_Quay | [Rock Wall 05](https://polyhaven.com/a/rock_wall_05) | 旧渠石阶、住宅、登记所外墙 |
| M_Boards | [Weathered Brown Planks](https://polyhaven.com/a/weathered_brown_planks) | 檩条、门框、案台、木船 |

校验原图可在本目录运行 `sha256sum -c SHA256SUMS`。下载路径为 `https://dl.polyhaven.org/file/ph-assets/Textures/jpg/1k/<资源名>/<文件名>`，资源名分别为 `rock_wall_05` 和 `weathered_brown_planks`。

执行 `bash Tools/ue.sh build` 时，[QuarterMaterials.py](../../Tools/QuarterMaterials.py) 通过 UE 编辑器导入并生成材质。生成文件保存在 Content/Harbor/Quarter，打包时包含在游戏资源中。仓库只保留该目录的原始图和生成脚本，避免将生成资产中的机器路径一并发布。
