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
| 铅转换层 | Pb | 15 mm（2.67 X₀） |
| PS | C₈H₈ | 15 mm |
| ECAL | 66 × (2 mm Pb + 4 mm C₈H₈) | 396 mm（24.1 X₀） |

横向 10 × 10 阵列，cell 40.4 × 40.4 mm，总长 441 mm。

## 环境

所有 Geant4 计算在远程服务器 `lushan` 上进行：

```bash
ssh lushan
source ~/g4setup/env.sh
```

| 组件 | 版本 |
|---|---|
| Geant4 | 11.4.2（`~/g4setup/geant4-11.4.2`） |
| ROOT | 6.38.04（系统） |
| 编译器 | GCC 14.2.1（`gcc-toolset-14`） |
| 数据 | `/cvmfs/geant4.cern.ch/share/data` |

搭建过程与踩坑记录见 [geant4-setup/server/README.md](geant4-setup/server/README.md)。

## 构建与运行

```bash
cd calo && mkdir -p build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j8
./calo run.mac
```

## 目录

```
├── docs/spec.md           # 几何、重建、刻度与鉴别的约定
├── calo/                  # Geant4 工程（待建）
├── geant4-setup/          # 服务器环境搭建与验证脚本
└── README.md
```

## 状态

- [x] 服务器环境（Geant4 11.4.2 自编译 + CVMFS 数据）
- [ ] 探测器几何
- [ ] 粒子源与能量扫描
- [ ] 能量/位置记录 → ROOT
- [ ] 重建与刻度
- [ ] 分辨率拟合
- [ ] 粒子鉴别
- [ ] π⁰ 质量重建
