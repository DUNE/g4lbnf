#ifndef LBNFPhysicsList_h
#define LBNFPhysicsList_h 1

#include "G4VModularPhysicsList.hh"
#include "globals.hh"

class G4VModularPhysicsList;

class LBNFPhysicsList : public G4VModularPhysicsList
{
public:
  LBNFPhysicsList();
  ~LBNFPhysicsList() override;

  void SetPhysicsList(const G4String& name);
  const G4String& GetPhysListName() const { return fPhysListName; }

  void ConstructParticle() override;
  void ConstructProcess() override;
  void SetCuts() override;
  
  void SetNExtraMuons(G4int n) {fNExtraMuons=n;}

private:
  void BuildPhysicsList();
  void AddStepLimiter();
  void AddPerfectFocusProcess();
  void AddTargetZBinProcess();
  void AddMultipleMuonDecayProcess();
  void UpdateKaonDecays();    
  
  G4VModularPhysicsList* fPL = nullptr;
  G4String fPhysListName;

  G4double fCutForGamma;
  G4double fCutForElectron;
  G4double fCutForPositron;
  G4double fCutForProton;

  G4int fNExtraMuons;
};

#endif
