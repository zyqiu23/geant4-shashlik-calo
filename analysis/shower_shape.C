// 能量二阶矩（簇射宽度）：M2(W) = sum_i E_i |r_i - rbar|^2 / sum_i E_i
// 同时给出 E1x1/E3x3、E3x3/E5x5 等形状变量
// 用法：root -l -b -q 'shower_shape.C("~/g4work/data/<tag>","~/g4work/data/<tag>/plots")'
#include "TFile.h"
#include "TTree.h"
#include "TH1D.h"
#include "TCanvas.h"
#include "TLegend.h"
#include "TString.h"
#include <vector>
#include <cmath>
#include <cstdio>
#include <algorithm>

namespace ss {
constexpr int kNX = 10;
constexpr double kCell = 40.4;
constexpr double kHalf = 4.5;
const int kE[] = {1, 2, 5, 10, 50, 100, 200, 300};
const int kNE = 8;

int seedOf(const std::vector<double>& e) {
  int seed = 0;
  for (int c = 1; c < 100; ++c) {
    if (e[c] > e[seed] + 1e-12) seed = c;
    else if (std::fabs(e[c] - e[seed]) <= 1e-12 && e[c] > 0) {
      const int ix = c % kNX, iy = c / kNX, sx = seed % kNX, sy = seed / kNX;
      if (std::hypot(ix - kHalf, iy - kHalf) < std::hypot(sx - kHalf, sy - kHalf)) seed = c;
    }
  }
  return seed;
}

struct Shape { double M2_3, M2_5, M2_3x3, f1, f35, E3, E5; };

Shape shape(const std::vector<double>& e, int seed)
{
  const int ix0 = seed % kNX, iy0 = seed / kNX;
  Shape s{0,0,0,0,0,0,0};
  for (int W : {3, 5}) {
    const int h = W / 2;
    double E = 0, sx = 0, sy = 0;
    for (int dy = -h; dy <= h; ++dy) for (int dx = -h; dx <= h; ++dx) {
      const int ix = ix0 + dx, iy = iy0 + dy;
      if (ix < 0 || ix >= kNX || iy < 0 || iy >= kNX) continue;
      const int c = iy * kNX + ix;
      E += e[c];
      sx += e[c] * (ix - kHalf) * kCell;
      sy += e[c] * (iy - kHalf) * kCell;
    }
    if (E <= 0) continue;
    const double xb = sx / E, yb = sy / E;
    double m2 = 0;
    for (int dy = -h; dy <= h; ++dy) for (int dx = -h; dx <= h; ++dx) {
      const int ix = ix0 + dx, iy = iy0 + dy;
      if (ix < 0 || ix >= kNX || iy < 0 || iy >= kNX) continue;
      const int c = iy * kNX + ix;
      const double X = (ix - kHalf) * kCell, Y = (iy - kHalf) * kCell;
      m2 += e[c] * ((X - xb) * (X - xb) + (Y - yb) * (Y - yb));
    }
    if (W == 3) { s.M2_3 = m2 / E; s.E3 = E; }
    else { s.M2_5 = m2 / E; s.E5 = E; }
  }
  s.M2_3x3 = s.M2_3;   // 同一量
  s.f1 = (s.E3 > 0) ? e[seed] / s.E3 : 0;
  s.f35 = (s.E5 > 0) ? s.E3 / s.E5 : 0;
  return s;
}

double q(const std::vector<double>& v, double p) {
  if (v.empty()) return 0;
  std::vector<double> u = v; std::sort(u.begin(), u.end());
  const double x = p * (u.size() - 1);
  const size_t i = (size_t)x;
  const double t = x - i;
  if (i + 1 < u.size()) return u[i] * (1 - t) + u[i + 1] * t;
  return u[i];
}

struct Q16 { double q16, q50, q84, mean; };
Q16 stat(const std::vector<double>& v) {
  double s = 0; for (double x : v) s += x;
  return {q(v, 0.16), q(v, 0.5), q(v, 0.84), s / v.size()};
}

// 读一个文件，返回 50 GeV 的 shape 向量，同时填 8 能量点的分位数表
void analyze(const char* fn, int E, std::vector<Shape>& all)
{
  TFile f(fn);
  TTree* t = (TTree*)f.Get("calo");
  if (!t) { printf("no tree %s\n", fn); return; }
  std::vector<double>* ps = nullptr; std::vector<double>* ecal = nullptr;
  t->SetBranchAddress("ps", &ps); t->SetBranchAddress("ecal", &ecal);
  all.clear(); all.reserve(t->GetEntries());
  for (Long64_t i = 0; i < t->GetEntries(); ++i) {
    t->GetEntry(i);
    std::vector<double> e(100);
    for (int c = 0; c < 100; ++c) e[c] = (*ps)[c] + (*ecal)[c];
    const int seed = seedOf(e);
    all.push_back(shape(e, seed));
  }
}
} // namespace ss

void shower_shape(const char* dir = ".", const char* outDir = ".")
{
  using namespace ss;
  FILE* fp = fopen(TString::Format("%s/shower_shape.txt", outDir).Data(), "w");
  fprintf(fp, "# gamma: quantiles of M2(3x3) [mm^2], M2(5x5) [mm^2], E1x1/E3x3, E3x3/E5x5\n");
  fprintf(fp, "# E[GeV]   M2_3 q16 q50 q84 | M2_5 q16 q50 q84 | f1 q16 q50 q84 | f35 q16 q50 q84\n");

  std::vector<Shape> all;
  for (int ie = 0; ie < kNE; ++ie) {
    TString fn = TString::Format("%s/gamma_%dGeV.root", dir, kE[ie]);
    analyze(fn.Data(), kE[ie], all);
    std::vector<double> m3, m5, f1, f35;
    for (auto& s : all) { m3.push_back(s.M2_3); m5.push_back(s.M2_5); f1.push_back(s.f1); f35.push_back(s.f35); }
    Q16 a = stat(m3), b = stat(m5), c = stat(f1), d = stat(f35);
    fprintf(fp, "%4d  %8.1f %8.1f %8.1f | %8.1f %8.1f %8.1f | %.4f %.4f %.4f | %.4f %.4f %.4f\n",
            kE[ie], a.q16, a.q50, a.q84, b.q16, b.q50, b.q84,
            c.q16, c.q50, c.q84, d.q16, d.q50, d.q84);
    printf("[shape] %4d GeV  M2(3x3) med=%7.1f [%7.1f,%7.1f]  M2(5x5) med=%7.1f  f1=%.3f  E3/E5=%.4f\n",
           kE[ie], a.q50, a.q16, a.q84, b.q50, c.q50, d.q50);
  }

  // 50 GeV 三类对比
  std::vector<Shape> g50, e50, p50;
  analyze(TString::Format("%s/gamma_50GeV.root", dir).Data(), 50, g50);
  analyze(TString::Format("%s/e_50GeV.root", dir).Data(), 50, e50);
  analyze(TString::Format("%s/pi_50GeV.root", dir).Data(), 50, p50);
  fprintf(fp, "\n# 50 GeV: M2(3x3), M2(5x5), f1, f35 quantiles for gamma / e / pi\n");
  const char* names[3] = {"gamma", "e", "pi"};
  std::vector<Shape>* grp[3] = {&g50, &e50, &p50};
  for (int g = 0; g < 3; ++g) {
    std::vector<double> m3, m5, f1, f35;
    for (auto& s : *grp[g]) { m3.push_back(s.M2_3); m5.push_back(s.M2_5); f1.push_back(s.f1); f35.push_back(s.f35); }
    Q16 a = stat(m3), b = stat(m5), c = stat(f1), d = stat(f35);
    fprintf(fp, "%s M2_3 %.1f %.1f %.1f | M2_5 %.1f %.1f %.1f | f1 %.4f %.4f %.4f | f35 %.4f %.4f %.4f\n",
            names[g], a.q16, a.q50, a.q84, b.q16, b.q50, b.q84,
            c.q16, c.q50, c.q84, d.q16, d.q50, d.q84);
    printf("[shape50] %-5s M2_3 %7.1f %7.1f %7.1f  M2_5 %7.1f %7.1f %7.1f  f35 %.4f %.4f %.4f\n",
           names[g], a.q16, a.q50, a.q84, b.q16, b.q50, b.q84, d.q16, d.q50, d.q84);
  }

  // 简单阈值的判别力: EM = gamma+e vs pi. 找使 (EM accept + pi reject)/2 最大的 M2_3 阈值。
  // 约定：M2 在区间内判 EM
  std::vector<double> em, pi;
  for (auto& s : g50) em.push_back(s.M2_3);
  for (auto& s : e50) em.push_back(s.M2_3);
  for (auto& s : p50) pi.push_back(s.M2_3);
  double best = -1, bLo = 0, bHi = 0;
  for (size_t k = 0; k <= 200; ++k) {
    const double lo = k * 20.0;
    for (size_t k2 = k + 1; k2 <= 200; ++k2) {
      const double hi = k2 * 20.0;
      int a = 0, b = 0;
      for (double x : em) if (x >= lo && x < hi) ++a;
      for (double x : pi) if (x >= lo && x < hi) ++b;
      const double score = 0.5 * (double(a) / em.size() + 1.0 - double(b) / pi.size());
      if (score > best) { best = score; bLo = lo; bHi = hi; }
    }
  }
  fprintf(fp, "\n# 50 GeV M2(3x3) window cut: [%.0f, %.0f) mm^2 -> EM accept %.3f, pi reject %.3f, avg %.3f\n",
          bLo, bHi,
          [&](){ int n=0; for (double x: em) if (x>=bLo && x<bHi) ++n; return double(n)/em.size(); }(),
          [&](){ int n=0; for (double x: pi) if (x>=bLo && x<bHi) ++n; return 1.0 - double(n)/pi.size(); }(), best);
  printf("[shape50] best M2(3x3) cut [%.0f,%.0f): EM acc %.3f, pi rej %.3f, avg %.3f\n",
         bLo, bHi, [&](){ int n=0; for (double x: em) if (x>=bLo && x<bHi) ++n; return double(n)/em.size(); }(),
         [&](){ int n=0; for (double x: pi) if (x>=bLo && x<bHi) ++n; return 1.0 - double(n)/pi.size(); }(), best);

  // 画 50 GeV M2 分布
  TH1D hg("shM2g", ";M_{2}(3#times3) [mm^{2}];events", 60, 0, 1500);
  TH1D he("shM2e", ";M_{2}(3#times3) [mm^{2}];events", 60, 0, 1500);
  TH1D hp("shM2p", ";M_{2}(3#times3) [mm^{2}];events", 60, 0, 1500);
  for (auto& s : g50) hg.Fill(s.M2_3);
  for (auto& s : e50) he.Fill(s.M2_3);
  for (auto& s : p50) hp.Fill(s.M2_3);
  hg.Scale(1.0 / hg.Integral()); he.Scale(1.0 / he.Integral()); hp.Scale(1.0 / hp.Integral());
  TCanvas cc("cc", "M2 50 GeV", 700, 500);
  hg.SetLineColor(kBlack); he.SetLineColor(kRed); hp.SetLineColor(kBlue);
  hg.SetMaximum(1.2 * std::max({hg.GetMaximum(), he.GetMaximum(), hp.GetMaximum()}));
  hg.Draw("hist"); he.Draw("hist same"); hp.Draw("hist same");
  hg.SetTitle("50 GeV: M_{2}(3#times3); M_{2} [mm^{2}]; fraction / bin");
  auto leg = new TLegend(0.6, 0.7, 0.88, 0.88);
  leg->AddEntry(&hg, "#gamma", "l"); leg->AddEntry(&he, "e^{-}", "l"); leg->AddEntry(&hp, "#pi^{+}", "l");
  leg->Draw();
  cc.Print(TString::Format("%s/shower_shape_M2.png", outDir));

  fclose(fp);
  printf("[shape] wrote %s/shower_shape.txt\n", outDir);
}
