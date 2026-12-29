// Scan the per-cluster minimum energy cut for pi0 -> gamma gamma.
//
// Signal : pi0_10GeV.root in dir (10000 events, 10 GeV pi0)
// Fake   : gamma_10GeV.root in dir (2000 events, 10 GeV gamma)
// Truth columns ngamma/gE1/gE2 (optional) are used to compute the strict
// energy truth-matched efficiency (energy ordering + <10% relative mismatch).
//
// Usage:
//   root -l -b -q 'pi0_cut_scan.C("/path/to/data","plots")'
// Prints the scan and writes pi0_cut_scan.png/.txt.

#include "TFile.h"
#include "TTree.h"
#include "TGraph.h"
#include "TCanvas.h"
#include "TLegend.h"
#include "TLine.h"
#include "TStyle.h"
#include "TString.h"
#include "TAxis.h"
#include "TText.h"
#include "TLatex.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

namespace {
constexpr int kN = 10;
constexpr double kCell = 40.4;
constexpr double kHalf = 0.5 * (kN - 1);

struct Peak { int ix, iy; double e; };
struct Cluster { double raw; int ix, iy; };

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

  const Peak s1 = peaks[0];
  const Peak s2 = peaks[1];
  c1 = Cluster{0.0, s1.ix, s1.iy};
  c2 = Cluster{0.0, s2.ix, s2.iy};

  for (int iy = 0; iy < kN; ++iy) {
    for (int ix = 0; ix < kN; ++ix) {
      const double v = e[iy][ix];
      if (v <= 0.0) continue;
      const bool in1 = std::abs(ix - s1.ix) <= 1 && std::abs(iy - s1.iy) <= 1;
      const bool in2 = std::abs(ix - s2.ix) <= 1 && std::abs(iy - s2.iy) <= 1;
      if (!in1 && !in2) continue;
      if (in1 && !in2) {
        c1.raw += v;
      } else if (in2 && !in1) {
        c2.raw += v;
      } else {
        const double d1 = std::pow(ix - s1.ix, 2) + std::pow(iy - s1.iy, 2);
        const double d2 = std::pow(ix - s2.ix, 2) + std::pow(iy - s2.iy, 2);
        if (d1 < d2) c1.raw += v;
        else if (d2 < d1) c2.raw += v;
        else {
          const double w1 = s1.e / (s1.e + s2.e);
          c1.raw += v * w1;
          c2.raw += v * (1.0 - w1);
        }
      }
    }
  }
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
    char key[32];
    double v = 0.0;
    if (sscanf(line, "%31s %lf", key, &v) != 2) continue;
    if (strcmp(key, "a") == 0) { a = v; ha = true; }
    if (strcmp(key, "b") == 0) { b = v; hb = true; }
  }
  fclose(fp);
  return ha && hb;
}

int sharedCells(int ix1, int iy1, int ix2, int iy2)
{
  const int ox = std::max(0, 3 - std::abs(ix1 - ix2));
  const int oy = std::max(0, 3 - std::abs(iy1 - iy2));
  return ox * oy;
}

struct Event {
  bool hasTwo;
  double r1, r2;
  int s1x, s1y, s2x, s2y;
  int ngamma;
  double gE1, gE2, gCos;
};

bool truthMatch(const Event& ev, double raw1, double raw2,
                double a, double b, double tol)
{
  if (ev.ngamma != 2 || ev.gE1 <= 0.0 || ev.gE2 <= 0.0) return false;
  double r1 = (a * raw1 + b) / 1000.0;   // GeV
  double r2 = (a * raw2 + b) / 1000.0;
  double t1 = ev.gE1 / 1000.0, t2 = ev.gE2 / 1000.0;
  if (r1 < r2) std::swap(r1, r2);
  if (t1 < t2) std::swap(t1, t2);
  return std::fabs(r1 / t1 - 1.0) < tol && std::fabs(r2 / t2 - 1.0) < tol;
}
} // namespace

void pi0_cut_scan(const char* dir = ".", const char* outDir = "plots")
{
  TFile fPi0(TString::Format("%s/pi0_10GeV.root", dir));
  TTree* t = (TTree*)fPi0.Get("calo");
  if (!t) { printf("[pi0_cut_scan] no calo tree in %s/pi0_10GeV.root\n", dir); return; }
  std::vector<double>* ps = nullptr;
  std::vector<double>* ecal = nullptr;
  t->SetBranchAddress("ps", &ps);
  t->SetBranchAddress("ecal", &ecal);
  int ngamma = -1;
  double gE1 = 0.0, gE2 = 0.0, gCos = 0.0;
  const bool hasTruth = t->GetBranch("ngamma") != nullptr &&
                        t->GetBranch("gE1") != nullptr &&
                        t->GetBranch("gE2") != nullptr;
  if (hasTruth) {
    t->SetBranchAddress("ngamma", &ngamma);
    t->SetBranchAddress("gE1", &gE1);
    t->SetBranchAddress("gE2", &gE2);
    if (t->GetBranch("gCos")) t->SetBranchAddress("gCos", &gCos);
  } else {
    printf("[pi0_cut_scan] no truth branches; energy truth-matched curves skipped\n");
  }

  double a = 1.0, b = 0.0;
  TString cf1 = TString::Format("%s/plots/calib_params.txt", dir);
  TString cf2 = TString::Format("%s/calib_params.txt", dir);
  bool haveCal = readCalibration(cf1.Data(), a, b) ||
                 readCalibration(cf2.Data(), a, b);
  if (!haveCal) printf("[pi0_cut_scan] no calib_params.txt; using no calibration\n");

  const Long64_t nTot = t->GetEntries();
  std::vector<Event> events(nTot);
  for (Long64_t i = 0; i < nTot; ++i) {
    t->GetEntry(i);
    double e[kN][kN];
    for (int iy = 0; iy < kN; ++iy)
      for (int ix = 0; ix < kN; ++ix)
        e[iy][ix] = (*ps)[iy * kN + ix] + (*ecal)[iy * kN + ix];
    Cluster c1, c2;
    Event ev;
    ev.hasTwo = findTwoClusters(e, c1, c2);
    ev.r1 = ev.hasTwo ? c1.raw : 0.0;
    ev.r2 = ev.hasTwo ? c2.raw : 0.0;
    ev.s1x = c1.ix; ev.s1y = c1.iy;
    ev.s2x = c2.ix; ev.s2y = c2.iy;
    ev.ngamma = ngamma;
    ev.gE1 = gE1;
    ev.gE2 = gE2;
    ev.gCos = gCos;
    events[i] = ev;
  }

  // Single-photon sample: same clustering, count fake two-cluster events.
  TFile fGa(TString::Format("%s/gamma_10GeV.root", dir));
  TTree* tg = (TTree*)fGa.Get("calo");
  std::vector<double> gaR1, gaR2;
  if (tg) {
    std::vector<double>* gps = nullptr;
    std::vector<double>* gecal = nullptr;
    tg->SetBranchAddress("ps", &gps);
    tg->SetBranchAddress("ecal", &gecal);
    for (Long64_t i = 0; i < tg->GetEntries(); ++i) {
      tg->GetEntry(i);
      double e[kN][kN];
      for (int iy = 0; iy < kN; ++iy)
        for (int ix = 0; ix < kN; ++ix)
          e[iy][ix] = (*gps)[iy * kN + ix] + (*gecal)[iy * kN + ix];
      Cluster c1, c2;
      if (findTwoClusters(e, c1, c2)) {
        gaR1.push_back(c1.raw);
        gaR2.push_back(c2.raw);
      }
    }
  }

  const int nCut = 51;
  TGraph* gPass = new TGraph();
  TGraph* gMatch = new TGraph();
  TGraph* gFake = new TGraph();
  FILE* fo = fopen(TString::Format("%s/pi0_cut_scan.txt", outDir).Data(), "w");
  if (fo) fprintf(fo, "# cut[MeV] pass/10000 matched/10000 ngamma2/10000 single_gamma_fake/2000\n");
  printf("[pi0_cut_scan] cut[MeV] pass matched ngamma2 single_fake\n");
  for (int ic = 0; ic < nCut; ++ic) {
    const double cut = 10.0 * ic; // 0..500 MeV
    long long nPass = 0, nMatch = 0, nG2 = 0;
    for (const Event& ev : events) {
      if (!ev.hasTwo || ev.r1 < cut || ev.r2 < cut) continue;
      ++nPass;
      if (ev.ngamma == 2) ++nG2;
      if (hasTruth && truthMatch(ev, ev.r1, ev.r2, a, b, 0.10)) ++nMatch;
    }
    long long nFake = 0;
    for (size_t i = 0; i < gaR1.size(); ++i)
      if (gaR1[i] >= cut && gaR2[i] >= cut) ++nFake;
    gPass->SetPoint(ic, cut, double(nPass) / nTot);
    gMatch->SetPoint(ic, cut, double(nMatch) / nTot);
    gFake->SetPoint(ic, cut, double(nFake) / 2000.0);
    if (fo) fprintf(fo, "%.0f %lld %lld %lld %lld\n", cut, nPass, nMatch, nG2, nFake);
    if (ic == 0 || std::abs(cut - 100.0) < 1e-9 || std::abs(cut - 200.0) < 1e-9 ||
        std::abs(cut - 300.0) < 1e-9 || std::abs(cut - 400.0) < 1e-9 || std::abs(cut - 500.0) < 1e-9)
      printf("%.0f %lld %lld %lld %lld\n", cut, nPass, nMatch, nG2, nFake);
  }
  if (fo) fclose(fo);

  // Candidate composition at the working point 100 MeV.
  long long cPass = 0, cN2 = 0, cMatched = 0, cNonGammaGamma = 0;
  long long cN2Unmatched = 0, cOverlap = 0, cNoOverlap = 0;
  FILE* fc = fopen(TString::Format("%s/pi0_candidates.csv", outDir).Data(), "w");
  if (fc)
    fprintf(fc, "# event ngamma matched r1 r2 E1g E2g gE1 gE2 gCos dx dy overlap\n");
  for (const Event& ev : events) {
    if (!ev.hasTwo || ev.r1 < 100.0 || ev.r2 < 100.0) continue;
    ++cPass;
    if (hasTruth) {
      if (ev.ngamma == 2) ++cN2; else ++cNonGammaGamma;
    }
    const bool matched = hasTruth && truthMatch(ev, ev.r1, ev.r2, a, b, 0.10);
    const int ov = sharedCells(ev.s1x, ev.s1y, ev.s2x, ev.s2y);
    if (fc && hasTruth) {
      fprintf(fc, "%lld %d %d %.4f %.4f %.4f %.4f %.3f %.3f %.5f %d %d %d\n",
              (long long)(&ev - &events[0]), ev.ngamma, matched ? 1 : 0,
              ev.r1, ev.r2, (a * ev.r1 + b) / 1000.0, (a * ev.r2 + b) / 1000.0,
              ev.gE1, ev.gE2, ev.gCos,
              std::abs(ev.s1x - ev.s2x), std::abs(ev.s1y - ev.s2y), ov);
    }
    if (matched) ++cMatched;
    if (hasTruth && ev.ngamma == 2 && !matched) {
      ++cN2Unmatched;
      if (ov > 0) ++cOverlap;
      else ++cNoOverlap;
    }
  }
  if (fc) fclose(fc);
  printf("[pi0_cut_scan] at 100 MeV: pass=%lld  ngamma2=%lld  matched=%lld\n",
         cPass, cN2, cMatched);
  if (hasTruth)
    printf("[pi0_cut_scan] candidates: non-gg=%lld  gg-unmatched=%lld (overlap=%lld no-overlap=%lld)\n",
           cNonGammaGamma, cN2Unmatched, cOverlap, cNoOverlap);

  FILE* fs = fopen(TString::Format("%s/pi0_cut_scan_summary.txt", outDir).Data(), "w");
  if (fs) {
    fprintf(fs, "total_pi0 %lld\n", (long long)nTot);
    fprintf(fs, "single_photon_events %lld\n", (long long)tg ? tg->GetEntries() : 0);
    fprintf(fs, "cut_100_pass %lld\n", cPass);
    fprintf(fs, "cut_100_ngamma2 %lld\n", cN2);
    fprintf(fs, "cut_100_matched %lld\n", cMatched);
    fprintf(fs, "candidate_non_gg %lld\n", cNonGammaGamma);
    fprintf(fs, "candidate_gg_unmatched %lld\n", cN2Unmatched);
    fprintf(fs, "gg_unmatched_overlap %lld\n", cOverlap);
    fprintf(fs, "gg_unmatched_no_overlap %lld\n", cNoOverlap);
    fclose(fs);
  }

  // Scan plot: left pad = signal fractions (linear); right pad = the
  // single-photon fake rate (logarithmic).
  gStyle->SetOptStat(0);
  TCanvas c("cPi0Cut", "pi0 minimum-energy-cut scan", 1200, 560);
  c.Divide(2, 1);
  c.cd(1);
  gPad->SetLeftMargin(0.12);
  gPad->SetRightMargin(0.05);
  gPad->SetTopMargin(0.16);
  gPad->SetBottomMargin(0.16);
  gPad->SetLogy(0);
  gPass->SetTitle("Signal fraction;minimum cluster energy [MeV];fraction");
  gPass->GetXaxis()->SetRangeUser(0.0, 500.0);
  gPass->GetYaxis()->SetRangeUser(0.3, 1.05);
  gPass->GetYaxis()->SetNdivisions(505);
  gPass->SetLineColor(kRed);
  gPass->SetLineWidth(2);
  gPass->SetMarkerStyle(20);
  gPass->SetMarkerColor(kRed);
  gMatch->SetLineColor(kOrange + 7);
  gMatch->SetLineWidth(2);
  gMatch->SetMarkerStyle(21);
  gMatch->SetMarkerColor(kOrange + 7);
  gFake->SetLineColor(kBlue);
  gFake->SetLineWidth(2);
  gFake->SetMarkerStyle(24);
  gFake->SetMarkerColor(kBlue);

  gPass->Draw("ALP");
  if (hasTruth) gMatch->Draw("LP same");

  TLine line(100.0, 0.3, 100.0, 1.05);
  line.SetLineStyle(2);
  line.SetLineColor(kGray + 2);
  line.Draw("same");

  TLegend leg(0.16, 0.17, 0.63, 0.38);
  leg.SetBorderSize(0);
  leg.SetFillStyle(0);
  leg.AddEntry(gPass, "#pi^{0} candidates", "lp");
  if (hasTruth) leg.AddEntry(gMatch, "#pi^{0} energy truth-matched", "lp");
  leg.AddEntry(&line, "chosen cut = 100 MeV", "l");
  leg.SetTextSize(0.032);
  leg.Draw();

  c.cd(2);
  gPad->SetLeftMargin(0.12);
  gPad->SetRightMargin(0.05);
  gPad->SetTopMargin(0.16);
  gPad->SetBottomMargin(0.16);
  gPad->SetLogy();
  gFake->SetTitle("Single-#gamma fake double-cluster rate;minimum cluster energy [MeV];fake fraction");
  gFake->GetXaxis()->SetRangeUser(0.0, 500.0);
  gFake->GetYaxis()->SetRangeUser(3e-4, 1.5);
  gFake->GetYaxis()->SetNdivisions(505);
  gFake->Draw("ALP");
  TLine line2(100.0, 3e-4, 100.0, 1.5);
  line2.SetLineStyle(2);
  line2.SetLineColor(kGray + 2);
  line2.Draw("same");

  c.Print(TString::Format("%s/pi0_cut_scan.png", outDir));
  printf("[pi0_cut_scan] wrote %s/pi0_cut_scan.png\n", outDir);
}
