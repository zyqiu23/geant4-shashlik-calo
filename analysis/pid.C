// 粒子鉴别：区分 50 GeV 的 γ、e⁻、π⁺
//
// 设计：
//   1. 强子/电磁：用 ECAL 可见能量（π⁺ 约 2 GeV vs 电磁 8.3 GeV）；PS 作为物理对照
//   2. γ/e：用 SPD 的 seed cell 能量（比 3×3 最大值更干净），阈值扫描
//   3. 判据在"训练样本"(data/<tag>) 上确定，在"验证样本"(data/<tag>/valid) 上评估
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
#include <vector>

namespace {
constexpr double kMIP = 2.53;   // MeV，实测的 SPD MIP
}

void pid(const char* dir, const char* outDir = "plots")
{
  const char* names[3] = {"gamma", "e", "pi"};
  const int colors[3] = {kBlue, kRed, kGreen + 2};
  const char* labels[3] = {"#gamma", "e^{-}", "#pi^{+}"};

  auto Open = [&](const char* sub, int i) -> TFile* {
    TString fn = TString::Format("%s/%s/%s_50GeV_reco.root",
                                 dir, sub, names[i]);
    TFile* f = TFile::Open(fn);
    if (!f || f->IsZombie()) return nullptr;
    return f;
  };

  // 训练与验证样本
  TFile* fTr[3]; TFile* fVa[3];
  TTree* tr[3]; TTree* va[3];
  double nTr[3], nVa[3];
  bool hasValid = true;
  for (int i = 0; i < 3; ++i) {
    fTr[i] = TFile::Open(TString::Format("%s/%s_50GeV_reco.root", dir, names[i]));
    tr[i] = (TTree*)fTr[i]->Get("reco");
    nTr[i] = tr[i]->GetEntries();
    TString vf = TString::Format("%s/valid/%s_50GeV_reco.root", dir, names[i]);
    if (gSystem->AccessPathName(vf)) { hasValid = false; fVa[i] = nullptr; va[i] = nullptr; }
    else {
      fVa[i] = TFile::Open(vf);
      va[i] = (TTree*)fVa[i]->Get("reco");
      nVa[i] = va[i]->GetEntries();
    }
  }
  gSystem->mkdir(outDir, kTRUE);

  // ── 1. 分布（用训练样本）──────────────────────────────
  auto* cDist = new TCanvas("cDist", "PID observables", 1200, 420);
  cDist->Divide(3, 1);
  TH1D* hSpd[3]; TH1D* hPs[3]; TH1D* hE[3];
  for (int i = 0; i < 3; ++i) {
    hSpd[i] = new TH1D(TString::Format("hSpd%d", i), ";SPD seed cell [MeV];events", 100, 0, 20);
    hPs[i]  = new TH1D(TString::Format("hPs%d", i),  ";PS energy / MIP;events", 100, 0, 150);
    hE[i]   = new TH1D(TString::Format("hE%d", i),   ";reconstructed E [MeV];events", 100, 0, 10000);
    tr[i]->Draw(TString::Format("spdSeed>>hSpd%d", i), "", "goff");
    tr[i]->Draw(TString::Format("psE/%g>>hPs%d", kMIP, i), "", "goff");
    tr[i]->Draw(TString::Format("E>>hE%d", i), "", "goff");

    printf("%-6s N=%5.0f  SPDmax mean=%5.2f  PS/MIP mean=%5.1f  E mean=%7.1f\n",
           names[i], nTr[i], hSpd[i]->GetMean(), hPs[i]->GetMean(), hE[i]->GetMean());
  }
  for (int j = 0; j < 3; ++j) {
    cDist->cd(j + 1);
    gPad->SetLogy();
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
    leg->Draw();
  }
  cDist->Print(TString::Format("%s/pid_distributions.png", outDir));

  // ── 2. SPD 阈值扫描（仅电磁样本）────────────────────────
  auto* gEff = new TGraph();
  auto* gFake = new TGraph();
  std::vector<double> vT, vEff, vFake;
  int k = 0;
  double bestT = 2.25, bestDiff = -1;
  printf("\nSPD 阈值扫描（训练样本）:\n%8s %12s %14s %12s\n", "T[MeV]", "e eff", "gamma fake", "e-fake");
  for (double T = 0.0; T <= 6.0; T += 0.25) {
    const double eff  = tr[1]->GetEntries(TString::Format("spdSeed>%g", T)) / nTr[1];
    const double fake = tr[0]->GetEntries(TString::Format("spdSeed>%g", T)) / nTr[0];
    gEff->SetPoint(k, T, eff);
    gFake->SetPoint(k, T, fake);
    vT.push_back(T); vEff.push_back(eff); vFake.push_back(fake);
    ++k;
    if (eff - fake > bestDiff) { bestDiff = eff - fake; bestT = T; }
    if (std::fabs(T - std::round(T)) < 1e-6) {
      printf("%8.1f %11.1f%% %13.1f%% %11.1f%%\n", T, 100 * eff, 100 * fake, 100 * (eff - fake));
    }
  }
  printf("最优 SPD 阈值（seed cell）: T=%.2f MeV （e eff - gamma fake 最大，%.1f%%）\n", bestT, 100 * bestDiff);

  // 阈值扫描图：e 效率 / γ 误判率 vs T
  {
    auto* cScan = new TCanvas("cScan", "SPD threshold scan", 800, 600);
    gEff->SetTitle("50 GeV: SPD threshold scan (training);T [MeV];efficiency / fake rate");
    gEff->SetLineColor(kBlue + 1); gEff->SetLineWidth(2); gEff->SetMarkerStyle(20);
    gFake->SetLineColor(kRed);     gFake->SetLineWidth(2); gFake->SetMarkerStyle(24);
    gEff->Draw("ALP");
    gFake->Draw("LP same");
    gEff->SetMinimum(0); gEff->SetMaximum(1.05);
    auto* leg = new TLegend(0.62, 0.2, 0.88, 0.4);
    leg->SetBorderSize(0);
    leg->AddEntry(gEff, "e^{-} efficiency (spdSeed > T)", "lp");
    leg->AddEntry(gFake, "#gamma fake rate", "lp");
    leg->Draw();
    cScan->Print(TString::Format("%s/pid_spd_scan.png", outDir));
  }

  // ROC：横轴 gamma fake rate，纵轴 e efficiency
  {
    auto* gRoc = new TGraph();
    for (size_t j = 0; j < vT.size(); ++j) gRoc->SetPoint((int)j, vFake[j], vEff[j]);
    auto* cRoc = new TCanvas("cRoc", "SPD ROC", 600, 600);
    gRoc->SetTitle("50 GeV: SPD (seed cell) ROC;gamma fake rate;e efficiency");
    gRoc->SetLineWidth(2); gRoc->SetMarkerStyle(20);
    gRoc->Draw("ALP");
    cRoc->Print(TString::Format("%s/pid_roc.png", outDir));
  }

  printf("\nSPD 读法对比（训练样本，T=2.25 MeV）:\n");
  for (const char* v : {"spdMax", "spdSeed"}) {
    const double eff  = tr[1]->GetEntries(TString::Format("%s>2.25", v)) / nTr[1];
    const double fake = tr[0]->GetEntries(TString::Format("%s>2.25", v)) / nTr[0];
    printf("  %-8s e eff=%.1f%%  gamma fake=%.1f%%  Youden=%.1f%%\n",
           v, 100 * eff, 100 * fake, 100 * (eff - fake));
  }

  // ── 3. 联合优化 (Ecut, SPD 阈值) ─────────────────────────
  // 目标：三类等先验下的平均正确率（balanced accuracy）
  //       acc = (eff_gamma + eff_e + eff_pi) / 3
  // 只在训练样本上选，再拿到验证样本上评估，避免在同一样本上既调参又报结果
  printf("\nECAL 能量判据（E<cut 判 pi，训练样本）:\n%8s %12s %14s %10s\n",
         "Ecut", "pi eff", "gamma mis", "e mis");
  for (double cut = 3000; cut <= 8000; cut += 500) {
    const double pi = tr[2]->GetEntries(TString::Format("E<%g", cut)) / nTr[2];
    const double ga = tr[0]->GetEntries(TString::Format("E<%g", cut)) / nTr[0];
    const double el = tr[1]->GetEntries(TString::Format("E<%g", cut)) / nTr[1];
    printf("%8.0f %11.1f%% %13.1f%% %9.1f%%\n", cut, 100 * pi, 100 * ga, 100 * el);
  }

  double bestE = 5000, bestScore = -1;
  double bestG = 0, bestEl = 0, bestPi = 0;
  for (double Ec = 3000; Ec <= 7500; Ec += 250) {
    const double piEff = tr[2]->GetEntries(TString::Format("E<%g", Ec)) / nTr[2];
    for (double T = 0.0; T <= 5.0; T += 0.25) {
      const double gEff = tr[0]->GetEntries(TString::Format("E>=%g && spdSeed<=%g", Ec, T)) / nTr[0];
      const double eEff = tr[1]->GetEntries(TString::Format("E>=%g && spdSeed>%g", Ec, T)) / nTr[1];
      const double score = (gEff + eEff + piEff) / 3.0;
      if (score > bestScore) {
        bestScore = score; bestE = Ec; bestT = T;
        bestG = gEff; bestEl = eEff; bestPi = piEff;
      }
    }
  }
  printf("联合最优: Ecut=%.0f MeV, T=%.2f MeV -> 训练平均正确率 %.1f%% "
         "(gamma %.1f%%, e %.1f%%, pi %.1f%%)\n",
         bestE, bestT, 100 * bestScore, 100 * bestG, 100 * bestEl, 100 * bestPi);

  // ── 4. 完整判据 + 混淆矩阵（训练 / 验证）────────────────
  auto confusion = [&](TTree** ts, double* nn, const char* tag) {
    printf("\n混淆矩阵 [%s]（E<%.0f 判 pi；其余 SPD>%.2f 判 e）：\n", tag, bestE, bestT);
    printf("%10s %8s %8s %8s %10s\n", "true", "gamma", "e", "pi", "eff");
    for (int i = 0; i < 3; ++i) {
      const double nPi = ts[i]->GetEntries(TString::Format("E<%g", bestE));
      const double nEl = ts[i]->GetEntries(TString::Format("E>=%g && spdSeed>%g", bestE, bestT));
      const double nGa = ts[i]->GetEntries(TString::Format("E>=%g && spdSeed<=%g", bestE, bestT));
      const double eff = (i == 0) ? nGa : (i == 1) ? nEl : nPi;
      const double n = nn[i];
      const double p = eff / n;
      const double err = std::sqrt(p * (1 - p) / n) * 100;
      printf("%10s %7.1f%% %7.1f%% %7.1f%% %7.1f%% +- %.1f%%\n",
             names[i], 100 * nGa / n, 100 * nEl / n, 100 * nPi / n, 100 * p, err);
    }
  };
  confusion(tr, nTr, "training");
  if (hasValid) confusion(va, nVa, "validation");

  // ── 5. PS 判据的对照（说明为什么不用 PS 做最终强子判据）──
  printf("\nPS 判据对照（训练样本，PS/MIP < cut 判 pi）：\n%8s %12s %14s %10s\n",
         "PScut", "pi eff", "gamma mis", "e mis");
  for (double cut = 5.0; cut <= 30.0; cut += 5.0) {
    const double pi = tr[2]->GetEntries(TString::Format("psE/%g<%g", kMIP, cut)) / nTr[2];
    const double ga = tr[0]->GetEntries(TString::Format("psE/%g<%g", kMIP, cut)) / nTr[0];
    const double el = tr[1]->GetEntries(TString::Format("psE/%g<%g", kMIP, cut)) / nTr[1];
    printf("%8.0f %11.1f%% %13.1f%% %9.1f%%\n", cut, 100 * pi, 100 * ga, 100 * el);
  }

  for (int i = 0; i < 3; ++i) {
    fTr[i]->Close();
    if (fVa[i]) fVa[i]->Close();
  }
}
