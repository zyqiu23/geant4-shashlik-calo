# Shashlik 取样型量能器 — 能量/位置重建与粒子鉴别

Geant4 模拟 + ROOT 分析。课程「数据分析」期末大作业。

## 目标

建模一个 Shashlik 取样型量能器（铅 + 塑料闪烁体交替叠放），完成：

1. **能量重建**：簇内能量求和，并用 PS 层修正低能损失
2. **位置重建**：能量加权质心
3. **能量刻度与分辨率**：拟合 `σ(E)/E = √(α²/E + β² + γ²/E²)`
4. **粒子鉴别**：用 SPD（1 bit）+ PS（MIP 数）+ ECAL 区分 γ / e⁻ / π⁺
5. **π⁰ 质量重建**：由两个光子簇重建不变质量，给出分辨率与效率

完整的几何、重建与刻度约定见 [docs/spec.md](docs/spec.md)。

## 几何

| 层 | 材料 | 厚度 |
|---|---|---|
| SPD | C₈H₈ | 15 mm |
| 真空 | 真空 | 13 mm |
| 铅转换层 | Pb | 15 mm（2.67 X₀） |
| 真空 | 真空 | 13 mm |
| PS | C₈H₈ | 15 mm |
| ECAL | 66 × (2 mm Pb + 4 mm C₈H₈) | 396 mm（24.1 X₀） |

横向 10 × 10 阵列，cell 40.4 × 40.4 mm，总长 467 mm。探测器中心取 z = 0，
前表面在 z = −233.5 mm；粒子源距前表面 5 m。

## 环境

所有 Geant4 计算在远程服务器 `hepfarm40` 上进行（`lushan` 保留作备用）：

```bash
ssh hepfarm40
source ~/g4setup/env.sh
```

| 组件 | 版本 |
|---|---|
| Geant4 | 11.4.2（`~/g4setup/geant4-11.4.2`，自编译 370 MB） |
| ROOT | 6.40.04（系统） |
| 编译器 | GCC 14.2.1（`gcc-toolset-14`） |
| 数据 | `/cvmfs/geant4.cern.ch/share/data` |

两台机器的环境搭建与配置见 [geant4-setup/README.md](geant4-setup/README.md)。

## 构建与运行

```bash
./scripts/build.sh                              # 同步到服务器并编译
./scripts/run.sh calo/macros/run_gamma.mac g10  # 跑单个宏
NEVT=2000 ./scripts/scan.sh                     # 能量扫描（后台，可断线）
```

重建（服务器上）：

```bash
root -l -b -q 'analysis/reco.C("~/g4work/data/<tag>/gamma_10GeV.root", "~/g4work/data/<tag>")'
```

## 目录

```
├── calo/                  # Geant4 工程：几何、粒子源、能量记录
├── analysis/              # 分析宏（3×3 簇重建等）
├── scripts/               # 同步、编译、扫描、运行的驱动脚本
├── docs/spec.md           # 几何、重建、刻度与鉴别的约定
├── geant4-setup/          # 服务器环境搭建与验证
└── README.md
```

## 状态

- [x] 服务器环境（Geant4 11.4.2 自编译 + CVMFS 数据）
- [x] 探测器几何
- [x] 粒子源与能量扫描
- [x] 能量记录 → ROOT
- [x] 3×3 簇重建（能量 + 位置加权质心）
- [ ] 能量刻度
- [ ] 分辨率拟合（α/β/γ）
- [x] 粒子鉴别与 SPD 阈值优化
- [ ] π⁰ 质量重建
