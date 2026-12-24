// Energy calibration and resolution.
//
// Input: reco.C output gamma_<E>GeV_reco.root (tree "reco").
//
// Method (assignment):
//   1. for each energy point, fit a Gaussian to the core of the reconstructed
//      energy spectrum and take its mean mu;
//   2. fit E_true = a * mu + b;
//   3. using the calibrated energy, measure sigma(E)/E versus incident E and
//      fit sqrt(alpha^2/E + beta^2 + gamma^2/E^2).
//
// The core interval is chosen robustly as Q50 +/- 2.5 * w68, where
// w68 = (Q84-Q16)/2.  The linear response is fitted directly in the
// assignment form E_true = a*mu + b, with the Gaussian-mean uncertainty as
// x error.  Energies in the fit of the resolution are in GeV, so alpha is in
// sqrt(GeV), beta is dimensionless, and gamma in GeV.
//
// Usage:
//   root -l -b -q 'calib.C("~/g4work/data/<tag>", "~/g4work/data/<tag>/plots")'

#include "TFile.h"
#include "TTree.h"
#include "TH1D.h"
#include "TGraphErrors.h"
#include "TF1.h"
#include "TCanvas.h"
#include "TStyle.h"
#include "TSystem.h"
#include "TString.h"

#include <vector>
#include <cmath>
#include <cstdio>
#include <algorithm>

namespace {
const int kEnergies[] = {1, 2, 5, 10, 50, 100, 200, 300};
const int kNEnergy = sizeof(kEnergies) / sizeof(kEnergies[0]);

struct Point {
  double Etrue;      // MeV
  double mu;         // MeV, Gaussian mean
  double sigma;      // MeV, Gaussian sigma
  double sigmaMu;    // MeV
  double sigmaSigma; // MeV
  double n;
};
}

void calib(const char* dir = ".", const char* outDir = "plots")
{
  gStyle->SetOptFit(1);
  gStyle->SetOptStat(0);
  gSystem->mkdir(outDir, kTRUE);

  std::vector<Point> pts;
  FILE* fpeak = fopen(TString::Format("%s/energy_peaks.txt", outDir), "w");
  if (fpeak) {
    fprintf(fpeak, "# E_true_GeV mu_MeV mu_err_MeV sigma_MeV sigma_err_MeV N\n");
  }

  for (int i = 0; i < kNEnergy; ++i) {
    const int E = kEnergies[i];
    TString fn = TString::Format("%s/gamma_%dGeV_reco.root", dir, E);
    if (gSystem->AccessPathName(fn)) continue;

    TFile f(fn);
    TTree* t = (TTree*)f.Get("reco");
    if (!t) continue;

    // A wide histogram only to get robust quantiles of the energy spectrum.
    TString rawName = TString::Format("hraw_%d", E);
    t->Draw(TString::Format("E>>%s(200,0,0)", rawName.Data()), "", "goff");
    TH1D* hraw = (TH1D*)gDirectory->Get(rawName);
    if (!hraw) continue;

    double prob[3] = {0.16, 0.50, 0.84};
    double q[3] = {0.0, 0.0, 0.0};
    hraw->GetQuantiles(3, q, prob);
    const double w68 = 0.5 * (q[2] - q[0]);
    if (w68 <= 0.0) {
      printf("[calib] %d GeV: invalid quantiles\n", E);
      continue;
    }
    const double lo = q[1] - 2.5 * w68;
    const double hi = q[1] + 2.5 * w68;

    // Fit the core with a Gaussian.  The histogram is created explicitly so
    // that the fit range has enough bins at every energy.
    TString fitName = TString::Format("hfit_%d", E);
    TH1D hfit(fitName, TString::Format("%d GeV;E_{reco} [MeV];events", E),
              100, lo, hi);
    t->Draw(TString::Format("E>>%s", fitName.Data()), "", "goff");
    hfit.Fit("gaus", "Q0");
    TF1* fg = hfit.GetFunction("gaus");
    if (!fg) {
      printf("[calib] %d GeV: Gaussian fit failed\n", E);
      continue;
    }

    Point p;
    p.Etrue = E * 1000.0;
    p.mu = fg->GetParameter(1);
    p.sigma = std::fabs(fg->GetParameter(2));
    p.sigmaMu = fg->GetParError(1);
    p.sigmaSigma = fg->GetParError(2);
    p.n = hfit.GetEntries();
    if (p.sigma <= 0.0) {
      printf("[calib] %d GeV: non-positive sigma\n", E);
      continue;
    }
    pts.push_back(p);
    if (fpeak) {
      fprintf(fpeak, "%d %.8g %.8g %.8g %.8g %.0f\n",
              E, p.mu, p.sigmaMu, p.sigma, p.sigmaSigma, p.n);
    }

    printf("[calib] %4d GeV: mu=%9.2f +- %.2f MeV  sigma=%7.2f +- %.2f MeV  sigma/mu=%6.3f%%  N=%.0f\n",
           E, p.mu, p.sigmaMu, p.sigma, p.sigmaSigma,
           100.0 * p.sigma / p.mu, p.n);

    // Core distribution with the fit (for the report).
    TCanvas cE(TString::Format("cE_%d", E), "energy peak", 800, 600);
    cE.SetLogy();
    hfit.SetLineWidth(2);
    hfit.SetTitle(TString::Format("%d GeV;E_{reco} [MeV];events", E));
    hfit.Draw("hist");
    fg->Draw("same");
    TString png = TString::Format("%s/energy_%dGeV.png", outDir, E);
    cE.Print(png);
  }

  if (pts.size() < 2) {
    if (fpeak) fclose(fpeak);
    printf("[calib] fewer than two valid energy points; cannot calibrate\n");
    return;
  }
  if (fpeak) fclose(fpeak);

  const int n = pts.size();

  // Calibration curve in the assignment orientation E_true = a*mu + b.
  // The measured mu carries the fit uncertainty (x errors).
  TGraphErrors gCal(n);
  for (int i = 0; i < n; ++i) {
    gCal.SetPoint(i, pts[i].mu, pts[i].Etrue);
    gCal.SetPointError(i, pts[i].sigmaMu, 0.0);
  }
  gCal.SetTitle("energy calibration (E_{true} = a#mu + b);E_{reco} [MeV];E_{true} [MeV]");
  gCal.SetMarkerStyle(20);
  auto* fline = new TF1("fline", "[0]*x+[1]", 0, 400000);
  fline->SetParNames("a", "b");
  fline->SetParameters(6.0, 0.0);
  gCal.Fit(fline, "Q");
  const double a = fline->GetParameter(0);
  const double b = fline->GetParameter(1);
  const double aErr = fline->GetParError(0);
  const double bErr = fline->GetParError(1);
  const double linChi2ndf = fline->GetChisquare() / std::max(1.0, (double)fline->GetNDF());
  if (a <= 0.0) {
    printf("[calib] invalid calibration slope a=%.6g\n", a);
    return;
  }
  printf("\n[calib] assignment fit: E_true = %.8f * mu + %.5f MeV (a_err=%.6g)\n",
         a, b, aErr);
  printf("[calib] linearity chi2/ndf=%.2f; residuals (E_true - fit)/E_true:\n", linChi2ndf);
  for (int i = 0; i < n; ++i) {
    const double pred = a * pts[i].mu + b;
    printf("  %4.0f GeV: %+.3f%%\n", pts[i].Etrue / 1000.0,
           100.0 * (pts[i].Etrue - pred) / pts[i].Etrue);
  }

  FILE* fpar = fopen(TString::Format("%s/calib_params.txt", outDir), "w");
  if (fpar) {
    fprintf(fpar, "# Energies in MeV\n");
    fprintf(fpar, "# E_true = a * E_reco + b\n");
    fprintf(fpar, "a %.10g\n", a);
    fprintf(fpar, "b %.10g\n", b);
    fprintf(fpar, "a_err %.10g\n", aErr);
    fprintf(fpar, "b_err %.10g\n", bErr);
    fprintf(fpar, "linearity_chi2ndf %.10g\n", linChi2ndf);
    fclose(fpar);
  }

  TCanvas cLin("cLin", "energy calibration", 800, 600);
  gCal.Draw("AP");
  fline->SetLineColor(kRed);
  fline->Draw("same");
  cLin.Print(TString::Format("%s/linearity.png", outDir));

  // Resolution vs incident energy using the calibrated scale.
  TGraphErrors gRes;
  int k = 0;
  for (int i = 0; i < n; ++i) {
    const double muCal = a * pts[i].mu + b;
    const double sigmaCal = std::fabs(a) * pts[i].sigma;
    if (muCal <= 0.0) continue;

    const double R = sigmaCal / muCal;
    const double dStat = R * std::sqrt(
        std::pow(pts[i].sigmaSigma / pts[i].sigma, 2) +
        std::pow(a * pts[i].sigmaMu / muCal, 2));

    gRes.SetPoint(k, pts[i].Etrue / 1000.0, R);
    gRes.SetPointError(k, 0.0, dStat);
    ++k;
  }
  gRes.SetTitle("energy resolution;E_{true} [GeV];#sigma(E)/E");
  gRes.SetMarkerStyle(20);

  auto* fFree = new TF1("fFree",
                         "sqrt([0]*[0]/x + [1]*[1] + [2]*[2]/(x*x))",
                         0.5, 400.0);
  fFree->SetParameters(0.08, 0.005, 0.06);
  fFree->SetParNames("alpha", "beta", "gamma");
  fFree->SetParLimits(0, 0.0, 1.0);
  fFree->SetParLimits(1, 0.0, 0.1);
  fFree->SetParLimits(2, 0.0, 1.0);
  gRes.Fit(fFree, "Q0");
  const double chi2ndf = fFree->GetChisquare() /
                         std::max(1.0, (double)fFree->GetNDF());
  printf("[calib] three-parameter fit: alpha=%.5f+-%.5f sqrt(GeV), "
         "beta=%.5f+-%.5f, gamma=%.5f+-%.5f GeV, chi2/ndf=%.2f\n",
         fFree->GetParameter(0), fFree->GetParError(0),
         fFree->GetParameter(1), fFree->GetParError(1),
         fFree->GetParameter(2), fFree->GetParError(2),
         chi2ndf);

  FILE* fres = fopen(TString::Format("%s/resolution_params.txt", outDir), "w");
  if (fres) {
    fprintf(fres, "# sigma(E)/E = sqrt(alpha^2/E + beta^2 + gamma^2/E^2)\n");
    fprintf(fres, "# E in GeV; alpha in sqrt(GeV), beta dimensionless, gamma in GeV\n");
    fprintf(fres, "alpha %.10g\n", fFree->GetParameter(0));
    fprintf(fres, "alpha_err %.10g\n", fFree->GetParError(0));
    fprintf(fres, "beta %.10g\n", fFree->GetParameter(1));
    fprintf(fres, "beta_err %.10g\n", fFree->GetParError(1));
    fprintf(fres, "gamma %.10g\n", fFree->GetParameter(2));
    fprintf(fres, "gamma_err %.10g\n", fFree->GetParError(2));
    fprintf(fres, "chi2ndf %.10g\n", chi2ndf);
    fclose(fres);
  }

  TCanvas cRes("cRes", "energy resolution", 800, 600);
  gRes.Draw("AP");
  fFree->Draw("same");
  cRes.SetLogx();
  cRes.Print(TString::Format("%s/resolution.png", outDir));
}
