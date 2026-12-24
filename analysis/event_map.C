// 单事例 10x10 cell 能量图（说明 3x3 重建）：取 gamma_10GeV.root 的一个典型事例。
// 画 PS+ECAL (log 色标)、seed 的 3x3 红框 (★=seed，×=能量加权质心)。
// 用法: root -l -b -q 'event_map.C("~/g4work/data/geom467","~/g4work/data/geom467/plots")'
#include "TFile.h"
#include "TTree.h"
#include "TH2D.h"
#include "TCanvas.h"
#include "TStyle.h"
#include "TBox.h"
#include "TMarker.h"
#include "TText.h"
#include "TString.h"
#include <vector>
#include <cmath>
#include <cstdio>

void event_map(const char* dir = ".", const char* outDir = ".")
{
  TFile f(TString::Format("%s/gamma_10GeV.root", dir));
  TTree* t = (TTree*)f.Get("calo");
  std::vector<double>* ps = nullptr; std::vector<double>* ecal = nullptr;
  t->SetBranchAddress("ps", &ps); t->SetBranchAddress("ecal", &ecal);

  // 挑一个典型事例：seed 在内部、3x3 能量占比接近中位 (~0.95)
  Long64_t chosen = -1; double best = 1e9, chosenFrac = 0, chosenE3 = 0;
  for (Long64_t i = 0; i < t->GetEntries(); ++i) {
    t->GetEntry(i);
    std::vector<double> e(100);
    double et = 0;
    for (int c = 0; c < 100; ++c) { e[c] = (*ps)[c] + (*ecal)[c]; et += e[c]; }
    int s = 0;
    for (int c = 1; c < 100; ++c) if (e[c] > e[s]) s = c;
    const int ix = s % 10, iy = s / 10;
    if (ix < 2 || ix > 7 || iy < 2 || iy > 7) continue;
    double e3 = 0;
    for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) e3 += e[(iy+dy)*10 + ix+dx];
    const double frac = e3 / et;
    const double score = std::fabs(frac - 0.95);
    if (score < best) { best = score; chosen = i; chosenFrac = frac; chosenE3 = e3; }
  }
  if (chosen < 0) return;
  t->GetEntry(chosen);

  TH2D h("h", "10 GeV #gamma: PS+ECAL per cell [MeV];x cell;y cell", 10, 0, 10, 10, 0, 10);
  std::vector<double> e(100); double et = 0;
  for (int c = 0; c < 100; ++c) { e[c] = (*ps)[c] + (*ecal)[c]; et += e[c]; }
  int s = 0; for (int c = 1; c < 100; ++c) if (e[c] > e[s]) s = c;
  const int sx = s % 10, sy = s / 10;
  double xb = 0, yb = 0;
  for (int iy = 0; iy < 10; ++iy) for (int ix = 0; ix < 10; ++ix) {
    h.SetBinContent(ix + 1, iy + 1, e[iy*10 + ix]);
  }
  for (int iy = sy-1; iy <= sy+1; ++iy) for (int ix = sx-1; ix <= sx+1; ++ix) {
    xb += e[iy*10 + ix] * (ix + 0.5); yb += e[iy*10 + ix] * (iy + 0.5);
  }
  xb /= chosenE3; yb /= chosenE3;

  gStyle->SetOptStat(0);
  TCanvas c("c", "3x3 event display", 620, 620);
  c.SetLeftMargin(0.11); c.SetRightMargin(0.18);
  c.SetBottomMargin(0.12); c.SetTopMargin(0.12);
  c.SetLogz();
  h.SetMinimum(std::max(0.1, 1e-4 * h.GetMaximum()));
  h.GetZaxis()->SetTitle("E [MeV]");
  h.SetMarkerSize(0);
  h.Draw("colz");
  TBox box(sx - 1, sy - 1, sx + 2, sy + 2);   // 3x3 bins have centres sx-1..sx+1, i.e. axis range [sx-1, sx+2]
  box.SetLineColor(kRed + 1); box.SetLineWidth(3); box.SetFillStyle(0); box.Draw("same");
  TMarker mk(sx + 0.5, sy + 0.5, 29); mk.SetMarkerSize(2.0); mk.SetMarkerColor(kRed + 1); mk.Draw("same");
  TMarker cm(xb, yb, 5); cm.SetMarkerSize(1.3); cm.SetMarkerColor(kBlack); cm.Draw("same");
  TText tx(sx - 0.9, sy + 2.4, TString::Format("seed E=%.0f MeV", e[s]));
  tx.SetTextColor(kRed + 1); tx.SetTextSize(0.045); tx.Draw("same");
  c.Print(TString::Format("%s/event_3x3_10GeV.png", outDir));
  printf("[event_map] event %lld seed=%d 3x3 fraction %.3f, E3 %.1f MeV\n",
         (long long)chosen, s, chosenFrac, chosenE3);
}
