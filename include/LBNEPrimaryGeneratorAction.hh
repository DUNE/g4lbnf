#ifndef LBNEPrimaryGeneratorAction_h
#define LBNEPrimaryGeneratorAction_h 1

#include "G4VUserPrimaryGeneratorAction.hh"
#include "G4ThreeVector.hh"

#include <fstream>

class G4RunManager;
class G4ParticleGun;
class G4ParticleDefinition;
class TH1F;

struct PrimaryParticle {
  G4ThreeVector pos=G4ThreeVector(0,0,0);
  G4ThreeVector dir=G4ThreeVector(0,0,1);
  G4double ekin=0;
  G4double weight=1;
  G4double tgen=0;
  G4ParticleDefinition* pdef=nullptr;
};
  
class LBNEPrimaryGeneratorAction : public G4VUserPrimaryGeneratorAction
{
public:
  LBNEPrimaryGeneratorAction();
  ~LBNEPrimaryGeneratorAction();

  void GeneratePrimaries(G4Event* anEvent) override;
  
  void Configure();

  G4double GetWeight() { return fCurrentWeight; }
  G4int    GetTgen()   { return fCurrentTgen; }
  G4double GetBeamOffsetX() const { return fBeamX; }
  G4double GetBeamOffsetY() const { return fBeamY; }
  G4double GetBeamOffsetZ() const { return fBeamZ; }
  G4double GetBeamSigmaX() const { return fBeamSigmaX; }
  G4double GetBeamSigmaY() const { return fBeamSigmaY; }
  G4double GetBeamAngleTheta() const { return fBeamAngleTheta; }
  G4double GetBeamAnglePhi() const { return fBeamAnglePhi; }

  G4int GetCurrentPrimaryNo() const {return fCurrentPrimaryNo;}

private:
  PrimaryParticle GenerateStdPrimary();
  PrimaryParticle GenerateCourantSnyderPrimary();
  PrimaryParticle GenerateAnnularPrimary();
  PrimaryParticle GenerateFlukaPrimary();

  void ConfigureStandard();
  void ConfigureCourantSnyder();
  void ConfigureAnnular();
  void ConfigureFileInput();
  
  G4ThreeVector RndPosition();
  
  G4ParticleGun* fParticleGun;
  G4int fNumberOfEventsToProcess;
  
  // Properties of currently generated primary
  G4int fCurrentPrimaryNo;
  G4double fCurrentWeight;
  G4double fCurrentTgen;
  G4ThreeVector fCurrentPosition;
  G4ThreeVector fCurrentDirection;
  G4double fCurrentKinEnergy;
  G4ParticleDefinition* fCurrentParticleDefinition;

  G4String fBeamInput; // what type of source is used Standard, Courant-Snyder,
                       // Annular, Fluka

  // Beam settings (when not using input file)
  G4String fBeamParticle;
  G4double fBeamX;
  G4double fBeamY;
  G4double fBeamZ;

  G4double fBeamSigmaX;
  G4double fBeamSigmaY;

  G4double fBeamAngleTheta;
  G4double fBeamAnglePhi;
  G4bool fBeamCorrectForAngle;
  
  G4double fBeamMaxX;
  G4double fBeamMaxY;

  G4ParticleDefinition* fBeamPrimaryDefinition;
  G4double fBeamKinEnergy;
  G4double fBeamMomentum;
  G4ThreeVector fBeamDirection;
  
  // Courant Snyder
  G4double fBeamEmittanceX;
  G4double fBeamEmittanceY;
  G4double fBeamAlphaFunctionX;
  G4double fBeamAlphaFunctionY;
  G4double fBeamBetaFunctionX;
  G4double fBeamBetaFunctionY;
  G4double fBeamBetaFuncGenX;
  G4double fBeamBetaFuncGenY;
  
  // Annular radius
  TH1F* fHistAnnularRadial;
  G4double fRadiusAnnularBeam;

  // When using input file
  G4String fInputFileName;
  std::ifstream fInputFile;
};

#endif
