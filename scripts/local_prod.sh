#!/usr/bin/env bash
# Local production driver (same as the run that produced g4work/data/geom467).
# Usage: ./scripts/local_prod.sh
# Local production run on huashan.  The geometry branch is at b3631f2.
# The main sample table follows scripts/samples.txt, except pi0 is generated
# with 10,000 events (the minimum in the assignment is not explicit for pi0;
# more events give a better mass-resolution measurement).  An independent
# 50 GeV validation set (new seeds) is also generated for PID.
set -uo pipefail

source /home/yubx/opt/g4setup/env.sh

ROOT=/home/yubx/public/dataAnalysis_project
BIN="$ROOT/g4build/calo"
DATA="$ROOT/g4work/data/geom467"

mkdir -p "$DATA/macros" "$DATA/valid"

echo "tag=geom467" > "$DATA/info.txt"
echo "commit=$(git -C "$ROOT/geant4-shashlik-calo" rev-parse --short HEAD)" >> "$DATA/info.txt"
echo "date=$(date -Is)" >> "$DATA/info.txt"
echo "host=$(hostname)" >> "$DATA/info.txt"
echo "geant4=$(geant4-config --version)" >> "$DATA/info.txt"

run_one() {
  local name="$1" part="$2" E="$3" nevt="$4" half="$5" seed="$6" sub="$7"
  local outdir="$DATA"
  [ "$sub" = valid ] && outdir="$DATA/valid"
  local out="$outdir/${name}_${E}GeV.root"
  local mac="$DATA/macros/${name}_${E}GeV_${sub}_${seed}.mac"
  printf '/run/initialize\n/gun/particle %s\n/gun/energy %s GeV\n/random/setSeeds %s %s\n/run/beamOn %s\n' \
    "$part" "$E" "$seed" "$((seed + 1))" "$nevt" > "$mac"
  CALO_HALFANGLE="$half" CALO_OUT="$out" "$BIN" "$mac" > "${out%.root}.log" 2>&1
  echo "done $sub $name $E GeV $(date -Is)"
}

pids=()

for spec in \
  "gamma gamma 1 2000 0.01 1001 main" \
  "gamma gamma 2 2000 0.01 1002 main" \
  "gamma gamma 5 2000 0.01 1005 main" \
  "gamma gamma 10 2000 0.01 1010 main" \
  "gamma gamma 50 2000 0.01 1050 main" \
  "gamma gamma 100 2000 0.01 1100 main" \
  "gamma gamma 200 2000 0.01 1200 main" \
  "gamma gamma 300 2000 0.01 1300 main" \
  "e e- 50 2000 0.01 2001 main" \
  "pi pi+ 50 2000 0.01 3001 main" \
  "pi0 pi0 10 10000 0.00 4001 main" \
  "gamma gamma 50 2000 0.01 9001 valid" \
  "e e- 50 2000 0.01 9101 valid" \
  "pi pi+ 50 2000 0.01 9201 valid"
do
  set -- $spec
  run_one "$1" "$2" "$3" "$4" "$5" "$6" "$7" &
  pids+=("$!")
done

fail=0
for pid in "${pids[@]}"; do
  wait "$pid" || fail=1
done

echo "all jobs finished $(date -Is) fail=$fail" >> "$DATA/info.txt"
exit "$fail"
