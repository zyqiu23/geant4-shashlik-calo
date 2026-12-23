// 束斑与 PS 代理审计：
//   - 束斑 RMS 是否符合 0.01 rad 半角锥（5220 mm × 0.005 ≈ 26 mm 的均匀圆盘 RMS=26 mm）
//   - 3×3 内 PS 能量 > 1 MeV 的"已转换"代理比例随能量的变化
//     （与 conversion_check.C 的真实 convZ 分类对照，说明 PS 信号不能当转换计数器）
//
// 用法:
//   root -l -b -q 'audit_conversion.C("~/g4work/data/<tag>")'

#include "TFile.h"
#include "TTree.h"
#include "TH1D.h"
#include "TString.h"
#include "TSystem.h"

void audit_conversion(const char* dir)
{
  const int E[8] = {1, 2, 5, 10, 50, 100, 200, 300};
  printf("%6s %8s %12s %12s %12s\n", "E[GeV]", "N", "PS3x3>1MeV[%]", "x_imp RMS[mm]", "y_imp RMS[mm]");
  for (int i = 0; i < 8; ++i) {
    TString fn = TString::Format("%s/gamma_%dGeV_reco.root", dir, E[i]);
    if (gSystem->AccessPathName(fn)) continue;
    TFile f(fn);
    TTree* t = (TTree*)f.Get("reco");
    if (!t) continue;

    const double n = t->GetEntries();
    const double nconv = t->GetEntries("psE > 1");
    TH1D hx("hx", "", 200, -120, 120);
    TH1D hy("hy", "", 200, -120, 120);
    t->Draw("ximp>>hx", "", "goff");
    t->Draw("yimp>>hy", "", "goff");

    printf("%6d %8.0f %11.1f%% %12.2f %12.2f\n",
           E[i], n, 100.0 * nconv / n, hx.GetRMS(), hy.GetRMS());
  }
}
