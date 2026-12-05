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
}

void EventAction::AddEnergy(G4int layer, G4int cellId, G4double edep)
{
  if (cellId < 0 || cellId >= CaloEventData::kNChannel) return;
  switch (layer) {
    case kSPD:  fData.spd[cellId]  += edep; break;
    case kPS:   fData.ps[cellId]   += edep; break;
    case kECAL: fData.ecal[cellId] += edep; break;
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

  if (auto* vtx = event->GetPrimaryVertex()) {
    vx = vtx->GetX0() / mm;
    vy = vtx->GetY0() / mm;
    if (auto* prim = vtx->GetPrimary()) {
      pdg   = prim->GetPDGcode();
      etrue = prim->GetKineticEnergy() / MeV;   // 以 MeV 存储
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

  man->FillNtupleIColumn(fIds.pdg,   pdg);
  man->FillNtupleDColumn(fIds.etrue, etrue);
  man->FillNtupleDColumn(fIds.vx,    vx);
  man->FillNtupleDColumn(fIds.vy,    vy);
  (void)fIds.spd;
  (void)fIds.ps;
  (void)fIds.ecal;
  man->AddNtupleRow();
}
