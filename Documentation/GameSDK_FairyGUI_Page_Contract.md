# GameSDK FairyGUI 页面命名契约

## 1. 目的

`CGameUIPageController` 把 FairyGUI 页面对象连接到 `GameUIContracts.h` 的类型化业务事件。页面不能调用旧 UIAction、Flash 方法名或字符串脚本；行为通过稳定对象名声明。

## 2. 点击命令

可点击对象使用 `cmd_` 前缀，后续下划线转换为命令名中的点：

| 页面对象名 | 发布命令 |
|---|---|
| `cmd_Game_Exit` | `Game.Exit` |
| `cmd_Game_LoadLevel` | `Game.LoadLevel` |
| `cmd_Settings_SetGraphics` | `Settings.SetGraphics` |
| `cmd_Lobby_SearchGames` | `Lobby.SearchGames` |

控制器递归扫描页面，因此按钮可以位于任意组件层级。

## 3. 命令参数

参数对象必须是命令对象的子孙对象。后缀必须对应 `GameUIContracts.h` 中已登记的字段名。

| 前缀 | 数据来源 | 示例 |
|---|---|---|
| `argtext_` | 对象文本 | `argtext_LevelName` |
| `argnumber_` | 对象数值 | `argnumber_ResolutionIndex` |
| `argbool_` | 对象数值是否非零 | `argbool_Fullscreen` |

例如 `cmd_Game_LoadLevel` 下的 `argtext_LevelName` 会发布 `ExecuteCommand`，字段 `Name=Game.LoadLevel`、`LevelName=<对象文本>`。

## 4. 状态回写

绑定名格式为 `bind<mode>_<EventName>_<Field>`。事件名中的下划线转换为点，字段必须是已登记字段。

| 模式 | 写入目标 | 示例 |
|---|---|---|
| `bindtext` | `SetText` | `bindtext_Settings_GraphicsChanged_Width` |
| `bindnumber` | `SetNumericValue` | `bindnumber_Settings_SoundChanged_MusicVolume` |
| `bindbool` | `SetSelected` | `bindbool_Settings_GameChanged_InvertMouse` |
| `bindvisible` | `SetVisible` | `bindvisible_Hud_Changed_Enabled` |
| `bindicon` | `SetIcon` | `bindicon_Hud_Changed_TextureName` |

`FrontEnd` 和 `InGameMenu` 页面初始化时会主动请求 `Settings.GetGraphics`、`Settings.GetSound` 和 `Settings.GetGame`，避免页面依赖事件发生时序。

## 5. 生命周期约束

- 控制器在页面加入根节点后创建。
- 页面关闭时先销毁控制器、退订业务事件和移除点击监听，再从根节点移除并 Dispose 页面。
- Dedicated Server 使用空服务，不创建包、页面或控制器。
- 页面重载必须通过 `ShowScreen` / `HideScreen`，不得保留裸 `IFairyGuiObject*`。

## 6. 页面验收

每个正式页面至少验证：

1. 所有 `cmd_` 对象能发布预期命令。
2. 文本、数值和布尔参数类型正确。
3. 状态事件能回写控件且不会跨页面串值。
4. 关闭、重新打开和关卡切换后无重复监听或失效句柄。
5. 键鼠、手柄、分辨率切换和设备重建后仍可交互。

## 7. GameSDK 运行时最小页面集

“简化界面”只允许减少装饰和动画，不允许删除游戏功能入口。未提供正式 `.fui`
资源时，运行时基础页面必须至少包含：

| 页面 | 必需入口或展示 |
|---|---|
| `FrontEnd` | 单人游戏、多人游戏、继续/载入、选项、玩家档案、用户统计、排行榜、武器定制、手柄布局、制作人员、退出 |
| `SinglePlayer` | 新战役、继续/载入、关卡选择、当前模式与存档说明 |
| `Multiplayer` | 加入游戏、建立主机、在线玩家、档案、排行榜和用户统计 |
| `MultiplayerJoin` | 互联网/局域网搜索、服务器列表展示和开发环境本机直连 |
| `MultiplayerHost` | 地图、规则和联机主机启动入口 |
| `LevelSelect` | 可用示例关卡和返回导航 |
| `Options` | 图形、声音、鼠标与控制器、手柄布局、立体显示/HMD、玩家档案 |
| `GraphicsOptions` | 当前分辨率/显示模式/质量、质量预设、分辨率和全屏切换 |
| `SoundOptions` | 音乐、音效、视频音量控制 |
| `ControlOptions` | 当前灵敏度和反转状态、灵敏度及反转设置 |
| `GamepadLayout` | 完整按键布局、当前反转状态和反转切换 |
| `StereoOptions` | 当前立体输出、关闭/标准 3D/HMD 输出切换 |
| `Profile` | 本地档案摘要、玩家名设置、用户统计与排行榜入口 |
| `UserStats` / `Leaderboard` | 统计项目、在线玩家/分数刷新和排行榜刷新入口 |
| `WeaponCustomization` | 当前启用状态、武器/附件槽说明和功能开关；实际装备依赖关卡内武器上下文 |
| `InGameMenu` | 继续、保存、载入、重开、选项、返回主菜单、退出 |
| `Hud` | 清晰且缩放稳定的准星；生命、弹药等动态数据接入后再由 `HudChanged` 驱动 |

这些按钮必须发布 `GameUIContracts.h` 中的类型化命令，不得只做没有业务行为的
静态展示。正式 FairyGUI 页面可替换运行时基础页面，但功能入口不能少于本表。
