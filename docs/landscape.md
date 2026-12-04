# 现有项目与我们的定位

> 截至 2026-12。GitHub 上能检索到的相关项目如下；结论会随社区变化，发布前建议再核对一次。

## 相关项目

| 项目 | 内容 | 形态 | 许可 |
|---|---|---|---|
| [ivica00/bionz-x-research](https://github.com/ivica00/bionz-x-research) | BIONZ X 洁净室执行环境、固件研究；`MenuTouchFull`（MTF2）等 mod | 研究仓库 + mod；配套 Mod Loader | MIT |
| [ivica00/sony-a6400-research](https://github.com/ivica00/sony-a6400-research) | A6400 专用洁净室执行环境/硬件契约 | 研究仓库 | MIT |
| [PCIEARIA/A6400-Extra-Menu](https://github.com/PCIEARIA/A6400-Extra-Menu) | A6400 自制触控菜单 + LUT 管理 | 研究/工具 | 非商业 |
| [Himpq/Pilot](https://github.com/Himpq/Pilot) | 类 Magisk 的 Sony 相机模块框架，运行时内存补丁 | 框架 | 待查 |
| [waisiwei17/sony-a7c-open-plugin](https://github.com/waisiwei17/sony-a7c-open-plugin) | A7C 插件（纯 RAM） | 研究 | 非商业 |
| [ma1co/Sony-PMCA-RE](https://github.com/ma1co/Sony-PMCA-RE) | 索尼相机 Python 工具链（服务模式/安装器基础） | 工具 | MIT |

## 哪些不是我们首创

- **全菜单触控**本身：ivica00 的 `MenuTouchFull` 已在 A6400 上实现，Extra-Menu 也有触控菜单；
- **运行时注入/内存补丁**：上述项目与 Pilot 都在做；
- 我们使用的 `MenuTouchFull.mod` 就是 ivica00 的 MIT 实现，本仓库只做加载与持久化。

## 我们的差异点（发布时建议这样描述）

1. **开机自动生效，不依赖 SD 卡或电脑**：
   通过相机 flash 上的 `/etc/ld.so.preload` + `/log` 文件，实现每次开机自动注入；
2. **带失败保护**：同一次开机只注入一次；连续 3 次失败自动停用，避免开机循环；
3. **一条命令恢复**：推空 preload 即可回到原厂行为；
4. **正在做一键 EXE 安装器**（见 `docs/roadmap.md`）。

建议的标题/卖点（避免过度声明）：

> A6400 全菜单触控 · 开机自动生效 · 一键安装（基于 ivica00 的 MIT MenuTouchFull）

不建议使用"首个纯固件实现"这类说法：

- 我们没有修改固件镜像，而是利用 flash 上的 preload 在每次开机注入；
- 社区里已有触控实现，声称"首个"容易引发争议；
- 更准确的说法是"**首个把它做成开机自动加载、无需 SD/电脑的持久化方案**"（发布前请再确认没有同类）。
