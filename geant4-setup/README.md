# 服务器环境

本项目的 Geant4 计算在远程服务器上完成。当前主力是 **hepfarm40**，`lushan` 保留作备用。

## hepfarm40（主力）

| 项 | 值 |
|---|---|
| 系统 | AlmaLinux 9.9，192 核，1 TB 内存 |
| ROOT | 6.40.04（系统 `/usr/bin/root`） |
| 编译器 | gcc 11.5 + `gcc-toolset-13/14/15` |
| Geant4 | 11.4.2，自编译于 `~/g4setup/geant4-11.4.2`（370 MB） |
| 数据 | `/cvmfs/geant4.cern.ch/share/data`（不占本地磁盘） |
| 磁盘 | `/st0` 剩 39 TB |
| 调度 | 有 SLURM，但本账号没有 `lhcb` 账户 association，`sbatch` 提交被拒，因此直接在节点上跑（进程带 `nice 10`） |

环境脚本 `~/g4setup/env.sh`（本目录 `hepfarm40-env.sh` 是副本）：

```bash
ssh hepfarm40
source ~/g4setup/env.sh
geant4-config --version   # 11.4.2
root-config --version     # 6.40.04
```

编译 Geant4 用的最小配置（系统已装 `expat-devel`，不需要额外处理）：

```bash
cmake -S geant4-v11.4.2 -B build -DCMAKE_INSTALL_PREFIX=$HOME/g4setup/geant4-11.4.2 \
  -DCMAKE_BUILD_TYPE=Release \
  -DGEANT4_INSTALL_DATA=OFF -DGEANT4_USE_SYSTEM_CLHEP=OFF \
  -DGEANT4_USE_GDML=OFF -DGEANT4_USE_QT=OFF -DGEANT4_USE_XM=OFF \
  -DGEANT4_USE_OPENGL_X11=OFF -DGEANT4_USE_RAYTRACER_X11=OFF \
  -DGEANT4_USE_VECGEOM=OFF -DGEANT4_BUILD_MULTITHREADED=OFF \
  -DGEANT4_BUILD_EXAMPLES=ON -DGEANT4_INSTALL_EXAMPLES=ON
cmake --build build -j32 && cmake --install build
```

`-j32` 约 6 分钟。

## lushan（备用）

搭建过程与踩过的坑（CVMFS 上的 Geant4 依赖不全、`lcgenv` 是 Python 2 脚本、缺 `expat-devel`）见 [server/README.md](server/README.md)。

## 日常用法

```bash
./scripts/build.sh                      # 同步到 hepfarm40 并编译
./scripts/scan.sh                       # 按 samples.txt 跑生产
./scripts/run.sh calo/macros/run_gamma.mac g10
```

产物在服务器 `~/g4work/data/<tag>/`，`<tag>` 是提交号。
