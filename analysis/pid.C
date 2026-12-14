// 粒子鉴别：用 SPD / PS / ECAL 区分 50 GeV 的 γ、e⁻、π⁺
//
// 数据：~/g4work/data/<tag>/{gamma,e,pi}_50GeV_reco.root，各 2000 事例
//
// 判据（按物理：电磁/强子 → 带电/中性）：
//   E < Ecut            → π⁺        （强子可见能量只有电磁的约 1/4）
//   E >= Ecut, SPD > T  → e⁻        （带电粒子在 SPD 留 MIP）
//   E >= Ecut, SPD <= T → γ         （中性，SPD 无信号）
//
// 用法:
//   root -l -b -q 'pid.C("~/g4work/data/<tag>", "~/g4work/data/<tag>/plots")'

#include "TFile.h"
#include "TTree.h"
#include "TH1D.h"
#include "TCanvas.h"
#include "TLegend.h"
#include "TGraph.h"
#include "TString.h"
#include "TSystem.h"
#include <cmath>

namespace {
constexpr double kMIP = 2.53;   // MeV，实测的 SPD MIP
}

void pid(const char* dir, const char* outDir = "plots")
{
  const char* names[3] = {"gamma", "e", "pi"};
  const char* labels[3] = {"#gamma", "e^{-}", "#pi^{+}"};
  const int colors[3] = {kBlue, kRed, kGreen + 2};

  TFile* files[3];
  TTree* trees[3];
  double n[3];

  for (int i = 0; i < 3; ++i) {
    files[i] = TFile::Open(TString::Format("%s/%s_50GeV_reco.root", dir, names[i]));
    trees[i] = (TTree*)files[i]->Get("reco");
    n[i] = trees[i]->GetEntries();
  }
  gSystem->mkdir(outDir, kTRUE);

  // ── 1. 三个量的分布 ────────────────────────────────────
  auto* cDist = new TCanvas("cDist", "PID observables", 1200, 420);
  cDist->Divide(3, 1);

  TH1D* hSpd[3]; TH1D* hPs[3]; TH1D* hE[3];
  for (int i = 0; i < 3; ++i) {
    hSpd[i] = new TH1D(TString::Format("hSpd%d", i), ";SPD max per cell [MeV];events", 100, 0, 20);
    hPs[i]  = new TH1D(TString::Format("hPs%d", i),  ";PS energy / MIP;events", 100, 0, 150);
    hE[i]   = new TH1D(TString::Format("hE%d", i),   ";reconstructed E [MeV];events", 100, 0, 10000);

    trees[i]->Draw(TString::Format("spdMax>>hSpd%d", i), "", "goff");
    trees[i]->Draw(TString::Format("psE/%g>>hPs%d", kMIP, i), "", "goff");
    trees[i]->Draw(TString::Format("E>>hE%d", i), "", "goff");

    printf("%-6s N=%5.0f  SPDmax mean=%5.2f  PS/MIP mean=%5.1f  E mean=%7.1f\n",
           names[i], n[i], hSpd[i]->GetMean(), hPs[i]->GetMean(), hE[i]->GetMean());
  }

  for (int j = 0; j < 3; ++j) {
    cDist->cd(j + 1);
    gPad->SetLogy();
    TH1D* first = (j == 0) ? hSpd[0] : (j == 1) ? hPs[0] : hE[0];
    double max = 0;
    for (int i = 0; i < 3; ++i) {
      TH1D* h = (j == 0) ? hSpd[i] : (j == 1) ? hPs[i] : hE[i];
      max = std::max(max, h->GetMaximum());
    }
    auto* leg = new TLegend(0.62, 0.78, 0.88, 0.98);
    leg->SetBorderSize(0);
    for (int i = 0; i < 3; ++i) {
      TH1D* h = (j == 0) ? hSpd[i] : (j == 1) ? hPs[i] : hE[i];
      h->SetLineColor(colors[i]);
      h->SetLineWidth(2);
      h->SetMaximum(max * 3.0);
      if (i == 0) h->Draw("hist");
      else        h->Draw("hist same");
      leg->AddEntry(h, labels[i], "l");
    }
    (void)first;
    leg->Draw();
  }
  cDist->Print(TString::Format("%s/pid_distributions.png", outDir));

  // ── 2. SPD 阈值扫描：e 效率 vs γ 误判（只看电磁样本）───
  auto* cRoc = new TCanvas("cRoc", "SPD threshold", 900, 420);
  cRoc->Divide(2, 1);
  auto* gEff = new TGraph();
  auto* gFake = new TGraph();
  auto* gDiff = new TGraph();

  printf("\nSPD 阈值扫描:\n%8s %12s %14s %12s\n", "T[MeV]", "e eff", "gamma fake", "e-fake");
  double bestT = -1, bestDiff = -1;
  int k = 0;
  for (double T = 0.0; T <= 6.0; T += 0.25) {
    const double eff  = trees[1]->GetEntries(TString::Format("spdMax>%g", T)) / n[1];
    const double fake = trees[0]->GetEntries(TString::Format("spdMax>%g", T)) / n[0];
    gEff->SetPoint(k, T, eff);
    gFake->SetPoint(k, T, fake);
    gDiff->SetPoint(k, T, eff - fake);
    ++k;
    if (eff - fake > bestDiff) { bestDiff = eff - fake; bestT = T; }
    if (std::fabs(T - std::round(T)) < 1e-6) {
      printf("%8.1f %11.1f%% %13.1f%% %11.1f%%\n", T, 100 * eff, 100 * fake, 100 * (eff - fake));
    }
  }
  printf("最优 SPD 阈值（最大化 e eff - gamma fake）: T = %.2f MeV, 差值 = %.1f%%\n", bestT, 100 * bestDiff);

  cRoc->cd(1);
  gEff->SetTitle("SPD threshold scan;T [MeV];rate");
  gEff->SetLineColor(kRed); gEff->SetLineWidth(2);
  gEff->Draw("AL");
  gFake->SetLineColor(kBlue); gFake->SetLineWidth(2);
  gFake->Draw("same L");
  auto* leg2 = new TLegend(0.55, 0.70, 0.88, 0.88);
  leg2->AddEntry(gEff, "e^{-} efficiency", "l");
  leg2->AddEntry(gFake, "#gamma fake rate", "l");
  leg2->Draw();

  cRoc->cd(2);
  gDiff->SetTitle("Youden index;T [MeV];eff - fake");
  gDiff->SetLineColor(kBlack); gDiff->SetLineWidth(2);
  gDiff->Draw("AL");
  cRoc->Print(TString::Format("%s/pid_spd_scan.png", outDir));

  // ── 3. ECAL 能量判据：E < Ecut 判 π⁺ ───────────────────
  printf("\nECAL 能量判据（E < cut 判为 pi）:\n%8s %12s %14s %10s\n", "Ecut", "pi eff", "gamma mis", "e mis");
  double bestE = 5000;
  for (double cut = 3000; cut <= 7000; cut += 500) {
    const double pi = trees[2]->GetEntries(TString::Format("E<%g", cut)) / n[2];
    const double ga = trees[0]->GetEntries(TString::Format("E<%g", cut)) / n[0];
    const double el = trees[1]->GetEntries(TString::Format("E<%g", cut)) / n[1];
    printf("%8.0f %11.1f%% %13.1f%% %9.1f%%\n", cut, 100 * pi, 100 * ga, 100 * el);
  }

  // ── 4. 完整判据 + 混淆矩阵 ──────────────────────────────
  const double Ecut = bestE;
  printf("\n混淆矩阵（E < %.0f MeV 判 pi，其余 SPD > %.2f MeV 判 e）:\n", Ecut, bestT);
  printf("%10s %8s %8s %8s %8s\n", "true", "gamma", "e", "pi", "eff");

  for (int i = 0; i < 3; ++i) {
    const double nPi = trees[i]->GetEntries(TString::Format("E<%g", Ecut));
    const double nEl = trees[i]->GetEntries(TString::Format("E>=%g && spdMax>%g", Ecut, bestT));
    const double nGa = trees[i]->GetEntries(TString::Format("E>=%g && spdMax<=%g", Ecut, bestT));
    const double eff = (i == 0) ? nGa : (i == 1) ? nEl : nPi;
    printf("%10s %7.1f%% %7.1f%% %7.1f%% %7.1f%%\n",
           names[i], 100 * nGa / n[i], 100 * nEl / n[i], 100 * nPi / n[i], 100 * eff / n[i]);
  }

  for (int i = 0; i < 3; ++i) files[i]->Close();
}
