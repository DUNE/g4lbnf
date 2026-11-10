#include "LBNFParameterRegistry.hh"
#include "G4ExceptionSeverity.hh"
#include <stdexcept>

LBNFParameterRegistry& LBNFParameterRegistry::Instance() {
  static LBNFParameterRegistry instance;
  return instance;
}

LBNFParameterBase* LBNFParameterRegistry::Find(const G4String& folder, const G4String& name) const {
  auto folderIt = fFolders.find(folder);
  if (folderIt == fFolders.end()) return nullptr;

  auto paramIt = folderIt->second.find(name);
  if (paramIt == folderIt->second.end()) return nullptr;

  return paramIt->second.get();
}

void LBNFParameterRegistry::Missing(const G4String& folder, const G4String& name) const {
  G4Exception("LBNFParameterRegistry::GetValue", "ParamReg001", FatalException,
  	      ("No such parameter: " + folder + "/" + name).c_str());
  throw std::runtime_error("unreachable"); // G4Exception aborts; this satisfies [[noreturn]]
}

void LBNFParameterRegistry::TypeMismatch(const G4String& /*folder*/, const G4String& /*name*/) const {
  //G4Exception("LBNFParameterRegistry", "ParamReg002", FatalException,
  //	      ("Type mismatch accessing parameter: " + folder + "/" + name).c_str());
  throw std::runtime_error("LBNFParameterRegistry::Type mismatch accessing parameter.");
}

G4bool LBNFParameterRegistry::HasParameter(const G4String& folder, const G4String& name) const {
  return Find(folder, name) != nullptr;
}

G4String LBNFParameterRegistry::GetUnit(const G4String& folder, const G4String& name) const {
  auto* base = Find(folder, name);
  return base ? base->GetUnit() : G4String("");
}

std::vector<G4String> LBNFParameterRegistry::GetFolders() const {
  std::vector<G4String> names;
  names.reserve(fFolders.size());
  for (const auto& kv : fFolders) names.push_back(kv.first);
  return names;
}

std::vector<G4String> LBNFParameterRegistry::GetParameterNames(const G4String& folder) const {
  std::vector<G4String> names;
  auto it = fFolders.find(folder);
  if (it == fFolders.end()) return names;

  names.reserve(it->second.size());
  for (const auto& kv : it->second) names.push_back(kv.first);
  return names;
}
