# 命名词典格式

GakuSRM 从 DLL 同目录读取 `GakuSRM_naming.tsv`，为对象补充中文标注。仓库附带从已核对的 Live 舞台、演出时间线和舞台设备层级中选取的对象名。

## 文件位置

```
<游戏目录>\GakuLoader\plugins\GakuSRM_naming.tsv
```

## 格式

UTF-8 编码，Tab 分隔，首行为表头。

```
name	category	label
EquipmentReceiver	演出/设备	舞台设备接收器
Crowd	观众	实例化观众组
```

| 列 | 说明 |
|---|---|
| `name` | GameObject 名。优先完全匹配，其次匹配去掉 ` Variant…` 或 `(Clone)` 后缀的名字。 |
| `category` | 列表外对象的分组提示。组件分类优先。 |
| `label` | 列表里显示的中文标注。 |

词典内容为对象名和标签。组件及场景层级决定保护状态。
