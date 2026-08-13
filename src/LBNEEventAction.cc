#include <string>
#include <stdlib.h>

#include "LBNERunManager.hh"
#include "LBNEEventAction.hh"
#include "LBNERunAction.hh"
#include "LBNEAnalysis.hh"
#include "LBNEQuickPiToNu.hh"
#include "LBNFLogger.hh"

#include "G4ios.hh"

//------------------------------------------------------------------------------------- 
LBNEEventAction::LBNEEventAction()
{
  LOG_DEBUG<< "Constructor called";
}

//-------------------------------------------------------------------------------------
LBNEEventAction::~LBNEEventAction()
{
  LOG_DEBUG<< "Destructor called";
}

//-------------------------------------------------------------------------------------
void LBNEEventAction::BeginOfEventAction(const G4Event* evt)
{
  auto* pRunManager=(LBNERunManager*)LBNERunManager::GetRunManager();
   if(pRunManager->GetVerboseLevel() > 1) 
   { 
      G4cout << "LBNEEventAction::BeginOfEventAction called...Beginning Event #" << evt->GetEventID() << G4endl;
   }
   const LBNERunAction *runUserAction =  reinterpret_cast<const LBNERunAction *>(G4RunManager::GetRunManager()->GetUserRunAction());
   if (runUserAction->GetDoComputeEDepInGraphite()) {
       LBNESteppingAction *stepAction = (LBNESteppingAction *) G4RunManager::GetRunManager()->GetUserSteppingAction();
       stepAction->ResetEnergyDepInGraphite();
   }
   if (runUserAction->GetDoComputeEDepInArgonGas()) {
       LBNESteppingAction *stepAction = (LBNESteppingAction *) G4RunManager::GetRunManager()->GetUserSteppingAction();
       stepAction->ResetEnergyDepInArgonGas();
   }
}

//-------------------------------------------------------------------------------------
void LBNEEventAction::EndOfEventAction(const G4Event* evt)
{
  auto* pRunManager=(LBNERunManager*)LBNERunManager::GetRunManager();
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
