// Particle identification for 50 GeV gamma / e- / pi+.
//
// Design:
//   1. Hadron/EM separation uses the 3x3 visible energy E = PS + ECAL
//      (pi+ ~2.1 GeV vs EM ~8.3 GeV).  The PS contribution is part of E; a
//      separate PS-only cut is shown for comparison.
//   2. gamma/e separation uses a per-cell SPD 1-bit decision: the SPD signal
//      in the shower seed cell (defined by the 3x3 PS+ECAL maximum) is
//      compared with a threshold T.  The 3x3 SPD maximum is evaluated as a
//      cross-check readout; on our validation samples the seed cell gives the
//      better balanced accuracy.
//   3. The SPD threshold T is optimized on the training samples (data/<tag>);
//      the final criteria are evaluated on independent samples in
//      data/<tag>/valid.
//
// Usage:
//   root -l -b -q 'pid.C("~/g4work/data/<tag>", "~/g4work/data/<tag>/plots")'

#include "TFile.h"
#include "TTree.h"
#include "TH1D.h"
#include "TCanvas.h"
#include "TLegend.h"
#include "TGraph.h"
#include "TLine.h"
#include "TString.h"
#include "TSystem.h"
#include "TStyle.h"
#include <cmath>
#include <cstdio>

namespace {
constexpr double kMIP = 2.53;       // MeV, measured SPD MIP
constexpr double kEcut = 7750.0;    // MeV, joint-scan optimum (Ec scan up to 9 GeV)
constexpr int    kNCutScan = 9;
}

void pid(const char* dir, const char* outDir = "plots")
{
  const char* names[3] = {"gamma", "e", "pi"};
  const int colors[3] = {kBlue, kRed, kGreen + 2};
  const char* labels[3] = {"#gamma", "e^{-}", "#pi^{+}"};

  FILE* fout = nullptr;
  TFile* fTr[3] = {nullptr, nullptr, nullptr};
  TFile* fVa[3] = {nullptr, nullptr, nullptr};
  TTree* tr[3] = {nullptr, nullptr, nullptr};
  TTree* va[3] = {nullptr, nullptr, nullptr};
  double nTr[3] = {0, 0, 0}, nVa[3] = {0, 0, 0};
  bool hasValid = true;
  for (int i = 0; i < 3; ++i) {
    TString fn = TString::Format("%s/%s_50GeV_reco.root", dir, names[i]);
    fTr[i] = TFile::Open(fn);
    if (!fTr[i] || fTr[i]->IsZombie()) {
      printf("[pid] missing or unreadable %s\n", fn.Data());
      return;
    }
    tr[i] = (TTree*)fTr[i]->Get("reco");
    if (!tr[i]) { printf("[pid] no reco tree in %s\n", fn.Data()); return; }
    nTr[i] = tr[i]->GetEntries();
    TString vf = TString::Format("%s/valid/%s_50GeV_reco.root", dir, names[i]);
    if (gSystem->AccessPathName(vf)) {
      hasValid = false;
    } else {
      fVa[i] = TFile::Open(vf);
      va[i] = fVa[i] ? (TTree*)fVa[i]->Get("reco") : nullptr;
      if (va[i]) nVa[i] = va[i]->GetEntries();
      else hasValid = false;
    }
  }
  gSystem->mkdir(outDir, kTRUE);
  gStyle->SetOptStat(0);
  fout = fopen(TString::Format("%s/pid_results.txt", outDir), "w");

  // ── 1. Observables on the training samples ─────────────────────────────
  auto* cDist = new TCanvas("cDist", "PID observables", 1200, 800);
  cDist->Divide(2, 2);
  TH1D* hSpd[3]; TH1D* hPs[3]; TH1D* hEcal[3]; TH1D* hE[3];
  for (int i = 0; i < 3; ++i) {
    hSpd[i]  = new TH1D(TString::Format("hSpd%d", i), ";SPD seed cell [MeV];events", 100, 0, 20);
    hPs[i]   = new TH1D(TString::Format("hPs%d", i),  ";PS 3x3 / MIP;events", 100, 0, 150);
    hEcal[i] = new TH1D(TString::Format("hEcal%d", i), ";ECAL 3x3 [MeV];events", 100, 0, 10000);
    hE[i]    = new TH1D(TString::Format("hE%d", i),   ";E = PS+ECAL [MeV];events", 100, 0, 10000);
    tr[i]->Draw(TString::Format("spdSeed>>hSpd%d", i), "", "goff");
    tr[i]->Draw(TString::Format("psE/%g>>hPs%d", kMIP, i), "", "goff");
    tr[i]->Draw(TString::Format("ecalE>>hEcal%d", i), "", "goff");
    tr[i]->Draw(TString::Format("E>>hE%d", i), "", "goff");
    printf("%-6s N=%5.0f  SPDseed mean=%5.2f MeV  PS/MIP mean=%5.1f  "
           "ECAL mean=%7.1f MeV  E mean=%7.1f MeV\n",
           names[i], nTr[i], hSpd[i]->GetMean(), hPs[i]->GetMean(),
           hEcal[i]->GetMean(), hE[i]->GetMean());
  }
  for (int j = 0; j < 4; ++j) {
    cDist->cd(j + 1);
    gPad->SetLogy();
    double max = 0;
    for (int i = 0; i < 3; ++i) {
      TH1D* h = (j == 0) ? hSpd[i] : (j == 1) ? hPs[i] : (j == 2) ? hEcal[i] : hE[i];
      max = std::max(max, h->GetMaximum());
    }
    auto* leg = new TLegend(0.58, 0.76, 0.88, 0.98);
    leg->SetBorderSize(0);
    for (int i = 0; i < 3; ++i) {
      TH1D* h = (j == 0) ? hSpd[i] : (j == 1) ? hPs[i] : (j == 2) ? hEcal[i] : hE[i];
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

  // ── 2. SPD threshold scan (training gamma/e) ───────────────────────────
  auto* gEff = new TGraph();
  auto* gFake = new TGraph();
  gEff->SetName("gEff"); gFake->SetName("gFake");
  int k = 0;
  double bestT = 0.0, bestDiff = -1.0;
  printf("\nSPD threshold scan (training, seed cell):\n%8s %12s %14s %12s\n",
         "T[MeV]", "e eff", "gamma fake", "e-fake");
  for (double T = 0.0; T <= 6.0001; T += 0.25) {
    const double eff = tr[1]->GetEntries(TString::Format("spdSeed>%g", T)) / nTr[1];
    const double fake = tr[0]->GetEntries(TString::Format("spdSeed>%g", T)) / nTr[0];
    gEff->SetPoint(k, T, eff);
    gFake->SetPoint(k, T, fake);
    ++k;
    if (eff - fake > bestDiff) { bestDiff = eff - fake; bestT = T; }
    if (std::fabs(T - std::round(T)) < 1e-6) {
      printf("%8.1f %11.1f%% %13.1f%% %11.1f%%\n", T, 100 * eff, 100 * fake, 100 * (eff - fake));
    }
  }
  printf("Best SPD threshold (seed cell): T=%.2f MeV (e eff - gamma fake = %.1f%%)\n",
         bestT, 100 * bestDiff);

  auto* cScan = new TCanvas("cScan", "SPD threshold scan", 850, 650);
  cScan->SetLeftMargin(0.12); cScan->SetRightMargin(0.05);
  cScan->SetTopMargin(0.15); cScan->SetBottomMargin(0.15);
  gEff->SetTitle("SPD threshold optimisation (training);T [MeV];fraction");
  gEff->SetLineColor(kRed); gEff->SetLineWidth(2); gEff->SetMarkerStyle(20); gEff->SetMarkerColor(kRed);
  gFake->SetLineColor(kBlue); gFake->SetLineWidth(2); gFake->SetMarkerStyle(24); gFake->SetMarkerColor(kBlue);
  gEff->SetMinimum(0.0); gEff->SetMaximum(1.05);
  gEff->Draw("ALP");
  gFake->Draw("LP same");
  TLine line(bestT, 0.0, bestT, 1.05);
  line.SetLineStyle(2); line.SetLineColor(kGray + 2); line.Draw("same");
  auto* legScan = new TLegend(0.55, 0.72, 0.88, 0.88);
  legScan->SetBorderSize(0);
  legScan->AddEntry(gEff, "e^{-} efficiency", "lp");
  legScan->AddEntry(gFake, "#gamma fake (mis-ID as e^{-})", "lp");
  legScan->AddEntry(&line, TString::Format("chosen T = %.2f MeV", bestT), "l");
  legScan->Draw();
  cScan->Print(TString::Format("%s/pid_spd_scan.png", outDir));

  // ROC: x = gamma fake rate, y = e efficiency (same scan points).
  {
    auto* gRoc = new TGraph();
    for (int i = 0; i < gEff->GetN(); ++i) {
      double t, eff, fake;
      gEff->GetPoint(i, t, eff);
      gFake->GetPoint(i, t, fake);
      gRoc->SetPoint(i, fake, eff);
    }
    auto* cRoc = new TCanvas("cRoc", "SPD ROC", 600, 600);
    gRoc->SetTitle("50 GeV: SPD (seed cell) ROC;gamma fake rate;e efficiency");
    gRoc->SetLineWidth(2); gRoc->SetMarkerStyle(20);
    gRoc->Draw("ALP");
    cRoc->Print(TString::Format("%s/pid_roc.png", outDir));
  }

  // SPD readout comparison at the chosen threshold.
  printf("\nSPD readout comparison at T=%.2f MeV:\n", bestT);
  for (const char* v : {"spdMax", "spdSeed"}) {
    const double eff = tr[1]->GetEntries(TString::Format("%s>%g", v, bestT)) / nTr[1];
    const double fake = tr[0]->GetEntries(TString::Format("%s>%g", v, bestT)) / nTr[0];
    const double score = eff - fake;
    double veff = 0.0, vfake = 0.0;
    if (hasValid) {
      veff = va[1]->GetEntries(TString::Format("%s>%g", v, bestT)) / nVa[1];
      vfake = va[0]->GetEntries(TString::Format("%s>%g", v, bestT)) / nVa[0];
    }
    printf("  %-8s train: e eff=%.1f%%  gamma fake=%.1f%%  Youden=%.1f%%",
           v, 100 * eff, 100 * fake, 100 * score);
    if (hasValid) printf(" | valid: e eff=%.1f%%  gamma fake=%.1f%%  Youden=%.1f%%",
                         100 * veff, 100 * vfake, 100 * (veff - vfake));
    printf("\n");
    if (fout) {
      fprintf(fout, "%s_train_e_eff %.8f\n", v, eff);
      fprintf(fout, "%s_train_gamma_fake %.8f\n", v, fake);
      if (hasValid) {
        fprintf(fout, "%s_valid_e_eff %.8f\n", v, veff);
        fprintf(fout, "%s_valid_gamma_fake %.8f\n", v, vfake);
      }
    }
  }

  // ── 3. Hadron/EM separation: total PS+ECAL visible energy ──────────────
  printf("\nHadron/EM separation: E = PS+ECAL (E<cut -> pi+), training:\n%8s %12s %14s %10s\n",
         "Ecut", "pi eff", "gamma mis", "e mis");
  for (double cut = 3000; cut <= 9000; cut += 250) {
    const double pi = tr[2]->GetEntries(TString::Format("E<%g", cut)) / nTr[2];
    const double ga = tr[0]->GetEntries(TString::Format("E<%g", cut)) / nTr[0];
    const double el = tr[1]->GetEntries(TString::Format("E<%g", cut)) / nTr[1];
    printf("%8.0f %11.1f%% %13.1f%% %9.1f%%\n", cut, 100 * pi, 100 * ga, 100 * el);
  }

  // ── 3b. Joint (Ecut, T) scan: maximise three-class balanced accuracy on
  //        the training sample only (our addition; the nominal criterion above
  //        fixes Ecut=7.75 GeV and optimises T by Youden).
  {
    double jE = 0, jT = 0, jScore = -1, jG = 0, jEl = 0, jPi = 0;
    if (fout) fprintf(fout, "# joint_scan: Ecut[MeV] Tbest[MeV] three-class accuracy\n");
    for (double Ec = 3000; Ec <= 9000; Ec += 250) {
      double ecBest = -1.0, ecT = 0.0;
      for (double T = 0.0; T <= 5.0; T += 0.25) {
        const double pi = tr[2]->GetEntries(TString::Format("E<%g", Ec)) / nTr[2];
        const double ga = tr[0]->GetEntries(TString::Format("E>=%g && spdSeed<=%g", Ec, T)) / nTr[0];
        const double el = tr[1]->GetEntries(TString::Format("E>=%g && spdSeed>%g", Ec, T)) / nTr[1];
        const double sc = (pi + ga + el) / 3.0;
        if (sc > ecBest) { ecBest = sc; ecT = T; }
        if (sc > jScore) { jScore = sc; jE = Ec; jT = T; jG = ga; jEl = el; jPi = pi; }
      }
      printf("  joint scan: Ec=%5.0f MeV  T*=%.2f MeV  acc=%.2f%%\n", Ec, ecT, 100 * ecBest);
      if (fout) fprintf(fout, "joint_scan %6.0f %5.2f %.8f\n", Ec, ecT, ecBest);
    }
    printf("\nJoint (Ecut,T) optimum (training, 3-class balanced accuracy): "
           "Ecut=%.0f MeV T=%.2f MeV -> %.2f%% (gamma %.1f%%, e %.1f%%, pi %.1f%%)\n",
           jE, jT, 100 * jScore, 100 * jG, 100 * jEl, 100 * jPi);
    if (hasValid) {
      const double vg = va[0]->GetEntries(TString::Format("E>=%g && spdSeed<=%g", jE, jT)) / nVa[0];
      const double ve = va[1]->GetEntries(TString::Format("E>=%g && spdSeed>%g", jE, jT)) / nVa[1];
      const double vp = va[2]->GetEntries(TString::Format("E<%g", jE)) / nVa[2];
      printf("  validation at joint optimum: gamma %.1f%%, e %.1f%%, pi %.1f%% -> avg %.2f%%\n",
             100 * vg, 100 * ve, 100 * vp, 100 * (vg + ve + vp) / 3.0);
    }
    if (fout) {
      fprintf(fout, "# our added joint (Ecut,T) scan\n");
      fprintf(fout, "joint_Ecut_MeV %.8g\njoint_T_MeV %.8g\njoint_train_accuracy %.8f\n",
              jE, jT, jScore);
    }
  }

  // ── 4. Full criterion and confusion matrices ───────────────────────────
  auto evaluate = [&](TTree** ts, double* nn, const char* tag) {
    double c[3][3] = {{0}};
    for (int i = 0; i < 3; ++i) {
      const double nPi = ts[i]->GetEntries(TString::Format("E<%g", kEcut));
      const double nEl = ts[i]->GetEntries(TString::Format("E>=%g && spdSeed>%g", kEcut, bestT));
      const double nGa = ts[i]->GetEntries(TString::Format("E>=%g && spdSeed<=%g", kEcut, bestT));
      c[i][0] = nGa; c[i][1] = nEl; c[i][2] = nPi;
    }
    printf("\nConfusion matrix [%s] (E<%.0f MeV -> pi; otherwise SPD seed > %.2f MeV -> e):\n",
           tag, kEcut, bestT);
    printf("%10s %10s %10s %10s %12s\n", "true", "gamma", "e", "pi", "efficiency");
    double trace = 0.0, total = 0.0;
    for (int i = 0; i < 3; ++i) {
      const double n = nn[i];
      double err = 0.0;
      if (i == 0) err = std::sqrt((c[i][0] / n) * (1 - c[i][0] / n) / n);
      if (i == 1) err = std::sqrt((c[i][1] / n) * (1 - c[i][1] / n) / n);
      if (i == 2) err = std::sqrt((c[i][2] / n) * (1 - c[i][2] / n) / n);
      const double eff = c[i][i] / n;
      printf("%10s %9.1f%% %9.1f%% %9.1f%% %7.1f%% +- %.1f%%\n",
             names[i], 100 * c[i][0] / n, 100 * c[i][1] / n, 100 * c[i][2] / n,
             100 * eff, 100 * err);
      trace += c[i][i];
      total += n;
      if (fout) {
        fprintf(fout, "%s_%s_eff %.8f\n", tag, names[i], eff);
        fprintf(fout, "%s_%s_to_gamma %.8f\n", tag, names[i], c[i][0] / n);
        fprintf(fout, "%s_%s_to_e %.8f\n", tag, names[i], c[i][1] / n);
        fprintf(fout, "%s_%s_to_pi %.8f\n", tag, names[i], c[i][2] / n);
      }
    }
    const double acc = trace / total;
    const double accErr = std::sqrt(acc * (1 - acc) / total);
    printf("average correct = %.2f%% +- %.2f%%\n", 100 * acc, 100 * accErr);
    if (fout) fprintf(fout, "%s_overall_accuracy %.8f\n", tag, acc);
  };

  if (fout) {
    fprintf(fout, "# PID: 50 GeV gamma / e / pi; E = PS+ECAL; SPD readout = seed cell\n");
    fprintf(fout, "spd_threshold_MeV %.8g\n", bestT);
    fprintf(fout, "energy_cut_MeV %.8g\n", kEcut);
  }
  evaluate(tr, nTr, "training");
  if (hasValid) evaluate(va, nVa, "validation");

  // ── 5. PS-only comparison ───────────────────────────────────────────────
  printf("\nPS-only hadron/EM test (PS 3x3/MIP < cut -> pi+), training:\n%8s %12s %14s %10s\n",
         "PScut", "pi eff", "gamma mis", "e mis");
  for (double cut = 5.0; cut <= 30.0; cut += 5.0) {
    const double pi = tr[2]->GetEntries(TString::Format("psE/%g<%g", kMIP, cut)) / nTr[2];
    const double ga = tr[0]->GetEntries(TString::Format("psE/%g<%g", kMIP, cut)) / nTr[0];
    const double el = tr[1]->GetEntries(TString::Format("psE/%g<%g", kMIP, cut)) / nTr[1];
    printf("%8.0f %11.1f%% %13.1f%% %9.1f%%\n", cut, 100 * pi, 100 * ga, 100 * el);
  }

  printf("\nWrote %s/pid_results.txt\n", outDir);
  if (fout) fclose(fout);
  for (int i = 0; i < 3; ++i) {
    if (fTr[i]) fTr[i]->Close();
    if (fVa[i]) fVa[i]->Close();
  }
}
