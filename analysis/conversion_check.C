// 转换率检验：区分“真实转换位置”与 “PS 信号代理”的污染
//
// 背景：用 "PS 能量 > 1 MeV" 当作光子已转换的代理时，比例从 1 GeV 的约 88%
// 涨到 300 GeV 的约 99.8%，看似转换概率随能量上升。本宏用真实的转换位置 convZ
// 说明：真实 Pb 转换概率（对到达 Pb 的光子约 87%）几乎不随能量变化；上升的是
// ECAL 簇射反散射对 PS 的污染。World 为空气，5 m 飞行段另有约 1% 预转换。
//
// 新几何（含 13 mm 真空层）的层边界：
//   SPD 0–15 | 真空 15–28 | Pb 28–43 | 真空 43–56 | PS 56–71 | ECAL 71–467 mm
//
// 用法:
//   root -l -b -q 'conversion_check.C("~/g4work/data/<tag>")'
// 优先读取 gamma_<E>GeV.root，也兼容旧的 g_<E>.root。

#include "TFile.h"
#include "TTree.h"
#include "TString.h"
#include "TSystem.h"

void conversion_check(const char* dir)
{
  const int E[4] = {1, 10, 50, 300};
  // 与 CaloConstants.hh 的几何一致：探测器中心 z=0，总长 467 mm。
  // SPD [-233.5,-218.5), 真空, Pb [-205.5,-190.5), 真空,
  // PS [-177.5,-162.5), ECAL [-162.5, +233.5)。
  const double kSPDz0  = -233.5, kSPDz1  = -218.5;
  const double kPbz0   = -205.5, kPbz1   = -190.5;
  const double kPSz0   = -177.5, kPSz1   = -162.5;
  const double kECALz0 = -162.5;
  printf("%6s %9s %9s %9s %9s %9s %11s %11s %18s\n",
         "E[GeV]", "air", "SPD", "Pb", "PS", "ECAL", "Pb|reachPb", "PS>1MeV", "ECALconv&PS>1");
  for (int i = 0; i < 4; ++i) {
    TString fn = TString::Format("%s/g_%d.root", dir, E[i]);
    TString fn2 = TString::Format("%s/gamma_%dGeV.root", dir, E[i]);
    if (!gSystem->AccessPathName(fn2)) fn = fn2;
    if (gSystem->AccessPathName(fn)) continue;

    TFile f(fn);
    TTree* t = (TTree*)f.Get("calo");
    if (!t || !t->GetBranch("convZ")) continue;

    const double n     = t->GetEntries();
    const double preSPD = t->GetEntries(TString::Format("convZ < %g", kSPDz0).Data());
    const double inSPD  = t->GetEntries(TString::Format("convZ >= %g && convZ < %g", kSPDz0, kSPDz1).Data());
    const double inPb   = t->GetEntries(TString::Format("convZ >= %g && convZ < %g", kPbz0, kPbz1).Data());
    const double inPS   = t->GetEntries(TString::Format("convZ >= %g && convZ < %g", kPSz0, kPSz1).Data());
    const double inECAL = t->GetEntries(TString::Format("convZ >= %g", kECALz0).Data());
    const double reachPb = n - t->GetEntries(TString::Format("convZ < %g", kPbz0).Data());
    const double psAny = t->GetEntries("Sum$(ps) > 1");
    const double ecalPs = t->GetEntries(TString::Format("convZ >= %g && Sum$(ps) > 1", kECALz0).Data());

    printf("%6d %8.1f%% %8.1f%% %8.1f%% %8.1f%% %8.1f%% %10.1f%% %10.1f%% %17.1f%%\n",
           E[i], 100 * preSPD / n, 100 * inSPD / n, 100 * inPb / n, 100 * inPS / n,
           100 * inECAL / n, (reachPb > 0) ? 100 * inPb / reachPb : 0.0,
           100 * psAny / n, (inECAL > 0) ? 100 * ecalPs / inECAL : 0.0);
  }
}
