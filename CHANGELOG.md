# Changelog

## v1.0.0 (2026-12-05)

首个公开版本：

- 注入器 `a6400_call.so`（v51）
  - 只冻结主线程，避免 watchdog；
  - 扫描连续零区作为代码洞；
  - 加载 SMOD v1 `MenuTouchFull.mod`；
  - 开机自动加载（`/log/a6400_auto`）；
  - 同一次开机只注入一次（uptime 标记）；
  - 连续失败 3 次自动停用；
- 一键恢复：`preload_empty`；
- 文档：原理、兼容性、恢复、路线图。
