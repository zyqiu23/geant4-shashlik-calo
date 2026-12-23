#ifndef EventAction_hh
#define EventAction_hh 1

#include "G4UserEventAction.hh"
#include "G4ThreeVector.hh"
#include "globals.hh"

#include <array>
#include <vector>

/// 单个事例的探测器数据：三层各自的 10×10 通道沉积能量
struct CaloEventData {
  static constexpr G4int kNChannel = 100;
  static constexpr G4int kNLayer   = 66;
  std::array<G4double, kNChannel> spd{};
  std::array<G4double, kNChannel> ps{};
  std::array<G4double, kNChannel> ecal{};
  std::array<G4double, kNLayer>   ecalLayer{};   // 逐层能量，用于求簇射纵深

  void Reset()
  {
    spd.fill(0.0);
    ps.fill(0.0);
    ecal.fill(0.0);
    ecalLayer.fill(0.0);
  }
};

/// ntuple 各列的编号，由 RunAction 在开始运行时填入
struct NtupleIds {
  G4int pdg  = -1;
  G4int etrue = -1;
  G4int vx   = -1;
  G4int vy   = -1;
  G4int spd  = -1;
  G4int ps   = -1;
  G4int ecal = -1;
  G4int ximp = -1;
  G4int yimp = -1;
  G4int ecalLayer = -1;
  G4int convZ = -1;
  G4int ngamma = -1;
  G4int gE1 = -1, gE2 = -1, gCos = -1;
};

class EventAction : public G4UserEventAction
{
  public:
    EventAction() = default;
    ~EventAction() override = default;

    void BeginOfEventAction(const G4Event* event) override;
    void EndOfEventAction(const G4Event* event) override;

    /// SteppingAction 每走一步调用一次
    void AddEnergy(G4int layer, G4int cellId, G4double edep, G4int ecLayer = -1);

    void SetNtupleIds(const NtupleIds& ids) { fIds = ids; }

    /// 记录初级粒子最后一步的位置（光子在此转换）
    void SetPrimaryZ(G4double z) { fPrimaryZ = z; }

    /// 记录 π⁰ 衰变出的两个光子（真值，用于 π⁰ 验证）
    void AddTruthGamma(G4double e, const G4ThreeVector& dir) {
      if (fNGamma < 2) { fGammaE[fNGamma] = e; fGammaDir[fNGamma] = dir; ++fNGamma; }
    }
    G4int GetNGamma() const { return fNGamma; }

    CaloEventData& Data() { return fData; }
    const CaloEventData& Data() const { return fData; }

    // 供 ntuple 的 vector 列直接引用（固定 100 个通道）
    std::vector<G4double>& SpdVec()  { return fSpdVec; }
    std::vector<G4double>& PsVec()   { return fPsVec; }
    std::vector<G4double>& EcalVec() { return fEcalVec; }
    std::vector<G4double>& EcalLayerVec() { return fEcalLayerVec; }

  private:
    CaloEventData fData;
    NtupleIds fIds;
    G4double fPrimaryZ = -999.0;   // 初级光子终点 z [mm]，-999 表示未记录
    G4int fNGamma = 0;
    G4double fGammaE[2] = {0.0, 0.0};
    G4ThreeVector fGammaDir[2];
    std::vector<G4double> fSpdVec  = std::vector<G4double>(CaloEventData::kNChannel, 0.0);
    std::vector<G4double> fPsVec   = std::vector<G4double>(CaloEventData::kNChannel, 0.0);
    std::vector<G4double> fEcalVec = std::vector<G4double>(CaloEventData::kNChannel, 0.0);
    std::vector<G4double> fEcalLayerVec = std::vector<G4double>(CaloEventData::kNLayer, 0.0);
};

#endif
