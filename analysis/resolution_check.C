// 诊断：对比高斯拟合的 sigma 与稳健的 68% 中心区间，
// 并给出 R*sqrt(E)，用来判断 1/sqrt(E) 规律是否成立。
//
// 用法:
//   root -l -b -q 'resolution_check.C("~/g4work/data/<tag>")'

#include "TFile.h"
#include "TTree.h"
#include "TH1D.h"
#include "TF1.h"
#include "TSystem.h"
#include "TString.h"
#include <cmath>

void resolution_check(const char* dir)
{
  const int E[8] = {1, 2, 5, 10, 50, 100, 200, 300};
  printf("%6s %10s %12s %10s %10s %9s %10s\n",
         "E[GeV]", "mu", "sigma_fit", "sigma68", "R_fit[%]", "R68[%]", "R68*sqrtE");

  for (int i = 0; i < 8; ++i) {
    TString fn = TString::Format("%s/gamma_%dGeV_reco.root", dir, E[i]);
    if (gSystem->AccessPathName(fn)) continue;

    TFile f(fn);
    TTree* t = (TTree*)f.Get("reco");
    if (!t) continue;

    TH1D h("h", "", 400, 0, 0);
    t->Draw("E>>h", "", "goff");
    const double mean = h.GetMean(), rms = h.GetRMS();

    double prob[3] = {0.16, 0.50, 0.84}, q[3];
    h.GetQuantiles(3, q, prob);
    const double s68 = 0.5 * (q[2] - q[0]);

    h.Fit("gaus", "Q0", "", mean - 2 * rms, mean + 2 * rms);
    TF1* g = h.GetFunction("gaus");
    if (!g) continue;

    const double mu = g->GetParameter(1);
    const double sg = std::fabs(g->GetParameter(2));
    printf("%6d %10.1f %12.2f %10.2f %10.2f %9.2f %10.3f\n",
           E[i], mu, sg, s68, 100 * sg / mu, 100 * s68 / q[1],
           100 * s68 / q[1] * std::sqrt(static_cast<double>(E[i])));
  }
}
