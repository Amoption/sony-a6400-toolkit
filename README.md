# A6400 Menu Touch · 索尼 A6400 全菜单触控

![status](https://img.shields.io/badge/status-working-brightgreen)
![firmware](https://img.shields.io/badge/firmware-2.00%20(8.2.6.0)-blue)
![license](https://img.shields.io/badge/license-MIT-green)

在 **Sony ILCE-6400（A6400）** 上开启完整的菜单触控：
进入 MENU 后可以直接点 Tab、点选项、滑动翻页，而不是只能用按键。

> 目前只验证了 **A6400 / Ver 2.00 / 内部构建 8.2.6.0**。
> 其他机型/固件（尤其 8.2.5.7）hook 偏移不同，直接使用可能崩溃。

---

## 特性

- 开机自动生效（不需要每次手动操作）
- 只改运行时内存，**不刷写固件镜像**
- 一次性失败保护：连续 3 次失败会自动停用，避免开机循环
- 一条命令即可关闭/恢复

| 项目 | 说明 |
|---|---|
| 支持机型 | ILCE-6400（A6400） |
| 支持固件 | Ver 2.00，内部构建 **8.2.6.0** |
| 依赖 | Python + [sony-pmca](https://github.com/ma1co/Sony-PMCA-RE)（服务模式 shell） |
| 风险 | 会写入 `/etc/ld.so.preload` 与 `/log/*`（均可用一条命令恢复） |

---

## 原理（简述）

1. 相机主程序 `im.elf` 启动时会读取 `/etc/ld.so.preload`，加载我们的 `a6400_call.so`；
2. 注入器找到 `im.elf`，只冻结主线程（约 100ms），在它的地址空间里：
   - 扫描 `libObj.so` 可执行段中的连续零区作为代码洞；
   - 把开源的 **MenuTouchFull**（SMOD v1）代码与状态写入；
   - 替换两个触摸命中函数的 12 字节序言为跳转；
3. 触摸菜单时，`MenuTouchFull` 接管命中测试，实现 Tab 点击/翻页；
4. `/log/a6400_auto` 作为常驻开关；`/log/a6400_ok` 记录本次开机的 uptime，
   同一次开机只注入一次；连续失败 3 次自动停用。

更细的说明见 [`docs/architecture.md`](docs/architecture.md)。

---

## 安装

> 需要：A6400 一台、USB 线、Linux/macOS/Windows（WSL）环境、已安装 `sony-pmca`。

### 1. 准备

把相机切到 **服务模式（Service Mode）**，用 `sony-pmca` 的 `serviceshell` 连接：

```bash
python pmca-console.py serviceshell
```

### 2. 推送文件

在服务模式 shell（提示符 `>`）里：

```text
push bin/a6400_call.so      /log/a6400_call.so
push bin/MenuTouchFull.mod  /log/mtf2.mod
push bin/a6400_auto         /log/a6400_auto
push bin/preload_call       /etc/ld.so.preload
```

### 3. 重启

正常关机 → 等待 8 秒 → 开机。

开机后打开菜单，触摸 Tab 和选项即可。

### 4. 验证

再次进入服务模式：

```text
pull /tmp/a6400_call_v51.log /tmp/a6400_call.log
pull /log/a6400_ok           /tmp/a6400_ok
```

日志应包含：

```text
up=<非0>
armed=...
eM=0
rc=0
```

`eM=0` 表示 MenuTouchFull 加载成功。

---

## 关闭 / 恢复

在服务模式 shell 里：

```text
push bin/preload_empty /etc/ld.so.preload
```

然后正常重启，相机即恢复原状（`/log` 里的文件可留着，不再被加载）。

如果相机异常无法进入服务模式：
拔电池 → 开机时按住播放键进入服务模式 → 推送 `preload_empty`。

更多见 [`docs/recovery.md`](docs/recovery.md)。

---

## 目录结构

```
bin/    注入器、MenuTouchFull.mod、auto 开关、preload 文件
tools/  注入器源码（MIT）与桩汇编
docs/   原理、恢复、常见问题
media/  演示截图/视频（自行添加）
```

---

## English

Enable full menu touch on the Sony **ILCE-6400 (A6400)**.

- Tested on firmware **2.00 (build 8.2.6.0)** only.
- RAM-only: no firmware image is flashed.
- Auto-loads on boot with a crash-loop guard (3 attempts max).
- Disable with one command: push `preload_empty` to `/etc/ld.so.preload`.

Install (service mode shell via sony-pmca):

```
push bin/a6400_call.so      /log/a6400_call.so
push bin/MenuTouchFull.mod  /log/mtf2.mod
push bin/a6400_auto         /log/a6400_auto
push bin/preload_call       /etc/ld.so.preload
```

Reboot and use the touchscreen in the menu.

---

## Credits

- **MenuTouchFull** by [ivica00 / bionz-x-research](https://github.com/ivica00/bionz-x-research) — MIT.
  See [`THIRD_PARTY.md`](THIRD_PARTY.md).
- Injector, loader and packaging: this project (MIT).

## License

MIT — see [`LICENSE`](LICENSE).
