# mini-tensor-lab

张量数值组件，缺陷表现为数值不对齐。

```
make run
```

## numeric_align 求和顺序对齐（已修复）

`numeric_align` 曾有两个缺陷：`na_seq` 用 float 顺序累加，极大值会吞掉小项；
`na_pair` 对奇数长度漏掉末位元素（`{1e6,1,2,3,4}` 上两种顺序恰好差 4），
含极大值的采样批相对误差达 4.7%。

修复后新增 double 主入口 `na_sum`（8 车道归约，顺序稳定、10  万元素
单次约 10 µs），`na_seq/na_pair` 改为其 float 视图，两个入口逐位一致。

六条验收（顺序误差 ≤ 1e-10、对高精度累加 ≤ 1e-10、三次换序不变、
极大值批在线内、10 万个数成立、单次 ≤ 60 µs）由独立脚本核对：

```
make verify          # 等价 python3 -I bench/check_six.py
```

证据见 `artifacts/VERIFICATION_REPORT.md` 与 `artifacts/six_clauses.json`，
工具说明见 `bench/README.md`；仓库内回归测试为 `tests/test_numeric_align.c`。
