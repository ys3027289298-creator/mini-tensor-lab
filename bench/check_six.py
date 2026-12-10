#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
numeric_align 六条验收的独立核对脚本。

用法:
    python3 -I bench/check_six.py            # 构建 + 核对 + 写 artifacts/six_clauses.json
    taskset -c 7 python3 -I bench/check_six.py   # 计时时固定到一个核（可选）

验收线（题面）:
    “两种顺序的结果相对误差不超过一亿分之一个百分点”
    1 个百分点 = 1e-2，一亿分之一个百分点 = 1e-8 * 1e-2 = 1e-10（相对误差）。

六条:
    C1 两种顺序结果相对误差 <= 1e-10
    C2 两种顺序结果与高精度累加(math.fsum / C 整数精确参考)相对误差 <= 1e-10
    C3 三种换序后结果逐位不变（对账常规批次，含极大值批次）
    C4 含极大值的批次也在这条线内
    C5 10 万元素时 C1/C2 仍成立
    C6 单次求和耗时 <= 60 us（C 探针逐次 clock_gettime，2001 样本）
"""
import ctypes
import json
import math
import os
import platform
import re
import struct
import subprocess
import sys
from datetime import datetime, timezone
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BENCH = ROOT / "bench"
BUILD = BENCH / "build"
DATA = ROOT / "artifacts" / "data"
ART = ROOT / "artifacts"
LIB = BUILD / "libna_verify.so"
PROBE = BUILD / "time_probe"
JSON_OUT = ART / "six_clauses.json"

LINE = 1e-10          # 一亿分之一个百分点
BUDGET_NS = 60_000    # 60 微秒
SEEDS = [101, 202, 303]  # 三种换序的 Fisher-Yates 种子（另含逆序）

results = {"clauses": {}, "cases": [], "diagnosis": {}, "timing": [], "environment": {}}
failures = []


def f32(x):
    """把 Python 数值 round 成 float32 再 widening 回 Python float（精确表示该 f32）。"""
    return struct.unpack("<f", struct.pack("<f", float(x)))[0]


def bits(d):
    return struct.pack("<d", d).hex()


# ---------- 确定性数据生成 ----------
MASK64 = (1 << 64) - 1


class XorShift64:
    def __init__(self, seed):
        self.s = seed & MASK64 or 1

    def u64(self):
        s = self.s
        s ^= (s << 13) & MASK64
        s ^= s >> 7
        s ^= (s << 17) & MASK64
        self.s = s & MASK64
        return self.s

    def uniform(self):
        return self.u64() / (1 << 64)


def lcg_perm(vals, seed):
    """确定性 Fisher-Yates 排列（MMIX LCG）。"""
    a = list(vals)
    st = seed & MASK64 or 1
    for i in range(len(a) - 1, 0, -1):
        st = (st * 6364136223846793005 + 1442695040888963407) & MASK64
        j = (st >> 33) % (i + 1)
        a[i], a[j] = a[j], a[i]
    return a


def build_catalog():
    cat = {}

    cat["story_fixture"] = [f32(1e8), 1.0, 2.0, 3.0, 4.0]
    cat["diff4"] = [f32(1e6), 1.0, 2.0, 3.0, 4.0]
    cat["outlier_4_7pct"] = [f32(v) for v in
                             (16.858, 32.601, 9250.8, 20.782, 38.451, 46.774, 463.9)]
    cat["small_decimals_20"] = [f32(0.05 * (i + 1)) for i in range(20)]

    rng = XorShift64(20261211)
    ext = [f32(0.01 + rng.uniform() * 9.98) for _ in range(63)]
    ext.append(f32(1.2345678e8))
    cat["extreme_batch_64"] = ext

    # 极宽指数跨度批次：含接近 float32 上限的极大值与 1e-6 小值（走精确参考的 512 位兜底）
    cat["wide_range_32"] = [f32(1e-6), f32(1e-3), f32(0.5), f32(7.25),
                            f32(123.456), f32(9999.0)] + \
                           [f32(0.01 + XorShift64(i + 7).uniform() * 9.9) for i in range(25)] + \
                           [f32(3.4028235e38)]

    # 10 万元素压力批次（分布覆盖小数/普通数/带符号数，并注入两个极大值）
    rng = XorShift64(0x9E3779B97F4A7C15)
    big = []
    for _ in range(100_000):
        r = rng.uniform()
        if r < 0.5:
            big.append(f32(0.01 + rng.uniform() * 9.99))
        elif r < 0.9:
            big.append(f32(1.0 + rng.uniform() * 999.0))
        else:
            big.append(f32((rng.uniform() - 0.5) * 2000.0))
    big[12345] = f32(9.8765432e7)
    big[50000] = f32(1.2345678e8)
    cat["stress_100k"] = big
    return cat


def write_data_files(cat):
    DATA.mkdir(parents=True, exist_ok=True)
    for label, vals in cat.items():
        with open(DATA / f"{label}.f32", "wb") as f:
            f.write(struct.pack("<%df" % len(vals), *vals))


# ---------- 构建 C 侧 ----------
def build_native():
    BUILD.mkdir(parents=True, exist_ok=True)
    common = ["-std=gnu11", "-O2", "-Wall", "-Wextra", "-I", str(ROOT / "include"),
              "-I", str(BENCH)]
    subprocess.check_call(["gcc"] + common + ["-fPIC", "-shared",
                                              str(ROOT / "src" / "numeric_align.c"),
                                              str(BENCH / "legacy_sum.c"),
                                              str(BENCH / "exact_ref.c"),
                                              "-o", str(LIB), "-lm"])
    subprocess.check_call(["gcc", "-std=c11", "-D_POSIX_C_SOURCE=200809L", "-O2",
                           "-Wall", "-Wextra", "-I", str(ROOT / "include"),
                           str(BENCH / "time_probe.c"),
                           str(ROOT / "src" / "numeric_align.c"),
                           "-o", str(PROBE), "-lm"])


class Lib:
    def __init__(self):
        self.lib = ctypes.CDLL(str(LIB))
        fp = ctypes.POINTER(ctypes.c_float)
        for name in ("na_sum", "na_sum_exact_ref"):
            fn = getattr(self.lib, name)
            fn.argtypes = [fp, ctypes.c_size_t]
            fn.restype = ctypes.c_double
        for name in ("na_seq", "na_pair", "legacy_seq", "legacy_pair"):
            fn = getattr(self.lib, name)
            fn.argtypes = [fp, ctypes.c_size_t]
            fn.restype = ctypes.c_float

    def _arr(self, vals):
        arr = (ctypes.c_float * len(vals))()
        for i, v in enumerate(vals):
            arr[i] = v
        return arr

    def dsum(self, name, vals):
        arr = self._arr(vals)
        return getattr(self.lib, name)(arr, len(vals))

    def fsum(self, name, vals):
        arr = self._arr(vals)
        return getattr(self.lib, name)(arr, len(vals))


def relerr(a, ref):
    return abs(a - ref) / max(abs(ref), 1e-300)


# ---------- 故障复现采样（旧实现） ----------
def diagnosis(lib, cat):
    out = {}
    # 钉死的两个指纹
    d4 = cat["diff4"]
    ls, lp = lib.fsum("legacy_seq", d4), lib.fsum("legacy_pair", d4)
    out["diff4_legacy_seq"] = ls
    out["diff4_legacy_pair"] = lp
    out["diff4_abs_gap"] = abs(ls - lp)
    out["diff4_gap_is_4"] = (abs(ls - lp) == 4.0)

    o47 = cat["outlier_4_7pct"]
    ref47 = math.fsum(o47)
    ls47, lp47 = lib.fsum("legacy_seq", o47), lib.fsum("legacy_pair", o47)
    out["outlier47_legacy_seq"] = ls47
    out["outlier47_legacy_pair"] = lp47
    out["outlier47_ref"] = ref47
    out["outlier47_legacy_relerr"] = relerr(lp47, ref47)

    # 固定种子的服务端采样 campaign
    rng = XorShift64(0xD1A6_2026_1211)
    n_batch = 20000
    worst_extreme = (0.0, None)
    worst_small_pair = (0.0, None)
    worst_small_order = 0.0
    small_order_zero = 0
    small_total = 0
    zero_exhibit = None
    for _ in range(n_batch):
        n = 5 + rng.u64() % 27
        if rng.uniform() < 0.7:
            vals = [f32(0.1 + rng.uniform() * 99.0) for _ in range(n)]
            g = f32(random_choice(rng, (1e3, 1e4, 1e5, 1e6, 1e7, 1e8)) *
                     (0.5 + rng.uniform() * 1.0))
            vals[rng.u64() % n] = g
            kind = "extreme"
        else:
            vals = [f32(0.01 + rng.uniform() * 9.98) for _ in range(n)]
            kind = "small"
        ref = math.fsum(vals)
        a = lib.fsum("legacy_seq", vals)
        b = lib.fsum("legacy_pair", vals)
        d = abs(a - b) / max(abs(ref), 1e-300)
        if kind == "extreme" and d > worst_extreme[0]:
            worst_extreme = (d, vals)
        if kind == "small":
            small_total += 1
            rev = vals[::-1]
            ar = lib.fsum("legacy_seq", rev)
            do = abs(a - ar) / max(abs(ref), 1e-300)
            if do == 0.0:
                small_order_zero += 1
                if zero_exhibit is None and len(vals) <= 12:
                    zero_exhibit = vals
            if do > worst_small_order:
                worst_small_order = do
            if d > worst_small_pair[0]:
                worst_small_pair = (d, vals)

    out["sampling_batches"] = n_batch
    out["worst_legacy_seq_vs_pair_relerr_extreme"] = worst_extreme[0]
    out["worst_legacy_seq_vs_pair_relerr_small"] = worst_small_pair[0]
    out["worst_legacy_order_relerr_small"] = worst_small_order
    out["small_order_bit_equal_count"] = small_order_zero
    out["small_total"] = small_total
    out["all_small_zero_exhibit"] = zero_exhibit
    results["diagnosis"] = out
    return out


def random_choice(rng, seq):
    return seq[rng.u64() % len(seq)]


# ---------- 六条核对 ----------
def evaluate(lib, cat):
    case_records = []
    c1_max = 0.0
    c2_max = 0.0
    c3_ok = True
    c3_details = []
    c4_ok = True
    c5 = {}
    exact_oracle_mismatch = []

    c3_labels = {"story_fixture", "diff4", "outlier_4_7pct",
                 "small_decimals_20", "extreme_batch_64"}
    c4_labels = {"outlier_4_7pct", "extreme_batch_64", "wide_range_32"}

    for label, vals in cat.items():
        n = len(vals)
        ref = math.fsum(vals)
        orders = [("orig", vals)]
        orders.append(("reverse", vals[::-1]))
        for k, seed in enumerate(SEEDS, 1):
            orders.append((f"perm{k}", lcg_perm(vals, seed + n)))

        order_rows = []
        base_new = None
        base_bits = None
        case_max_spread = 0.0
        case_max_vs_ref = 0.0
        bit_exact_all = True
        max_ulp = 0

        exact_ref_val = lib.dsum("na_sum_exact_ref", vals)
        if bits(exact_ref_val) != bits(ref):
            exact_oracle_mismatch.append(label)

        for oname, ovals in orders:
            r_new = lib.dsum("na_sum", ovals)
            r_exact = lib.dsum("na_sum_exact_ref", ovals)
            assert bits(r_exact) == bits(ref), f"exact ref order mismatch {label}/{oname}"
            e_ref = relerr(r_new, ref)
            if base_new is None:
                base_new, base_bits = r_new, bits(r_new)
            e_spread = relerr(r_new, base_new)
            # ULP 散布（同号近似）
            max_ulp = max(max_ulp, ulp_dist(r_new, base_new))
            case_max_vs_ref = max(case_max_vs_ref, e_ref)
            case_max_spread = max(case_max_spread, e_spread)
            bit_exact_all = bit_exact_all and (bits(r_new) == base_bits)
            order_rows.append({"order": oname, "na_sum": r_new,
                               "relerr_vs_fsum": e_ref, "relerr_vs_orig": e_spread,
                               "bit_exact_vs_orig": bits(r_new) == base_bits})

        fs = lib.fsum("na_seq", vals)
        fp = lib.fsum("na_pair", vals)
        wrappers_equal = (fs == fp)

        rec = {"label": label, "n": n, "fsum_ref": ref,
               "na_sum_orig": order_rows[0]["na_sum"],
               "max_order_relerr": case_max_spread,
               "max_vs_fsum_relerr": case_max_vs_ref,
               "max_ulp_spread": max_ulp,
               "all_orders_bit_exact": bit_exact_all,
               "na_seq_float": fs, "na_pair_float": fp,
               "wrappers_bit_equal": wrappers_equal,
               "orders": order_rows}
        case_records.append(rec)

        c1_max = max(c1_max, case_max_spread)
        c2_max = max(c2_max, case_max_vs_ref)

        if label in c3_labels:
            ok = bit_exact_all and wrappers_equal
            c3_ok = c3_ok and ok
            c3_details.append({"label": label, "bit_exact": bit_exact_all,
                               "wrappers_equal": wrappers_equal, "max_ulp": max_ulp})
        if label in c4_labels:
            if not (case_max_spread <= LINE and case_max_vs_ref <= LINE):
                c4_ok = False
        if label == "stress_100k":
            c5 = {"max_order_relerr": case_max_spread,
                  "max_vs_fsum_relerr": case_max_vs_ref,
                  "all_orders_within_line": case_max_spread <= LINE and case_max_vs_ref <= LINE,
                  "max_ulp_spread": max_ulp}

    # C1/C2 汇总（含 100k）
    c1_pass = c1_max <= LINE
    c2_pass = c2_max <= LINE
    c4_pass = c4_ok and all(
        r["max_order_relerr"] <= LINE and r["max_vs_fsum_relerr"] <= LINE
        for r in case_records if r["label"] in c4_labels)
    c5_pass = bool(c5.get("all_orders_within_line"))
    exact_oracle_ok = not exact_oracle_mismatch

    results["cases"] = case_records
    results["clauses"]["C1_order_agreement"] = {
        "pass": c1_pass, "line_rel": LINE, "measured_max_relerr": c1_max,
        "desc": "全部批次(含10万)四种顺序间最大相对误差"}
    results["clauses"]["C2_vs_high_precision"] = {
        "pass": c2_pass and exact_oracle_ok, "line_rel": LINE,
        "measured_max_relerr": c2_max,
        "exact_c_ref_matches_math_fsum": exact_oracle_ok,
        "mismatch_cases": exact_oracle_mismatch,
        "desc": "各顺序 na_sum 对 math.fsum 的最大相对误差；C 整数精确参考与 fsum 逐位一致"}
    results["clauses"]["C3_three_reorders_unchanged"] = {
        "pass": c3_ok, "bit_exact": True, "cases": c3_details,
        "desc": "逆序+两个固定洗牌共三次换序，na_sum 逐位不变；na_seq==na_pair"}
    results["clauses"]["C4_extreme_max_batch"] = {
        "pass": c4_pass, "line_rel": LINE,
        "cases": [{"label": r["label"], "max_order_relerr": r["max_order_relerr"],
                   "max_vs_fsum_relerr": r["max_vs_fsum_relerr"]}
                  for r in case_records if r["label"] in c4_labels]}
    results["clauses"]["C5_100k"] = {"pass": c5_pass, "line_rel": LINE, **c5}
    return c1_pass, c2_pass, c3_ok, c4_pass, c5_pass


def ulp_dist(a, b):
    ba = struct.unpack("<q", struct.pack("<d", a))[0]
    bb = struct.unpack("<q", struct.pack("<d", b))[0]
    if (ba < 0) != (bb < 0):
        return 1 << 53
    return abs(ba - bb)


# ---------- C6 计时 ----------
def timing(cat):
    pairs = []
    for label in cat:
        pairs += [label, str(DATA / f"{label}.f32")]
    proc = subprocess.run([str(PROBE)] + pairs, capture_output=True, text=True)
    if proc.returncode != 0:
        print(proc.stderr)
        raise RuntimeError("time_probe failed")
    rows = []
    for line in proc.stdout.splitlines():
        if not line.startswith("TIME_PROBE "):
            continue
        kv = dict(re.findall(r"(\w+)=(\S+)", line))
        row = {"label": kv["label"], "n": int(kv["n"]),
               "min_ns": int(kv["min_ns"]), "med_ns": int(kv["med_ns"]),
               "p99_ns": int(kv["p99_ns"]), "max_ns": int(kv["max_ns"]),
               "batch_per_call_ns": int(kv["batch_per_call_ns"]),
               "sum": float(kv["sum"])}
        row["med_us"] = row["med_ns"] / 1000.0
        row["min_us"] = row["min_ns"] / 1000.0
        row["pass_60us_median"] = row["med_ns"] <= BUDGET_NS
        row["pass_60us_min"] = row["min_ns"] <= BUDGET_NS
        rows.append(row)
    c6_pass = all(r["pass_60us_median"] and r["pass_60us_min"] for r in rows)
    results["timing"] = rows
    results["clauses"]["C6_latency_60us"] = {
        "pass": c6_pass, "budget_us": 60.0, "metric": "2001 次单次调用的中位数",
        "rows": [{"label": r["label"], "n": r["n"], "min_us": r["min_us"],
                  "med_us": r["med_us"], "p99_us": r["p99_ns"] / 1000.0} for r in rows]}
    return c6_pass


def environment():
    cpu = ""
    try:
        for line in Path("/proc/cpuinfo").read_text().splitlines():
            if line.startswith("model name"):
                cpu = line.split(":", 1)[1].strip()
                break
    except OSError:
        pass
    gcc = subprocess.run(["gcc", "--version"], capture_output=True, text=True).stdout.splitlines()
    sha = subprocess.run(["git", "rev-parse", "HEAD"], cwd=ROOT,
                         capture_output=True, text=True).stdout.strip()
    load = os.getloadavg() if hasattr(os, "getloadavg") else None
    results["environment"] = {
        "generated_utc": datetime.now(timezone.utc).isoformat(),
        "python": sys.version.split()[0], "platform": platform.platform(),
        "gcc": gcc[0] if gcc else "", "cpu": cpu, "cores": os.cpu_count(),
        "loadavg": list(load) if load else None, "git_sha": sha,
        "line_rel": LINE, "budget_us": 60.0}


def main():
    ART.mkdir(exist_ok=True)
    environment()
    print("== building native verification lib + timing probe (gcc -O2) ==")
    build_native()
    cat = build_catalog()
    write_data_files(cat)
    lib = Lib()

    print("== legacy diagnosis (pre-fix implementations) ==")
    diag = diagnosis(lib, cat)
    print(f"  diff4: legacy_seq={diag['diff4_legacy_seq']:.17g} "
          f"legacy_pair={diag['diff4_legacy_pair']:.17g} "
          f"gap={diag['diff4_abs_gap']:g} (gap==4: {diag['diff4_gap_is_4']})")
    print(f"  outlier4.7%: legacy relerr vs fsum = {diag['outlier47_legacy_relerr']*100:.4f}%")
    print(f"  sampling {diag['sampling_batches']} batches: worst seq-vs-pair relerr "
          f"with extreme max = {diag['worst_legacy_seq_vs_pair_relerr_extreme']*100:.3f}%")
    print(f"  all-small: worst order relerr(seq orig vs reversed) = "
          f"{diag['worst_legacy_order_relerr_small']:.3e}; "
          f"bit-equal orders {diag['small_order_bit_equal_count']}/{diag['small_total']}")

    print("== six-clause evaluation ==")
    c1, c2, c3, c4, c5 = evaluate(lib, cat)
    c6 = timing(cat)

    print("\nper-case results:")
    print(f"  {'label':<20} {'n':>7} {'maxOrderRel':>12} {'maxVsFsum':>12} {'maxULP':>7} {'bitExact':>9} {'wrapEq':>7}")
    for r in results["cases"]:
        print(f"  {r['label']:<20} {r['n']:>7} {r['max_order_relerr']:>12.3e} "
              f"{r['max_vs_fsum_relerr']:>12.3e} {r['max_ulp_spread']:>7} "
              f"{str(r['all_orders_bit_exact']):>9} {str(r['wrappers_bit_equal']):>7}")
    print("\ntiming (single na_sum call, ns samples):")
    for r in results["timing"]:
        print(f"  {r['label']:<20} n={r['n']:>7} min={r['min_us']:>8.3f}us "
              f"med={r['med_us']:>8.3f}us p99={r['p99_ns']/1000:>8.3f}us "
              f"pass60={r['pass_60us_median']}")

    verdict = {"C1": c1, "C2": c2, "C3": c3, "C4": c4, "C5": c5, "C6": c6}
    results["all_six_pass"] = all(verdict.values())
    results["verdict"] = verdict
    with open(JSON_OUT, "w", encoding="utf-8") as f:
        json.dump(results, f, ensure_ascii=False, indent=2)
    print("\nclause verdicts:", verdict)
    print(f"report JSON -> {JSON_OUT.relative_to(ROOT)}")
    if not results["all_six_pass"]:
        print("RESULT: SOME CLAUSES FAILED")
        return 1
    print("RESULT: ALL SIX CLAUSES HOLD")
    return 0


if __name__ == "__main__":
    sys.exit(main())
