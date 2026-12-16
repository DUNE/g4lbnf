#include "LBNFGeoStandardEngHornA.hh"
#include "LBNFGeoComponentFactory.hh"
#include "LBNFMagFieldHorn.hh"
#include "LBNERunManager.hh"
#include "G4Material.hh"
#include "G4Tubs.hh"
#include "G4Cons.hh"
#include "G4Box.hh"
#include "G4GenericPolycone.hh"
#include "G4LogicalVolume.hh"
#include "G4PVPlacement.hh"
#include "G4FieldManager.hh"

LBNFGeoStandardEngHornA::LBNFGeoStandardEngHornA(const G4String& instanceName)
  : LBNFGeoComponent(instanceName) {

  auto& PR = LBNFParameterRegistry::Instance();
  fEnabled=PR.Register<G4bool>(fInstanceName, "Enabled", "", true);
  fWaterLayerThickInHorns=PR.Register<G4double>(fInstanceName,"WaterLayer","mm",1*CLHEP::mm);
}

void LBNFGeoStandardEngHornA::Construct(G4LogicalVolume* motherLV) {
  auto& PR = LBNFParameterRegistry::Instance();
 
  // Define pieces needed to apply any misalignment
  // Pivot is on the horn axis, midway in z between FlangeUpstr and OCFlangeDwnstrD,
  // so that tilting the horn (RotX, RotY) shifts them by the same amount in opposite
  // directions. Horn pieces are misaligned one by one, so the pivot is needed before
  // their positions are calculated. The z positions of the two flanges (in the
  // coordinates of the horn mother volume) are therefore given here and checked
  // against the actual ones where the flanges are placed.
  const G4double zFlangeUpstr=-737.4038*CLHEP::mm;
  const G4double zOCFlangeDwnstrD=1449.2502*CLHEP::mm;
  G4ThreeVector pivot(0,0,0.5*(zFlangeUpstr+zOCFlangeDwnstrD));
  SetupMisalignmentTransform(pivot);      // this sets up the transform for any possible misalignments
  auto checkPivotFlangeZ=[this](const G4String& volName, G4double z, G4double zPivotRef) {
    if (std::abs(z-zPivotRef) > 1.e-6*CLHEP::mm)
      G4Exception("LBNFGeoStandardEngHornA::Construct", "Geom001", FatalException,
		  (volName+" is placed at z = "+std::to_string(z/CLHEP::mm)+" mm, but z = "+
		   std::to_string(zPivotRef/CLHEP::mm)+" mm was used for the misalignment pivot of "+
		   fInstanceName+". Update the pivot point.").c_str());
  };

  // Mother volume for horn A and target
  // Keep this volume aligned and misalign horn and target within it
  ////G4double topVolHalfLength=2499.61*CLHEP::mm; //copied TargetHallAndHorn1 dimensions for this mother volume
  G4double topVolHalfLength=1.8*CLHEP::m;
  auto topVolSolid = new G4Tubs(fInstanceName+"Solid", 0, 50*CLHEP::cm,
				topVolHalfLength, 0, 360*CLHEP::deg);
  fTopLV = new G4LogicalVolume(topVolSolid, G4Material::GetMaterial("Air"), fInstanceName);
  ////G4ThreeVector topPos=G4ThreeVector(0,0,110.497* CLHEP::mm); //Using same offset as in old g4lbnf for now
  G4ThreeVector topPos=G4ThreeVector(0, 0, 0.7*CLHEP::m); //Using same offset as in old g4lbnf for now
  G4RotationMatrix* topRot=new G4RotationMatrix();
  G4Transform3D nominalPos(*topRot, topPos);
  new G4PVPlacement(nominalPos, fTopLV,
		    fInstanceName, motherLV, false, 0, true);
  
  // Store coordinate transform of the mother volume. It is used by components placed
  // in this volume (target, tracking volumes). The mother volume stays aligned, only the
  // horn pieces within it are misaligned, so horn misalignment must not be included here.
  G4Transform3D motherTrans=PR.GetValue<G4Transform3D>(motherLV->GetName(),"Global2Local");
  PR.Register<G4Transform3D>(fInstanceName,"Global2Local","",nominalPos*motherTrans);

  //Horn A is mother volume for Target, so will construct it even when Horn A disabled
  if (!PR.GetValue<G4bool>(fInstanceName, "Enabled") )
    return;
  
  G4double zOffset=1048.8962*CLHEP::mm;//topVolHalfLength-162*CLHEP::mm;//44.75*CLHEP::cm; //offset horn beginning from the mother volume edge

  //////////////////////////////////////////////////////////////////////////////
  // Code below copy pasted from old g4lbnf setup. It was consolidated
  // from various DetectorConstruction, VolumePlacement, and Surveyor parts.
  // For provenance you need to look at the code before geometry restructure.
  // I adapted volume names so RZ finding algorithm in LBNFMagFieldHorn can
  // find the boundaries automatically. Filling RZ points here is obsolete 
  // and will be removed in future code cleanup.
  // Combination fInstanceName+"IC" and fInstanceName+"OC" reserved for inner
  // and outer conductor pieces.
  // The original placement of parts in mother volume was combined with
  // misalignment transform (ApplyMisalignment) which allows offseting
  // and tilting of the whole horn A independently from target.
  // Parameters calculated below and needed elsewhere are stored in
  // parameter registry (using PR.Register or PR.SetValue)
  //////////////////////////////////////////////////////////////////////////////

  // need to define some of the parameters here that used to be defined in various places in old g4lbfn
  G4String fHorn1AllCondMat = G4String("Aluminum");
  G4String fHorn1InnerCondMat = G4String("Aluminum");
  std::vector<G4double> fRMaxHornA;
  bool fCheckVolumeOverLapWC=true;
  std::vector<G4double> fRInCoordCDRevisedHornA;
  std::vector<G4double> fZCoordCDRevisedHornA;
  //G4double fThickICDRevisedHornA;
  bool fHorn1UseUpCone=true; // conical shape at the entrance of horn to fit the target
  // fZShiftConceptHornAStartIC does not shift the volume, but looks like it affects fZCoordCDRevisedHornA which is/was used somewhere i guess. maybe magnetic field
  G4double fZShiftConceptHornAStartIC= -101.29*CLHEP::mm; // New value, Oct. 14 2016, after installing the short HornA
  
  G4double fHorn1ICdz = 400.0*CLHEP::mm; //set to 400 if fUseStandardEngHornDesign
  G4double fHorn1StartRVertIOC = 131.5*CLHEP::mm; //this is set with UseStandardEngHornDesign (94mm is in LBNEVolumePlacements constructor)
  //done adding variables
  
  LOG_INFO<<fInstanceName<<" using Integration Drawing F10068454 ";
  
  fRInCoordCDRevisedHornA.clear();
  fZCoordCDRevisedHornA.clear();
    
  const bool installOuterConductor = true;
  //    const bool installDownstreamOCFlange = true;
  const bool installDownstreamIOTransition = true;
  //const bool installCurrentEqualizer = false;
    
  const double in = 25.4*CLHEP::mm;
  
  const double lengthMother=topVolSolid->GetZHalfLength()*2.;
  const double zShiftMotherCoords = -0.5*lengthMother + fZShiftConceptHornAStartIC + 1.505*CLHEP::mm;
  LOG_DEBUG<<"Mother Volume name "<<fTopLV->GetName()
	   <<"  zShiftMother "<<zShiftMotherCoords<<" lengthMother "<<lengthMother;

  // Define z of start of straight cylinder section from z = 0; only use for upstream cone shape
  const double ICdz = (fHorn1UseUpCone == true) ? fHorn1ICdz : 0.0;

  // Starting radius of the vertical inner/outer conductor interface
  const double startRVertIOC = (fHorn1UseUpCone == true) ? fHorn1StartRVertIOC : 94.0*CLHEP::mm;

  const double zStartUpstrIOC = -0.5*lengthMother + 1.0*CLHEP::mm+zOffset; // 0.5 mm clearance
  const double radOuterUpstIO = 50.0*CLHEP::mm + ICdz; // Drawing F10068456
  const double deltaRUpstIO = 25.0*CLHEP::mm;
  const double radInnerUpstIO = radOuterUpstIO - deltaRUpstIO; // Drawing F10068456

  // Out is now defined by the most upstream surface segment of the IO
  const double radInnerInnerCyl = 43.0*CLHEP::mm;
  const double thickInner = 2.5*CLHEP::mm;
  //fThickICDRevisedHornA = thickInner; // For the magnetic field map

  // Outer conductor radii
  const double radInnerOC = 220.5*CLHEP::mm; 
  const double radOuterOC = (radInnerOC + 16.0)*CLHEP::mm;

  std::vector<double> zTmps(30, 0.); std::vector<double> rTmps(30, 0.); // more room for later
  G4ThreeVector zeroC(0., 0., 0.);

  G4Material *myAlumIC = G4Material::GetMaterial(fHorn1InnerCondMat.c_str());
  G4Material *myAlumOC = G4Material::GetMaterial(fHorn1AllCondMat.c_str());

  if (fHorn1UseUpCone) {

    // Use cone for upstream endcap
    LOG_INFO<<"Using cone for HornA upstream endcap with tangent radius r_ic = "
	    <<startRVertIOC<<" mm and cone apex z0 = "<<ICdz<<" mm";

    // Radial distance from inner cylinder section
    const double deltaRVertIOC = startRVertIOC - radInnerInnerCyl;

    // Tangent of inside cone surface of inner conductor
    const double coneL1 = radOuterUpstIO;
    const double tanPhi1 = deltaRVertIOC/coneL1;
    // Tangent of outside cone surface of inner conductor
    const double coneL2 = coneL1 - deltaRUpstIO;
    const double tanPhi2 = (deltaRVertIOC - thickInner)/coneL2;

    const size_t nSegUpstrIO = size_t (coneL1/deltaRUpstIO);
    //std::cout<<"nSegUpstrIO = "<<nSegUpstrIO<<std::endl;

    // Cone section deltaZ and deltaR lengths
    const double dzCone = deltaRUpstIO;
    const double dR1Cone = dzCone*tanPhi1;
    const double dR2Cone = dzCone*tanPhi2;

    // Add polycone points
    fZCoordCDRevisedHornA.resize(nSegUpstrIO);
    fRInCoordCDRevisedHornA.resize(nSegUpstrIO);
    fRMaxHornA.resize(nSegUpstrIO);

    for (size_t kZ = 0; kZ != nSegUpstrIO; kZ++ ) {

      std::ostringstream aNStrStr; aNStrStr << fInstanceName << "ICUpstrIOSect"<<kZ;
      std::string aNStr(aNStrStr.str());

      zTmps[0] = zStartUpstrIOC + dzCone*kZ;
      zTmps[1] = zTmps[0] + dzCone;
      zTmps[2] = zTmps[1];
      zTmps[3] = zTmps[0];

      size_t jZ = nSegUpstrIO - kZ;
      rTmps[0] = radInnerInnerCyl + dR1Cone*jZ;
      rTmps[1] = rTmps[0] - dR1Cone;
      rTmps[3] = radInnerInnerCyl + thickInner + dR2Cone*jZ;
      rTmps[2] = rTmps[3] - dR2Cone;

      if (kZ == 0) {rTmps[3] = rTmps[0];}

      G4GenericPolycone *aVolGP = new G4GenericPolycone(aNStr, 0.0, 360.0*CLHEP::degree, 4, &rTmps[0], &zTmps[0]);
      G4LogicalVolume *aVolG = new G4LogicalVolume(aVolGP, myAlumIC, aNStr);
      new G4PVPlacement(ApplyMisalignment((G4RotationMatrix *) 0, zeroC), 
			aVolG, aNStr + std::string("_P"),
			fTopLV, false, 1, true);

      // Inner conductor r,z surface points
      fRInCoordCDRevisedHornA[kZ] = rTmps[2];
      fZCoordCDRevisedHornA[kZ] = zTmps[2];
      fRMaxHornA[kZ] = radOuterOC;
    }
    
  } else {

    // Use original upstream endcap curvature: r_ic = 9.4 cm, z0 = 0 cm
    const size_t nSegUpstrIO = 6;
    const size_t nSegUpstrIOBy2 = nSegUpstrIO/2;
    fZCoordCDRevisedHornA.resize(nSegUpstrIOBy2);
    fRInCoordCDRevisedHornA.resize(nSegUpstrIOBy2);
    fRMaxHornA.resize(nSegUpstrIOBy2);
 
    const double deltaPhiUpstrIO = M_PI/(2.0*nSegUpstrIO);

    for (size_t kPhi = 0; kPhi != nSegUpstrIO; kPhi++ ) {

      std::ostringstream aNStrStr; aNStrStr << fInstanceName;
      if (kPhi < nSegUpstrIO/2)
	aNStrStr<<"IC";
      else
	aNStrStr<<"OC";
      aNStrStr<<"UpstrIOSect"<<kPhi;
      std::string aNStr(aNStrStr.str());
      const double phi0 = kPhi*deltaPhiUpstrIO + 1.0e-4;
      const double phi1 = (kPhi+1)*deltaPhiUpstrIO - 1.0e-4;

      zTmps[0] = zStartUpstrIOC + radOuterUpstIO - radOuterUpstIO*std::sin(phi1);
      zTmps[1] = zStartUpstrIOC + radOuterUpstIO  - radOuterUpstIO*std::sin(phi0);
      zTmps[2] = zStartUpstrIOC + radOuterUpstIO  - radInnerUpstIO*std::sin(phi0);
      zTmps[3] = zStartUpstrIOC + radOuterUpstIO  - radInnerUpstIO*std::sin(phi1);
      rTmps[0] = radInnerInnerCyl + radOuterUpstIO - radOuterUpstIO*std::cos(phi1);
      rTmps[1] = radInnerInnerCyl + radOuterUpstIO - radOuterUpstIO*std::cos(phi0);
      rTmps[2] = radInnerInnerCyl + thickInner + radInnerUpstIO - radInnerUpstIO*std::cos(phi0);
      rTmps[3] = radInnerInnerCyl + thickInner + radInnerUpstIO - radInnerUpstIO*std::cos(phi1);

      if (kPhi == nSegUpstrIO-1) {rTmps[3] = radInnerInnerCyl + 51.*CLHEP::mm - 0.25*CLHEP::mm;}

      G4GenericPolycone *aVolGP = new G4GenericPolycone(aNStr, 0.0, 360.0*CLHEP::degree, 4, 
							&rTmps[0], &zTmps[0]);
      G4LogicalVolume *aVolG = new G4LogicalVolume(aVolGP, myAlumIC, aNStr);
      new G4PVPlacement(ApplyMisalignment((G4RotationMatrix *) 0, zeroC),
			aVolG, aNStr + std::string("_P"),
			fTopLV, false, 1, true);
      if (kPhi < nSegUpstrIO/2) {
	fRInCoordCDRevisedHornA[nSegUpstrIOBy2 - 1 - kPhi] = rTmps[1];
	fZCoordCDRevisedHornA[nSegUpstrIOBy2 - 1 - kPhi] = zTmps[1]; // with respect to start of the mother volume  
	fRMaxHornA[nSegUpstrIOBy2 - 1 - kPhi] = radOuterOC;
      }
    }					
  }

  //
  // For sake of completenes, althought it should not matter, install the thick (25. ) piece of the IC the connects 
  // to the upstream Current Equalizer section. 
  //
  // ZP: Make it 1in thick (Cory's email Jan 2019) 
  G4String aNStrTmp0(fInstanceName+"FlangeUpstr");
  const double radOutOuterCondInner = 220.*CLHEP::mm ; // in reality, a bit smaller, but it does not matter 
  // Ustream of the target. 
  G4Tubs* aVolICBulk = new G4Tubs(aNStrTmp0, startRVertIOC, radOutOuterCondInner - 1.0*CLHEP::mm,
				  1.*in/2., 0.0, 360.0*CLHEP::degree);
  G4LogicalVolume *aVolICBulkG = new G4LogicalVolume(aVolICBulk, myAlumIC, aNStrTmp0);
  G4ThreeVector posTmp0(0., 0., zStartUpstrIOC + 0.5*in);
  checkPivotFlangeZ(aNStrTmp0, posTmp0[2], zFlangeUpstr);
  new G4PVPlacement(ApplyMisalignment((G4RotationMatrix *) 0, posTmp0),
		    aVolICBulkG, aNStrTmp0 + std::string("_P"),
		    fTopLV, false, 1, true);
  // 
  // The Inner cylindrical section around the target. 
  //
  const double lengthICCyl = 1170.0*CLHEP::mm - 0.005*CLHEP::mm - ICdz;
  const double radInnerOuter = radInnerInnerCyl + thickInner;
  G4String aNStrTmp(fInstanceName+"ICCyl"); 
  const double zZeroLocalCoord = zStartUpstrIOC + radOuterUpstIO + 0.1*CLHEP::mm;
  LOG_DEBUG<<"zZeroLocalCoord "<<zZeroLocalCoord<<" zStartUpstrIOC "<<zStartUpstrIOC;
  G4Tubs* aVolIC0GT = new G4Tubs(aNStrTmp,  
				 radInnerInnerCyl, radInnerOuter, 0.5*lengthICCyl, 0.0, 360.0*CLHEP::degree); 
  G4LogicalVolume *aVolIC0G = new G4LogicalVolume(aVolIC0GT, myAlumIC, aNStrTmp);
  G4ThreeVector posTmp(0., 0., zZeroLocalCoord + 0.5*lengthICCyl);
  new G4PVPlacement(ApplyMisalignment((G4RotationMatrix *) 0, posTmp),
		    aVolIC0G, aNStrTmp + std::string("_P"),
		    fTopLV, false, 1, true);
  fZCoordCDRevisedHornA.push_back(posTmp[2] - 0.5*lengthICCyl);
  fRInCoordCDRevisedHornA.push_back(radInnerInnerCyl);
  fRMaxHornA.push_back(radOuterOC);
  // 
  // The Inner concical section around the target, so-called tapered section
  //
  //Update using Cory's drawing (email sent to Laura and Zarko, January 2019)
  //split the tapered section into two parts, taper to thicker bell

  const double thickInnerIC1 = thickInner; // From measurement tool. Difference of Outer/Ineer radius. 
  zTmps[0] = zZeroLocalCoord + lengthICCyl + 0.002*CLHEP::mm;
  rTmps[0] = radInnerInnerCyl;
  //const double lengthTaperedIC1 = 992.3*CLHEP::mm; // Minor correction, August 12 2016.., from 56 to this  
  const double lengthTaperedIC1_1 = 992.3*CLHEP::mm-1.75*in; //remove last part of the cone and make new volume for this 
  rTmps[1] = 33*CLHEP::mm;
  aNStrTmp = std::string(fInstanceName+"ICTaper_1");
  G4Cons* aVolIC1GCon_1 = 
    new G4Cons(aNStrTmp, rTmps[0], rTmps[0]+thickInnerIC1,
	       rTmps[1], rTmps[1]+thickInnerIC1, 0.5*lengthTaperedIC1_1, 
	       0.0, 360.0*CLHEP::degree);  
  G4LogicalVolume *aVolIC1G_1 = new G4LogicalVolume(aVolIC1GCon_1, myAlumIC, aNStrTmp);
  posTmp[2] = zZeroLocalCoord + lengthICCyl + 0.5*lengthTaperedIC1_1 + 0.002*CLHEP::mm;
  //const double zEndICTapered_1 = posTmp[2] + 0.5*lengthTaperedIC1_1 + 0.002*CLHEP::mm;
  new G4PVPlacement(ApplyMisalignment((G4RotationMatrix *) 0, posTmp),
		    aVolIC1G_1, aNStrTmp + std::string("_P"),
		    fTopLV, false, 1, true);    
  fZCoordCDRevisedHornA.push_back(posTmp[2] - 0.5*lengthTaperedIC1_1);
  fRInCoordCDRevisedHornA.push_back(rTmps[0]);					
  fRMaxHornA.push_back(radOuterOC);

  //adding second segment (1.75in long)
  const double thickInnerIC1_2 = 0.354*in; // Cory's drawing
  zTmps[0] = zZeroLocalCoord + lengthICCyl + 0.002*CLHEP::mm+lengthTaperedIC1_1;
  rTmps[0] = rTmps[1];
  //const double lengthTaperedIC1 = 992.3*CLHEP::mm; // Minor correction, August 12 2016.., from 56 to this  
  const double lengthTaperedIC1_2 = 1.75*in; //remove last part of the cone and make new volume for this 
  rTmps[1] = rTmps[0];
  aNStrTmp = std::string(fInstanceName+"ICTaper_2");
  G4Cons* aVolIC1GCon_2 = 
    new G4Cons(aNStrTmp, rTmps[0], rTmps[0]+thickInnerIC1,
	       rTmps[1], rTmps[1]+thickInnerIC1_2, 0.5*lengthTaperedIC1_2, 
	       0.0, 360.0*CLHEP::degree);  
  G4LogicalVolume *aVolIC1G_2 = new G4LogicalVolume(aVolIC1GCon_2, myAlumIC, aNStrTmp);
  posTmp[2] = zZeroLocalCoord + lengthICCyl + lengthTaperedIC1_1 + 0.5*lengthTaperedIC1_2 + 0.002*CLHEP::mm;
  const double zEndICTapered_2 = posTmp[2] + 0.5*lengthTaperedIC1_2 + 0.002*CLHEP::mm;
  new G4PVPlacement(ApplyMisalignment((G4RotationMatrix *) 0, posTmp),
		    aVolIC1G_2, aNStrTmp + std::string("_P"),
		    fTopLV, false, 1, true);    
  fZCoordCDRevisedHornA.push_back(posTmp[2] - 0.5*lengthTaperedIC1_2);
  fRInCoordCDRevisedHornA.push_back(rTmps[0]);					
  fRMaxHornA.push_back(radOuterOC);

  //
  // A holding ring, presumably for the spider support.  Spider support itself not included
  //
  const double lengthRingSpiderSuppIC = 20.0*CLHEP::mm;
  const double radRingSpiderSuppICInner = radInnerInnerCyl + thickInner + 0.010*CLHEP::mm;
  const double radRingSpiderSuppICOuter = 52.5; // drawing/part 10068382
  aNStrTmp = std::string(fInstanceName+"RingSuppIC0"); //ZP::I'll reserve fInstanceName+"IC" at begining only for pieces relevant for R/Z extraction
  G4Tubs* aVolIC0SGT = new G4Tubs(aNStrTmp, radRingSpiderSuppICInner,radRingSpiderSuppICOuter,
				  0.5*lengthRingSpiderSuppIC, 0.0, 360.0*CLHEP::degree); 
  G4LogicalVolume *aVolIC0SG = new G4LogicalVolume(aVolIC0SGT, myAlumIC, aNStrTmp);
  posTmp[2] = zZeroLocalCoord + (1170.0 - 85.5)*CLHEP::mm - ICdz; // taken with the measurement tool
  const double zSpiderSupport = posTmp[2];
  const double zEndOfWaterLayer = posTmp[2] - lengthRingSpiderSuppIC/2.0 - 1.0*CLHEP::mm;
  new G4PVPlacement(ApplyMisalignment((G4RotationMatrix *) 0, posTmp),
		    aVolIC0SG, aNStrTmp + std::string("_P"),
		    fTopLV, false, 1, true);
  //
  // The weldings... 
  //
  const double lengthWeldIC0toIC1 = 23.3*CLHEP::mm; // Took 2/3 of the smooth transition. 
  const double radRingWeldIC0toICInner = radInnerInnerCyl  + thickInner + 0.010*CLHEP::mm; 
  const double radRingWeldIC0toICOuter = radRingWeldIC0toICInner + 1.25*CLHEP::mm; // Approximate guess. 
  // We place the weld on top of the water layer.. Unphysical, evidently, but not a big mistake.. 
  aNStrTmp = std::string(fInstanceName+"WeldIC0toIC1"); 
  G4Tubs* aVolIC0WGT = new G4Tubs(aNStrTmp, radRingWeldIC0toICInner, radRingWeldIC0toICOuter,
				  0.5*lengthWeldIC0toIC1, 0.0, 360.0*CLHEP::degree); 
  G4LogicalVolume *aVolIC0WG = new G4LogicalVolume(aVolIC0WGT, myAlumIC, aNStrTmp);
  posTmp[2] = zZeroLocalCoord + (1170.0 - 30.0)*CLHEP::mm - ICdz; // Measurement tool
  new G4PVPlacement(ApplyMisalignment((G4RotationMatrix *) 0, posTmp),
		    aVolIC0WG, aNStrTmp + std::string("_P"),
		    fTopLV, false, 1, true);
  // 
  // The I/O transition, downstream.  same method as for the upstream. 
  //
  //Using Cory's drawings (email to Zarko & Laura January 2019)
  const double radInnerDownstrtIO = (3.401-0.354)*in; 
  const double phiStartInnerDownstrtIO = 0.001*M_PI/180.; 
  const double yCenterDownstrtIO = 4.7*in;
  const double radOuterDownstrtIO = 3.401*in; 
  const double zCenterDownstrtIO = zEndICTapered_2 + 0.025*CLHEP::mm;

  // Vector to keep track of outer radii
  std::vector<double> outerIORadVect;
  const size_t nSegDownstrIO = 20;
  const size_t nSegDownstrIOBy2 = nSegDownstrIO/2;
  const double deltaPhiDownstrIO = (M_PI - phiStartInnerDownstrtIO)/nSegDownstrIO;
  // This section is physically bigger, and is much more exposed to pion than the upstream one, make it more 
  for (size_t kPhi = 0; kPhi != nSegDownstrIO; kPhi++ ) {
    std::ostringstream aNStrStr; aNStrStr << fInstanceName;
    if (kPhi < nSegDownstrIOBy2)
      aNStrStr << "ICDownstrIOSect" << kPhi;
    else
      aNStrStr << "OCDownstrIOSect" << kPhi;
    std::string aNStr(aNStrStr.str());
    const double phi0 = phiStartInnerDownstrtIO + kPhi*deltaPhiDownstrIO + 1.0e-5;
    const double phi1 = phi0 + deltaPhiDownstrIO - 2.0e-5;
    zTmps[0] = zCenterDownstrtIO + radInnerDownstrtIO*std::sin(phi0);
    zTmps[1] = zCenterDownstrtIO + radOuterDownstrtIO*std::sin(phi0);
    zTmps[2] = zCenterDownstrtIO + radOuterDownstrtIO*std::sin(phi1);
    zTmps[3] = zCenterDownstrtIO + radInnerDownstrtIO*std::sin(phi1);
    rTmps[0] = yCenterDownstrtIO - radInnerDownstrtIO*std::cos(phi0);
    rTmps[1] = yCenterDownstrtIO - radOuterDownstrtIO*std::cos(phi0);
    rTmps[2] = yCenterDownstrtIO - radOuterDownstrtIO*std::cos(phi1);
    rTmps[3] = yCenterDownstrtIO - radInnerDownstrtIO*std::cos(phi1);
    LOG_DEBUG<<" At kPhi "<<kPhi<<"  Phi0 "<<phi0<<"  Phi1 "<<phi1<<" rZVector ";
    for (size_t kk=0; kk != 4; kk++) {
      LOG_DEBUG<<"r = "<<rTmps[kk]<<", z = "<<zTmps[kk];
    }
    if (!installDownstreamIOTransition) continue; 
    G4GenericPolycone *aVolGP = new G4GenericPolycone(aNStr, 0.0, 360.0*CLHEP::degree, 4, &rTmps[0], &zTmps[0]);
    G4LogicalVolume *aVolG = new G4LogicalVolume(aVolGP, myAlumIC, aNStr);
    LOG_DEBUG<<"Volume for volume "<<aNStr<<" is "<<aVolG->GetSolid()->GetCubicVolume()
	     <<" at  Y = "<<0.25*(rTmps[0] + rTmps[1] + rTmps[2] + rTmps[3]);
    new G4PVPlacement(ApplyMisalignment((G4RotationMatrix *) 0, zeroC),
		      aVolG, aNStr + std::string("_P"),
		      fTopLV, false, 1, true);
    if (kPhi < nSegDownstrIOBy2) {
      fRInCoordCDRevisedHornA.push_back(rTmps[1]);
      fZCoordCDRevisedHornA.push_back(zTmps[0]); // with respect to the beginning of the mother volume
    } else {
      outerIORadVect.push_back(rTmps[2]);
    }			
  } // kPhi loop
    // Set field outer radius limits
  for (size_t kPhi = 0; kPhi < nSegDownstrIOBy2; kPhi++) {
    const double radVal = outerIORadVect[nSegDownstrIOBy2 - kPhi - 1];
    fRMaxHornA.push_back(radVal);
  }
 
  // 
  // The flanges only downstream,  We also skip the Current Equalizer sections located upstream of the start 
  // of the target. 
  //
  // This is the connecting flange, OC to IOC, part of OC  		      
  const double radOuterFlangesDownstr = 259.22*CLHEP::mm; //Using Cory's drawing F10110561 
  //const double radOuterFlangesDownstr = 274.5*CLHEP::mm; // 254 on the drawing. But, 
  // discussion on Oct 13 beam meeting, it was suggest to enlarge the end, such that we 
  // make a small "tub" to facilitate the water flow, and move the tub drain to larger 
  // radius.  To be revisited when we have the final design. // 
  const double radInnerFlangesDownstrU = (220.52 + 0.25) *CLHEP::mm; // with 250 micron clearance. 
  const double thickFlangesDownstrU = 34.0*CLHEP::mm; 
  posTmp[2] = zCenterDownstrtIO  -58.0*CLHEP::mm + 0.5*thickFlangesDownstrU - 0.02*CLHEP::mm;
  LOG_DEBUG<<" Z Position LBNFConceptHornAFlangeDownstrU "<<posTmp[2]
	   <<" Thickness "<<thickFlangesDownstrU;
  const double zCoordEndOCFlangeU = posTmp[2] + 0.5*thickFlangesDownstrU + 0.025*CLHEP::mm;
  aNStrTmp = std::string(fInstanceName+"OCFlangeDwnstrU");
  if (installDownstreamIOTransition) { 
    G4Tubs *aVolGPFDU = new G4Tubs(aNStrTmp, radInnerFlangesDownstrU, radOuterFlangesDownstr,
				   0.5*thickFlangesDownstrU, 0.0, 360.0*CLHEP::degree);
    G4LogicalVolume *aVolGFDU = new G4LogicalVolume(aVolGPFDU, myAlumIC, aNStrTmp);
    new G4PVPlacement(ApplyMisalignment((G4RotationMatrix *) 0, posTmp),
		      aVolGFDU, aNStrTmp + std::string("_P"),
		      fTopLV, false, 1, true);
  }
  //Using Cory's drawings (email to Zarko & Laura January 2019)
  // const double radInnerFlangesDownstrD = 35*CLHEP::mm + 2.0*radInnerDownstrtIO; 
  const double radInnerFlangesDownstrD = 4.7*in+radInnerDownstrtIO;

  const double thickFlangesDownstrD = (58.4 - 34.0 - 2.50)*CLHEP::mm; // 2500 micron clearance. With measurement tool 
  posTmp[2] = zCoordEndOCFlangeU +  0.5*thickFlangesDownstrD - 0.025*CLHEP::mm;
  aNStrTmp = std::string(fInstanceName+"OCFlangeDwnstrD");
  checkPivotFlangeZ(aNStrTmp, posTmp[2], zOCFlangeDwnstrD);
  if (installDownstreamIOTransition) { 
    G4Tubs *aVolGPFDD = new G4Tubs(aNStrTmp, radInnerFlangesDownstrD, radOuterFlangesDownstr,
				   0.5*thickFlangesDownstrD, 0.0, 360.0*CLHEP::degree);
    G4LogicalVolume *aVolGFDD = new G4LogicalVolume(aVolGPFDD, myAlumIC, aNStrTmp);
    new G4PVPlacement(ApplyMisalignment((G4RotationMatrix *) 0, posTmp),
		      aVolGFDD, aNStrTmp + std::string("_P"),
		      fTopLV, false, 1, true);
  }
  //
  // We now install the Outer conductor. Start with it's upstream flange. 
  // Which we skip.. We just start the outer conductor flush with the upstream IOC 
  //
  //
  // The main body of OC 
  //
  //ZP: change lenthOC and posTmp[2] so it goes over the IO region (Cory's email Jan 2019)
  //add/subtract 2*in (geometry actually had a block 50mm thick)
  const double lengthOC = (2104.  - 0.5)*CLHEP::mm+50*CLHEP::mm; // with the measurement tool.. 
  // From the Z = start of the IC down to the start of LBNFConceptHornAFlangeDwnstrU
  //const double radOuterOC = (220.5 + 16)*CLHEP::mm;
  //const double radInnerOC = 220.5*CLHEP::mm; 
  posTmp[2] = zZeroLocalCoord - ICdz + 0.5*lengthOC + 0.1*CLHEP::mm - 50.0*CLHEP::mm; // Correct for ICdz offset
  aNStrTmp = std::string(fInstanceName+"OC"); 
  if (installOuterConductor) { 
    G4Tubs* aVolOCG = new G4Tubs(aNStrTmp, radInnerOC, radOuterOC, 
				 0.5*lengthOC, 0.0, 360.0*CLHEP::degree); 
    G4LogicalVolume *aVolOCGL = new G4LogicalVolume(aVolOCG, myAlumOC, aNStrTmp);
    new G4PVPlacement(ApplyMisalignment((G4RotationMatrix *) 0, posTmp),
		      aVolOCGL, aNStrTmp + std::string("_P"),
		      fTopLV, false, 1, true);
  }
  // 
  // The downstream Flange.Donw above !.  						
  //    						
  //
  // The spider support. Borrowed code from NuMI/LBNE, written 3 years ago or so..  
  // 
  // The ring is already defined above. 
  //The connecting piece ring to the hangers.. There are three of them, at 120 degrees from each other. 
  //
  // Optiminally, skip the spider support for study of the phi symmetry breaking terms in the magnetic field
  // This speider support is intrinsically phy asymmetric, so, we skip it to study poins/neutrino distribution 
  // due to the presence of magnetic defect. 
  //
  // P.L. June 19 2017. 
  // 
  bool installSpiderSupport = true;
  if (installSpiderSupport) { 
  
    const std::string nameStrH(fInstanceName+"SpSupp");
    G4String nameStr2(nameStrH); nameStr2 += G4String("Riser");
    const double heightRiser = 0.333*in - 0.020*CLHEP::mm;
    const double widthH = 1.5*in; // See drawing 8875.112-MD 363115
    const double thickH = 0.184*2*in; 
    G4Box *aBoxRiser = new G4Box(nameStr2, widthH/2., heightRiser/2.0, thickH/2.0);  
    G4LogicalVolume *pCurrentRiser = 
      new G4LogicalVolume(aBoxRiser, myAlumOC, nameStr2);
    
    G4String nameStr3(nameStrH); nameStr3 += G4String("Hanger");
    const double heightH = radInnerOC - radRingSpiderSuppICOuter - 1.0*CLHEP::mm - heightRiser;
    const double widthH2 = 1.0*in; // 363115 Note: we collapsed both hanger along the horizontal, transverse 
    // direction. 
    const double thickH2 = 0.031*in; 
    G4Box *aBoxHanger = new G4Box(nameStr3, widthH2/2., heightH/2.0, thickH2/2.0);  
    G4LogicalVolume *pCurrentHanger = 
      new G4LogicalVolume(aBoxHanger, myAlumOC, nameStr3);
  
    posTmp[2] = zSpiderSupport;
    for (int iRot=0; iRot != 3; iRot++) {
      std::ostringstream rnStrStr; rnStrStr << "_" << (iRot+1);
      G4String rnStr(rnStrStr.str());
      // Same Z position as above... 
      G4RotationMatrix * rMatPr = 0;
      if (iRot == 1) {
	rMatPr = new G4RotationMatrix; 
	rMatPr->rotateZ(2.0*M_PI/3.);
      } else if (iRot == 2) {
	rMatPr = new G4RotationMatrix; 
        rMatPr->rotateZ(-2.0*M_PI/3.);
      }
     
      const double dHRiser = radRingSpiderSuppICOuter + 0.010*CLHEP::mm + heightRiser/2.;
      posTmp[0] = 0.;  posTmp[1] = dHRiser;
      if (iRot != 0) {
        posTmp[0] = dHRiser*rMatPr->xy();
        posTmp[1] = dHRiser*rMatPr->yy();
      }
      if (iRot == 0) { 
	new G4PVPlacement(ApplyMisalignment(rMatPr, posTmp), pCurrentRiser, nameStr2 + std::string("_P") + rnStr, 
			  fTopLV, false, iRot, fCheckVolumeOverLapWC);
      } else {
	new G4PVPlacement(ApplyMisalignment(G4Transform3D(*rMatPr, posTmp)), pCurrentRiser, nameStr2 + std::string("_P") + rnStr, 
			  fTopLV, false, iRot, true);
      }
      // Now the hanger it self 
    
      const double dHHanger = radRingSpiderSuppICOuter + 0.010*CLHEP::mm + 0.5*CLHEP::mm + heightRiser + heightH/2.;
      posTmp[0] = 0.;  posTmp[1] = dHHanger;
      if (iRot != 0) {
        posTmp[0] = dHHanger*rMatPr->xy();
        posTmp[1] = dHHanger*rMatPr->yy();
      }
      // Same Z position as above... 
      if (iRot == 0) { 
	new G4PVPlacement(ApplyMisalignment(rMatPr, posTmp), pCurrentHanger, nameStr3 + std::string("_P") + rnStr, 
			  fTopLV, false, iRot, fCheckVolumeOverLapWC);    
      } else {
	new G4PVPlacement(ApplyMisalignment(G4Transform3D(*rMatPr, posTmp)), pCurrentHanger, nameStr3 + std::string("_P") + rnStr, 
			  fTopLV, false, iRot, true);
      } 
    } // on the 120 degree symmetry point.
    //
  }
  // 
  // Finally, the water layer..
  //
  if (fWaterLayerThickInHorns > 1.0e-6) {
    
    // 
    // On the Inner cylindrical section around the target. 
    //
    G4Material *myWater = G4Material::GetMaterial("Water");

    const double lengthICCylW = zEndOfWaterLayer - zZeroLocalCoord;
    const double radWaterInnerCyl = radInnerInnerCyl + thickInner + 0.025*CLHEP::mm;
    const double radWaterOuter = radWaterInnerCyl + fWaterLayerThickInHorns;
    G4String aNStrTmpW0(fInstanceName+"CylWaterIC"); 
    G4Tubs* aVolIC0GWT = new G4Tubs(aNStrTmpW0,  
				    radWaterInnerCyl, radWaterOuter, 0.5*lengthICCylW, 0.0, 360.0*CLHEP::degree); 
    G4LogicalVolume *aVolIC0GW = new G4LogicalVolume(aVolIC0GWT, myWater, aNStrTmpW0);
    G4ThreeVector posTmpW(0., 0., zZeroLocalCoord + 0.5*lengthICCylW);
    new G4PVPlacement(ApplyMisalignment((G4RotationMatrix *) 0, posTmpW), aVolIC0GW, aNStrTmpW0 + std::string("_P"),
		      fTopLV, false, 1, true);
    // 
    // We neglect the small segment between the end of the cylindrical section and 
    // the start of the tapered section.  
    //
    std::string aNStrTmpIC1W = G4String("LBNFConceptHornAICDTaperCL1Water"); 
    zTmps[0] = zZeroLocalCoord + lengthICCyl + 0.002*CLHEP::mm;
    rTmps[0] = radInnerInnerCyl + thickInner + 0.025*CLHEP::mm;
    rTmps[1] = 33*CLHEP::mm + thickInner + 0.025*CLHEP::mm;
    aNStrTmp = std::string(fInstanceName+"TaperWaterIC_1");
    G4Cons* aVolIC1GConW_1 = 
      new G4Cons(aNStrTmp, rTmps[0], rTmps[0]+fWaterLayerThickInHorns,
		 rTmps[1], rTmps[1]+fWaterLayerThickInHorns, 0.5*lengthTaperedIC1_1, 
		 0.0, 360.0*CLHEP::degree);  
    G4LogicalVolume *aVolIC1GW_1 = new G4LogicalVolume(aVolIC1GConW_1, myWater, aNStrTmp);
    G4ThreeVector posTmpW2_1 (0., 0., 
			      zZeroLocalCoord + lengthICCyl + 0.5*lengthTaperedIC1_1 + 0.002*CLHEP::mm);
    new G4PVPlacement(ApplyMisalignment((G4RotationMatrix *) 0, posTmpW2_1), aVolIC1GW_1, aNStrTmp + std::string("_P"),
		      fTopLV, false, 1, true);    
      
    //adding second water segment since we added an additional tapered cone
    //see Cory's drawing (email to Zarko and Laura on Jan 2019)
    zTmps[0] = zZeroLocalCoord + lengthICCyl + 0.002*CLHEP::mm+lengthTaperedIC1_1;
    rTmps[0] = rTmps[1];
    rTmps[1] = 33*CLHEP::mm + thickInnerIC1_2 + 0.025*CLHEP::mm;
    aNStrTmp = std::string(fInstanceName+"TaperWaterIC_2");
    G4Cons* aVolIC1GConW_2 = 
      new G4Cons(aNStrTmp, rTmps[0], rTmps[0]+fWaterLayerThickInHorns,
		 rTmps[1], rTmps[1]+fWaterLayerThickInHorns, 0.5*lengthTaperedIC1_2, 
		 0.0, 360.0*CLHEP::degree);  
    G4LogicalVolume *aVolIC1GW_2 = new G4LogicalVolume(aVolIC1GConW_2, myWater, aNStrTmp);
    G4ThreeVector posTmpW2_2 (0., 0., 
			      zZeroLocalCoord + lengthICCyl + lengthTaperedIC1_1 + 0.5*lengthTaperedIC1_2 + 0.002*CLHEP::mm);
    new G4PVPlacement(ApplyMisalignment((G4RotationMatrix *) 0, posTmpW2_2), aVolIC1GW_2, aNStrTmp + std::string("_P"),
		      fTopLV, false, 1, true);    
  }

  //
  // Check the exact R/Z coordinates...
  //
  for (size_t k=0; k != fZCoordCDRevisedHornA.size(); k++) fZCoordCDRevisedHornA[k] -= zShiftMotherCoords;
  //LOG_INFO<<" Dump of the R/Z map, accurate, for the magnetic field ";
  //for (size_t k=0; k != fZCoordCDRevisedHornA.size(); k++) {
  //  std::cerr << "  " << k << " " << fRInCoordCDRevisedHornA[k] << " " << fZCoordCDRevisedHornA[k]
  //	      << "  " << fRMaxHornA[k] << std::endl;
  //} 

}

void LBNFGeoStandardEngHornA::ConstructSDandField() {
  if (!fEnabled)
    return;
  
  fField = std::make_unique<LBNFMagFieldHorn>(fInstanceName);
  fFieldManager = std::make_unique<G4FieldManager>();
  fFieldManager->SetDetectorField(fField.get());
  fFieldManager->CreateChordFinder(fField.get());
 
  fTopLV->SetFieldManager(fFieldManager.get(), true);
}

// Makes this builder selectable from a macro as /LBNF/geo/addComponent StandardEngHornA HornA TargetHall
REGISTER_GEOMETRY_COMPONENT(LBNFGeoStandardEngHornA, "StandardEngHornA")
