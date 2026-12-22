// Diagnostic: PS 3x3 cluster energy > 1 MeV proxy vs beam-spot RMS.
// (The true conversion audit, using convZ, is conversion_check.C.)
#include "TFile.h"
#include "TTree.h"
#include "TH1D.h"
#include "TString.h"

void audit_conversion(const char* dir) {
  const int E[8] = {1,2,5,10,50,100,200,300};
  printf("%6s %6s %10s %12s %12s\n","E[GeV]","N","PS3x3>1MeV[%]","ximpRMS[mm]","yimpRMS[mm]");
  for (int i=0;i<8;i++) {
    TFile f(TString::Format("%s/gamma_%dGeV_reco.root", dir, E[i]));
    TTree* t = (TTree*)f.Get("reco");
    if (!t) { printf("no tree %d\n", E[i]); continue; }

    TH1D hp("hp","",1000,0,1000);
    t->Draw("psE>>hp","","goff");
    const int nconv = (int)hp.Integral(hp.FindBin(1.0), 1000);

    TH1D hx("hx","",200,0,0);
    t->Draw("ximp>>hx","","goff");
    TH1D hy("hy","",200,0,0);
    t->Draw("yimp>>hy","","goff");

    printf("%6d %6d %9.1f%% %12.1f %12.1f\n", E[i], (int)t->GetEntries(),
           100.0*nconv/t->GetEntries(), hx.GetRMS(), hy.GetRMS());
  }
}
