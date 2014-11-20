//
// For perfect focusing.  The OO way.  (Will probably end-up 
// increase tracking time for everybody..Hoefully not too much ..) 
// 
#include "LBNEPerfectFocusProcess.hh"
#include "LBNETrackInformation.hh"
#include "G4ios.hh"
#include "LBNEDetectorConstruction.hh"
#include "LBNERunManager.hh"

LBNEPerfectFocusParticleChange::LBNEPerfectFocusParticleChange() {
 ;
}
LBNEPerfectFocusParticleChange::~LBNEPerfectFocusParticleChange() {
;
}
LBNEPerfectFocusProcess::LBNEPerfectFocusProcess(const G4String &aName, G4ProcessType   aType):
G4VDiscreteProcess(aName, aType)
 {
  enablePostStepDoIt = true;
  const G4RunManager *pRunManager = G4RunManager::GetRunManager();
  const LBNEDetectorConstruction *LBNEDetCr = reinterpret_cast<const LBNEDetectorConstruction*>(pRunManager->GetUserDetectorConstruction());
  fZCoordForPerfectFocusing = LBNEDetCr->GetZCoordForPerfectFocusing();
//   std::cerr << "  LBNEPerfectFocusProcess::LBNEPerfectFocusProcess, got here!  fZCoordForPerfectFocusing = " 
//             << fZCoordForPerfectFocusing << " And quit " << std::endl; exit(2);
}
LBNEPerfectFocusProcess::~LBNEPerfectFocusProcess() {; }
//
// Define the change of direction as Post step, if not already done for this track. 
// The new particle will be considered as a secondary, preserving the particle ancestry for the dk2nu Ntuple. 
//

LBNEPerfectFocusParticleChange* LBNEPerfectFocusProcess::PostStepDoIt (const G4Track &aTrack, const G4Step &stepData) {

   const G4DynamicParticle *pDef = aTrack.GetDynamicParticle();
   const int pId = pDef->GetDefinition()->GetPDGEncoding();
   if ((std::abs(pId) != 211) && (std::abs(pId) !=321)) return 0; // Should not occur
   const double totalP = pDef->GetTotalMomentum(); 
   const LBNETrackInformation *oldTrInfo = reinterpret_cast<const LBNETrackInformation*>(aTrack.GetUserInformation());
   if (oldTrInfo->GetPFFlag() == 1) return 0;
   
   // Now stack it's replacement. Define it as a secondary. 
   //
   LBNETrackInformation *newTrInfo = new LBNETrackInformation();
   newTrInfo->SetDecayCode(oldTrInfo->GetDecayCode());
   newTrInfo->SetTgen(oldTrInfo->GetTgen());
   newTrInfo->SetNImpWt(oldTrInfo->GetNImpWt());
   G4ThreeVector aNewPos(stepData.GetPostStepPoint()->GetPosition());
   newTrInfo->SetPFFlag(1);
   newTrInfo->SetDecayCode(oldTrInfo->GetDecayCode());
   newTrInfo->SetTgen(oldTrInfo->GetTgen());
   newTrInfo->SetNImpWt(oldTrInfo->GetNImpWt());
   //
   G4ThreeVector aNewP(0., 0., totalP);
   G4DynamicParticle *aNewPart =  new G4DynamicParticle(pDef->GetDefinition(), aNewP);
   G4Track *aNewTrack = new G4Track(aNewPart, aTrack.GetLocalTime(), aNewPos);
   aNewTrack->SetUserInformation(newTrInfo); // It will get lost, G4 tracking Kernel does not bother to copy the User information. 
   // 
   LBNEPerfectFocusParticleChange *aPChange = new LBNEPerfectFocusParticleChange();
   aPChange->AddSecondary(aNewTrack);
   aPChange->ProposeTrackStatus( fStopAndKill );   
   // Check the flag.. 
   // 
   const LBNETrackInformation *newTrInfoCheck = reinterpret_cast<const LBNETrackInformation*>(aNewTrack->GetUserInformation());
//   std::cerr << " LBNEPerfectFocusProcess::PostStepDoIt .. Total P " << totalP 
//             << " Position " << aNewPos << " old Trid  " << aTrack.GetTrackID() 
//	     << " New Id " << aNewTrack->GetTrackID() 
//	     << " zAttrigger " << zAtTrigger << std::endl;
//   std::cerr << " Pointer for Tr User Info " <<  newTrInfoCheck << " New track PFFlag " << newTrInfoCheck->GetPFFlag() << std::endl;
   return aPChange;

}
 
//
// Not actually called 
//
G4double LBNEPerfectFocusProcess::PostStepGetPhysicalInteractionLength (const G4Track &aTrack, G4double previousStepSize, 
                                                   G4ForceCondition *condition)
{
  *condition = NotForced;
   const LBNETrackInformation *oldTrInfo = reinterpret_cast<const LBNETrackInformation*>(aTrack.GetUserInformation());
//   std::cerr << "  LBNEPerfectFocusProcess::PostStepGetPhysicalInteractionLength, got here! flag = " << oldTrInfo->GetPFFlag() << std::endl;
//   exit(2);
   if (oldTrInfo->GetPFFlag() == 1) return 1.0e103; // we are done,  the change of direction already occured. Does not work.. 
                                                    // But we don't need this.. 
   if(aTrack.GetPosition()[2] > fZCoordForPerfectFocusing && (zStart < fZCoordForPerfectFocusing)) {
      // If the track has been created downstream of fZCoordForPerfectFocusing, via an other process, mean free path inf. 
      zAtTrigger = aTrack.GetPosition()[2];
      return 0.00001; 
   } else {
     return 1.0e103;
   }
}

G4double LBNEPerfectFocusProcess::GetMeanFreePath(const G4Track &aTrack, G4double previousStepSize, G4ForceCondition* aCond) {
  *aCond = NotForced;
   const LBNETrackInformation *oldTrInfo = reinterpret_cast<const LBNETrackInformation*>(aTrack.GetUserInformation());
//   std::cerr << "  LBNEPerfectFocusProcess::GetMeanFreePath, got here! flag = " << oldTrInfo->GetPFFlag() << std::endl;
   if (oldTrInfo->GetPFFlag() == 1) return 1.0e103; // we are done,  the change of direction already occured. 
   if(aTrack.GetPosition()[2] > fZCoordForPerfectFocusing && (zStart < fZCoordForPerfectFocusing)) {
      // If the track has been created downstream of fZCoordForPerfectFocusing, via an other process, mean free path inf. 
      zAtTrigger = aTrack.GetPosition()[2];
      return 0.00001; 
   } else {
     return 1.0e103;
   }
}

G4bool LBNEPerfectFocusProcess::IsApplicable(const G4ParticleDefinition  &pDef) {
  int pid = pDef.GetPDGEncoding();
  if (std::abs(pid) == 211) return true;
  if (std::abs(pid) == 321) return true;
  return false;
}

void LBNEPerfectFocusProcess::StartTracking(G4Track *aTrack) {
   const LBNETrackInformation *oldTrInfo = reinterpret_cast<const LBNETrackInformation*>(aTrack->GetUserInformation());
//   std::cerr << "  LBNEPerfectFocusProcess::StartTracking, id " << aTrack->GetTrackID() 
//             << " at Z = " << aTrack->GetPosition() << " flag = " << oldTrInfo->GetPFFlag() << " Ptr " << oldTrInfo << std::endl;
   zAtTrigger = -1.0e103;
   zStart = aTrack->GetPosition()[2]; 	     
//   exit(2);
}
