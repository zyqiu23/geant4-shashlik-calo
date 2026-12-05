#include "DetectorConstruction.hh"
#include "ActionInitialization.hh"

#include "G4RunManager.hh"
#include "G4UImanager.hh"
#include "G4UIExecutive.hh"
#include "G4PhysListFactory.hh"
#include "G4VModularPhysicsList.hh"

#include <cstdlib>

int main(int argc, char** argv)
{
  auto* runManager = new G4RunManager;

  runManager->SetUserInitialization(new DetectorConstruction);

  // 强子过程必须开，否则 π+ 会直接穿透
  G4String physName = "FTFP_BERT";
  if (const char* env = std::getenv("CALO_PHYSLIST")) physName = env;
  G4PhysListFactory factory;
  G4VModularPhysicsList* physics = factory.GetReferencePhysList(physName);
  if (!physics) {
    G4cerr << "未知的物理列表: " << physName << G4endl;
    return 1;
  }
  runManager->SetUserInitialization(physics);

  runManager->SetUserInitialization(new ActionInitialization);

  G4UImanager* ui = G4UImanager::GetUIpointer();

  if (argc > 1) {
    // 批处理：依次执行命令行给出的宏
    for (int i = 1; i < argc; ++i) {
      ui->ApplyCommand(G4String("/control/execute ") + argv[i]);
    }
  } else {
    // 交互模式（服务器上无图形界面）
    auto* session = new G4UIExecutive(argc, argv);
    session->SessionStart();
    delete session;
  }

  delete runManager;
  return 0;
}
