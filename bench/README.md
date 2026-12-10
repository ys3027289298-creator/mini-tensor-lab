# numeric_align 六条验收核对工具

本目录是 `src/numeric_align.c` 求和顺序修复的独立验收工具，由
`make verify`（或 `python3 -I bench/check_six.py`）一键运行。

## 文件

| 文件 | 作用 |
|---|---|
| `check_six.py` | 主核对脚本：生成确定性批次、构建原生库、运行六条判定、写 `artifacts/six_clauses.json` 与控制台报告 |
| `time_probe.c` | 计时探针：读取 `artifacts/data/*.f32` 原始 float32 文件，对 `na_sum` 做 2001 次单次 `clock_gettime` 采样，输出 min/中位/p99（ns） |
| `exact_ref.c/.h` | 独立的整数精确求和参考（float32→整数系数→多车道/512 位整数累加→一次舍入 double），与 Python `math.fsum` 逐位交叉验证 |
| `legacy_sum.c/.h` | 修复前 `src/numeric_align.c` 两个函数的逐字副本（仅改名 `legacy_*`），用于复现“差四”和 4.7% 故障指纹 |
| `build/` | 脚本构建产物（`libna_verify.so`、`time_probe`），已被 `.gitignore` 的 `build/` 规则忽略 |

## 验收线

题面“相对误差不超过一亿分之一个百分点”换算为相对误差阈值：

```
1 个百分点 = 1e-2；1e-8 个百分点 = 1e-8 × 1e-2 = 1e-10
```

六条判定（脚本中 `C1..C6`）：

1. 两种顺序（原始 / 逆序 / 两个固定洗牌，共四种顺序）结果相对误差 ≤ 1e-10；
2. 各顺序结果与高精度累加（`math.fsum`，并与 C 整数精确参考逐位比对）相对误差 ≤ 1e-10；
3. 三种换序后 `na_sum` 逐位不变，且 `na_seq == na_pair`（对账常规批次）；
4. 含极大值的批次（4.7% 指纹批、64 元素极大批、32 元素 3.4e38 极宽跨度批）同样在线内；
5. 100,000 个数时第 1、2 条仍成立；
6. 单次 `na_sum` 调用中位与最小耗时均 ≤ 60 µs。

## 输出

- `artifacts/six_clauses.json`：全部度量、逐顺序结果、诊断采样、计时分布、环境信息；
- `artifacts/check_six.log`：最近一次 `make verify` 的控制台输出；
- `artifacts/data/*.f32`：所有核对批次的原始 float32 数据（计时探针直接读取）。

计时可手动复现（脚本已构建探针）：

```sh
./bench/build/time_probe stress artifacts/data/stress_100k.f32
```

高负载机器上可用 `taskset -c <核号> make verify` 固定核以降低计时噪声；
正确性结论不受调度影响。
