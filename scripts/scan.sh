#!/usr/bin/env bash
# 驱动服务器上的能量扫描（脱离 ssh 会话，可随时断线）。
# 输出位置：服务器 ~/g4work/data/<tag>/ （故意放在源码树外，避免被 rsync --delete 清掉）
#
# 用法:
#   NEVT=2000 ./scripts/scan.sh                     # 默认 2000 事例/能量点
#   NEVT=100 TAG=pilot CALO_ENERGIES="1 10 100" ./scripts/scan.sh   # 快速验证
set -euo pipefail

HOST="${CALO_HOST:-lushan}"
ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
REMOTE_DIR="g4work/calo"
DATA_ROOT="g4work/data"
NEVT="${NEVT:-2000}"
TAG="${TAG:-$(git -C "$ROOT_DIR" rev-parse --short HEAD)}"

DIRTY="no"
if [ -n "$(git -C "$ROOT_DIR" status --porcelain)" ]; then
  DIRTY="yes"
  echo "注意：工作区有未提交改动，本次结果无法用 commit 号完全复现"
fi

echo "== 同步并编译 =="
"$ROOT_DIR/scripts/build.sh" > /dev/null

echo "== 启动扫描 标签=$TAG 事例数=$NEVT =="
scp -q "$ROOT_DIR/scripts/_scan_remote.sh" "$HOST:$REMOTE_DIR/_scan_remote.sh"
ssh -n "$HOST" "rm -rf \$HOME/$DATA_ROOT/$TAG && mkdir -p \$HOME/$DATA_ROOT/$TAG && \
  cd \$HOME/$REMOTE_DIR && \
  CALO_ENERGIES='${CALO_ENERGIES:-1 2 5 10 50 100 200 300}' \
  CALO_COMMIT=$TAG CALO_DIRTY=$DIRTY \
  setsid -f nohup bash _scan_remote.sh $NEVT $TAG > \$HOME/$DATA_ROOT/$TAG/scan.log 2>&1 < /dev/null"
echo "已后台启动，轮询中（Ctrl-C 不影响任务）"

while true; do
  if ssh -n "$HOST" "test -f \$HOME/$DATA_ROOT/$TAG/DONE" 2>/dev/null; then
    break
  fi
  sleep 15
done

echo "== 完成 =="
ssh -n "$HOST" "cat \$HOME/$DATA_ROOT/$TAG/info.txt; ls -lh \$HOME/$DATA_ROOT/$TAG/*.root"
