#ifndef LBNFPARAMETERMESSENGER_HH
#define LBNFPARAMETERMESSENGER_HH 1

#include "G4UImessenger.hh"

#include "globals.hh"
#include <memory>

class G4UIdirectory;
class G4UIcmdWithAString;
class G4UIcmdWithoutParameter;

// Exposes ParameterRegistry to /LBNF/parameters macros. This is what lets
// a macro set, e.g., Target's zPosition BEFORE Target
// is ever constructed: the value is written straight into the
// registry, and Target's constructor picks it up via
// Register() (which returns the existing value instead of re-applying
// its own compiled-in default) the next time /LBNF/geometry/update rebuilds it.
//
// Deliberately independent of DetectorConstruction/DetectorMessenger:
// ParameterRegistry isn't geometry-specific (a folder could just as
// well hold physics-list or run-action parameters), so this messenger
// doesn't assume anything about geometry components.
class LBNFParameterMessenger : public G4UImessenger {
public:
  LBNFParameterMessenger();
  ~LBNFParameterMessenger() override;

  void SetNewValue(G4UIcommand* command, G4String newValue) override;
  
private:
  void SetDoubleParameter(const G4String& args);
  void SetIntParameter(const G4String& args);
  void SetBoolParameter(const G4String& args);
  void SetStringParameter(const G4String& args);
  void PrintFolder(const G4String& folder);
  void PrintAll();

  std::unique_ptr<G4UIdirectory> fDirectory;
  std::unique_ptr<G4UIcmdWithAString> fSetDoubleCmd;
  std::unique_ptr<G4UIcmdWithAString> fSetIntCmd;
  std::unique_ptr<G4UIcmdWithAString> fSetBoolCmd;
  std::unique_ptr<G4UIcmdWithAString> fSetStringCmd;
  std::unique_ptr<G4UIcmdWithAString> fPrintCmd;
  std::unique_ptr<G4UIcmdWithoutParameter> fPrintAllCmd;
};

#endif
