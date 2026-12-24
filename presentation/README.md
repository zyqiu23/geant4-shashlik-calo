# 答辩 slides（thubeamer 模板，12 分钟精简版）

- 模板：`final-paper/thubeamer`（thubeamer v1.1.0，Jingxuan Yang），样式文件在 `thubeamer/`。
- 源文件：`slides.tex`（15 页，16:9；每页含 `\note{}` 讲稿，默认不印在 PDF 里）。
- 版式：标题直接给结论，页面只留 2–3 个支撑点；详细数字在 `\note{}` 讲稿中。
- 第 6、10、13 页分别嵌入我们的增量代码：`conversion_depth.C` 早/晚转换、
  `pid.C` 联合 `(Ecut,T)` 扫描、`pi0_truth.C` 真值匹配。第 13 页注明真值列
  `ngamma/gE1/gE2/gCos` 是我们加在 Geant4 输出中的增量。
- 最终 PDF：`Shashlik_calo_defense.pdf`（`slides.pdf` 同内容）。
- 配套书面报告：`../report/Shashlik_calo_report.pdf`（22 页）。
- 图：`figures/`（来自 `shashlik-merged/report/figures/` 与 `shashlik-merged/docs/results/plots/`；
  其中 `s_curve_10GeV.png` 由 `shashlik-merged/analysis/s_curve_plot.C` 生成）。

## 编译

```bash
./build.sh        # xelatex 两遍，输出 slides.pdf / Shashlik_calo_defense.pdf
```

## 页面顺序

模拟覆盖 1–300 GeV 光子与 10 GeV π⁰ → 3×3 窗口收住约 95% 的可见能量 →
线性刻度把峰位还原到入射能量 → 三项拟合描述分辨率 → PS 让低能分辨率改善约三分之一 →
质心在格内出现 S 形偏移 → S 曲线与有效深度把位置分辨率降到约 1.7 mm →
5×5 略有改善 → 能量与 SPD 阈值分开三类粒子 → 独立验证三类平均正确率 97.2% →
局域极大值抑制单光子假双簇 → π⁰ 质量峰回到 135 MeV → 必做全部完成，并补上交叉检查 → 谢谢

（标题均不带冒号；26 页的详细版在 git 历史 1ad8196 里，可随时取回。）

汇报人：余伯寻、仇周扬。
