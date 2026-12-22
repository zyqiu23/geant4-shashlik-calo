#!/usr/bin/env bash
# Run the full reconstruction + analysis chain on the geom467 production.
# Usage: ./scripts/local_analyze.sh
set -euo pipefail

source /home/yubx/opt/g4setup/env.sh
ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
PROJECT_DIR="$(cd "$ROOT_DIR/.." && pwd)"
DATA="${CALO_DATA:-$PROJECT_DIR/g4work/data/geom467}"
PLOTS="$DATA/plots"
mkdir -p "$PLOTS"
cd "$ROOT_DIR"

echo "== 1. reconstruction (main samples and PID validation samples)"
for E in 1 2 5 10 50 100 200 300; do
  root -l -b -q "analysis/reco.C(\"$DATA/gamma_${E}GeV.root\", \"$DATA\")"
done
for p in e pi; do
  root -l -b -q "analysis/reco.C(\"$DATA/${p}_50GeV.root\", \"$DATA\")"
done
root -l -b -q "analysis/reco.C(\"$DATA/pi0_10GeV.root\", \"$DATA\")"
for p in gamma e pi; do
  root -l -b -q "analysis/reco.C(\"$DATA/valid/${p}_50GeV.root\", \"$DATA/valid\")"
done

echo "== 2. energy calibration and resolution"
root -l -b -q "analysis/calib.C(\"$DATA\", \"$PLOTS\")"

echo "== 3. optional position calibration and raw position resolution"
root -l -b -q "analysis/position_s_curve.C(\"$DATA\", \"$PLOTS\")"
root -l -b -q "analysis/position.C(\"$DATA\")"
for E in 1 2 5 10 50 100 200 300; do
  root -l -b -q "analysis/position_plots.C(\"$DATA\", $E)"
done

echo "== 4. PID"
root -l -b -q "analysis/pid.C(\"$DATA\", \"$PLOTS\")"
root -l -b -q "analysis/spd_fake_breakdown.C(\"$DATA\", 50, 2.25)" 2>&1 | tee "$PLOTS/spd_fake_breakdown.txt"

echo "== 5. pi0 -> gamma gamma"
root -l -b -q "analysis/pi0.C(\"$DATA\", \"$PLOTS\")"

echo "== 6. longitudinal profile and diagnostics"
root -l -b -q "analysis/depth.C(\"$DATA\")"
root -l -b -q "analysis/profile_plot.C(\"$DATA\")"
root -l -b -q "analysis/ps_effect.C(\"$DATA\")"
root -l -b -q "analysis/conversion_check.C(\"$DATA\")" 2>&1 | tee "$PLOTS/conversion_results.txt"
root -l -b -q "analysis/resolution_check.C(\"$DATA\")" 2>&1 | tee "$PLOTS/resolution_check.txt"
root -l -b -q "analysis/audit_conversion.C(\"$DATA\")" 2>&1 | tee "$PLOTS/audit_conversion.txt"
cp -f "$DATA/position_results.txt" "$DATA/depth_results.txt" "$DATA/ps_effect.txt" "$PLOTS/" 2>/dev/null || true

echo "== done; plots/results in $PLOTS"
