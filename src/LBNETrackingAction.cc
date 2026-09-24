#include "G4ParticleTypes.hh"

#include "LBNETrackInformation.hh"
#include "LBNETrackingAction.hh"
#include "LBNERunManager.hh"
#include "LBNEAnalysis.hh"
#include "LBNETrajectory.hh"
#include "LBNEPrimaryGeneratorAction.hh"
#include "LBNESteppingAction.hh"
#include "LBNFLogger.hh"

//--------------------------------------------------------------------------------------
LBNETrackingAction::LBNETrackingAction()
{
  LOG_DEBUG<< "Constructor called";
  pRunManager=(LBNERunManager*)LBNERunManager::GetRunManager();
  NPGA=(LBNEPrimaryGeneratorAction*)pRunManager->GetUserPrimaryGeneratorAction();
  doImportanceWeightSelection = true; // Per G4Numi tradition.. 
}

//--------------------------------------------------------------------------------------
LBNETrackingAction::~LBNETrackingAction()
{
  LOG_DEBUG<< "Destructor called";
}    

//--------------------------------------------------------------------------------------
void LBNETrackingAction::PreUserTrackingAction(const G4Track* aTrack)
{
  if(fpTrackingManager->GetVerboseLevel() > 1) {
    G4int evtno = pRunManager->GetCurrentEvent()->GetEventID();
    LOG_DEBUG << "Event " << evtno << ": LBNETrackingAction::PreUserTrackingAction() Called.";
    if(fpTrackingManager->GetVerboseLevel() > 2) {
      LBNETrackInformation* trackinfo=new LBNETrackInformation(); 
      trackinfo -> Print();
      delete trackinfo;
    }
  }
   
  const LBNESteppingAction *pStep = dynamic_cast<const LBNESteppingAction*>(pRunManager->GetUserSteppingAction());
  pStep->ResetNumSteps();
   
  LBNETrackingAction::SetPreLBNETrackInformation(aTrack);
   
  //Store tracks in trajectory container
  fpTrackingManager->SetStoreTrajectory(true);
  fpTrackingManager->SetTrajectory(new LBNETrajectory(aTrack));

  LBNETrackingAction::AnalyzeIfNeutrino(aTrack);
  
}
//--------------------------------------------------------------------------------------
void LBNETrackingAction::PostUserTrackingAction(const G4Track* aTrack)
{
  LBNETrackingAction::SetPostLBNETrackInformation(aTrack);
  LBNEAnalysis* analysis = LBNEAnalysis::getInstance();
  for (const auto& [tv, vols] : pRunManager->GetVolsTracking() )
    analysis->FillTrack(tv);
}

//--------------------------------------------------------------------------------------
void LBNETrackingAction::SetPreLBNETrackInformation(const G4Track* aTrack)
{
  if(fpTrackingManager->GetVerboseLevel() > 3) {
    G4int evtno = pRunManager->GetCurrentEvent()->GetEventID();
    LOG_DEBUG << "Event " << evtno;
  }

  //set tgen (and weight for fluka nad mars input) 
  if (aTrack->GetTrackID()==1) {   
    LBNETrackInformation* info = new LBNETrackInformation();
    info->SetTgen(NPGA->GetTgen());
    info->SetNImpWt(NPGA->GetWeight());
     
    aTrack->SetUserInformation(info);
  }
}

//--------------------------------------------------------------------------------------
void LBNETrackingAction::SetPostLBNETrackInformation(const G4Track* aTrack)
{
  if(fpTrackingManager->GetVerboseLevel() > 3) {
    G4int evtno = pRunManager->GetCurrentEvent()->GetEventID();
    LOG_DEBUG << "Event " << evtno;
  }

  LBNETrackInformation* info = (LBNETrackInformation*)(aTrack->GetUserInformation());
  if (info!=0) {
    G4int tgen               = info->GetTgen();
    G4double nimpwt          = info->GetNImpWt();
    G4TrackVector* SecVector = fpTrackingManager->GimmeSecondaries();
    for (size_t ii=0;ii<(*SecVector).size();ii++) {
      LBNETrackInformation* newinfo = new LBNETrackInformation();
      newinfo->SetTgen(tgen+1); // set generation of daughter particles
      if (doImportanceWeightSelection) newinfo->SetNImpWt(nimpwt); // set weight of the new track equal to parent weight
      else newinfo->SetNImpWt(1.0);
      newinfo->SetPFFlag(info->GetPFFlag()); // set weight of the new track equal to parent weight
      (*SecVector)[ii]->SetUserInformation(newinfo);
    }
  }
}

//--------------------------------------------------------------------------------------
void LBNETrackingAction::AnalyzeIfNeutrino(const G4Track* aTrack)
{
  if(fpTrackingManager->GetVerboseLevel() > 3) {
    G4int evtno = pRunManager->GetCurrentEvent()->GetEventID();
    LOG_DEBUG << "Event " << evtno;
  }

  //if a particle is a neutrino then analyse and store in ntuple
  G4ParticleDefinition * particleDefinition = aTrack->GetDefinition();
  if ((particleDefinition == G4NeutrinoE::NeutrinoEDefinition())||
      (particleDefinition == G4NeutrinoMu::NeutrinoMuDefinition()) ||
      (particleDefinition == G4NeutrinoTau::NeutrinoTauDefinition()) ||
      (particleDefinition == G4AntiNeutrinoE::AntiNeutrinoEDefinition()) ||
      (particleDefinition == G4AntiNeutrinoMu::AntiNeutrinoMuDefinition()) ||
      (particleDefinition == G4AntiNeutrinoTau::AntiNeutrinoTauDefinition())) {
      
    //Following part might be temporary....implemented to better understand..
    //..the particles through volume. A. Bashyal
    const G4Event* event = pRunManager->GetCurrentEvent();
    G4TrajectoryContainer* trajectories = event->GetTrajectoryContainer();
    // Make a temporary map to make it easier to go up the trajectory stack
    std::map<int,G4VTrajectory*> trajectoryMap;
    for (std::size_t i = 0; i < trajectories->size(); ++i) {
      G4VTrajectory* traj = (*trajectories)[i];
      trajectoryMap[traj->GetTrackID()] = traj;
    }

    std::vector<G4VTrajectory*> nuHistory;
    G4VTrajectory* neutrino = fpTrackingManager->GimmeTrajectory();
    nuHistory.push_back(neutrino);
    int parentId = aTrack->GetParentID();
    while (parentId  != 0) {
      G4VTrajectory* parentTraj = trajectoryMap[parentId];
      if (!parentTraj) {
	LOG_ERROR << "Invalid trajectory object";
	continue;
      }
      nuHistory.push_back(parentTraj);
      LBNETrajectory* lbneTrajectory = dynamic_cast<LBNETrajectory*>(parentTraj);
      if (!lbneTrajectory) continue;
      G4String startVol = lbneTrajectory->GetPreStepVolumeName(0);
      G4String stopVol = lbneTrajectory->GetPreStepVolumeName(lbneTrajectory->GetPointEntries()-1);
      parentId = parentTraj->GetParentID();
    }
    LBNEAnalysis* analysis = LBNEAnalysis::getInstance();
    analysis->FillDk2Nu(*aTrack,nuHistory);
  } 
}

