// Post-calibration diagnostic for the 10 GeV single-photon position sample.
// Reads gamma_10GeV_reco.root and position_params.txt; prints/store the
// S-curve residual profile and the x/y RMS tail check.
// Usage: root -l -b -q 'position_residual_check.C("<data>","<plots>")'
#include "TFile.h"
#include "TTree.h"
#include "TString.h"
#include "TSystem.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

namespace prc {
double corr(double q, double b) {
  return b * std::asinh(2.0 * q * std::sinh(0.5 / b));
}
double qtl(std::vector<double> v, double p) {
  std::sort(v.begin(), v.end());
  const double x = p * (v.size() - 1);
  const size_t i = (size_t)x;
  const double t = x - i;
  return (i + 1 < v.size()) ? v[i] * (1.0 - t) + v[i + 1] * t : v[i];
}
double rms(const std::vector<double>& v) {
  double s = 0.0;
  for (double x : v) s += x * x;
  return v.empty() ? 0.0 : std::sqrt(s / v.size());
}
}

void position_residual_check(const char* dir, const char* outDir = "plots")
{
  double L0 = 70.14969286, L1 = 14.0347503, bx = 0.1656, by = 0.1652;
  {
    FILE* fp = fopen(TString::Format("%s/position_params.txt", outDir).Data(), "r");
    if (fp) {
      char line[512];
      while (fgets(line, sizeof(line), fp)) {
        char key[32]; double v = 0.0;
        if (sscanf(line, "%31s %lf", key, &v) != 2) continue;
        if (std::strcmp(key, "L0") == 0) L0 = v;
        else if (std::strcmp(key, "L1") == 0) L1 = v;
        else if (std::strcmp(key, "bx") == 0) bx = v;
        else if (std::strcmp(key, "by") == 0) by = v;
      }
      fclose(fp);
    }
  }
  const double L = L0 + L1 * std::log(10.0);
  const double fs = 5000.0 / (5000.0 + 71.0 + L);

  TFile f(TString::Format("%s/gamma_10GeV_reco.root", dir).Data());
  TTree* t = (TTree*)f.Get("reco");
  if (!t) return;
  double X, Y, ximp, yimp, vx, vy;
  int seed;
  t->SetBranchAddress("X", &X); t->SetBranchAddress("Y", &Y);
  t->SetBranchAddress("ximp", &ximp); t->SetBranchAddress("yimp", &yimp);
  t->SetBranchAddress("seed", &seed); t->SetBranchAddress("vx", &vx); t->SetBranchAddress("vy", &vy);

  std::vector<double> rawx, rawy, cx, cy;
  std::vector<double> binRaw[10], binCor[10], binQ[10];
  double maxAbsX = 0.0; Long64_t maxIdxX = -1; int maxSeedX = -1;
  for (Long64_t i = 0; i < t->GetEntries(); ++i) {
    t->GetEntry(i);
    const int ix = seed % 10, iy = seed / 10;
    const double xc = (ix - 4.5) * 40.4, yc = (iy - 4.5) * 40.4;
    double qx = (X - xc) / 40.4, qy = (Y - yc) / 40.4;
    qx = std::max(-0.5, std::min(0.5, qx));
    qy = std::max(-0.5, std::min(0.5, qy));
    const double xS = xc + prc::corr(qx, bx) * 40.4;
    const double yS = yc + prc::corr(qy, by) * 40.4;
    const double xF = vx + (xS - vx) * fs;
    const double yF = vy + (yS - vy) * fs;
    rawx.push_back(X - ximp); rawy.push_back(Y - yimp);
    cx.push_back(xF - ximp); cy.push_back(yF - yimp);
    if (std::fabs(xF - ximp) > maxAbsX) {
      maxAbsX = std::fabs(xF - ximp); maxIdxX = i; maxSeedX = seed;
    }
    const double qt = (ximp - xc) / 40.4;
    const int b = (int)std::floor((qt + 0.5) * 10.0);
    if (b >= 0 && b < 10) {
      binQ[b].push_back(qt); binRaw[b].push_back(X - ximp);
      binCor[b].push_back(xF - ximp);
    }
  }

  FILE* fp = fopen(TString::Format("%s/position_residual_check.txt", outDir).Data(), "w");
  auto out = [&](const char* fmt, auto... args) {
    printf(fmt, args...);
    if (fp) fprintf(fp, fmt, args...);
  };
  out("N %zu  L(10GeV) %.4f mm  fs %.6f\n", cx.size(), L, fs);
  out("corrected RMS x %.3f mm  y %.3f mm\n", prc::rms(cx), prc::rms(cy));
  for (int b = 0; b < 10; ++b) {
    if (binRaw[b].size() < 20) continue;
    double mr = 0.0, mc = 0.0, mq = 0.0;
    for (double z : binRaw[b]) mr += z;
    for (double z : binCor[b]) mc += z;
    for (double z : binQ[b]) mq += z;
    mr /= binRaw[b].size(); mc /= binCor[b].size(); mq /= binQ[b].size();
    out("bin %d n %zu qmean %+.3f rawmean %+.2f correctedmean %+.2f\n",
        b, binRaw[b].size(), mq, mr, mc);
  }
  for (double cut : {3.0, 4.0, 5.0, 8.0}) {
    size_t nx = 0, ny = 0;
    double sx = 0.0, sy = 0.0;
    for (double z : cx) if (std::fabs(z) <= cut) { ++nx; sx += z * z; }
    for (double z : cy) if (std::fabs(z) <= cut) { ++ny; sy += z * z; }
    out("abs residual <= %.0f mm: x %.3f (%.2f%%)  y %.3f (%.2f%%)\n", cut,
        nx ? std::sqrt(sx / nx) : 0.0, 100.0 * nx / cx.size(),
        ny ? std::sqrt(sy / ny) : 0.0, 100.0 * ny / cy.size());
  }
  std::vector<double> tx = cx, ty = cy;
  std::sort(tx.begin(), tx.end(), [](double a, double b) { return std::fabs(a) > std::fabs(b); });
  std::sort(ty.begin(), ty.end(), [](double a, double b) { return std::fabs(a) > std::fabs(b); });
  std::vector<double> cyNoOutlier;
  for (size_t k = 0; k < cy.size(); ++k)
    if ((Long64_t)k != maxIdxX) cyNoOutlier.push_back(cy[k]);
  out("largest |x residual| %.1f mm (event %lld, seed %d); after removing it RMS x %.3f mm, y %.3f mm\n",
      tx[0], (long long)maxIdxX, maxSeedX,
      prc::rms(std::vector<double>(tx.begin() + 1, tx.end())), prc::rms(cyNoOutlier));
  out("largest |y residual| %.1f mm; after removing it RMS y %.3f mm\n",
      ty[0], prc::rms(std::vector<double>(ty.begin() + 1, ty.end())));
  if (fp) fclose(fp);
}
