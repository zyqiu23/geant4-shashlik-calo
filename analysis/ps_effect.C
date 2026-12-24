// PS 层是否计入对能量响应与分辨率的影响
//
// reco 树里 psE 与 ecalE 是分开存的，可以直接对比：
//   E = ecalE（不含 PS）  vs  E = ecalE + psE（含 PS，作业要求）
//
// 用法:
//   root -l -b -q 'ps_effect.C("~/g4work/data/<tag>")'

#include "TFile.h"
#include "TTree.h"
#include "TH1D.h"
#include "TF1.h"
#include "TSystem.h"
#include "TString.h"
#include <cmath>

namespace {
double FitRes(TH1D& h, double& mu, double& sg, int /*nbin*/)
{
  // Use the same robust core interval as calib.C: Q50 +/- 2.5 w68.
  double prob[3] = {0.16, 0.50, 0.84}, q[3] = {0.0, 0.0, 0.0};
  h.GetQuantiles(3, q, prob);
  const double w68 = 0.5 * (q[2] - q[0]);
  if (w68 <= 0.0) return -1.0;
  h.Fit("gaus", "Q0", "", q[1] - 2.5 * w68, q[1] + 2.5 * w68);
  TF1* g = h.GetFunction("gaus");
  if (!g) return -1;
  mu = g->GetParameter(1);
  sg = std::fabs(g->GetParameter(2));
  return (mu > 0) ? sg / mu : -1;
}
}

void ps_effect(const char* dir)
{
  const int E[8] = {1, 2, 5, 10, 50, 100, 200, 300};
  FILE* fout = fopen(TString::Format("%s/ps_effect.txt", dir), "w");
  if (fout) {
    fprintf(fout, "# E_GeV mu_withPS_MeV res_withPS mu_noPS_MeV res_noPS\n");
  }
  printf("%6s %14s %12s %14s %12s %10s\n",
         "E[GeV]", "含PS: mu[MeV]", "sigma/mu", "不含PS: mu", "sigma/mu", "分辨率差");

  for (int i = 0; i < 8; ++i) {
    TString fn = TString::Format("%s/gamma_%dGeV_reco.root", dir, E[i]);
    if (gSystem->AccessPathName(fn)) continue;

    TFile f(fn);
    TTree* t = (TTree*)f.Get("reco");
    if (!t) continue;

    TH1D hWith("hw", "", 200, 0, 0);
    t->Draw("E>>hw", "", "goff");
    double muW = 0, sgW = 0;
    const double rW = FitRes(hWith, muW, sgW, 200);

    TH1D hNo("hn", "", 200, 0, 0);
    t->Draw("ecalE>>hn", "", "goff");
    double muN = 0, sgN = 0;
    const double rN = FitRes(hNo, muN, sgN, 200);

    printf("%6d %14.1f %11.2f%% %14.1f %11.2f%% %9.1f%%\n",
           E[i], muW, 100 * rW, muN, 100 * rN, 100 * (rN / rW - 1));
    if (fout) {
      fprintf(fout, "%d %.6f %.6f %.6f %.6f\n", E[i], muW, rW, muN, rN);
    }
  }
  if (fout) fclose(fout);
}
