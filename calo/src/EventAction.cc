#include "EventAction.hh"
#include "CaloConstants.hh"

#include "G4Event.hh"
#include "G4PrimaryVertex.hh"
#include "G4PrimaryParticle.hh"
#include "G4AnalysisManager.hh"
#include "G4SystemOfUnits.hh"

void EventAction::BeginOfEventAction(const G4Event* /*event*/)
{
  fData.Reset();
  fPrimaryZ = -999.0;
  fNGamma = 0;
  fGammaE[0] = fGammaE[1] = 0.0;
  fGammaDir[0] = G4ThreeVector(); fGammaDir[1] = G4ThreeVector();
}

void EventAction::AddEnergy(G4int layer, G4int cellId, G4double edep, G4int ecLayer)
{
  if (cellId < 0 || cellId >= CaloEventData::kNChannel) return;
  switch (layer) {
    case kSPD:  fData.spd[cellId]  += edep; break;
    case kPS:   fData.ps[cellId]   += edep; break;
    case kECAL:
      fData.ecal[cellId] += edep;
      if (ecLayer >= 0 && ecLayer < CaloEventData::kNLayer) {
        fData.ecalLayer[ecLayer] += edep;
      }
      break;
    default: break;
  }
}

void EventAction::EndOfEventAction(const G4Event* event)
{
  auto* man = G4AnalysisManager::Instance();

  // ── 真值：初级粒子种类、能量、入射点 ──────────────────
  G4int    pdg   = 0;
  G4double etrue = 0.0;
  G4double vx = 0.0, vy = 0.0;
  G4double ximp = 0.0, yimp = 0.0;
  G4double gE1 = 0.0, gE2 = 0.0, gCos = 0.0;

  if (auto* vtx = event->GetPrimaryVertex()) {
    const double z0 = vtx->GetZ0() / mm;
    vx = vtx->GetX0() / mm;
    vy = vtx->GetY0() / mm;
    if (auto* prim = vtx->GetPrimary()) {
      pdg   = prim->GetPDGcode();
      etrue = prim->GetKineticEnergy() / MeV;   // 以 MeV 存储
      // 探测器前表面（kCaloFrontZ）处的真实入射点
      const auto& d = prim->GetMomentumDirection();
      if (d.z() != 0.0) {
        const double t = (kCaloFrontZ / mm - z0) / d.z();
        ximp = vx + d.x() * t;
        yimp = vy + d.y() * t;
      }
    }
  }

  // ── 把 100 个通道写入 ntuple 的 vector 列 ─────────────
  // （vector 列在 CreateNtupleDColumn 时已绑定引用，
  //   只需在 AddNtupleRow 之前填好内容即可）
  for (G4int i = 0; i < CaloEventData::kNChannel; ++i) {
    fSpdVec[i]  = fData.spd[i]  / MeV;
    fPsVec[i]   = fData.ps[i]   / MeV;
    fEcalVec[i] = fData.ecal[i] / MeV;
  }
  for (G4int l = 0; l < CaloEventData::kNLayer; ++l) {
    fEcalLayerVec[l] = fData.ecalLayer[l] / MeV;
  }

  man->FillNtupleIColumn(fIds.pdg,   pdg);
  man->FillNtupleDColumn(fIds.etrue, etrue);
  man->FillNtupleDColumn(fIds.vx,    vx);
  man->FillNtupleDColumn(fIds.vy,    vy);
  man->FillNtupleDColumn(fIds.ximp,  ximp);
  man->FillNtupleDColumn(fIds.yimp,  yimp);
  man->FillNtupleDColumn(fIds.convZ, fPrimaryZ);

  // π⁰ 真值：两个 γ 的能量与夹角
  gE1 = fGammaE[0] / MeV; gE2 = fGammaE[1] / MeV;
  gCos = 0.0;
  if (fNGamma == 2) gCos = fGammaDir[0].dot(fGammaDir[1]);
  man->FillNtupleIColumn(fIds.ngamma, fNGamma);
  man->FillNtupleDColumn(fIds.gE1, gE1);
  man->FillNtupleDColumn(fIds.gE2, gE2);
  man->FillNtupleDColumn(fIds.gCos, gCos);
  (void)fIds.spd;
  (void)fIds.ps;
  (void)fIds.ecal;
  (void)fIds.ecalLayer;
  man->AddNtupleRow();
}
