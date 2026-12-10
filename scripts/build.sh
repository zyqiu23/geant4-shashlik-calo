#!/usr/bin/env bash
# 把 calo/ 同步到服务器并编译。
# 用法: scripts/build.sh
set -euo pipefail

HOST="${CALO_HOST:-hepfarm40}"
ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
SRC="$ROOT_DIR/calo"
REMOTE_DIR="g4work/calo"

echo "== 当前版本 =="
git -C "$ROOT_DIR" rev-parse --short HEAD
if [ -n "$(git -C "$ROOT_DIR" status --porcelain)" ]; then
  echo "  （工作区有未提交改动，结果不可复现）"
  git -C "$ROOT_DIR" status --porcelain | sed 's/^/  /'
fi

echo "== 同步到 $HOST =="
rsync -az --delete --exclude build/ --exclude "*.root" --exclude output/ --exclude data/ \
      "$SRC/" "$HOST:$REMOTE_DIR/"
rsync -az --exclude "*.root" "$ROOT_DIR/analysis/" "$HOST:$REMOTE_DIR/analysis/"

echo "== 编译 =="
ssh "$HOST" "source ~/g4setup/env.sh && cd \$HOME/$REMOTE_DIR && mkdir -p build && cd build && cmake .. -DCMAKE_BUILD_TYPE=Release >/dev/null && make -j8"

echo "== 完成 =="
