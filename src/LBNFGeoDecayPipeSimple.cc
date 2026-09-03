#include "LBNFGeoDecayPipeSimple.hh"
#include "LBNFGeoComponentFactory.hh"
#include "LBNFLogger.hh"
#include "G4UniformMagField.hh"
#include "G4FieldManager.hh"
#include "G4Material.hh"
#include "G4Tubs.hh"
#include "G4Sphere.hh"
#include "G4LogicalVolume.hh"
#include "G4PVPlacement.hh"

LBNFGeoDecayPipeSimple::LBNFGeoDecayPipeSimple(const G4String& instanceName)
    : LBNFGeoComponent(instanceName) {
  auto& PR = LBNFParameterRegistry::Instance();
  fEnabled=PR.Register<G4bool>(fInstanceName, "Enabled", "", true);
  fRadius  = PR.Register<G4double>(instanceName, "Radius", "m",  2.0 * CLHEP::m);
  fSteelWallThick = PR.Register<G4double>(instanceName, "SteelWallThick", "mm",  12.5 * CLHEP::mm);
  //old simulation had concrete shield with rin=2.245m and rout=8m
  fConcreteShieldThick = PR.Register<G4double>(instanceName, "ConcreteShieldThick", "m",  5.575 * CLHEP::m);
  fAirGap  = PR.Register<G4double>(instanceName, "AirGap",  "cm",  20. * CLHEP::cm);
  fLength  = PR.Register<G4double>(instanceName, "Length", "m", 201.744* CLHEP::m);

  fMagneticFieldEnabled = PR.Register<G4bool>(instanceName, "MagneticFieldEnabled", "", false);
  fMagneticFieldScaleFactor = PR.Register<G4double>(instanceName, "MagneticFieldScaleFactor", "", 1.0);
}

void LBNFGeoDecayPipeSimple::Construct(G4LogicalVolume* motherLV) {
  if (!fEnabled)
    return;
  
  auto& PR = LBNFParameterRegistry::Instance();
  //Assuming Decay Pipe is going to world, so not looking up world volume transformation
  G4double tgtHallLength=PR.GetValue<G4double>("TargetHall","Length");
  G4ThreeVector topVolPos(0, 0, tgtHallLength+fLength/2.); 
  G4RotationMatrix* topVolRot=new G4RotationMatrix();
  PR.Register<G4Transform3D>(fInstanceName,"Global2Local","",G4Transform3D(*topVolRot,topVolPos));
  SetupMisalignmentTransform(G4ThreeVector(0,0,0)); //pivot around center; z=0 since sub vols are rotated
    
  // Top Volume
  G4double rIn = 0;
  G4double rOut = fRadius + fSteelWallThick + fAirGap + fSteelWallThick + fConcreteShieldThick + 10*CLHEP::cm; //pad by 10cm to accomodate misalignments 
  auto solid = new G4Tubs(fInstanceName+"S", rIn, rOut, fLength/2., 0, 360*CLHEP::deg);
  fTopLV = new G4LogicalVolume(solid, G4Material::GetMaterial("Air"), fInstanceName);
  new G4PVPlacement(topVolRot, topVolPos, fTopLV,
		    fInstanceName, motherLV, false, 0, true);

  // Concrete Shielding
  G4String volName=fInstanceName+"Concrete";
  rIn = fRadius + fSteelWallThick +fAirGap + fSteelWallThick;
  rOut = rIn + fConcreteShieldThick;
  G4double subVolLength=fLength - 4*CLHEP::cm; //subvols made shorter by 4cm to allow for misalignments of decay pipe
  auto concreteS  = new G4Tubs(volName+"S", rIn, rOut, subVolLength/2., 0, 360*CLHEP::deg);
  auto concreteLV = new G4LogicalVolume(concreteS, G4Material::GetMaterial("Concrete"), volName+"LV");
  new G4PVPlacement(ApplyMisalignment(nullptr, G4ThreeVector(0,0,0)), concreteLV, volName, fTopLV, false, 0, true);

  // Outer Steel Wall
  volName=fInstanceName+"OuterWall";
  rIn = fRadius + fSteelWallThick +fAirGap;
  rOut = rIn + fSteelWallThick;
  auto outerWallS  = new G4Tubs(volName+"S", rIn, rOut, subVolLength/2., 0, 360*CLHEP::deg);
  auto outerWallLV = new G4LogicalVolume(outerWallS, G4Material::GetMaterial("Steel316"), volName+"LV");
  new G4PVPlacement(ApplyMisalignment(nullptr, G4ThreeVector(0,0,0)), outerWallLV, volName, fTopLV, false, 0, true);

  // Inner Steel Wall
  volName=fInstanceName+"InnerWall";
  rIn = fRadius;
  rOut = rIn + fSteelWallThick;
  auto innerWallS  = new G4Tubs(volName+"S", rIn, rOut, subVolLength/2., 0, 360*CLHEP::deg);
  auto innerWallLV = new G4LogicalVolume(innerWallS, G4Material::GetMaterial("Steel316"), volName+"LV");
  new G4PVPlacement(ApplyMisalignment(nullptr, G4ThreeVector(0,0,0)), innerWallLV, volName, fTopLV, false, 0, true);

  // Helium Filled Volume
  volName=fInstanceName+"Volume";
  rIn = 0.;
  rOut = fRadius;
  auto dpvolS  = new G4Tubs(volName+"S", rIn, rOut, subVolLength/2., 0, 360*CLHEP::deg);
  auto dpvolLV = new G4LogicalVolume(dpvolS, G4Material::GetMaterial("DecayPipeGas"), volName+"LV");
  new G4PVPlacement(ApplyMisalignment(nullptr, G4ThreeVector(0,0,0)), dpvolLV, volName, fTopLV, false, 0, true);
  
}

void LBNFGeoDecayPipeSimple::ConstructSDandField() {
  auto& PR=LBNFParameterRegistry::Instance();
  if (!PR.GetValue<G4bool>(fInstanceName,"MagneticFieldEnabled"))
    return;
  
  G4ThreeVector magFieldVector(0.1 * CLHEP::gauss, -0.3*CLHEP::gauss, -0.07*CLHEP::gauss);
  magFieldVector*=PR.GetValue<G4double>(fInstanceName,"MagneticFieldScaleFactor");
  LOG_INFO<<"Attaching magnetic field to decay pipe "<<magFieldVector/CLHEP::gauss<<" gauss";
  G4UniformMagField* magField = new G4UniformMagField(magFieldVector);
  
  fFieldManager = std::make_unique<G4FieldManager>();
  fFieldManager->SetDetectorField(magField);
  fFieldManager->CreateChordFinder(magField);
 
  fTopLV->SetFieldManager(fFieldManager.get(), true);
}

// Makes this builder selectable from a macro as /LBNF/geo/addComponent DecayPipeSimple DecayPipe
REGISTER_GEOMETRY_COMPONENT(LBNFGeoDecayPipeSimple, "DecayPipeSimple")
