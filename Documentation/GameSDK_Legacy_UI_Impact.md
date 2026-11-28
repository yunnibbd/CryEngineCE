# GameSDK 旧 UI ABI 清零报告

> 使用 `Tools/CI/gamesdk_legacy_ui_impact.py` 检查 GameSDK C++ 中的旧 UI 引用。
> 任一命中都会使 `--check` 失败。

## 构建策略

- 使用 `PROJECT_CRYENGINE_GAMESDK=ON` 构建 GameSDK。
- 桌面 Launcher 的 GameSDK UI 加载原生 CryGameUI 插件。
- 在检查旧 UI 引用的同时验证桌面 Release 构建和专用服务器构建。

## 扫描摘要

- 扫描根目录：`Code/GameSDK`
- 直接依赖文件：**0**
- 旧 ABI/实现标识命中：**0**

| 分类 | 命中数 |
|---|---:|
| Flash player/variable ABI | 0 |
| Dynamic Flash value ABI | 0 |
| Legacy UI action/event ABI | 0 |
| Global Flash UI service | 0 |
| Scaleform/FlashUI implementation token | 0 |
| CryUI/FairyGUI runtime | 0 |

## 文件级影响

| 文件 | 依赖分类（命中数） |
|---|---|

## 禁止回流的 ABI

以下接口已经从 GameSDK 消费者中清零，并由门禁持续禁止回流：
`IFlashPlayer`、`IFlashUI`、`IFlashVariableObject`、`SFlashVarValue`、
`IUIAction`、`IUIElement`、`IUIEventSystem`、`IUIModule`、`SUIArguments`
以及全局 `pFlashUI` 服务。这里不提供兼容 stub。
