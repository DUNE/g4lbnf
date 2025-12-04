//
// G4VDiscreteProcess to shift z coords of charged pi & K leaving the target surface to z bin centers
//
#ifndef LBNFTargetZBinProcess_H
#define LBNFTargetZBinProcess_H 1

#include "globals.hh"
#include "G4VDiscreteProcess.hh"
#include "G4ParticleDefinition.hh"
#include "G4Step.hh"
#include "G4Track.hh"

#include <vector>

class LBNFTargetZBinParticleChange: public G4VParticleChange {
public:

    LBNFTargetZBinParticleChange() {;}
    ~LBNFTargetZBinParticleChange() {;}

};

class LBNFTargetZBinProcess: public G4VDiscreteProcess {
public:

    LBNFTargetZBinProcess(const G4String &aName ="pZBin", G4ProcessType aType = fGeneral);
    virtual ~LBNFTargetZBinProcess();

    LBNFTargetZBinParticleChange* PostStepDoIt(const G4Track &track, const G4Step &stepData);

    bool IsApplicable(const G4ParticleDefinition&);
    G4double GetMeanFreePath(const G4Track&, G4double, G4ForceCondition*);

private:

    // Hide copy & assignment operators as private
    LBNFTargetZBinProcess(const LBNFTargetZBinProcess&);
    LBNFTargetZBinProcess& operator = (const LBNFTargetZBinProcess &right);

    mutable LBNFTargetZBinParticleChange* fParticleChange;
    bool fPreviousStepInTarget;
    double fTargetLength, fTargetLength1, fTargetRadius;
    int fNZBins;
    double fzStart, fzEnd, fdz;
    std::vector<double> fZCenterVect;

    double GetZBinCenter(double zCoord) const;

    // To avoid cloning code in Phys. Inter Length and mean Free path
    double GetFreePath(const G4Track &track, G4double previousStepSize);
};

#endif
