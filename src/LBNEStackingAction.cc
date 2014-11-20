//----------------------------------------------------------------------
// LBNEStackingAction.cc
// $Id: LBNEStackingAction.cc,v 1.2.2.2 2013/09/05 12:32:50 lebrun Exp $
//----------------------------------------------------------------------

#include "LBNEStackingAction.hh"
#include "G4SDManager.hh"
#include "G4RunManager.hh"
#include "G4Event.hh"
#include "G4HCofThisEvent.hh"
#include "G4Track.hh"
#include "G4TrackStatus.hh"
#include "G4ParticleDefinition.hh"
#include "G4ParticleTypes.hh"
#include "G4ios.hh"
#include "LBNEImpWeight.hh"
#include "LBNETrackInformation.hh"
#include "LBNETrajectory.hh"
#include "LBNEAnalysis.hh"
#include "LBNERunManager.hh"
#include "LBNEQuickPiToNu.hh"

//----------------------------------------------------------------------------------
LBNEStackingAction::LBNEStackingAction()
{ 
  pRunManager=(LBNERunManager*)LBNERunManager::GetRunManager();

  std::cout << "LBNEStackingAction Constructor Called." << std::endl;
}

//----------------------------------------------------------------------------------
LBNEStackingAction::~LBNEStackingAction()
{
   int verboseLevel = G4EventManager::GetEventManager()->GetTrackingManager()->GetVerboseLevel();
   if(verboseLevel > 0)
   {
      std::cout << "LBNEStackingAction Destructor Called." << std::endl;
   }
}

//----------------------------------------------------------------------------------
G4ClassificationOfNewTrack LBNEStackingAction::ClassifyNewTrack(const G4Track * aTrack)
{
   
   const LBNETrackInformation *oldTrInfo = reinterpret_cast<const LBNETrackInformation*>(aTrack->GetUserInformation());
//   std::cerr << " G4ClassificationOfNewTrack LBNEStackingAction::ClassifyNewTrack, ptr track " 
//             << (void*) aTrack << " info " <<  (void*) oldTrInfo << std::endl;
//   if (oldTrInfo != 0) std::cerr << " ... PFFlag " << oldTrInfo->GetPFFlag() << std::endl;

  G4ClassificationOfNewTrack classification = fUrgent;
  G4ParticleDefinition * particleType = aTrack->GetDefinition();

   int verboseLevel = G4EventManager::GetEventManager()->GetTrackingManager()->GetVerboseLevel();
  if(verboseLevel > 2)
  {
     G4int evtno = pRunManager->GetCurrentEvent()->GetEventID();
     std::cout << "Event " << evtno << ": LBNEStackingAction::ClassifyNewTrack for Particle " 
	       << "\"" << particleType->GetParticleName() << "\"" << " Called." << std::endl;
  }
   if (LBNEQuickPiToNuVect::Instance()->doIt() && (std::abs(particleType->GetPDGEncoding()) == 211)) {
      int sign = (particleType->GetPDGEncoding() > 0) ? 1 : -1;
      LBNEQuickPiToNuVect::Instance()->addPion(aTrack->GetTrackID(), sign, aTrack->GetTotalEnergy(), aTrack->GetMomentum());
   }
   const LBNERunAction *runUserAction =  reinterpret_cast<const LBNERunAction *>(G4RunManager::GetRunManager()->GetUserRunAction());
   // 
   // If we are in the target, and tally the energy deposition, skip the re-classification done below..  
   // 
   if (runUserAction->GetDoComputeEDepInGraphite() && (aTrack->GetVolume() != 0)) {
     const std::string vName = aTrack->GetVolume()->GetName();
     if(vName.find("Target") != std::string::npos) return classification;
   }
   // 
   // Now do the reclassification, for CPU speed optimization.. 
   //
   LBNEStackingAction::KillEMParticles(classification, aTrack);
     //LBNEStackingAction::KillltZeroPzParticles(classification, aTrack);
   LBNEStackingAction::KillThresholdParticles(classification, aTrack);
//   LBNEStackingAction::KillOutOfWorldParticles(classification, aTrack); Obsolete in G4 
   LBNEStackingAction::KillUnimportantParticles(classification, aTrack);
   
  return classification;
}
//----------------------------------------------------------------------------------
void LBNEStackingAction::NewStage() 
{
   int verboseLevel = G4EventManager::GetEventManager()->GetTrackingManager()->GetVerboseLevel();
   if(verboseLevel > 1)
   {
      G4int evtno = pRunManager->GetCurrentEvent()->GetEventID();
      std::cout << "Event " << evtno << ": LBNEStackingAction::NewStage Called." << std::endl;
   }


  // stackManager->ReClassify();
  //  return;
}
//----------------------------------------------------------------------------------  
void LBNEStackingAction::PrepareNewEvent()
{
   int verboseLevel = G4EventManager::GetEventManager()->GetTrackingManager()->GetVerboseLevel();
   if(verboseLevel > 1)
   {
      G4int evtno = pRunManager->GetCurrentEvent()->GetEventID();
      std::cout << "Event " << evtno << ": LBNEStackingAction::PrepareNewEvent Called." << std::endl;
   } 

}

//----------------------------------------------------------------------------------
//----------------------------------------------------------------------------------
//----------------------------------------------------------------------------------
//----------------------------------------------------------------------------------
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
void LBNEStackingAction::KillltZeroPzParticles(G4ClassificationOfNewTrack& classification, 
					     const G4Track * aTrack)
{
   const LBNERunAction *runUserAction =  reinterpret_cast<const LBNERunAction *>(G4RunManager::GetRunManager()->GetUserRunAction());
   if (runUserAction->GetDoComputeEDepInGraphite() && (aTrack->GetMaterial() != 0)) {
     const std::string tgt("Target");
     const std::string tg = aTrack->GetMaterial()->GetName();
     if (tg == tgt) return; // Don't loose any track, computing E-Loss...  
   }
  //Discard particles with pz<0
   G4ThreeVector momentum=aTrack->GetMomentumDirection();
   if (momentum[2]<0 && (classification != fKill)) {classification = fKill;}
   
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
       (particleType!=G4AntiNeutrinoTau::AntiNeutrinoTauDefinition()))
   {
      G4double energy = aTrack->GetKineticEnergy();
//
// We hard code this cut, as the LBNEDataInput obsolete.. Could become a data card 
//      
      if ((energy < 0.05*GeV ) && (classification != fKill))
          {classification = fKill;} 
   }
   
   
}


//----------------------------------------------------------------------------------
/*
void LBNEStackingAction::KillOutOfWorldParticles(G4ClassificationOfNewTrack& classification, 
						 const G4Track * aTrack)
{

   //check if track is inside world (some neutral particles make huge jumps from horns (field part) and
   // end up decaying in ~infinity which occasionaly causes g4numi to crash
   
   int verboseLevel = G4TrackingManager::GetVerboseLevel()();
   
  G4ThreeVector position=aTrack->GetPosition();
   if ((classification != fKill) &&
       ((sqrt(position[0]*position[0]+position[1]*position[1])>LBNEData->GetRockRadius())||
	position[2]>LBNEData->GetRockHalfLen()))
   {
      if (verboseLevel > 2)
      {
	 G4cout <<"LBNEStackingAction: Killing Out of World Particle" <<G4endl;
	 G4cout << "   Particle type: "<<aTrack->GetDefinition()->GetParticleName()
		<< " ; Parent ID: "<<aTrack->GetParentID()
		<< " ;  Kinetic Energy = "<<aTrack->GetKineticEnergy()/GeV<<" GeV"<<G4endl;
	 G4cout << "   Position (m) = "<<position/m<<G4endl;
      }
      classification =fKill;
   }
   
}
*/
//----------------------------------------------------------------------------------
void LBNEStackingAction::KillUnimportantParticles(G4ClassificationOfNewTrack& classification, 
						  const G4Track * aTrack)
{

  //If importance weighting is on:
  if ((classification != fKill))
  {
    LBNETrackInformation* trackInfo=(LBNETrackInformation*)(aTrack->GetUserInformation());  
    if (trackInfo!=0) 
    {
       G4double Nimpweight=LBNEImpWeight::CalculateImpWeight(aTrack);
       if(Nimpweight==0.) { classification = fKill; } 
       else               { trackInfo->SetNImpWt(Nimpweight); }
    }
  }

}

