#include "LBNEStackingAction.hh"
#include "LBNERunAction.hh"
#include "LBNEImpWeight.hh"
#include "LBNETrackInformation.hh"
#include "LBNETrajectory.hh"
#include "LBNEAnalysis.hh"
#include "LBNERunManager.hh"
#include "LBNFLogger.hh"

#include "G4SDManager.hh"
#include "G4RunManager.hh"
#include "G4Event.hh"
#include "G4HCofThisEvent.hh"
#include "G4Track.hh"
#include "G4TrackStatus.hh"
#include "G4ParticleDefinition.hh"
#include "G4ParticleTypes.hh"
#include "G4ios.hh"
#include "G4TransportationManager.hh"
#include "G4HadronicProcess.hh"
#include "G4Nucleus.hh"

//----------------------------------------------------------------------------------
LBNEStackingAction::LBNEStackingAction()
{
  LOG_DEBUG<<"Constructor called";
  pRunManager=(LBNERunManager*)LBNERunManager::GetRunManager();
  doImportanceWeightSelection = true; // Per G4Numi tradition.. 
  fStackingKillingThreshold = 0.050*CLHEP::GeV;
}

//----------------------------------------------------------------------------------
LBNEStackingAction::~LBNEStackingAction()
{
  LOG_DEBUG<<"Destructor called";
}

//----------------------------------------------------------------------------------
G4ClassificationOfNewTrack LBNEStackingAction::ClassifyNewTrack(const G4Track * aTrack)
{
   //
   // v410.2:  Rare bug somewhere, we have track with bad parameters, we do not want them.. 
   //
   G4ThreeVector posTmp = aTrack->GetPosition();
   G4ThreeVector momTmp = aTrack->GetMomentum();
   for (size_t k=0; k != 3; k++) {
     if (std::isnan(posTmp[k])) {
       std::cerr << " LBNEStackingAction::ClassifyNewTrack, position has NaN, rejected " << std::endl;
       return fKill; 
     }
     if (std::isnan(momTmp[k])) {
       std::cerr << " LBNEStackingAction::ClassifyNewTrack, momentum has NaN, rejected " << std::endl;
       return fKill; 
     }
   }
   if (std::isnan(aTrack->GetTotalEnergy()) || std::isnan(aTrack->GetKineticEnergy())) {
       std::cerr << " LBNEStackingAction::ClassifyNewTrack, Energy is NaN, rejected " << std::endl;
       return fKill; 
   }

   LBNETrackInformation* info = reinterpret_cast<LBNETrackInformation*>(aTrack->GetUserInformation());

   // Record the target nucleus now. The hadronic process object is shared by all tracks of this
   // particle type, so by the time this track is tracked another interaction may have reset it.
   auto hadronic = dynamic_cast<const G4HadronicProcess*>(aTrack->GetCreatorProcess());
   if (info!=0 && hadronic) {
     const G4Nucleus* nucleus = hadronic->GetTargetNucleus();
     info->SetPDGNucleus(1000000000 + nucleus->GetZ_asInt()*10000 + nucleus->GetA_asInt()*10);
   }

   if (info!=0 && aTrack->GetCreatorProcess()->GetProcessName()=="pMultipleMuonCreation") {
    info->SetDecayCode(-9999);
    info->SetExtraMuProcessFlag(1);

    const_cast<G4Track*>(aTrack)->SetUserInformation(info);
   }

  G4ClassificationOfNewTrack classification = fUrgent;

  // 
  // Now do the reclassification, for CPU speed optimization.. 
  //
  LBNEStackingAction::KillEMParticles(classification, aTrack);
  LBNEStackingAction::KillThresholdParticles(classification, aTrack);
  LBNEStackingAction::KillUnimportantParticles(classification, aTrack);
    
  LBNEStackingAction::UnKillMuonAlcoveParticles(classification,aTrack);
      
  return classification;
}

void LBNEStackingAction::UnKillMuonAlcoveParticles(G4ClassificationOfNewTrack &classification, const G4Track* aTrack)
{
  if (classification != fKill) return;

  LBNERunManager* runMan = dynamic_cast<LBNERunManager*>(G4RunManager::GetRunManager());
  if (!runMan->GetCreateAlcoveTrackingOutput()) return;
  G4Navigator* navigator = G4TransportationManager::GetTransportationManager()->GetNavigatorForTracking();

  G4String str = "";
  if (aTrack->GetVolume()) {
    if (aTrack->GetVolume()->GetLogicalVolume()) { 
      str = aTrack->GetVolume()->GetLogicalVolume()->GetName();
    }
  } else {
    str = navigator->LocateGlobalPointAndSetup(aTrack->GetPosition())->GetLogicalVolume()->GetName();
  }
  
  if (str == "HadronAbsorberSculpAirBuffer" || str =="MuonTrackingBox" || str == "HadronAbsorberSculpBackWall")
  {
    classification = fUrgent;
  }
}

//----------------------------------------------------------------------------------
void LBNEStackingAction::KillEMParticles(G4ClassificationOfNewTrack &classification, 
					 const G4Track * aTrack)
{
  G4ParticleDefinition * particleType = aTrack->GetDefinition();
  // Discard Gammas, Electrons, ...
  if ( (particleType==G4Gamma::GammaDefinition()       ||
        particleType==G4Electron::ElectronDefinition()  ||
        particleType==G4Positron::PositronDefinition() ) &&
       (classification != fKill) )
    {classification = fKill;} 
}

//----------------------------------------------------------------------------------
void LBNEStackingAction::KillThresholdParticles(G4ClassificationOfNewTrack& classification, 
						const G4Track * aTrack)
{
  G4ParticleDefinition * particleType = aTrack->GetDefinition();
  //Discard particles with kinetic energy < KillTracking Threshold.GeV (that are not neutrinos)
  if ((particleType!=G4NeutrinoE::NeutrinoEDefinition())&&
      (particleType!=G4NeutrinoMu::NeutrinoMuDefinition())&&
      (particleType!=G4NeutrinoTau::NeutrinoTauDefinition())&&
      (particleType!=G4AntiNeutrinoE::AntiNeutrinoEDefinition())&&
      (particleType!=G4AntiNeutrinoMu::AntiNeutrinoMuDefinition())&&
      (particleType!=G4AntiNeutrinoTau::AntiNeutrinoTauDefinition())) {
    G4double energy = aTrack->GetKineticEnergy();
    if ((energy < fStackingKillingThreshold ) && (classification != fKill))
      {classification = fKill;} 
  }   
}

//----------------------------------------------------------------------------------
void LBNEStackingAction::KillUnimportantParticles(G4ClassificationOfNewTrack& classification, 
						  const G4Track * aTrack)
{
  //If importance weighting might be on:
  if ((classification != fKill)) {
    LBNETrackInformation* trackInfo=(LBNETrackInformation*)(aTrack->GetUserInformation());  
    if (doImportanceWeightSelection) { 
      if (trackInfo!=0) {
	G4double Nimpweight=LBNEImpWeight::CalculateImpWeight(aTrack);
	if(Nimpweight==0.) { classification = fKill; } 
	else               { trackInfo->SetNImpWt(Nimpweight); }
      }
    } else {
    // We do not change the classification.. 
      if (trackInfo!=0) trackInfo->SetNImpWt(1.0);
    }
  } 
}

