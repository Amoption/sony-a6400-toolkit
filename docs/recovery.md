# 恢复 / 故障处理

## 正常关闭

服务模式 shell：

```text
push bin/preload_empty /etc/ld.so.preload
```

正常重启即可。`/log` 里的文件不会被加载，可以留着。

## 相机异常（无法进入服务模式）

1. 拔电池，等待 10 秒；
2. 按住 **播放键** 再开机（进入服务模式）；
3. `push bin/preload_empty /etc/ld.so.preload`；
4. 正常重启。

## 开机循环（连续重启）

注入器自带保护：

- 每次失败 `attempts + 1`；
- 达到 3 次后不再自动注入。

如果仍然循环：

1. 拔电池；
2. 开机时按住播放键进服务模式；
3. 推空 preload；
4. 可选：`push bin/a6400_auto /log/a6400_auto` 之前先确认问题，否则删不掉 auto 文件时用空 preload 即可。

## 触控不生效但相机正常

- 看 `/tmp/a6400_call_v51.log` 是否有 `eM=0`；
- 看 `/log/a6400_ok` 是否是本次开机的 uptime；
- 若 `attempts >= 3`，说明之前失败过，需要先归零（`push` 一个内容为 `0` 的文件到 `/log/a6400_attempts`）。

## 不适用的情况

- 非 A6400 机型；
- FW 2.00 但内部构建是 8.2.5.7（hook 偏移不同）；
- 任何 8.2.x 以外的版本。
