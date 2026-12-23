#!/usr/bin/env bash
# 在 hepfarm40 上（先 source ~/g4setup/env.sh）从模拟原始文件重跑整条分析链。
#
#   bash analysis/run_all.sh [DATA_DIR]
#
# DATA_DIR 默认 $HOME/g4work/data/c4216ef，需包含 scan.sh 的产出：
#   gamma_{1,2,5,10,50,100,200,300}GeV.root, e_50GeV.root, pi_50GeV.root, pi0_10GeV.root
#   valid/{gamma,e,pi}_50GeV.root（PID 独立验证样本）
#
# 输出：同名 *_reco.root（reco.C），$DATA_DIR/plots/ 下的图与文本报告。
# π⁰ 专用分析不在本仓库（见 ../pi0-local/），这里只做通用的 reco。
set -euo pipefail

DATA="${1:-$HOME/g4work/data/c4216ef}"
PLOTS="$DATA/plots"
ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"
mkdir -p "$PLOTS"

echo "== 1. 逐事例重建（reco.C） =="
for E in 1 2 5 10 50 100 200 300; do
  [ -f "$DATA/gamma_${E}GeV.root" ] && \
    root -l -b -q "analysis/reco.C(\"$DATA/gamma_${E}GeV.root\", \"$DATA\")" > /dev/null
done
for f in e_50GeV pi_50GeV pi0_10GeV; do
  [ -f "$DATA/$f.root" ] && \
    root -l -b -q "analysis/reco.C(\"$DATA/$f.root\", \"$DATA\")" > /dev/null
done
for f in gamma e pi; do
  [ -f "$DATA/valid/${f}_50GeV.root" ] && \
    root -l -b -q "analysis/reco.C(\"$DATA/valid/${f}_50GeV.root\", \"$DATA/valid\")" > /dev/null
done

echo "== 2. 能量刻度 / 分辨率 / χ² 审查 =="
root -l -b -q "analysis/calib.C(\"$DATA\",\"$PLOTS\")"          > "$PLOTS/calib_report.txt" 2>&1
root -l -b -q "analysis/resolution_audit.C(\"$DATA\",\"$PLOTS\")" > /dev/null
root -l -b -q "analysis/resolution_check.C(\"$DATA\")"          > "$PLOTS/resolution_check_report.txt" 2>&1

echo "== 3. 粒子鉴别 =="
root -l -b -q "analysis/pid.C(\"$DATA\",\"$PLOTS\")"            > "$PLOTS/pid_report.txt" 2>&1

echo "== 4. 位置 / 深度 / PS =="
root -l -b -q "analysis/position.C(\"$DATA\")"                   > "$PLOTS/position_report.txt" 2>&1
root -l -b -q "analysis/position_plots.C(\"$DATA\",10)"          > "$PLOTS/position_plots_report.txt" 2>&1
root -l -b -q "analysis/position_calib.C(\"$DATA\",10)"          > "$PLOTS/position_calib_report.txt" 2>&1
root -l -b -q "analysis/position_extra.C(\"$DATA\",\"$PLOTS\")"  > "$PLOTS/position_extra_report.txt" 2>&1
root -l -b -q "analysis/depth.C(\"$DATA\")"                      > "$PLOTS/depth_report.txt" 2>&1
root -l -b -q "analysis/profile_plot.C(\"$DATA\")"               > "$PLOTS/profile_plot_report.txt" 2>&1
root -l -b -q "analysis/ps_effect.C(\"$DATA\")"                  > "$PLOTS/ps_effect_report.txt" 2>&1

echo "== 5. 窗口 / 簇射形状 / 转换率 =="
root -l -b -q "analysis/window_compare.C(\"$DATA\",\"$PLOTS\")"  > "$PLOTS/window_compare_report.txt" 2>&1
root -l -b -q "analysis/shower_shape.C(\"$DATA\",\"$PLOTS\")"    > "$PLOTS/shower_shape_report.txt" 2>&1
root -l -b -q "analysis/conversion_check.C(\"$DATA\")"           > "$PLOTS/conversion_report.txt" 2>&1
root -l -b -q "analysis/conversion_depth.C(\"$DATA\")"           > "$PLOTS/conversion_depth_report.txt" 2>&1
root -l -b -q "analysis/audit_conversion.C(\"$DATA\")"           > "$PLOTS/audit_conversion_report.txt" 2>&1

echo "== 完成；报告在 $PLOTS/ =="
ls "$PLOTS"/*.txt
