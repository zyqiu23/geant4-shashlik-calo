#ifndef CaloConstants_hh
#define CaloConstants_hh 1

#include "globals.hh"
#include "G4SystemOfUnits.hh"

// ── 探测器横向分割 ─────────────────────────────────────────
constexpr G4int kNCellXY   = 10;                       // 10 × 10 阵列
constexpr G4int kNChannel  = kNCellXY * kNCellXY;      // 100 个通道
constexpr G4double kCellSize = 40.4 * CLHEP::mm;       // 单个 cell 边长
constexpr G4double kCaloWidth = kNCellXY * kCellSize;  // 404 mm

// ── 纵向分层（探测器中心取 z = 0，沿 +z 依次为 SPD → 真空 → Pb → 真空 → PS → ECAL）──
constexpr G4double kSPDThickness  = 15.0 * CLHEP::mm;
constexpr G4double kGapThickness  = 13.0 * CLHEP::mm;   // SPD/Pb 与 Pb/PS 之间的真空层
constexpr G4double kPbThickness   = 15.0 * CLHEP::mm;   // 铅转换层，2.67 X0
constexpr G4double kPSThickness   = 15.0 * CLHEP::mm;
constexpr G4int    kNECALLayer    = 66;
constexpr G4double kECALPbThick   = 2.0 * CLHEP::mm;
constexpr G4double kECALScintThick= 4.0 * CLHEP::mm;
constexpr G4double kECALLayerThick= kECALPbThick + kECALScintThick; // 6 mm
constexpr G4double kECALThickness = kNECALLayer * kECALLayerThick;  // 396 mm

// 探测器总长：SPD + 真空 + Pb + 真空 + PS + ECAL
constexpr G4double kCaloLength = kSPDThickness + kPbThickness
                               + kPSThickness + kECALThickness
                               + 2.0 * kGapThickness;                // 467 mm

// 取探测器中心为 z = 0，使题目的源位置 -(5 m + L/2) 距前表面正好 5 m。
constexpr G4double kCaloFrontZ = -0.5 * kCaloLength;   // -233.5 mm

// 各层前表面 z 坐标
constexpr G4double kSPDz   = kCaloFrontZ;                                  // -233.5 mm
constexpr G4double kPbz    = kSPDz + kSPDThickness + kGapThickness;        // -205.5 mm
constexpr G4double kPSz    = kPbz  + kPbThickness  + kGapThickness;        // -177.5 mm
constexpr G4double kECALz  = kPSz  + kPSThickness;                         // -162.5 mm

// ── 粒子源 ────────────────────────────────────────────────
// 题目坐标 (0, 0, -5 m - L/2)；因探测器中心在 z=0，它距前表面 5 m。
constexpr G4double kSourceZ = -(5000.0 * CLHEP::mm) - 0.5 * kCaloLength;  // -5233.5 mm

// ── 层编号（用于记录）──────────────────────────────────────
enum CaloLayer { kSPD = 0, kPS = 1, kECAL = 2 };

#endif
