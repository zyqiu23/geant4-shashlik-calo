# lushan 服务器环境（备用，2026-11-29）

> 主力环境已迁到 **hepfarm40**（192 核、负载低、有 ROOT 6.40），见 [../README.md](../README.md)。
> 本文件保留 lushan 的搭建记录，作为备用方案。

本目录记录服务器 `lushan` 上为「数据分析大作业：取样型量能器」搭建的环境。
**结论：服务器已完全就绪，Mac 本地无需安装 Geant4。**

---

## 1. 现状

| 项目 | 值 |
|---|---|
| 主机 | `lushan`（SSH 免密已通） |
| 系统 | AlmaLinux 9.7, x86_64 |
| 编译器 | gcc 14.2.1（`/opt/rh/gcc-toolset-14`） |
| CMake | 3.30.5 |
| ROOT | **6.38.04**（系统自带 `/usr/bin/root`，支持 RDataFrame/RooFit） |
| Geant4 | **11.4.2**，自编译于 `~/g4setup/geant4-11.4.2`（**212 MB**） |
| Geant4 数据 | 复用 CVMFS `/cvmfs/geant4.cern.ch/share/data`（**不占本地磁盘**） |
| /home 可用空间 | 2.5 TB |

环境变量脚本：`~/g4setup/env.sh`（本目录有副本）。

```bash
source ~/g4setup/env.sh
geant4-config --version   # 11.4.2
root-config --version     # 6.38.04
```

---

## 2. 为什么没用 CVMFS 上现成的 Geant4

CVMFS 上确实有 `Geant4/11.4.2`（sft, el9-gcc13），但**依赖链不完整**，试过两条路都失败：

1. **直接用 sft 的 Geant4 11.4.2**
   - 缺 `EXPAT`（系统只有运行时，无 `expat-devel` 且无 root 权限）→ 从 RPM 解包绕过
   - 缺 `XercesC 3.3.0` → 从 CVMFS 补上
   - **卡在 `Motif`**：该 release 以 Motif/X11 可视化编译，`Geant4Config.cmake` 强制 `find_package(Motif)`，
     而 CVMFS 上 `motif 2.3.8` **没有 el9 平台**（只有 centos7）

2. **LCG 的 `*-env.sh`（lcgenv）**
   - `Geant4-env.sh` 调用 `lcgenv`，而 `lcgenv` 是 **Python 2 脚本**，服务器只有 Python 3 →
     `SyntaxError: Missing parentheses in call to 'print'`，环境根本设不起来

结论：在该镜像上"顺着 LCG 走"是死路，自编译反而最快、最可控。

---

## 3. 自编译配置（最小依赖）

```bash
cmake -S geant4-v11.4.2 -B build -DCMAKE_INSTALL_PREFIX=$HOME/g4setup/geant4-11.4.2 \
  -DCMAKE_BUILD_TYPE=Release \
  -DGEANT4_INSTALL_DATA=OFF      # 数据用 CVMFS，不下载 1.6 GB
  -DGEANT4_USE_SYSTEM_CLHEP=OFF  # 用内置 CLHEP，省掉一个依赖
  -DGEANT4_USE_GDML=OFF \
  -DGEANT4_USE_QT=OFF \
  -DGEANT4_USE_XM=OFF            # 关掉 Motif/X11，这就是 CVMFS 版本卡住的地方
  -DGEANT4_USE_OPENGL_X11=OFF \
  -DGEANT4_USE_RAYTRACER_X11=OFF \
  -DGEANT4_USE_VECGEOM=OFF \
  -DGEANT4_BUILD_MULTITHREADED=OFF \
  -DGEANT4_BUILD_EXAMPLES=ON -DGEANT4_INSTALL_EXAMPLES=ON \
  -DEXPAT_INCLUDE_DIR=$HOME/g4local/root/usr/include \
  -DEXPAT_LIBRARY=/usr/lib64/libexpat.so.1
cmake --build build -j8 && cmake --install build
```

- 源码 36 MB（从 Mac 用 scp 传过去，服务器直连 CERN 只有 ~20 KB/s）
- 编译 `-j8` 约 **14 分钟**
- 安装 **212 MB**（对比 conda 全套 4.4 GB）

## 4. expat 的补丁（必须知道）

Geant4 即使不启 GDML 也会 `find_package(EXPAT 2.5.0)`，而系统缺 `expat-devel`、又没有 root。
处理方式（已固化进 `env.sh`）：

- `dnf download expat-devel --disablerepo='*' --enablerepo=baseos,appstream` 下 RPM
- `rpm2cpio xxx.rpm | cpio -idm` 解到 `~/g4local/root/`
- 头文件拷进 `$G4BASE/include/`，`libexpat.so` 软链到 `$G4BASE/lib64/`
- `env.sh` 里导出 `CMAKE_PREFIX_PATH`，这样下游工程直接 `find_package(Geant4)` 即可

---

## 5. 已验证

| 测试 | 结果 |
|---|---|
| `exampleB1`（6 MeV γ，20 事例） | 编译 + 运行通过 |
| `exampleB4a`（**50 GeV π⁺**，200 事例） | 通过，强子簇射正常，无缺失数据集告警 |
| 输出 `B4.root` | 用 ROOT 6.38.04 读取成功，TTree 200 entries |

强子路径能跑通很关键：说明 `PhotonEvaporation6.1.2`、`G4PARTICLEXS4.2` 等退激/强子数据都正常加载。

---

## 6. 日常用法

```bash
ssh lushan
source ~/g4setup/env.sh
cd ~/g4work/你的工程 && mkdir -p build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j8
./yourApp run.mac
```

注意事项：
- 每个新 shell 都要 `source ~/g4setup/env.sh`（写进 `~/.bashrc` 也行）
- 不要用系统 gcc 11.5 编译：Geant4 是 gcc 14 编的，统一用 `gcc-toolset-14`
- CVMFS 必须处于挂载状态，否则数据路径失效
- 输出 ntuple 尽量精简，方便回传 Mac 分析
