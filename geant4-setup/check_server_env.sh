#!/usr/bin/env bash
# ============================================================
# 服务器环境体检脚本（只读，不改任何东西）
# 用法：  bash check_server_env.sh 2>&1 | tee check_server_env.log
# 然后把 check_server_env.log 的内容贴回来
# ============================================================

echo "===== 1. 主机与系统 ====="
hostname
uname -srm
grep -E "^(PRETTY_NAME|VERSION_ID)" /etc/os-release 2>/dev/null

echo
echo "===== 2. 工具链 ====="
for c in gcc g++ clang++ cmake make ninja python3 git; do
  printf "%-10s " "$c"
  if command -v "$c" >/dev/null 2>&1; then
    "$c" --version 2>&1 | head -1
  else
    echo "缺失"
  fi
done

echo
echo "===== 3. 磁盘与配额 ====="
df -h "$HOME" 2>/dev/null | tail -1
( quota -s 2>/dev/null || lfs quota -h -u "$USER" "$HOME" 2>/dev/null || echo "（无 quota 命令，跳过）" )
echo "工作目录写权限测试："
touch "$HOME/.g4_write_test" 2>/dev/null && echo "  HOME 可写" && rm -f "$HOME/.g4_write_test" || echo "  HOME 不可写！"

echo
echo "===== 4. CVMFS ====="
if [ -d /cvmfs ]; then
  ls /cvmfs 2>/dev/null | head -20
else
  echo "无 /cvmfs 挂载"
fi

echo
echo "===== 5. LHCb / LCG 环境 ====="
if [ -r /cvmfs/lhcb.cern.ch/etc/login.sh ]; then
  echo "有 /cvmfs/lhcb.cern.ch/etc/login.sh"
else
  echo "无 LHCb login.sh"
fi
printf "lb-run      : "; command -v lb-run || echo "不可用"
printf "lb-dev      : "; command -v lb-dev || echo "不可用"
if command -v lb-run >/dev/null 2>&1; then
  echo "--- lb-run --list（前 8 行）---"
  lb-run --list 2>/dev/null | head -8
fi

echo
echo "===== 6. LCG views ====="
if [ -d /cvmfs/sft.cern.ch/lcg/views ]; then
  echo "最近 10 个 view："
  ls /cvmfs/sft.cern.ch/lcg/views 2>/dev/null | tail -10
else
  echo "无 /cvmfs/sft.cern.ch/lcg/views"
fi

echo
echo "===== 7. Geant4 到底在哪 ====="
for c in geant4-config g4-config; do
  printf "PATH 里的 %-14s: " "$c"
  command -v "$c" || echo "不在 PATH"
done
for d in /cvmfs/sft.cern.ch/lcg/releases \
         /cvmfs/lhcb.cern.ch/lib/lcg/releases \
         /cvmfs/lhcb.cern.ch/lib; do
  if [ -d "$d/Geant4" ]; then
    echo "--- $d/Geant4 ---"
    ls "$d/Geant4" 2>/dev/null | tail -6
  fi
done
echo "--- 找 Geant4Config.cmake（限深度，最多 30 秒）---"
find /cvmfs/sft.cern.ch/lcg/releases -maxdepth 6 \
     -name "Geant4Config.cmake" 2>/dev/null | head -5
echo "（若上面为空，再看 Gauss 里有没有 geant4-config：）"
find /cvmfs/lhcb.cern.ch -maxdepth 8 -name "geant4-config" 2>/dev/null | head -5

echo
echo "===== 8. ROOT ====="
printf "root         : "; command -v root || echo "不在 PATH"
printf "root-config  : "; command -v root-config || echo "不在 PATH"
if command -v root-config >/dev/null 2>&1; then
  root-config --version
  root-config --features | tr ' ' '\n' | grep -E "^(roofit|dataframe|gdml|python)$" | sed 's/^/  有 /'
fi

echo
echo "===== 9. 现有 LCG view 里直接试（不改变当前 shell）====="
view=$(ls -d /cvmfs/sft.cern.ch/lcg/views/LCG_* 2>/dev/null | tail -1)
if [ -n "$view" ]; then
  echo "试用: $view"
  ( source "$view"/*/setup.sh 2>/dev/null || source "$view/setup.sh" 2>/dev/null
    printf "  geant4-config: "; command -v geant4-config && geant4-config --version
    printf "  root-config  : "; command -v root-config  && root-config --version
  ) 2>&1 | head -10
else
  echo "没有可试的 LCG view"
fi

echo
echo "===== 完 ====="
