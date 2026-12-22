// 位置重建检验：重建质心与真实入射点之差
//
// 用法:
//   root -l -b -q 'position.C("~/g4work/data/<tag>")'
//
// 注意：质心位于簇射内部（距 SPD 前表面约 142 mm @1 GeV、172 mm @10 GeV、
// 197 mm @50 GeV、224 mm @300 GeV），而 ximp 是前表面入射点。斜入射时两者相差
// theta*(zbar-z_front)，0.01 rad 下最多约 2.2 mm；这就是选做位置刻度要修正的
// 深度/S 曲线效应（raw 与 corrected 的分辨率在本宏和 position_s_curve.C 中给出）。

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
  FILE* fp = fopen(TString::Format("%s/position_results.txt", dir), "w");
  if (fp) {
    fprintf(fp, "# raw energy-weighted centroid minus true front impact\n");
    fprintf(fp, "# E_GeV N mean_x half68_x mean_y half68_y rms_x rms_y [mm]\n");
  }
  printf("%6s %8s %12s %12s %12s %12s %12s %12s\n",
         "E[GeV]", "N", "<X-x_imp>", "half68_x", "RMS_x", "<Y-y_imp>", "half68_y", "RMS_y");

  for (int i = 0; i < 8; ++i) {
    TString fn = TString::Format("%s/gamma_%dGeV_reco.root", dir, E[i]);
    if (gSystem->AccessPathName(fn)) continue;

    TFile f(fn);
    TTree* t = (TTree*)f.Get("reco");
    if (!t || !t->GetBranch("ximp")) continue;

    TH1D hx("hx", "", 400, -100, 100);
    TH1D hy("hy", "", 400, -100, 100);
    t->Draw("X-ximp>>hx", "", "goff");
    t->Draw("Y-yimp>>hy", "", "goff");

    // 稳健宽度：68% 中心区间，避免尾部影响
    double p[3] = {0.16, 0.50, 0.84}, qx[3], qy[3];
    hx.GetQuantiles(3, qx, p);
    hy.GetQuantiles(3, qy, p);

    printf("%6d %8d %12.2f %12.2f %12.2f %12.2f %12.2f %12.2f\n", E[i],
           static_cast<int>(t->GetEntries()),
           hx.GetMean(), 0.5 * (qx[2] - qx[0]),
           hx.GetRMS(),
           hy.GetMean(), 0.5 * (qy[2] - qy[0]),
           hy.GetRMS());
    if (fp) {
      fprintf(fp, "%d %d %.6f %.6f %.6f %.6f %.6f %.6f\n", E[i],
              static_cast<int>(t->GetEntries()),
              hx.GetMean(), 0.5 * (qx[2] - qx[0]),
              hy.GetMean(), 0.5 * (qy[2] - qy[0]),
              hx.GetRMS(), hy.GetRMS());
    }
  }
  if (fp) fclose(fp);
}
