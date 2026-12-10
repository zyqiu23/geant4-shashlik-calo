// 能量刻度与分辨率拟合。
//
// 输入：reco.C 输出的 <name>_<E>GeV_reco.root（含 rec 树）
// 步骤：
//   1. 每个能量点对重建能量做高斯拟合，取 μ、σ
//   2. 线性刻度 E_true = a·μ + b
//   3. 用刻度后的能量算分辨率，拟合 σ(E)/E = sqrt(α²/E + β² + γ²/E²)
//
// 用法（服务器上）:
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

namespace {
// 能量分辨率的相对系统误差（拟合区间敏感度，见 resolution_check.C）
constexpr double kSysRel = 0.05;
const int kEnergies[] = {1, 2, 5, 10, 50, 100, 200, 300};
const int kNEnergy = sizeof(kEnergies) / sizeof(kEnergies[0]);

struct Point {
  double Etrue, mu, sigma, sigmaMu, sigmaSigma, n;
  bool ok;
};
}

void calib(const char* dir = ".", const char* outDir = "plots")
{
  gStyle->SetOptFit(1);
  gSystem->mkdir(outDir, kTRUE);

  std::vector<Point> pts;
  TCanvas cE("cE", "energy distributions", 900, 700);

  for (int i = 0; i < kNEnergy; ++i) {
    const int E = kEnergies[i];
    TString fn = TString::Format("%s/gamma_%dGeV_reco.root", dir, E);
    if (gSystem->AccessPathName(fn)) continue;

    TFile f(fn);
    TTree* t = (TTree*)f.Get("reco");
    if (!t) continue;

    // 先粗估中心，再迭代收窄拟合区间
    double mean = 0;
    t->Draw("E>>htmp(200,0,0)", "", "goff");
    auto* htmp = (TH1D*)gDirectory->Get("htmp");
    mean = htmp->GetMean();

    TH1D h(TString::Format("hE%d", E), TString::Format("%d GeV;E_{reco} [MeV];events", E),
           200, 0.5 * mean, 1.5 * mean);
    t->Draw(TString::Format("E>>hE%d", E), "", "goff");
    auto* hh = (TH1D*)gDirectory->Get(TString::Format("hE%d", E));

    double lo = 0.7 * mean, hi = 1.3 * mean;
    for (int it = 0; it < 3; ++it) {
      hh->Fit("gaus", "QN0", "", lo, hi);
      TF1* g0 = hh->GetFunction("gaus");
      if (!g0) break;
      const double mu = g0->GetParameter(1);
      const double sg = std::fabs(g0->GetParameter(2));
      if (sg <= 0) break;
      lo = mu - 3.0 * sg;
      hi = mu + 3.0 * sg;
    }
    hh->Fit("gaus", "Q0", "", lo, hi);
    TF1* g = hh->GetFunction("gaus");
    if (!g) { printf("[calib] %d GeV 拟合失败\n", E); continue; }

    Point p;
    p.Etrue   = E * 1000.0;                 // MeV
    p.mu      = g->GetParameter(1);
    p.sigma   = std::fabs(g->GetParameter(2));
    p.sigmaSigma = g->GetParError(2);
    p.sigmaMu = g->GetParError(1);
    p.n       = hh->GetEntries();
    p.ok      = true;
    pts.push_back(p);

    printf("[calib] %4d GeV: mu=%8.1f MeV  sigma=%6.1f MeV  sigma/mu=%5.2f%%  N=%d\n",
           E, p.mu, p.sigma, 100.0 * p.sigma / p.mu, (int)p.n);

    cE.cd();
    hh->SetTitle(TString::Format("%d GeV", E));
    hh->Draw("hist");
    g->Draw("same");
    cE.Print(TString::Format("%s/energy_%dGeV.png", outDir, E));
  }

  if (pts.size() < 2) { printf("[calib] 有效能量点不足，无法刻度\n"); return; }

  // ── 线性刻度：E_true = a·mu + b ──────────────────────
  const int n = pts.size();
  TGraphErrors gLin(n);
  for (int i = 0; i < n; ++i) {
    gLin.SetPoint(i, pts[i].mu, pts[i].Etrue);
    gLin.SetPointError(i, pts[i].sigmaMu, 0.0);
  }
  gLin.SetTitle("energy calibration;E_{reco} [MeV];E_{true} [MeV]");
  auto* fLin = new TF1("fLin", "[0]*x+[1]", 0, 400000);
  fLin->SetParameters(6.0, 0.0);
  gLin.Fit(fLin, "Q");
  const double a = fLin->GetParameter(0);
  const double b = fLin->GetParameter(1);
  printf("\n[calib] E_true = %.5f * mu + %.2f\n", a, b);
  printf("[calib] 采样比 1/a = %.4f\n", 1.0 / a);

  TCanvas cL("cL", "linearity", 800, 600);
  gLin.SetMarkerStyle(20);
  gLin.Draw("AP");
  fLin->Draw("same");
  cL.Print(TString::Format("%s/linearity.png", outDir));

  // ── 分辨率：sigma/E 对 E_true ─────────────────────────
  TGraphErrors gRes;
  int k = 0;
  for (int i = 0; i < n; ++i) {
    const double Ecal = a * pts[i].mu + b;          // 刻度后能量
    const double scal = a * pts[i].sigma;
    if (Ecal <= 0) continue;
    const double R = scal / Ecal;
    // 统计误差
    const double dStat = R * std::sqrt(
        std::pow(pts[i].sigmaMu / pts[i].mu, 2) +
        std::pow(pts[i].sigmaSigma / pts[i].sigma, 2));
    // 系统误差：高斯拟合区间（±2σ 还是 ±3σ）带来的差别，
    // 实测在 1 GeV 处约 5%，这里统一按 5% 计入，否则 chi2 会被统计误差撑爆
    const double dSys = kSysRel * R;
    const double dR = std::sqrt(dStat * dStat + dSys * dSys);
    gRes.SetPoint(k, Ecal, R);
    gRes.SetPointError(k, 0.0, dR);
    ++k;
  }
  gRes.SetTitle("energy resolution;E [MeV];#sigma(E)/E");

  // 三项公式。注意：本模拟没有电子学噪声，gamma 项物理上应为 0，
  // 但先做一次自由拟合作为对照，再固定 gamma=0 给出正式结果。
  auto* fFree = new TF1("fFree", "sqrt([0]*[0]/x + [1]*[1] + [2]*[2]/(x*x))", 500, 400000);
  fFree->SetParameters(3.0, 0.001, 0.0);
  fFree->SetParNames("alpha", "beta", "gamma");
  gRes.Fit(fFree, "Q0");
  printf("\n[calib] 自由拟合（三项全放）: alpha=%.3f+-%.3f  beta=%.4f+-%.4f  gamma=%.2f+-%.2f  chi2/ndf=%.2f\n",
         fFree->GetParameter(0), fFree->GetParError(0),
         fFree->GetParameter(1), fFree->GetParError(1),
         fFree->GetParameter(2), fFree->GetParError(2),
         fFree->GetChisquare() / std::max(1.0, (double)fFree->GetNDF()));

  // 正式结果：固定 gamma=0
  auto* fRes = new TF1("fRes", "sqrt([0]*[0]/x + [1]*[1])", 500, 400000);
  fRes->SetParameters(3.0, 0.001);
  fRes->SetParNames("alpha", "beta");
  gRes.Fit(fRes, "Q0");

  printf("[calib] 固定 gamma=0（无电子学噪声）: alpha=%.3f+-%.3f  beta=%.4f+-%.4f  chi2/ndf=%.2f\n",
         fRes->GetParameter(0), fRes->GetParError(0),
         fRes->GetParameter(1), fRes->GetParError(1),
         fRes->GetChisquare() / std::max(1.0, (double)fRes->GetNDF()));
  printf("[calib] 换算成 E 以 GeV 计: alpha = %.4f * sqrt(GeV), beta = %.4f\n",
         fRes->GetParameter(0) / std::sqrt(1000.0), fRes->GetParameter(1));

  TCanvas cR("cR", "resolution", 800, 600);
  gRes.SetMarkerStyle(20);
  gRes.Draw("AP");
  fRes->Draw("same");
  cR.SetLogx();
  cR.Print(TString::Format("%s/resolution.png", outDir));
}
