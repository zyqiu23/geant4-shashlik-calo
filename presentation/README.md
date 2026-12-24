# 答辩 slides（thubeamer 模板，12 分钟精简版）

- 模板：`final-paper/thubeamer`（thubeamer v1.1.0，Jingxuan Yang），样式文件在 `thubeamer/`。
- 源文件：`slides.tex`（15 页，16:9）。
- 最终 PDF：`Shashlik_calo_defense.pdf`（`slides.pdf` 同内容）。
- 配套书面报告：`../report/Shashlik_calo_report.pdf`（22 页）。
- 图：`figures/`（来自 `shashlik-merged/report/figures/` 与 `shashlik-merged/docs/results/plots/`；
  其中 `s_curve_10GeV.png` 由 `shashlik-merged/analysis/s_curve_plot.C` 生成）。

## 编译

```bash
./build.sh        # xelatex 两遍，输出 slides.pdf / Shashlik_calo_defense.pdf
```

## 页面顺序

探测器与模拟 → 3×3 簇重建 → 能量刻度 → 能量分辨率 → 分辨率与 PS 的作用 →
位置重建中的 S 曲线 → S 曲线与有效深度用于位置刻度 → 窗口对照与二阶矩 →
粒子鉴别方法 → 粒子鉴别性能 → π⁰ 双簇重建 → π⁰ 质量与真值校验 → 总结 → 谢谢

（标题均不带冒号；26 页的详细版在 git 历史 1ad8196 里，可随时取回。）

汇报人：余伯寻、仇周扬。
