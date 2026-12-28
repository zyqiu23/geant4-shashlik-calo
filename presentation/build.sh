#!/usr/bin/env bash
# 编译 thubeamer 版答辩 PDF。需要 xelatex（TeX Live + ctex + thubeamer gett.sty 所需宏包）。
set -euo pipefail
cd "$(dirname "$0")"
export TEXINPUTS="$PWD/thubeamer//:${TEXINPUTS:-}"
xelatex -interaction=nonstopmode -halt-on-error slides.tex > /dev/null
xelatex -interaction=nonstopmode -halt-on-error slides.tex > /dev/null
echo "wrote $(pwd)/slides.pdf"
