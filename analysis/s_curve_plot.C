// 10 GeV 光子的 S 曲线：局部坐标 u=(x_true-x_seed)/40.4 与 <X_reco - x_true> 的关系。
// 说明能量加权质心被拉向 seed 格中心。输入 gamma_10GeV_reco.root (reco 树)。
// 用法: root -l -b -q 's_curve_plot.C("~/g4work/data/geom467","~/g4work/data/geom467/plots")'

#include "TFile.h"
#include "TTree.h"
#include "TProfile.h"
#include "TCanvas.h"
#include "TLine.h"
#include "TStyle.h"
#include "TString.h"
#include <cmath>
#include <cstdio>

void s_curve_plot(const char* dir = ".", const char* outDir = ".")
{
  TFile f(TString::Format("%s/gamma_10GeV_reco.root", dir));
  TTree* t = (TTree*)f.Get("reco");
  if (!t) { printf("[s_curve] no reco tree\n"); return; }
  double X = 0, Y = 0, ximp = 0, yimp = 0; int seed = 0;
  t->SetBranchAddress("X", &X); t->SetBranchAddress("Y", &Y);
  t->SetBranchAddress("ximp", &ximp); t->SetBranchAddress("yimp", &yimp);
  t->SetBranchAddress("seed", &seed);

  TProfile px("px", "x direction;u_{x}=(x_{true}-x_{seed})/40.4; <X_{reco}-x_{true}> [mm]", 30, -0.6, 0.6);
  TProfile py("py", "y direction;u_{y}=(y_{true}-y_{seed})/40.4; <Y_{reco}-y_{true}> [mm]", 30, -0.6, 0.6);
  for (Long64_t i = 0; i < t->GetEntries(); ++i) {
    t->GetEntry(i);
    const int ix = seed % 10, iy = seed / 10;
    const double xs = (ix - 4.5) * 40.4, ys = (iy - 4.5) * 40.4;
    const double ux = (ximp - xs) / 40.4, uy = (yimp - ys) / 40.4;
    if (std::fabs(ux) < 0.6) px.Fill(ux, X - ximp);
    if (std::fabs(uy) < 0.6) py.Fill(uy, Y - yimp);
  }
  gStyle->SetOptStat(0);
  TCanvas c("c", "S-curve 10 GeV", 1100, 460);
  c.Divide(2, 1);
  c.cd(1); px.SetLineColor(kBlue + 1); px.SetLineWidth(2); px.SetMarkerStyle(20);
  px.Draw("P"); TLine lx(-0.6, 0, 0.6, 0); lx.SetLineStyle(2); lx.SetLineColor(kGray + 2); lx.Draw("same");
  c.cd(2); py.SetLineColor(kRed + 1); py.SetLineWidth(2); py.SetMarkerStyle(20);
  py.Draw("P"); TLine ly(-0.6, 0, 0.6, 0); ly.SetLineStyle(2); ly.SetLineColor(kGray + 2); ly.Draw("same");
  c.Print(TString::Format("%s/s_curve_10GeV.png", outDir));
  printf("[s_curve] wrote %s/s_curve_10GeV.png\n", outDir);
}
