#!/usr/bin/env bash
# 在服务器上按 samples.txt 跑生产（脱离 ssh 会话运行）。
# 用法: bash _scan_remote.sh <标签> <最大并行数>
set -euo pipefail

TAG="${1:?需要标签}"
MAXPAR="${2:-8}"

source ~/g4setup/env.sh
cd "$HOME/g4work/calo"

OUTDIR="$HOME/g4work/data/$TAG"
mkdir -p "$OUTDIR"

{
  echo "tag=$TAG"
  echo "commit=${CALO_COMMIT:-unknown}"
  echo "dirty=${CALO_DIRTY:-no}"
  echo "host=$(hostname)"
  echo "date=$(date -Is)"
  echo "--- samples ---"
  cat samples.txt | grep -v '^#'
} > "$OUTDIR/info.txt"

run_one() {
  local name="$1" part="$2" E="$3" nevt="$4" half="$5" seed="$6"
  local out="$OUTDIR/${name}_${E}GeV.root"
  local tagfile="${TAG//\//_}"
  local mac="/tmp/calo_${name}_${E}GeV_${tagfile}.mac"
  printf '/run/initialize\n/gun/particle %s\n/gun/energy %s GeV\n/random/setSeeds %s %s\n/run/beamOn %s\n' \
    "$part" "$E" "$seed" "$((seed + 1))" "$nevt" > "$mac"
  CALO_HALFANGLE="$half" CALO_OUT="$out" nice -n 10 ./build/calo "$mac" > "${out%.root}.log" 2>&1
  echo "  完成 ${name} ${E} GeV  $(date +%H:%M:%S)"
}
export -f run_one
export OUTDIR TAG

grep -v '^#' samples.txt | grep -v '^[[:space:]]*$' \
  | xargs -P "$MAXPAR" -L 1 bash -c 'run_one "$@"' _

echo "全部完成 $(date -Is)"
ls -lh "$OUTDIR"/*.root
touch "$OUTDIR/DONE"
