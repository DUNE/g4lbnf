#include <algorithm>
#include <map>
#include <sstream>
#include <vector>

#include "LBNFDetectorConstruction.hh"
#include "LBNFDetectorMessenger.hh"
#include "LBNFParameterMessenger.hh"
#include "LBNFGeoComponentFactory.hh"
#include "LBNFMaterials.hh"
#include "LBNFLogger.hh"

#include "G4RunManager.hh"
#include "G4ios.hh"
#include "G4GDMLParser.hh"

namespace {
  std::vector<G4String> Tokenize(const G4String& text) {
    std::vector<G4String> tokens;
    std::istringstream iss(text);
    G4String tok;
    while (iss >> tok) tokens.push_back(tok);
    return tokens;
  }
}

LBNFDetectorConstruction::LBNFDetectorConstruction() {

  LOG_DEBUG<<"Constructor called";
  LBNFMaterials::DefineMaterials();

  //Default set of components {GeoClass, VolumeName, MotherVolume}
  fComponentSpecs = {
    {"TargetHall"            , "TargetHall"     , "World"},
    {"Baffle"                , "Baffle"         , "TargetHall"},
    {"StandardEngHornA"      , "HornA"          , "TargetHall"},
    {"CantileverTarget"      , "Target"         , "HornA"},
    {"StandardEngHornB"      , "HornB"          , "TargetHall"},
    {"StandardHornStriplines", "HornBStripline" , "HornB"},
    {"StandardEngHornC"      , "HornC"          , "TargetHall"},
    {"StandardHornStriplines", "HornCStripline" , "HornC"},
    {"DecayPipe"             , "DecayPipe"      , "World"},
    {"AbsorberHall"          , "Absorber"       , "World"},
  };
  
  fMessenger = std::make_unique<LBNFDetectorMessenger>(this);
  fParameterMessenger = std::make_unique<LBNFParameterMessenger>();
}

LBNFDetectorConstruction::~LBNFDetectorConstruction() = default;

G4VPhysicalVolume* LBNFDetectorConstruction::Construct() {
  fComponents.clear();
 
  auto worldPV = fWorld.ConstructWorld();
  auto worldLV = fWorld.GetWorldLogical();

  std::map<G4String, G4LogicalVolume*> motherVolumes;
  motherVolumes["World"] = worldLV;
 
  for (const auto& spec : fComponentSpecs) {
    auto motherIt = motherVolumes.find(spec.motherVolumeName);
    if (motherIt == motherVolumes.end()) {
      G4Exception("LBNFDetectorConstruction::Construct", "GeomSpec002", FatalException,
		  ("Mother volume '" + spec.motherVolumeName + "' for instance '" +
		   spec.instanceName + "' was not found (misspelled, or its component "
		   "hasn't been built yet - it must appear EARLIER in the component "
		   "list) - skipping this component.").c_str());
      continue;
    }
 
    auto component = LBNFGeoComponentFactory::Instance().Create(spec.typeName, spec.instanceName);
    component->Construct(motherIt->second);
    LOG_INFO<<"Constructed "<<spec.instanceName<<" ("<<spec.typeName<<") "<<" in "<<spec.motherVolumeName;
      
    // Add component top volume to list of possible mother volumes
    if (G4LogicalVolume* ownLV = component->GetLogicalVolume()) {
      LOG_DEBUG<<"Adding logical volume for "<<spec.instanceName<<" to the list of mother volumes.";
      motherVolumes[spec.instanceName] = ownLV;
    }
 
    fComponents.emplace_back(spec.instanceName, std::move(component));
  }
  auto& PR=LBNFParameterRegistry::Instance();
  if (PR.HasParameter("Config","OutputGDMLFile")) { 
    G4GDMLParser parser;
    G4String outGDMLFile=PR.GetValue<G4String>("Config","OutputGDMLFile");
    parser.Write(outGDMLFile, worldPV);
    LOG_DEBUG<<"Created geometry gdml file "<<outGDMLFile;
  }
  LOG_DEBUG<<"Geometry constructed.";
  return worldPV;
}
 
void LBNFDetectorConstruction::ConstructSDandField() {
  for (auto& [instanceName, component] : fComponents) {
    component->ConstructSDandField();
  }
  LOG_DEBUG<<"Magnetic fields attached.";
}

void LBNFDetectorConstruction::AddComponentFromString(const G4String& args) {
    auto tokens = Tokenize(args);
    if (tokens.size() != 2 && tokens.size() != 3) {
        G4Exception("DetectorConstruction::addComponent", "GeomSpec003", JustWarning,
                     ("Usage: /geometry/addComponent <type> <instanceName> [motherVolume] - "
                      "got: \"" + args + "\"").c_str());
        return;
    }
 
    G4String motherVolumeName = (tokens.size() == 3) ? tokens[2] : G4String("World");
    AddComponent(tokens[0], tokens[1], motherVolumeName);
}

void LBNFDetectorConstruction::AddComponent(const G4String& typeName,
					    const G4String& instanceName,
					    const G4String& motherVolumeName) {
  auto exists = std::any_of(fComponentSpecs.begin(), fComponentSpecs.end(),
			    [&](const ComponentSpec& spec) { return spec.instanceName == instanceName; });
 
  if (exists) {
    G4Exception("LBNFDetectorConstruction::AddComponent", "GeomSpec001",
		FatalException,
		("Instance name '" + instanceName + "' is already in use."
		 "Use a unique name for each instance.").c_str());
    return;
  }
  fComponentSpecs.push_back({typeName, instanceName, motherVolumeName});
}
 
LBNFGeoComponent* LBNFDetectorConstruction::GetComponent(const G4String& instanceName) const {
  auto it = std::find_if(fComponents.begin(), fComponents.end(),
			 [&](const auto& entry) { return entry.first == instanceName; });
  return (it != fComponents.end()) ? it->second.get() : nullptr;
}
 
void LBNFDetectorConstruction::PrintRegisteredComponents() {
  LOG_INFO << "Registered geometry component types:";
  for (const auto& name : LBNFGeoComponentFactory::Instance().RegisteredNames()) {
    LOG_INFO << "  " << name;
  }
  
  LOG_INFO << "Current component instances:";
  for (const auto& spec : fComponentSpecs) {
    LOG_INFO << "  " << spec.instanceName << "  (type: " << spec.typeName
	     << ", mother: " << spec.motherVolumeName << ")";
  }
}
 
void LBNFDetectorConstruction::UpdateGeometry() {
  G4RunManager::GetRunManager()->ReinitializeGeometry();
}

