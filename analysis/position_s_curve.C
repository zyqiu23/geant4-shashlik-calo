// Optional position calibration following the S-curve + effective-depth
// method used in the reference studies (P48):
//
//   * the energy-weighted centroid is displaced towards the seed-cell centre
//     (S-curve).  In local coordinates q = (X - x_seed)/cell it is corrected
//     with  q_s = b * asinh(2 q sinh(1/(2b))), separately for x and y;
//   * the shower centroid lies at an energy-dependent effective depth L(E)
//     inside ECAL.  L(E) is fitted from the single-photon samples as
//     L(E) = L0 + L1 ln(E/GeV), using the ECAL energy-weighted depth zbar;
//   * the corrected point (x_s, y_s) on the effective plane at distance
//     F + L(E) from the source determines the photon direction.  For a
//     comparison with the front-face true impact, it is projected back to the
//     SPD front (distance 5000 mm from the source).
//
// Both L(E) and b are fitted from our own samples (1,2,5,10,50 GeV), using
// events 1-50 GeV as recommended in the reference.  The resolution table
// shows raw centroid vs corrected front position.
//
// Usage:
//   root -l -b -q 'position_s_curve.C("~/g4work/data/<tag>", "~/g4work/data/<tag>/plots")'

#include "TFile.h"
#include "TTree.h"
#include "TH1D.h"
#include "TGraph.h"
#include "TCanvas.h"
#include "TAxis.h"
#include "TLegend.h"
#include "TString.h"
#include "TSystem.h"

#include <vector>
#include <cmath>
#include <cstdio>

namespace {
constexpr double kCell    = 40.4;      // mm
constexpr double kHalf    = 4.5;
constexpr double kCell_z  = 6.0;       // mm ECAL period
constexpr double kECALz   = -162.5;    // mm ECAL front
constexpr double kSPDdist = 5000.0;    // mm source -> SPD front
constexpr double kGap     = 71.0;      // mm SPD front -> ECAL front
constexpr double kSourceZ = -5233.5;   // mm
constexpr int    kFitE[5] = {1, 2, 5, 10, 50};
constexpr int    kAllE[8] = {1, 2, 5, 10, 50, 100, 200, 300};

struct Params {
  double L0 = 0.0, L1 = 0.0;  // L(E) = L0 + L1*ln(E/GeV) [mm inside ECAL]
  double bx = 0.0, by = 0.0;
};

inline double depthL(double E, const Params& p)
{
  return p.L0 + p.L1 * std::log(E);
}

inline double sCorr(double q, double b)
{
  return b * std::asinh(2.0 * q * std::sinh(0.5 / b));
}

// Fit y = a + b*x with weights w = 1/sigma^2; x is ln(E/GeV).
bool weightedLine(const std::vector<double>& x, const std::vector<double>& y,
                  const std::vector<double>& sy, double& a, double& b,
                  double& ea, double& eb)
{
  double Sw = 0, Swx = 0, Swy = 0, Swxx = 0, Swxy = 0;
  for (size_t i = 0; i < x.size(); ++i) {
    if (sy[i] <= 0.0 || !std::isfinite(sy[i])) continue;
    const double w = 1.0 / (sy[i] * sy[i]);
    Sw += w; Swx += w * x[i]; Swy += w * y[i];
    Swxx += w * x[i] * x[i]; Swxy += w * x[i] * y[i];
  }
  const double det = Sw * Swxx - Swx * Swx;
  if (std::fabs(det) < 1e-30) return false;
  a = (Swxx * Swy - Swx * Swxy) / det;
  b = (Sw * Swxy - Swx * Swy) / det;
  ea = std::sqrt(Swxx / det);
  eb = std::sqrt(Sw / det);
  return true;
}
}

void position_s_curve(const char* dir, const char* outDir = "plots")
{
  gSystem->mkdir(outDir, kTRUE);
  Params par;

  // 1) Fit the effective depth L(E) from the ECAL energy-weighted depth zbar.
  std::vector<double> logE, meanZ, errZ;
  for (int ie = 0; ie < 5; ++ie) {
    const int E = kFitE[ie];
    TString fn = TString::Format("%s/gamma_%dGeV_reco.root", dir, E);
    if (gSystem->AccessPathName(fn)) continue;
    TFile f(fn);
    TTree* t = (TTree*)f.Get("reco");
    if (!t) continue;
    double zbar = 0.0;
    t->SetBranchAddress("zbar", &zbar);
    double s1 = 0.0, s2 = 0.0;
    Long64_t n = 0;
    for (Long64_t i = 0; i < t->GetEntries(); ++i) {
      t->GetEntry(i);
      s1 += zbar; s2 += zbar * zbar; ++n;
    }
    if (n < 10) continue;
    const double mean = s1 / n;
    const double var = std::max(0.0, s2 / n - mean * mean);
    logE.push_back(std::log((double)E));
    // zbar is the global ECAL energy-weighted depth; convert to depth inside
    // ECAL (ECAL front at kECALz).
    meanZ.push_back(mean - kECALz);
    errZ.push_back(std::sqrt(var / n));
  }
  double L0 = 0.0, L1 = 0.0, eL0 = 0.0, eL1 = 0.0;
  if (!weightedLine(logE, meanZ, errZ, L0, L1, eL0, eL1)) {
    printf("[position_s_curve] cannot fit L(E)\n");
    return;
  }
  par.L0 = L0; par.L1 = L1;
  printf("[position_s_curve] L(E) = %.3f + %.3f ln(E/GeV) mm inside ECAL\n", L0, L1);
  printf("  L(10 GeV) = %.2f mm inside ECAL (= %.2f mm from SPD front)\n",
         depthL(10.0, par), depthL(10.0, par) + kGap);

  // 2) Fit the S-curve parameter b from local centroid coordinates.  The true
  //    coordinate is propagated to the effective plane (ECAL front + L(E)).
  std::vector<double> qrx, qtx, qry, qty;
  for (int ie = 0; ie < 5; ++ie) {
    const int E = kFitE[ie];
    TString fn = TString::Format("%s/gamma_%dGeV_reco.root", dir, E);
    if (gSystem->AccessPathName(fn)) continue;
    TFile f(fn);
    TTree* t = (TTree*)f.Get("reco");
    if (!t) continue;
    double X = 0, Y = 0, ximp = 0, yimp = 0, vx = 0, vy = 0;
    int seed = 0;
    t->SetBranchAddress("X", &X);
    t->SetBranchAddress("Y", &Y);
    t->SetBranchAddress("ximp", &ximp);
    t->SetBranchAddress("yimp", &yimp);
    t->SetBranchAddress("vx", &vx);
    t->SetBranchAddress("vy", &vy);
    t->SetBranchAddress("seed", &seed);
    const double L = depthL((double)E, par);
    const double stretch = (kGap + L) / kSPDdist;
    for (Long64_t i = 0; i < t->GetEntries(); ++i) {
      t->GetEntry(i);
      const int ix = seed % 10, iy = seed / 10;
      const double xc = (ix - kHalf) * kCell;
      const double yc = (iy - kHalf) * kCell;
      const double xeff = ximp + (ximp - vx) * stretch;
      const double yeff = yimp + (yimp - vy) * stretch;
      qrx.push_back((X - xc) / kCell);
      qtx.push_back((xeff - xc) / kCell);
      qry.push_back((Y - yc) / kCell);
      qty.push_back((yeff - yc) / kCell);
    }
  }
  if (qrx.size() < 100) {
    printf("[position_s_curve] not enough events for S-curve fit\n");
    return;
  }

  double bestSx = 1e300, bestSy = 1e300, bx = par.bx, by = par.by;
  for (double b = 0.03; b <= 0.35; b += 0.0002) {
    double sx = 0.0, sy = 0.0;
    for (size_t i = 0; i < qrx.size(); ++i) {
      const double dx = qtx[i] - sCorr(qrx[i], b);
      const double dy = qty[i] - sCorr(qry[i], b);
      sx += dx * dx;
      sy += dy * dy;
    }
    if (sx < bestSx) { bestSx = sx; bx = b; }
    if (sy < bestSy) { bestSy = sy; by = b; }
  }
  par.bx = bx; par.by = by;
  printf("[position_s_curve] S-curve b_x=%.5f (q RMS %.4f), b_y=%.5f (q RMS %.4f), N=%zu\n",
         bx, std::sqrt(bestSx / qrx.size()), by, std::sqrt(bestSy / qry.size()), qrx.size());

  // 3) Evaluate raw and calibrated position residuals at the SPD front.
  struct Row { int E; double rawX, rawY, corX, corY; double rawRmsX, rawRmsY, corRmsX, corRmsY; };
  std::vector<Row> rows;
  for (int ie = 0; ie < 8; ++ie) {
    const int E = kAllE[ie];
    TString fn = TString::Format("%s/gamma_%dGeV_reco.root", dir, E);
    if (gSystem->AccessPathName(fn)) continue;
    TFile f(fn);
    TTree* t = (TTree*)f.Get("reco");
    if (!t) continue;
    double X = 0, Y = 0, ximp = 0, yimp = 0, vx = 0, vy = 0;
    int seed = 0;
    t->SetBranchAddress("X", &X); t->SetBranchAddress("Y", &Y);
    t->SetBranchAddress("ximp", &ximp); t->SetBranchAddress("yimp", &yimp);
    t->SetBranchAddress("vx", &vx); t->SetBranchAddress("vy", &vy);
    t->SetBranchAddress("seed", &seed);
    const double L = depthL((double)E, par);

    TH1D hRx("hrx", "", 400, -100, 100), hRy("hry", "", 400, -100, 100);
    TH1D hCx("hcx", "", 400, -100, 100), hCy("hcy", "", 400, -100, 100);
    for (Long64_t i = 0; i < t->GetEntries(); ++i) {
      t->GetEntry(i);
      const int ix = seed % 10, iy = seed / 10;
      const double xc = (ix - kHalf) * kCell;
      const double yc = (iy - kHalf) * kCell;
      const double qx = std::min(0.5, std::max(-0.5, (X - xc) / kCell));
      const double qy = std::min(0.5, std::max(-0.5, (Y - yc) / kCell));
      const double xS = xc + sCorr(qx, par.bx) * kCell;
      const double yS = yc + sCorr(qy, par.by) * kCell;
      // xS is on the effective plane; project it back to the SPD front.
      const double xFront = vx + (xS - vx) * kSPDdist / (kSPDdist + kGap + L);
      const double yFront = vy + (yS - vy) * kSPDdist / (kSPDdist + kGap + L);
      hRx.Fill(X - ximp);
      hRy.Fill(Y - yimp);
      hCx.Fill(xFront - ximp);
      hCy.Fill(yFront - yimp);
    }
    auto half68 = [](TH1D& h) {
      double p[3] = {0.16, 0.50, 0.84}, q[3] = {0, 0, 0};
      h.GetQuantiles(3, q, p);
      return 0.5 * (q[2] - q[0]);
    };
    Row row;
    row.E = E;
    row.rawX = half68(hRx); row.rawY = half68(hRy);
    row.corX = half68(hCx); row.corY = half68(hCy);
    row.rawRmsX = hRx.GetRMS(); row.rawRmsY = hRy.GetRMS();
    row.corRmsX = hCx.GetRMS(); row.corRmsY = hCy.GetRMS();
    rows.push_back(row);
    printf("  %4d GeV: raw (x,y) = (%.2f, %.2f) mm -> corrected (%.2f, %.2f) mm\n",
           E, row.rawX, row.rawY, row.corX, row.corY);
    printf("            RMS: raw=(%.2f, %.2f) mm -> corrected=(%.2f, %.2f) mm\n",
           row.rawRmsX, row.rawRmsY, row.corRmsX, row.corRmsY);
  }

  // Save parameters and the resolution table.
  FILE* fp = fopen(TString::Format("%s/position_params.txt", outDir), "w");
  if (fp) {
    fprintf(fp, "# S-curve + effective-depth position calibration\n");
    fprintf(fp, "# L(E) = L0 + L1*ln(E/GeV) [mm inside ECAL]\n");
    fprintf(fp, "L0 %.10g\n", par.L0);
    fprintf(fp, "L1 %.10g\n", par.L1);
    fprintf(fp, "bx %.10g\n", par.bx);
    fprintf(fp, "by %.10g\n", par.by);
    fclose(fp);
  }
  fp = fopen(TString::Format("%s/position_s_curve_results.txt", outDir), "w");
  if (fp) {
    fprintf(fp, "# E_GeV rawX_half68 rawY_half68 corX_half68 corY_half68 rawX_RMS rawY_RMS corX_RMS corY_RMS [mm]\n");
    for (const auto& r : rows)
      fprintf(fp, "%d %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f\n",
              r.E, r.rawX, r.rawY, r.corX, r.corY,
              r.rawRmsX, r.rawRmsY, r.corRmsX, r.corRmsY);
    fclose(fp);
  }

  // Resolution vs energy plot: left = core 68% half width, right = RMS.
  const int nr = (int)rows.size();
  TGraph *gRawXh = new TGraph(nr), *gRawYh = new TGraph(nr);
  TGraph *gCorXh = new TGraph(nr), *gCorYh = new TGraph(nr);
  TGraph *gRawXr = new TGraph(nr), *gRawYr = new TGraph(nr);
  TGraph *gCorXr = new TGraph(nr), *gCorYr = new TGraph(nr);
  for (int i = 0; i < nr; ++i) {
    const auto& r = rows[i];
    gRawXh->SetPoint(i, r.E, r.rawX);   gRawYh->SetPoint(i, r.E, r.rawY);
    gCorXh->SetPoint(i, r.E, r.corX);   gCorYh->SetPoint(i, r.E, r.corY);
    gRawXr->SetPoint(i, r.E, r.rawRmsX); gRawYr->SetPoint(i, r.E, r.rawRmsY);
    gCorXr->SetPoint(i, r.E, r.corRmsX); gCorYr->SetPoint(i, r.E, r.corRmsY);
  }
  auto style = [](TGraph* g, int marker, int color) {
    g->SetMarkerStyle(marker);
    g->SetMarkerColor(color);
    g->SetLineColor(color);
  };
  style(gRawXh, 24, kGray + 2); style(gRawYh, 24, kGray + 2);
  style(gCorXh, 20, kBlue);     style(gCorYh, 20, kRed);
  style(gRawXr, 24, kGray + 2); style(gRawYr, 24, kGray + 2);
  style(gCorXr, 20, kBlue);     style(gCorYr, 20, kRed);

  TCanvas c("cPosRes", "position calibration", 1250, 580);
  c.Divide(2, 1);
  auto drawPanel = [&](int pad, const char* title, TGraph* rx, TGraph* ry,
                       TGraph* cx, TGraph* cy, double ymax, const char* ytitle) {
    auto* p = c.cd(pad);
    p->SetLogx();
    rx->SetTitle(title);
    rx->SetMinimum(0.0);
    rx->SetMaximum(std::max(1.0, ymax) * 1.15);
    rx->GetYaxis()->SetTitle(ytitle);
    rx->Draw("AP");
    ry->Draw("P same"); cx->Draw("P same"); cy->Draw("P same");
    auto* leg = new TLegend(0.52, 0.66, 0.88, 0.88);
    leg->SetBorderSize(0);
    leg->AddEntry(rx, "raw centroid x", "p");
    leg->AddEntry(ry, "raw centroid y", "p");
    leg->AddEntry(cx, "corrected x", "p");
    leg->AddEntry(cy, "corrected y", "p");
    leg->Draw();
  };
  double ymaxH = 0.0, ymaxR = 0.0;
  for (const auto& r : rows) {
    ymaxH = std::max(ymaxH, std::max(std::max(r.rawX, r.rawY), std::max(r.corX, r.corY)));
    ymaxR = std::max(ymaxR, std::max(std::max(r.rawRmsX, r.rawRmsY), std::max(r.corRmsX, r.corRmsY)));
  }
  drawPanel(1, "core resolution (68% half width);E [GeV]", gRawXh, gRawYh, gCorXh, gCorYh, ymaxH, "#sigma_{pos} [mm]");
  drawPanel(2, "RMS resolution;E [GeV]", gRawXr, gRawYr, gCorXr, gCorYr, ymaxR, "#sigma_{pos} [mm]");
  c.Print(TString::Format("%s/position_s_curve.png", outDir));

  printf("[position_s_curve] wrote %s/position_params.txt and position_s_curve.png\n", outDir);
}
