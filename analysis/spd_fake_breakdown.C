// Decompose the gamma/SDP fake rate by where the primary photon converted.
// Works with the raw calo tree (convZ truth) and the reco tree (spdSeed/spdMax)
// of the same event.  Production geometry: SPD [-233.5,-218.5], Pb [-205.5,-190.5],
// PS [-177.5,-162.5], ECAL [-162.5,233.5] mm.
//
// Usage:
//   root -l -b -q 'spd_fake_breakdown.C("~/g4work/data/<tag>", 50, 2.25)'

#include "TFile.h"
#include "TTree.h"
#include "TString.h"
#include <cstdio>

void spd_fake_breakdown(const char* dir, int E = 50, double T = 2.25)
{
  TString rawFn = TString::Format("%s/gamma_%dGeV.root", dir, E);
  TString recFn = TString::Format("%s/gamma_%dGeV_reco.root", dir, E);
  TFile fr(rawFn), fc(recFn);
  TTree* tr = (TTree*)fr.Get("calo");
  TTree* tc = (TTree*)fc.Get("reco");
  if (!tr || !tc) { printf("missing raw/reco for %d GeV\n", E); return; }
  double convZ = 0.0; double spdSeed = 0.0, spdMax = 0.0;
  tr->SetBranchAddress("convZ", &convZ);
  tc->SetBranchAddress("spdSeed", &spdSeed);
  tc->SetBranchAddress("spdMax", &spdMax);
  if (tr->GetEntries() != tc->GetEntries()) {
    printf("entry mismatch raw=%lld reco=%lld\n", tr->GetEntries(), tc->GetEntries());
    return;
  }
  const char* names[] = {"air/pre-SPD", "SPD", "gap1", "Pb", "gap2", "PS", "ECAL", "other"};
  double nCat[8] = {0}, nSeed[8] = {0}, nMax[8] = {0};
  long nTot = 0, nSeedTot = 0, nMaxTot = 0;
  for (Long64_t i = 0; i < tr->GetEntries(); ++i) {
    tr->GetEntry(i); tc->GetEntry(i);
    int cat = 7;
    if (convZ < -233.5) cat = 0;
    else if (convZ < -218.5) cat = 1;
    else if (convZ < -205.5) cat = 2;
    else if (convZ < -190.5) cat = 3;
    else if (convZ < -177.5) cat = 4;
    else if (convZ < -162.5) cat = 5;
    else if (convZ < 1000.0) cat = 6;
    ++nTot; ++nCat[cat];
    if (spdSeed > T) { ++nSeed[cat]; ++nSeedTot; }
    if (spdMax > T) { ++nMax[cat]; ++nMaxTot; }
  }
  printf("gamma %d GeV, threshold %.2f MeV, N=%ld\n", E, T, nTot);
  printf("%-12s %10s %10s %14s %14s\n", "conv. region", "N", "frac[%]",
         "seed fake [%]", "max fake [%]");
  for (int c = 0; c < 8; ++c) {
    printf("%-12s %10.0f %9.2f%% %13.2f%% %13.2f%%\n", names[c], nCat[c],
           100.0*nCat[c]/nTot, 100.0*nSeed[c]/nTot, 100.0*nMax[c]/nTot);
  }
  printf("total seed fake %ld/%ld = %.2f%%; max fake %ld/%ld = %.2f%%\n",
         nSeedTot, nTot, 100.0*nSeedTot/nTot, nMaxTot, nTot, 100.0*nMaxTot/nTot);
}
