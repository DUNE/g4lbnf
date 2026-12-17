#ifndef LBNFDETECTORCONSTRUCTION_H
#define LBNFDETECTORCONSTRUCTION_H 1

#include <map>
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

  // --- Visualization helpers ---
  // Volumes made of a material lighter than this are hidden by ShowComponents().
  void SetVisMinDensity(G4double density) { fVisMinDensity = density; }
  // Make only the volumes built by the listed component instances visible
  // (space separated instance names, or "all") and color them by material.
  void ShowComponents(const G4String& instanceNames);
private:
  LBNFGeoWorld fWorld;
  std::vector<ComponentSpec> fComponentSpecs;
  std::vector<std::pair<G4String, std::unique_ptr<LBNFGeoComponent>>> fComponents;
  // Logical volumes created by each component instance. Components can share a
  // mother volume (e.g. Target is built inside HornA), so this is the only way
  // to tell which component a volume belongs to.
  std::map<G4String, std::vector<G4LogicalVolume*>> fComponentVolumes;
  G4double fVisMinDensity = 0;
  std::unique_ptr<LBNFDetectorMessenger> fMessenger;
  std::unique_ptr<LBNFParameterMessenger> fParameterMessenger;
};
#endif

