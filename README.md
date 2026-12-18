# GakuSRM

**GakuSRM**（Gakumas Scene Resource Manager）是《学园偶像大师》PC 版的场景与音效资源管理插件，运行在 **GakuLoader** 宿主内。

它把三件事放在同一个 WebView2 面板里：

- **场景模型**：按命名规则分类、搜索、隐藏/恢复
- **音效**：317 个游戏 SE 在线试听，中文标注
- **时轴**：把音效拖到轨道上，跟随 [GakuMotion](https://github.com/crested-ezios/GakuMotion) 的播放时间触发

> 内部 DLL、插件 id、日志均使用 `GakuSRM` / `gakusrm`，不再兼容旧 `GakuSMM` 安装。

---

## 功能

### 游戏内实体点选（0.3.4-preview.1）

游戏启动 5 秒后，在游戏主窗口中按住 Ctrl 操作。点选不需要先打开 F1。

| 按键 | 操作 |
|---|---|
| Ctrl + 鼠标右键 | 点选光标下最近的模型，空白处清除当前目标 |
| Ctrl + J | 循环切换本次射线命中的重叠模型 |
| Ctrl + H | 只隐藏当前目标，再按一次恢复 |
| Ctrl + U | 恢复本次由点选功能隐藏的模型 |

模型备注标出当前候选序号和命中方式。详细结果见桌面面板或 GakuSRM.log 的 [Pick] 行。原右键扫选仍可使用。点选和切换候选会加入桌面面板多选集，批量操作前请核对列表。相机移动后请重新点选。

按主相机射线匹配渲染器最近的 `mdl_` 祖先（含自身），按实例 ID 区分同名模型。隐藏使用 SetActive，也会停用该节点的子对象与脚本。受保护节点遵守原有“无视风险”设置。仅在点选时读取网格，大型场景可能短暂停顿。

可读静态 MeshFilter 采用双面三角形检测。蒙皮、不可读网格等使用世界包围盒近似，可能遮挡更远的候选。透明贴图、着色器位移、多相机合成及非标准视口可能产生误选。没有独立模型节点的合并网格无法拆开隐藏。

#### 游戏内验收

1. 找到两个同名道具，分别点选并核对日志 ID。隐藏其中一个，确认另一个保持可见。
2. 重叠处按 Ctrl + J 切换，核对备注序号，再按 Ctrl + H 两次确认恢复。
3. 隐藏多个模型后按 Ctrl + U，检查场景原本禁用的节点仍保持禁用。
4. 在默认保护下尝试隐藏角色，确认跳过。换场后尝试切换旧目标，确认失效提示。
5. 在窗口和全屏下分别测试边缘位置，切到其他程序确认快捷键不生效。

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

### 使用 Release 包

1. 完全退出游戏
2. 解压 Release 压缩包
3. 把以下内容放入：

```
<游戏目录>\GakuLoader\plugins\
├─ GakuSRM.dll
├─ GakuSRM_naming.tsv
└─ GakuSRM.UI\
```

4. 启动游戏，按 **F1**，在左侧选择 **GakuSRM**

或运行包内脚本：

```powershell
powershell -ExecutionPolicy Bypass -File install.ps1 -GameRoot "D:\gakumas"
```

### 卸载

```powershell
powershell -ExecutionPolicy Bypass -File uninstall.ps1 -GameRoot "D:\gakumas"
```

删除以下内容即可：

```
GakuLoader\plugins\GakuSRM.dll
GakuLoader\plugins\GakuSRM_naming.tsv
GakuLoader\plugins\GakuSRM.UI\
GakuLoader\plugins\GakuSRM.log
```

---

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

构建完成后，把 `GakuSRM.UI\` 与 DLL 一起放入插件目录。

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
