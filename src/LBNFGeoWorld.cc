#include "LBNFGeoWorld.hh"
#include "LBNFLogger.hh"
#include "G4Box.hh"
#include "G4LogicalVolume.hh"
#include "G4PVPlacement.hh"
#include "G4SystemOfUnits.hh"
#include "G4Material.hh"

#include "LBNFParameterRegistry.hh"

G4VPhysicalVolume* LBNFGeoWorld::ConstructWorld() {
  // World gets constructed first before components are created so some variable may
  // not be initialized yet. Will just pick dimensions that can safely house any
  // possible beamline geometry

  G4double worldW = 60*CLHEP::m;
  G4double worldH = 60*CLHEP::m;
  G4double worldL = 600*CLHEP::m; //since beam starts at 0, only about half of this is available to build
  
  auto worldSolid = new G4Box("World", worldW/2, worldH/2, worldL/2);

  fWorldLV = new G4LogicalVolume(worldSolid, G4Material::GetMaterial("Rock"), "World");

  fWorldPV = new G4PVPlacement(nullptr, G4ThreeVector(), fWorldLV, "World",
			       nullptr, false, 0, true);

  LOG_INFO<<"Constructed world with (W, H, L) = ("<<worldW/m<<", "<<worldH/m<<", "<<worldL/m<<") m";
  
  return fWorldPV;
}
