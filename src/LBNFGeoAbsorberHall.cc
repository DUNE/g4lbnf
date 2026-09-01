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

  fRebuildMuMSShielding = PR.Register<G4bool>(fInstanceName,"RebuildMuMSShielding","",true);
  fAlc1ShieldingLayers = PR.Register<G4int>(fInstanceName,"Alc1ShieldingLayers","",4);
  fAlc2ShieldingLayers = PR.Register<G4int>(fInstanceName,"Alc2ShieldingLayers","",6);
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
  G4VPhysicalVolume *topAlcPV = nullptr;
  G4ThreeVector absPos;
  G4ThreeVector alcPos;
  for (int i=0; i!=lvTop->GetNoDaughters(); i++) {
    G4VPhysicalVolume* pVol=lvTop->GetDaughter(i);
    if (pVol->GetName().find("Airbox") != std::string::npos) {
      topAbs=pVol->GetLogicalVolume();
      absPos=pVol->GetTranslation();
    } else if (pVol->GetName().find("air1_alc") != std::string::npos) {
      topAlc=pVol->GetLogicalVolume();
      topAlcPV=pVol;
      alcPos=pVol->GetTranslation();
    }
  }

  // need to rotate MARS coordinate system and adjust overall position
  auto axisRot   = G4Transform3D(G4RotationMatrix(-90*CLHEP::deg,0,0),G4ThreeVector(0,0,0));
  auto beamRot   = G4Transform3D(G4RotationMatrix(0,101*CLHEP::mrad,0),G4ThreeVector(0,0,0));
  auto toAbsPos  = G4Transform3D(G4RotationMatrix(), absPos);
  auto toAlcPos  = G4Transform3D(G4RotationMatrix(), alcPos);
  // magic offset to get it positioned; used muon monitors to center on beam and old g4lbnf setup to get z
  // y offset found by shooting geantinos and finding the edge of smc0_alc volume
  auto finalOffset  = G4Transform3D(G4RotationMatrix(), G4ThreeVector(0, -536.48*CLHEP::mm,-fLength/2+0.82286*CLHEP::m));
  LOG_DEBUG<<"Magic offset to align MARS absorber "<<finalOffset.getTranslation()/CLHEP::m<<" m";
  // ApplyMisalignment applies any additional misalignment (or none if none given with Offset* and Rot* parameters)
  new G4PVPlacement(ApplyMisalignment(finalOffset*beamRot*axisRot*toAbsPos), topAbs,
		    "MARSAbs",fTopLV, false, 1 ,true);

  new G4PVPlacement(ApplyMisalignment(finalOffset*beamRot*axisRot*toAlcPos), topAlc,
		    "MARSAlc",fTopLV, false, 1 ,true);

  
  // optionally rebuild MuMS shielding with parameterized shielding block stacks
  if (fRebuildMuMSShielding) {
    LOG_DEBUG<<"Removing existing shielding blocks."<<G4endl;
    std::vector<G4VPhysicalVolume*> toRemove;
    std::set<G4String> muShielding({"sh11_alc_1", "sh12_alc_1", "sh13_alc_1", "sh1_sd_1", "sh1_sd_2", "sh21_alc_1", "sh2_sd_1", "sh2_sd_2"});
    for (int ild=0;ild<topAlc->GetNoDaughters();ild++) {
      G4VPhysicalVolume* pv=topAlc->GetDaughter(ild);
      if (muShielding.find(pv->GetName()) != muShielding.end())
	toRemove.push_back(pv);
    }
    for (auto* dpvol : toRemove) {
      LOG_DEBUG<<"\tRemoving "<<dpvol->GetName();
      topAlc->RemoveDaughter(dpvol);
    }

    // now rebuild the shielding
    // keep in mind that MARS coordinate system is rotated with x and y switched
    G4double in=2.54*CLHEP::cm;
    G4double bbHalfX=52.3/2.*in;
    G4double bbHalfY=52.3/2.*in;
    G4double bbHalfZ=26.3/2.*in;
    G4double bbHalfGap=2.5*CLHEP::mm;
    G4double xstagger=1*in;
    G4double ystagger=3*in; 
    LOG_DEBUG<<"Using half gap = "<<bbHalfGap<<" xstagger = "<<xstagger<<" ystagger = "<<ystagger;
    G4Box* sBlueBlock=new G4Box("BlueBlock",bbHalfX-bbHalfGap, bbHalfY-bbHalfGap, bbHalfZ-bbHalfGap);
    G4LogicalVolume* lBB=new G4LogicalVolume(sBlueBlock, G4Material::GetMaterial("BluStl"),"lBB");
    
    // alcove 1 shielding
    LOG_DEBUG<<"Adding "<<fAlc1ShieldingLayers<<" layers of vertically stacked 3x2 BluBlocks."<<G4endl;
    G4ThreeVector alc1Trans(-714*CLHEP::mm, 550*CLHEP::mm, -3245*CLHEP::mm);
    for (int i=0;i<2;i++) {
      for (int j=0;j<3;j++) {
	for (int k=0;k<fAlc1ShieldingLayers;k++){
	  G4ThreeVector stagger(k%2*xstagger, pow(-1,k)*ystagger/2.,0);
	  G4ThreeVector pos=alc1Trans+G4ThreeVector((i-1)*bbHalfX*2,(2*j-1)*bbHalfY,k*bbHalfZ*2.)+stagger;
	  new G4PVPlacement((G4RotationMatrix*)0,pos,"bbAlc1",lBB,topAlcPV,true,i*4+j);
	}
      }
    }
    
    // adjust the bottom part of the shielding
    G4VPhysicalVolume* pvShieldBottomMM1 = G4PhysicalVolumeStore::GetInstance()->GetVolume("sh1_dwn_1");
    G4LogicalVolume* lvShieldBottomMM1=pvShieldBottomMM1->GetLogicalVolume();
    G4Box* sShieldBottomMM1=dynamic_cast<G4Box*>(lvShieldBottomMM1->GetSolid());
    sShieldBottomMM1->SetZHalfLength(sShieldBottomMM1->GetZHalfLength()-(6-fAlc1ShieldingLayers)*bbHalfZ);
    pvShieldBottomMM1->SetTranslation(pvShieldBottomMM1->GetTranslation()
				      -G4ThreeVector(0,0,bbHalfZ*(6-fAlc1ShieldingLayers)));
    
    // bottom plate
    G4VPhysicalVolume* pvBottomPlateMM1 = G4PhysicalVolumeStore::GetInstance()->GetVolume("fl2A_ahs_1");
    G4LogicalVolume* lvBottomPlateMM1=pvBottomPlateMM1->GetLogicalVolume();
    G4Box* sBottomPlateMM1=dynamic_cast<G4Box*>(lvBottomPlateMM1->GetSolid());
    sBottomPlateMM1->SetZHalfLength(sBottomPlateMM1->GetZHalfLength()-std::max((6-fAlc1ShieldingLayers)*bbHalfZ,0.));
    pvBottomPlateMM1->SetTranslation(pvBottomPlateMM1->GetTranslation()
				     -G4ThreeVector(0,0,std::max(bbHalfZ*(6-fAlc1ShieldingLayers),0.)));

    // correct the location of first muon monitor and push it against the shielding (move along beam axis)
    G4VPhysicalVolume* pvMM0 = G4PhysicalVolumeStore::GetInstance()->GetVolume("smc0_alc_1");
    G4ThreeVector trans0=pvMM0->GetTranslation();
    pvMM0->SetTranslation(trans0+axisRot.inverse()*beamRot.inverse()*G4Vector3D(0,0,3.7*CLHEP::m));
    
    // pull back muon monitors in alcove 2 if layers were removed from shielding upstream (move along beam axis)
    G4VPhysicalVolume* pvMM1 = G4PhysicalVolumeStore::GetInstance()->GetVolume("smc1_alc_1");
    G4ThreeVector trans1=pvMM1->GetTranslation();
    pvMM1->SetTranslation(trans1-axisRot.inverse()*beamRot.inverse()*G4Vector3D(0,0,bbHalfZ*2*(5-fAlc1ShieldingLayers)));
    
    // alcove 2 shielding
    LOG_DEBUG<<"Adding "<<fAlc1ShieldingLayers<<" layers of vertically stacked 3x2 BluBlocks.";
    G4ThreeVector alc2Trans(-1158*CLHEP::mm, 550*CLHEP::mm, 4356*CLHEP::mm);
    alc2Trans=alc2Trans-G4ThreeVector(0,0,bbHalfZ*(2*fAlc2ShieldingLayers-3));
    for (int i=0;i<2;i++) {
      for (int j=0;j<3;j++) {
	for (int k=0;k<fAlc2ShieldingLayers;k++){
	  G4ThreeVector stagger(k%2*xstagger, pow(-1,k)*ystagger/2.,0);
	  G4ThreeVector pos=alc2Trans+G4ThreeVector((i-1)*bbHalfX*2,(2*j-1)*bbHalfY,k*bbHalfZ*2.)+stagger;
	  new G4PVPlacement((G4RotationMatrix*)0,pos,"bbAlc2",lBB,topAlcPV,true,i*4+j);
	}
      }
    }
    // adjust the bottom part of the shielding
    G4VPhysicalVolume* pvShieldBottomMM2 = G4PhysicalVolumeStore::GetInstance()->GetVolume("sh2_dwn_1");
    G4LogicalVolume* lvShieldBottomMM2=pvShieldBottomMM2->GetLogicalVolume();
    G4Box* sShieldBottomMM2=dynamic_cast<G4Box*>(lvShieldBottomMM2->GetSolid());
    sShieldBottomMM2->SetZHalfLength(sShieldBottomMM2->GetZHalfLength()-(4-fAlc2ShieldingLayers)*bbHalfZ);
    pvShieldBottomMM2->SetTranslation(pvShieldBottomMM2->GetTranslation()
				      -G4ThreeVector(0,0,bbHalfZ*(fAlc2ShieldingLayers-4)));

  }

}
 
// Makes this builder selectable from a macro as /LBNF/geo/addComponent TargetHall
REGISTER_GEOMETRY_COMPONENT(LBNFGeoAbsorberHall, "AbsorberHall")
