# Shashlik 取样型量能器 — Geant4 模拟与数据分析

Geant4 模拟 + ROOT 分析课程项目：10×10 Shashlik 取样型电磁量能器的几何建模、能量/位置重建、
能量刻度与分辨率、粒子鉴别（γ/e⁻/π⁺）以及 π⁰→γγ 双光子重建。

**结果报告**：[docs/results.md](docs/results.md)

**书面报告**（主工作区）：`../report/Shashlik_calo_report.pdf`（22 页，LaTeX 源同目录）

**最终答辩 PPT**（主工作区）：`../presentation/Shashlik_calo_defense.pdf`（15 页 thubeamer 版；
本目录 `report/` 保留前期 16 页版本）

**答辩 PPT**：[report/Shashlik_calo_slides.pptx](report/Shashlik_calo_slides.pptx)（PDF 同目录）

**几何/重建/刻度约定**：[docs/spec.md](docs/spec.md)

## 主要结果（最终数据标签 `geom467`）

| 项目 | 结果 |
|---|---|
| 探测器 | SPD 15 + 真空 13 + Pb 15 + 真空 13 + PS 15 + ECAL 66×(2Pb+4 闪烁体) mm，总长 467 mm；10×10×40.4 mm cell |
| 生产 | 8 个 γ 能点（1–300 GeV）×2000；50 GeV e⁻/π⁺ 各 2000；10 GeV π⁰ 10000；独立 PID 验证 3×2000 |
| 重建 | 3×3，E=PS+ECAL（计入 PS），位置用能量加权质心；ECAL 逐层深度 zbar |
| 能量刻度 | `E_true = a μ + b`（a=6.039，b=20.1 MeV；线性残差 1 GeV 约 1.2%，其余 ≤0.4%） |
| 能量分辨率 | `σ/E = √(α²/E+β²+γ²/E²)`；α≈0.081√GeV，β≈0.46%，γ≈59 MeV（10 GeV 处 2.66%） |
| 位置 | raw 68% 半宽约 6.1–6.9 mm/轴（RMS 约 5.5–6.4 mm）；选做 S 曲线 + L(E)：10 GeV 68% 6.39→1.74 mm（RMS 5.70/5.54→2.10/1.72 mm） |
| PID | E=PS+ECAL 判 π⁺；SPD seed-cell 1-bit 阈值 T=2.25 MeV；独立验证平均正确率 97.2% |
| π⁰ | 10 GeV π⁰：质量 μ≈134.9 MeV、σ≈5.7 MeV；候选重建效率 81.8%；单光子误重建 0.15% |

（精确数值、拟合误差与表格见 [docs/results.md](docs/results.md) 和 `report/tables/`。）

## 几何

| 层 | 材料 | 厚度 |
|---|---|---|
| SPD | C₈H₈ | 15 mm |
| 真空 | G4_Galactic | 13 mm |
| 铅转换层 | Pb | 15 mm（2.67 X₀） |
| 真空 | G4_Galactic | 13 mm |
| PS | C₈H₈ | 15 mm |
| ECAL | 66 × (2 mm Pb + 4 mm C₈H₈) | 396 mm（24.1 X₀） |

横向 10×10 阵列，cell 40.4 × 40.4 mm，总长 467 mm。探测器中心取 z=0，
SPD 前表面在 z=−233.5 mm，ECAL 前表面在 z=−162.5 mm；源在
`(0, 0, −5233.5) mm`（距前表面 5 m，World 内）。光子/电子/π⁺ 在 0.01 rad 半角内按
立体角均匀入射；π⁰ 垂直入射。物理列表 **FTFP_BERT**；不模拟荧光。World 为
`G4_AIR`，5 m 飞行段中约 1% 的光子会在到达 SPD 前转换（PID 的 γ 背景之一）。

## 环境（huashan 本地）

```bash
source /home/yubx/opt/g4setup/env.sh
```

| 组件 | 位置 / 版本 |
|---|---|
| Geant4 | `/home/yubx/opt/geant4-11.4.2`（11.4.2） |
| 数据 | `/cvmfs/geant4.cern.ch/share/data`（只读） |
| 编译器 | GCC 14.2.1（gcc-toolset-14） |
| CMake | 3.31.8 |
| ROOT | 6.40.04（系统） |
| 源码 | `/home/yubx/public/dataAnalysis_project/geant4-shashlik-calo` |
| 构建 | `/home/yubx/public/dataAnalysis_project/g4build` |
| 生产数据 | `/home/yubx/public/dataAnalysis_project/g4work/data/geom467` |

## 构建、生产与分析

```bash
./scripts/local_build.sh      # 编译 Geant4 可执行 -> ../g4build/calo
./scripts/local_prod.sh       # 重新生产 geom467（8+3+1 个样本，约 40 分钟）
./scripts/local_analyze.sh    # 重建 + 刻度 + 位置 + PID + pi0 + 诊断
```

旧远程驱动脚本（`scripts/build.sh`、`scan.sh`、`run.sh`）保留作历史参考；本次最终结果全部由
`local_*.sh` 在 `huashan` 本地产生。生产数据标签/commit 见 `g4work/data/geom467/info.txt`。

## 分析链

```
calo (Geant4) → calo/calo.root（100 SPD/PS/ECAL cell + 66 层 ECAL + 真值）
  → analysis/reco.C（3×3 重建，能量/质心/seed/zbar）
  → analysis/calib.C（E_true=aμ+b；α/β/γ 拟合）
  → analysis/position_s_curve.C（选做 S 曲线+L(E) 位置刻度）
  → analysis/pid.C（SPD 阈值扫描 + PS+ECAL 能量；训练/验证）
  → analysis/pi0.C（双光子重建、质量、效率、事件图）
```

辅助宏：`depth.C`/`profile_plot.C`（纵向剖面）、`ps_effect.C`（PS 作用）、
`position.C`/`position_plots.C`（原始位置分辨率/分布）、`conversion_check.C`（转换与
PS 反散射）、`spd_fake_breakdown.C`（SPD γ fake 来源分解）、`resolution_check.C`、
`audit_conversion.C`、`position_calib.C`（早期三次多项式位置刻度对照）。

## 目录

```
├── calo/                 # Geant4 工程：几何、粒子源、能量记录、ROOT 输出
├── analysis/             # ROOT 分析宏
├── scripts/              # 本地构建/生产/分析脚本（+ 旧远程脚本）
├── docs/                 # spec.md（约定）、results.md（结果报告）
├── report/               # 答辩 PPT、PDF、图表、生成脚本
├── geant4-setup/         # 环境搭建记录
└── README.md
```

## 分析宏（analysis/）

| 宏 | 做什么 |
|---|---|
| `reco.C` | 逐事例：seed、3×3 能量与质心、zbar、spdSeed/spdMax、ecalLayer（→ `*_reco.root`） |
| `calib.C` | 高斯峰 → 线性刻度 E=aμ+b → 分辨率拟合（含 5% 系统误差） |
| `resolution_audit.C` | 刻度 χ² 与分辨率拟合 χ² 的残差表；统计/系统误差对照 |
| `resolution_check.C` | 诊断：高斯 σ vs 68% 中心区间（非正式值） |
| `pid.C` | 50 GeV γ/e/π：SPD 阈值扫描、Ecut 联合优化、训练/验证混淆矩阵、PS 对照 |
| `position.C` | 位置残差（改 68% 区间半宽） |
| `position_plots.C` | 位置分布/残差图 |
| `position_calib.C` | S 曲线位置刻度（10 GeV）：6.56→3.34 mm |
| `position_extra.C` | 对半训练/检验、对数加权、束流覆盖（结论：对数加权 1.98 mm；照不到阵列边缘） |
| `depth.C` / `profile_plot.C` | 纵向剖面、⟨z⟩、最强层 |
| `ps_effect.C` | 含/不含 PS 的分辨率对照 |
| `window_compare.C` | 3×3 vs 5×5 的能量/位置/包含比 |
| `shower_shape.C` | 能量二阶矩 M2（3×3 / 5×5）、E1×1/E3×3、E3×3/E5×5 |
| `conversion_check.C` | 用 convZ 的真转换位置分类；PS>1 MeV 代理的污染 |
| `conversion_depth.C` | 按 convZ 分早/晚转换，比较能量分辨率（解释低能端） |
| `audit_conversion.C` | 束斑 RMS 与 PS 代理比例 |
| `mip_check.C` | SPD MIP（需 μ⁻ 样本，暂无新几何样本） |

## 数据结构（`calo` 树，每事例一行）

| 列 | 类型 | 含义 |
|---|---|---|
| `pdg, Etrue, vx, vy` | int/double | 初级粒子 PDG、动能 [MeV]、源点 x/y |
| `spd, ps, ecal` | vector<double>(100) | 三层逐 cell 能量 [MeV]（只统计闪烁体里的沉积） |
| `ecalLayer` | vector<double>(66) | ECAL 逐层能量 [MeV] |
| `ximp, yimp` | double | z=0 前表面的真实入射点 [mm] |
| `convZ` | double | 初级光子的终点 z [mm]（转换位置，-999 表示未记录） |
| `ngamma, gE1, gE2, gCos` | int/double | π⁰ 真值：两个 γ 的能量 [MeV]、夹角 cos（仅重跑样本有） |

**记录方式**：`SteppingAction` 每个输运步取 `GetTotalEnergyDeposit()`，只对
SPD/PS/ECAL 的闪烁体做 `AddEnergy(layer, cell, edep)` → 累加到内存中的固定数组；
**事例结束时**由 `RunAction` 的 `AddNtupleRow()` 写一条 ntuple。**不是每步写 ROOT**，
文件大小是 events×数组，而不是 steps。`SteppingAction` 另外用 trackID==1 记 `convZ`；
`TrackingAction` 在 `parentID==1 且 PDG==22` 时记 π⁰ 的两个真值光子。

## 状态

- ✅ 几何（含 13 mm 真空层、居中、World 包住 5 m 飞行段）与源
- ✅ 生产：8 个 γ 能点×2000、50 GeV e⁻/π⁺×2000、10 GeV π⁰×10000、独立验证 3×2000
- ✅ 能量/位置重建（PS 计入、能量加权质心、逐层深度）
- ✅ 能量刻度与 α/β/γ 分辨率
- ✅ 位置分布/分辨率与选做 S 曲线 + L(E) 位置刻度
- ✅ PID 与 SPD 阈值优化（独立验证）
- ✅ π⁰ 双光子重建、质量分辨率、效率、误重建率、事件图
- ✅ 答辩 PPT、结果报告与本轮代码/流程修复

---

## 合并版补充（2026-12-24，`merge/geom467`）

以 `origin/fix/geometry-source`（840a261）为基线，合入我们 main 的增量：

- **π⁰ truth 列**：`TrackingAction` + `EventAction/RunAction` 增加 `ngamma/gE1/gE2/gCos`；
  合并版重生产的 10000 个 π⁰ 主样本自带 truth，不再需要单独的重跑样本。
  `analysis/pi0_truth.C` 做真值匹配（<10% 能量匹配 70.5% of all；<30% 80.3%；候选效率
  81.76% 是另一个定义）。
- **新增分析宏**：`window_compare.C`（3×3 vs 5×5）、`shower_shape.C`（M2 二阶矩）、
  `resolution_audit.C`（读 calib.C 输出，χ²/ndf 残差表；三项拟合）、
  `position_extra.C`（对数加权/束流覆盖）、`conversion_depth.C`（早/晚转换）、`pi0_truth.C`。
- `pid.C`：加 SPD ROC（`pid_roc.png`）和 (Ecut,T) 联合扫描（重跑后仍选 7500 MeV/2.25 MeV）；
  `pi0.C`：写出 `pi0_events.csv` 供 truth 匹配；`run_all.sh`：一键全链。
- `scripts/scan.sh` 支持 `SAMPLES_FILE`；修了 `TAG` 带斜杠（geom467/valid）时 mac 临时文件名
  出错的问题（`_scan_remote.sh` 的 `tagfile`）。
- **在 hepfarm40 上重新生产 + 重跑**（同种子/同几何，逐项对上原 huashan 数字：a=6.039081,
  b=20.07298, 线性 χ²/ndf=39.75；α=0.08078, β=0.004624, γ=59.43 MeV, χ²/ndf=3.935；
  π⁰ 8176/10000, μ=134.947, σ=5.721；PID 验证 95.6/96.3/99.7%）。

hepfarm40 流程（合并版）：

```bash
./scripts/build.sh
MAXPAR=16 TAG=geom467 ./scripts/scan.sh                    # 主样本（π0 10000），约 1.8 h
TAG=geom467/valid SAMPLES_FILE=scripts/samples_valid.txt MAXPAR=3 ./scripts/scan.sh
ssh hepfarm40 'source ~/g4setup/env.sh && bash ~/g4work/calo/analysis/run_all.sh'
```

新增分析结果、χ² 审查、5×5/M2/转换深度/truth 的数字见
[docs/results.md](docs/results.md) §11；原始报告在 `docs/results/`。
