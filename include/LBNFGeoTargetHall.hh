#ifndef LBNFGEOTARGETHALL_HH
#define LBNFGEOTARGETHALL_HH 1

#include "LBNFGeoComponent.hh"
#include <vector>

class LBNFGeoTargetHall : public LBNFGeoComponent {
public:
  explicit LBNFGeoTargetHall(const G4String& instanceName);
  void Construct(G4LogicalVolume* motherLV) override;

private:
  // One box of the simplified target shield pile, placed directly in the hall volume
  struct ShieldBlock {
    G4String group;
    G4String material;
    G4ThreeVector halfSize;
    G4Transform3D transform;
  };

  void ConstructShielding();
  void AddTBlocks();
  void AddSteelPile();
  void AddUpstreamEnd();
  void AddConcreteBunker();
  void AddHatchCovers();

  // Box with faces parallel and perpendicular to the beam (the frame of the hall volume)
  void AddBeamBox(const G4String& group, const G4String& material,
		  G4double x0, G4double x1, G4double y0, G4double y1, G4double z0, G4double z1);
  // Box which is level in the real world: h is the horizontal distance downstream of MCZERO
  // and v the height above it. Since the downstream end of the hall is perpendicular to the
  // pitched beam, boxes reaching it are cut there in layers at most staggerStep high.
  void AddLevelBox(const G4String& group, const G4String& material,
		   G4double x0, G4double x1, G4double h0, G4double h1, G4double v0, G4double v1,
		   G4double staggerStep);
  // Level box with an opening left around the beam axis
  void AddLevelBoxWithBeamHole(const G4String& group, const G4String& material,
			       G4double x0, G4double x1, G4double h0, G4double h1,
			       G4double v0, G4double v1);

  G4double fWidth; 
  G4double fHeight; 
  G4double fLength;
  G4bool fShieldingEnabled;
  std::vector<ShieldBlock> fShieldBlocks;
};

#endif
