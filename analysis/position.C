// 位置重建检验：重建质心与真实入射点之差
//
// 用法:
//   root -l -b -q 'position.C("~/g4work/data/<tag>")'
//
// 注意：质心位于簇射内部（约 140 mm 深），而 ximp 是探测器前表面处的入射点。
// 斜入射时两者相差 theta*(zbar-z_front)，在 0.01 rad、深度≈145 mm 下最多约 1.4 mm，
// 相对于本征分辨率（约 6 mm）很小，但报告里应当说明。

#include "TFile.h"
#include "TTree.h"
#include "TH1D.h"
#include "TF1.h"
#include "TSystem.h"
#include "TString.h"
#include <cmath>

void position(const char* dir)
{
  const int E[8] = {1, 2, 5, 10, 50, 100, 200, 300};
  printf("%6s %8s %12s %12s %12s %12s\n",
         "E[GeV]", "N", "<X-x_imp>", "sigma_x", "<Y-y_imp>", "sigma_y");

  for (int i = 0; i < 8; ++i) {
    TString fn = TString::Format("%s/gamma_%dGeV_reco.root", dir, E[i]);
    if (gSystem->AccessPathName(fn)) continue;

    TFile f(fn);
    TTree* t = (TTree*)f.Get("reco");
    if (!t || !t->GetBranch("ximp")) continue;

    TH1D hx("hx", "", 200, -60, 60);
    TH1D hy("hy", "", 200, -60, 60);
    t->Draw("X-ximp>>hx", "", "goff");
    t->Draw("Y-yimp>>hy", "", "goff");

    // 稳健宽度：68% 中心区间，避免尾部影响
    double p[3] = {0.16, 0.50, 0.84}, qx[3], qy[3];
    hx.GetQuantiles(3, qx, p);
    hy.GetQuantiles(3, qy, p);

    printf("%6d %8d %12.2f %12.2f %12.2f %12.2f\n", E[i],
           static_cast<int>(t->GetEntries()),
           qx[1], 0.5 * (qx[2] - qx[0]),
           qy[1], 0.5 * (qy[2] - qy[0]));
  }
}
