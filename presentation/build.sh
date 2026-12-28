#!/usr/bin/env bash
# 编译 thubeamer 版答辩 PDF。需要 xelatex（TeX Live + ctex + thubeamer gett.sty 所需宏包）。
set -euo pipefail
cd "$(dirname "$0")"
# The system TeX Live 2020 on huashan does not provide ctex.sty;
# prefer the full TeX Live 2025 installation when it is available.
if [ -x /usr/local/texlive/2025/bin/x86_64-linux/xelatex ]; then
  export PATH="/usr/local/texlive/2025/bin/x86_64-linux:$PATH"
fi
export TEXINPUTS="$PWD/thubeamer//:${TEXINPUTS:-}"
xelatex -interaction=nonstopmode -halt-on-error slides.tex > /dev/null
xelatex -interaction=nonstopmode -halt-on-error slides.tex > /dev/null
echo "wrote $(pwd)/slides.pdf"
