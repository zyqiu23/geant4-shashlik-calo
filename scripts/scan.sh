#!/usr/bin/env bash
# 在 hepfarm40 上按 scripts/samples.txt 跑生产。
#
# 该节点的 SLURM 没有给本账号分配 association，无法 sbatch，
# 因此直接在节点上并行跑（该机 192 核、负载通常很低），进程带 nice 10。
#
# 用法:
#   ./scripts/scan.sh                    # 标签取当前 commit
#   TAG=test ./scripts/scan.sh
#   MAXPAR=4 ./scripts/scan.sh           # 并行数
#   TAG=c4216ef/valid SAMPLES_FILE=scripts/samples_valid.txt ./scripts/scan.sh
#                                        # 生成的目录：~/g4work/data/c4216ef/valid
#
# 输出: hepfarm40 ~/g4work/data/<tag>/
set -euo pipefail

HOST="${CALO_HOST:-hepfarm40}"
ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
REMOTE_DIR="g4work/calo"
DATA_ROOT="g4work/data"
TAG="${TAG:-$(git -C "$ROOT_DIR" rev-parse --short HEAD)}"
MAXPAR="${MAXPAR:-8}"
SAMPLE_FILE="${SAMPLES_FILE:-$ROOT_DIR/scripts/samples.txt}"

DIRTY="no"
if [ -n "$(git -C "$ROOT_DIR" status --porcelain)" ]; then
  DIRTY="yes"
  echo "注意：工作区有未提交改动，本次结果无法用 commit 号完全复现"
fi

echo "== 同步并编译 =="
"$ROOT_DIR/scripts/build.sh" > /dev/null

echo "== 启动生产 标签=$TAG 并行=$MAXPAR =="
scp -q "$ROOT_DIR/scripts/_scan_remote.sh" "$HOST:$REMOTE_DIR/_scan_remote.sh"
scp -q "$SAMPLE_FILE"                       "$HOST:$REMOTE_DIR/samples.txt"

ssh -n "$HOST" "rm -rf \$HOME/$DATA_ROOT/$TAG && mkdir -p \$HOME/$DATA_ROOT/$TAG && \
  cd \$HOME/$REMOTE_DIR && \
  CALO_COMMIT=$TAG CALO_DIRTY=$DIRTY \
  setsid -f nohup bash _scan_remote.sh $TAG $MAXPAR > \$HOME/$DATA_ROOT/$TAG/scan.log 2>&1 < /dev/null"
echo "已后台启动，轮询中（Ctrl-C 不影响任务）"

while true; do
  if ssh -n "$HOST" "test -f \$HOME/$DATA_ROOT/$TAG/DONE" 2>/dev/null; then
    break
  fi
  sleep 20
done

echo "== 完成 =="
ssh -n "$HOST" "cat \$HOME/$DATA_ROOT/$TAG/info.txt; ls -lh \$HOME/$DATA_ROOT/$TAG/*.root"
