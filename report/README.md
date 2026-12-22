# 报告与答辩材料

本目录包含最终报告图表、答辩 PPT 和生成脚本。

## 交付物

- `Shashlik_calo_slides.pptx` — 答辩 PPT（16 页，16:9）
- `Shashlik_calo_slides.pdf` — 同一 PPT 的 PDF 导出版
- `figures/` — 报告与 PPT 使用的全部图片（ROOT 生成 + 汇总图）
- `tables/` — 数值结果文本文件（由分析宏输出）
- `../docs/results.md` — 完整文字版结果报告
- `../docs/spec.md` — 几何、重建、刻度约定与当前状态

## 生成方式

```bash
cd /home/yubx/public/dataAnalysis_project/geant4-shashlik-calo
source /home/yubx/opt/g4setup/env.sh
./scripts/local_build.sh
./scripts/local_prod.sh       # 生产数据（若尚未生成）
./scripts/local_analyze.sh    # 全部重建/刻度/位置/PID/π⁰
bash report/finalize.sh       # 图 + 表 + docs/results.md 表格 + PPTX
```

`finalize.sh` 内部依次调用 `make_summary_figs.py`、`make_tables.py`、`fill_docs.py`、
`build_slides.py`。PDF 版由最终 PPTX 通过 DSH 的 `document_convert` 工具导出：
输入 `report/Shashlik_calo_slides.pptx`，格式 `pdf`，输出到同目录
`Shashlik_calo_slides.pdf`。

`geometry.png` 由 `make_geometry.py` 生成；`pid_confusion.png`、`ps_effect.png`、
`energy_residuals.png` 由 `make_summary_figs.py` 生成；其余图片由 `analysis/*.C` 生成。
