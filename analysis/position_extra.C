// 位置相关补充：S 曲线修正（10 GeV，训练/检验对半）、对数加权对照、照到区域的边界检查
// 用法：root -l -b -q 'position_extra.C("~/g4work/data/<tag>","~/g4work/data/<tag>/plots")'
#include "TFile.h"
#include "TTree.h"
#include "TProfile.h"
#include "TF1.h"
#include "TH1D.h"
#include "TString.h"
#include <vector>
#include <cmath>
#include <cstdio>
#include <algorithm>

namespace pe {
constexpr int kNX = 10;
constexpr double kCell = 40.4, kHalf = 4.5;

struct Ev { double X, Y, ximp, yimp; int seed; };

double qhalf(const std::vector<double>& v) {
  std::vector<double> u = v; std::sort(u.begin(), u.end());
  return 0.5 * (u[(size_t)(0.84 * (u.size() - 1))] - u[(size_t)(0.16 * (u.size() - 1))]);
}
double rms(const std::vector<double>& v) {
  double s = 0, s2 = 0;
  for (double x : v) { s += x; s2 += x * x; }
  double m = s / v.size();
  return std::sqrt(s2 / v.size() - m * m);
}
} // namespace pe

void position_extra(const char* dir = ".", const char* outDir = ".")
{
  using namespace pe;
  const int E = 10;
  TFile fr(TString::Format("%s/gamma_%dGeV_reco.root", dir, E).Data());
  TTree* tr = (TTree*)fr.Get("reco");
  std::vector<Ev> ev;
  double X, Y, ximp, yimp; int seed;
  tr->SetBranchAddress("X", &X); tr->SetBranchAddress("Y", &Y);
  tr->SetBranchAddress("ximp", &ximp); tr->SetBranchAddress("yimp", &yimp);
  tr->SetBranchAddress("seed", &seed);
  for (Long64_t i = 0; i < tr->GetEntries(); ++i) {
    tr->GetEntry(i);
    ev.push_back({X, Y, ximp, yimp, seed});
  }
  const int n = (int)ev.size();

  // S 曲线：训练偶数、检验奇数
  TProfile px("px", "x S-curve;u_{x};#LTX-x_{true}#GT [mm]", 40, -0.6, 0.6);
  TProfile py("py", "y S-curve;u_{y};#LTY-y_{true}#GT [mm]", 40, -0.6, 0.6);
  for (int i = 0; i < n; i += 2) {
    const Ev& e = ev[i];
    const int ix = e.seed % kNX, iy = e.seed / kNX;
    const double xs = (ix - kHalf) * kCell, ys = (iy - kHalf) * kCell;
    const double ux = (e.ximp - xs) / kCell, uy = (e.yimp - ys) / kCell;
    if (std::fabs(ux) < 0.6) px.Fill(ux, e.X - e.ximp);
    if (std::fabs(uy) < 0.6) py.Fill(uy, e.Y - e.yimp);
  }
  TF1 fx("fx", "pol3", -0.5, 0.5), fy("fy", "pol3", -0.5, 0.5);
  px.Fit(&fx, "QN0"); py.Fit(&fy, "QN0");

  std::vector<double> rawn, corrn, rawx, rawy, corrx, corry;
  for (int i = 1; i < n; i += 2) {
    const Ev& e = ev[i];
    const int ix = e.seed % kNX, iy = e.seed / kNX;
    const double xs = (ix - kHalf) * kCell, ys = (iy - kHalf) * kCell;
    const double ux = (e.X - xs) / kCell, uy = (e.Y - ys) / kCell;
    const double cx = e.X - fx.Eval(ux), cy = e.Y - fy.Eval(uy);
    rawx.push_back(e.X - e.ximp); rawy.push_back(e.Y - e.yimp);
    corrx.push_back(cx - e.ximp); corry.push_back(cy - e.yimp);
    rawn.push_back(std::hypot(e.X - e.ximp, e.Y - e.yimp));
    corrn.push_back(std::hypot(cx - e.ximp, cy - e.yimp));
  }
  FILE* fp = fopen(TString::Format("%s/position_extra.txt", outDir).Data(), "w");
  fprintf(fp, "# 10 GeV gamma, odd events (n=%zu) after training on even\n", rawx.size());
  fprintf(fp, "raw      sigma_x(w68)=%.2f  sigma_y=%.2f  rms_x=%.2f  rms_y=%.2f\n",
          qhalf(rawx), qhalf(rawy), rms(rawx), rms(rawy));
  fprintf(fp, "S-curve  sigma_x(w68)=%.2f  sigma_y=%.2f  rms_x=%.2f  rms_y=%.2f\n",
          qhalf(corrx), qhalf(corry), rms(corrx), rms(corry));
  fprintf(fp, "S-curve fit fx: %.3f %.3f %.3f %.3f\n",
          fx.GetParameter(0), fx.GetParameter(1), fx.GetParameter(2), fx.GetParameter(3));
  fprintf(fp, "S-curve fit fy: %.3f %.3f %.3f %.3f\n",
          fy.GetParameter(0), fy.GetParameter(1), fy.GetParameter(2), fy.GetParameter(3));
  printf("[posextra] raw w68 x=%.2f y=%.2f ; corrected x=%.2f y=%.2f\n",
         qhalf(rawx), qhalf(rawy), qhalf(corrx), qhalf(corry));
  printf("[posextra] raw rms x=%.2f y=%.2f ; corrected x=%.2f y=%.2f\n",
         rms(rawx), rms(rawy), rms(corrx), rms(corry));

  // ── 对数加权（不从 reco 读，直接用原始 cell 能量）──
  TFile fraw(TString::Format("%s/gamma_%dGeV.root", dir, E).Data());
  TTree* traw = (TTree*)fraw.Get("calo");
  std::vector<double>* ps = nullptr; std::vector<double>* ecal = nullptr;
  traw->SetBranchAddress("ps", &ps); traw->SetBranchAddress("ecal", &ecal);
  traw->SetBranchAddress("ximp", &ximp); traw->SetBranchAddress("yimp", &yimp);
  std::vector<double> logx, logy;
  for (Long64_t i = 0; i < traw->GetEntries(); ++i) {
    traw->GetEntry(i);
    std::vector<double> e(100);
    for (int c = 0; c < 100; ++c) e[c] = (*ps)[c] + (*ecal)[c];
    int s = 0;
    for (int c = 1; c < 100; ++c) if (e[c] > e[s] + 1e-12) s = c;
    else if (std::fabs(e[c] - e[s]) <= 1e-12 && e[c] > 0) {
      const int ix = c % kNX, iy = c / kNX, sx = s % kNX, sy = s / kNX;
      if (std::hypot(ix - kHalf, iy - kHalf) < std::hypot(sx - kHalf, sy - kHalf)) s = c;
    }
    const int ix0 = s % kNX, iy0 = s / kNX;
    double Et = 0;
    for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) {
      const int ix = ix0 + dx, iy = iy0 + dy;
      if (ix < 0 || ix >= kNX || iy < 0 || iy >= kNX) continue;
      Et += e[iy * kNX + ix];
    }
    double sw = 0, sx = 0, sy = 0;
    for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) {
      const int ix = ix0 + dx, iy = iy0 + dy;
      if (ix < 0 || ix >= kNX || iy < 0 || iy >= kNX) continue;
      const double f = e[iy * kNX + ix] / Et;
      double w = std::log(std::max(f, 1e-12)) + 4.0;
      if (w < 0) w = 0;
      sw += w; sx += w * (ix - kHalf) * kCell; sy += w * (iy - kHalf) * kCell;
    }
    if (sw > 0) { logx.push_back(sx / sw - ximp); logy.push_back(sy / sw - yimp); }
  }
  fprintf(fp, "log-weight  sigma_x(w68)=%.2f sigma_y=%.2f rms_x=%.2f rms_y=%.2f (n=%zu)\n",
          qhalf(logx), qhalf(logy), rms(logx), rms(logy), logx.size());
  printf("[posextra] log-weight w68 x=%.2f y=%.2f rms x=%.2f y=%.2f\n",
         qhalf(logx), qhalf(logy), rms(logx), rms(logy));

  // ── 束流照到哪儿：|x|,|y| 的最大值、r 分布、最外圈是否被照到 ──
  double rmax = 0, sm = 0; int nedge = 0;
  for (auto& e : ev) {
    const double r = std::hypot(e.ximp, e.yimp);
    rmax = std::max(rmax, r); sm += r;
    if (std::fabs(e.ximp) > 161.6 || std::fabs(e.yimp) > 161.6) ++nedge;
  }
  fprintf(fp, "beam: <r>=%.2f mm  rmax=%.1f mm  events(no.)hit outer row=%d / %d\n",
          sm / n, rmax, nedge, n);
  printf("[posextra] beam <r>=%.2f rmax=%.1f outer-row=%d/%d\n", sm / n, rmax, nedge, n);

  fclose(fp);
  printf("[posextra] wrote %s/position_extra.txt\n", outDir);
}
