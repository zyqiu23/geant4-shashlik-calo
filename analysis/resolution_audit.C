// χ²/ndf 审查：刻度线性 + 分辨率拟合的残差表
// 用法：root -l -b -q 'resolution_audit.C("~/g4work/data/<tag>","~/g4work/data/<tag>/plots")'
#include "TFile.h"
#include "TTree.h"
#include "TH1D.h"
#include "TF1.h"
#include "TGraphErrors.h"
#include "TString.h"
#include <cmath>
#include <cstdio>
#include <vector>

namespace au {
const int kE[] = {1, 2, 5, 10, 50, 100, 200, 300};
const int kNE = 8;
constexpr double kSysRel = 0.05;

struct Pt { double E, mu, sg, dmu, dsg; };

Pt fitGaus(TTree* t, int E)
{
  double mean = 0;
  t->Draw("E>>htmp_audit(200,0,0)", "", "goff");
  mean = ((TH1D*)gDirectory->Get("htmp_audit"))->GetMean();
  TH1D h(TString::Format("hE_audit_%d", E), "", 200, 0.5 * mean, 1.5 * mean);
  t->Draw(TString::Format("E>>hE_audit_%d", E), "", "goff");
  TH1D* hh = (TH1D*)gDirectory->Get(TString::Format("hE_audit_%d", E).Data());
  double lo = 0.7 * mean, hi = 1.3 * mean;
  for (int it = 0; it < 3; ++it) {
    hh->Fit("gaus", "QN0", "", lo, hi);
    TF1* g0 = hh->GetFunction("gaus");
    if (!g0) break;
    mean = g0->GetParameter(1);
    const double s = std::fabs(g0->GetParameter(2));
    if (s <= 0) break;
    lo = mean - 3 * s; hi = mean + 3 * s;
  }
  hh->Fit("gaus", "Q0", "", lo, hi);
  TF1* g = hh->GetFunction("gaus");
  Pt p{E * 1000.0, g->GetParameter(1), std::fabs(g->GetParameter(2)),
       g->GetParError(1), g->GetParError(2)};
  return p;
}
} // namespace au

void resolution_audit(const char* dir = ".", const char* outDir = ".")
{
  using namespace au;
  std::vector<Pt> pts;
  for (int i = 0; i < kNE; ++i) {
    TString fn = TString::Format("%s/gamma_%dGeV_reco.root", dir, kE[i]);
    TFile f(fn);
    TTree* t = (TTree*)f.Get("reco");
    pts.push_back(fitGaus(t, kE[i]));
  }

  FILE* fp = fopen(TString::Format("%s/resolution_audit.txt", outDir).Data(), "w");
  fprintf(fp, "# linear calibration: Etrue = a*mu + b\n");

  // 线性刻度（x 方向带误差）— 同 calib.C 的做法
  TGraphErrors gLin(kNE);
  for (int i = 0; i < kNE; ++i) {
    gLin.SetPoint(i, pts[i].mu, pts[i].E);
    gLin.SetPointError(i, pts[i].dmu, 0);
  }
  TF1 fLin("fLin_audit", "[0]*x+[1]", 0, 400000);
  fLin.SetParameters(6.0, 0.0);
  gLin.Fit(&fLin, "Q");
  const double a = fLin.GetParameter(0), b = fLin.GetParameter(1);
  printf("[audit] linear fit: a=%.5f b=%.2f  chi2=%.2f ndf=%d chi2/ndf=%.2f\n",
         a, b, fLin.GetChisquare(), fLin.GetNDF(),
         fLin.GetChisquare() / fLin.GetNDF());

  // 二次
  TF1 fQ("fQ_audit", "[0]*x+[1]+[2]*x*x", 0, 400000);
  fQ.SetParameters(6.0, 20.0, 0.0);
  TF1 fLin2 = fLin;
  gLin.Fit(&fQ, "Q");
  printf("[audit] quadratic fit: chi2=%.2f ndf=%d chi2/ndf=%.2f  c=%.4g\n",
         fQ.GetChisquare(), fQ.GetNDF(), fQ.GetChisquare() / fQ.GetNDF(),
         fQ.GetParameter(2));

  fprintf(fp, "a %.5f  b %.2f  chi2 %.2f ndf %d\n", a, b,
          fLin.GetChisquare(), fLin.GetNDF());
  fprintf(fp, "quadratic chi2 %.2f ndf %d c %.6g\n",
          fQ.GetChisquare(), fQ.GetNDF(), fQ.GetParameter(2));

  fprintf(fp, "\n# linearity residuals (all 8 points, point errors only)\n");
  fprintf(fp, "# E[GeV]  mu[MeV]  dmu  Efit[MeV]  (Etrue-Efit)/Etrue[%%]  pull\n");
  for (int i = 0; i < kNE; ++i) {
    const double ef = a * pts[i].mu + b;
    const double rel = 100 * (pts[i].E - ef) / pts[i].E;
    const double pull = (pts[i].E - ef) / (a * pts[i].dmu);
    fprintf(fp, "%4d %10.2f %8.2f %12.2f %10.4f %10.2f\n",
            kE[i], pts[i].mu, pts[i].dmu, ef, rel, pull);
  }

  // 分辨率 (R = a sigma/(a mu + b)) 与统计/系统误差
  TGraphErrors gRes(kNE);
  double R[kNE], dRstat[kNE], dR[kNE];
  fprintf(fp, "\n# resolution: R = a*sigma/(a*mu+b);  dstat; dsys=5%%*R; total\n");
  fprintf(fp, "# E[GeV]  R[%%]  dstat[%%]  dsys[%%]  dR[%%]\n");
  for (int i = 0; i < kNE; ++i) {
    const double Ecal = a * pts[i].mu + b;
    R[i] = a * pts[i].sg / Ecal;
    dRstat[i] = R[i] * std::sqrt(std::pow(pts[i].dmu / pts[i].mu, 2) +
                                 std::pow(pts[i].dsg / pts[i].sg, 2));
    const double dsys = kSysRel * R[i];
    dR[i] = std::sqrt(dRstat[i] * dRstat[i] + dsys * dsys);
    gRes.SetPoint(i, Ecal, R[i]);
    gRes.SetPointError(i, 0, dR[i]);
    fprintf(fp, "%4d %8.4f %8.4f %8.4f %8.4f\n",
            kE[i], 100 * R[i], 100 * dRstat[i], 100 * dsys, 100 * dR[i]);
  }

  // 二项式分辨率拟合（固定 gamma=0）
  TF1 fRes("fRes_audit", "sqrt([0]*[0]/x + [1]*[1])", 500, 400000);
  fRes.SetParameters(2.8, 0.004);
  gRes.Fit(&fRes, "Q0");
  printf("[audit] resolution fit: alpha=%.4f b=%.4f (MeV units: %.3f) chi2=%.2f ndf=%d chi2/ndf=%.2f\n",
         fRes.GetParameter(0) / std::sqrt(1000.0), fRes.GetParameter(1),
         fRes.GetParameter(0), fRes.GetChisquare(), fRes.GetNDF(),
         fRes.GetChisquare() / fRes.GetNDF());

  // 只用统计误差的对照
  TGraphErrors gResStat(kNE);
  for (int i = 0; i < kNE; ++i) {
    gResStat.SetPoint(i, a * pts[i].mu + b, R[i]);
    gResStat.SetPointError(i, 0, dRstat[i]);
  }
  TF1 fResStat("fRes_stat", "sqrt([0]*[0]/x + [1]*[1])", 500, 400000);
  fResStat.SetParameters(2.8, 0.004);
  gResStat.Fit(&fResStat, "Q0");
  printf("[audit] same fit, stat-only errors: alpha=%.4f beta=%.4f chi2=%.2f ndf=%d chi2/ndf=%.2f\n",
         fResStat.GetParameter(0) / std::sqrt(1000.0), fResStat.GetParameter(1),
         fResStat.GetChisquare(), fResStat.GetNDF(),
         fResStat.GetChisquare() / fResStat.GetNDF());

  // 残差表
  fprintf(fp, "\n# resolution fit residuals (with 5%% sys)\n");
  fprintf(fp, "# E[GeV]  R[%%]  fit[%%]  diff[%%]  pull\n");
  for (int i = 0; i < kNE; ++i) {
    const double E = a * pts[i].mu + b;
    const double fm = 100 * fRes.Eval(E);
    const double pull = (R[i] - fRes.Eval(E)) / dR[i];
    fprintf(fp, "%4d %8.3f %8.3f %8.3f %8.2f\n", kE[i], 100 * R[i], fm,
            100 * R[i] - fm, pull);
  }
  fprintf(fp, "\n# resolution fit params (MeV form, gamma=0 fixed): alpha=%.5f beta=%.5f chi2=%.2f ndf=%d\n",
          fRes.GetParameter(0), fRes.GetParameter(1), fRes.GetChisquare(), fRes.GetNDF());
  fclose(fp);
  printf("[audit] wrote %s/resolution_audit.txt\n", outDir);
}
