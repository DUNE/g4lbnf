//
// Shift z coords of pi & K leaving the target surface to z bin centers, using a G4VDiscreteProcess.
// This process is set for charged pions & kaons in the run manager

#include "LBNFTargetZBinProcess.hh"
#include "LBNETrackInformation.hh"
#include "G4ios.hh"
#include "LBNERunManager.hh"
#include "LBNFParameterRegistry.hh"

LBNFTargetZBinProcess::LBNFTargetZBinProcess(const G4String &aName, G4ProcessType aType):
    G4VDiscreteProcess(aName, aType)
{
    enablePostStepDoIt = true;
    fParticleChange = nullptr;
    fPreviousStepInTarget = false;
    std::cout << "Setting up LBNFTargetZBinProcess " << std::endl;
    auto& PR=LBNFParameterRegistry::Instance();
    fTargetLength = PR.GetValue<G4double>("Target","Length") ;
    fTargetRadius = PR.GetValue<G4double>("Target","Radius");

    // Target starts at z = 0
    fzStart = 0.0;

    // z binning
    fNZBins = PR.GetValue<G4double>("Target","NumZBins");
    fdz = fTargetLength/(fNZBins*1.0);
    for (int iZ = 0; iZ < fNZBins; iZ++) {
	const double zC = (iZ + 0.5)*fdz + fzStart;
	std::cout<<"z bin "<<iZ<<" center = "<<zC<<std::endl;
	fZCenterVect.push_back(zC);
    }

    // We don't want to change tracks exiting the target downstream end-face, so subtract 1 cm from the target length
    fzEnd = fzStart + fTargetLength - 1.0*CLHEP::cm;
    std::cout << "Target z bin parameters: L = "<<fTargetLength<<", zStart = "<<fzStart<<", zEnd = "<<fzEnd<<", r = "<<fTargetRadius<<", Nz = "<<fNZBins<<std::endl;
}

LBNFTargetZBinProcess::~LBNFTargetZBinProcess() {;}

LBNFTargetZBinParticleChange* LBNFTargetZBinProcess::PostStepDoIt(const G4Track &aTrack, const G4Step &stepData) {

    // Define the change of position as a Post step.
    // The new particle will be considered as a secondary, preserving the particle ancestry for the dk2nu Ntuple.

    // Delete previous instance of the particle change
    if (fParticleChange) {
	delete fParticleChange;
	fParticleChange = nullptr;
    }

    // Get particle info
    const G4DynamicParticle *pDynamic = aTrack.GetDynamicParticle();
    const G4ParticleDefinition *pDef = (pDynamic != nullptr) ? pDynamic->GetDefinition() : nullptr;
    if (!pDef) return nullptr;

    // Recheck that we have charged pions or kaons
    const int pId = std::abs(pDef->GetPDGEncoding());
    if (pId != 211  &&  pId !=321) return nullptr; // Should not occur

    // Current track info
    const LBNETrackInformation *oldTrkInfo = reinterpret_cast<const LBNETrackInformation*>(aTrack.GetUserInformation());
    if (!oldTrkInfo || oldTrkInfo->GetPFFlag() == 1) return nullptr;

    // Now stack it's replacement, defined as a secondary
    LBNETrackInformation *newTrkInfo = new LBNETrackInformation();
    newTrkInfo->SetDecayCode(oldTrkInfo->GetDecayCode());
    newTrkInfo->SetTgen(oldTrkInfo->GetTgen());
    newTrkInfo->SetNImpWt(oldTrkInfo->GetNImpWt());
    newTrkInfo->SetPFFlag(1);

    // Use pre step point
    G4ThreeVector aNewPos(stepData.GetPreStepPoint()->GetPosition());

    // Displace the track in z to be one of the bin centers
    double zPos = aNewPos[2];
    aNewPos[2] = GetZBinCenter(zPos);

    // Define new particle, using same type & momentum
    G4DynamicParticle *aNewPart = new G4DynamicParticle(pDef, pDynamic->GetMomentum());
    // Define new track
    G4Track *aNewTrack = new G4Track(aNewPart, aTrack.GetLocalTime(), aNewPos);
    // Geant4 tracking does not copy the user info, so we should delete it
    delete newTrkInfo;

    // Define the particle change as a new "secondary" track, stopping the original one
    fParticleChange = new LBNFTargetZBinParticleChange();
    fParticleChange->AddSecondary(aNewTrack);
    fParticleChange->ProposeTrackStatus(fStopAndKill);

    // Return the particle change
    return fParticleChange;

}

double LBNFTargetZBinProcess::GetZBinCenter(double zCoord) const
{
    double zC(zCoord);
    if (fdz <= 0) {return zC;}

    const int iZ = int((zCoord - fzStart)/fdz);
    if (iZ >= 0 && iZ < fNZBins) {
	zC = fZCenterVect[iZ];
    }
    return zC;
}

G4double LBNFTargetZBinProcess::GetMeanFreePath(const G4Track &aTrack, G4double /*previousStepSize*/, G4ForceCondition* aCond) {

    // This function is used to find out if a track has crossed the target boundary.
    // The tracking routine will call this mean free path function for this process, and it is here we
    // can decide whether the PostStepDoIt() is called or not, which will then change the track z coord

    const G4Step *theStep = aTrack.GetStep();
    const G4StepPoint *prePoint = theStep->GetPreStepPoint();
    const G4String pName = aTrack.GetParticleDefinition()->GetParticleName();
    const G4LogicalVolume *preLogV = prePoint->GetPhysicalVolume()->GetLogicalVolume();
    const std::string preMaterial = preLogV->GetMaterial()->GetName();

    // Don't force this condition yet
    *aCond = NotForced;

    // Find the track step that is near the target boundary:
    // a) Find the step that is inside the target.
    // b) Find the next step that is in the helium gas near the target surface boundary.
    // c) Forcing the condition will then use PostStepDoIt() to change the track z position.
    // d) Otherwise all other tracks remain unchanged

    // If a track crosses the target surface, one step will have its pre & post points inside
    // the target, while its next step will have its pre & post points outside. We don't have
    // steps that have their pre points inside the target and their post points outside...
    if (!fPreviousStepInTarget && preMaterial == "Target") {
	fPreviousStepInTarget = true;
    }

    // Check if the track, previously in the target, is now in the He gas region
    if (fPreviousStepInTarget && preMaterial == "Helium") {

	// Check if we are near the cylindrical target surface
	const G4ThreeVector prePos = prePoint->GetPosition();
	const double r = prePos.perp()*CLHEP::mm;
	const double z = prePos.z()*CLHEP::mm;

	// Check point is inside target
	if (fabs(r - fTargetRadius) < 0.1*CLHEP::mm && z >= fzStart && z < fzEnd) {
	    //std::cout<<pName<<" inside target r = "<<r<<", z = "<<z<<std::endl;
	    // Force the condition to call PostStepDoIt() to change track z coord
	    *aCond = Forced;
	}

	// Reset previous step in target flag
	fPreviousStepInTarget = false;
    }

    return DBL_MAX;
}

G4bool LBNFTargetZBinProcess::IsApplicable(const G4ParticleDefinition &pDef) {

    // Only use this process for charged pions & kaons
    const int pid = std::abs(pDef.GetPDGEncoding());
    if (pid == 211 || pid == 321) return true;
    return false;
}
