// 转换率检验：区分“真实转换位置”与 “PS 信号代理”的污染
//
// 背景：把 "PS 能量 > 1 MeV" 当作光子已转换的代理时，比例随能量上升（1→300 GeV），
// 看似转换概率随能量上升。主要原因不是概率变化，而是 ECAL 里才转换的簇射
// 会向上反散射进 PS。用 convZ（初级光子的终点 z）可以直接分类真实转换位置。
//
// 新几何（含 13 mm 真空层）的层边界：
//   SPD 0–15 | 真空 15–28 | Pb 28–43 | 真空 43–56 | PS 56–71 | ECAL 71–467 mm
//
// 用法:
//   root -l -b -q 'conversion_check.C("~/g4work/data/<tag>")'

#include "TFile.h"
#include "TTree.h"
#include "TString.h"
#include "TSystem.h"

void conversion_check(const char* dir)
{
  const int E[8] = {1, 2, 5, 10, 50, 100, 200, 300};
  printf("%6s %8s %8s %8s %8s %9s %12s %16s\n",
         "E[GeV]", "SPD内", "Pb内", "PS内", "ECAL内", "未转换", "PS>1MeV 总计", "ECAL转换中PS>1MeV");
  for (int i = 0; i < 8; ++i) {
    TString fn = TString::Format("%s/gamma_%dGeV.root", dir, E[i]);
    if (gSystem->AccessPathName(fn)) continue;

    TFile f(fn);
    TTree* t = (TTree*)f.Get("calo");
    if (!t || !t->GetBranch("convZ")) continue;

    const double n     = t->GetEntries();
    const double spd   = t->GetEntries("convZ>=0   && convZ<15");   // SPD
    const double lead  = t->GetEntries("convZ>=28  && convZ<43");   // 铅层
    const double ps    = t->GetEntries("convZ>=56  && convZ<71");   // PS
    const double ecal  = t->GetEntries("convZ>=71  && convZ<467");  // ECAL
    const double other = n - spd - lead - ps - ecal;                 // 未转换/其它
    const double psAny = t->GetEntries("Sum$(ps) > 1");
    const double ecalPs = t->GetEntries("convZ>=71 && convZ<467 && Sum$(ps) > 1");

    printf("%6d %7.1f%% %7.1f%% %7.1f%% %7.1f%% %8.1f%% %11.1f%% %15.1f%%\n",
           E[i], 100 * spd / n, 100 * lead / n, 100 * ps / n,
           100 * ecal / n, 100 * other / n, 100 * psAny / n,
           ecal > 0 ? 100 * ecalPs / ecal : 0.0);
  }
}
