# GameSDK 旧 UI ABI 清零报告

> 本报告由 `Tools/CI/gamesdk_legacy_ui_impact.py` 生成，作为 GameSDK FairyGUI 迁移的
> C++ 旧 UI ABI 零容忍门禁。任何新增命中都会使 `--check` 失败。

## 构建策略

- `OPTION_GAMESDK_MIGRATION=ON` 显式启用迁移目标。
- `CryGameSDK` 必须同时通过本检查器和 Debug/Profile 构建。
- 不提供 Scaleform/Flash 兼容 stub，也不允许旧 ABI 回流。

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

## 文件级影响

| 文件 | 依赖分类（命中数） |
|---|---|

## 禁止回流的 ABI

以下接口已经从 GameSDK 消费者中清零，并由门禁持续禁止回流：
`IFlashPlayer`、`IFlashUI`、`IFlashVariableObject`、`SFlashVarValue`、
`IUIAction`、`IUIElement`、`IUIEventSystem`、`IUIModule`、`SUIArguments`
以及全局 `pFlashUI` 服务。这里不提供兼容 stub。
