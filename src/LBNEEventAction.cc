#include <string>
#include <stdlib.h>

#include "LBNEEventAction.hh"
#include "LBNERunManager.hh"
#include "LBNEAnalysis.hh"
#include "LBNETrajectory.hh"
#include "LBNEQuickPiToNu.hh"

#include "G4RunManager.hh"
#include "G4Run.hh"
#include "G4Event.hh"
#include "G4Track.hh"
#include "G4EventManager.hh"
#include "G4TrajectoryContainer.hh"
#include "G4Trajectory.hh"
#include "G4ios.hh"


//------------------------------------------------------------------------------------- 
LBNEEventAction::LBNEEventAction()
{
   pRunManager=(LBNERunManager*)LBNERunManager::GetRunManager();

   if(pRunManager->GetVerboseLevel() > 0)
   {
      std::cout << "LBNEEventAction Constructor Called." << std::endl;
   }
   
}

//-------------------------------------------------------------------------------------
LBNEEventAction::~LBNEEventAction()
{

   if(pRunManager->GetVerboseLevel() > 0)
   {
      std::cout << "LBNEEventAction Destructor Called." << std::endl;
   }
}

//-------------------------------------------------------------------------------------
void LBNEEventAction::BeginOfEventAction(const G4Event* evt)
{
   if(pRunManager->GetVerboseLevel() > 1) 
   { 
      G4cout << "LBNEEventAction::BeginOfEventAction called...Beginning Event #" << evt->GetEventID() << G4endl;
   }
   const LBNERunAction *runUserAction =  reinterpret_cast<const LBNERunAction *>(G4RunManager::GetRunManager()->GetUserRunAction());
   if (runUserAction->GetDoComputeEDepInGraphite()) {
       LBNESteppingAction *stepAction = (LBNESteppingAction *) G4RunManager::GetRunManager()->GetUserSteppingAction();
       stepAction->ResetEnergyDepInGraphite();
//       std::cerr << " Ready to tally energy deposition in the graphite ... " << std::endl;
   }
   if (runUserAction->GetDoComputeEDepInArgonGas()) {
       LBNESteppingAction *stepAction = (LBNESteppingAction *) G4RunManager::GetRunManager()->GetUserSteppingAction();
       stepAction->ResetEnergyDepInArgonGas();
//       std::cerr << " Ready to tally energy deposition in the graphite ... " << std::endl;
   }


  if (pRunManager->GetCreateAlcoveTrackingOutput()){
    //--for tracking planes
    LBNEAnalysis* analysis = LBNEAnalysis::getInstance();
    analysis->ResetEvent();
  }

}


//-------------------------------------------------------------------------------------
void LBNEEventAction::EndOfEventAction(const G4Event* evt)
{
  if(pRunManager->GetVerboseLevel() > 1) 
    { 
      G4cout << "LBNEEventAction::EndOfEventAction called...Ending Event # " << evt-> GetEventID() << G4endl;
    }
   if( LBNEQuickPiToNuVect::Instance()->doIt()) LBNEQuickPiToNuVect::Instance()->evtOut();

   const LBNERunAction *runUserAction =  reinterpret_cast<const LBNERunAction *>(G4RunManager::GetRunManager()->GetUserRunAction());
   if (runUserAction->GetDoComputeEDepInGraphite()) {
     const LBNESteppingAction *stepAction = 
        reinterpret_cast<const LBNESteppingAction *> 
	        (G4RunManager::GetRunManager()->GetUserSteppingAction());
     runUserAction->storeEDepInGraphite(stepAction->GetEnergyDepInGraphite());
   }
   if (runUserAction->GetDoComputeEDepInArgonGas()) {
     const LBNESteppingAction *stepAction = 
        reinterpret_cast<const LBNESteppingAction *> 
	        (G4RunManager::GetRunManager()->GetUserSteppingAction());
     const double eDepH1 = stepAction->GetEnergyDepInArgonGasH1();
     const double eDepH2 = stepAction->GetEnergyDepInArgonGasH2();
     runUserAction->storeEDepInArgonGas(eDepH1, eDepH2);
   }

   //--for tracking planes
   if (pRunManager->GetCreateAlcoveTrackingOutput()){
    LBNEAnalysis* analysis = LBNEAnalysis::getInstance();
    analysis->FillEvent();
   }

}

