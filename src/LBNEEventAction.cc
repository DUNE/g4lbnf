#include "LBNEEventAction.hh"
#include "LBNERunManager.hh"
#include "LBNEAnalysis.hh"
#include "LBNFLogger.hh"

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
  if(pRunManager->GetVerboseLevel() > 1) { 
    LOG_DEBUG << "Beginning Event #" << evt->GetEventID();
  }
}

//-------------------------------------------------------------------------------------
void LBNEEventAction::EndOfEventAction(const G4Event* evt)
{
  auto* pRunManager=(LBNERunManager*)LBNERunManager::GetRunManager();
  if(pRunManager->GetVerboseLevel() > 1) { 
    LOG_DEBUG << "Ending Event # " << evt-> GetEventID();
  }

  //--for tracking planes
  if (pRunManager->GetCreateAlcoveTrackingOutput()) {
    LBNEAnalysis* analysis = LBNEAnalysis::getInstance();
    analysis->FillEvent();
  }
}
