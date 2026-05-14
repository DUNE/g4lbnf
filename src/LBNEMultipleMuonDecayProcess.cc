//
// Multiple muon decays following Approach 2 of Yiding Yu's thesis as implemented in the NuMI GEANT4 simulation
// 
#include "LBNEMultipleMuonDecayProcess.hh"
#include "LBNETrackInformation.hh"
#include "G4ios.hh"
#include "G4PhysicalConstants.hh"
#include "LBNEDetectorConstruction.hh"
#include "LBNERunManager.hh"
#include "LBNETrajectory.hh"
#include "LBNEAnalysis.hh"
#include "G4TrajectoryContainer.hh"
#include <random>
#include <cmath>
#include "G4RandomTools.hh"
#include "G4TransportationManager.hh"

LBNEMultipleMuonDecayParticleChange::LBNEMultipleMuonDecayParticleChange() {
 ;
}
LBNEMultipleMuonDecayParticleChange::~LBNEMultipleMuonDecayParticleChange() {
;
}
LBNEMultipleMuonDecayProcess::LBNEMultipleMuonDecayProcess(const G4String &aName, G4ProcessType   aType):
G4VDiscreteProcess(aName, aType)
 {
  enablePostStepDoIt = true;
  pRunManager = G4RunManager::GetRunManager(); //Need this to get the parent trajectory
  nParticles=0; //Number of extra muons to generate
  fParticleChange = 0;
//   std::cerr << "  LBNEMultipleMuonDecayProcess::LBNEMultipleMuonDecayProcess, got here! And quit " << std::endl; exit(2);
}
LBNEMultipleMuonDecayProcess::~LBNEMultipleMuonDecayProcess() {; }
//
// Define extra muon creation in PostStepDoIt
//

LBNETrajectory* LBNEMultipleMuonDecayProcess::GetParentTrajectory(int parentID) {
   //Gets trajectory of a parent particle. This is a copy of a function in the LBNEAnalysis class
   LBNETrajectory* traj = nullptr;
   G4TrajectoryContainer* container = 
   pRunManager->GetCurrentEvent()->GetTrajectoryContainer();
  if(container!=0) { //Taken from LBNEAnalysis.cc
  TrajectoryVector* vect = container->GetVector();
  for (G4VTrajectory* tr : *vect) {
    LBNETrajectory* tr1 = static_cast<LBNETrajectory*>(tr);
    if(tr1->GetTrackID() == parentID) { traj=tr1; break; } 
  }
  }
  return traj;
}

void LBNEMultipleMuonDecayProcess::SetNParticles(int nPart) { nParticles=nPart; }

int LBNEMultipleMuonDecayProcess::GetNParticles() { return nParticles; }

LBNEMultipleMuonDecayParticleChange* LBNEMultipleMuonDecayProcess::PostStepDoIt (const G4Track &aTrack, const G4Step &stepData) {

   delete fParticleChange; // start by deleting the previous instance of the particle change.. 
   fParticleChange = 0;
   const G4DynamicParticle *pDef = aTrack.GetDynamicParticle(); //Gets dynamic particle attribute of muon
   const int pId = pDef->GetDefinition()->GetPDGEncoding();
   G4int parentID = aTrack.GetParentID();
   if (std::abs(pId) !=13) return 0; // Should not occur
   LBNETrackInformation *oldTrInfo = static_cast<LBNETrackInformation*>(aTrack.GetUserInformation());

   LBNETrajectory* traj = GetParentTrajectory(parentID); //Gets trajectory of parent particle
   G4int point_no = traj->GetPointEntries();
   G4ThreeVector parentP = traj->GetMomentum(point_no-1); //Final momentum of parent particle
   G4ThreeVector parentVelocity = parentP/std::sqrt(parentP.mag()*parentP.mag()+traj->GetMass()*traj->GetMass()); //Beta of parent particle at vertex

   G4LorentzVector decayMuonP(pDef->GetTotalEnergy(),pDef->GetMomentum()); //4-momentum of decay muon
   //G4LorentzVector decayMuonPi(parentP,std::sqrt(parentP.mag()*parentP.mag()+traj->GetMass()*traj->GetMass())); //4-momentum of parent particle
   //decayMuonPi.boost(-1*parentVelocity); //Used for debugging, making sure that the boost is into the correct frame
   decayMuonP.boost(-1*parentVelocity); //Boosting muon momentum to parent rest frame

   fParticleChange = new LBNEMultipleMuonDecayParticleChange();
   G4ThreeVector aNewPos(stepData.GetPostStepPoint()->GetPosition()); //New particle position is at PostStepPoint for all extra muons

    // Get the navigator for tracking
    //G4Navigator* navigator = G4TransportationManager::GetTransportationManager()->GetNavigatorForTracking();

   for (int i=0;i<nParticles;i++) {
    double azimuthRand = G4UniformRand()*2*CLHEP::pi; //Random number for azimuthal angle
    double cosPolarRand = G4UniformRand()*2-1; //Random number for cos(polar angle)
    double sinPolarRand = std::sqrt(1-cosPolarRand*cosPolarRand); //Random number for sin(polar angle)
    G4ThreeVector decayMuonDir(sinPolarRand*std::cos(azimuthRand),sinPolarRand*std::sin(azimuthRand),cosPolarRand); //Direction of new extra muon in parent rest frame
    decayMuonDir.setMag(decayMuonP.vect().mag());
    G4LorentzVector extraMuonP(decayMuonDir,decayMuonP.e()); //4-momentum of new muon in parent rest frame

   LBNETrackInformation* newTrInfo = new LBNETrackInformation(); //Defining new track information, unfortunately this does not save
   newTrInfo->SetDecayCode(-9999);
   newTrInfo->SetTgen(oldTrInfo->GetTgen());
   newTrInfo->SetNImpWt(oldTrInfo->GetNImpWt());
   newTrInfo->SetParentMomentumAtThisProduction(oldTrInfo->GetParentMomentumAtThisProduction()); //As they are 'produced' from the same decay, we use the same parent momentum as the pion
   newTrInfo->SetExtraMuProcessFlag(1); //Flagging as having 'gone through' this process so that we don't repeat it
   //G4LorentzVector extraMuonP = decayMuonP; //Defining 4-momentum of new muons in parent particle rest frame

   extraMuonP.boost(parentVelocity); //Boosting new particle 4-momentum to lab frame
   G4ThreeVector aNewP = extraMuonP.vect(); //Getting momentum of new particle in lab frame

   double time = stepData.GetPostStepPoint()->GetLocalTime()-stepData.GetPreStepPoint()->GetLocalTime();

   G4ThreeVector dist_new = aNewP/(std::sqrt(aNewP.mag()*aNewP.mag()+pDef->GetMass()*pDef->GetMass()))*CLHEP::c_light*time+(stepData.GetPreStepPoint()->GetPosition()); //Was to be used for determining position of new particle, but not used now
   G4DynamicParticle *aNewPart = new G4DynamicParticle(pDef->GetDefinition(), aNewP); //Creating new muon
   G4Track *aNewTrack = new G4Track(aNewPart, aTrack.GetLocalTime(), aNewPos); //Creating new muon track
   aNewTrack->SetTouchableHandle(stepData.GetPostStepPoint()->GetTouchableHandle()); //Adding touchable volume to extra muons tracks, otherwise get errors with missing volumes when track is killed
   aNewTrack->SetParentID(aTrack.GetTrackID()); //Setting parent ID to ID of decay muon
   aNewTrack->SetTrackStatus(fAlive);

   aNewTrack->SetUserInformation(newTrInfo);   //Unfortunately GEANT4 stacking action does not save edits to new track information so this is meaningless
   oldTrInfo->SetExtraMuProcessFlag(1); //Changing track information of old track to indicate it is parent of an extra muon, avoids repeats
   fParticleChange->AddSecondary(aNewTrack); //Adding secondary particles to fParticleChange stack
   }

   return fParticleChange;

}
 
//
// Not actually called 
//
G4double LBNEMultipleMuonDecayProcess::PostStepGetPhysicalInteractionLength (const G4Track &aTrack, G4double previousStepSize, 
                                                   G4ForceCondition *condition)
{
  *condition = NotForced;
  return this->GetFreePath(aTrack, previousStepSize);
}

G4double LBNEMultipleMuonDecayProcess::GetMeanFreePath(const G4Track &aTrack, G4double previousStepSize, G4ForceCondition* aCond) {
//  std::cerr << "  LBNEMultipleMuonDecayProcess::GetMeanFreePath, at " << aTrack.GetPosition() << std::endl;
  *aCond = NotForced;
  return this->GetFreePath(aTrack, previousStepSize);
}

G4double LBNEMultipleMuonDecayProcess::GetFreePath(const G4Track &aTrack, G4double previousStepSize) {
  
   // In this context, we have a use for this 2nd parameter in the argument call. 
   // However, one can not change the interface, G4VDiscreteProcess OO design.. We use to flag a crazy 
   // value to avoid a compiler warning. (and burn some CPU cyvle, but it's good for the Grid economy. 
   // Paul Lebrun, Feb. 2015 
   if (previousStepSize < -999999) std::cerr << " LBNEMultipleMuonDecayProcess::GetFreePath, crazy prev step size.. " << std::endl;
   std::string fHaDeSCProcess = aTrack.GetCreatorProcess()->GetProcessName(); //Get creator process of track
   LBNETrackInformation *trInfo = static_cast<LBNETrackInformation*>(aTrack.GetUserInformation());
   int isDecayed = trInfo->GetExtraMuProcessFlag();

   //if (!(fHaDeSCProcess=="Decay") && !(fHaDeSCProcess=="pMultipleMuonCreation")) std::cout << "Decay code " << fHaDeSCProcess << std::endl;
   //Check if particle is a decay muon and is at its vertex

   if (fHaDeSCProcess == "Decay" && isDecayed==0) return 1.0e-20*CLHEP::mm;

else { return 1.0e103; }

}

G4bool LBNEMultipleMuonDecayProcess::IsApplicable(const G4ParticleDefinition &pDef) {
  int pid = pDef.GetPDGEncoding();
  if (std::abs(pid)==13) return true;
  return false;
}

void LBNEMultipleMuonDecayProcess::StartTracking(G4Track *aTrack) {

   const G4ThreeVector posT = aTrack->GetPosition();
   	     
//   exit(2);
}
