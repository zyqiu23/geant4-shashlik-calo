#ifndef DetectorConstruction_hh
#define DetectorConstruction_hh 1

#include "G4VUserDetectorConstruction.hh"
#include "globals.hh"

class G4VPhysicalVolume;

/// 搭建 Shashlik 取样型量能器：
///   SPD (C8H8 15 mm) → 真空 13 mm → 铅转换层 (Pb 15 mm) → 真空 13 mm
///   → PS (C8H8 15 mm) → ECAL 66 × (2 mm Pb + 4 mm C8H8)，
///   横向均为 10 × 10 阵列；探测器总长 467 mm，中心取 z = 0。
class DetectorConstruction : public G4VUserDetectorConstruction
{
  public:
    DetectorConstruction() = default;
    ~DetectorConstruction() override = default;

    G4VPhysicalVolume* Construct() override;

  private:
    /// 在母体积内放一层 10 × 10 的闪烁体阵列
    /// @param mother   母体积
    /// @param zLocal   该阵列在母体积中的局部 z 中心
    /// @param thick    闪烁体厚度
    /// @param cellName 单 cell 的体积名（SteppingAction 据此识别层）
    void BuildCellArray(G4LogicalVolume* mother, G4double zLocal, G4double thick,
                        const G4String& cellName);
};

#endif
