#ifndef CaloConstants_hh
#define CaloConstants_hh 1

#include "globals.hh"
#include "G4SystemOfUnits.hh"

// ── 探测器横向分割 ─────────────────────────────────────────
constexpr G4int kNCellXY   = 10;                       // 10 × 10 阵列
constexpr G4int kNChannel  = kNCellXY * kNCellXY;      // 100 个通道
constexpr G4double kCellSize = 40.4 * CLHEP::mm;       // 单个 cell 边长
constexpr G4double kCaloWidth = kNCellXY * kCellSize;  // 404 mm

// ── 纵向分层（前表面取 z = 0）──────────────────────────────
constexpr G4double kSPDThickness  = 15.0 * CLHEP::mm;
constexpr G4double kPbThickness   = 15.0 * CLHEP::mm;   // 铅转换层，2.67 X0
constexpr G4double kPSThickness   = 15.0 * CLHEP::mm;
constexpr G4int    kNECALLayer    = 66;
constexpr G4double kECALPbThick   = 2.0 * CLHEP::mm;
constexpr G4double kECALScintThick= 4.0 * CLHEP::mm;
constexpr G4double kECALLayerThick= kECALPbThick + kECALScintThick; // 6 mm
constexpr G4double kECALThickness = kNECALLayer * kECALLayerThick;  // 396 mm

// 真空层（文档第 4 页纵剖面图）：
//   SPD(15) → 真空(13) → Pb(15) → 真空(13) → PS(15) → ECAL(396)
constexpr G4double kVacGap = 13.0 * CLHEP::mm;

// 各层前表面 z 坐标
constexpr G4double kSPDz   = 0.0;
constexpr G4double kPbz    = kSPDz + kSPDThickness + kVacGap;   // 28 mm
constexpr G4double kPSz    = kPbz  + kPbThickness  + kVacGap;   // 56 mm
constexpr G4double kECALz  = kPSz  + kPSThickness;               // 71 mm

// 探测器总长：15+13+15+13+15+396 = 467 mm
constexpr G4double kCaloLength = kSPDThickness + kPbThickness
                               + kPSThickness + kECALThickness + 2 * kVacGap; // 467 mm

// ── 粒子源 ────────────────────────────────────────────────
// 距探测器前表面 5 m，且必须位于 World 内
constexpr G4double kSourceZ = -(5000.0 * CLHEP::mm) - 0.5 * kCaloLength;

// ── 层编号（用于记录）──────────────────────────────────────
enum CaloLayer { kSPD = 0, kPS = 1, kECAL = 2 };

#endif
