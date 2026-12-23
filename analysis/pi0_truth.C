// π⁰ truth 验证（合并版）：把 pi0.C 写出的 pi0_events.csv 与
// pi0_10GeV.root 里的 truth 列（ngamma/gE1/gE2/gCos）逐事例比较。
//
// 用法:
//   root -l -b -q 'pi0_truth.C("~/g4work/data/geom467","~/g4work/data/geom467/plots")'

#include "TFile.h"
#include "TTree.h"
#include "TString.h"
#include <cmath>
#include <cstdio>
#include <vector>
#include <algorithm>

void pi0_truth(const char* dir = ".", const char* outDir = ".")
{
  TString fn = TString::Format("%s/pi0_10GeV.root", dir);
  TFile f(fn);
  TTree* t = (TTree*)f.Get("calo");
  if (!t) { printf("[pi0_truth] no calo tree in %s\n", fn.Data()); return; }

  int ng = 0; double gE1 = 0, gE2 = 0, gCos = 0;
  if (!t->GetBranch("ngamma") || !t->GetBranch("gE1")) {
    printf("[pi0_truth] no truth branches (ngamma/gE1/gE2/gCos) in %s\n", fn.Data());
    return;
  }
  t->SetBranchAddress("ngamma", &ng);
  t->SetBranchAddress("gE1", &gE1);
  t->SetBranchAddress("gE2", &gE2);
  t->SetBranchAddress("gCos", &gCos);

  const Long64_t n = t->GetEntries();
  std::vector<int> vNg(n);
  std::vector<double> vE1(n), vE2(n), vCos(n);
  for (Long64_t i = 0; i < n; ++i) {
    t->GetEntry(i);
    vNg[i] = ng; vE1[i] = gE1; vE2[i] = gE2; vCos[i] = gCos;
  }

  TString cn = TString::Format("%s/pi0_events.csv", outDir);
  FILE* fp = fopen(cn.Data(), "r");
  if (!fp) { printf("[pi0_truth] 找不到 %s（先跑 pi0.C）\n", cn.Data()); return; }
  char line[1024];
  long long npass = 0, nm10 = 0, nm30 = 0, nbad = 0, n2gamma = 0;
  std::vector<double> thratio;
  while (fgets(line, sizeof(line), fp)) {
    if (line[0] == '#' || line[0] == '\n') continue;
    long long ev; double e1g, e2g, mcal, mraw;
    if (sscanf(line, "%lld %lf %lf %lf %lf", &ev, &e1g, &e2g, &mcal, &mraw) != 5) continue;
    if (ev < 0 || ev >= n) continue;
    const double e1 = e1g * 1000.0, e2 = e2g * 1000.0;   // CSV stores GeV; truth is MeV
    ++npass;
    if (vNg[ev] == 2 && vE1[ev] > 0 && vE2[ev] > 0) ++n2gamma;
    else { ++nbad; continue; }
    double a = e1, b = e2, ta = vE1[ev], tb = vE2[ev];
    if (a < b) std::swap(a, b);
    if (ta < tb) std::swap(ta, tb);
    const double ra = a / ta, rb = b / tb;
    const bool m10 = (std::fabs(ra - 1) < 0.10 && std::fabs(rb - 1) < 0.10);
    const bool m30 = (std::fabs(ra - 1) < 0.30 && std::fabs(rb - 1) < 0.30);
    if (m10) ++nm10;
    if (m30) ++nm30;
    if (m10 && mcal > 0) {
      const double ct = 1.0 - mcal * mcal / (2.0 * e1g * e2g * 1e6);
      const double th = std::acos(std::min(1.0, std::max(-1.0, ct)));
      const double tht = std::acos(std::min(1.0, std::max(-1.0, vCos[ev])));
      if (tht > 0) thratio.push_back(th / tht);
    }
  }
  fclose(fp);
  std::sort(thratio.begin(), thratio.end());
  const double med = thratio.empty() ? 0 : thratio[thratio.size() / 2];

  FILE* fo = fopen(TString::Format("%s/pi0_truth.txt", outDir).Data(), "w");
  auto P = [&](FILE* p, const char* fmt, auto... args) { fprintf(p, fmt, args...); };
  if (fo) {
    P(fo, "total_pi0 %lld\n", (long long)n);
    P(fo, "candidates %lld\n", npass);
    P(fo, "candidates_ngamma2 %lld\n", n2gamma);
    P(fo, "matched_energy10 %lld\n", nm10);
    P(fo, "matched_energy30 %lld\n", nm30);
    P(fo, "match10_fraction_of_candidates %.6f\n", npass ? double(nm10) / npass : 0.0);
    P(fo, "match30_fraction_of_candidates %.6f\n", npass ? double(nm30) / npass : 0.0);
    P(fo, "truth_matched_efficiency10 %.6f\n", double(nm10) / n);
    P(fo, "truth_matched_efficiency30 %.6f\n", double(nm30) / n);
    P(fo, "theta_ratio_median %.6f\n", med);
  }
  if (fo) fclose(fo);

  printf("[pi0_truth] N=%lld  candidates=%lld  ngamma==2=%lld  unmatched_ngamma=%lld\n",
         (long long)n, npass, n2gamma, nbad);
  printf("[pi0_truth] matched (energy<10%%): %lld / %lld = %.1f%% of cand; /N = %.1f%%\n",
         nm10, npass, 100.0 * nm10 / npass, 100.0 * nm10 / n);
  printf("[pi0_truth] matched (energy<30%%): %lld / %lld = %.1f%% of cand; /N = %.1f%%\n",
         nm30, npass, 100.0 * nm30 / npass, 100.0 * nm30 / n);
  printf("[pi0_truth] theta reco/true median = %.3f (n=%zu)\n", med, thratio.size());
  printf("[pi0_truth] wrote %s/pi0_truth.txt\n", outDir);
}
