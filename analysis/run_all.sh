#!/usr/bin/env bash
# 合并后（geom467, 中心 z=0）的整条分析链，在 hepfarm40 上运行。
# 用法: bash analysis/run_all.sh [DATA_DIR]     (默认 ~/g4work/data/geom467)
# 输入: $DATA/gamma_{1,2,5,10,50,100,200,300}GeV.root, e_50GeV.root, pi_50GeV.root,
#       pi0_10GeV.root (10000), valid/{gamma,e,pi}_50GeV.root
# 输出: 同名 *_reco.root + $DATA/plots/ 下全部 txt/png。
set -euo pipefail

DATA="${1:-$HOME/g4work/data/geom467}"
PLOTS="$DATA/plots"
ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"
mkdir -p "$PLOTS"

echo "== 1. 逐事例重建 =="
for E in 1 2 5 10 50 100 200 300; do
  [ -f "$DATA/gamma_${E}GeV.root" ] && root -l -b -q "analysis/reco.C(\"$DATA/gamma_${E}GeV.root\", \"$DATA\")" > /dev/null
done
for f in e_50GeV pi_50GeV pi0_10GeV; do
  [ -f "$DATA/$f.root" ] && root -l -b -q "analysis/reco.C(\"$DATA/$f.root\", \"$DATA\")" > /dev/null
done
for f in gamma e pi; do
  [ -f "$DATA/valid/${f}_50GeV.root" ] && root -l -b -q "analysis/reco.C(\"$DATA/valid/${f}_50GeV.root\", \"$DATA/valid\")" > /dev/null
done

echo "== 2. 能量刻度 / 分辨率 / χ² 审查 =="
root -l -b -q "analysis/calib.C(\"$DATA\",\"$PLOTS\")"            > "$PLOTS/calib_report.txt" 2>&1
root -l -b -q "analysis/resolution_audit.C(\"$DATA\",\"$PLOTS\")"  > "$PLOTS/resolution_audit_report.txt" 2>&1
root -l -b -q "analysis/resolution_check.C(\"$DATA\")"            > "$PLOTS/resolution_check_report.txt" 2>&1

echo "== 3. 位置（原始 + S 曲线/L(E)） =="
root -l -b -q "analysis/position_s_curve.C(\"$DATA\",\"$PLOTS\")" > "$PLOTS/position_s_curve_report.txt" 2>&1
root -l -b -q "analysis/position.C(\"$DATA\")"                     > "$PLOTS/position_report.txt" 2>&1
for E in 1 2 5 10 50 100 200 300; do
  root -l -b -q "analysis/position_plots.C(\"$DATA\",$E)" > "$PLOTS/position_plots_${E}GeV_report.txt" 2>&1
done
root -l -b -q "analysis/position_extra.C(\"$DATA\",\"$PLOTS\")"   > "$PLOTS/position_extra_report.txt" 2>&1
root -l -b -q "analysis/position_residual_check.C(\"$DATA\",\"$PLOTS\")" > "$PLOTS/position_residual_check_report.txt" 2>&1

echo "== 4. 粒子鉴别 =="
root -l -b -q "analysis/pid.C(\"$DATA\",\"$PLOTS\")"              > "$PLOTS/pid_report.txt" 2>&1
root -l -b -q "analysis/spd_fake_breakdown.C(\"$DATA\",50,2.25)"   > "$PLOTS/spd_fake_breakdown.txt" 2>&1

echo "== 5. π⁰ =="
root -l -b -q "analysis/pi0.C(\"$DATA\",\"$PLOTS\")"              > "$PLOTS/pi0_report.txt" 2>&1
root -l -b -q "analysis/pi0_truth.C(\"$DATA\",\"$PLOTS\")"          > "$PLOTS/pi0_truth_report.txt" 2>&1

echo "== 6. 纵向 / PS / 转换 =="
root -l -b -q "analysis/depth.C(\"$DATA\")"                        > "$PLOTS/depth_report.txt" 2>&1
root -l -b -q "analysis/profile_plot.C(\"$DATA\")"                > "$PLOTS/profile_plot_report.txt" 2>&1
root -l -b -q "analysis/ps_effect.C(\"$DATA\")"                    > "$PLOTS/ps_effect_report.txt" 2>&1
cp -f "$DATA/ps_effect.txt" "$PLOTS/ps_effect.txt"
root -l -b -q "analysis/conversion_check.C(\"$DATA\")"             > "$PLOTS/conversion_report.txt" 2>&1
root -l -b -q "analysis/audit_conversion.C(\"$DATA\")"             > "$PLOTS/audit_conversion_report.txt" 2>&1
root -l -b -q "analysis/conversion_depth.C(\"$DATA\")"             > "$PLOTS/conversion_depth_report.txt" 2>&1

echo "== 7. 窗口 / 簇射形状 =="
root -l -b -q "analysis/window_compare.C(\"$DATA\",\"$PLOTS\")"    > "$PLOTS/window_compare_report.txt" 2>&1
root -l -b -q "analysis/shower_shape.C(\"$DATA\",\"$PLOTS\")"      > "$PLOTS/shower_shape_report.txt" 2>&1

echo "== 8. 单事例图 / S 曲线图 =="
root -l -b -q "analysis/event_map.C(\"$DATA\",\"$PLOTS\")"   > "$PLOTS/event_map_report.txt" 2>&1
root -l -b -q "analysis/s_curve_plot.C(\"$DATA\",\"$PLOTS\")" > "$PLOTS/s_curve_plot_report.txt" 2>&1

echo "== 9. 汇总图（PID 混淆矩阵 / PS 对照 / 刻度残差） =="
if python3 -c 'import matplotlib' >/dev/null 2>&1; then
  python3 analysis/make_summary_figs.py --plots "$PLOTS" --outdir "$PLOTS" > "$PLOTS/summary_figs_report.txt" 2>&1
else
  echo "python3 matplotlib not available: skip summary figures" > "$PLOTS/summary_figs_report.txt"
fi

echo "== 完成；报告在 $PLOTS/ =="
ls "$PLOTS"/*.txt | tail -5
