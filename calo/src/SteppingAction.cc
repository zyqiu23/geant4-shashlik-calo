#include "SteppingAction.hh"
#include "EventAction.hh"
#include "CaloConstants.hh"

#include "G4Step.hh"
#include "G4StepPoint.hh"
#include "G4TouchableHandle.hh"
#include "G4VPhysicalVolume.hh"
#include "G4LogicalVolume.hh"

SteppingAction::SteppingAction(EventAction* eventAction)
  : fEventAction(eventAction)
{}

void SteppingAction::UserSteppingAction(const G4Step* step)
{
  // 初级粒子的终点 = 光子转换位置（用于测真实转换概率）
  if (step->GetTrack()->GetTrackID() == 1) {
    fEventAction->SetPrimaryZ(step->GetPostStepPoint()->GetPosition().z() / mm);
  }

  const G4double edep = step->GetTotalEnergyDeposit();
  if (edep <= 0.0) return;

  // 只有 C8H8 闪烁体里的沉积才算信号；铅层不采样
  G4TouchableHandle touchable = step->GetPreStepPoint()->GetTouchableHandle();
  if (touchable->GetHistoryDepth() < 1) return;

  const G4LogicalVolume* lv = touchable->GetVolume(0)->GetLogicalVolume();
  const G4String& name = lv->GetName();

  G4int layer = -1;
  if      (name == "SPDScint")  layer = kSPD;
  else if (name == "PSScint")   layer = kPS;
  else if (name == "ECALScint") layer = kECAL;
  else return;

  const G4int cellId = touchable->GetCopyNumber(0);
  // ECAL 的母体积是 ECALLayer，其 copy number 就是层号 0–65
  G4int ecLayer = -1;
  if (layer == kECAL && touchable->GetHistoryDepth() >= 1) {
    ecLayer = touchable->GetCopyNumber(1);
  }
  fEventAction->AddEnergy(layer, cellId, edep, ecLayer);
}
