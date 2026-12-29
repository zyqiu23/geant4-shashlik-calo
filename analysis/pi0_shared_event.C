// Display a 10 GeV pi0 event whose two 3x3 windows share cells.
//
// Input : pi0_10GeV.root (calo tree) + plots/{calib_params,position_params}.txt
// Output: pi0_event_shared.png
//
// Usage:
//   root -l -b -q 'pi0_shared_event.C("/path/to/data","plots")'
// Optional third argument: event index to force.

#include "TFile.h"
#include "TTree.h"
#include "TH2D.h"
#include "TCanvas.h"
#include "TStyle.h"
#include "TBox.h"
#include "TMarker.h"
#include "TText.h"
#include "TLatex.h"
#include "TString.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

namespace {
constexpr int kN = 10;
constexpr double kCell = 40.4;
constexpr double kHalf = 0.5 * (kN - 1);
constexpr double kECALz = -162.5;
constexpr double kSourceZ = -5233.5;

struct Peak { int ix, iy; double e; };
struct Cluster {
  double raw = 0.0;
  double x = 0.0, y = 0.0;
  int ix = -1, iy = -1;
};
struct PosParams { double L0 = 0, L1 = 0, bx = 0, by = 0; bool ok = false; };

void addCell(Cluster& c, int ix, int iy, double e)
{
  const double x = (ix - kHalf) * kCell;
  const double y = (iy - kHalf) * kCell;
  c.raw += e;
  c.x += e * x;
  c.y += e * y;
}

bool findTwoClusters(const double e[kN][kN], Cluster& c1, Cluster& c2)
{
  std::vector<Peak> peaks;
  for (int iy = 0; iy < kN; ++iy) {
    for (int ix = 0; ix < kN; ++ix) {
      const double v = e[iy][ix];
      if (v <= 0.0) continue;
      bool isPeak = true;
      for (int dy = -1; dy <= 1 && isPeak; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
          if (dx == 0 && dy == 0) continue;
          const int ny = iy + dy, nx = ix + dx;
          if (ny < 0 || ny >= kN || nx < 0 || nx >= kN) continue;
          const double vn = e[ny][nx];
          if (vn > v || (vn == v && (ny * kN + nx) < (iy * kN + ix))) {
            isPeak = false;
            break;
          }
        }
      }
      if (isPeak) peaks.push_back({ix, iy, v});
    }
  }
  if (peaks.size() < 2) return false;
  std::sort(peaks.begin(), peaks.end(), [](const Peak& a, const Peak& b) {
    if (a.e != b.e) return a.e > b.e;
    return (a.iy * kN + a.ix) < (b.iy * kN + b.ix);
  });
  const Peak s1 = peaks[0], s2 = peaks[1];
  c1 = Cluster(); c2 = Cluster();
  c1.ix = s1.ix; c1.iy = s1.iy;
  c2.ix = s2.ix; c2.iy = s2.iy;
  for (int iy = 0; iy < kN; ++iy) {
    for (int ix = 0; ix < kN; ++ix) {
      const double v = e[iy][ix];
      if (v <= 0.0) continue;
      const bool in1 = std::abs(ix - s1.ix) <= 1 && std::abs(iy - s1.iy) <= 1;
      const bool in2 = std::abs(ix - s2.ix) <= 1 && std::abs(iy - s2.iy) <= 1;
      if (!in1 && !in2) continue;
      if (in1 && !in2) addCell(c1, ix, iy, v);
      else if (in2 && !in1) addCell(c2, ix, iy, v);
      else {
        const double d1 = std::pow(ix - s1.ix, 2) + std::pow(iy - s1.iy, 2);
        const double d2 = std::pow(ix - s2.ix, 2) + std::pow(iy - s2.iy, 2);
        if (d1 < d2) addCell(c1, ix, iy, v);
        else if (d2 < d1) addCell(c2, ix, iy, v);
        else {
          const double w1 = s1.e / (s1.e + s2.e);
          addCell(c1, ix, iy, v * w1);
          addCell(c2, ix, iy, v * (1.0 - w1));
        }
      }
    }
  }
  if (c1.raw <= 0.0 || c2.raw <= 0.0) return false;
  c1.x /= c1.raw; c1.y /= c1.raw;
  c2.x /= c2.raw; c2.y /= c2.raw;
  return true;
}

bool readCalibration(const char* fn, double& a, double& b)
{
  FILE* fp = fopen(fn, "r");
  if (!fp) return false;
  bool ha = false, hb = false;
  char line[512];
  while (fgets(line, sizeof(line), fp)) {
    if (line[0] == '#') continue;
    char key[32]; double v = 0.0;
    if (sscanf(line, "%31s %lf", key, &v) != 2) continue;
    if (strcmp(key, "a") == 0) { a = v; ha = true; }
    if (strcmp(key, "b") == 0) { b = v; hb = true; }
  }
  fclose(fp);
  return ha && hb;
}

bool readPosParams(const char* fn, PosParams& p)
{
  FILE* fp = fopen(fn, "r");
  if (!fp) return false;
  bool h0 = false, h1 = false, hx = false, hy = false;
  char line[512];
  while (fgets(line, sizeof(line), fp)) {
    if (line[0] == '#') continue;
    char key[32]; double v = 0.0;
    if (sscanf(line, "%31s %lf", key, &v) != 2) continue;
    if (strcmp(key, "L0") == 0) { p.L0 = v; h0 = true; }
    else if (strcmp(key, "L1") == 0) { p.L1 = v; h1 = true; }
    else if (strcmp(key, "bx") == 0) { p.bx = v; hx = true; }
    else if (strcmp(key, "by") == 0) { p.by = v; hy = true; }
  }
  fclose(fp);
  p.ok = h0 && h1 && hx && hy;
  return p.ok;
}

double depthL(double EGeV, const PosParams& p)
{
  const double e = std::min(50.0, std::max(0.5, EGeV));
  return p.L0 + p.L1 * std::log(e);
}
double sCorr(double q, double b)
{
  return b * std::asinh(2.0 * q * std::sinh(0.5 / b));
}
double clampQ(double q) { return std::min(0.5, std::max(-0.5, q)); }

int sharedCells(int ix1, int iy1, int ix2, int iy2)
{
  const int ox = std::max(0, 3 - std::abs(ix1 - ix2));
  const int oy = std::max(0, 3 - std::abs(iy1 - iy2));
  return ox * oy;
}

double sharedEnergy(const double e[kN][kN], int ix1, int iy1, int ix2, int iy2)
{
  const int xlo = std::max(0, std::max(ix1, ix2) - 1);
  const int xhi = std::min(kN - 1, std::min(ix1, ix2) + 1);
  const int ylo = std::max(0, std::max(iy1, iy2) - 1);
  const int yhi = std::min(kN - 1, std::min(iy1, iy2) + 1);
  double sum = 0.0;
  for (int iy = ylo; iy <= yhi; ++iy)
    for (int ix = xlo; ix <= xhi; ++ix)
      sum += e[iy][ix];
  return sum;
}
} // namespace

void pi0_shared_event(const char* dir = ".", const char* outDir = "plots",
                      long long forceEvent = -1)
{
  TFile f(TString::Format("%s/pi0_10GeV.root", dir));
  TTree* t = (TTree*)f.Get("calo");
  if (!t) { printf("[pi0_shared_event] no calo tree\n"); return; }
  std::vector<double>* ps = nullptr;
  std::vector<double>* ecal = nullptr;
  double vx = 0.0, vy = 0.0;
  t->SetBranchAddress("ps", &ps);
  t->SetBranchAddress("ecal", &ecal);
  t->SetBranchAddress("vx", &vx);
  t->SetBranchAddress("vy", &vy);
  int ngamma = -1;
  double gE1 = 0.0, gE2 = 0.0;
  const bool hasTruth = t->GetBranch("ngamma") != nullptr &&
                        t->GetBranch("gE1") != nullptr &&
                        t->GetBranch("gE2") != nullptr;
  if (hasTruth) {
    t->SetBranchAddress("ngamma", &ngamma);
    t->SetBranchAddress("gE1", &gE1);
    t->SetBranchAddress("gE2", &gE2);
  }

  double a = 1.0, b = 0.0;
  PosParams pos;
  TString c1 = TString::Format("%s/plots/calib_params.txt", dir);
  TString c2 = TString::Format("%s/calib_params.txt", dir);
  TString p1 = TString::Format("%s/plots/position_params.txt", dir);
  TString p2 = TString::Format("%s/position_params.txt", dir);
  if (!readCalibration(c1.Data(), a, b)) readCalibration(c2.Data(), a, b);
  if (!readPosParams(p1.Data(), pos)) readPosParams(p2.Data(), pos);
  if (!pos.ok) printf("[pi0_shared_event] WARNING: no position params; mass will be raw zbar-like\n");

  const Long64_t n = t->GetEntries();
  long long chosen = -1;
  double chosenMass = 0.0, chosenE1 = 0.0, chosenE2 = 0.0;
  double chosenSharedE = -1.0;
  Cluster chosenC1, chosenC2;
  double chosenMap[kN][kN] = {{0}};

  auto eventMass = [&](const Cluster& c1c, const Cluster& c2c,
                       double vx0, double vy0,
                       const double e[kN][kN], Cluster& out1, Cluster& out2) {
    const double E1 = (a * c1c.raw + b) / 1000.0;
    const double E2 = (a * c2c.raw + b) / 1000.0;
    if (E1 <= 0.0 || E2 <= 0.0) return -1.0;
    double x1, y1, x2, y2, z1, z2;
    if (pos.ok) {
      const double xc1 = (c1c.ix - kHalf) * kCell;
      const double yc1 = (c1c.iy - kHalf) * kCell;
      const double xc2 = (c2c.ix - kHalf) * kCell;
      const double yc2 = (c2c.iy - kHalf) * kCell;
      x1 = xc1 + sCorr(clampQ((c1c.x - xc1) / kCell), pos.bx) * kCell;
      y1 = yc1 + sCorr(clampQ((c1c.y - yc1) / kCell), pos.by) * kCell;
      x2 = xc2 + sCorr(clampQ((c2c.x - xc2) / kCell), pos.bx) * kCell;
      y2 = yc2 + sCorr(clampQ((c2c.y - yc2) / kCell), pos.by) * kCell;
      z1 = kECALz + depthL(E1, pos);
      z2 = kECALz + depthL(E2, pos);
    } else {
      x1 = c1c.x; y1 = c1c.y; x2 = c2c.x; y2 = c2c.y;
      z1 = z2 = kECALz + 70.0;
    }
    const double px1 = x1 - vx0, py1 = y1 - vy0, pz1 = z1 - kSourceZ;
    const double px2 = x2 - vx0, py2 = y2 - vy0, pz2 = z2 - kSourceZ;
    const double r1 = std::sqrt(px1*px1 + py1*py1 + pz1*pz1);
    const double r2 = std::sqrt(px2*px2 + py2*py2 + pz2*pz2);
    if (r1 <= 0.0 || r2 <= 0.0) return -1.0;
    double ct = (px1*px2 + py1*py2 + pz1*pz2) / (r1 * r2);
    ct = std::min(1.0, std::max(-1.0, ct));
    return std::sqrt(std::max(0.0, 2.0 * E1 * E2 * (1.0 - ct)));
  };

  for (Long64_t i = 0; i < n; ++i) {
    t->GetEntry(i);
    double e[kN][kN];
    for (int iy = 0; iy < kN; ++iy)
      for (int ix = 0; ix < kN; ++ix)
        e[iy][ix] = (*ps)[iy * kN + ix] + (*ecal)[iy * kN + ix];
    Cluster c1c, c2c;
    if (!findTwoClusters(e, c1c, c2c)) continue;
    if (c1c.raw < 100.0 || c2c.raw < 100.0) continue;
    const int ov = sharedCells(c1c.ix, c1c.iy, c2c.ix, c2c.iy);
    if (forceEvent < 0) {
      if (c1c.ix < 1 || c1c.ix > 8 || c1c.iy < 1 || c1c.iy > 8) continue;
      if (c2c.ix < 1 || c2c.ix > 8 || c2c.iy < 1 || c2c.iy > 8) continue;
      if (ov < 1) continue;
      const double mass = eventMass(c1c, c2c, vx, vy, e, c1c, c2c);
      if (mass <= 0.0 || mass * 1000.0 < 130.0 || mass * 1000.0 > 140.0) continue;
      const double E1 = (a * c1c.raw + b) / 1000.0;
      const double E2 = (a * c2c.raw + b) / 1000.0;
      if (E1 < 1.5 || E2 < 1.5) continue;
      if (hasTruth) {
        if (ngamma != 2) continue;
        double r1 = E1, r2 = E2, t1 = gE1 / 1000.0, t2 = gE2 / 1000.0;
        if (r1 < r2) std::swap(r1, r2);
        if (t1 < t2) std::swap(t1, t2);
        if (std::fabs(r1 / t1 - 1.0) >= 0.10 || std::fabs(r2 / t2 - 1.0) >= 0.10) continue;
      }
    }
    const double mass = eventMass(c1c, c2c, vx, vy, e, c1c, c2c);
    const double sharedE = sharedEnergy(e, c1c.ix, c1c.iy, c2c.ix, c2c.iy);
    if (forceEvent >= 0 && i != forceEvent) continue;
    if (forceEvent >= 0 || chosen < 0 ||
        sharedE > chosenSharedE ||
        (sharedE == chosenSharedE &&
         std::fabs(mass * 1000.0 - 134.9768) < std::fabs(chosenMass * 1000.0 - 134.9768))) {
      chosen = i;
      chosenMass = mass;
      chosenE1 = (a * c1c.raw + b) / 1000.0;
      chosenE2 = (a * c2c.raw + b) / 1000.0;
      chosenSharedE = sharedE;
      chosenC1 = c1c;
      chosenC2 = c2c;
      for (int iy = 0; iy < kN; ++iy)
        for (int ix = 0; ix < kN; ++ix)
          chosenMap[iy][ix] = e[iy][ix];
    }
  }

  if (chosen < 0) {
    printf("[pi0_shared_event] no suitable shared-cell event found\n");
    return;
  }

  const int ov = sharedCells(chosenC1.ix, chosenC1.iy, chosenC2.ix, chosenC2.iy);
  printf("[pi0_shared_event] event=%lld seeds=(%d,%d),(%d,%d) shared=%d  "
         "E=(%.2f,%.2f) GeV  m=%.1f MeV\n",
         chosen, chosenC1.ix, chosenC1.iy, chosenC2.ix, chosenC2.iy, ov,
         chosenE1, chosenE2, chosenMass * 1000.0);

  gStyle->SetOptStat(0);
  TCanvas c("cPi0Shared", "pi0 shared-cell event", 900, 760);
  c.SetLeftMargin(0.10); c.SetRightMargin(0.20);
  c.SetBottomMargin(0.12); c.SetTopMargin(0.12);
  TH2D h("h", TString::Format("Example 10 GeV #pi^{0} event with shared cells "
                              "(m_{#gamma#gamma} = %.1f MeV);x [mm];y [mm]",
                              chosenMass * 1000.0),
         10, -202.0, 202.0, 10, -202.0, 202.0);
  for (int iy = 0; iy < kN; ++iy)
    for (int ix = 0; ix < kN; ++ix)
      h.SetBinContent(ix + 1, iy + 1, chosenMap[iy][ix]);
  h.GetZaxis()->SetTitle("PS+ECAL [MeV]");
  h.SetMinimum(10.0);
  c.SetLogz();
  h.Draw("COLZ");

  const Cluster* cc[2] = {&chosenC1, &chosenC2};
  const int cols[2] = {kRed, kBlue};
  for (int k = 0; k < 2; ++k) {
    const double xc = (cc[k]->ix - kHalf) * kCell;
    const double yc = (cc[k]->iy - kHalf) * kCell;
    auto* box = new TBox(xc - 1.5 * kCell, yc - 1.5 * kCell,
                         xc + 1.5 * kCell, yc + 1.5 * kCell);
    box->SetLineColor(cols[k]);
    box->SetLineWidth(4);
    box->SetFillStyle(0);
    box->Draw("same");
    auto* mark = new TMarker(xc, yc, 29);
    mark->SetMarkerColor(cols[k]);
    mark->SetMarkerSize(1.8);
    mark->Draw("same");
  }

  // Shared cells: intersection of the two 3x3 windows.
  const double xmin = (std::max(chosenC1.ix, chosenC2.ix) - 1 - kHalf - 0.5) * kCell;
  const double xmax = (std::min(chosenC1.ix, chosenC2.ix) + 1 - kHalf + 0.5) * kCell;
  const double ymin = (std::max(chosenC1.iy, chosenC2.iy) - 1 - kHalf - 0.5) * kCell;
  const double ymax = (std::min(chosenC1.iy, chosenC2.iy) + 1 - kHalf + 0.5) * kCell;
  if (xmin < xmax && ymin < ymax) {
    auto* shared = new TBox(xmin, ymin, xmax, ymax);
    shared->SetLineColor(kMagenta + 2);
    shared->SetLineWidth(3);
    shared->SetLineStyle(2);
    shared->SetFillStyle(0);
    shared->Draw("same");
  }

  TLatex txt;
  txt.SetNDC();
  txt.SetTextSize(0.030);
  txt.SetTextColor(kBlack);
  txt.DrawLatex(0.14, 0.84,
                TString::Format("#gamma_{1}: E = %.2f GeV, #gamma_{2}: E = %.2f GeV",
                                chosenE1, chosenE2));
  txt.DrawLatex(0.14, 0.79,
                TString::Format("m_{#gamma#gamma} = %.1f MeV, shared cells = %d",
                                chosenMass * 1000.0, ov));
  c.Print(TString::Format("%s/pi0_event_shared.png", outDir));
  printf("[pi0_shared_event] wrote %s/pi0_event_shared.png\n", outDir);
}
