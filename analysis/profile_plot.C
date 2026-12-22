// 把 depth.C 生成的 profile_<E>GeV.txt 画成纵向簇射剖面
//
// 画归一化剖面：每层能量 / 该事例总能量，这样不同能量可以放在同一坐标下比较，
// 也能直观看到簇射极大随能量向深处移动。
//
// 用法:
//   root -l -b -q 'profile_plot.C("~/g4work/data/<tag>")'

#include "TCanvas.h"
#include "TGraph.h"
#include "TH1F.h"
#include "TLegend.h"
#include "TAxis.h"
#include "TString.h"
#include "TSystem.h"
#include <vector>

void profile_plot(const char* dir)
{
  const int E[8] = {1, 2, 5, 10, 50, 100, 200, 300};

  auto* c = new TCanvas("c", "longitudinal profile", 950, 680);
  TLegend* leg = new TLegend(0.72, 0.68, 0.90, 0.90);
  leg->SetBorderSize(0);

  std::vector<TGraph*> graphs;
  double ymax = 0.0;
  double zmin = 1.0e30, zmax = -1.0e30;

  for (int i = 0; i < 8; ++i) {
    TString fn = TString::Format("%s/profile_%dGeV.txt", dir, E[i]);
    if (gSystem->AccessPathName(fn)) continue;

    FILE* fp = fopen(fn, "r");
    if (!fp) continue;

    std::vector<double> z, e;
    int layer;
    double zz, ee, sum = 0.0;
    while (fscanf(fp, "%d %lf %lf", &layer, &zz, &ee) == 3) {
      z.push_back(zz);
      e.push_back(ee);
      sum += ee;
      if (zz < zmin) zmin = zz;
      if (zz > zmax) zmax = zz;
    }
    fclose(fp);
    if (sum <= 0) continue;

    auto* g = new TGraph();
    g->SetName(TString::Format("g_%dGeV", E[i]));
    for (size_t k = 0; k < z.size(); ++k) {
      const double frac = e[k] / sum;          // 每层占总能量的比例
      g->SetPoint(k, z[k], frac);
      if (frac > ymax) ymax = frac;
    }
    g->SetLineWidth(2);
    g->SetLineColor(kViolet - 3 + i);
    graphs.push_back(g);
    leg->AddEntry(g, TString::Format("%d GeV", E[i]), "l");
  }

  if (graphs.empty()) {
    printf("未找到 profile_<E>GeV.txt，请先运行 depth.C\n");
    return;
  }

  auto* frame = c->DrawFrame(zmin - 5.0, 0, zmax + 5.0, ymax * 1.15);
  frame->SetTitle("longitudinal shower profile;depth z [mm];#Delta E / E_{total} per 6 mm layer");

  for (auto* g : graphs) g->Draw("L same");
  leg->Draw();
  c->Print(TString::Format("%s/shower_profile.png", dir));

  // 同时输出簇射极大的位置随能量的变化
  FILE* out = fopen(TString::Format("%s/shower_max.txt", dir), "w");
  for (auto* g : graphs) {
    const int k = g->GetN();
    int best = 0;
    for (int j = 1; j < k; ++j) {
      if (g->GetY()[j] > g->GetY()[best]) best = j;
    }
    fprintf(out, "%s %.1f\n", g->GetName(), g->GetX()[best]);
  }
  fclose(out);

  printf("已输出 %s/shower_profile.png\n", dir);
}
