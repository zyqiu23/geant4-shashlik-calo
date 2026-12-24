# 答辩 slides（thubeamer 模板，12 分钟精简版）

- 模板：`final-paper/thubeamer`（thubeamer v1.1.0，Jingxuan Yang），样式文件在 `thubeamer/`。
- 源文件：`slides.tex`（16 页，16:9；每页含 `\note{}` 讲稿，默认不印在 PDF 里）。
- 版式：标题只给关键词，页面只留少量支撑点；详细数字在 `\note{}` 讲稿中。
- 第 11 页保留 `pid.C` 联合 `(Ecut,T)` 扫描的简短代码节选；第 7 页的
  `conversion_depth.C` 排序代码换成物理说明，第 14 页的 `pi0_truth.C` 匹配代码
  换成自然语言口径，并补上位置/深度假设对照表。
- 最终 PDF：`Shashlik_calo_defense.pdf`（`slides.pdf` 同内容）。
- 图：`figures/`（来自 `docs/results/plots/` 与 `docs/results/` 的最终结果；`s_curve_10GeV.png` 由 `analysis/s_curve_plot.C` 生成）。

## 编译

```bash
./build.sh        # xelatex 两遍，输出 slides.pdf / Shashlik_calo_defense.pdf
```

## 页面顺序

模拟与几何 → 3×3 重建 → 能量刻度 → 10 GeV 能谱 → 能量分辨率 → PS 与转换深度 → 质心 S 曲线 →
位置刻度 → 窗口对照 → PID 方法 → PID 验证 → 双簇重建 → π⁰ 质量 → 总结 → 谢谢

（标题均不带冒号；26 页的详细版在 git 历史 1ad8196 里，可随时取回。）

汇报人：余伯寻、仇周扬。
