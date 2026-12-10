#ifndef PrimaryGeneratorAction_hh
#define PrimaryGeneratorAction_hh 1

#include "G4VUserPrimaryGeneratorAction.hh"
#include "globals.hh"

class G4ParticleGun;
class G4Event;

/// 在距探测器前表面 5 m 处、以很小的角度范围入射
class PrimaryGeneratorAction : public G4VUserPrimaryGeneratorAction
{
  public:
    PrimaryGeneratorAction();
    ~PrimaryGeneratorAction() override;

    void GeneratePrimaries(G4Event* event) override;

    G4ParticleGun* GetParticleGun() const { return fGun; }

  private:
    G4ParticleGun* fGun = nullptr;
    G4double fHalfAngle = 0.0;   // 圆锥半角 [rad]，0 表示垂直入射
    G4double fX0 = 0.0;          // 入射点偏移 [mm]，默认打在 (0,0)
    G4double fY0 = 0.0;
};

#endif
