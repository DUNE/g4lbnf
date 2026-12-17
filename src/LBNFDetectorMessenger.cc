#include "LBNFDetectorMessenger.hh"
#include "LBNFDetectorConstruction.hh"
#include "LBNFGeoComponentFactory.hh"

#include "G4UIdirectory.hh"
#include "G4UIcmdWithAString.hh"
#include "G4UIcmdWithoutParameter.hh"
#include "G4UIcmdWithADoubleAndUnit.hh"

LBNFDetectorMessenger::LBNFDetectorMessenger(LBNFDetectorConstruction* detector)
  : fDetector(detector) {

  fDirectory = std::make_unique<G4UIdirectory>("/LBNF/geo/");
  fDirectory->SetGuidance("Beamline geometry control");
 
  // --- Component list (the "list of components" from the macro) ---
  // Call repeatedly in a macro to build up the list, e.g.:
  //   /LBNF/geo/addComponent Horn HornA
  //   /LBNF/geo/addComponent Target Target HornA
  //   /LBNF/geo/addComponent CalorimeterSegmented Calo1
  // Each call needs a registered TYPE name and a unique INSTANCE
  // name - the instance name is what lets two components of the
  // same type coexist and be told apart.
  G4String availableTypes;
  for (const auto& name : LBNFGeoComponentFactory::Instance().RegisteredNames()) {
    availableTypes += name + " ";
  }

  fAddComponentCmd = std::make_unique<G4UIcmdWithAString>("/LBNF/geo/addComponent", this);
  fAddComponentCmd->SetGuidance("Add a geometry component instance: <type> <unique instance name> [mother volume, default World]");
  fAddComponentCmd->SetGuidance(G4String("Available types: " + availableTypes));
  fAddComponentCmd->SetParameterName("args", false);
  fAddComponentCmd->AvailableForStates(G4State_PreInit, G4State_Idle);
 
  fClearComponentsCmd = std::make_unique<G4UIcmdWithoutParameter>("/LBNF/geo/clearComponents", this);
  fClearComponentsCmd->SetGuidance("Empty the component build list (use before addComponent to override the default list)");
  fClearComponentsCmd->AvailableForStates(G4State_PreInit, G4State_Idle);
 
  fListAvailableCmd = std::make_unique<G4UIcmdWithoutParameter>("/LBNF/geo/listAvailable", this);
  fListAvailableCmd->SetGuidance("Print all geometry component names available to addComponent");
  fListAvailableCmd->AvailableForStates(G4State_PreInit, G4State_Idle);
 
  // --- Rebuild trigger ---
  // The component list above only takes effect on the
  // DetectorConstruction side; this command tells the run manager
  // the geometry needs to be reconstructed (calls Construct() again
  // before the next run).
  fUpdateCmd = std::make_unique<G4UIcmdWithoutParameter>("/LBNF/geo/update", this);
  fUpdateCmd->SetGuidance("Rebuild geometry from the currently set component list");
  fUpdateCmd->AvailableForStates(G4State_PreInit, G4State_Idle);

  // --- Visualization of individual components ---
  // Components can share a mother volume (Target is built inside HornA), so
  // /vis/drawVolume cannot separate them. These commands only change the
  // visibility of the volumes; drawing is done with the usual /vis/ commands.
  fVisDirectory = std::make_unique<G4UIdirectory>("/LBNF/vis/");
  fVisDirectory->SetGuidance("Selecting what is shown by the visualization drivers");

  fVisMinDensityCmd = std::make_unique<G4UIcmdWithADoubleAndUnit>("/LBNF/vis/minDensity", this);
  fVisMinDensityCmd->SetGuidance("Volumes made of a material with lower density are hidden by /LBNF/vis/showComponents");
  fVisMinDensityCmd->SetParameterName("density", false);
  fVisMinDensityCmd->SetRange("density>=0.");
  fVisMinDensityCmd->SetUnitCategory("Volumic Mass");
  fVisMinDensityCmd->SetDefaultUnit("g/cm3");
  fVisMinDensityCmd->AvailableForStates(G4State_PreInit, G4State_Idle);

  fShowComponentsCmd = std::make_unique<G4UIcmdWithAString>("/LBNF/vis/showComponents", this);
  fShowComponentsCmd->SetGuidance("Show only the volumes built by the listed component instances, colored by material:");
  fShowComponentsCmd->SetGuidance("  <instance name> [<instance name> ...] | all");
  fShowComponentsCmd->SetGuidance("Use after /run/initialize and before drawing, e.g. /vis/drawVolume");
  fShowComponentsCmd->SetParameterName("instanceNames", false);
  fShowComponentsCmd->AvailableForStates(G4State_Idle);
}
 
LBNFDetectorMessenger::~LBNFDetectorMessenger() = default;
 
void LBNFDetectorMessenger::SetNewValue(G4UIcommand* command, G4String newValue) {
  if (command == fAddComponentCmd.get()) {
    fDetector->AddComponentFromString(newValue);
  } else if (command == fClearComponentsCmd.get()) {
    fDetector->ClearComponents();
  } else if (command == fListAvailableCmd.get()) {
    fDetector->PrintRegisteredComponents();
  } else if (command == fUpdateCmd.get()) {
    fDetector->UpdateGeometry();
  } else if (command == fVisMinDensityCmd.get()) {
    fDetector->SetVisMinDensity(fVisMinDensityCmd->GetNewDoubleValue(newValue));
  } else if (command == fShowComponentsCmd.get()) {
    fDetector->ShowComponents(newValue);
  }
}
