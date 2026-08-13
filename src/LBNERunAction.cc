#include <unistd.h>
#include <stdlib.h>
#include <ios>
#include <iostream>
#include <fstream>
#include <string>
#include "Randomize.hh"

#include "G4Run.hh"
#include "G4UImanager.hh"
#include "G4VVisManager.hh"
#include "G4ProcessTable.hh"
#include "G4ExceptionSeverity.hh"
#include "G4TransportationManager.hh"
#include "G4FieldManager.hh"
#include "G4LogicalVolumeStore.hh"

#include "LBNERunAction.hh"
#include "LBNERunActionMessenger.hh"
#include "LBNEAnalysis.hh"
#include "LBNETrajectory.hh"
#include "LBNERunManager.hh"
#include "LBNEPrimaryGeneratorAction.hh"
#include "LBNESteppingAction.hh"
#include "LBNEQuickPiToNu.hh"
#include "LBNFDeDxMap.hh"
#include "LBNFLogger.hh"

//------------------------------------------------------------------------------
LBNERunAction::LBNERunAction():
  fVerboseLevel(1),
  fDoComputeEDepInGraphite(false),
  fDoComputeEDepInArgonGas(false),
  fMeanEDepInGraphite(0.),
  fRMSEDepInGraphite(0.),
  fMeanEDepInArgonGasHorn1(0.),
  fRMSEDepInArgonGasHorn1(0.),
  fMeanEDepInArgonGasHorn2(0.),
  fRMSEDepInArgonGasHorn2(0.),
  fDoComputeEDepInHorns(false),
  fG4MARSDeDxMap(0)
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

  fMeanEDepInGraphite = 0.;
  fRMSEDepInGraphite = 0.;
  fMeanEDepInArgonGasHorn1 = 0.;
  fRMSEDepInArgonGasHorn1 = 0.;
  fMeanEDepInArgonGasHorn2 = 0.;
  fRMSEDepInArgonGasHorn2 = 0.;
  
  LBNEAnalysis* analysis=LBNEAnalysis::getInstance();    
  if(!(analysis->OpenRootOutput())) {
    G4Exception("LBNERunAction::BeginOfRunAction", " ", RunMustBeAborted,
		"Fatal error opening output root file.");
  }
   
  if (fDoComputeEDepInHorns) {
    std::string aNameHH("HornAConceptDesignJan2017");
    fG4MARSDeDxMap = new LBNFDeDxMap(aNameHH);
  }
}

//------------------------------------------------------------------------------
void LBNERunAction::EndOfRunAction(const G4Run* aRun)
{
  if(LBNEQuickPiToNuVect::Instance()->doIt()) LBNEQuickPiToNuVect::Instance()->close();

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
      
  if (fDoComputeEDepInGraphite) { 
    int numEvts = aRun->GetNumberOfEvent();
    fMeanEDepInGraphite /= numEvts;
    double aa = fRMSEDepInGraphite;
    fRMSEDepInGraphite = (std::sqrt(aa - fMeanEDepInGraphite*fMeanEDepInGraphite*numEvts)/(numEvts - 1));
    std::cout << "LBNERunAction::EndOfRunAction .. Average energy deposition in target [GeV]  " 
	      << fMeanEDepInGraphite/CLHEP::GeV << " +- " << fRMSEDepInGraphite/CLHEP::GeV << std::endl;
  }
  if (fDoComputeEDepInArgonGas) { 
    int numEvts = aRun->GetNumberOfEvent();
    fMeanEDepInArgonGasHorn1 /= numEvts;
    double aa = fRMSEDepInArgonGasHorn1;
    fRMSEDepInArgonGasHorn1 = (std::sqrt(aa - fMeanEDepInArgonGasHorn1*fMeanEDepInArgonGasHorn1*numEvts)/(numEvts - 1));
    std::cout << "LBNERunAction::EndOfRunAction .. Average energy deposition in Argon Gas Horn1 [MeV]  "
	      << fMeanEDepInArgonGasHorn1/CLHEP::MeV <<  " +- " << fRMSEDepInArgonGasHorn1/CLHEP::MeV << std::endl;
    fMeanEDepInArgonGasHorn2 /= numEvts;
    aa = fRMSEDepInArgonGasHorn2;
    fRMSEDepInArgonGasHorn2 = (std::sqrt(aa - fMeanEDepInArgonGasHorn2*fMeanEDepInArgonGasHorn2*numEvts)/(numEvts - 1));
    std::cout << "LBNERunAction::EndOfRunAction .. Average energy deposition in Argon Gas Horn2 [MeV]  " 
              << fMeanEDepInArgonGasHorn2/CLHEP::MeV << " +- " << fRMSEDepInArgonGasHorn2/CLHEP::MeV << std::endl;
  }

  if (fDoComputeEDepInHorns) {
    std::string aDir("./");
    const char* aDirGG = getenv("_CONDOR_SCRATCH_DIR");
    if (aDirGG != 0) aDir = std::string(aDirGG);
    fG4MARSDeDxMap->dumpASCII(aDir, aRun->GetNumberOfEvent());
    std::cerr << " Before deleting fG4MARSDeDxMap " << std::endl;
    //          delete(fG4MARSDeDxMap);
    //     std::cerr << " After deleting fG4MARSDeDxMap " << std::endl; 
  }
}
