// PS+ECAL visible-energy cut optimisation for pi+/EM separation.
//
// Training sample: 50 GeV gamma / e- / pi+, 2000 events each.
// For each E_cut: E = PS 3x3 + ECAL 3x3 (uncalibrated, MeV).
//   pi+ efficiency : fraction of pi+ with E < E_cut
//   gamma/e fake   : fraction of gamma/e with E < E_cut (mis-ID as pi+)
// The working point E_cut = 7.75 GeV is from the joint (Ecut,T) scan in pid.C.
//
// Usage:
//   root -l -b -q 'pid_ecal_scan.C("/path/to/data","plots")'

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
#include <algorithm>
#include <cstdio>
#include <vector>

void pid_ecal_scan(const char* dir = ".", const char* outDir = "plots")
{
  const char* names[3] = {"gamma", "e", "pi"};
  std::vector<double> E[3];
  for (int i = 0; i < 3; ++i) {
    TFile f(TString::Format("%s/%s_50GeV_reco.root", dir, names[i]));
    if (f.IsZombie()) {
      printf("[pid_ecal_scan] missing %s/%s_50GeV_reco.root\n", dir, names[i]);
      return;
    }
    TTree* t = (TTree*)f.Get("reco");
    if (!t) { printf("[pid_ecal_scan] no reco tree in %s\n", names[i]); return; }
    double e = 0.0;
    t->SetBranchAddress("E", &e);
    E[i].reserve(t->GetEntries());
    for (Long64_t k = 0; k < t->GetEntries(); ++k) {
      t->GetEntry(k);
      E[i].push_back(e);
    }
  }

  const double kEcut = 7750.0;  // MeV
  const double xmin = 3.0, xmax = 9.0;
  const int nPts = 121;
  TGraph* gPi  = new TGraph();
  TGraph* gGa  = new TGraph();
  TGraph* gEl  = new TGraph();

  auto fractionBelow = [](const std::vector<double>& v, double cut) {
    size_t n = 0;
    for (double x : v) if (x < cut) ++n;
    return v.empty() ? 0.0 : double(n) / double(v.size());
  };

  printf("[pid_ecal_scan] E_cut[MeV]  pi_eff  gamma_fake  e_fake\n");
  for (int i = 0; i < nPts; ++i) {
    const double cut = (xmin + (xmax - xmin) * i / (nPts - 1)) * 1000.0;
    const double pi = fractionBelow(E[2], cut);
    const double ga = fractionBelow(E[0], cut);
    const double el = fractionBelow(E[1], cut);
    gPi->SetPoint(i, cut / 1000.0, pi);
    gGa->SetPoint(i, cut / 1000.0, ga);
    gEl->SetPoint(i, cut / 1000.0, el);
    if (std::abs(cut - kEcut) < 25.0)
      printf("%.0f %.4f %.4f %.4f\n", cut, pi, ga, el);
  }

  gStyle->SetOptStat(0);
  TCanvas c("cEcut", "PS+ECAL Ecut scan", 850, 650);
  c.SetLeftMargin(0.12);
  c.SetRightMargin(0.05);
  c.SetTopMargin(0.15);
  c.SetBottomMargin(0.15);

  gPi->SetTitle("50 GeV PS+ECAL cut optimisation (training);E_{cut} [GeV];fraction");
  gPi->GetXaxis()->SetRangeUser(xmin, xmax);
  gPi->GetYaxis()->SetRangeUser(0.0, 1.05);
  gPi->SetLineColor(kRed);
  gPi->SetLineWidth(2);
  gPi->SetMarkerStyle(20);
  gPi->SetMarkerColor(kRed);
  gGa->SetLineColor(kBlue);
  gGa->SetLineWidth(2);
  gGa->SetMarkerStyle(24);
  gGa->SetMarkerColor(kBlue);
  gEl->SetLineColor(kGreen + 2);
  gEl->SetLineWidth(2);
  gEl->SetMarkerStyle(25);
  gEl->SetMarkerColor(kGreen + 2);

  gPi->Draw("ALP");
  gGa->Draw("LP same");
  gEl->Draw("LP same");

  TLine line(kEcut / 1000.0, 0.0, kEcut / 1000.0, 1.05);
  line.SetLineStyle(2);
  line.SetLineColor(kGray + 2);
  line.Draw("same");

  TLegend leg(0.38, 0.18, 0.86, 0.42);
  leg.SetBorderSize(0);
  leg.SetFillStyle(0);
  leg.AddEntry(gPi, "#pi^{+} efficiency (E<E_{cut})", "lp");
  leg.AddEntry(gGa, "#gamma fake (mis-ID as #pi^{+})", "lp");
  leg.AddEntry(gEl, "e^{-} fake (mis-ID as #pi^{+})", "lp");
  leg.AddEntry(&line, "chosen E_{cut} = 7.75 GeV", "l");
  leg.SetTextSize(0.030);
  leg.Draw();

  c.Print(TString::Format("%s/pid_ecal_scan.png", outDir));
  printf("[pid_ecal_scan] wrote %s/pid_ecal_scan.png\n", outDir);
}
