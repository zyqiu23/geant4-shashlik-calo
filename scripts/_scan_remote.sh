#!/usr/bin/env bash
# 在服务器上跑能量扫描（脱离 ssh 会话运行）。
# 由 scripts/scan.sh 调用，结束后写 DONE 标记。
set -euo pipefail

NEVT="${1:?需要事例数}"
TAG="${2:?需要标签}"

source ~/g4setup/env.sh
cd "$HOME/g4work/calo"

OUTDIR="$HOME/g4work/data/$TAG"
mkdir -p "$OUTDIR"

ENERGIES="${CALO_ENERGIES:-1 2 5 10 50 100 200 300}"

{
  echo "tag=$TAG"
  echo "nevt=$NEVT"
  echo "energies=$ENERGIES"
  echo "commit=${CALO_COMMIT:-unknown}"
  echo "dirty=${CALO_DIRTY:-no}"
  echo "host=$(hostname)"
  echo "date=$(date -Is)"
} > "$OUTDIR/info.txt"

run_one() {
  local E="$1" SEED="$2"
  local mac="/tmp/calo_${E}GeV_${TAG}.mac"
  printf '/run/initialize\n/gun/particle gamma\n/gun/energy %s GeV\n/random/setSeeds %s %s\n/run/beamOn %s\n' \
    "$E" "$SEED" "$((SEED + 1))" "$NEVT" > "$mac"
  CALO_OUT="$OUTDIR/gamma_${E}GeV.root" ./build/calo "$mac" > "$OUTDIR/gamma_${E}GeV.log" 2>&1
  echo "  完成 ${E} GeV  $(date +%H:%M:%S)"
}

pids=()
for E in $ENERGIES; do
  run_one "$E" "$((1000 + E))" &
  pids+=($!)
done
for p in "${pids[@]}"; do wait "$p"; done

echo "全部完成 $(date -Is)"
ls -lh "$OUTDIR"/*.root
touch "$OUTDIR/DONE"
