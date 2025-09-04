//
// Implement multiple muon decay as a G4VProcess. Built on skeleton of LBNEPerfectFocusingProcess.
//
#ifndef LBNEMultipleMuonDecayProcess_H
#define LBNEMultipleMuonDecayProcess_H 1
#include "globals.hh"
#include "G4VDiscreteProcess.hh"
#include "G4ParticleDefinition.hh"
#include "G4Step.hh"
#include "G4Track.hh"
#include "LBNERunManager.hh"
#include "LBNETrajectory.hh"


class  LBNEMultipleMuonDecayParticleChange: public G4VParticleChange {
public:

    LBNEMultipleMuonDecayParticleChange();
    ~LBNEMultipleMuonDecayParticleChange();
  
};

// 
// Multiple muon decays following Approach 2 of Yiding Yu's thesis as implemented in the NuMI GEANT4 simulation
//
class  LBNEMultipleMuonDecayProcess: public G4VDiscreteProcess {
public:
  
  LBNEMultipleMuonDecayProcess(const G4String &aName="pMultipleMuonCreation", G4ProcessType   aType =  fGeneral  );
  virtual ~LBNEMultipleMuonDecayProcess();
  
  
  LBNEMultipleMuonDecayParticleChange* PostStepDoIt (const G4Track &track, const G4Step &stepData);

  G4double PostStepGetPhysicalInteractionLength (const G4Track &track, G4double previousStepSize,
                                                   G4ForceCondition *condition);
  
  bool IsApplicable(const G4ParticleDefinition&);
  void StartTracking(G4Track *aTrack);
  G4double GetMeanFreePath(const G4Track&, G4double, G4ForceCondition*);
  void SetNParticles(int nPart);
  int GetNParticles();
  LBNETrajectory* GetParentTrajectory(int parentID);

private:

  // hide assignment operator as private
  LBNEMultipleMuonDecayProcess(const LBNEMultipleMuonDecayProcess&);
  LBNEMultipleMuonDecayProcess& operator = (const LBNEMultipleMuonDecayProcess &right);

//  
//The number of extra muons to generate, so if you want to double the number of muons per decay, this should be set to 1.
//Setting 0 muons (the default behavior) turns off this process entirely.
   int nParticles;
   G4RunManager* pRunManager;
   mutable LBNEMultipleMuonDecayParticleChange* fParticleChange; // We got to manage the memory oursefl here.. 
//
   double GetFreePath(const G4Track &track, G4double previousStepSize); // to avoid cloning code in Phys. Inter Length and mean Free path. 
};

#endif
