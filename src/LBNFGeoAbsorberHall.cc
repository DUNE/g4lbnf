#include "LBNFGeoAbsorberHall.hh"
#include "LBNFGeoComponentFactory.hh"
#include "LBNFLogger.hh"
#include "G4Material.hh"
#include "G4Box.hh"
#include "G4LogicalVolume.hh"
#include "G4PVPlacement.hh"
#include "G4GDMLParser.hh"
#include "G4PhysicalVolumeStore.hh"

LBNFGeoAbsorberHall::LBNFGeoAbsorberHall(const G4String& instanceName)
  : LBNFGeoComponent(instanceName) {
  auto& PR = LBNFParameterRegistry::Instance();
  fEnabled=PR.Register<G4bool>(fInstanceName, "Enabled", "", true);
  fGDMLFile=PR.Register<G4String>(fInstanceName, "GDMLFile", "", "gdml/TOP.gdml");
}

void LBNFGeoAbsorberHall::Construct(G4LogicalVolume* motherLV) {
  if (!fEnabled)
    return;
    
  auto& PR = LBNFParameterRegistry::Instance();
  SetupMisalignmentTransform(G4ThreeVector(0,0,0)); //assumes any rotation due to misalignment will be around center of top volume
  
  // load MARS GDML here
  G4GDMLParser parser;
  parser.Read(PR.GetValue<G4String>(fInstanceName, "GDMLFile"));

  // copy the top volume and store dimensions
  G4LogicalVolume* lvTop=parser.GetVolume("TOP");
  G4Box* sTop=dynamic_cast<G4Box*>(lvTop->GetSolid());

  fWidth  = PR.Register<G4double>(fInstanceName, "Width",  "mm",  sTop->GetYHalfLength()*2); //MARS coordinate system is rotated 
  fHeight = PR.Register<G4double>(fInstanceName, "Height", "mm",  sTop->GetXHalfLength()*2);
  fLength = PR.Register<G4double>(fInstanceName, "Length", "mm",  sTop->GetZHalfLength()*2);
  
  auto solid = new G4Box(fInstanceName+"Solid", fWidth/2., fHeight/2., fLength/2.);  
  fTopLV = new G4LogicalVolume(solid, G4Material::GetMaterial("Air"), fInstanceName);
  G4RotationMatrix* topVolRot=new G4RotationMatrix();
  G4double topVolZ = (PR.GetValue<G4double>("TargetHall","Length")+ 
		      PR.GetValue<G4double>("DecayPipe","Length"));
  G4ThreeVector topVolPos(0, 0, topVolZ+fLength/2.); //Top volume position shift by Target Hall and Decay Pipe lengths
  G4Transform3D nominalPos(*topVolRot, topVolPos);
  new G4PVPlacement(nominalPos, fTopLV,
		    fInstanceName, motherLV, false, 0, true);

  PR.Register<G4Transform3D>(fInstanceName,"Global2Local","",nominalPos);
  
  // copy absorber and alcove volumes from gdml
  G4LogicalVolume *topAbs = nullptr;
  G4LogicalVolume *topAlc = nullptr;
  G4ThreeVector absPos;
  G4ThreeVector alcPos;
  for (int i=0; i!=lvTop->GetNoDaughters(); i++) {
    G4VPhysicalVolume* pVol=lvTop->GetDaughter(i);
    if (pVol->GetName().find("Airbox") != std::string::npos) {
      topAbs=pVol->GetLogicalVolume();
      absPos=pVol->GetTranslation();
    } else if (pVol->GetName().find("air1_alc") != std::string::npos) {
      topAlc=pVol->GetLogicalVolume();
      alcPos=pVol->GetTranslation();
    }
  }

  // need to rotate MARS coordinate system and adjust overall position
  auto axisRot   = G4Transform3D(G4RotationMatrix(-90*CLHEP::deg,0,0),G4ThreeVector(0,0,0));
  auto beamRot   = G4Transform3D(G4RotationMatrix(0,101*CLHEP::mrad,0),G4ThreeVector(0,0,0));
  auto toAbsPos  = G4Transform3D(G4RotationMatrix(), absPos);
  auto toAlcPos  = G4Transform3D(G4RotationMatrix(), alcPos);
  // magic offset to get it positioned; used muon monitors to center on beam and old g4lbnf setup to get z
  auto finalOffset  = G4Transform3D(G4RotationMatrix(), G4ThreeVector(0, -536.48*CLHEP::mm,-fLength/2+0.82286*CLHEP::m));
  // y offset found by shooting geantinos and finding the edge of smc0_alc volume
  LOG_DEBUG<<"Magic offset to align MARS absorber "<<finalOffset.getTranslation()/CLHEP::m<<" m";
  // ApplyMisalignment applies any additional misalignment (or none if none given with Offset* and Rot* parameters)
  new G4PVPlacement(ApplyMisalignment(finalOffset*beamRot*axisRot*toAbsPos), topAbs,
		    "MARSAbs",fTopLV, false, 1 ,true);

  new G4PVPlacement(ApplyMisalignment(finalOffset*beamRot*axisRot*toAlcPos), topAlc,
		    "MARSAlc",fTopLV, false, 1 ,true);
}
 
// Makes this builder selectable from a macro as /LBNF/geo/addComponent TargetHall
REGISTER_GEOMETRY_COMPONENT(LBNFGeoAbsorberHall, "AbsorberHall")
