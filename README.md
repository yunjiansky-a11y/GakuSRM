# GakuSRM

**GakuSRM**（Gakumas Scene Resource Manager）是《学园偶像大师》PC 版的场景与音效资源管理插件，运行在 **GakuLoader** 宿主内。

它把三件事放在同一个 WebView2 面板里：

- **场景模型**：按命名规则分类、搜索、隐藏/恢复
- **音效**：317 个游戏 SE 在线试听，中文标注
- **时轴**：把音效拖到轨道上，跟随 [GakuMotion](https://github.com/crested-ezios/GakuMotion) 的播放时间触发

> 内部 DLL、插件 id、日志均使用 `GakuSRM` / `gakusrm`，不再兼容旧 `GakuSMM` 安装。

---

## 功能

### 实体拾取（0.3.4-preview.20，待游戏实测）

[升级、回滚、限制和验证记录](docs/preview20.md)

游戏启动后等待 5 秒。Ctrl + 右键点选，Ctrl + J 切换候选，Ctrl + H 切换选中集合的显隐，Ctrl + 8 恢复拾取隐藏项。Shift + 点选增减选择。游戏窗口中按 Delete 隐藏选中项，Ctrl + 8 恢复全部拾取隐藏项。

F1 打开 GakuSRM，点击顶部“实体拾取”标签页或右下角快捷面板。开启模式后直接右键点选，右键拖动框选，Shift 追加框选。金色为悬停轮廓，青色为选中轮廓。遮挡不确定时请核对轮廓。没有可读网格时可在面板手动选择包围盒候选。可反选、清空、隐藏、显示、仅显示选中和逐项恢复。收起面板保留模式。

按 Renderer 实例 ID 操作 enabled。与场景模型页的 GameObject.SetActive 选择集独立。受保护名称沿用“无视风险”开关。中文名取自已有词典或命名规则，未知项显示原名。

### 重叠拾取与模型选择

- F1 → 实体拾取 → 拾取类型。可选全部、蒙皮或静态网格。过滤会穿透不匹配的前景，影响悬停、点选、框选及反选，不清除已有选择。“选中该类型”会替换选择。蒙皮网格可能包括其他动态物件。静态网格指 MeshRenderer，也可能由脚本移动。
- 单选后按“同一模型”按最近的 mdl_chr_、mdl_prp_ 或 mdl_env_ 节点实例分组。没有命名节点时尝试共用根骨骼。找不到可靠边界时保留单选，改用父节点扩选。“共用网格”按 sharedMesh 实例扩选，可以跨模型。两项只扩选可见的未锁定网格，不受拾取类型限制。核对后再隐藏或仅显示选中。
- “GPU 核对重叠像素”默认关闭。CPU 在鼠标点确认多个网格命中且没有不确定遮挡时，按点击时的视口在独立 D3D11 设备重绘一个像素，优先采用返回的前景 ID。Ctrl + J 仍可切换候选。新操作、失焦、相机或对象失效会取消待处理结果。复制预算为 8 MiB，超过预算、设备不可用、读回失败或等待约 350 毫秒仍未完成时使用 CPU 结果。
- 该选项只核对重叠点选，悬停沿用 CPU。独立通道不包含原始材质、透明裁剪和最终合成，不能保证与游戏像素完全一致。GPU 路径尚未在 Windows 实机验证。

### 摄影与编辑

- Ctrl + Z 撤销显隐，Ctrl + Y 或 Ctrl + Shift + Z 重做。保留最近 32 次成功操作，整批记录。跳过失效、重新生成、受保护或状态不符的对象。不撤销场景模型页的操作。
- Ctrl + 0 临时隐藏或显示描边，保留选择。静音期间仍能点选和隐藏，请核对列表。
- 单选部件后选父节点或向上 2 至 4 级，再按“扩选同组”。仅加入可见且未锁定的渲染器，拒绝扩展到场景根节点。请自行核对角色和舞台实际层级。锁定会移出选择，跳过后续拾取和隐藏，在锁定列表可逐项解锁。锁定不阻止恢复。
- “描边设置”保存选中和悬停色、实体线宽与外部浮层不透明度。设置保存在 WebView2 本地存储，加载面板后生效。实体材质不保证支持透明混合。
- 三个场景预设槽位保存拾取工具隐藏的对象。只保存唯一的节点路径与渲染器类型组合，单槽编码上限 60000 字符。再次进入舞台后点“选中预设”，核对后点“隐藏”。不会自动修改场景。路径重复、改名、换装、节点变化可能导致缺项。不同场景也可能有相同路径。保存会覆盖所选槽位，空结果保留原预设。

### 描边方式

在 F1 → 实体拾取中选择「实体描边」（默认）或「外部浮层」，也可在游戏窗口按 Ctrl + 9 切换。Ctrl + 右键点选实体。实体描边失败时不会自动切到外部浮层，点击「实体描边」可重试。

插件在目标 Transform 下挂载 GakuSRM.WorldContour 子节点，用独立材质和网格沿模型边界与朝向变化的边绘制窄条。相机由游戏驱动，蒙皮姿态依赖 BakeMesh 更新。每次最多绘制 32 个部件，优先显示已选项。透明贴图、接缝、深度遮挡、后处理和姿态采样时序可能造成缺口、多余边线或暂时偏差。选中头发只描头发。

若无轮廓，检查 GakuSRM.log 的 [Pick] world ready、3D source、world geometry 和 world failed。游戏可能裁剪所需着色器或方法。

### Live 和摄影棚

Ctrl + L 或实体拾取面板的视口按钮依次切换自动识别、Live 40:17、原始窗口映射。自动模式按相机投影或渲染纹理的宽高比识别宽银幕。若 1920×1080 的 Live 画面上下各有 132 像素黑边但没有自动识别，切到 Live 40:17。回到全屏摄影棚后恢复自动或原始映射。手动选择持续到再次切换或重启。

支持实例 ID 查询时，蒙皮对象在渲染前重新采样姿态。单选一个蒙皮部件后，按住 Shift 可预览其他对象，直接右键仍可换选。青色轮廓代表所选 Renderer，选到头发时只描头发。

### 实例分割快照

在游戏窗口按 Ctrl + K，或在实体拾取面板点击“导出实例分割”再切回游戏。保持相机和选中项不变，等待完成。导出目录为插件旁的 GakuSRM-Masks 下的时间目录。用浏览器打开升级包内的 ui/instances.html，选择一个时间目录。点击色块或搜索对象，保存单个实体的透明 PNG 遮罩。

独立 D3D11 通道按可读取的几何和深度写入实例编号，失败时使用 CPU。实时点选保持原有逻辑。静态合批、透明材质、未读到的网格和多相机合成可能导致漏选或遮挡误差。请检查 objects.json 中的 backend、skipped 和 pixels。

### 场景模型

- 按资源命名规则自动分组
  - 场景公共部件 / 场景组 / 道具 / 人物 / 光影
- 可选“显示全部对象”，额外显示骨骼、特效、观众等列表外对象
- 搜索、隐藏、恢复、批量操作、整类选择
- 保护节点：场景根、角色、灯光、相机默认禁止隐藏
- 可勾选“无视风险”强制隐藏受保护节点
- 中文优先显示，可切换回英文原名
- 支持命名词典 `GakuSRM_naming.tsv`，为对象补充中文标注

### 音效

- **317 个 `sud_se_*` 音效**，从游戏 ACB/HCA 解码为 MP3
- 中文分类与名称，例如 `冒险·剑 01`、`成就`、`抽卡`
- 分类折叠、搜索、单曲播放、主音量调节
- 音效文件随 Release 一起提供，放在 `GakuSRM.UI/audio/`

音效界面和时轴通过 GakuMotion 的 Web 面板服务读取播放状态，推荐配合使用：

- GakuMotion 项目：[https://github.com/crested-ezios/GakuMotion](https://github.com/crested-ezios/GakuMotion)

### 时轴

- 左侧音效列表，直接拖到右侧轨道
- 音效块支持拖动改时间、删除、试听
- 播放头跟随 [GakuMotion](https://github.com/crested-ezios/GakuMotion) `state.get` 的播放时间，60fps 本地插值
- 时间重叠的音效块自动分层显示
- 支持时间轴缩放、主音量调节

> 不装 GakuMotion 时，场景模型与音效试听仍可使用；时轴联动不可用。

---

## 依赖

| 依赖 | 说明 |
|---|---|
| Windows 10/11 | x64 |
| 学园偶像大师 PC 版 | DMM 客户端 |
| GakuLoader | **v1.1.0 或更新** |
| WebView2 Evergreen Runtime | Windows 10/11 通常已自带 |
| GakuMotion | 可选，时轴联动需要 |

---

## 安装

本分支提供已有安装的增量升级包。退出游戏后运行 install.ps1。详细说明见 [升级与回滚](docs/preview20.md)。

## 构建

需要 MinGW-w64 g++（C++20）：

```powershell
powershell -ExecutionPolicy Bypass -File build.ps1
```

输出：

```
dist\GakuSRM.dll
```

源码依赖：

- `deps/imgui` — Dear ImGui（MIT）
- `include/GakuPlugin.h`、`GakuPluginMetadata.h`、`GakuWebPanel.h` — GakuLoader 插件 ABI

构建后使用 install.ps1 升级，保留已有 UI 和音频。

---

## 目录

```
src/                插件源码
include/            GakuLoader 插件 ABI 头
deps/imgui/         Dear ImGui
docs/               命名格式、安全说明
build.ps1           构建脚本
install.ps1         安装脚本
uninstall.ps1       卸载脚本
release/            Release 打包产物
```

---

## 命名词典

`GakuSRM_naming.tsv` 为场景对象提供中文标注，格式：

```
name<TAB>category<TAB>label
```

示例：

```
mdl_prp_binder-normal-00_binder	道具	文件夹
mdl_env_cmn-parts_furniture-photobooth-04_drum0	场景	家具·拍照棚 #04·鼓0
```

详见 [docs/naming-format.md](docs/naming-format.md)。

---

## 安全与风险

- 隐藏场景根、角色、灯光等父节点可能导致游戏崩溃，默认受保护
- 勾选“无视风险”后强制隐藏仍可能崩溃
- 客户端修改可能违反在线游戏用户协议，建议只在离线/单人场景使用
- 本项目与 Bandai Namco、QualiArts 无关，不包含游戏本体或商业美术/音频资源
- 音效仅用于本地试听与时轴编排，请勿公开传播原始资源

---

## 常见问题

**Q：F1 里看不到 GakuSRM？**  
确认 `GakuSRM.dll` 在 `GakuLoader\plugins\`，且 GakuLoader 为 v1.1.0+。

**Q：音效面板空白？**  
确认 `GakuSRM.UI\audio\manifest.json` 与音频文件存在；检查 WebView2 Runtime。

**Q：时轴不跟随播放？**  
确认已安装并启用 [GakuMotion](https://github.com/crested-ezios/GakuMotion)，且在 Live/动作播放状态。

**Q：隐藏对象后游戏崩溃？**  
恢复原对象，避免隐藏带子节点的父对象；必要时用“无视风险”前的提示确认。

---

## 许可证

MIT，见 [LICENSE](LICENSE)。

## 致谢

- GakuLoader 插件 ABI
- [Dear ImGui](https://github.com/ocornut/imgui)
- [GakuMotion](https://github.com/crested-ezios/GakuMotion) — 播放状态与时轴联动
- 音效解码与标注参考社区工具链
