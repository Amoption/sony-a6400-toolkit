# 原理与限制

## 1. 启动链

- 相机主程序 `im.elf` 启动时读取 `/etc/ld.so.preload`（flash，`nflasha10`）；
- 我们的 `a6400_call.so` 作为 preload 库被 `orb-server` 加载；
- 注入器只对 `orb-server` / `WS_SubProcess.e` 生效。

## 2. 注入流程

1. 通过 `/proc` 找到 `im.elf` 的 PID；
2. `PTRACE_ATTACH` 只冻结主线程（180+ 线程全冻结曾耗时 13.7s，会触发 watchdog）；
3. 读取 `im.elf` 的 maps：`libObj.so`、`libdl`；
4. 在 `libObj` 可执行段扫描 **连续 256 字节的零区** 作为代码洞；
5. 解析 `/log/mtf2.mod`（SMOD v1）：
   - `code_addr` = `0x0700D708`，2160 字节；
   - `state_addr` = `0x07143920`，632 字节；
   - 两个 hook：`libObj+0x5F1D48`、`libObj+0x5F1E54`；
6. 用 `PTRACE_POKETEXT` 写入代码/状态/hook 补丁；
7. 解冻、恢复寄存器。

> **关键教训**：代码洞不能只检查第一个字是 0。
> 曾因覆盖洞后方的活代码，导致一进服务模式就重启。

## 3. 自动加载与防循环

- `/log/a6400_auto` 存在 → 开机自动注入；
- 每次成功把当前 uptime 写入 `/log/a6400_ok`；
- 同一次开机内多次启动 `orb-server`：uptime 变大 → 跳过；
- 重启后 uptime 变小 → 注入；
- 失败则 `/log/a6400_attempts` +1，达到 3 次停止尝试。

## 4. 兼容性

只验证 **A6400 / FW 2.00 / 构建 8.2.6.0**：

| 特征 | 值 |
|---|---|
| `libObj.so` 基址 | `0x05d18000` |
| touch hooks | `+0x5F1D48` / `+0x5F1E54` |
| `viewUnified2.so` | `0x155e6000` |

8.2.5.7 构建的 hook 偏移是 `+0x5F1DC0` / `+0x5F1ECC`，直接使用会崩溃。

## 5. 已知限制

- 注入瞬间冻结主线程约 0.1s；
- 依赖 flash 上的 `/etc/ld.so.preload`，属于"持久化"改动，可用一条命令恢复；
- 不修改任何固件镜像/分区，因此恢复只需要把 preload 换回空文件。
