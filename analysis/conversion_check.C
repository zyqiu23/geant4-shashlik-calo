// 转换率检验：区分"真实转换概率"与"PS 信号代理"的污染
//
// 背景：用 "PS 能量 > 1 MeV" 当作光子已转换的代理时，比例会从 1 GeV 的 88%
// 涨到 300 GeV 的 96%，看似转换概率随能量上升。本宏用真实的转换位置 convZ
// 说明：真实转换概率几乎不随能量变化，上升的是 ECAL 簇射反散射对 PS 的污染。
//
// 需要树里有 convZ（初级光子的终点 z，单位 mm；-999 表示未记录）。
//
// 用法:
//   root -l -b -q 'conversion_check.C("~/g4work/data/<tag>/convtest")'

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
  printf("%6s %10s %10s %10s %12s %16s\n",
         "E[GeV]", "铅内转换", "SPD/PS内", "ECAL内", "PS>1MeV 总计",
         "ECAL转换者中PS>1MeV");

  for (int i = 0; i < 4; ++i) {
    TString fn = TString::Format("%s/g_%d.root", dir, E[i]);
    if (gSystem->AccessPathName(fn)) continue;

    TFile f(fn);
    TTree* t = (TTree*)f.Get("calo");
    if (!t || !t->GetBranch("convZ")) continue;

    const double n     = t->GetEntries();
    const double lead  = t->GetEntries(TString::Format("convZ>=%g && convZ<%g", kPbz0, kPbz1).Data());
    const double early = t->GetEntries(TString::Format("convZ>=%g && convZ<%g", kSPDz0, kSPDz1).Data());
    const double psLay = t->GetEntries(TString::Format("convZ>=%g && convZ<%g", kPSz0, kPSz1).Data());
    const double ecal  = t->GetEntries(TString::Format("convZ>=%g", kECALz0).Data());
    const double psAny = t->GetEntries("Sum$(ps) > 1");
    const double ecalPs = t->GetEntries(TString::Format("convZ>=%g && Sum$(ps) > 1", kECALz0).Data());

    printf("%6d %9.1f%% %9.1f%% %9.1f%% %11.1f%% %15.1f%%\n",
           E[i], 100 * lead / n, 100 * (early + psLay) / n, 100 * ecal / n,
           100 * psAny / n, (ecal > 0) ? 100 * ecalPs / ecal : 0.0);
  }
}
