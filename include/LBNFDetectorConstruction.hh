#ifndef LBNFDETECTORCONSTRUCTION_H
#define LBNFDETECTORCONSTRUCTION_H 1

#include <vector>
#include <memory>
#include <utility>

#include "G4VUserDetectorConstruction.hh"
#include "LBNFGeoComponent.hh"
#include "LBNFGeoWorld.hh"

class LBNFDetectorMessenger;
class LBNFParameterMessenger;

struct ComponentSpec {
  G4String typeName;
  G4String instanceName;
  G4String motherVolumeName;
};

class LBNFDetectorConstruction : public G4VUserDetectorConstruction
{
public:  
  LBNFDetectorConstruction();
  ~LBNFDetectorConstruction() override;

  G4VPhysicalVolume* Construct() override;
  void ConstructSDandField() override;
  
  // --- Bound to DetectorMessenger / macro commands ---
  void AddComponentFromString(const G4String& args);
  void AddComponent(const G4String& typeName, const G4String& instanceName,
		    const G4String& motherVolumeName = "World");
  void ClearComponents() { fComponentSpecs.clear(); }
  void PrintRegisteredComponents();
  void UpdateGeometry(); 
  LBNFGeoComponent* GetComponent(const G4String& instanceName) const;

  std::vector<ComponentSpec> GetComponentSpecs() const {return fComponentSpecs;};
private:
  LBNFGeoWorld fWorld;
  std::vector<ComponentSpec> fComponentSpecs;
  std::vector<std::pair<G4String, std::unique_ptr<LBNFGeoComponent>>> fComponents;
  std::unique_ptr<LBNFDetectorMessenger> fMessenger;
  std::unique_ptr<LBNFParameterMessenger> fParameterMessenger;
};
#endif

