// Reconstruction of 10 GeV pi0 -> gamma gamma.
//
// Two showers are searched in the PS+ECAL cell map:
//   * local maxima (no neighbour has a larger energy; a plateau is represented
//     by its first cell);
//   * the two highest peaks are the two seeds;
//   * each seed has a 3x3 window.  A cell belonging to both windows goes to
//     the nearer seed; for equal distances it is split in proportion to the
//     two seed heights.
//   * both clusters must have raw energy >= 100 MeV.
//
// Energies are calibrated with E_true = a*E_raw + b from calib_params.txt.
//
// Two direction reconstructions are evaluated:
//   (1) "raw": energy-weighted centroid (x,y) at the event ECAL
//       energy-weighted depth zbar; this is the minimal assignment baseline.
//   (2) "calibrated" (used as the main result when position_params.txt is
//       available): optional position calibration with the S-curve
//       q_s = b asinh(2 q sinh(1/(2b))) around the seed cell and the
//       energy-dependent effective depth L(E) fitted from the single-photon
//       samples.  The effective-plane point is used directly for the photon
//       direction (P48 method).
//
// The single-photon 10 GeV sample is processed with the same two-cluster
// algorithm to measure the fake double-photon rate.
//
// Usage:
//   root -l -b -q 'pi0.C("~/g4work/data/<tag>", "~/g4work/data/<tag>/plots")'

#include "TFile.h"
#include "TTree.h"
#include "TH1D.h"
#include "TH2D.h"
#include "TCanvas.h"
#include "TF1.h"
#include "TLine.h"
#include "TLatex.h"
#include "TMarker.h"
#include "TBox.h"
#include "TString.h"
#include "TSystem.h"
#include "TStyle.h"

#include <vector>
#include <utility>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace {
constexpr int    kN       = 10;
constexpr double kCell     = 40.4;    // mm
constexpr double kHalf     = 4.5;
constexpr int    kNLayer   = 66;
constexpr double kECALz    = -162.5;  // ECAL front surface in the current geometry
constexpr double kLayerT   = 6.0;
constexpr double kSourceZ  = -5233.5; // (0,0,-5m-467/2mm)
constexpr double kMinClusterMeV = 100.0;

struct Peak {
  int ix, iy;
  double e;
};

struct Cluster {
  double raw = 0.0;  // MeV
  double x = 0.0;    // mm
  double y = 0.0;    // mm
  int seedIx = -1;
  int seedIy = -1;
  bool ok = false;
};

struct PosParams {
  double L0 = 0.0, L1 = 0.0;
  double bx = 0.0, by = 0.0;
  bool ok = false;
};

struct MassFit {
  bool ok = false;
  double lo = 0.0, hi = 0.0, med = 0.0, w68 = 0.0;
  double mu = 0.0, sigma = 0.0, chi2ndf = 0.0;
  double muErr = 0.0, sigmaErr = 0.0;
  TF1* f = nullptr;
};

void addCell(Cluster& c, int ix, int iy, double e)
{
  const double x = (ix - kHalf) * kCell;
  const double y = (iy - kHalf) * kCell;
  c.raw += e;
  c.x += e * x;
  c.y += e * y;
}

bool findTwoClusters(const double e[kN][kN], Cluster& c1, Cluster& c2, int* failReason = nullptr)
{
  if (failReason) *failReason = 0;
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
  if (peaks.size() < 2) { if (failReason) *failReason = 1; return false; }

  std::sort(peaks.begin(), peaks.end(), [](const Peak& a, const Peak& b) {
    if (a.e != b.e) return a.e > b.e;
    return (a.iy * kN + a.ix) < (b.iy * kN + b.ix);
  });

  const Peak s1 = peaks[0];
  const Peak s2 = peaks[1];
  c1 = Cluster();
  c2 = Cluster();
  c1.seedIx = s1.ix; c1.seedIy = s1.iy;
  c2.seedIx = s2.ix; c2.seedIy = s2.iy;

  for (int iy = 0; iy < kN; ++iy) {
    for (int ix = 0; ix < kN; ++ix) {
      const double v = e[iy][ix];
      if (v <= 0.0) continue;

      const bool in1 = std::abs(ix - s1.ix) <= 1 && std::abs(iy - s1.iy) <= 1;
      const bool in2 = std::abs(ix - s2.ix) <= 1 && std::abs(iy - s2.iy) <= 1;
      if (!in1 && !in2) continue;

      if (in1 && !in2) {
        addCell(c1, ix, iy, v);
      } else if (in2 && !in1) {
        addCell(c2, ix, iy, v);
      } else {
        const double d1 = std::pow(ix - s1.ix, 2) + std::pow(iy - s1.iy, 2);
        const double d2 = std::pow(ix - s2.ix, 2) + std::pow(iy - s2.iy, 2);
        if (d1 < d2) {
          addCell(c1, ix, iy, v);
        } else if (d2 < d1) {
          addCell(c2, ix, iy, v);
        } else {
          const double w1 = s1.e / (s1.e + s2.e);
          addCell(c1, ix, iy, v * w1);
          addCell(c2, ix, iy, v * (1.0 - w1));
        }
      }
    }
  }

  c1.ok = c1.raw >= kMinClusterMeV;
  c2.ok = c2.raw >= kMinClusterMeV;
  if (!c1.ok || !c2.ok) { if (failReason) *failReason = 2; return false; }

  c1.x /= c1.raw;
  c1.y /= c1.raw;
  c2.x /= c2.raw;
  c2.y /= c2.raw;
  return true;
}

bool readCalibration(const char* fn, double& a, double& b)
{
  FILE* fp = fopen(fn, "r");
  if (!fp) return false;
  bool haveA = false, haveB = false;
  char line[512];
  while (fgets(line, sizeof(line), fp)) {
    if (line[0] == '#') continue;
    char key[32];
    double v = 0.0;
    if (sscanf(line, "%31s %lf", key, &v) != 2) continue;
    if (strcmp(key, "a") == 0) { a = v; haveA = true; }
    else if (strcmp(key, "b") == 0) { b = v; haveB = true; }
  }
  fclose(fp);
  return haveA && haveB;
}

bool readPosParams(const char* fn, PosParams& p)
{
  FILE* fp = fopen(fn, "r");
  if (!fp) return false;
  bool hL0 = false, hL1 = false, hbx = false, hby = false;
  char line[512];
  while (fgets(line, sizeof(line), fp)) {
    if (line[0] == '#') continue;
    char key[32];
    double v = 0.0;
    if (sscanf(line, "%31s %lf", key, &v) != 2) continue;
    if (strcmp(key, "L0") == 0) { p.L0 = v; hL0 = true; }
    else if (strcmp(key, "L1") == 0) { p.L1 = v; hL1 = true; }
    else if (strcmp(key, "bx") == 0) { p.bx = v; hbx = true; }
    else if (strcmp(key, "by") == 0) { p.by = v; hby = true; }
  }
  fclose(fp);
  p.ok = hL0 && hL1 && hbx && hby;
  return p.ok;
}

inline double depthL(double EGeV, const PosParams& p)
{
  const double e = std::min(50.0, std::max(0.5, EGeV));
  return p.L0 + p.L1 * std::log(e);
}

inline double sCorr(double q, double b)
{
  return b * std::asinh(2.0 * q * std::sinh(0.5 / b));
}

inline double clampQ(double q)
{
  return std::min(0.5, std::max(-0.5, q));
}

// Count events with two reconstructed clusters in a raw (calo tree) file.
std::pair<int, int> countTwoClusters(const char* fn)
{
  TFile f(fn);
  TTree* t = (TTree*)f.Get("calo");
  if (!t) return {0, 0};
  std::vector<double>* ps = nullptr;
  std::vector<double>* ecal = nullptr;
  t->SetBranchAddress("ps", &ps);
  t->SetBranchAddress("ecal", &ecal);

  int n = 0, npass = 0;
  double e[kN][kN];
  for (Long64_t i = 0; i < t->GetEntries(); ++i) {
    t->GetEntry(i);
    ++n;
    for (int iy = 0; iy < kN; ++iy) {
      for (int ix = 0; ix < kN; ++ix) {
        const int c = iy * kN + ix;
        e[iy][ix] = (*ps)[c] + (*ecal)[c];
      }
    }
    Cluster c1, c2;
    if (findTwoClusters(e, c1, c2)) ++npass;
  }
  return {n, npass};
}

MassFit fitMass(TH1D& h)
{
  MassFit r;
  if (h.GetEntries() < 20) return r;
  double probs[3] = {0.16, 0.50, 0.84}, q[3] = {0.0, 0.0, 0.0};
  h.GetQuantiles(3, q, probs);
  r.med = q[1];
  r.w68 = 0.5 * (q[2] - q[0]);
  const double xmin = h.GetXaxis()->GetXmin();
  const double xmax = h.GetXaxis()->GetXmax();
  r.lo = std::max(xmin, r.med - 2.5 * r.w68);
  r.hi = std::min(xmax, r.med + 2.5 * r.w68);
  if (r.hi <= r.lo) return r;
  h.Fit("gaus", "Q0", "", r.lo, r.hi);
  r.f = h.GetFunction("gaus");
  if (!r.f) return r;
  r.mu = r.f->GetParameter(1);
  r.sigma = std::fabs(r.f->GetParameter(2));
  r.muErr = r.f->GetParError(1);
  r.sigmaErr = r.f->GetParError(2);
  r.chi2ndf = r.f->GetChisquare() / std::max(1.0, (double)r.f->GetNDF());
  r.ok = true;
  return r;
}

void drawMass(TH1D& h, const MassFit& fit, const char* outPng, const char* title)
{
  TCanvas c("cPi0Mass", "pi0 -> gamma gamma", 900, 700);
  gStyle->SetOptStat(0);
  h.SetTitle(title);
  h.SetLineWidth(2);
  h.Draw("hist");
  if (fit.f) fit.f->Draw("same");
  if (fit.ok) {
    const double yTop = h.GetBinContent(h.GetMaximumBin()) * 1.08;
    TLine l1(fit.lo, 0, fit.lo, yTop);
    TLine l2(fit.hi, 0, fit.hi, yTop);
    l1.SetLineStyle(2); l2.SetLineStyle(2);
    l1.SetLineColor(kGray + 2); l2.SetLineColor(kGray + 2);
    l1.Draw("same"); l2.Draw("same");
    TLatex txt;
    txt.SetNDC();
    txt.SetTextSize(0.032);
    txt.DrawLatex(0.18, 0.83,
                  TString::Format("#mu = %.2f MeV, #sigma = %.2f MeV, w_{68} = %.2f MeV",
                                  fit.mu, fit.sigma, fit.w68));
  }
  c.Print(outPng);
}
}

void pi0(const char* dir, const char* outDir = "plots",
         const char* calibFile = "", const char* posFile = "")
{
  TString cf = calibFile;
  if (cf.IsNull()) {
    cf = TString::Format("%s/plots/calib_params.txt", dir);
    if (gSystem->AccessPathName(cf)) cf = TString::Format("%s/calib_params.txt", dir);
  }
  double calA = 0.0, calB = 0.0;
  if (!readCalibration(cf, calA, calB)) {
    printf("[pi0] cannot read calibration %s\n", cf.Data());
    return;
  }
  gSystem->mkdir(outDir, kTRUE);
  printf("[pi0] calibration: E_true = %.6f * E_raw + %.4f MeV\n", calA, calB);

  PosParams pos;
  bool havePos = false;
  TString pf = posFile;
  if (!pf.IsNull()) {
    havePos = readPosParams(pf, pos);
  } else {
    TString candidates[3] = {
      TString::Format("%s/position_params.txt", outDir),
      TString::Format("%s/plots/position_params.txt", dir),
      TString::Format("%s/position_params.txt", dir)
    };
    for (const TString& cand : candidates) {
      if (!gSystem->AccessPathName(cand) && readPosParams(cand, pos)) {
        havePos = true;
        pf = cand;
        break;
      }
    }
  }
  if (havePos) {
    printf("[pi0] position calibration from %s: L(E)=%.3f+%.3f ln(E), b=(%.4f,%.4f)\n",
           pf.Data(), pos.L0, pos.L1, pos.bx, pos.by);
  } else {
    printf("[pi0] no position_params.txt found; main result will use raw centroid + zbar\n");
  }

  TString fn = TString::Format("%s/pi0_10GeV.root", dir);
  TFile f(fn);
  if (f.IsZombie()) { printf("[pi0] cannot open %s\n", fn.Data()); return; }
  TTree* t = (TTree*)f.Get("calo");
  if (!t) { printf("[pi0] no calo tree in %s\n", fn.Data()); return; }

  std::vector<double>* ps = nullptr;
  std::vector<double>* ecal = nullptr;
  std::vector<double>* ecalLayer = nullptr;
  double vx = 0.0, vy = 0.0;
  t->SetBranchAddress("ps", &ps);
  t->SetBranchAddress("ecal", &ecal);
  t->SetBranchAddress("ecalLayer", &ecalLayer);
  t->SetBranchAddress("vx", &vx);
  t->SetBranchAddress("vy", &vy);

  TH1D hMassRaw("hMassRaw", ";#it{m}_{#gamma#gamma} [MeV];events", 120, 80.0, 200.0);
  TH1D hMassCal("hMassCal", ";#it{m}_{#gamma#gamma} [MeV];events", 120, 80.0, 200.0);
  TH1D hMassFront("hMassFront", ";#it{m}_{#gamma#gamma} [MeV];events", 120, 80.0, 200.0);
  TH1D hMassCenter("hMassCenter", ";#it{m}_{#gamma#gamma} [MeV];events", 120, 80.0, 200.0);
  const Long64_t nTot = t->GetEntries();
  Long64_t nPass = 0;
  Long64_t nZBad = 0;
  Long64_t nFailPeak = 0, nFailClusterE = 0;
  bool exFound = false;
  double exMap[kN][kN] = {{0}};
  Cluster exC1, exC2;
  double exE1 = 0.0, exE2 = 0.0, exMass = 0.0;

  double e[kN][kN];
  // Per-event output (our addition, for truth matching): one row per passing candidate.
  FILE* fEv = fopen(TString::Format("%s/pi0_events.csv", outDir).Data(), "w");
  if (fEv) fprintf(fEv, "# event E1cal_GeV E2cal_GeV mass_cal_MeV mass_raw_MeV\n");
  for (Long64_t i = 0; i < nTot; ++i) {
    t->GetEntry(i);
    for (int iy = 0; iy < kN; ++iy) {
      for (int ix = 0; ix < kN; ++ix) {
        const int c = iy * kN + ix;
        e[iy][ix] = (*ps)[c] + (*ecal)[c];
      }
    }

    Cluster c1, c2;
    int failReason = 0;
    if (!findTwoClusters(e, c1, c2, &failReason)) {
      if (failReason == 1) ++nFailPeak;
      else if (failReason == 2) ++nFailClusterE;
      continue;
    }

    double sw = 0.0, swz = 0.0;
    for (int l = 0; l < kNLayer; ++l) {
      const double w = (*ecalLayer)[l];
      sw += w;
      swz += w * (kECALz + 4.0 + l * kLayerT);
    }
    if (sw <= 0.0) { ++nZBad; continue; }
    const double zbar = swz / sw;

    const double E1 = (calA * c1.raw + calB) / 1000.0; // GeV
    const double E2 = (calA * c2.raw + calB) / 1000.0;
    if (E1 <= 0.0 || E2 <= 0.0) continue;

    // (1) Raw centroid at the event's ECAL energy-weighted depth.
    double massRaw = -1.0;
    {
      const double px1 = c1.x - vx, py1 = c1.y - vy, pz1 = zbar - kSourceZ;
      const double px2 = c2.x - vx, py2 = c2.y - vy, pz2 = zbar - kSourceZ;
      const double r1 = std::sqrt(px1 * px1 + py1 * py1 + pz1 * pz1);
      const double r2 = std::sqrt(px2 * px2 + py2 * py2 + pz2 * pz2);
      if (r1 > 0.0 && r2 > 0.0) {
        double cosTheta = (px1 * px2 + py1 * py2 + pz1 * pz2) / (r1 * r2);
        cosTheta = std::min(1.0, std::max(-1.0, cosTheta));
        massRaw = std::sqrt(std::max(0.0, 2.0 * E1 * E2 * (1.0 - cosTheta)));
        hMassRaw.Fill(massRaw * 1000.0);
      }
    }

    // Depth-assumption cross-check: same raw centroid, but place it on
    // the SPD front face (z=-233.5 mm) or the geometric centre (z=0).
    auto massAtZ = [&](double zplane) {
      const double qx1 = c1.x - vx, qy1 = c1.y - vy, qz1 = zplane - kSourceZ;
      const double qx2 = c2.x - vx, qy2 = c2.y - vy, qz2 = zplane - kSourceZ;
      const double r1 = std::sqrt(qx1*qx1 + qy1*qy1 + qz1*qz1);
      const double r2 = std::sqrt(qx2*qx2 + qy2*qy2 + qz2*qz2);
      if (r1 <= 0.0 || r2 <= 0.0) return -1.0;
      double ct = (qx1*qx2 + qy1*qy2 + qz1*qz2) / (r1 * r2);
      ct = std::min(1.0, std::max(-1.0, ct));
      return std::sqrt(std::max(0.0, 2.0 * E1 * E2 * (1.0 - ct)));
    };
    const double massFront = massAtZ(-233.5);
    const double massCenter = massAtZ(0.0);
    if (massFront > 0.0) hMassFront.Fill(massFront * 1000.0);
    if (massCenter > 0.0) hMassCenter.Fill(massCenter * 1000.0);

    // (2) Optional S-curve + energy-dependent effective-depth calibration.
    double massCal = -1.0;
    if (havePos) {
      const double xc1 = (c1.seedIx - kHalf) * kCell;
      const double yc1 = (c1.seedIy - kHalf) * kCell;
      const double xc2 = (c2.seedIx - kHalf) * kCell;
      const double yc2 = (c2.seedIy - kHalf) * kCell;
      const double xS1 = xc1 + sCorr(clampQ((c1.x - xc1) / kCell), pos.bx) * kCell;
      const double yS1 = yc1 + sCorr(clampQ((c1.y - yc1) / kCell), pos.by) * kCell;
      const double xS2 = xc2 + sCorr(clampQ((c2.x - xc2) / kCell), pos.bx) * kCell;
      const double yS2 = yc2 + sCorr(clampQ((c2.y - yc2) / kCell), pos.by) * kCell;
      const double z1 = kECALz + depthL(E1, pos);
      const double z2 = kECALz + depthL(E2, pos);
      const double px1 = xS1 - vx, py1 = yS1 - vy, pz1 = z1 - kSourceZ;
      const double px2 = xS2 - vx, py2 = yS2 - vy, pz2 = z2 - kSourceZ;
      const double r1 = std::sqrt(px1 * px1 + py1 * py1 + pz1 * pz1);
      const double r2 = std::sqrt(px2 * px2 + py2 * py2 + pz2 * pz2);
      if (r1 > 0.0 && r2 > 0.0) {
        double cosTheta = (px1 * px2 + py1 * py2 + pz1 * pz2) / (r1 * r2);
        cosTheta = std::min(1.0, std::max(-1.0, cosTheta));
        massCal = std::sqrt(std::max(0.0, 2.0 * E1 * E2 * (1.0 - cosTheta)));
        hMassCal.Fill(massCal * 1000.0);
        // Save one clean, well-separated event for an event display.
        const int dxSeed = std::abs(c1.seedIx - c2.seedIx);
        const int dySeed = std::abs(c1.seedIy - c2.seedIy);
        if (!exFound && massCal * 1000.0 > 130.0 && massCal * 1000.0 < 140.0 &&
            E1 > 2.0 && E2 > 2.0 && E1 < 8.5 && E2 < 8.5 &&
            (dxSeed >= 2 || dySeed >= 2) &&
            c1.seedIx >= 1 && c1.seedIx <= 8 && c1.seedIy >= 1 && c1.seedIy <= 8 &&
            c2.seedIx >= 1 && c2.seedIx <= 8 && c2.seedIy >= 1 && c2.seedIy <= 8) {
          exFound = true;
          exC1 = c1; exC2 = c2; exE1 = E1; exE2 = E2; exMass = massCal;
          for (int iy = 0; iy < kN; ++iy)
            for (int ix = 0; ix < kN; ++ix)
              exMap[iy][ix] = e[iy][ix];
        }
      }
    }

    ++nPass;
    if (fEv) fprintf(fEv, "%lld %.6f %.6f %.4f %.4f\n",
                     (long long)i, E1, E2, massCal * 1000.0, massRaw * 1000.0);
    if (nPass == 1) {
      printf("[pi0] first candidate: E_raw=(%.1f, %.1f) MeV, E=(%.3f, %.3f) GeV, "
             "pos=(%.2f,%.2f), zbar=%.2f, mass raw=%.2f MeV",
             c1.raw, c2.raw, E1, E2, c1.x, c1.y, zbar,
             massRaw * 1000.0);
      if (havePos) printf(", mass calibrated=%.2f MeV", massCal * 1000.0);
      printf("\n");
    }
  }

  if (fEv) { fclose(fEv); fEv = nullptr; }

  const double eff = nTot > 0 ? double(nPass) / double(nTot) : 0.0;
  const double effErr = nTot > 0 ? std::sqrt(eff * (1.0 - eff) / double(nTot)) : 0.0;
  printf("[pi0] events=%lld pass=%lld efficiency=%.2f%% +- %.2f%% (z-invalid=%lld)\n",
         nTot, nPass, 100.0 * eff, 100.0 * effErr, nZBad);

  // Cross-check on single photons with the same algorithm.
  int singleN = 0, singleFake = 0;
  TString singleFn = TString::Format("%s/gamma_10GeV.root", dir);
  if (!gSystem->AccessPathName(singleFn)) {
    const auto res = countTwoClusters(singleFn);
    singleN = res.first;
    singleFake = res.second;
    if (singleN > 0) {
      printf("[pi0] single-photon cross-check: %d / %d (%.3f%%) fake two-cluster events\n",
             singleFake, singleN, 100.0 * singleFake / singleN);
    }
  }

  printf("[pi0] efficiency loss: no second local maximum = %lld, second cluster < 100 MeV = %lld\n", nFailPeak, nFailClusterE);
  MassFit fitRaw = fitMass(hMassRaw);
  MassFit fitCal = havePos ? fitMass(hMassCal) : MassFit();
  MassFit fitFront = fitMass(hMassFront);
  MassFit fitCenter = fitMass(hMassCenter);

  if (fitRaw.ok) {
    printf("[pi0] raw mass fit [%.1f, %.1f] MeV: mu=%.2f +- %.2f MeV, sigma=%.2f +- %.2f MeV, "
           "chi2/ndf=%.2f, median=%.2f, w68=%.2f MeV\n",
           fitRaw.lo, fitRaw.hi, fitRaw.mu, fitRaw.muErr,
           fitRaw.sigma, fitRaw.sigmaErr, fitRaw.chi2ndf,
           fitRaw.med, fitRaw.w68);
  }
  if (fitCal.ok) {
    printf("[pi0] calibrated mass fit [%.1f, %.1f] MeV: mu=%.2f +- %.2f MeV, sigma=%.2f +- %.2f MeV, "
           "chi2/ndf=%.2f, median=%.2f, w68=%.2f MeV\n",
           fitCal.lo, fitCal.hi, fitCal.mu, fitCal.muErr,
           fitCal.sigma, fitCal.sigmaErr, fitCal.chi2ndf,
           fitCal.med, fitCal.w68);
  }
  if (fitFront.ok) {
    printf("[pi0] front-face raw centroid fit: mu=%.2f +- %.2f MeV, sigma=%.2f +- %.2f MeV\n",
           fitFront.mu, fitFront.muErr, fitFront.sigma, fitFront.sigmaErr);
  }
  if (fitCenter.ok) {
    printf("[pi0] centre-z raw centroid fit: mu=%.2f +- %.2f MeV, sigma=%.2f +- %.2f MeV\n",
           fitCenter.mu, fitCenter.muErr, fitCenter.sigma, fitCenter.sigmaErr);
  }

  const bool mainCal = havePos && fitCal.ok;
  drawMass(mainCal ? hMassCal : hMassRaw, mainCal ? fitCal : fitRaw,
           TString::Format("%s/pi0_mass.png", outDir),
           mainCal ? "Calibrated position (S-curve + L(E))" : "Raw centroid at event zbar");
  if (mainCal && fitRaw.ok) {
    drawMass(hMassRaw, fitRaw, TString::Format("%s/pi0_mass_raw.png", outDir),
             "Raw centroid at event zbar");
  }

  if (exFound) {
    TCanvas cEv("cPi0Event", "example pi0 event", 850, 750);
    cEv.SetLeftMargin(0.10); cEv.SetRightMargin(0.20);
    cEv.SetBottomMargin(0.12); cEv.SetTopMargin(0.12);
    gStyle->SetOptStat(0);
    TH2D hMap("hMap",
              TString::Format("Example 10 GeV #pi^{0} event (m_{#gamma#gamma} = %.1f MeV);x [mm];y [mm]",
                              exMass * 1000.0),
              10, -202.0, 202.0, 10, -202.0, 202.0);
    for (int iy = 0; iy < kN; ++iy)
      for (int ix = 0; ix < kN; ++ix)
        hMap.SetBinContent(ix + 1, iy + 1, exMap[iy][ix]);
    hMap.GetZaxis()->SetTitle("PS+ECAL [MeV]");
    // Suppress the very low-energy tails so the two showers are visible.
    hMap.SetMinimum(10.0);
    cEv.SetLogz();
    hMap.Draw("COLZ");
    const Cluster* cc[2] = {&exC1, &exC2};
    const int cols[2] = {kRed, kBlue};
    for (int k = 0; k < 2; ++k) {
      const double xc = (cc[k]->seedIx - kHalf) * kCell;
      const double yc = (cc[k]->seedIy - kHalf) * kCell;
      auto* box = new TBox(xc - 1.5 * kCell, yc - 1.5 * kCell,
                           xc + 1.5 * kCell, yc + 1.5 * kCell);
      box->SetLineColor(cols[k]);
      box->SetLineWidth(2);
      box->SetFillStyle(0);
      box->Draw("same");
      auto* mark = new TMarker(xc, yc, 29);
      mark->SetMarkerColor(cols[k]);
      mark->SetMarkerSize(1.8);
      mark->Draw("same");
    }
    TLatex txt;
    txt.SetNDC();
    txt.SetTextSize(0.032);
    txt.SetTextColor(kBlack);
    txt.DrawLatex(0.14, 0.84,
                  TString::Format("#gamma_{1}: E = %.2f GeV, #gamma_{2}: E = %.2f GeV",
                                  exE1, exE2));
    txt.DrawLatex(0.14, 0.79,
                  TString::Format("m_{#gamma#gamma} = %.1f MeV", exMass * 1000.0));
    cEv.Print(TString::Format("%s/pi0_event_display.png", outDir));
  }

  FILE* fp = fopen(TString::Format("%s/pi0_results.txt", outDir), "w");
  if (fp) {
    fprintf(fp, "pi0_events %lld\n", nTot);
    fprintf(fp, "pi0_reconstructed %lld\n", nPass);
    fprintf(fp, "pi0_efficiency %.8f\n", eff);
    fprintf(fp, "pi0_efficiency_err %.8f\n", effErr);
    fprintf(fp, "single_photon_events %d\n", singleN);
    fprintf(fp, "single_photon_fake %d\n", singleFake);
    fprintf(fp, "position_calibration %d\n", mainCal ? 1 : 0);
    fprintf(fp, "fail_no_second_peak %lld\n", nFailPeak);
    fprintf(fp, "fail_second_cluster_energy %lld\n", nFailClusterE);
    const MassFit& fm = mainCal ? fitCal : fitRaw;
    fprintf(fp, "mass_fit_lo_MeV %.8g\n", fm.lo);
    fprintf(fp, "mass_fit_hi_MeV %.8g\n", fm.hi);
    fprintf(fp, "mass_mean_MeV %.8g\n", fm.mu);
    fprintf(fp, "mass_mean_err_MeV %.8g\n", fm.muErr);
    fprintf(fp, "mass_sigma_MeV %.8g\n", fm.sigma);
    fprintf(fp, "mass_sigma_err_MeV %.8g\n", fm.sigmaErr);
    fprintf(fp, "mass_w68_MeV %.8g\n", fm.w68);
    fprintf(fp, "mass_chi2ndf %.8g\n", fm.chi2ndf);
    if (fitRaw.ok) {
      fprintf(fp, "# baseline raw-centroid fit\n");
      fprintf(fp, "raw_mass_mean_MeV %.8g\n", fitRaw.mu);
      fprintf(fp, "raw_mass_mean_err_MeV %.8g\n", fitRaw.muErr);
      fprintf(fp, "raw_mass_sigma_MeV %.8g\n", fitRaw.sigma);
      fprintf(fp, "raw_mass_sigma_err_MeV %.8g\n", fitRaw.sigmaErr);
      fprintf(fp, "raw_mass_w68_MeV %.8g\n", fitRaw.w68);
      fprintf(fp, "raw_mass_chi2ndf %.8g\n", fitRaw.chi2ndf);
    }
    if (fitCal.ok) {
      fprintf(fp, "# calibrated-position fit\n");
      fprintf(fp, "cal_mass_mean_MeV %.8g\n", fitCal.mu);
      fprintf(fp, "cal_mass_mean_err_MeV %.8g\n", fitCal.muErr);
      fprintf(fp, "cal_mass_sigma_MeV %.8g\n", fitCal.sigma);
      fprintf(fp, "cal_mass_sigma_err_MeV %.8g\n", fitCal.sigmaErr);
      fprintf(fp, "cal_mass_w68_MeV %.8g\n", fitCal.w68);
      fprintf(fp, "cal_mass_chi2ndf %.8g\n", fitCal.chi2ndf);
    }
    if (fitFront.ok) {
      fprintf(fp, "# front-face (z=-233.5 mm) raw-centroid fit\n");
      fprintf(fp, "front_mass_mean_MeV %.8g\n", fitFront.mu);
      fprintf(fp, "front_mass_sigma_MeV %.8g\n", fitFront.sigma);
    }
    if (fitCenter.ok) {
      fprintf(fp, "# geometric-centre (z=0) raw-centroid fit\n");
      fprintf(fp, "center_mass_mean_MeV %.8g\n", fitCenter.mu);
      fprintf(fp, "center_mass_sigma_MeV %.8g\n", fitCenter.sigma);
    }
    fclose(fp);
  }
}
