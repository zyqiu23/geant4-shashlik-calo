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
# 用 tar 传输：macOS 自带的 openrsync 与服务器 rsync 3.x 偶发不兼容
COPYFILE_DISABLE=1 tar -C "$SRC" -czf - --exclude build --exclude '*.root' --exclude '*._*' --exclude '.DS_Store' . \
  | ssh "$HOST" "mkdir -p \$HOME/$REMOTE_DIR && tar -C \$HOME/$REMOTE_DIR -xzf -"
COPYFILE_DISABLE=1 tar -C "$ROOT_DIR/analysis" -czf - --exclude '*.root' --exclude '*._*' . \
  | ssh "$HOST" "mkdir -p \$HOME/$REMOTE_DIR/analysis && tar -C \$HOME/$REMOTE_DIR/analysis -xzf -"

echo "== 编译 =="
ssh "$HOST" "source ~/g4setup/env.sh && cd \$HOME/$REMOTE_DIR && mkdir -p build && cd build && cmake .. -DCMAKE_BUILD_TYPE=Release >/dev/null && make -j8"

echo "== 完成 =="
