#include <algorithm>
#include <map>
#include <set>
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
#include "G4LogicalVolumeStore.hh"
#include "G4Material.hh"
#include "G4SystemOfUnits.hh"
#include "G4VisAttributes.hh"
#include "G4VisManager.hh"

namespace {
  std::vector<G4String> Tokenize(const G4String& text) {
    std::vector<G4String> tokens;
    std::istringstream iss(text);
    G4String tok;
    while (iss >> tok) tokens.push_back(tok);
    return tokens;
  }

  // One colour per material (matched by name prefix, e.g. Target and TargetSeg3),
  // so that the same material looks the same in every component.
  const G4VisAttributes* MaterialVisAttributes(const G4Material* material) {
    static const std::vector<std::pair<G4String, G4Colour>> colours = {
      {"Aluminum",   G4Colour(0.78, 0.80, 0.84)},
      {"TitaniumG5", G4Colour(0.52, 0.56, 0.64)},
      {"Graphite",   G4Colour(0.22, 0.22, 0.24)},
      {"Target",     G4Colour(0.22, 0.22, 0.24)},
      {"Beryllium",  G4Colour(0.72, 0.66, 0.52)},
      {"Steel316",   G4Colour(0.42, 0.47, 0.55)},
      {"BluStl",     G4Colour(0.16, 0.33, 0.66)},
      {"ShieldingSteel", G4Colour(0.55, 0.27, 0.22)},
      {"BoratedPoly",    G4Colour(0.30, 0.62, 0.36)},
      {"Alumina",    G4Colour(0.93, 0.89, 0.76)},
      {"Water",      G4Colour(0.20, 0.58, 0.95)},
      {"Concrete",   G4Colour(0.62, 0.61, 0.57)},
      {"Rock",       G4Colour(0.50, 0.42, 0.33)},
    };
    static std::map<const G4Material*, G4VisAttributes> cache;
    auto cached = cache.find(material);
    if (cached == cache.end()) {
      const G4String& name = material->GetName();
      auto colour = std::find_if(colours.begin(), colours.end(),
				 [&](const auto& entry) { return name.rfind(entry.first, 0) == 0; });
      G4VisAttributes attributes(colour != colours.end() ? colour->second : G4Colour(0.6, 0.6, 0.6));
      attributes.SetForceSolid(true);
      cached = cache.emplace(material, attributes).first;
    }
    return &cached->second;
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
  fComponentVolumes.clear();
 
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
    // Every logical volume registered while the component is being built belongs to it.
    auto* lvStore = G4LogicalVolumeStore::GetInstance();
    const std::set<G4LogicalVolume*> existingLVs(lvStore->begin(), lvStore->end());
    component->Construct(motherIt->second);
    auto& ownLVs = fComponentVolumes[spec.instanceName];
    for (auto* lv : *lvStore) {
      if (!existingLVs.count(lv)) ownLVs.push_back(lv);
    }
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
 
void LBNFDetectorConstruction::ShowComponents(const G4String& instanceNames) {
  std::set<G4LogicalVolume*> selected;
  for (const auto& name : Tokenize(instanceNames)) {
    if (name == "all") {
      for (const auto& [instanceName, volumes] : fComponentVolumes) {
        selected.insert(volumes.begin(), volumes.end());
      }
      continue;
    }
    auto it = fComponentVolumes.find(name);
    if (it == fComponentVolumes.end()) {
      G4Exception("LBNFDetectorConstruction::ShowComponents", "GeomVis001", JustWarning,
		  ("Component instance '" + name + "' has not been built (misspelled, or the "
		   "command was used before /run/initialize) - ignoring it.").c_str());
      continue;
    }
    selected.insert(it->second.begin(), it->second.end());
  }

  G4int nVisible = 0;
  for (auto* lv : *G4LogicalVolumeStore::GetInstance()) {
    const G4Material* material = lv->GetMaterial();
    if (selected.count(lv) && material && material->GetDensity() >= fVisMinDensity) {
      lv->SetVisAttributes(MaterialVisAttributes(material));
      ++nVisible;
    } else {
      lv->SetVisAttributes(&G4VisAttributes::GetInvisible());
    }
  }
  // Redraw what is already on display; nothing to do if no scene has been drawn yet.
  auto* visManager = dynamic_cast<G4VisManager*>(G4VVisManager::GetConcreteInstance());
  if (visManager && visManager->GetCurrentViewer() && visManager->GetCurrentScene()) {
    visManager->NotifyHandlers();
  }
  LOG_INFO << "Showing " << nVisible << " logical volumes of '" << instanceNames
	   << "' with material density of at least " << fVisMinDensity/(CLHEP::g/CLHEP::cm3) << " g/cm3";
}

void LBNFDetectorConstruction::UpdateGeometry() {
  G4RunManager::GetRunManager()->ReinitializeGeometry();
}

