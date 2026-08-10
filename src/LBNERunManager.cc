#include "LBNERunManager.hh"
#include "LBNFDetectorConstruction.hh"
#include "LBNEPrimaryGeneratorAction.hh"
#include "LBNEPerfectFocusProcess.hh"
#include "LBNEMultipleMuonDecayProcess.hh"
#include "LBNFTargetZBinProcess.hh"
#include "LBNFParameterRegistry.hh"
#include "LBNFLogger.hh"

#include "G4GeometryManager.hh"
#include "G4StateManager.hh" 
#include "G4UImanager.hh"
#include "G4UIterminal.hh"
#include "G4UItcsh.hh"
#include "G4ParticleDefinition.hh"
#include "G4ParticleTypes.hh"
#include "G4DecayTable.hh"
#include "G4KL3DecayChannel.hh"
#include "G4StepLimiter.hh"
#include "G4ParticleTable.hh"
#include "G4ProcessManager.hh"
#include "G4ParticleDefinition.hh"
#include "G4VEnergyLossProcess.hh"
#include "G4VModularPhysicsList.hh"
#include "G4PhysListFactory.hh"
#include "G4Tokenizer.hh"

#include "TStopwatch.h"
#include "TTime.h"

//------------------------------------------------------------------------------------
LBNERunManager::LBNERunManager():
  nEvents(50000),
  fMarsOrFlukaInputFileName(""),
  fOutputRootFileName(""),
  fDetectorLocationFileName("?"),
  fUseFluka(false),
  fUseMars(false),
  fCreateDk2NuOutput(true),
  fCreateAlcoveTrackingOutput(false),
  fUseRealisticNearDetectorVolume(false),
  fVerboseLevel(1),
  fNExtraMuons(0) //Chinmay Murthy To add extra muons per pion/kaon decay
{
  LOG_DEBUG << "Constructor called";
}

//------------------------------------------------------------------------------------
LBNERunManager::~LBNERunManager()
{
  LOG_DEBUG << "Destructor called";
}

//------------------------------------------------------------------------------------
void LBNERunManager::InitializeGeometry() {
  
  G4RunManager::InitializeGeometry();

  // compile list of tracking volumes and those for which we keep de/dx info
  // volumes that use TrackingVolume geometry component
  std::vector<ComponentSpec> components=dynamic_cast<const LBNFDetectorConstruction*>(GetUserDetectorConstruction())->GetComponentSpecs();
  for ( auto spec : components) {
    if (spec.typeName=="TrackingVolume") {
      fVolsDEDX.insert(spec.instanceName);
      fVolsTracking[spec.instanceName].insert(spec.instanceName);
    }
  }
  // volumes that are designated as TrackingVolume
  auto& PR=LBNFParameterRegistry::Instance();
  std::vector<G4String> trackVolList=PR.GetParameterNames("TrackingVolume");
  for (auto tv : trackVolList) {
    G4String vols=PR.GetValue<G4String>("TrackingVolume",tv);
    // insert the defined tracking volumes
    G4Tokenizer next(vols);
    std::unordered_set<std::string> volsset;
    const char* delimiters = ",;: ";
    G4String token;
    while (!(token = next(delimiters)).empty()) {
      volsset.insert(token);
      LOG_DEBUG<<"Adding "<<token<<" to "<<tv;
    }
    fVolsDEDX.insert(volsset.begin(),volsset.end());
    fVolsTracking[tv].insert(volsset.begin(),volsset.end());
  }
}

void LBNERunManager::BeamOn(G4int n_event,const char* macroFile,G4int n_select)
{
  TStopwatch *sWatch=new TStopwatch();
  sWatch->Start(true);
  // Over write the number of events with our own
  numberOfEventToBeProcessed = nEvents;
	
  G4cout << G4endl;
  std::cout << "********************************************************" << std::endl;
  std::cout << "********************************************************" << std::endl;
  std::cout << "*****LBNERunManager::BeamOn - With "<<nEvents << " Events " << std::endl;	 
  std::cout << "***** (argument n_event = " << n_event <<" ignored, O.K.) " << std::endl;	 
  std::cout << "********************************************************" << std::endl;
  G4RunManager::BeamOn(nEvents, macroFile, n_select);
  std::cout << "********************************************************" << std::endl;
  std::cout << "***LBNERunManager::BeamOn - ...Done ***" << std::endl;
  std::cout << "********************************************************" << std::endl;
  std::cout << "********************************************************" << std::endl;
  G4cout << G4endl;	 
  sWatch->Stop();
  G4cout << "LBNERunManager::BeamOn - Run Summary..." << G4endl;  	 
  G4cout << "   Processed "<< nEvents << " beam particles in ";
  G4cout.precision(3);
  G4cout << sWatch->RealTime() << " s = " 
	 << sWatch->RealTime()/60. << " min " 
	 << sWatch->RealTime()/3600. << " hr " << G4endl;
  delete sWatch;
}

