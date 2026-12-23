#include "RunAction.hh"
#include "EventAction.hh"

#include "G4AnalysisManager.hh"
#include "G4Run.hh"
#include "G4SystemOfUnits.hh"

#include <cstdlib>
#include <string>

RunAction::RunAction(EventAction* eventAction)
  : fEventAction(eventAction)
{
  auto* man = G4AnalysisManager::Instance();
  man->SetDefaultFileType("root");
  man->SetVerboseLevel(0);

  man->CreateNtuple("calo", "Shashlik calorimeter hits");
  NtupleIds ids;
  ids.pdg   = man->CreateNtupleIColumn("pdg");     // 初级粒子 PDG 码
  ids.etrue = man->CreateNtupleDColumn("Etrue");   // 真实能量 [MeV]
  ids.vx    = man->CreateNtupleDColumn("vx");      // 入射点 x [mm]
  ids.vy    = man->CreateNtupleDColumn("vy");      // 入射点 y [mm]
  ids.spd   = man->CreateNtupleDColumn("spd",  fEventAction->SpdVec());   // 100 通道 [MeV]
  ids.ps    = man->CreateNtupleDColumn("ps",   fEventAction->PsVec());
  ids.ecal  = man->CreateNtupleDColumn("ecal", fEventAction->EcalVec());
  ids.ximp  = man->CreateNtupleDColumn("ximp");   // 探测器前表面入射点 [mm]
  ids.yimp  = man->CreateNtupleDColumn("yimp");
  ids.ecalLayer = man->CreateNtupleDColumn("ecalLayer", fEventAction->EcalLayerVec());  // 66 层
  ids.convZ = man->CreateNtupleDColumn("convZ");   // 初级光子终点 z [mm]
  ids.ngamma = man->CreateNtupleIColumn("ngamma"); // π⁰ 衰变产物 γ 数（真值）
  ids.gE1    = man->CreateNtupleDColumn("gE1");    // 两个 γ 的真实能量 [MeV]
  ids.gE2    = man->CreateNtupleDColumn("gE2");
  ids.gCos   = man->CreateNtupleDColumn("gCos");   // 两个 γ 真实夹角的 cos
  man->FinishNtuple();

  fEventAction->SetNtupleIds(ids);
}

void RunAction::BeginOfRunAction(const G4Run* /*run*/)
{
  auto* man = G4AnalysisManager::Instance();

  // 输出文件名可用环境变量覆盖，便于批量扫描
  std::string out = "calo.root";
  if (const char* env = std::getenv("CALO_OUT")) out = env;
  man->OpenFile(out);
}

void RunAction::EndOfRunAction(const G4Run* run)
{
  auto* man = G4AnalysisManager::Instance();
  man->Write();
  man->CloseFile();

  G4cout << "[calo] 事例数 = " << run->GetNumberOfEvent()
         << G4endl;
}
