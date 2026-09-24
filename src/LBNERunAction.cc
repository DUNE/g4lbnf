#include "G4Run.hh"

#include "LBNERunAction.hh"
#include "LBNERunActionMessenger.hh"
#include "LBNEAnalysis.hh"
#include "LBNERunManager.hh"
#include "LBNFLogger.hh"

//------------------------------------------------------------------------------
LBNERunAction::LBNERunAction():
  fVerboseLevel(1)
{
  LOG_DEBUG << "Constructor called";
  runMessenger = new LBNERunActionMessenger(this);
}

//------------------------------------------------------------------------------
LBNERunAction::~LBNERunAction()
{ 
  LOG_DEBUG << "Destructor called";
  delete runMessenger;
}

//------------------------------------------------------------------------------
void LBNERunAction::BeginOfRunAction(const G4Run* aRun)
{
  G4cout<<G4endl; //flushes buffer otherwise bunch of stuff printed end of log file
  //
  //Random number generator
  //
  G4String randomFile="rndm/beginOfRun_";
  char runN[4];
  snprintf(runN, 4, "%03d",aRun->GetRunID());
  randomFile.append(runN);
  randomFile.append(".rndm");
  CLHEP::HepRandom::saveEngineStatus(randomFile);
  LOG_INFO << "Intializing Random Number generator named  " 
	   << CLHEP::HepRandom::getTheEngine()->name();
  LOG_INFO << "Seed = " << CLHEP::HepRandom::getTheSeed();
  LOG_INFO << "Random engine status saved in "<< randomFile;
  
  LBNEAnalysis* analysis=LBNEAnalysis::getInstance();    
  if(!(analysis->OpenRootOutput())) {
    G4Exception("LBNERunAction::BeginOfRunAction", " ", RunMustBeAborted,
		"Fatal error opening output root file.");
  }
}

//------------------------------------------------------------------------------
void LBNERunAction::EndOfRunAction(const G4Run* aRun)
{
  LBNERunManager* theRunManager = dynamic_cast<LBNERunManager*>(G4RunManager::GetRunManager());
  const LBNESteppingAction *pStep = dynamic_cast<const LBNESteppingAction*>(theRunManager->GetUserSteppingAction());
  LOG_INFO << "Terminating Run " << aRun->GetRunID();
  LOG_INFO << "Number of tracks killed because stuck " <<  pStep->GetNumTracksKilledAsStuck();   
  //
  //Random number generator
  //
  G4String randomFile="rndm/endOfRun_";
  char runN[4];
  snprintf(runN, 4, "%03d",aRun->GetRunID());
  randomFile.append(runN);
  randomFile.append(".rndm");
  CLHEP::HepRandom::saveEngineStatus(randomFile);
  LOG_INFO << "Closing Random Number generator. ";
  LOG_INFO << "   Seed = " << CLHEP::HepRandom::getTheSeed();
  LOG_INFO << "   Random engine status saved in "<< randomFile;
   
  LBNEAnalysis* analysis = LBNEAnalysis::getInstance();
  analysis->CloseRootOutput();
}
