#include "LBNFParameterMessenger.hh"
#include "LBNFParameterRegistry.hh"

#include "G4UnitsTable.hh"
#include "G4ios.hh"
#include "G4UIcmdWithAString.hh"
#include "G4UIcmdWithoutParameter.hh"

#include <sstream>
#include <iomanip>
#include <vector>

namespace {
  // Splits on whitespace. Used to break the single raw-string
  // argument each bound method receives (see LBNFParameterMessenger.hh)
  // back into folder/name/value[/unit] fields.
  std::vector<G4String> Tokenize(const G4String& text) {
    std::vector<G4String> tokens;
    std::istringstream iss(text);
    G4String tok;
    while (iss >> tok) tokens.push_back(tok);
    return tokens;
  }
 
  // Malformed macro input is a user-input mistake, not a programming
  // error - warn and skip rather than aborting the whole run (unlike
  // LBNFParameterRegistry's fatal exceptions for genuine type mismatches).
  void UsageWarning(const G4String& command, const G4String& usage, const G4String& got) {
    G4Exception(command.c_str(), "ParamMsg001", JustWarning,
		("Usage: " + usage + " - got: \"" + got + "\"").c_str());
  }
}

LBNFParameterMessenger::LBNFParameterMessenger() {
  fDirectory = std::make_unique<G4UIdirectory>("/LBNF/parameters/");
  fDirectory->SetGuidance("Generic parameter registry control");
 
  fSetDoubleCmd = std::make_unique<G4UIcmdWithAString>("/LBNF/parameters/setDouble", this);
  fSetDoubleCmd->SetGuidance("Set a double-valued parameter: <folder> <name> <value> [unit]");
  fSetDoubleCmd->SetParameterName("args", false);
  fSetDoubleCmd->AvailableForStates(G4State_PreInit, G4State_Idle);
 
  fSetIntCmd = std::make_unique<G4UIcmdWithAString>("/LBNF/parameters/setInt", this);
  fSetIntCmd->SetGuidance("Set an int-valued parameter: <folder> <name> <value>");
  fSetIntCmd->SetParameterName("args", false);
  fSetIntCmd->AvailableForStates(G4State_PreInit, G4State_Idle);
 
  fSetBoolCmd = std::make_unique<G4UIcmdWithAString>("/LBNF/parameters/setBool", this);
  fSetBoolCmd->SetGuidance("Set a bool-valued parameter: <folder> <name> <value: true|false|1|0>");
  fSetBoolCmd->SetParameterName("args", false);
  fSetBoolCmd->AvailableForStates(G4State_PreInit, G4State_Idle);
 
  fSetStringCmd = std::make_unique<G4UIcmdWithAString>("/LBNF/parameters/setString", this);
  fSetStringCmd->SetGuidance("Set a string-valued parameter: <folder> <name> <value>");
  fSetStringCmd->SetParameterName("args", false);
  fSetStringCmd->AvailableForStates(G4State_PreInit, G4State_Idle);
 
  fPrintCmd = std::make_unique<G4UIcmdWithAString>("/LBNF/parameters/print", this);
  fPrintCmd->SetGuidance("List parameters currently stored under a folder (instance name)");
  fPrintCmd->SetParameterName("folder", false);
  fPrintCmd->AvailableForStates(G4State_PreInit, G4State_Idle);

  fPrintAllCmd = std::make_unique<G4UIcmdWithoutParameter>("/LBNF/parameters/printAll", this);
  fPrintAllCmd->SetGuidance("List all parameters stored in the registry.");
  fPrintAllCmd->AvailableForStates(G4State_PreInit, G4State_Idle);
}

LBNFParameterMessenger::~LBNFParameterMessenger() = default;

void LBNFParameterMessenger::SetNewValue(G4UIcommand* command, G4String newValue) {
  if (command == fSetDoubleCmd.get()) {
    SetDoubleParameter(newValue);
  } else if (command == fSetIntCmd.get()) {
    SetIntParameter(newValue);
  } else if (command == fSetBoolCmd.get()) {
    SetBoolParameter(newValue);
  } else if (command == fSetStringCmd.get()) {
    SetStringParameter(newValue);
  } else if (command == fPrintCmd.get()) {
    PrintFolder(newValue);
  } else if (command == fPrintAllCmd.get()) {
    PrintAll();
  }
}

void LBNFParameterMessenger::SetDoubleParameter(const G4String& args) {
  auto tokens = Tokenize(args);
  if (tokens.size() != 3 && tokens.size() != 4) {
    UsageWarning("LBNFParameterMessenger::setDouble",
		 "/LBNF/parameters/setDouble <folder> <name> <value> [unit]", args);
    return;
  }
 
  G4double value;
  try {
    value = std::stod(tokens[2]);
  } catch (const std::exception&) {
    UsageWarning("LBNFParameterMessenger::setDouble", "<value> must be a number", args);
    return;
  }
 
  // Unit is optional: if given, convert into Geant4's internal unit
  // system the same way DeclareMethodWithUnit would; if omitted,
  // value is taken as already being in internal units.
  G4String unit = (tokens.size() == 4) ? tokens[3] : G4String("");
  G4double converted = unit.empty() ? value : value * G4UnitDefinition::GetValueOf(unit);
 
  LBNFParameterRegistry::Instance().SetValue<G4double>(tokens[0], tokens[1], converted, unit);
}
 
void LBNFParameterMessenger::SetIntParameter(const G4String& args) { 
  auto tokens = Tokenize(args);
  if (tokens.size() != 3) {
    UsageWarning("LBNFParameterMessenger::setInt",
		 "/LBNF/parameters/setInt <folder> <name> <value>", args);
    return;
  }
 
  G4int value;
  try {
    value = std::stoi(tokens[2]);
  } catch (const std::exception&) {
    UsageWarning("ParameterMessenger::setInt", "<value> must be an integer", args);
    return;
  }
 
  LBNFParameterRegistry::Instance().SetValue<G4int>(tokens[0], tokens[1], value);
}
 
void LBNFParameterMessenger::SetBoolParameter(const G4String& args) {
  auto tokens = Tokenize(args);
  if (tokens.size() != 3) {
    UsageWarning("LBNFParameterMessenger::setBool",
		 "/LBNF/parameters/setBool <folder> <name> <value: true|false|1|0>", args);
    return;
  }
 
  const G4String& raw = tokens[2];
  G4bool value;
  if (raw == "true" || raw == "1") value = true;
  else if (raw == "false" || raw == "0") value = false;
  else {
    UsageWarning("LBNFParameterMessenger::setBool", "<value> must be true|false|1|0", args);
    return;
  }
 
  LBNFParameterRegistry::Instance().SetValue<G4bool>(tokens[0], tokens[1], value);
}
 
void LBNFParameterMessenger::SetStringParameter(const G4String& args) { 
  auto tokens = Tokenize(args);
  if (tokens.size() < 3) {
    UsageWarning("LBNFParameterMessenger::setString",
		 "/LBNF/parameters/setString <folder> <name> <value>", args);
    return;
  }
 
  // If the value itself contains spaces (e.g. a free-text label),
  // everything after <folder> <name> is rejoined into one value
  // rather than only taking tokens[2].
  G4String value = tokens[2];
  for (std::size_t i = 3; i < tokens.size(); ++i) value += " " + tokens[i];
 
  LBNFParameterRegistry::Instance().SetValue<G4String>(tokens[0], tokens[1], value);
}

void LBNFParameterMessenger::PrintFolder(const G4String& folder) {
  auto& registry = LBNFParameterRegistry::Instance();

  //since values in registry are templated and not know it is not
  //trivial to print them all. using try/catch to cheat
  for (const auto& name : registry.GetParameterNames(folder)) {
    G4cout << std::left << std::setw(25) <<folder
	   << std::setw(25) << name;
    try {
      G4double val = registry.GetValue<G4double>(folder,name);
      if (registry.GetUnit(folder,name)!="") {
	G4cout << G4BestUnit(val, G4UnitDefinition::GetCategory(registry.GetUnit(folder,name)));
      } else {
	G4cout << std::to_string(val);
      }
    }	catch (const std::runtime_error& ) {
      try {
	G4int val = registry.GetValue<G4int>(folder,name);
	G4cout <<std::to_string(val);
      }	catch (const std::runtime_error& ) {
	try {
	  G4String val = registry.GetValue<G4String>(folder,name);
	  G4cout <<val;
	}	catch (const std::runtime_error& ) {
	  try {
	    G4bool val = registry.GetValue<G4bool>(folder,name);
	    G4String valstr=val ? "True" : "False";
	    G4cout <<valstr;
	  }	catch (const std::runtime_error& ) {
	    G4cout <<"(non double/int/string/bool)";
	  }
	}
      }
    }
    G4cout << G4endl;
  }
}

void LBNFParameterMessenger::PrintAll() {
  auto& registry = LBNFParameterRegistry::Instance();
  for (const auto& folder : registry.GetFolders()) {
    PrintFolder(folder);
  }
}
