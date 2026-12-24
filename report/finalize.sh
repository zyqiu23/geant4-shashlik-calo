#!/usr/bin/env bash
# Collect final ROOT figures, build summary figures/tables and the PPT.
# Run after ./scripts/local_analyze.sh.
set -euo pipefail
ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
PROJECT_DIR="$(cd "$ROOT_DIR/.." && pwd)"
DATA="${CALO_DATA:-$PROJECT_DIR/g4work/data/geom467}"
PLOTS="$DATA/plots"
cd "$ROOT_DIR"
mkdir -p report/figures report/tables docs "$PROJECT_DIR/g4work/mpl"

# ROOT figures
cp -f "$PLOTS"/energy_10GeV.png "$PLOTS"/linearity.png "$PLOTS"/resolution.png \
      "$PLOTS"/position_s_curve.png "$PLOTS"/pid_distributions.png "$PLOTS"/pid_spd_scan.png \
      "$PLOTS"/pi0_mass.png "$PLOTS"/pi0_mass_raw.png "$PLOTS"/pi0_event_display.png \
      report/figures/
cp -f "$DATA"/position_10GeV.png "$DATA"/shower_profile.png report/figures/

# Geometry schematic + summary figures
MPLCONFIGDIR="$PROJECT_DIR/g4work/mpl" python3 report/make_geometry.py
MPLCONFIGDIR="$PROJECT_DIR/g4work/mpl" python3 report/make_summary_figs.py \
    --plots "$PLOTS" --outdir report/figures
MPLCONFIGDIR="$PROJECT_DIR/g4work/mpl" python3 report/make_tables.py \
    --plots "$PLOTS" --out docs/results_tables.md
python3 report/fill_docs.py

# Copy raw text results for the record
cp -f "$PLOTS"/calib_params.txt "$PLOTS"/resolution_params.txt "$PLOTS"/energy_peaks.txt \
      "$PLOTS"/position_results.txt "$PLOTS"/position_s_curve_results.txt \
      "$PLOTS"/position_params.txt "$PLOTS"/pid_results.txt "$PLOTS"/pi0_results.txt \
      "$PLOTS"/depth_results.txt "$PLOTS"/ps_effect.txt \
      "$PLOTS"/spd_fake_breakdown.txt "$PLOTS"/conversion_results.txt \
      "$PLOTS"/resolution_check.txt "$PLOTS"/audit_conversion.txt report/tables/ 2>/dev/null || true

# Slides
"$PROJECT_DIR/.venv_office/bin/python" report/build_slides.py \
    --plots "$PLOTS" --figures report/figures \
    --out report/Shashlik_calo_slides.pptx
echo "final figures/tables/slides written."
echo "NOTE: convert report/Shashlik_calo_slides.pptx -> report/Shashlik_calo_slides.pdf with the DSH document_convert tool."
