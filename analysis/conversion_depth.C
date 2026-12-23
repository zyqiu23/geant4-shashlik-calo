// 转换深度对能量分辨率的影响：按 convZ 中位数把 1–10 GeV 光子分成“早转换 / 晚转换”
// 两组，分别拟合 3×3 可见能量的高斯宽度。
//
// 用来解释：1 GeV 测到的分辨率（9.74%）比 1/√E 拟合高约 0.75 个百分点，
// 而高能端并不差——低能端多了一个“转换位置涨落”的来源。
//
// convZ 在原始 calo 树（没有经 reco.C 复制）；E 在 *_reco.root 的 reco 树。
//
// 用法:
//   root -l -b -q 'conversion_depth.C("~/g4work/data/<tag>")'

#include "TFile.h"
#include "TTree.h"
#include "TH1D.h"
#include "TF1.h"
#include "TString.h"
#include <vector>
#include <algorithm>
#include <cmath>
#include <cstdio>

void conversion_depth(const char* dir)
{
  const int E[4] = {1, 2, 5, 10};
  printf("%5s %9s %9s %10s %10s %10s\n",
         "E[GeV]", "convZ med", "early n", "early R", "late R", "late n");
  for (int k = 0; k < 4; ++k) {
    TFile f1(TString::Format("%s/gamma_%dGeV.root", dir, E[k]));
    TTree* tc = (TTree*)f1.Get("calo");
    TFile f2(TString::Format("%s/gamma_%dGeV_reco.root", dir, E[k]));
    TTree* tr = (TTree*)f2.Get("reco");
    if (!tc || !tr) continue;

    double convZ = 0, Erec = 0;
    tc->SetBranchAddress("convZ", &convZ);
    tr->SetBranchAddress("E", &Erec);
    std::vector<double> cz, ev;
    for (Long64_t i = 0; i < tc->GetEntries(); ++i) {
      tc->GetEntry(i); tr->GetEntry(i);
      cz.push_back(convZ); ev.push_back(Erec);
    }
    std::vector<double> sorted = cz;
    std::sort(sorted.begin(), sorted.end());
    const double med = sorted[sorted.size() / 2];

    TH1D hE("hE", "", 100, 0.7 * 165.0 * E[k], 1.3 * 165.0 * E[k]);
    TH1D hL("hL", "", 100, 0.7 * 165.0 * E[k], 1.3 * 165.0 * E[k]);
    int nE = 0, nL = 0;
    for (size_t i = 0; i < cz.size(); ++i) {
      if (cz[i] < med) { hE.Fill(ev[i]); ++nE; }
      else             { hL.Fill(ev[i]); ++nL; }
    }
    double R[2] = {0, 0};
    for (int b = 0; b < 2; ++b) {
      TH1D& h = (b == 0) ? hE : hL;
      const double m = h.GetMean(), r = h.GetRMS();
      h.Fit("gaus", "Q0", "", m - 2 * r, m + 2 * r);
      TF1* g = h.GetFunction("gaus");
      if (g) R[b] = 100 * std::fabs(g->GetParameter(2)) / g->GetParameter(1);
    }
    printf("%5d %9.1f %9d %9.2f%% %9.2f%% %10d\n", E[k], med, nE, R[0], R[1], nL);
  }
}
