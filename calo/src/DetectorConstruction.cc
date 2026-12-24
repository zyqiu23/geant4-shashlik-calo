#include "DetectorConstruction.hh"
#include "CaloConstants.hh"

#include "G4NistManager.hh"
#include "G4Box.hh"
#include "G4LogicalVolume.hh"
#include "G4PVPlacement.hh"
#include "G4SystemOfUnits.hh"

G4VPhysicalVolume* DetectorConstruction::Construct()
{
  auto* nist = G4NistManager::Instance();
  G4Material* air    = nist->FindOrBuildMaterial("G4_AIR");
  G4Material* vacuum = nist->FindOrBuildMaterial("G4_Galactic");
  G4Material* lead   = nist->FindOrBuildMaterial("G4_Pb");

  // ── World：必须包住 5 m 飞行段和探测器本体 ──────────────
  const G4double worldHalfXY = 800.0 * mm;
  const G4double worldHalfZ  = 5600.0 * mm;
  auto* solidWorld = new G4Box("World", worldHalfXY, worldHalfXY, worldHalfZ);
  auto* logicWorld = new G4LogicalVolume(solidWorld, air, "World");
  auto* physWorld  = new G4PVPlacement(nullptr, G4ThreeVector(), logicWorld,
                                       "World", nullptr, false, 0);

  // ── 每层一个母体积，使各层 cell 的 copy number 都可从 0 开始 ──
  auto* solidSPDLayer = new G4Box("SPDLayer", 0.5 * kCaloWidth,
                                  0.5 * kCaloWidth, 0.5 * kSPDThickness);
  auto* logicSPDLayer = new G4LogicalVolume(solidSPDLayer, air, "SPDLayer");
  new G4PVPlacement(nullptr, G4ThreeVector(0, 0, kSPDz + 0.5 * kSPDThickness),
                    logicSPDLayer, "SPDLayer", logicWorld, false, 0);

  // 铅转换层：不记录能量，整块即可
  auto* solidPb = new G4Box("PbLayer", 0.5 * kCaloWidth,
                            0.5 * kCaloWidth, 0.5 * kPbThickness);
  auto* logicPb = new G4LogicalVolume(solidPb, lead, "PbLayer");
  new G4PVPlacement(nullptr, G4ThreeVector(0, 0, kPbz + 0.5 * kPbThickness),
                    logicPb, "PbLayer", logicWorld, false, 0);

  auto* solidPSLayer = new G4Box("PSLayer", 0.5 * kCaloWidth,
                                 0.5 * kCaloWidth, 0.5 * kPSThickness);
  auto* logicPSLayer = new G4LogicalVolume(solidPSLayer, air, "PSLayer");
  new G4PVPlacement(nullptr, G4ThreeVector(0, 0, kPSz + 0.5 * kPSThickness),
                    logicPSLayer, "PSLayer", logicWorld, false, 0);

  // ── 两段 13 mm 真空层（作业第 4 页纵剖面图）─────────────
  auto* solidVacuum = new G4Box("VacuumGap", 0.5 * kCaloWidth,
                                0.5 * kCaloWidth, 0.5 * kGapThickness);
  auto* logicVacuum = new G4LogicalVolume(solidVacuum, vacuum, "VacuumGap");
  new G4PVPlacement(nullptr, G4ThreeVector(0, 0, kSPDz + kSPDThickness
                                          + 0.5 * kGapThickness),
                    logicVacuum, "VacuumGapSPDPb", logicWorld, false, 0);
  new G4PVPlacement(nullptr, G4ThreeVector(0, 0, kPbz + kPbThickness
                                          + 0.5 * kGapThickness),
                    logicVacuum, "VacuumGapPbPS", logicWorld, false, 1);

  BuildCellArray(logicSPDLayer, 0.0,               kSPDThickness,   "SPDScint");
  BuildCellArray(logicPSLayer,  0.0,               kPSThickness,    "PSScint");

  // ── ECAL：66 层 (2 mm Pb + 4 mm 闪烁体) ──────────────────
  auto* solidECALLayer = new G4Box("ECALLayer", 0.5 * kCaloWidth,
                                   0.5 * kCaloWidth, 0.5 * kECALLayerThick);
  auto* logicECALLayer = new G4LogicalVolume(solidECALLayer, air, "ECALLayer");

  auto* solidECALPb = new G4Box("ECALPb", 0.5 * kCaloWidth,
                                0.5 * kCaloWidth, 0.5 * kECALPbThick);
  auto* logicECALPb = new G4LogicalVolume(solidECALPb, lead, "ECALPb");

  // 层内局部坐标：Pb 占 [-3,-1] mm，闪烁体占 [-1,+3] mm，中心在 +1 mm
  const G4double scintZ = -0.5 * kECALLayerThick + kECALPbThick
                          + 0.5 * kECALScintThick;

  for (G4int i = 0; i < kNECALLayer; ++i) {
    const G4double zLayer = kECALz + i * kECALLayerThick;
    new G4PVPlacement(nullptr, G4ThreeVector(0, 0, zLayer + 0.5 * kECALLayerThick),
                      logicECALLayer, "ECALLayer", logicWorld, false, i);
    new G4PVPlacement(nullptr, G4ThreeVector(0, 0, -0.5 * kECALLayerThick
                                            + 0.5 * kECALPbThick),
                      logicECALPb, "ECALPb", logicECALLayer, false, 1000);
    BuildCellArray(logicECALLayer, scintZ, kECALScintThick, "ECALScint");
  }

  return physWorld;
}

void DetectorConstruction::BuildCellArray(G4LogicalVolume* mother, G4double zLocal,
                                          G4double thick, const G4String& cellName)
{
  auto* nist  = G4NistManager::Instance();
  G4Material* scint = nist->FindOrBuildMaterial("G4_POLYSTYRENE");

  auto* solid = new G4Box(cellName, 0.5 * kCellSize, 0.5 * kCellSize,
                          0.5 * thick);
  auto* logic = new G4LogicalVolume(solid, scint, cellName);

  for (G4int iy = 0; iy < kNCellXY; ++iy) {
    for (G4int ix = 0; ix < kNCellXY; ++ix) {
      const G4int id = iy * kNCellXY + ix;
      const G4double x = (ix - 0.5 * (kNCellXY - 1)) * kCellSize;
      const G4double y = (iy - 0.5 * (kNCellXY - 1)) * kCellSize;
      new G4PVPlacement(nullptr, G4ThreeVector(x, y, zLocal), logic, cellName,
                        mother, false, id, false);
    }
  }
}
