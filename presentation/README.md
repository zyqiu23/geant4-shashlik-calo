# 答辩 slides（thubeamer 模板，12 分钟精简版）

- 模板：`final-paper/thubeamer`（thubeamer v1.1.0，Jingxuan Yang），样式文件在 `thubeamer/`。
- 源文件：`slides.tex`（16 页，16:9；每页含 `\note{}` 讲稿，默认不印在 PDF 里）。
- 版式：标题直接给结论，页面只留少量支撑点；详细数字在 `\note{}` 讲稿中。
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

模拟覆盖 1–300 GeV 光子与 10 GeV π⁰ → 3×3 窗口收住约 95% 的可见能量 →
线性刻度把峰位还原到入射能量 → 10 GeV 能谱在核心区做高斯拟合 →
三项拟合描述分辨率 → PS 让低能分辨率改善约三分之一 → 10 GeV 光子的质心在格内出现 S 形偏移 →
S 曲线与有效深度把位置分辨率降到约 1.7 mm → 5×5 略有改善 →
50 GeV 单能样本的未刻度可见能量与 SPD 阈值 → 独立验证三类平均正确率 97.2% →
局域极大值抑制单光子假双簇 → π⁰ 质量峰回到 135 MeV，但候选不等于正确 →
必做全部完成，并补上交叉检查 → 谢谢

（标题均不带冒号；26 页的详细版在 git 历史 1ad8196 里，可随时取回。）

汇报人：余伯寻、仇周扬。
