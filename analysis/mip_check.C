// 检验 SPD 里的 MIP 能量是否接近设计值 2.6 MeV。
// 用 50 GeV μ⁻ 垂直入射，取 SPD 单通道最大值。
//
// 用法:
//   root -l -b -q 'mip_check.C("~/g4work/data/<tag>/mip/mu_50GeV.root")'

#include "TFile.h"
#include "TTree.h"
#include "TH1D.h"

void mip_check(const char* fn)
{
  TFile f(fn);
  TTree* t = (TTree*)f.Get("calo");
  if (!t) { printf("找不到 calo 树\n"); return; }

  TH1D h("h", "", 100, 0, 10);
  t->Draw("Max$(spd)>>h", "", "goff");
  printf("SPD MIP: peak = %.2f MeV, mean = %.2f MeV, RMS = %.2f MeV, N = %d\n",
         h.GetBinCenter(h.GetMaximumBin()), h.GetMean(), h.GetRMS(),
         static_cast<int>(h.GetEntries()));
}
