#include "PrimaryGeneratorAction.hh"
#include "CaloConstants.hh"

#include "G4ParticleGun.hh"
#include "G4ParticleTable.hh"
#include "G4ParticleDefinition.hh"
#include "G4Event.hh"
#include "G4SystemOfUnits.hh"
#include "Randomize.hh"

#include <cstdlib>
#include <cmath>

PrimaryGeneratorAction::PrimaryGeneratorAction()
{
  fGun = new G4ParticleGun(1);

  // 默认：1 GeV 光子；具体粒子与能量由宏里的 /gun/ 命令覆盖
  G4ParticleDefinition* gamma =
      G4ParticleTable::GetParticleTable()->FindParticle("gamma");
  fGun->SetParticleDefinition(gamma);
  fGun->SetParticleEnergy(1.0 * GeV);
  fGun->SetParticlePosition(G4ThreeVector(0.0, 0.0, kSourceZ));

  // "0.01 rad 内均匀入射"：按圆锥半角处理，可用环境变量覆盖
  fHalfAngle = 0.01;
  if (const char* env = std::getenv("CALO_HALFANGLE")) {
    fHalfAngle = std::atof(env);
  }

  // 可选：把入射点从 (0,0) 移到别处，用于检查 cell 角落简并的影响
  if (const char* ex = std::getenv("CALO_X0")) fX0 = std::atof(ex) * mm;
  if (const char* ey = std::getenv("CALO_Y0")) fY0 = std::atof(ey) * mm;
}

PrimaryGeneratorAction::~PrimaryGeneratorAction()
{
  delete fGun;
}

void PrimaryGeneratorAction::GeneratePrimaries(G4Event* event)
{
  fGun->SetParticlePosition(G4ThreeVector(fX0, fY0, kSourceZ));

  G4ThreeVector dir(0.0, 0.0, 1.0);
  if (fHalfAngle > 0.0) {
    // 圆锥内按立体角均匀抽样：cos(theta) 均匀
    const G4double cosMin = std::cos(fHalfAngle);
    const G4double cosTheta = cosMin + G4UniformRand() * (1.0 - cosMin);
    const G4double sinTheta = std::sqrt(std::max(0.0, 1.0 - cosTheta * cosTheta));
    const G4double phi = 2.0 * CLHEP::pi * G4UniformRand();
    dir = G4ThreeVector(sinTheta * std::cos(phi),
                        sinTheta * std::sin(phi),
                        cosTheta);
  }
  fGun->SetParticleMomentumDirection(dir);

  fGun->GeneratePrimaryVertex(event);
}
