# Shashlik 取样型量能器 — 能量/位置重建与粒子鉴别

> **2026-12-24 整理**：所有大作业文件已收进本目录。
> `report/` — **书面报告**（22 页 PDF + LaTeX 源稿）；`presentation/` — 15 页 thubeamer 答辩 PDF；
> `shashlik-merged/` — 合并 boxunyu `fix/geometry-source` 后的独立副本（新几何 geom467、含 π⁰ truth 列、
> 全部重跑结果；**推荐作为最终汇报口径**）；
> `defense-prep/` — 材料对比、合并方案与质量评估；`pi0-local/` — π⁰ 本地脚本。
> `defense-prep/`、`pi0-local/`、`shashlik-merged/`、`reference/` 已加入 `.gitignore`；
> `report/` 与 `presentation/` 是提交物。未推 GitHub。
> 本 main 分支的代码仍是旧 c4216ef 几何的结果；**最终数字以 `report/` 和
> `shashlik-merged/docs/results.md` 为准**。


Geant4 模拟 + ROOT 分析。课程「数据分析」期末大作业。

## 目标

建模一个 Shashlik 取样型量能器（铅 + 塑料闪烁体交替叠放），完成：

1. **能量重建**：簇内能量求和，并用 PS 层修正低能损失
2. **位置重建**：能量加权质心
3. **能量刻度与分辨率**：拟合 `σ(E)/E = √(α²/E + β² + γ²/E²)`
4. **粒子鉴别**：用 SPD（1 bit）+ PS（MIP 数）+ ECAL 区分 γ / e⁻ / π⁺
5. **π⁰ 质量重建**：由两个光子簇重建不变质量，给出分辨率与效率

完整的几何、重建与刻度约定见 [docs/spec.md](docs/spec.md)；
**最终的方法、数字和误差讨论见 [书面报告](report/Shashlik_calo_report.pdf)** 与
[合并版结果报告](shashlik-merged/docs/results.md)（原始文本输出在 `shashlik-merged/docs/results/`）。

## 旧结果速览（c4216ef 几何，已废弃，仅存档）

> ⚠ 以下数字来自 main 分支的旧几何，**不要**在报告或答辩中引用；最终结果见上面的书面报告。

| 量 | 结果 |
|---|---|
| 能量刻度 | `E_true = 6.03970·μ + 24.27 MeV`，采样比 0.1656 |
| 能量分辨率 | 9.74% (1 GeV) → 0.68% (300 GeV)；α=0.0892√GeV，β=0.00409，γ=0 固定，χ²/ndf=1.13 |
| 位置分辨率 | ~6.5 mm（残差 68% 半宽，与能量近无关）；S 曲线修正 6.56→3.34 mm，对数加权 →1.98 mm（10 GeV） |
| 簇射纵深 | ⟨z⟩ = 141.7 (1 GeV) → 224.0 mm (300 GeV)；π⁰ 用 z=0 会使质量 +4.1 MeV |
| PID (50 GeV, 验证) | γ 96.0±0.4%，e⁻ 96.5±0.4%，π⁺ 99.7±0.1%（Ecut=7.5 GeV；SPD seed cell > 2.00 MeV） |
| π⁰ 质量 | 基准 μ=134.23±0.23，σ=8.68±0.17 MeV（6.47%）；对数加权位置 μ=134.93±0.15，σ=5.84±0.13（4.33%） |
| π⁰ 效率 | 候选 1702/2000=85.1%；truth 匹配 1599/1702=93.9%；总正确重建率 1599/2000=80.0% |

## 几何

| 层 | 材料 | 厚度 |
|---|---|---|
| SPD | C₈H₈ | 15 mm |
| 真空 | — | 13 mm |
| 铅转换层 | Pb | 15 mm（2.67 X₀） |
| 真空 | — | 13 mm |
| PS | C₈H₈ | 15 mm |
| ECAL | 66 × (2 mm Pb + 4 mm C₈H₈) | 396 mm（24.1 X₀） |

横向 10 × 10 阵列，cell 40.4 × 40.4 mm，总长 467 mm。
前表面 z=0：SPD 0–15，Pb 28–43，PS 56–71，ECAL 71–467 mm。
源点 `(0, 0, −5233.5 mm)`（距前表面 5 m）。0.01 rad 半角圆锥内按立体角均匀
（cosθ 均匀）入射；π⁰ 垂直入射。

> ⚠️ 待与老师确认：0.01 rad 是半角还是全角（按半角实现）；e/π/π⁰ 事例数文档未写（按 2000 做）；
> 源点公式 `−(5 m + L/2)` 与“离探测器表面 5 m”文字差 233.5 mm（按公式字面量取 −5233.5）。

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
NEVT=2000 ./scripts/scan.sh                     # 能量扫描（后台，可断线）→ ~/g4work/data/<commit>/
./scripts/run.sh calo/macros/run_gamma.mac g10  # 跑单个宏

# 全部分析（重建 → 刻度 → 分辨率 → PID → 位置 → 深度 → 窗口 → 形状 → 转换率）
./scripts/build.sh
ssh hepfarm40 'source ~/g4setup/env.sh && bash ~/g4work/calo/analysis/run_all.sh'
#   → ~/g4work/data/c4216ef/plots/ 下所有 txt / png（约 22 秒）

# 单独跑某个宏（在服务器 ~/g4work/calo 下）
root -l -b -q 'analysis/reco.C("~/g4work/data/c4216ef/gamma_10GeV.root", "~/g4work/data/c4216ef")'
root -l -b -q 'analysis/calib.C("~/g4work/data/c4216ef", "~/g4work/data/c4216ef/plots")'
```

### 复现 PID 的独立验证样本（种子 9001/9101/9201）

```bash
TAG=c4216ef/valid SAMPLES_FILE=scripts/samples_valid.txt ./scripts/scan.sh
```

π⁰ truth 样本（同种子 4001/4002 重跑，带 ngamma/gE1/gE2/gCos 列）：

```bash
TAG=c4216ef/pi0truth SAMPLES_FILE=scripts/samples_pi0truth.txt ./scripts/scan.sh
```

### π⁰ 分析

π⁰ 的宏按要求**不在本仓库**，在仓库外的 `../pi0-local/`（同时 `~/g4work/calo/pi0_*.C` 有副
本）。流程（在 `~/g4work/calo` 下）：

```bash
root -l -b -q 'pi0_reco.C("~/g4work/data/c4216ef/pi0truth")'
root -l -b -q 'pi0_fit.C("~/g4work/data/c4216ef/pi0truth")'
root -l -b -q 'pi0_syst.C("~/g4work/data/c4216ef/pi0truth")'
root -l -b -q 'pi0_truth.C("~/g4work/data/c4216ef/pi0truth")'
root -l -b -q 'pi0_pos.C("~/g4work/data/c4216ef/pi0truth", "~/g4work/defense")'
```

## 目录

```
├── calo/                  # Geant4 工程：几何、粒子源、能量记录（含 truth 列）
├── analysis/              # 分析宏（reco、刻度、PID、位置、深度、窗口、形状、转换率…）
│   └── run_all.sh         # 在服务器上一键重跑全部分析
├── scripts/               # 同步、编译、扫描、运行的驱动脚本；samples*.txt
├── docs/spec.md           # 几何、重建、刻度与鉴别的约定
├── docs/results.md        # 最终结果汇总（所有数字 + 误差解释）
├── docs/results/          # 宏输出的文本报告 + plots/（可直接查看）
├── geant4-setup/          # 服务器环境搭建与验证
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

- [x] 服务器环境（Geant4 11.4.2 自编译 + CVMFS 数据）
- [x] 探测器几何（含两个 13 mm 真空层，总长 467 mm）
- [x] 粒子源与能量扫描（γ 8 点 ×2000，e/π 50 GeV，π⁰ 10 GeV；验证样本）
- [x] 能量记录 → ROOT（逐 cell / 逐层 / 真值 / π⁰ truth）
- [x] 3×3 簇重建（能量 + 位置加权质心、zbar）
- [x] 能量刻度（a=6.03970, b=24.27）；线性刻度 χ² 已审（见 docs/results.md §1）
- [x] 分辨率拟合（α=0.0892√GeV, β=0.00409, χ²/ndf=1.13）
- [x] 位置重建 + S 曲线位置刻度 + 对数加权对照
- [x] 粒子鉴别与 SPD 阈值优化（训练/独立验证）
- [x] π⁰ 质量重建（在仓库外 `../pi0-local/`）
- [x] 选做/补充：3×3 vs 5×5、M2 二阶矩、转换率审计、PS 效果
- [x] 文档：spec.md、results.md、results/（原始报告）
