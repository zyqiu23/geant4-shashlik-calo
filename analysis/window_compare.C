// 3x3 vs 5x5 簇窗口对比（均从原始 calo 树现算，口径一致）
// 输出：window_compare.txt + window_compare.png
// 用法：root -l -b -q 'window_compare.C("~/g4work/data/<tag>","~/g4work/data/<tag>/plots")'
#include "TFile.h"
#include "TTree.h"
#include "TH1D.h"
#include "TF1.h"
#include "TGraphErrors.h"
#include "TCanvas.h"
#include "TLegend.h"
#include "TString.h"
#include "TSystem.h"
#include <vector>
#include <cmath>
#include <cstdio>
#include <algorithm>

namespace wc {
constexpr int kNX = 10;
constexpr double kCell = 40.4;
constexpr double kHalf = 4.5;
const int kE[] = {1, 2, 5, 10, 50, 100, 200, 300};
const int kNE = 8;

struct Res { double mu, sigma, dmu, dsigma; int n; };

Res fitPeak(TH1D* h) {
  Res r{0,0,0,0,0};
  double mean = h->GetMean();
  double lo = 0.7 * mean, hi = 1.3 * mean;
  for (int it = 0; it < 3; ++it) {
    h->Fit("gaus", "QN0", "", lo, hi);
    TF1* g0 = h->GetFunction("gaus");
    if (!g0) break;
    mean = g0->GetParameter(1);
    const double sg = std::fabs(g0->GetParameter(2));
    if (sg <= 0) break;
    lo = mean - 3 * sg; hi = mean + 3 * sg;
  }
  h->Fit("gaus", "Q0", "", lo, hi);
  TF1* g = h->GetFunction("gaus");
  if (!g) return r;
  r.mu = g->GetParameter(1); r.sigma = std::fabs(g->GetParameter(2));
  r.dmu = g->GetParError(1); r.dsigma = g->GetParError(2);
  r.n = (int)h->GetEntries();
  return r;
}

int seedOf(const std::vector<double>& e) {
  int seed = 0;
  for (int c = 1; c < kNX * kNX; ++c) {
    if (e[c] > e[seed] + 1e-12) seed = c;
    else if (std::fabs(e[c] - e[seed]) <= 1e-12 && e[c] > 0) {
      const int ix = c % kNX, iy = c / kNX, sx = seed % kNX, sy = seed / kNX;
      const double dn = std::hypot(ix - kHalf, iy - kHalf);
      const double do_ = std::hypot(sx - kHalf, sy - kHalf);
      if (dn < do_) seed = c;
    }
  }
  return seed;
}

// 返回 (energy, x, y)
void cluster(const std::vector<double>& e, int seed, int W, double& E, double& x, double& y)
{
  E = x = y = 0;
  const int ix0 = seed % kNX, iy0 = seed / kNX, h = W / 2;
  for (int dy = -h; dy <= h; ++dy) for (int dx = -h; dx <= h; ++dx) {
    const int ix = ix0 + dx, iy = iy0 + dy;
    if (ix < 0 || ix >= kNX || iy < 0 || iy >= kNX) continue;
    const int c = iy * kNX + ix;
    E += e[c];
    x += e[c] * (ix - kHalf) * kCell;
    y += e[c] * (iy - kHalf) * kCell;
  }
  if (E > 0) { x /= E; y /= E; }
}
} // namespace wc

void window_compare(const char* dir = ".", const char* outDir = ".")
{
  using namespace wc;
  FILE* fp = fopen(TString::Format("%s/window_compare.txt", outDir).Data(), "w");
  fprintf(fp, "# window  Etrue[GeV]  mu[MeV]  sigma[MeV]  sigma/mu[%%]  dmu  dsigma  "
              "mean_dx[mm]  rms_x[mm]  w68_x[mm]  rms_y[mm]  mean_frac  mean_ntot[MeV]\n");

  TGraphErrors* gRes3 = new TGraphErrors();
  TGraphErrors* gRes5 = new TGraphErrors();
  TGraphErrors* gFrac3 = new TGraphErrors();
  TGraphErrors* gFrac5 = new TGraphErrors();
  int k3 = 0, k5 = 0;

  for (int ie = 0; ie < kNE; ++ie) {
    const int Etrue = kE[ie];
    TString fn = TString::Format("%s/gamma_%dGeV.root", dir, Etrue);
    TFile f(fn);
    TTree* t = (TTree*)f.Get("calo");
    if (!t) { printf("no tree %s\n", fn.Data()); continue; }

    std::vector<double>* ps = nullptr; std::vector<double>* ecal = nullptr;
    double ximp = 0, yimp = 0;
    t->SetBranchAddress("ps", &ps); t->SetBranchAddress("ecal", &ecal);
    t->SetBranchAddress("ximp", &ximp); t->SetBranchAddress("yimp", &yimp);

    std::vector<double> E3v, E5v, dx3, dx5, dy3, dy5;
    double sumFrac3 = 0, sumFrac5 = 0, sumTot = 0;

    for (Long64_t i = 0; i < t->GetEntries(); ++i) {
      t->GetEntry(i);
      std::vector<double> e(kNX * kNX);
      double etot = 0;
      for (int c = 0; c < kNX * kNX; ++c) { e[c] = (*ps)[c] + (*ecal)[c]; etot += e[c]; }
      const int seed = seedOf(e);
      double E3, x3, y3, E5, x5, y5;
      cluster(e, seed, 3, E3, x3, y3);
      cluster(e, seed, 5, E5, x5, y5);
      E3v.push_back(E3); E5v.push_back(E5);
      dx3.push_back(x3 - ximp); dx5.push_back(x5 - ximp);
      dy3.push_back(y3 - yimp); dy5.push_back(y5 - yimp);
      sumFrac3 += E3 / etot; sumFrac5 += E5 / etot; sumTot += etot;
    }

    auto meanRms = [](const std::vector<double>& v, double& m, double& s) {
      m = 0; for (double x : v) m += x; m /= v.size();
      s = 0; for (double x : v) s += (x - m) * (x - m); s = std::sqrt(s / v.size());
    };
    double m3e, s3e, m5e, s5e;
    meanRms(E3v, m3e, s3e); meanRms(E5v, m5e, s5e);
    TH1D h3(Form("h3_%d", Etrue), ";E_{3x3} [MeV];events", 200, 0.5 * m3e, 1.5 * m3e);
    TH1D h5(Form("h5_%d", Etrue), ";E_{5x5} [MeV];events", 200, 0.5 * m5e, 1.5 * m5e);
    for (double x : E3v) h3.Fill(x);
    for (double x : E5v) h5.Fill(x);
    Res r3 = fitPeak(&h3), r5 = fitPeak(&h5);

    auto stats = [](std::vector<double>& v, double& mean, double& rms, double& w68) {
      mean = 0; for (double x : v) mean += x; mean /= v.size();
      double s2 = 0; for (double x : v) s2 += (x - mean) * (x - mean);
      rms = std::sqrt(s2 / v.size());
      std::vector<double> u = v; std::sort(u.begin(), u.end());
      w68 = 0.5 * (u[(size_t)(0.84 * (u.size() - 1))] - u[(size_t)(0.16 * (u.size() - 1))]);
    };
    double m3, rx3, w3, my3, ry3, wy3, m5, rx5, w5, my5, ry5, wy5;
    stats(dx3, m3, rx3, w3); stats(dy3, my3, ry3, wy3);
    stats(dx5, m5, rx5, w5); stats(dy5, my5, ry5, wy5);
    const int n = (int)t->GetEntries();

    fprintf(fp, "3x3 %6d %10.2f %10.2f %10.3f %8.2f %8.2f %10.2f %10.2f %10.2f %10.2f %10.4f %10.1f\n",
            Etrue, r3.mu, r3.sigma, 100 * r3.sigma / r3.mu, r3.dmu, r3.dsigma,
            m3, rx3, w3, ry3, sumFrac3 / n, sumTot / n);
    fprintf(fp, "5x5 %6d %10.2f %10.2f %10.3f %8.2f %8.2f %10.2f %10.2f %10.2f %10.2f %10.4f %10.1f\n",
            Etrue, r5.mu, r5.sigma, 100 * r5.sigma / r5.mu, r5.dmu, r5.dsigma,
            m5, rx5, w5, ry5, sumFrac5 / n, sumTot / n);

    printf("[win] %4d GeV  3x3 mu=%8.1f sig=%6.1f (%.2f%%)  RMS=%.2f mm  frac=%.4f\n",
           Etrue, r3.mu, r3.sigma, 100 * r3.sigma / r3.mu, rx3, sumFrac3 / n);
    printf("[win] %4d GeV  5x5 mu=%8.1f sig=%6.1f (%.2f%%)  RMS=%.2f mm  frac=%.4f\n",
           Etrue, r5.mu, r5.sigma, 100 * r5.sigma / r5.mu, rx5, sumFrac5 / n);

    gRes3->SetPoint(k3, Etrue, r3.sigma / r3.mu); gRes3->SetPointError(k3, 0, 0.001);
    gRes5->SetPoint(k5, Etrue, r5.sigma / r5.mu); gRes5->SetPointError(k5, 0, 0.001);
    gFrac3->SetPoint(k3, Etrue, sumFrac3 / n);
    gFrac5->SetPoint(k5, Etrue, sumFrac5 / n);
    ++k3; ++k5;
  }
  fclose(fp);

  TCanvas c("c", "window comparison", 1100, 470);
  c.Divide(2, 1);
  c.cd(1);
  gPad->SetLogx();
  gPad->SetLeftMargin(0.13); gPad->SetRightMargin(0.05);
  gPad->SetTopMargin(0.16); gPad->SetBottomMargin(0.17);
  gRes3->SetTitle("relative energy width (sigma/mu, raw);E [GeV];sigma/mu");
  gRes3->SetMarkerStyle(20); gRes3->SetLineColor(kBlack);
  gRes3->SetMarkerColor(kBlack); gRes3->SetMaximum(0.11);
  gRes3->Draw("APL");
  gRes5->SetMarkerStyle(24); gRes5->SetMarkerColor(kRed); gRes5->SetLineColor(kRed);
  gRes5->Draw("PL same");
  auto* legWin = new TLegend(0.60, 0.64, 0.88, 0.86);
  legWin->SetBorderSize(0);
  legWin->AddEntry(gRes3, "3#times3", "lp");
  legWin->AddEntry(gRes5, "5#times5", "lp");
  legWin->Draw();
  c.cd(2);
  gPad->SetLogx();
  gPad->SetLeftMargin(0.14); gPad->SetRightMargin(0.05);
  gPad->SetTopMargin(0.16); gPad->SetBottomMargin(0.17);
  gFrac3->SetTitle("3#times3 window / total visible energy;E [GeV];fraction");
  gFrac3->SetMarkerStyle(20); gFrac3->SetLineColor(kBlack);
  gFrac3->SetMinimum(0.938); gFrac3->SetMaximum(0.954);
  gFrac3->Draw("APL");
  c.Print(TString::Format("%s/window_compare.png", outDir));
  printf("[win] written %s/window_compare.txt\n", outDir);
}
