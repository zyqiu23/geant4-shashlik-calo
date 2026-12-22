// Legacy alternative position calibration (cubic polynomial).  The main
// optional calibration is position_s_curve.C (S-curve + L(E)).
// 位置刻度（选做，早期三次多项式版本）
//
// 3×3 的能量加权质心会被"拉向" seed cell 中心，在 cell 内部形成 S 形偏差。
// 做法：把真实位置相对于 seed cell 中心的偏移 u=Δx/cell 作为自变量，
// 拟合 ⟨X_reco − x_true⟩ 对 u 的曲线，再用它反过来修正。
//
// 用法:
//   root -l -b -q 'position_calib.C("~/g4work/data/<tag>", 10)'

#include "TFile.h"
#include "TTree.h"
#include "TH1D.h"
#include "TProfile.h"
#include "TGraphErrors.h"
#include "TF1.h"
#include "TCanvas.h"
#include "TString.h"
#include "TSystem.h"
#include <cmath>

namespace {
constexpr double kCell = 40.4;   // mm
constexpr double kHalf = 4.5;    // 阵列中心 (ix-4.5)*cell
constexpr int    kNX   = 10;
}

void position_calib(const char* dir, int energy = 10)
{
  TString fn = TString::Format("%s/gamma_%dGeV_reco.root", dir, energy);
  if (gSystem->AccessPathName(fn)) { printf("找不到 %s\n", fn.Data()); return; }

  // 先把需要的量导成一个小文件，避免在宏里反复 SetBranchAddress
  TString tmp = TString::Format("%s/_poscalib_%dGeV.txt", dir, energy);
  {
    TFile f(fn);
    TTree* t = (TTree*)f.Get("reco");
    FILE* fp = fopen(tmp, "w");
    double X, Y, ximp, yimp; int seed;
    t->SetBranchAddress("X", &X);
    t->SetBranchAddress("Y", &Y);
    t->SetBranchAddress("ximp", &ximp);
    t->SetBranchAddress("yimp", &yimp);
    t->SetBranchAddress("seed", &seed);
    for (Long64_t i = 0; i < t->GetEntries(); ++i) {
      t->GetEntry(i);
      const int ix = seed % kNX, iy = seed / kNX;
      const double xs = (ix - kHalf) * kCell;
      const double ys = (iy - kHalf) * kCell;
      fprintf(fp, "%.4f %.4f %.4f %.4f %.4f %.4f\n",
              (ximp - xs) / kCell, X - ximp,
              (yimp - ys) / kCell, Y - yimp, X, Y);
    }
    fclose(fp);
  }

  FILE* fp = fopen(tmp, "r");
  TProfile px("px", "x S-curve;u_{x};#LTX - x_{true}#GT [mm]", 40, -0.6, 0.6);
  TProfile py("py", "y S-curve;u_{y};#LTY - y_{true}#GT [mm]", 40, -0.6, 0.6);
  double ux, dx, uy, dy, X, Y;
  while (fscanf(fp, "%lf %lf %lf %lf %lf %lf", &ux, &dx, &uy, &dy, &X, &Y) == 6) {
    if (std::fabs(ux) < 0.6) px.Fill(ux, dx);
    if (std::fabs(uy) < 0.6) py.Fill(uy, dy);
  }
  fclose(fp);

  auto* fx = new TF1("fx", "pol3", -0.5, 0.5);
  auto* fy = new TF1("fy", "pol3", -0.5, 0.5);
  fx->SetParameters(0.0, -1.0, 0.0, 0.0);
  fy->SetParameters(0.0, -1.0, 0.0, 0.0);
  // TProfile::Fit in ROOT 6.40 cannot create a minimizer in this environment;
  // convert the profile to a TGraphErrors and fit that instead.
  TGraphErrors gx, gy;
  int nx = 0, ny = 0;
  for (int b = 1; b <= px.GetNbinsX(); ++b) {
    if (px.GetBinEntries(b) <= 0) continue;
    const double u = px.GetBinCenter(b);
    if (std::fabs(u) > 0.5) continue;
    gx.SetPoint(nx, u, px.GetBinContent(b));
    gx.SetPointError(nx, 0.5 * px.GetBinWidth(b), px.GetBinError(b));
    ++nx;
  }
  for (int b = 1; b <= py.GetNbinsX(); ++b) {
    if (py.GetBinEntries(b) <= 0) continue;
    const double u = py.GetBinCenter(b);
    if (std::fabs(u) > 0.5) continue;
    gy.SetPoint(ny, u, py.GetBinContent(b));
    gy.SetPointError(ny, 0.5 * py.GetBinWidth(b), py.GetBinError(b));
    ++ny;
  }
  if (nx > 3) gx.Fit(fx, "Q0");
  if (ny > 3) gy.Fit(fy, "Q0");

  // 修正前后：oracle 用真值 u（不可实现的参考上限），
  // realistic 用重建位置定义的 u（实际能用的做法）
  TH1D hBefore("hb", "before;X - x_{true} [mm];events", 120, -30, 30);
  TH1D hOracle("ho", "oracle (true u);X - x_{true} [mm];events", 120, -30, 30);
  TH1D hReal  ("hr", "realistic (reco u);X - x_{true} [mm];events", 120, -30, 30);
  fp = fopen(tmp, "r");
  while (fscanf(fp, "%lf %lf %lf %lf %lf %lf", &ux, &dx, &uy, &dy, &X, &Y) == 6) {
    hBefore.Fill(dx);
    hOracle.Fill(dx - fx->Eval(ux));
    // 重建 u：用重建质心相对 seed cell 中心
    const double uReco = ux + dx / kCell;
    hReal.Fill(dx - fx->Eval(uReco));
  }
  fclose(fp);

  double p[3] = {0.16, 0.50, 0.84}, q1[3], q2[3], q3[3];
  hBefore.GetQuantiles(3, q1, p);
  hOracle.GetQuantiles(3, q2, p);
  hReal.GetQuantiles(3, q3, p);
  printf("[position_calib] %d GeV\n", energy);
  printf("  修正前            sigma = %.2f mm\n", 0.5 * (q1[2] - q1[0]));
  printf("  oracle 修正(真值u) sigma = %.2f mm  <- 不可实现，仅作上限\n", 0.5 * (q2[2] - q2[0]));
  printf("  实际修正(重建u)    sigma = %.2f mm\n", 0.5 * (q3[2] - q3[0]));
  printf("  修正函数 dx(u) = %.3f + %.3f u + %.3f u^2 + %.3f u^3\n",
         fx->GetParameter(0), fx->GetParameter(1),
         fx->GetParameter(2), fx->GetParameter(3));

  auto* c = new TCanvas("c", "position calibration", 1000, 450);
  c->Divide(2, 2);
  c->cd(1); px.Draw();
  c->cd(2); py.Draw();
  c->cd(3); hBefore.Draw("hist");
  c->cd(4); hReal.Draw("hist");
  c->Print(TString::Format("%s/position_calib_%dGeV.png", dir, energy));
  printf("  已输出 %s/position_calib_%dGeV.png\n", dir, energy);
}
