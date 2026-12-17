#ifndef LBNFDetectorMessenger_H
#define LBNFDetectorMessenger_H 1

#include "globals.hh"
#include <memory>
#include "G4UImessenger.hh"

class LBNFDetectorConstruction;
class G4UIdirectory;
class G4UIcmdWithAString;
class G4UIcmdWithoutParameter;
class G4UIcmdWithADoubleAndUnit;

class LBNFDetectorMessenger : public G4UImessenger {
public:
  explicit LBNFDetectorMessenger(LBNFDetectorConstruction* detector);
  ~LBNFDetectorMessenger() override;

  void SetNewValue(G4UIcommand* command, G4String newValue) override;
  
private:
  LBNFDetectorConstruction* fDetector;

  std::unique_ptr<G4UIdirectory> fDirectory;
  std::unique_ptr<G4UIcmdWithAString> fAddComponentCmd;
  std::unique_ptr<G4UIcmdWithoutParameter> fClearComponentsCmd;
  std::unique_ptr<G4UIcmdWithoutParameter> fListAvailableCmd;
  std::unique_ptr<G4UIcmdWithoutParameter> fUpdateCmd;

  std::unique_ptr<G4UIdirectory> fVisDirectory;
  std::unique_ptr<G4UIcmdWithADoubleAndUnit> fVisMinDensityCmd;
  std::unique_ptr<G4UIcmdWithAString> fShowComponentsCmd;
};

#endif

