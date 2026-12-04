# 路线图：一键安装器（方案 A）

状态：设计已定，待实现（2026-12 之后）。

## 目标

Windows 用户双击一个 EXE，按提示点两下，即可完成：

1. 检测相机与固件；
2. 备份现有 preload；
3. 安装 Menu Touch；
4. 重启后验证；
5. 一键卸载/恢复。

## 技术选型

- Python 3.11 + tkinter（可选 PySide6）
- 复用 [sony-pmca](https://github.com/ma1co/Sony-PMCA-RE) 的 USB 会话与 serviceshell 逻辑
- `pyinstaller --onefile` 打包为单个 EXE（约 30–50 MB）

## 已知门槛

- Windows 需要一次 **libusb/WinUSB 驱动绑定**（Zadig 等）；
- EXE 未签名，首次运行有 SmartScreen 提示；
- 工具会在检测到未绑定驱动时给出图文引导，之后所有操作一键完成。

## 界面

```text
┌─────────────────────────────────────┐
│  A6400 Menu Touch 一键安装           │
│                                     │
│  状态：未检测到相机                  │
│                                     │
│  [1] 检测相机 / 进入服务模式         │
│  [2] 一键安装                        │
│  [3] 验证（读日志）                  │
│  [4] 一键卸载 / 恢复                 │
│                                     │
│  日志：............................. │
└─────────────────────────────────────┘
```

## 安全设计

- 只允许 `ILCE-6400` + `Ver 2.00`；检测到 8.2.5.7 等其他构建时警告并停止；
- 安装前把 `/etc/ld.so.preload` 备份到本地；
- 每个文件推送后回读 SHA-256 校验；
- 失败提供"一键恢复"；
- 支持"模拟模式"用于演示/录屏。

## 里程碑

| 阶段 | 内容 | 预计 |
|---|---|---|
| M1 | Python GUI + PMCA 调用 + 安装/恢复 | 1–2 天 |
| M2 | 驱动检测与引导、哈希校验、日志导出 | +1 天 |
| M3 | PyInstaller 打包、图标、签名说明 | +1 天 |
| M4 | macOS 版本（可选） | +1 天 |

## Fn ?????????

- A6400 ?? MTF2 **???** Fn ???
- ivica00 ? ZV-E10 ??????????2?6 ???ProductAction???????
- ?????? A6400 `viewUnified2.so` ??? `ViewFnMenu` ??
  - `ViewFnMenuToInstance` ?????????????
  - ??? RTTI/vtable ?? `setCursorFocus / ProductAction / updateTileVisual` ??
- ???? ZV-E10 ????? MTF2 ???????????
