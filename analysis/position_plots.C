// 位置分布图：真实入射点、重建质心、以及两者之差
//
// 用法:
//   root -l -b -q 'position_plots.C("~/g4work/data/<tag>", 10)'

#include "TFile.h"
#include "TTree.h"
#include "TH1D.h"
#include "TH2D.h"
#include "TCanvas.h"
#include "TString.h"
#include "TSystem.h"
#include "TStyle.h"

void position_plots(const char* dir, int energy = 10)
{
  TString fn = TString::Format("%s/gamma_%dGeV_reco.root", dir, energy);
  if (gSystem->AccessPathName(fn)) { printf("找不到 %s\n", fn.Data()); return; }

  TFile f(fn);
  TTree* t = (TTree*)f.Get("reco");
  if (!t || !t->GetBranch("ximp")) { printf("缺少真值分支\n"); return; }
  gStyle->SetOptStat(0);

  auto* c = new TCanvas("c", "position", 1000, 1150);
  c->Divide(2, 3);

  TH1D hXimp("hXimp", "true impact x;x_{imp} [mm];events", 100, -60, 60);
  t->Draw("ximp>>hXimp", "", "goff");

  TH1D hX("hX", "reconstructed centroid;X [mm];events", 100, -60, 60);
  t->Draw("X>>hX", "", "goff");

  TH2D h2Dy("h2Dy", "y_{imp} vs x_{imp};x_{imp} [mm];y_{imp} [mm]", 60, -60, 60, 60, -60, 60);
  t->Draw("yimp:ximp>>h2Dy", "", "goff");

  TH2D h2XY("h2XY", "reconstructed Y vs X;X [mm];Y [mm]", 60, -60, 60, 60, -60, 60);
  t->Draw("Y:X>>h2XY", "", "goff");

  TH1D hResX("hResX", "residual;X - x_{imp} [mm];events", 400, -100, 100);
  t->Draw("X-ximp>>hResX", "", "goff");
  hResX.Fit("gaus", "Q0", "", -15, 15);

  TH1D hResY("hResY", "residual;Y - y_{imp} [mm];events", 400, -100, 100);
  t->Draw("Y-yimp>>hResY", "", "goff");
  hResY.Fit("gaus", "Q0", "", -15, 15);

  c->cd(1); hXimp.Draw("hist");
  c->cd(2); hX.Draw("hist");
  c->cd(3); h2Dy.Draw("colz");
  c->cd(4); hResX.Draw("hist");
  c->cd(5); hResY.Draw("hist");
  c->cd(6); h2XY.Draw("colz");

  c->Print(TString::Format("%s/position_%dGeV.png", dir, energy));
  printf("已输出 %s/position_%dGeV.png\n", dir, energy);
  printf("  x_imp: <%.2f> sigma=%.2f mm\n", hXimp.GetMean(), hXimp.GetRMS());
  printf("  X    : <%.2f> sigma=%.2f mm\n", hX.GetMean(), hX.GetRMS());
  // 残差是双峰的（质心被拉向 cell 中心），高斯拟合的 sigma 会误导，
  // 所以给 68% 中心区间的半宽
  double p[3] = {0.16, 0.50, 0.84}, qx[3], qy[3];
  hResX.GetQuantiles(3, qx, p);
  hResY.GetQuantiles(3, qy, p);
  printf("  残差 68%% 半宽 : x=%.2f mm  y=%.2f mm（分布双峰，未做位置刻度）\n",
         0.5 * (qx[2] - qx[0]), 0.5 * (qy[2] - qy[0]));
  printf("  残差 RMS      : x=%.2f mm  y=%.2f mm\n", hResX.GetRMS(), hResY.GetRMS());
}
