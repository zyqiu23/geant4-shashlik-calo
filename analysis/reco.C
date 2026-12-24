// 由逐通道 ntuple 重建簇能量与位置，输出每事例的精简 ntuple。
//
// 用法（服务器上）:
//   root -l -b -q 'reco.C("data/pilot/gamma_10GeV.root")'
//
// 规则（见 docs/spec.md）:
//   e_i = ps_i + ecal_i         （PS 必须计入，SPD 不计入能量）
//   seed = 能量最大的 cell
//   以 seed 为中心取 3×3（半径 50 mm 的圆），E = Σe_i
//   位置 = 能量加权质心

#include "TFile.h"
#include "TTree.h"
#include "TString.h"
#include <vector>
#include <cmath>
#include <cstdio>
#include <algorithm>

namespace {
constexpr int    kNX    = 10;
constexpr double kCell  = 40.4;            // mm
constexpr double kHalf  = 0.5 * (kNX - 1); // 4.5
constexpr int    kNLayer = 66;
// 与 CaloConstants.hh 一致：探测器中心 z=0，前表面 -233.5 mm，ECAL 前表面 -162.5 mm。
constexpr double kECALz  = -162.5;         // ECAL 前表面 z [mm]
constexpr double kLayerT = 6.0;            // 每层厚度 [mm]
}

void reco(const char* fn, const char* outDir = "")
{
  TFile fin(fn);
  if (fin.IsZombie()) { printf("[reco] 打不开 %s\n", fn); return; }
  TTree* tin = (TTree*)fin.Get("calo");
  if (!tin) { printf("[reco] 找不到树 calo\n"); return; }

  std::vector<double> *spd = nullptr, *ps = nullptr, *ecal = nullptr;
  std::vector<double> *ecalLayer = nullptr;
  int    pdg   = 0;
  double etrue = 0.0, vx = 0.0, vy = 0.0, ximp = 0.0, yimp = 0.0;
  tin->SetBranchAddress("spd",   &spd);
  tin->SetBranchAddress("ps",    &ps);
  tin->SetBranchAddress("ecal",  &ecal);
  tin->SetBranchAddress("pdg",   &pdg);
  tin->SetBranchAddress("Etrue", &etrue);
  tin->SetBranchAddress("vx",    &vx);
  tin->SetBranchAddress("vy",    &vy);
  if (tin->GetBranch("ecalLayer"))  tin->SetBranchAddress("ecalLayer",  &ecalLayer);
  if (tin->GetBranch("ximp"))       tin->SetBranchAddress("ximp", &ximp);
  if (tin->GetBranch("yimp"))       tin->SetBranchAddress("yimp", &yimp);

  // 输出：每事例一个条目
  TString base(fn);
  base = base(base.Last('/') + 1, base.Length());
  base.ReplaceAll(".root", "");
  TString outName = base + "_reco.root";
  if (TString(outDir) != "") outName = TString(outDir) + "/" + outName;

  TFile fout(outName, "recreate");
  TTree tout("reco", "reconstructed clusters");
  double rE = 0, rX = 0, rY = 0, rPS = 0, rEcal = 0, rSpdMax = 0, rSpdSeed = 0;
  double rZbar = 0, rEtot = 0;
  int    rNhit = 0, rSeed = -1;
  tout.Branch("E"     , &rE);
  tout.Branch("X"     , &rX);
  tout.Branch("Y"     , &rY);
  tout.Branch("Etrue" , &etrue);
  tout.Branch("pdg"   , &pdg);
  tout.Branch("psE"   , &rPS);
  tout.Branch("ecalE" , &rEcal);
  tout.Branch("spdMax", &rSpdMax);
  tout.Branch("spdSeed", &rSpdSeed);   // seed cell 自身的 SPD 能量
  tout.Branch("nhit"  , &rNhit);
  tout.Branch("seed"  , &rSeed);
  tout.Branch("vx"    , &vx);
  tout.Branch("vy"    , &vy);
  tout.Branch("ximp"  , &ximp);
  tout.Branch("yimp"  , &yimp);
  tout.Branch("zbar"  , &rZbar);   // ECAL 能量加权平均 z [mm]（全局坐标）
  tout.Branch("Etot"  , &rEtot);   // 全部 100 通道的总沉积 [MeV]
  std::vector<double> layerOut(kNLayer, 0.0);
  tout.Branch("ecalLayer", &layerOut);   // 66 层能量，用于纵向剖面

  const Long64_t n = tin->GetEntries();
  double sumE = 0, sumE2 = 0, sumX = 0, sumY = 0;
  int    nEmpty = 0;

  for (Long64_t i = 0; i < n; ++i) {
    tin->GetEntry(i);

    // 合并 PS 与 ECAL
    std::vector<double> e(kNX * kNX, 0.0);
    for (int c = 0; c < kNX * kNX; ++c) {
      e[c] = (*ps)[c] + (*ecal)[c];
    }

    // seed：能量最大；完全相等时（束流打在 4 格公共角会出现）
    // 取离阵列中心最近的一个，保证结果可复现
    int seed = 0;
    for (int c = 1; c < kNX * kNX; ++c) {
      if (e[c] > e[seed] + 1e-12) {
        seed = c;
      } else if (std::fabs(e[c] - e[seed]) <= 1e-12 && e[c] > 0) {
        const int ix = c % kNX, iy = c / kNX;
        const int sx = seed % kNX, sy = seed / kNX;
        const double dNew = std::hypot(ix - kHalf, iy - kHalf);
        const double dOld = std::hypot(sx - kHalf, sy - kHalf);
        if (dNew < dOld) seed = c;
      }
    }

    rSeed = seed;
    rE = 0; rX = 0; rY = 0; rPS = 0; rEcal = 0; rNhit = 0;
    rSpdMax = 0; rSpdSeed = 0;

    if (e[seed] > 0.0) {
      const int ix0 = seed % kNX, iy0 = seed / kNX;
      rSpdSeed = (*spd)[seed];
      for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
          const int ix = ix0 + dx, iy = iy0 + dy;
          if (ix < 0 || ix >= kNX || iy < 0 || iy >= kNX) continue;
          const int c = iy * kNX + ix;
          const double x = (ix - kHalf) * kCell;
          const double y = (iy - kHalf) * kCell;
          rE    += e[c];
          rX    += e[c] * x;
          rY    += e[c] * y;
          rPS   += (*ps)[c];
          rEcal += (*ecal)[c];
          if (e[c] > 0.0) ++rNhit;
        }
      }
      if (rE > 0.0) { rX /= rE; rY /= rE; }
      // SPD 只看 seed 所在的 3×3（1 bit 判据用的就是单 cell）
      for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
          const int ix = ix0 + dx, iy = iy0 + dy;
          if (ix < 0 || ix >= kNX || iy < 0 || iy >= kNX) continue;
          rSpdMax = std::max(rSpdMax, (*spd)[iy * kNX + ix]);
        }
      }
    } else {
      ++nEmpty;
    }

    // 簇射纵深：ECAL 逐层能量加权
    rZbar = 0.0; rEtot = 0.0;
    if (ecalLayer) {
      double sw = 0.0, swz = 0.0;
      for (int l = 0; l < kNLayer; ++l) {
        const double w = (*ecalLayer)[l];
        sw += w;
        // Energy is sampled in the 4 mm scintillator layer; its centre is
        // 4 mm after the start of the 2 mm Pb + 4 mm scintillator period.
        swz += w * (kECALz + 4.0 + l * kLayerT);
      }
      rZbar = (sw > 0) ? swz / sw : 0.0;
      for (int l = 0; l < kNLayer; ++l) layerOut[l] = (*ecalLayer)[l];
      rEtot = 0.0;
      for (int c = 0; c < kNX * kNX; ++c) rEtot += (*ps)[c] + (*ecal)[c];
    }

    sumE += rE; sumE2 += rE * rE; sumX += rX; sumY += rY;
    tout.Fill();
  }

  fout.Write();

  const double meanE = (n > 0) ? sumE / n : 0.0;
  const double rmsE  = (n > 0) ? std::sqrt(std::max(0.0, sumE2 / n - meanE * meanE)) : 0.0;
  printf("\n[reco] %-40s 事例=%lld  空事例=%d\n", base.Data(), n, nEmpty);
  printf("       <E_reco> = %.1f MeV   RMS = %.1f MeV   <E>/E_true = %.4f\n",
         meanE, rmsE, (etrue > 0) ? meanE / etrue : 0.0);
  printf("       <X> = %.3f mm   <Y> = %.3f mm\n",
         (n > 0) ? sumX / n : 0.0, (n > 0) ? sumY / n : 0.0);
  printf("       输出: %s\n", outName.Data());
}
