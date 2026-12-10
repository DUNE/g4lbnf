#include "LBNERunManager.hh"
#include "LBNFDetectorConstruction.hh"
#include "LBNEPrimaryGeneratorAction.hh"
#include "LBNFParameterRegistry.hh"
#include "LBNFLogger.hh"

#include "G4UnitsTable.hh"
#include "G4Tokenizer.hh"
#include "G4PhysicalVolumeStore.hh"
#include "G4VPhysicalVolume.hh"

#include "TStopwatch.h"
#include "TTime.h"

//------------------------------------------------------------------------------------
LBNERunManager::LBNERunManager():
  fOutputRootFileName(""),
  fDetectorLocationFileName("?"),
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

  // add de/dx accounting for HornA, B, C IC, DecayPipe walls, and DecayPipe gas
  std::vector<std::string> volsHornAIC;
  std::vector<std::string> volsHornBIC;
  std::vector<std::string> volsHornCIC;
  std::vector<std::string> volsDecayPipeWalls;
  std::vector<std::string> volsDecayPipeGas;
  G4PhysicalVolumeStore* pvStore = G4PhysicalVolumeStore::GetInstance();
  for (G4VPhysicalVolume* physVol : *pvStore) {
    G4String volName = physVol->GetName();
    G4LogicalVolume* lv = physVol->GetLogicalVolume();
    G4Material* mat = lv ? lv->GetMaterial() : nullptr;
    if (mat) {
      G4String matName = mat->GetName();
      if (volName.contains("HornA") && volName.contains("IC") && matName.contains("Al")) volsHornAIC.push_back(volName);
      if (volName.contains("HornB") && volName.contains("IC") && matName.contains("Al")) volsHornBIC.push_back(volName);
      if (volName.contains("HornC") && volName.contains("IC") && matName.contains("Al")) volsHornCIC.push_back(volName);
      if (volName.contains("DecayPipe") && matName.contains("Steel316")) volsDecayPipeWalls.push_back(volName);
      if (volName.contains("DecayPipe") && matName.contains("Gas")) volsDecayPipeGas.push_back(volName);
    }
  }
  // using hard coded names which could change, so sanity check that they are not empty
  if (volsHornAIC.empty() || volsHornBIC.empty() || volsHornCIC.empty() || volsDecayPipeWalls.empty() || volsDecayPipeGas.empty()) {
    LOG_ERROR << "Could not assmeble list of volumes for either one of the horns or decay pipe. Did volume names or material names change?";
    LOG_ERROR << "Track path lengths inside material required by ppfx will not be correctly filled!";
  }
  PR.Register("HornA","ICList","",volsHornAIC);
  PR.Register("HornB","ICList","",volsHornBIC);
  PR.Register("HornC","ICList","",volsHornCIC);
  PR.Register("DecayPipe","DPIPList","",volsDecayPipeWalls);
  PR.Register("DecayPipe","DVOLList","",volsDecayPipeGas);
  
  InsertVolsDEDX(volsHornAIC);
  InsertVolsDEDX(volsHornBIC);
  InsertVolsDEDX(volsHornCIC);
  InsertVolsDEDX(volsDecayPipeWalls);
  InsertVolsDEDX(volsDecayPipeGas);
}

void LBNERunManager::BeamOn(G4int n_event,const char* macroFile,G4int n_select)
{
  TStopwatch *sWatch=new TStopwatch();
  sWatch->Start(true);

  // Configure Primary Generator (updates number of events if reading from file)
  fPOT=n_event; // could be different than number of processed events if reading from file
  auto* PGA=dynamic_cast<LBNEPrimaryGeneratorAction*> (userPrimaryGeneratorAction);
  PGA->Configure();
  
  LOG_INFO << "*********************************************************";
  LOG_INFO << "*********************************************************";
  LOG_INFO << "*****                                               *****";
  LOG_INFO << "***** LBNERunManager::BeamOn - With "<< std::setw(8)<< fPOT << " POTs   *****";
  LOG_INFO << "*****                                               *****";
  LOG_INFO << "*********************************************************";
  LOG_INFO << "*********************************************************";

  G4RunManager::BeamOn(n_event, macroFile, n_select);
  sWatch->Stop();
  LOG_INFO << "*********************************************************";
  LOG_INFO << "*********************************************************";
  LOG_INFO << "*****                                               *****";
  LOG_INFO << "***** LBNERunManager::BeamOn - Done                 *****";
  LOG_INFO << "*****                                               *****";
  LOG_INFO << "*********************************************************";
  LOG_INFO << "*********************************************************";
  LOG_INFO << "Processed "<<PGA->GetCurrentPrimaryNo()
	   <<" events in "<<G4BestUnit(sWatch->RealTime()*CLHEP::s, "Time");

  delete sWatch;
}
