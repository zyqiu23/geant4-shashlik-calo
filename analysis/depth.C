// 簇射纵深与纵向剖面
//
// 用法:
//   root -l -b -q 'depth.C("~/g4work/data/<tag>")'
//
// 输出两类信息：
//   1. 能量加权平均深度 <z> 随入射能量的变化
//   2. 各能量的纵向剖面（每层平均能量），以及能量沉积最多的层

#include "TFile.h"
#include "TTree.h"
#include "TH1D.h"
#include "TSystem.h"
#include "TString.h"
#include <vector>
#include <cmath>

void depth(const char* dir)
{
  const int E[8] = {1, 2, 5, 10, 50, 100, 200, 300};
  // 与 CaloConstants.hh 一致：探测器中心 z=0，ECAL 前表面 -162.5 mm。
  const double kECALz = -162.5, kLayerT = 6.0;
  FILE* fsum = fopen(TString::Format("%s/depth_results.txt", dir), "w");
  if (fsum) {
    fprintf(fsum, "# E_GeV N zbar_mean zbar_rms strongest_layer_z [mm]\n");
  }

  printf("%6s %8s %10s %12s %12s\n", "E[GeV]", "N", "zbar[mm]", "zbar RMS", "最强层[mm]");

  for (int i = 0; i < 8; ++i) {
    TString fn = TString::Format("%s/gamma_%dGeV_reco.root", dir, E[i]);
    if (gSystem->AccessPathName(fn)) continue;

    TFile f(fn);
    TTree* t = (TTree*)f.Get("reco");
    if (!t || !t->GetBranch("ecalLayer")) continue;

    TH1D hz("hz", "", 200, kECALz, kECALz + 66 * kLayerT);
    t->Draw("zbar>>hz", "", "goff");

    // 纵向剖面：对 ecalLayer 每个元素求平均
    std::vector<double> prof(66, 0.0);
    std::vector<double>* lay = nullptr;
    t->SetBranchAddress("ecalLayer", &lay);
    const Long64_t n = t->GetEntries();
    for (Long64_t j = 0; j < n; ++j) {
      t->GetEntry(j);
      for (int l = 0; l < 66; ++l) prof[l] += (*lay)[l];
    }
    int best = 0;
    for (int l = 1; l < 66; ++l) if (prof[l] > prof[best]) best = l;
    const double zBest = kECALz + 4.0 + best * kLayerT;

    printf("%6d %8lld %10.1f %12.2f %12.1f\n", E[i], n,
           hz.GetMean(), hz.GetRMS(), zBest);
    if (fsum) {
      fprintf(fsum, "%d %lld %.6f %.6f %.6f\n", E[i], n,
              hz.GetMean(), hz.GetRMS(), zBest);
    }

    // 剖面本身写成文本，便于画图
    TString out = TString::Format("%s/profile_%dGeV.txt", dir, E[i]);
    FILE* fp = fopen(out, "w");
    for (int l = 0; l < 66; ++l) {
      fprintf(fp, "%d %.4f %.6f\n", l, kECALz + 4.0 + l * kLayerT, prof[l] / n);
    }
    fclose(fp);
  }
  if (fsum) fclose(fsum);
}
