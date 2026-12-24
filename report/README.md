# 书面报告

- 源文件：`Shashlik_calo_report.tex`（ctexart，A4，中文）
- 本目录另保留前期 16 页版 PPT（`Shashlik_calo_slides.*`、`build_slides.py`、`tables/` 等）；最终答辩用 `../presentation/Shashlik_calo_defense.pdf`。
- 最终 PDF：`Shashlik_calo_report.pdf`（22 页，其中封面/摘要/目录为罗马页码，正文 19 页）
- 图：`figures/`，来自 `shashlik-merged/docs/results/plots/` 与
  `shashlik-merged/report/figures/`。其中 `geometry.png` 的底部箭头标注由
  `L(10 GeV)` 改为 `event-mean zbar(10 GeV)`，避免把它（事件平均 101.3 mm）
  与拟合参数化 `L(E)`（10 GeV 为 102.5 mm）混淆；原图仍在 merged 副本内。
- 数据版本：`geom467`（合并分支 `merge/geom467`，中心 z=0 几何）。

## 编译

```bash
./build.sh
```

需要 XeLaTeX（TeX Live 2026 / ctex、booktabs、caption、hyperref 等宏包）。
`build.sh` 运行两遍并清掉 aux/log/out/toc 等中间文件。

## 内容

报告按“模拟与样本 → 重建算法 → 能量刻度与分辨率 → 位置与 S 曲线 →
PID → π⁰ → 交叉检查 → 结论与局限”组织；包含正文表格 12 张、图 16 张、
附录补充表 3 张。所有数值均与 `shashlik-merged/docs/results.md` 对齐，
主要来源是 `geom467` 数据的 `calib_report.txt`、`position_s_curve_results.txt`、
`pid_results.txt`、`pi0_results.txt`、`pi0_truth.txt` 等。

与答辩 slides 的关系：`presentation/` 是 12 分钟口头报告；本报告是配套的
完整书面版本，二者使用同一套最终数字。报告里的 `../presentation` 不在本目录内。
