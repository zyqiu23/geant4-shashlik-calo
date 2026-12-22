#!/usr/bin/env bash
# 在服务器上跑一次模拟，并把 ROOT 文件拉回本地。
# 用法: scripts/run.sh <宏文件> <输出名> [是否拉回 y/n]
set -euo pipefail

HOST="${CALO_HOST:-hepfarm40}"
ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
MACRO="${1:?用法: scripts/run.sh <宏文件> <输出名> [y/n]}"
NAME="${2:?用法: scripts/run.sh <宏文件> <输出名> [y/n]}"
FETCH="${3:-n}"
REMOTE_DIR="g4work/calo"

COPYFILE_DISABLE=1 tar -C "$ROOT_DIR/calo" -czf - --exclude build --exclude '*.root' . \
  | ssh "$HOST" "mkdir -p \$HOME/$REMOTE_DIR && tar -C \$HOME/$REMOTE_DIR -xzf -"

MACRO_REL="macros/$(basename "$MACRO")"
ssh "$HOST" "source ~/g4setup/env.sh && cd \$HOME/$REMOTE_DIR && CALO_OUT=$NAME.root ./build/calo $MACRO_REL"

if [ "$FETCH" = "y" ]; then
  mkdir -p "$ROOT_DIR/output"
  scp -q "$HOST:\$HOME/$REMOTE_DIR/$NAME.root" "$ROOT_DIR/output/"
  echo "已拉回 output/$NAME.root"
fi
