# 答辩 slides（thubeamer 模板，12 分钟精简版）

- 模板：`final-paper/thubeamer`（thubeamer v1.1.0，Jingxuan Yang），样式文件在 `thubeamer/`。
- 源文件：`slides.tex`（15 页，16:9；每页含 `\note{}` 讲稿，默认不印在 PDF 里）。
- 版式：标题只给关键词，页面只留少量支撑点；详细数字在 `\note{}` 讲稿中。
- 第 10 页并列 PS+ECAL 与 SPD 两个阈值扫描图，并标明 50 GeV 单能样本和 per-cell 1 bit。
- 第 12 页并列两簇分开与共享格的两个示例事件；第 13 页用阈值扫描说明 100 MeV 的选取，
  并给出候选数、真值匹配重建效率和失配来源。
- π0 质量页保留位置/深度假设对照表，并标出 σ/μ。
- 最终 PDF：`slides.pdf`。
- 图：`figures/`（来自 `docs/results/plots/` 与 `docs/results/` 的最终结果；`s_curve_10GeV.png` 由 `analysis/s_curve_plot.C` 生成）。
  新增的 `pid_ecal_scan.png`、`pi0_cut_scan.png`、`pi0_event_shared.png` 分别由
  `analysis/pid_ecal_scan.C`、`analysis/pi0_cut_scan.C`、`analysis/pi0_shared_event.C` 生成。

## 编译

```bash
./build.sh        # xelatex 两遍，输出 slides.pdf
```

## 页面顺序

模拟与几何 → 3×3 重建 → 能量刻度 → 10 GeV 能谱 → 能量分辨率 → 位置刻度原理 → 质心 S 曲线 →
位置刻度 → PID 方法 → PID 验证 → 双簇重建 → 双簇阈值与效率 → π⁰ 质量 → 谢谢

（标题均不带冒号；26 页的详细版在 main 分支的历史提交 1ad8196 里，可随时取回。）

汇报人：余伯寻、仇周扬。
