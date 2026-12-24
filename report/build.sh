#!/usr/bin/env bash
# 编译书面报告。需要 xelatex（ctexart + hyperref + booktabs）。
set -euo pipefail
cd "$(dirname "$0")"
xelatex -interaction=nonstopmode -halt-on-error Shashlik_calo_report.tex > /dev/null
xelatex -interaction=nonstopmode -halt-on-error Shashlik_calo_report.tex > /dev/null
rm -f Shashlik_calo_report.aux Shashlik_calo_report.log Shashlik_calo_report.out Shashlik_calo_report.toc
echo "wrote $(pwd)/Shashlik_calo_report.pdf"
