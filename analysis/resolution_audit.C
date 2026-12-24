// χ²/ndf 审查（读数版）：读取 calib.C 的产物，给刻度残差与分辨率拟合的残差/χ² 明细。
// 不做第二次“各自再拟合”，保证与 calib.C 的口径完全一致。
//
// 输入（先跑 analysis/calib.C）:
//   <outDir>/energy_peaks.txt   E_true_GeV mu_MeV mu_err_MeV sigma_MeV sigma_err_MeV N
//   <outDir>/calib_params.txt   a b a_err b_err linearity_chi2ndf
//   <outDir>/resolution_params.txt  alpha alpha_err beta beta_err gamma gamma_err chi2ndf
// 输出:
//   <outDir>/resolution_audit.txt
//
// 用法:
//   root -l -b -q 'resolution_audit.C("~/g4work/data/<tag>","~/g4work/data/<tag>/plots")'

#include "TFile.h"
#include "TGraphErrors.h"
#include "TF1.h"
#include "TMath.h"
#include "TString.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

namespace ra {
struct Pt { double E, mu, dmu, sig, dsig; int n; };
int n = 0;
Pt p[8];
double a = 0, b = 0, aerr = 0, berr = 0, linchi2 = 0;
double al = 0, alerr = 0, be = 0, beerr = 0, ga = 0, gaerr = 0, rchi2 = 0;
}

void resolution_audit(const char* dir = ".", const char* outDir = ".")
{
  using namespace ra;
  TString pn = TString::Format("%s/energy_peaks.txt", outDir);
  FILE* f = fopen(pn.Data(), "r");
  if (!f) { printf("[audit] 找不到 %s（先跑 calib.C）\n", pn.Data()); return; }
  char line[1024]; n = 0;
  while (fgets(line, sizeof(line), f)) {
    if (line[0] == '#' || line[0] == '\n') continue;
    Pt q; int nn = 0;
    if (sscanf(line, "%lf %lf %lf %lf %lf %d", &q.E, &q.mu, &q.dmu, &q.sig, &q.dsig, &nn) == 6 && n < 8) {
      q.E *= 1000.0;   // file stores E_true in GeV; internally use MeV
      q.n = nn; p[n++] = q;
    }
  }
  fclose(f);

  // calib_params.txt
  TString cn = TString::Format("%s/calib_params.txt", outDir);
  f = fopen(cn.Data(), "r");
  if (!f) { printf("[audit] 找不到 %s\n", cn.Data()); return; }
  while (fgets(line, sizeof(line), f)) {
    if (line[0] == '#') continue;
    char key[64]; double v; if (sscanf(line, "%63s %lf", key, &v) != 2) continue;
    if (!strcmp(key, "a")) a = v;
    else if (!strcmp(key, "b")) b = v;
    else if (!strcmp(key, "a_err")) aerr = v;
    else if (!strcmp(key, "b_err")) berr = v;
    else if (!strcmp(key, "linearity_chi2ndf")) linchi2 = v;
  }
  fclose(f);

  TString rn = TString::Format("%s/resolution_params.txt", outDir);
  f = fopen(rn.Data(), "r");
  if (f) {
    while (fgets(line, sizeof(line), f)) {
      if (line[0] == '#') continue;
      char key[64]; double v; if (sscanf(line, "%63s %lf", key, &v) != 2) continue;
      if (!strcmp(key, "alpha")) al = v;
      else if (!strcmp(key, "alpha_err")) alerr = v;
      else if (!strcmp(key, "beta")) be = v;
      else if (!strcmp(key, "beta_err")) beerr = v;
      else if (!strcmp(key, "gamma")) ga = v;
      else if (!strcmp(key, "gamma_err")) gaerr = v;
      else if (!strcmp(key, "chi2ndf")) rchi2 = v;
    }
    fclose(f);
  }

  FILE* fo = fopen(TString::Format("%s/resolution_audit.txt", outDir).Data(), "w");
  fprintf(fo, "# from calib.C outputs; NO refit of peaks\n");
  fprintf(fo, "# linear calibration E_true = a*mu + b: a=%.8g +- %.3g, b=%.8g +- %.3g MeV\n",
          a, aerr, b, berr);
  fprintf(fo, "# linearity chi2/ndf (from calib.C) %.4f (ndf=%d)\n", linchi2, n - 2);
  fprintf(fo, "# E[GeV]  mu[MeV]  dmu  Efit[MeV]  rel_resid[%%]  pull\n");
  double chi2 = 0;
  for (int i = 0; i < n; ++i) {
    const double ef = a * p[i].mu + b;
    const double rel = 100 * (p[i].E - ef) / p[i].E;
    const double pull = (p[i].E - ef) / (a * p[i].dmu);
    chi2 += pull * pull;
    fprintf(fo, "%5.1f %10.2f %8.2f %12.2f %12.3f %8.2f\n",
            p[i].E, p[i].mu, p[i].dmu, ef, rel, pull);
  }
  fprintf(fo, "# sum of pulls^2 = %.2f (ndf=%d => %.2f)\n", chi2, n - 2, chi2 / (n - 2));

  fprintf(fo, "\n# resolution R = a*sigma/(a*mu+b), stat error only; 3-parameter fit (from calib.C)\n");
  fprintf(fo, "# alpha=%.6g +- %.3g sqrt(GeV), beta=%.6g +- %.3g, gamma=%.6g +- %.3g GeV, chi2/ndf=%.4g\n",
          al, alerr, be, beerr, ga, gaerr, rchi2);
  fprintf(fo, "# E[GeV]  R[%%]  dRstat[%%]  fit[%%]  diff[%%]  pull\n");
  TGraphErrors g(n);
  for (int i = 0; i < n; ++i) {
    const double Ecal = a * p[i].mu + b;
    const double R = a * p[i].sig / Ecal;
    const double dR = R * std::sqrt(std::pow(p[i].dsig / p[i].sig, 2) +
                                    std::pow(a * p[i].dmu / Ecal, 2));
    g.SetPoint(i, p[i].E / 1000.0, R);
    g.SetPointError(i, 0, dR);
    const double E = p[i].E / 1000.0;
    const double fm = std::sqrt(al * al / E + be * be + ga * ga / (E * E));
    fprintf(fo, "%5.1f %8.3f %8.3f %8.3f %8.3f %7.2f\n",
            p[i].E / 1000.0, 100 * R, 100 * dR, 100 * fm, 100 * (R - fm), (R - fm) / dR);
  }

  // 交叉检验：用 calib_params/resolution_params 的 αβγ 直接算一次 χ²
  double chi2r = 0;
  for (int i = 0; i < n; ++i) {
    const double Ecal = a * p[i].mu + b;
    const double R = a * p[i].sig / Ecal;
    const double dR = R * std::sqrt(std::pow(p[i].dsig / p[i].sig, 2) +
                                    std::pow(a * p[i].dmu / Ecal, 2));
    const double E = p[i].E / 1000.0;
    const double fm = std::sqrt(al * al / E + be * be + ga * ga / (E * E));
    chi2r += std::pow((R - fm) / dR, 2);
  }
  fprintf(fo, "# recomputed chi2 from params = %.2f (ndf %d => %.2f; calib.C says %.4g)\n",
          chi2r, n - 3, chi2r / (n - 3), rchi2);

  // 对照：加 5% 相对系统误差后重拟合（只作展示）
  TGraphErrors gs(n);
  for (int i = 0; i < n; ++i) {
    const double Ecal = a * p[i].mu + b;
    const double R = a * p[i].sig / Ecal;
    const double dR = R * std::sqrt(std::pow(p[i].dsig / p[i].sig, 2) +
                                    std::pow(a * p[i].dmu / Ecal, 2));
    const double ds = std::sqrt(dR * dR + std::pow(0.05 * R, 2));
    gs.SetPoint(i, p[i].E / 1000.0, R); gs.SetPointError(i, 0, ds);
  }
  TF1 f3("f3_audit", "sqrt([0]*[0]/x + [1]*[1] + [2]*[2]/(x*x))", 0.5, 400);
  f3.SetParameters(al, be, ga);
  gs.Fit(&f3, "Q0");
  fprintf(fo, "# with +5%% relative sys: alpha=%.5g beta=%.5g gamma=%.5g chi2=%.2f ndf=%d\n",
          f3.GetParameter(0), f3.GetParameter(1), f3.GetParameter(2),
          f3.GetChisquare(), f3.GetNDF());
  fclose(fo);
  printf("[audit] wrote %s/resolution_audit.txt (chi2_lin=%.2f  chi2_res_from_params=%.2f)\n",
         outDir, chi2, chi2r);
}
