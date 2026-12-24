# 答辩 slides（thubeamer 模板）

- 模板：`final-paper/thubeamer`（thubeamer v1.1.0，Jingxuan Yang），样式文件在 `thubeamer/`。
- 源文件：`slides.tex`（26 页；包含 22 页正文 + 4 页附录）。
- 最终 PDF：`Shashlik_calo_defense.pdf`（16:9，xslides.pdf 同内容）。
- 图：`figures/`（来自 `shashlik-merged/report/figures/` 与 `shashlik-merged/docs/results/plots/`）。

## 编译

```bash
./build.sh        # xelatex 两遍（第二遍为目录），输出 slides.pdf / Shashlik_calo_defense.pdf
```

## 内容

正文：概览 → 几何/样本/重建 → 能量刻度与三项分辨率 → PS/转换深度 → 3×3 vs 5×5 →
M2 二阶矩 → 纵向簇射与 z=0 → 位置 S 曲线+S 曲线+L(E) → PID（扫描/ROC/混淆矩阵）→
π⁰ 重建/质量/truth 匹配 → 要求对照与结论。

附录：χ²/ndf 逐点明细；哪里用了真值；高频问答；系统检查。
