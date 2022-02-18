#include "LBNEDetectorConstruction.hh"

#include "G4UIdirectory.hh"
#include "G4UIcmdWithAString.hh"
#include "G4UIcmdWithABool.hh"
#include "G4UIcmdWithAnInteger.hh"
#include "G4UIcmdWithADoubleAndUnit.hh"
#include "G4UIcmdWithoutParameter.hh"
#include "G4UnitsTable.hh"

#include "G4Material.hh"
#include "G4Box.hh"
#include "G4Tubs.hh"
#include "G4GenericPolycone.hh"
#include "G4Trap.hh"
#include "G4Cons.hh"
#include "G4Torus.hh"
#include "G4LogicalVolume.hh"
#include "G4ThreeVector.hh"
#include "G4PVPlacement.hh"
#include "G4SubtractionSolid.hh"
#include "G4UnionSolid.hh"
#include "G4VisAttributes.hh"
#include "globals.hh"
#include "G4Transform3D.hh"
#include "G4RotationMatrix.hh"
#include "G4PVReplica.hh"
#include "G4AssemblyVolume.hh"
#include "LBNEMagneticField.hh"
#include "G4PhysicalVolumeStore.hh"
#include "G4LogicalVolumeStore.hh"
#include "G4PVPlacement.hh"
#include "G4RegionStore.hh"
#include "G4SolidStore.hh"
#include "G4GeometryManager.hh"
#include "G4FieldManager.hh"

#include "LBNERunManager.hh"

#include "G4VisExtent.hh"
#include "LBNEPlacementMessenger.hh"
#include "LBNESurveyor.hh"

//---  Second file for geometry: the first one (LBNEVolumePlacements) was getting to long --// 

void LBNEVolumePlacements::PlaceFinalLBNFConceptHornA() {
    
    std::cerr << " LBNEVolumePlacements::PlaceFinalLBNFConceptHornA.. See Integration Drawing F10068454 " << std::endl;
    std::cerr << "   ........... start with upstream IO/layer.  " <<std::endl;
    fRInCoordCDRevisedHornA.clear();
    fZCoordCDRevisedHornA.clear();
    
    const bool installOuterConductor = true;
//    const bool installDownstreamOCFlange = true;
    const bool installDownstreamIOTransition = true;
    const bool installCurrentEqualizer = false;
    
    const double in = 25.4*CLHEP::mm;
    const LBNEVolumePlacementData *plDatMother = this->Find(G4String("LBNFConceptHornA"), "Horn1PolyM1", 
                  "LBNEVolumePlacements::PlaceFinalLBNFConceptHornA");
    G4LogicalVolume *volMother = plDatMother->fCurrent;
    const double lengthMother=plDatMother->fParams[2];
    const double zShiftMotherCoords = -0.5*lengthMother + fZShiftConceptHornAStartIC + 1.505*CLHEP::mm;
    std::cerr << " .....Mother Volume name " << volMother->GetName() 
              << "  zShiftMother " << zShiftMotherCoords << " lengthMother " <<  lengthMother << std::endl;

    // Define z of start of straight cylinder section from z = 0; only use for upstream cone shape
    const double ICdz = (fHorn1UseUpCone == true) ? fHorn1ICdz : 0.0;

    // Starting radius of the vertical inner/outer conductor interface
    const double startRVertIOC = (fHorn1UseUpCone == true) ? fHorn1StartRVertIOC : 94.0*CLHEP::mm;

    const double zStartUpstrIOC = -0.5*lengthMother + 1.0*CLHEP::mm; // 0.5 mm clearance
    const double radOuterUpstIO = 50.0*CLHEP::mm + ICdz; // Drawing F10068456
    const double deltaRUpstIO = 25.0*CLHEP::mm;
    const double radInnerUpstIO = radOuterUpstIO - deltaRUpstIO; // Drawing F10068456

    // Out is now defined by the most upstream surface segment of the IO
    const double radInnerInnerCyl = 43.0*CLHEP::mm;
    const double thickInner = 2.5*CLHEP::mm;
    fThickICDRevisedHornA = thickInner; // For the magnetic field map

    // Outer conductor radii
    const double radInnerOC = 220.5*CLHEP::mm; 
    const double radOuterOC = (radInnerOC + 16.0)*CLHEP::mm;

    std::vector<double> zTmps(30, 0.); std::vector<double> rTmps(30, 0.); // more room for later
    G4ThreeVector zeroC(0., 0., 0.);

    G4Material *myAlumIC = G4Material::GetMaterial(fHorn1InnerCondMat.c_str());
    G4Material *myAlumOC = G4Material::GetMaterial(fHorn1AllCondMat.c_str());

    if (fHorn1UseUpCone) {

	// Use cone for upstream endcap
	std::cout<<"Using cone for HornA upstream endcap with tangent radius r_ic = "
		 <<startRVertIOC<<" mm and cone apex z0 = "<<ICdz<< " mm"<<std::endl;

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

	    std::ostringstream aNStrStr; aNStrStr << "LBNFConceptHornAUpstrIOSect" << kZ; 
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

	    /*
	    std::cout << "UpstrIOC: zStart = " << zStartUpstrIOC << ", radOuter = " << radOuterUpstIO 
		      << ", radInner = " << radInnerUpstIO << ", innerCyl = " << radInnerInnerCyl << std::endl;

	    for (size_t kk = 0; kk != 4; kk++) {
		std::cout << "r = " << rTmps[kk]/CLHEP::mm << ", z = " << zTmps[kk]/CLHEP::mm << " mm " << std::endl;
	    }
	    */

	    G4GenericPolycone *aVolGP = new G4GenericPolycone(aNStr, 0.0, 360.0*CLHEP::degree, 4, &rTmps[0], &zTmps[0]);
	    G4LogicalVolume *aVolG = new G4LogicalVolume(aVolGP, myAlumIC, aNStr);
	    new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolG, aNStr + std::string("_P"),
			      volMother, false, 1, true);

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

	    std::ostringstream aNStrStr; aNStrStr << "LBNFConceptHornAUpstrIOSect" << kPhi; 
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
	    //      std::cerr << " At kPhi " << kPhi << "  Phi0 " << phi0 << "  Phi1 " << phi1 << " rZVector " << std::endl;
	    //      for (size_t kk=0; kk != 4; kk++) std::cerr << "     " << rTmps[kk] << "      " << 
	    //                                          zTmps[kk] << " " << std::endl;
	    if (kPhi == nSegUpstrIO-1) {rTmps[3] = radInnerInnerCyl + 51.*CLHEP::mm - 0.25*CLHEP::mm;}

	    G4GenericPolycone *aVolGP = new G4GenericPolycone(aNStr, 0.0, 360.0*CLHEP::degree, 4, 
							      &rTmps[0], &zTmps[0]);
	    G4LogicalVolume *aVolG = new G4LogicalVolume(aVolGP, myAlumIC, aNStr);
	    new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolG, aNStr + std::string("_P"),
			      volMother, false, 1, true);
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
    G4String aNStrTmp0("LBNFConceptHornAICFlangeUpstr");
    fHorn1IC.push_back(aNStrTmp0);    
    const double radOutOuterCondInner = 220.*CLHEP::mm ; // in reality, a bit smaller, but it does not matter 
    // Ustream of the target. 
    G4Tubs* aVolICBulk = new G4Tubs(aNStrTmp0, startRVertIOC, radOutOuterCondInner - 1.0*CLHEP::mm,
				    1.*in/2., 0.0, 360.0*CLHEP::degree);
    G4LogicalVolume *aVolICBulkG = new G4LogicalVolume(aVolICBulk, myAlumIC, aNStrTmp0);
    G4ThreeVector posTmp0(0., 0., zStartUpstrIOC + 0.5*in);
    new G4PVPlacement((G4RotationMatrix *) 0, posTmp0, aVolICBulkG, aNStrTmp0 + std::string("_P"),
                                                volMother, false, 1, true);
    // 
    // The Inner cylindrical section around the target. 
    //
    const double lengthICCyl = 1170.0*CLHEP::mm - 0.005*CLHEP::mm - ICdz;
    const double radInnerOuter = radInnerInnerCyl + thickInner;
    G4String aNStrTmp("LBNFConceptHornAICCyl"); 
    fHorn1IC.push_back(aNStrTmp);
    const double zZeroLocalCoord = zStartUpstrIOC + radOuterUpstIO + 0.1*CLHEP::mm;
//    std::cerr << " ............. zZeroLocalCoord " << zZeroLocalCoord << " zStartUpstrIOC " << zStartUpstrIOC << std::endl;
    G4Tubs* aVolIC0GT = new G4Tubs(aNStrTmp,  
                              radInnerInnerCyl, radInnerOuter, 0.5*lengthICCyl, 0.0, 360.0*CLHEP::degree); 
    G4LogicalVolume *aVolIC0G = new G4LogicalVolume(aVolIC0GT, myAlumIC, aNStrTmp);
    G4ThreeVector posTmp(0., 0., zZeroLocalCoord + 0.5*lengthICCyl);
    new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolIC0G, aNStrTmp + std::string("_P"),
                                                volMother, false, 1, true);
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
    aNStrTmp = std::string("LBNFConceptHornAICTaper_1");
    fHorn1IC.push_back(aNStrTmp);    
    G4Cons* aVolIC1GCon_1 = 
      new G4Cons(aNStrTmp, rTmps[0], rTmps[0]+thickInnerIC1,
                           rTmps[1], rTmps[1]+thickInnerIC1, 0.5*lengthTaperedIC1_1, 
			   0.0, 360.0*CLHEP::degree);  
    G4LogicalVolume *aVolIC1G_1 = new G4LogicalVolume(aVolIC1GCon_1, myAlumIC, aNStrTmp);
    posTmp[2] = zZeroLocalCoord + lengthICCyl + 0.5*lengthTaperedIC1_1 + 0.002*CLHEP::mm;
    //const double zEndICTapered_1 = posTmp[2] + 0.5*lengthTaperedIC1_1 + 0.002*CLHEP::mm;
    new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolIC1G_1, aNStrTmp + std::string("_P"),
                                                volMother, false, 1, true);    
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
    aNStrTmp = std::string("LBNFConceptHornAICTaper_2");
    fHorn1IC.push_back(aNStrTmp);    
    G4Cons* aVolIC1GCon_2 = 
      new G4Cons(aNStrTmp, rTmps[0], rTmps[0]+thickInnerIC1,
                           rTmps[1], rTmps[1]+thickInnerIC1_2, 0.5*lengthTaperedIC1_2, 
			   0.0, 360.0*CLHEP::degree);  
    G4LogicalVolume *aVolIC1G_2 = new G4LogicalVolume(aVolIC1GCon_2, myAlumIC, aNStrTmp);
    posTmp[2] = zZeroLocalCoord + lengthICCyl + lengthTaperedIC1_1 + 0.5*lengthTaperedIC1_2 + 0.002*CLHEP::mm;
    const double zEndICTapered_2 = posTmp[2] + 0.5*lengthTaperedIC1_2 + 0.002*CLHEP::mm;
    new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolIC1G_2, aNStrTmp + std::string("_P"),
                                                volMother, false, 1, true);    
    fZCoordCDRevisedHornA.push_back(posTmp[2] - 0.5*lengthTaperedIC1_2);
    fRInCoordCDRevisedHornA.push_back(rTmps[0]);					
    fRMaxHornA.push_back(radOuterOC);

//
// A holding ring, presumably for the spider support.  Spider support itself not included
//
    const double lengthRingSpiderSuppIC = 20.0*CLHEP::mm;
    const double radRingSpiderSuppICInner = radInnerInnerCyl + thickInner + 0.010*CLHEP::mm;
    const double radRingSpiderSuppICOuter = 52.5; // drawing/part 10068382
    aNStrTmp = std::string("LBNFConceptHornARingSuppIC0"); 
    fHorn1IC.push_back(aNStrTmp);    
    G4Tubs* aVolIC0SGT = new G4Tubs(aNStrTmp, radRingSpiderSuppICInner,radRingSpiderSuppICOuter,
                        0.5*lengthRingSpiderSuppIC, 0.0, 360.0*CLHEP::degree); 
    G4LogicalVolume *aVolIC0SG = new G4LogicalVolume(aVolIC0SGT, myAlumIC, aNStrTmp);
    posTmp[2] = zZeroLocalCoord + (1170.0 - 85.5)*CLHEP::mm - ICdz; // taken with the measurement tool
    const double zSpiderSupport = posTmp[2];
    const double zEndOfWaterLayer = posTmp[2] - lengthRingSpiderSuppIC/2.0 - 1.0*CLHEP::mm;
    new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolIC0SG, aNStrTmp + std::string("_P"),
                                                volMother, false, 1, true);
//
// The weldings... 
//
    const double lengthWeldIC0toIC1 = 23.3*CLHEP::mm; // Took 2/3 of the smooth transition. 
    const double radRingWeldIC0toICInner = radInnerInnerCyl  + thickInner + 0.010*CLHEP::mm; 
    const double radRingWeldIC0toICOuter = radRingWeldIC0toICInner + 1.25*CLHEP::mm; // Approximate guess. 
    // We place the weld on top of the water layer.. Unphysical, evidently, but not a big mistake.. 
    aNStrTmp = std::string("LBNFConceptHornAWeldIC0toIC1"); 
    fHorn1IC.push_back(aNStrTmp);     
    G4Tubs* aVolIC0WGT = new G4Tubs(aNStrTmp, radRingWeldIC0toICInner, radRingWeldIC0toICOuter,
                        0.5*lengthWeldIC0toIC1, 0.0, 360.0*CLHEP::degree); 
    G4LogicalVolume *aVolIC0WG = new G4LogicalVolume(aVolIC0WGT, myAlumIC, aNStrTmp);
    posTmp[2] = zZeroLocalCoord + (1170.0 - 30.0)*CLHEP::mm - ICdz; // Measurement tool 
    new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolIC0WG, aNStrTmp + std::string("_P"),
                                                volMother, false, 1, true);
// 
// The I/O transition, downstream.  same method as for the upstream. 
//
/* 
    const double radInnerDownstrtIO = 81*CLHEP::mm; // arc 3 od Sketch_000
    const double phiStartInnerDownstrtIO = 0.001*M_PI/180.; // Deduced from parameter p261 of Sketch_000 
    const double yCenterInnerDownstrtIO =  (35*CLHEP::mm + 
                                 radInnerDownstrtIO*std::cos(phiStartInnerDownstrtIO))*CLHEP::mm; 
    const double radOuterDownstrtIO = 86.2*CLHEP::mm; // arc 4 od Sketch_000. Check with Measurement tool .
    const double yCenterOuterDownstrtIO = (35*CLHEP::mm  + 
                                 radOuterDownstrtIO*std::cos(phiStartInnerDownstrtIO))*CLHEP::mm; 
    const double zCenterDownstrtIO = zEndICTapered + 0.025*CLHEP::mm;
*/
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
      std::ostringstream aNStrStr; aNStrStr << "LBNFConceptHornADownstrIOSect" << kPhi; 
      std::string aNStr(aNStrStr.str());
      fHorn1IC.push_back(aNStr);     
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
      std::cerr << " At kPhi " << kPhi << "  Phi0 " << phi0 << "  Phi1 " << phi1 << " rZVector " << std::endl;
      for (size_t kk=0; kk != 4; kk++) {
	  std::cerr << "r = " << rTmps[kk] << ", z = " << zTmps[kk] << std::endl;
      }
      if (!installDownstreamIOTransition) continue; 
      G4GenericPolycone *aVolGP = new G4GenericPolycone(aNStr, 0.0, 360.0*CLHEP::degree, 4, &rTmps[0], &zTmps[0]);
      G4LogicalVolume *aVolG = new G4LogicalVolume(aVolGP, myAlumIC, aNStr);
      std::cerr << " Volume for volume " << aNStr << " is " << aVolG->GetSolid()->GetCubicVolume()
                << " at  Y = " << 0.25*(rTmps[0] + rTmps[1] + rTmps[2] + rTmps[3]) << std::endl;
      new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolG, aNStr + std::string("_P"),
                                                volMother, false, 1, true);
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
    if (installCurrentEqualizer) {
      std::cerr 
       << " Located upstream of the start of the target, the Current qualizer sections are irrelevant" << std::endl;
       std::cerr << " So., not implemented yet.. " << std::endl;  
    }
    // This is the connecting flange, OC to IOC, part of OC  		      
    const double radOuterFlangesDownstr = 259.22*CLHEP::mm; //Using Cory's drawing F10110561 
    //const double radOuterFlangesDownstr = 274.5*CLHEP::mm; // 254 on the drawing. But, 
    // discussion on Oct 13 beam meeting, it was suggest to enlarge the end, such that we 
    // make a small "tub" to facilitate the water flow, and move the tub drain to larger 
    // radius.  To be revisited when we have the final design. // 
    const double radInnerFlangesDownstrU = (220.52 + 0.25) *CLHEP::mm; // with 250 micron clearance. 
    const double thickFlangesDownstrU = 34.0*CLHEP::mm; 
    posTmp[2] = zCenterDownstrtIO  -58.0*CLHEP::mm + 0.5*thickFlangesDownstrU - 0.02*CLHEP::mm;
    std::cerr << " Z Position LBNFConceptHornAFlangeDownstrU " << posTmp[2] 
              << " Thickness " << thickFlangesDownstrU << std::endl;
    const double zCoordEndOCFlangeU = posTmp[2] + 0.5*thickFlangesDownstrU + 0.025*CLHEP::mm;
    aNStrTmp = std::string("LBNFConceptHornAFlangeDwnstrU");
    if (installDownstreamIOTransition) { 
      G4Tubs *aVolGPFDU = new G4Tubs(aNStrTmp, radInnerFlangesDownstrU, radOuterFlangesDownstr,
                                     0.5*thickFlangesDownstrU, 0.0, 360.0*CLHEP::degree);
      G4LogicalVolume *aVolGFDU = new G4LogicalVolume(aVolGPFDU, myAlumIC, aNStrTmp);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolGFDU, aNStrTmp + std::string("_P"),
			volMother, false, 1, true);
    }
    //Using Cory's drawings (email to Zarko & Laura January 2019)
    // const double radInnerFlangesDownstrD = 35*CLHEP::mm + 2.0*radInnerDownstrtIO; 
    const double radInnerFlangesDownstrD = 4.7*in+radInnerDownstrtIO;

    const double thickFlangesDownstrD = (58.4 - 34.0 - 2.50)*CLHEP::mm; // 2500 micron clearance. With measurement tool 
    posTmp[2] = zCoordEndOCFlangeU +  0.5*thickFlangesDownstrD - 0.025*CLHEP::mm;
    aNStrTmp = std::string("LBNFConceptHornAFlangeDwnstrD");
    if (installDownstreamIOTransition) { 
      G4Tubs *aVolGPFDD = new G4Tubs(aNStrTmp, radInnerFlangesDownstrD, radOuterFlangesDownstr,
				     0.5*thickFlangesDownstrD, 0.0, 360.0*CLHEP::degree);
      G4LogicalVolume *aVolGFDD = new G4LogicalVolume(aVolGPFDD, myAlumIC, aNStrTmp);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolGFDD, aNStrTmp + std::string("_P"),
			volMother, false, 1, true);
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
    aNStrTmp = std::string("LBNFConceptHornAOC"); 
    if (installOuterConductor) { 
      G4Tubs* aVolOCG = new G4Tubs(aNStrTmp, radInnerOC, radOuterOC, 
                        0.5*lengthOC, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolOCGL = new G4LogicalVolume(aVolOCG, myAlumOC, aNStrTmp);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolOCGL, aNStrTmp + std::string("_P"),
                                                volMother, false, 1, true);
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
  
    const std::string nameStrH("LBNFConceptHornASpSupp");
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
         new G4PVPlacement(rMatPr, posTmp, pCurrentRiser, nameStr2 + std::string("_P") + rnStr, 
  		     volMother, false, iRot, fCheckVolumeOverLapWC);
      } else {
         new G4PVPlacement(G4Transform3D(*rMatPr, posTmp), pCurrentRiser, nameStr2 + std::string("_P") + rnStr, 
  		     volMother, false, iRot, true);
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
         new G4PVPlacement(rMatPr, posTmp, pCurrentHanger, nameStr3 + std::string("_P") + rnStr, 
  	 	     volMother, false, iRot, fCheckVolumeOverLapWC);    
       } else {
         new G4PVPlacement(G4Transform3D(*rMatPr, posTmp), pCurrentHanger, nameStr3 + std::string("_P") + rnStr, 
  		     volMother, false, iRot, true);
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
      G4String aNStrTmpW0("LBNFConceptHornAICCylWater"); 
      G4Tubs* aVolIC0GWT = new G4Tubs(aNStrTmpW0,  
                              radWaterInnerCyl, radWaterOuter, 0.5*lengthICCylW, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolIC0GW = new G4LogicalVolume(aVolIC0GWT, myWater, aNStrTmpW0);
      G4ThreeVector posTmpW(0., 0., zZeroLocalCoord + 0.5*lengthICCylW);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmpW, aVolIC0GW, aNStrTmpW0 + std::string("_P"),
                                                volMother, false, 1, true);
      // 
      // We neglect the small segment between the end of the cylindrical section and 
      // the start of the tapered section.  
      //
      G4VisAttributes* visAttributes = new G4VisAttributes(G4Colour(0.0,0.0,0.9)); 
      visAttributes->SetVisibility(true);
      std::string aNStrTmpIC1W = G4String("LBNFConceptHornAICDTaperCL1Water"); 
      zTmps[0] = zZeroLocalCoord + lengthICCyl + 0.002*CLHEP::mm;
      rTmps[0] = radInnerInnerCyl + thickInner + 0.025*CLHEP::mm;
      rTmps[1] = 33*CLHEP::mm + thickInner + 0.025*CLHEP::mm;
      aNStrTmp = std::string("LBNFConceptHornAICTaperWater_1");
      G4Cons* aVolIC1GConW_1 = 
      new G4Cons(aNStrTmp, rTmps[0], rTmps[0]+fWaterLayerThickInHorns,
                           rTmps[1], rTmps[1]+fWaterLayerThickInHorns, 0.5*lengthTaperedIC1_1, 
			   0.0, 360.0*CLHEP::degree);  
      G4LogicalVolume *aVolIC1GW_1 = new G4LogicalVolume(aVolIC1GConW_1, myWater, aNStrTmp);
      aVolIC1GW_1->SetVisAttributes(visAttributes);
      G4ThreeVector posTmpW2_1 (0., 0., 
                    zZeroLocalCoord + lengthICCyl + 0.5*lengthTaperedIC1_1 + 0.002*CLHEP::mm);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmpW2_1, aVolIC1GW_1, aNStrTmp + std::string("_P"),
                                                volMother, false, 1, true);    
      
      //adding second water segment since we added an additional tapered cone
      //see Cory's drawing (email to Zarko and Laura on Jan 2019)
      zTmps[0] = zZeroLocalCoord + lengthICCyl + 0.002*CLHEP::mm+lengthTaperedIC1_1;
      rTmps[0] = rTmps[1];
      rTmps[1] = 33*CLHEP::mm + thickInnerIC1_2 + 0.025*CLHEP::mm;
      aNStrTmp = std::string("LBNFConceptHornAICTaperWater_2");
      G4Cons* aVolIC1GConW_2 = 
      new G4Cons(aNStrTmp, rTmps[0], rTmps[0]+fWaterLayerThickInHorns,
                           rTmps[1], rTmps[1]+fWaterLayerThickInHorns, 0.5*lengthTaperedIC1_2, 
			   0.0, 360.0*CLHEP::degree);  
      G4LogicalVolume *aVolIC1GW_2 = new G4LogicalVolume(aVolIC1GConW_2, myWater, aNStrTmp);
      aVolIC1GW_2->SetVisAttributes(visAttributes);
      G4ThreeVector posTmpW2_2 (0., 0., 
		       zZeroLocalCoord + lengthICCyl + lengthTaperedIC1_1 + 0.5*lengthTaperedIC1_2 + 0.002*CLHEP::mm);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmpW2_2, aVolIC1GW_2, aNStrTmp + std::string("_P"),
                                                volMother, false, 1, true);    
    }
   //
   // Check the exact R/Z coordinates...
   //
   for (size_t k=0; k != fZCoordCDRevisedHornA.size(); k++) fZCoordCDRevisedHornA[k] -= zShiftMotherCoords;
   std::cerr << " Dump of the R/Z map, accurate, for the magnetic field " << std::endl; 
   for (size_t k=0; k != fZCoordCDRevisedHornA.size(); k++) {
     std::cerr << "  " << k << " " << fRInCoordCDRevisedHornA[k] << " " << fZCoordCDRevisedHornA[k]
	       << "  " << fRMaxHornA[k] << std::endl;
   } 
    std::cerr << "... Should be good to go...    " <<std::endl;
    return;
}
void LBNEVolumePlacements::PlaceFinalLBNFConceptTgtSupport() {
    
    if (!fInstallDownstTargetSupport) return;
    if (fUse1p2MWSmallTgt) return; // In case we want to go back the target with small cooling pipe. 
    std::cerr << " LBNEVolumePlacements::PlaceFinalLBNFConceptTgtSupport  " <<std::endl;
    const LBNEVolumePlacementData *plDatMother = this->Find(G4String("LBNFConceptTgtSupport"), 
                     "TargetHallAndHorn1", 
                  "LBNEVolumePlacements::PlaceFinalLBNFConceptTgtSupport");
    G4LogicalVolume *volMother = plDatMother->fCurrent;
//
// For now, only the 4 Titanium tubes brining cooled Helium.  
//
    const double lengthTitCTube = 275.0*CLHEP::mm;
    const double outerRadiusTitCTube = 5.0*CLHEP::mm;
    const double innerRadiusTitCTube = outerRadiusTitCTube - 0.5*CLHEP::mm;
    fRotTgtTitCTubeVert.rotateX(M_PI/2.);
    fRotTgtTitCTubeHor.rotateY(M_PI/2.);
    // to get the spring to touch the end of the old (not yet adapted to this conceptual design) NuMI target.  	
//    G4Material *myAlum = G4Material::GetMaterial("Aluminum");
    G4Material *myTitanium = G4Material::GetMaterial("Titanium");
    
    std::string aNStrExtTubeTmp = std::string("LBNFConceptHornATgtSupTitCTube");
    G4Tubs* aVolTgtSup1 = new G4Tubs(aNStrExtTubeTmp, innerRadiusTitCTube, outerRadiusTitCTube,  
                              0.5*lengthTitCTube, 0.0, 360.0*CLHEP::degree); 
    G4LogicalVolume *aVolTgtSup1L = new G4LogicalVolume(aVolTgtSup1, myTitanium, aNStrExtTubeTmp);
    
    const LBNEVolumePlacementData *plDatMotherHorn = this->Find(G4String("LBNFConceptHornATgtSupport"), "Horn1PolyM1", 
                  "LBNEVolumePlacements::PlaceFinalLBNFConceptHornA");
    const double lengthHornTotal = plDatMotherHorn->fParams[2];
    const double zPosTitCTube = lengthHornTotal + 0.1*CLHEP::mm - 360.0*CLHEP::mm; 
    // to be adjusted...Done with Geantino, 
    const double radTitCTubeCenter = 50.0*CLHEP::mm + 0.5*lengthTitCTube+0.25*CLHEP::mm;  

    G4ThreeVector posTitCTubeTop(0., radTitCTubeCenter , zPosTitCTube);    
    new G4PVPlacement(&fRotTgtTitCTubeVert, posTitCTubeTop, aVolTgtSup1L, aNStrExtTubeTmp + std::string("_PTop"),
                                                volMother, false, 1, true);
						
    G4ThreeVector posTitCTubeBottom(0., -radTitCTubeCenter , zPosTitCTube);    
    new G4PVPlacement(&fRotTgtTitCTubeVert, posTitCTubeBottom, aVolTgtSup1L, aNStrExtTubeTmp + std::string("_PBot"),
                                                volMother, false, 1, true);
						
    G4ThreeVector posTitCTubeLeft(-radTitCTubeCenter , 0., zPosTitCTube);    
    new G4PVPlacement(&fRotTgtTitCTubeHor, posTitCTubeLeft, aVolTgtSup1L, aNStrExtTubeTmp + std::string("_PLeft"),
                                                volMother, false, 1, true);
						
    G4ThreeVector posTitCTubeRight(radTitCTubeCenter, 0. , zPosTitCTube);    
    new G4PVPlacement(&fRotTgtTitCTubeHor, posTitCTubeRight, aVolTgtSup1L, aNStrExtTubeTmp + std::string("_PRight"),
                                                volMother, false, 1, true);						
}   

void LBNEVolumePlacements::PlaceFinalLBNFConceptHornB() {
    
    std::cout 
     << " LBNEVolumePlacements::PlaceFinalLBNFConceptHornB..Rev 2 Drawing F10071359... Start with upstream IO/layer.  " 
     << std::endl;
    fZCoordCDRevisedHornB.clear();
    fRInCoordCDRevisedHornB.clear();
    fRMaxHornB.clear();

    // Boolean for using the standardized Horn B engineering design
    bool sB = GetUseStandardEngHornB();
    std::cout<<"Using standardized Horn B?"<<(int)sB<<std::endl;
    
    const double in = 25.4*CLHEP::mm;
    const std::string header("LBNFConceptHornB");
    const LBNEVolumePlacementData *plDatMother = this->Find(header, "LBNFSimpleHorn2Container", 
                                             "LBNEVolumePlacements::PlaceFinalLBNFConceptHornB");
    G4LogicalVolume *volMother = plDatMother->fCurrent;
    const double lengthMother = plDatMother->fParams[2];
    const double zShiftMotherCoords = 0.005*CLHEP::mm; // We have little room in this case.. 
    const size_t nSegUpstrIO = 20;
    const double radInnerInner = sB ? 0.5*318.01*CLHEP::mm : 159.0*CLHEP::mm;
    const double thickInner = 3.0*CLHEP::mm;
    const double thickOuter = 8.0*CLHEP::mm;
    const double radInnerOC = sB ? fHornBOCInRad : 634.0*CLHEP::mm;
    const double radOuterInner = radInnerOC + thickOuter;
    fThickICDRevisedHornB = thickInner; // for the magnetic field accurate definition of fiducials.

    const double zStartUpstrIOC = -0.5*lengthMother + 0.025*CLHEP::mm; // small clearance
    const double deltaPhiUpstrIO = M_PI/(nSegUpstrIO*1.0);
    const double radOuterUpstIO = 0.5*(radOuterInner - radInnerInner) *CLHEP::mm; // Drawing F10071359.
    const double radInnerUpstIO = 0.5*(2.0*radOuterUpstIO - thickOuter - thickInner); // Drawing F10060435
    const double distUpstreamToBeginIC = radOuterUpstIO + 0.025*CLHEP::mm; // 25 microns clearance
    const double zZeroLocalCoord = -0.5*lengthMother + distUpstreamToBeginIC;
    std::cerr << " .....Mother Volume name " << volMother->GetName() 
              << "  zShiftMother " << zShiftMotherCoords << " distUpstreamToBeginIC " 
	      << distUpstreamToBeginIC << " zZeroLocalCoords " << zZeroLocalCoord << std::endl;
    
    std::vector<double> zTmps(20, 0.0); std::vector<double> rTmps(20, 0.0); // more room for later
    G4ThreeVector zeroC(0.0, 0.0, 0.0);
    G4Material *myAlumina = G4Material::GetMaterial("Alumina");      
    G4Material *myAlumIC = G4Material::GetMaterial(fHorn2InnerCondMat.c_str());
    G4Material *myAlumOC = G4Material::GetMaterial(fHorn2AllCondMat.c_str());
    if (fHorn2AllCondMat.find("Alum") != std::string::npos) {
      myAlumina = G4Material::GetMaterial(fHorn2AllCondMat.c_str());
    }
    G4Material *myWater = 0;
    if (fWaterLayerThickInHorns > 1.0e-6) myWater = G4Material::GetMaterial("Water");
    size_t nSegUpstrIOBy2 = nSegUpstrIO/2;
    fZCoordCDRevisedHornB.resize(nSegUpstrIOBy2);
    fRInCoordCDRevisedHornB.resize(nSegUpstrIOBy2);
    fRMaxHornB.resize(nSegUpstrIOBy2);

    for (size_t kPhi = 0; kPhi != nSegUpstrIO; kPhi++ ) {
      std::ostringstream aNStrStr; aNStrStr <<  header << "UpstrIOSect" << kPhi; 
      std::string aNStr(aNStrStr.str());
      fHorn2IC.push_back(aNStr);
      const double phi0 = kPhi*deltaPhiUpstrIO + 1.0e-5;
      const double phi1 = phi0 + deltaPhiUpstrIO - 2.0e-5;
      zTmps[0] = zStartUpstrIOC + radOuterUpstIO - radOuterUpstIO*std::sin(phi1);
      zTmps[1] = zStartUpstrIOC + radOuterUpstIO - radOuterUpstIO*std::sin(phi0);
      zTmps[2] = zStartUpstrIOC + radOuterUpstIO - radInnerUpstIO*std::sin(phi0);
      zTmps[3] = zStartUpstrIOC + radOuterUpstIO - radInnerUpstIO*std::sin(phi1);
      rTmps[0] = radInnerInner + radOuterUpstIO - radOuterUpstIO*std::cos(phi1);
      rTmps[1] = radInnerInner + radOuterUpstIO - radOuterUpstIO*std::cos(phi0);
      rTmps[2] = radInnerInner + thickInner + radInnerUpstIO - radInnerUpstIO*std::cos(phi0);
      rTmps[3] = radInnerInner + thickInner + radInnerUpstIO - radInnerUpstIO*std::cos(phi1);

      /*std::cout << " At kPhi " << kPhi << "  Phi0 " << phi0 << "  Phi1 " << phi1 << " rZVector " << std::endl;
      for (size_t kk=0; kk != 4; kk++) {
	  std::cout << "r = " << rTmps[kk] << ", z = " << zTmps[kk] << std::endl;
      }
      */

      G4GenericPolycone *aVolGP = new G4GenericPolycone(aNStr, 0.0, 360.0*CLHEP::degree, 4, &rTmps[0], &zTmps[0]);
      G4LogicalVolume *aVolG = new G4LogicalVolume(aVolGP, myAlumIC, aNStr);
      new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolG, aNStr + std::string("_P"),
			volMother, false, 1, true);
						
      if (kPhi < nSegUpstrIOBy2) {
	  fRInCoordCDRevisedHornB[nSegUpstrIOBy2 - 1 - kPhi] = rTmps[1];
	  fZCoordCDRevisedHornB[nSegUpstrIOBy2 - 1 - kPhi] = zTmps[1] - zZeroLocalCoord; // with respect to zZero.
      } else {
	  fRMaxHornB[kPhi - nSegUpstrIOBy2] = rTmps[2];
      }
      
    }
    
    //
    // The IC Upstream Out flange. We include a thin flange which is the transition between the 
    // IOC transition and the IC upstream outer flange. 
    //
    const double thickUpstrICFlangeTr = 10.0*CLHEP::mm;
    const double thickUpstrICFlange = 29.8*CLHEP::mm;
    const double radHeightICFl = 57.5*CLHEP::mm;
    const double radOuterICFl = radInnerOC + radHeightICFl; // 691.5*CLHEP::mm;
    {
      const double radInnerICFl = radInnerOC;
      // Approximate; exact shape is a cylinder-torus
      const double radOuterICFlTr = radInnerICFl + 10.0*(1.0 - M_PI/4.0)*CLHEP::mm;
      std::string  aNStrTmp0(header); aNStrTmp0 += std::string("ICFlUtr");
      fHorn1IC.push_back(aNStrTmp0);
      G4Tubs* aVolICFlG0 = new G4Tubs(aNStrTmp0, radInnerICFl, radOuterICFlTr,
				      0.5*thickUpstrICFlangeTr, 0.0, 360.0*CLHEP::degree);
      G4LogicalVolume *aVolICFlGL0 = new G4LogicalVolume(aVolICFlG0, myAlumIC, aNStrTmp0);
      
      G4ThreeVector posTmp0(0.0, 0.0, zZeroLocalCoord + 0.5*thickUpstrICFlangeTr + 0.05*CLHEP::mm);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp0, aVolICFlGL0, aNStrTmp0 + std::string("_P"),
			volMother, false, 1, true);

      std::string aNStrTmp(header); aNStrTmp += std::string("ICFlU");
      G4Tubs* aVolICFlG = new G4Tubs(aNStrTmp, radInnerICFl, radOuterICFl,
				     0.5*thickUpstrICFlange, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolICFlGL = new G4LogicalVolume(aVolICFlG, myAlumIC, aNStrTmp);
      
      G4ThreeVector posTmp(0.0, 0.0, zZeroLocalCoord + thickUpstrICFlangeTr + 0.5*thickUpstrICFlange + 0.1*CLHEP::mm);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolICFlGL, aNStrTmp + std::string("_P"),
			volMother, false, 1, true);
    }  
    //
    // A cylinder (G4tubs) for the first IC segment. 
    //
    double zCoordLocalCurrent = zZeroLocalCoord;
    fZCoordCDRevisedHornB.push_back(0.0);
    fRInCoordCDRevisedHornB.push_back(radInnerInner);
    fRMaxHornB.push_back(radOuterInner);

    // Outer conductor length: standardized is nominally (4338.40 - 149.10) mm
    const double lengthOC = sB ? fHornBOCLength : (3149.2 - 0.05)*CLHEP::mm; // 2nd includes flanges with 50 micron clearance
    // Ratio of actual conductor length with nominal value (only required for standardized geometry)
    const double ratioOC = sB ? lengthOC/fStandHornBOCLength : 1.0;
    std::cout<<"HornB OC length = "<<lengthOC<<" mm, nominal = "<<fStandHornBOCLength<<" mm, ratio = "<<ratioOC<<std::endl;

    const double lengthFirstCylIC = sB ? (1207.49 - 110.0)*ratioOC*CLHEP::mm : 1089.0*CLHEP::mm; 
    const double lengthFirstCylICWUp = lengthFirstCylIC - 126.0*CLHEP::mm; // we subtract this to make room for the 
    // spider support. 2mm clearance... 
    const double lengthSpiderWebSupportOnIC = 27.0*CLHEP::mm;
    const double lengthFirstCylICWDw = 92.0*CLHEP::mm; // with ~ one mm clearance
    const double lengthFirstWeld = 16.0*CLHEP::mm; // we subtract 5 mm to make room for the weld
    const double zOffsetFirstWeld = 36.0*CLHEP::mm;
    const double radRingSpiderHeight = 7.5*CLHEP::mm;
    std::vector<double> zPosSpiderWebSupportOnIC(3, 0.0); 
    std::vector<double> radRingSpiderSuppICOuter(3, 0.0); 
    {
      // Inner surface of cylinder
      const double radInnerOuter = radInnerInner + thickInner;
      std::string aNStrTmp(header); aNStrTmp += std::string("ICCyl0");
      G4Tubs* aVolIC0GT = new G4Tubs(aNStrTmp, radInnerInner, radInnerOuter, 0.5*lengthFirstCylIC,
				     0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolIC0G = new G4LogicalVolume(aVolIC0GT, myAlumIC, aNStrTmp);
      G4ThreeVector posTmp(0.0, 0.0, zZeroLocalCoord + 0.5*lengthFirstCylIC);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolIC0G, aNStrTmp + std::string("_P"),
			volMother, false, 1, true);

      // Water layer along cylinder
      zCoordLocalCurrent += lengthFirstCylIC + 0.025*CLHEP::mm;
      if (fWaterLayerThickInHorns > 1.0e-6) {
	// The first cylindrical layer just before the spider web support
	const double radInnerW = radInnerOuter + 0.010*CLHEP::mm;
	const double radOuterW = radInnerW + fWaterLayerThickInHorns;
        std::string aNStrTmpWUp(aNStrTmp); aNStrTmpWUp += std::string("WaterUp");
        G4Tubs* aVolIC0GTWUp = new G4Tubs(aNStrTmpWUp, radInnerW, radOuterW, 0.5*lengthFirstCylICWUp,
					  0.0, 360.0*CLHEP::degree);
        G4LogicalVolume *aVolIC0GWUp = new G4LogicalVolume(aVolIC0GTWUp, myWater, aNStrTmpWUp);
        G4ThreeVector posTmpWUp(0.0, 0.0, zZeroLocalCoord + 0.5*lengthFirstCylICWUp);
        new G4PVPlacement((G4RotationMatrix *) 0, posTmpWUp, aVolIC0GWUp, aNStrTmpWUp + std::string("_P"),
			  volMother, false, 1, true);

	// The downstream end, past the spider web support.
        std::string aNStrTmpWDw(aNStrTmp); aNStrTmpWDw += std::string("WaterDw");
        G4Tubs* aVolIC0GTWDw = new G4Tubs(aNStrTmpWDw, radInnerW, radOuterW, 0.5*lengthFirstCylICWDw,
					  0.0, 360.0*CLHEP::degree); 
        G4LogicalVolume *aVolIC0GWDw = new G4LogicalVolume(aVolIC0GTWDw, myWater, aNStrTmpWDw);
        G4ThreeVector posTmpWDw(0.0, 0.0, zZeroLocalCoord + lengthFirstCylIC - 0.5*lengthFirstCylICWDw);
        new G4PVPlacement((G4RotationMatrix *) 0, posTmpWDw, aVolIC0GWDw, aNStrTmpWDw + std::string("_P"),
			  volMother, false, 1, true);
      }
      //
      // A weld at the downstream end of this cylinder
      // Approximation: it is a smooth bulge, total length is 23 mm. We make it a bit shorter,   
      double radInnerWeld = radInnerOuter + 0.010*CLHEP::mm;
      double radOuterWeld = radInnerWeld + 2.0*CLHEP::mm; // top of the bulge at 165, 4.5 mm thick max.
      // place this weld on top of the water layer.. for modeling simplicity. 
      if (fWaterLayerThickInHorns > 1.0e-6) {
           radInnerWeld += 0.005*CLHEP::mm + fWaterLayerThickInHorns;
           radOuterWeld += 0.005*CLHEP::mm + fWaterLayerThickInHorns;
      }
      std::string aNStrTmpWeld(aNStrTmp); aNStrTmpWeld += std::string("Weld");
      G4Tubs* aVolIC0GTWe = new G4Tubs(aNStrTmpWeld, radInnerWeld, radOuterWeld, 0.5*lengthFirstWeld,
				       0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolIC0GWe = new G4LogicalVolume(aVolIC0GTWe, myAlumIC, aNStrTmpWeld);
      G4ThreeVector posTmpWeld(0.0, 0.0, zZeroLocalCoord + lengthFirstCylIC - zOffsetFirstWeld);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmpWeld, aVolIC0GWe, aNStrTmpWeld + std::string("_P"),
			volMother, false, 1, true);

      // Lastly, the attachment ring for the first spider web support
      std::string aNStrTmpSpd(aNStrTmp); aNStrTmpSpd += std::string("SPWS");
      G4Tubs* aVolIC0GTSpd = new G4Tubs(aNStrTmpSpd, radInnerOuter+0.010*CLHEP::mm, radInnerOuter+7.5*CLHEP::mm,
					0.5*lengthSpiderWebSupportOnIC, 0.0, 360.0*CLHEP::degree);
      G4LogicalVolume *aVolIC0GSpd = new G4LogicalVolume(aVolIC0GTSpd, myAlumIC, aNStrTmpSpd);
      G4ThreeVector posTmpSpd(0.0, 0.0, zZeroLocalCoord + lengthFirstCylICWUp + lengthFirstWeld);
      zPosSpiderWebSupportOnIC[0] = posTmpSpd[2];
      radRingSpiderSuppICOuter[0] = radInnerOuter + radRingSpiderHeight + 0.025*CLHEP::mm;
      new G4PVPlacement((G4RotationMatrix *) 0, posTmpSpd, aVolIC0GSpd, aNStrTmpSpd + std::string("_P"),
			volMother, false, 1, true);
       					
    }
    //
    // The upstream conical section just before the neck, implemented as a G4GenericPolygon
    //
    const double radInnerInnerNeck = sB ? 0.5*162.0*CLHEP::mm : 81.0*CLHEP::mm;
    const double lengthUpstrConeSec1 = 18.23*CLHEP::mm;
    const double lengthUpstrConeSec3 = 8.98*CLHEP::mm;
    const double lengthUpstrConeSec2 = sB ? ((2095.53 - 1207.49)*CLHEP::mm - lengthUpstrConeSec1 - lengthUpstrConeSec3)*ratioOC : 851.46*CLHEP::mm;
    const double radOuterInnerNeck = radInnerInner - 0.8*CLHEP::mm; // 158.2*CLHEP::mm;
    const double lengthUpstrWaterCone = 686.0*CLHEP::mm;
    const double shiftUpstrWaterCone = lengthUpstrConeSec2 - lengthUpstrWaterCone; // 165.46
    const double tanUpstrCone = (radOuterInnerNeck - radInnerInnerNeck)/lengthUpstrConeSec2;
    const double radDownWaterCone = shiftUpstrWaterCone*tanUpstrCone + radInnerInnerNeck + 0.65*CLHEP::mm; // 96.65*CLHEP::mm;
    const double radUpstrWaterCone = radDownWaterCone + 2.62*CLHEP::mm; // 99.27*CLHEP::mm;
    const double lengthDownWaterCone = shiftUpstrWaterCone - 22.46*CLHEP::mm; // 143.0*CLHEP::mm;
    const double radSPWD = radDownWaterCone + 2.55*CLHEP::mm; // 99.20*CLHEP::mm;
    const double zOffsetSPWD = shiftUpstrWaterCone + 7.74*CLHEP::mm; // 173.2*CLHEP::mm;
    const double lengthUpstrCone = lengthUpstrConeSec1 + lengthUpstrConeSec2 + lengthUpstrConeSec3;
    {
      std::string aNStrTmp(header); aNStrTmp += std::string("UpstrCone");
      std::cerr << " Before defining upstream conical section, zCoordLocalCurrent " 
                << zCoordLocalCurrent << std::endl;
      zTmps[0] = zCoordLocalCurrent;
      rTmps[0] = radInnerInner;
      zTmps[1] = zCoordLocalCurrent + lengthUpstrConeSec1;
      rTmps[1] = radOuterInnerNeck;
      zTmps[2] = zTmps[1] + lengthUpstrConeSec2;
      rTmps[2] = radInnerInnerNeck + 0.42*CLHEP::mm;
      zTmps[3] = zTmps[2] + lengthUpstrConeSec3;
      rTmps[3] = radInnerInnerNeck;
      for (size_t kk=0; kk != 4; kk++) {
	 zTmps[4+kk] = zTmps[4 - kk - 1];
	 rTmps[4+kk] = rTmps[4 - kk - 1] + thickInner;
	 //std::cout<<"z["<<kk<<"] = "<<zTmps[kk]<<", z["<<kk+4<<"] = "<<zTmps[4+kk]<<std::endl;
	 //std::cout<<"r["<<kk<<"] = "<<rTmps[kk]<<", r["<<kk+4<<"] = "<<rTmps[4+kk]<<std::endl;
      }
      for(size_t kk=0; kk != 4; kk++) {
         fZCoordCDRevisedHornB.push_back(zTmps[kk] - zZeroLocalCoord);
         fRInCoordCDRevisedHornB.push_back(rTmps[kk]);
	 fRMaxHornB.push_back(radOuterInner);
      }
      G4GenericPolycone *aVolGPCU = 
        new G4GenericPolycone(aNStrTmp, 0.0, 360.0*CLHEP::degree, 8, &rTmps[0], &zTmps[0]);
      G4LogicalVolume *aVolGCU = new G4LogicalVolume(aVolGPCU, myAlumIC, aNStrTmp);
      new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolGCU, aNStrTmp + std::string("_P"),
			volMother, false, 1, true);

      if (fWaterLayerThickInHorns > 1.0e-6) {
        // We implement two polycones, as we have a spider web support on the way, and the distance 
	// between the downstream edge and the end of section is not negligible. 
        std::vector<double> zTmpsW(zTmps);
        std::vector<double> rTmpsW(rTmps); // Oversized. 
        for (size_t kk=0; kk != 2; kk++) {rTmpsW[kk] += thickInner + 0.025*CLHEP::mm;}
	zTmpsW[2] = zTmpsW[1] + lengthUpstrWaterCone;
	rTmpsW[2] = radUpstrWaterCone + 0.5*CLHEP::mm; // lift up because of longitudinal surface margin
        for (size_t kk=0; kk != 3; kk++) {
          zTmpsW[3+kk]  = zTmpsW[3 - kk - 1];
          rTmpsW[3+kk]  = rTmpsW[3 - kk - 1] + fWaterLayerThickInHorns;
	  //std::cout<<"zW["<<kk<<"] = "<<zTmpsW[kk]<<", zW["<<kk+3<<"] = "<<zTmpsW[3+kk]<<std::endl;
	  //std::cout<<"rW["<<kk<<"] = "<<rTmpsW[kk]<<", rW["<<kk+3<<"] = "<<rTmpsW[3+kk]<<std::endl;
        }
	//std::cerr << " Last Z coord for water layer, upstream cone, upstr section " << zTmpsW[2] << std::endl;
	
        std::string aNStrTmpWUp(aNStrTmp); aNStrTmpWUp += std::string("WaterUp");
        G4GenericPolycone* aVolUCGTWUp =
	   new G4GenericPolycone(aNStrTmpWUp, 0.0, 360.0*CLHEP::degree, 6, &rTmpsW[0], &zTmpsW[0]);
        G4LogicalVolume *aVolUCGWUp = new G4LogicalVolume(aVolUCGTWUp, myWater, aNStrTmpWUp);
        new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolUCGWUp, aNStrTmpWUp + std::string("_P"),
			  volMother, false, 1, true);

	const double lengthUpstrUpstrConeW = lengthUpstrConeSec1 + lengthUpstrWaterCone;
	zTmpsW[0] = zCoordLocalCurrent + lengthUpstrUpstrConeW + lengthSpiderWebSupportOnIC + 0.5*CLHEP::mm;
	rTmpsW[0] = radDownWaterCone + 0.6*CLHEP::mm;
	zTmpsW[1] = zTmpsW[0] + lengthDownWaterCone;
	rTmpsW[1] = radInnerInnerNeck + thickInner + 0.6*CLHEP::mm; // lift up again to avoid clash with IC
	zTmpsW[2] = zTmpsW[1];
	rTmpsW[2] = rTmpsW[1] + fWaterLayerThickInHorns;
	zTmpsW[3] = zTmpsW[0];
	rTmpsW[3] = rTmpsW[0] + fWaterLayerThickInHorns;
	std::cerr << " Last zCoord for LBNFConceptHornBUpstrConeWaterDw "
	          << zTmpsW[1] << " lengthUpstrUpstrConeW " <<lengthUpstrUpstrConeW
		  << " zCoordLocalCurrent " << zCoordLocalCurrent << std::endl;
        std::string  aNStrTmpWDw(aNStrTmp); aNStrTmpWDw += std::string("WaterDw");
        G4GenericPolycone* aVolUCGTWDw =
	   new G4GenericPolycone(aNStrTmpWDw, 0.0, 360.0*CLHEP::degree, 4, &rTmpsW[0], &zTmpsW[0]);
        G4LogicalVolume *aVolUCGWDw = new G4LogicalVolume(aVolUCGTWDw, myWater, aNStrTmpWDw);
        new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolUCGWDw, aNStrTmpWDw + std::string("_P"),
			  volMother, false, 1, true);
      
	
      }
      //
      // Lastly, we place a Spider web support attachment ring 
      //
      std::string aNStrTmpSpd(aNStrTmp); aNStrTmpSpd += std::string("SPWS");
      G4Tubs* aVolICodGTSpd = new G4Tubs(aNStrTmpSpd, radSPWD + 0.050*CLHEP::mm,
					 radSPWD + 0.050*CLHEP::mm + radRingSpiderHeight,
					 0.5*lengthSpiderWebSupportOnIC, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolICodGSpd = new G4LogicalVolume(aVolICodGTSpd, myAlumIC, aNStrTmpSpd);
      G4ThreeVector posTmpSpd(0.0, 0.0, zCoordLocalCurrent + lengthUpstrCone - zOffsetSPWD +
			      0.5*lengthSpiderWebSupportOnIC + 0.1*CLHEP::mm);
      zPosSpiderWebSupportOnIC[1] = posTmpSpd[2];
      radRingSpiderSuppICOuter[1] = radSPWD + 0.050*CLHEP::mm + radRingSpiderHeight + 0.025*CLHEP::mm;
      new G4PVPlacement((G4RotationMatrix *) 0, posTmpSpd, aVolICodGSpd, aNStrTmpSpd + std::string("_P"),
      volMother, false, 1, true);

      zCoordLocalCurrent += lengthUpstrCone + 0.025*CLHEP::mm;
      std::cerr << " Last Z coord for upstr. cone " << zCoordLocalCurrent << std::endl;

    }

    // The neck
    const double thickNeck = 3.0*CLHEP::mm;
    const double lengthNeck = sB ? 49.52*ratioOC*CLHEP::mm : 62.4*CLHEP::mm;
    {
      const double radInnerOuterNeck = radInnerInnerNeck + thickNeck;
      std::string aNStrTmp(header); aNStrTmp += std::string("Neck");
      G4Tubs* aVolNeckGT = new G4Tubs(aNStrTmp, radInnerInnerNeck, radInnerOuterNeck,
				      0.5*lengthNeck, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolNeckG = new G4LogicalVolume(aVolNeckGT, myAlumIC, aNStrTmp);
      G4ThreeVector posTmp(0.0, 0.0, zCoordLocalCurrent + 0.5*lengthNeck);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolNeckG, aNStrTmp + std::string("_P"),
			volMother, false, 1, true);

      // Water layer
      if (fWaterLayerThickInHorns > 1.0e-6) {
        const double lengthNeckW = lengthNeck - 0.010*CLHEP::mm;
	const double radInnerNeckW = radInnerOuterNeck + 0.010*CLHEP::mm;
	const double radOuterNeckW = radInnerNeckW + fWaterLayerThickInHorns;
        std::string  aNStrTmpW(aNStrTmp); aNStrTmpW += std::string("Water");
        G4Tubs* aVolNeckGTW = new G4Tubs(aNStrTmpW, radInnerNeckW, radOuterNeckW,
					 0.5*lengthNeckW, 0.0, 360.0*CLHEP::degree); 
        G4LogicalVolume *aVolNeckGW = new G4LogicalVolume(aVolNeckGTW, myWater, aNStrTmpW);
        G4ThreeVector posTmpW(posTmp); posTmpW[2] -= 0.050*CLHEP::mm;
        new G4PVPlacement((G4RotationMatrix *) 0, posTmpW, aVolNeckGW, aNStrTmpW + std::string("_P"),
			  volMother, false, 1, true);
	
      }
      zCoordLocalCurrent += lengthNeck + 0.025*CLHEP::mm;
      fZCoordCDRevisedHornB.push_back(zCoordLocalCurrent - zZeroLocalCoord);
      fRInCoordCDRevisedHornB.push_back(radInnerInnerNeck);
      fRMaxHornB.push_back(radOuterInner);
      std::cerr << " Last Z coord for upstr. cone and neck " << zCoordLocalCurrent << std::endl;
    }
    //
    // The downstream cone just after the neck
    //
    const double dzDwnstCL = sB ? (2820.44 - 2095.53 - lengthNeck)*ratioOC*CLHEP::mm : 662.68*CLHEP::mm;
    const double zDwnstCL1 = 22.3*CLHEP::mm;    
    const double zDwnstCL3 = 44.63*CLHEP::mm;
    const double zDwnstCL2 = dzDwnstCL - zDwnstCL1 - zDwnstCL3; // 595.75*CLHEP::mm;
    const double rDwnstCL1 = 83.6*CLHEP::mm;
    const double rDwnstCL2 = 219.9*CLHEP::mm;
    const double rDwnstCL3 = sB ? 0.5*449.99*CLHEP::mm : 225.0*CLHEP::mm;
    {
      std::string aNStrTmp(header); aNStrTmp += std::string("DwnstrCone");
      zTmps[0] = zCoordLocalCurrent;
      rTmps[0] = radInnerInnerNeck;
      zTmps[1] = zTmps[0] + zDwnstCL1;
      rTmps[1] = rDwnstCL1;
      zTmps[2] = zTmps[1] + zDwnstCL2;
      rTmps[2] = rDwnstCL2;
      zTmps[3] = zTmps[2] + zDwnstCL3;
      rTmps[3] = rDwnstCL3;
      for (size_t kk=0; kk != 4; kk++) {
       zTmps[4+kk] = zTmps[4 - kk - 1];
       rTmps[4+kk] = rTmps[4 - kk - 1] + thickInner;
      }
      
      G4GenericPolycone *aVolGPCD = 
        new G4GenericPolycone(aNStrTmp, 0.0, 360.0*CLHEP::degree, 8, &rTmps[0], &zTmps[0]);
      G4LogicalVolume *aVolGCD = new G4LogicalVolume(aVolGPCD, myAlumIC, aNStrTmp);
      new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolGCD, aNStrTmp + std::string("_P"),
			volMother, false, 1, true);

      for(size_t kk=0; kk != 4; kk++) {
         fZCoordCDRevisedHornB.push_back(zTmps[kk] - zZeroLocalCoord);
         fRInCoordCDRevisedHornB.push_back(rTmps[kk]);
	 fRMaxHornB.push_back(radOuterInner);
      }

      if (fWaterLayerThickInHorns > 1.0e-6) {
        std::vector<double> rTmpsW(rTmps);
	for (size_t kk=0; kk != 4; kk++) {rTmps[kk] = rTmps[4+kk] + 0.025*CLHEP::mm;}
	for (size_t kk=0; kk != 4; kk++) {rTmps[kk+4] = rTmps[4] + fWaterLayerThickInHorns;}
        std::vector<double> zTmpsW(zTmps);
        std::string  aNStrTmpW(aNStrTmp); aNStrTmpW += std::string("Water");
        G4GenericPolycone* aVolDCGTW =
	   new G4GenericPolycone(aNStrTmpW, 0.0, 360.0*CLHEP::degree, 8, &rTmpsW[0], &zTmpsW[0]);
        G4LogicalVolume *aVolDCGW = new G4LogicalVolume(aVolDCGTW, myWater, aNStrTmpW);
        new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolDCGW, aNStrTmpW + std::string("_P"),
			  volMother, false, 1, true);
	
      }
      zCoordLocalCurrent += zDwnstCL1 + zDwnstCL2 + zDwnstCL3 + 0.025*CLHEP::mm;
      std::cerr << " zCoordLocalCurrent, just before defining downstream cylinder "
		<< zCoordLocalCurrent << std::endl;
      
    }
    // 
    // The downstream cylinder. 
    //
    const double lengthICDwnstrCyl = sB ? (3842.28 - 2820.44)*ratioOC*CLHEP::mm : (1042.82 - 0.1)*CLHEP::mm;
    const double radInnerInnerDw = rDwnstCL3;
    const double lengthICDwnCylICWUp = 101.5*CLHEP::mm - 1.0*CLHEP::mm;
    const double length2ndWeld = 16.0*CLHEP::mm;
    const double zOffset2ndWeld = 48.5*CLHEP::mm;
    {      
      const double radInnerOuterDw = radInnerInnerDw + thickInner;
      std::string aNStrTmp(header); aNStrTmp += std::string("ICCyl1");
      G4Tubs* aVolIC0GT = new G4Tubs(aNStrTmp, radInnerInnerDw, radInnerOuterDw,
				     0.5*lengthICDwnstrCyl, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolIC0G = new G4LogicalVolume(aVolIC0GT, myAlumIC, aNStrTmp);
      G4ThreeVector posTmp(0.0, 0.0, zCoordLocalCurrent + 0.5*lengthICDwnstrCyl);
      std::cerr << " Long. Position of downstream cylinder " << posTmp[2] << " length "
		<< lengthICDwnstrCyl<< std::endl; 
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolIC0G, aNStrTmp + std::string("_P"),
			volMother, false, 1, true);

      if (fWaterLayerThickInHorns > 1.0e-6) {
	// First short section, upstream of the spider support. Includes the weld.  
	const double radInnerW = radInnerOuterDw + 0.010*CLHEP::mm;
	const double radOuterW = radInnerW + fWaterLayerThickInHorns;
        std::string aNStrTmpWUp(aNStrTmp); aNStrTmpWUp += std::string("WaterUp");
        G4Tubs* aVolIC0GTWUp = new G4Tubs(aNStrTmpWUp, radInnerW, radOuterW,
					  0.5*lengthICDwnCylICWUp, 0.0, 360.0*CLHEP::degree); 

        G4LogicalVolume *aVolIC0GWUp = new G4LogicalVolume(aVolIC0GTWUp, myWater, aNStrTmpWUp);
        G4ThreeVector posTmpWUp(0.0, 0.0, zCoordLocalCurrent + 0.5*lengthICDwnCylICWUp + 0.5*CLHEP::mm);
	
        std::cerr << " Long. Position of downstream cylinder water layer, upstream " 
	          << posTmpWUp[2] << " Length " << lengthICDwnCylICWUp << std::endl; 
        new G4PVPlacement((G4RotationMatrix *) 0, posTmpWUp, aVolIC0GWUp, aNStrTmpWUp + std::string("_P"),
			  volMother, false, 1, true);

	// The downstream end, past the spider web support
        const double lengthICDwnCylICWDw = lengthICDwnstrCyl - lengthICDwnCylICWUp -
	                                   lengthSpiderWebSupportOnIC - 1.0*CLHEP::mm;
        std::string aNStrTmpWDw(aNStrTmp); aNStrTmpWDw += std::string("WaterDw");
        G4Tubs* aVolIC0GTWDw = new G4Tubs(aNStrTmpWDw, radInnerW, radOuterW,
					  0.5*lengthICDwnCylICWDw, 0.0, 360.0*CLHEP::degree); 
        G4LogicalVolume *aVolIC0GWDw = new G4LogicalVolume(aVolIC0GTWDw, myWater, aNStrTmpWDw);
        G4ThreeVector posTmpWDw(0.0, 0.0, zCoordLocalCurrent + lengthICDwnCylICWUp + 
				lengthSpiderWebSupportOnIC + 0.5*lengthICDwnCylICWDw + 1.0*CLHEP::mm);

        std::cerr << " Long. Position of downstream cylinder water layer, downsstream " 
	          << posTmpWDw[2] << " Length " << lengthICDwnCylICWDw << std::endl; 
        new G4PVPlacement((G4RotationMatrix *) 0, posTmpWDw, aVolIC0GWDw, aNStrTmpWDw + std::string("_P"),
			  volMother, false, 1, true);
      }
      //
      // We place a weld on top of the water layer, if there. 
      //      
      double radInnerWeld = radInnerOuterDw + 0.010*CLHEP::mm;
      double radOuterWeld = radInnerWeld + 2.0*CLHEP::mm; // top of the bulge at 165, 4.5 mm thick max.
      // place this weld on top of the water layer.. for modeling simplicity. 
      if (fWaterLayerThickInHorns > 1.0e-6) {
	  radInnerWeld += 0.005*CLHEP::mm + fWaterLayerThickInHorns;
	  radOuterWeld += 0.005*CLHEP::mm + fWaterLayerThickInHorns;
      }
      std::string aNStrTmpWeld(aNStrTmp); aNStrTmpWeld += std::string("Weld");
      G4Tubs* aVolIC0GTWe = new G4Tubs(aNStrTmpWeld, radInnerWeld, radOuterWeld,
				       0.5*length2ndWeld, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolIC0GWe = new G4LogicalVolume(aVolIC0GTWe, myAlumIC, aNStrTmpWeld);
      G4ThreeVector posTmpWeld(0.0, 0.0, zCoordLocalCurrent + zOffset2ndWeld + 0.5*length2ndWeld);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmpWeld, aVolIC0GWe, aNStrTmpWeld + std::string("_P"),
			volMother, false, 1, true);
      //
      // Lastly, we place a Spider web support attachment ring
      //
      std::string aNStrTmpSpd(aNStrTmp); aNStrTmpSpd += std::string("SPWS");
      G4Tubs* aVolIC1GTSpd = new G4Tubs(aNStrTmpSpd, radInnerOuterDw + 0.010*CLHEP::mm,
					radInnerOuterDw + radRingSpiderHeight,
					0.5*lengthSpiderWebSupportOnIC, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolIC1GSpd = new G4LogicalVolume(aVolIC1GTSpd, myAlumIC, aNStrTmpSpd);
      G4ThreeVector posTmpSpd(0.0, 0.0, zCoordLocalCurrent + lengthICDwnCylICWUp + 1.0*CLHEP::mm +
			                0.5*lengthSpiderWebSupportOnIC);
      zPosSpiderWebSupportOnIC[2] = posTmpSpd[2];
      radRingSpiderSuppICOuter[2] = radInnerOuterDw + radRingSpiderHeight + 0.025*CLHEP::mm;
        std::cerr << " Long. Position of last spider web support ring  " 
	          << posTmpSpd[2] << " Length " << lengthSpiderWebSupportOnIC << std::endl; 
      new G4PVPlacement((G4RotationMatrix *) 0, posTmpSpd, aVolIC1GSpd, aNStrTmpSpd + std::string("_P"),
			volMother, false, 1, true);
       					
      zCoordLocalCurrent += lengthICDwnstrCyl + 0.025*CLHEP::mm;
      fZCoordCDRevisedHornB.push_back(zCoordLocalCurrent - zZeroLocalCoord);
      fRInCoordCDRevisedHornB.push_back(radInnerInnerDw);
      fRMaxHornB.push_back(radOuterInner);

      std::cerr << " Distance between the downstream end of IC and zZeroLocal Coord " 
                << zCoordLocalCurrent - zZeroLocalCoord << std::endl;
     
     } // Downstream IC cylinder. 
     //
     // The spider web support themselves. 
     //
     for (size_t iCs=0; iCs != 3; iCs++) {

       const double zSpiderSupport = zPosSpiderWebSupportOnIC[iCs]; 
       // The spider support, almost same code as for HornA.  
       // There are three of them, at 120 degrees from each other
       std::string nameStrH(header);  nameStrH += std::string("Spider_");
       std::ostringstream osstrTmp; osstrTmp << iCs; 
       nameStrH += osstrTmp.str() + std::string("_support");
       G4String nameStr2(nameStrH); nameStr2 += G4String("_Riser");
       const double heightRiser = 0.333*in - 0.020*CLHEP::mm;
       const double widthH = 1.5*in; // See drawing 8875.112-MD 363115
       const double thickH = 0.184*2*in; 
       G4Box *aBoxRiser = new G4Box(nameStr2, widthH/2.0, heightRiser/2.0, thickH/2.0);  
       G4LogicalVolume *pCurrentRiser = new G4LogicalVolume(aBoxRiser, myAlumIC, nameStr2);
    
       G4String nameStr3(nameStrH); nameStr3 += G4String("Hanger");
       const double heightH = radInnerOC - radRingSpiderSuppICOuter[iCs] - 1.0*CLHEP::mm - heightRiser;
       const double widthH2 = 1.0*in; // 363115 Note: we collapsed both hanger along the horizontal transverse direction
       const double thickH2 = 0.031*in; 
       G4Box *aBoxHanger = new G4Box(nameStr3, widthH2/2.0, heightH/2.0, thickH2/2.0);  
       G4LogicalVolume *pCurrentHanger = new G4LogicalVolume(aBoxHanger, myAlumIC, nameStr3);
  
       G4ThreeVector posTmp(0.0, 0.0, zSpiderSupport); 
  
       for (int iRot=0; iRot != 3; iRot++) {
         std::ostringstream rnStrStr; rnStrStr << "_" << (iRot+1);
         G4String rnStr(rnStrStr.str());
	 // Same Z position as above... 
         G4RotationMatrix *rMatPr = 0;
         if (iRot == 1) {
          rMatPr = new G4RotationMatrix; 
          rMatPr->rotateZ(2.0*M_PI/3.0);
         } else if (iRot == 2) {
          rMatPr = new G4RotationMatrix; 
          rMatPr->rotateZ(-2.0*M_PI/3.0);
	 }
    
	 const double dHRiser = radRingSpiderSuppICOuter[iCs] + 0.010*CLHEP::mm + heightRiser/2.0;
	 posTmp[0] = 0.0; posTmp[1] = dHRiser;
	 if (iRot != 0) {
	  posTmp[0] = dHRiser*rMatPr->xy();
          posTmp[1] = dHRiser*rMatPr->yy();
	 }
	 if (iRot == 0) { 
           new G4PVPlacement(rMatPr, posTmp, pCurrentRiser, nameStr2 + std::string("_P") + rnStr, 
			     volMother, false, iRot, fCheckVolumeOverLapWC);
	 } else {
	   new G4PVPlacement(G4Transform3D(*rMatPr, posTmp), pCurrentRiser,
			     nameStr2 + std::string("_P") + rnStr, 
			     volMother, false, iRot, true);
	 }

	 // Now the hanger itself
	 const double dHHanger = radRingSpiderSuppICOuter[iCs] + 0.010*CLHEP::mm + 0.5*CLHEP::mm +
	                         heightRiser + heightH/2.0;
	 posTmp[0] = 0.0; posTmp[1] = dHHanger;
	 if (iRot != 0) {
           posTmp[0] = dHHanger*rMatPr->xy();
           posTmp[1] = dHHanger*rMatPr->yy();
	 }
	 // Same Z position as above... 
	 if (iRot == 0) {
	     new G4PVPlacement(rMatPr, posTmp, pCurrentHanger, nameStr3 + std::string("_P") + rnStr, 
			       volMother, false, iRot, fCheckVolumeOverLapWC);    
	 } else {
	     new G4PVPlacement(G4Transform3D(*rMatPr, posTmp), pCurrentHanger,
			       nameStr3 + std::string("_P") + rnStr, 
			       volMother, false, iRot, true);
	 } 
       } // on the 120 degree symmetry point
     } // Spider support number
    //
    // the Outer conductor.
    //
    double zLocalDwnstrOCFlange = 0.0; // to connect to the outer current equalizer section. 
    double zLocalStartICEQ = 0.0;
    double zLocalStartOCEQ = 0.0;
    const double thickUpstrFlange = (28.0 - 1.5)*CLHEP::mm;  
    const double spacerUstrFlange = 67.0*CLHEP::mm; // distance between the beginning of IC and the flange. 
    const double thickOuterOC = sB ? 25.4*CLHEP::mm : 16.0*CLHEP::mm;
    const double radOuterOC = radInnerOC + thickOuterOC; // 650.0*CLHEP::mm;
    const double radInnerOCFl = radInnerOC; // 634.0*CLHEP::mm;
    const double thickOuterOCFl = 54.0*CLHEP::mm;
    const double radOuterOCFl = radInnerOC + thickOuterOCFl; // 688.0*CLHEP::mm;
    {
      std::string aNStrTmp(header); aNStrTmp += std::string("OC");
      G4Tubs* aVolOCG = new G4Tubs(aNStrTmp, radInnerOC, radOuterOC, 
				   0.5*lengthOC, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolOCGL = new G4LogicalVolume(aVolOCG, myAlumOC, aNStrTmp);
      G4ThreeVector posTmp(0.0, 0.0, zZeroLocalCoord + spacerUstrFlange + 0.5*lengthOC + 0.010*CLHEP::mm);
      std::cerr << " Position of Outer Conductor main cylinder " << posTmp[2] << " length " 
                << lengthOC << std::endl;
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolOCGL, aNStrTmp + std::string("_P"),
			volMother, false, 1, true);
      						
      zLocalDwnstrOCFlange += posTmp[2] + 0.5*lengthOC + 0.010*CLHEP::mm;
      std::cerr << " Z position of the start of the OC  " << posTmp[2] - 0.5*lengthOC << std::endl;
      std::cerr << " Z position of the start of the OC downstream flange and drain connect "
		<< zLocalDwnstrOCFlange << std::endl;
      //
      // The OC upstream flange 
      //
      std::string aNStrTmp2(header); aNStrTmp2 += std::string("OCFlU1");
      G4Tubs* aVolOCFlG = new G4Tubs(aNStrTmp2, radInnerOCFl, radOuterOCFl,  
				     0.5*thickUpstrFlange, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolOCFlGL = new G4LogicalVolume(aVolOCFlG, myAlumOC, aNStrTmp);
      
      G4ThreeVector posTmp2(0.0, 0.0, zZeroLocalCoord + 39.5*CLHEP::mm + 0.5*thickUpstrFlange + 0.5*CLHEP::mm);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp2, aVolOCFlGL, aNStrTmp2 + std::string("_P"),
			volMother, false, 1, true); 
    } // End of Outer Conductor 
    //
    // The OC Downstream flanges.  They are now more complicated, as they include the outer belt in which the 
    // holes for the water drain are cut.  We do not implement these cut volumes, outside the beam aperture of the beam.  
    //

    // For original conceptual design
    if (!sB) {
     // 
     // The downstream I/O section. Again, adapted from HornA. 
     double zEndICIOFl = 0.0;
     const double radOuterInnerDw = 525.0*CLHEP::mm;
     const size_t nSegDownstrIO = 20;
     { 
      const double radOuterDownstrtIO = 0.5*(radOuterInnerDw - radInnerInnerDw)*CLHEP::mm; // Drawing F10071312. 
      const double radInnerDownstrtIO = 0.5*(2.0*radOuterDownstrtIO - thickOuter - thickInner);
      const double phiStartInnerDownstrtIO = 0.0;
      const double yCenterInnerDownstrtIO = radInnerInnerDw + thickInner + radInnerDownstrtIO; 
      const double yCenterOuterDownstrtIO = radInnerInnerDw + radOuterDownstrtIO; 
      const double zCenterDownstrtIO = zCoordLocalCurrent;
      std::cerr << " Check distance between start of the downstream IO section to zZeroLocalCoord " 
                << zCenterDownstrtIO - zZeroLocalCoord << std::endl;

      const double deltaPhiDownstrIO = (M_PI - phiStartInnerDownstrtIO)/nSegDownstrIO;
      // This section is physically bigger, and is much more exposed to pion than the upstream one
      for (size_t kPhi = 0; kPhi != nSegDownstrIO; kPhi++) {
        std::ostringstream aNStrStr; aNStrStr << header << "DownstrIOSect" << kPhi; 
        std::string aNStr(aNStrStr.str());
	fHorn2IC.push_back(aNStr);
        const double phi0 = phiStartInnerDownstrtIO + kPhi*deltaPhiDownstrIO + 1.0e-5;
        const double phi1 = phi0 + deltaPhiDownstrIO - 2.0e-5;
        zTmps[0] = zCenterDownstrtIO + radInnerDownstrtIO*std::sin(phi0);
        zTmps[1] = zCenterDownstrtIO + radOuterDownstrtIO*std::sin(phi0);
        zTmps[2] = zCenterDownstrtIO + radOuterDownstrtIO*std::sin(phi1);
        zTmps[3] = zCenterDownstrtIO + radInnerDownstrtIO*std::sin(phi1);
        rTmps[0] = yCenterInnerDownstrtIO - radInnerDownstrtIO*std::cos(phi0);
        rTmps[1] = yCenterOuterDownstrtIO - radOuterDownstrtIO*std::cos(phi0);
        rTmps[2] = yCenterOuterDownstrtIO - radOuterDownstrtIO*std::cos(phi1);
        rTmps[3] = yCenterInnerDownstrtIO - radInnerDownstrtIO*std::cos(phi1);
//      std::cerr << " At kPhi " << kPhi << "  Phi0 " << phi0 << "  Phi1 " << phi1 << " rZVector " << std::endl;
//      for (size_t kk=0; kk != 4; kk++) std::cerr << "	  " << rTmps[kk] << "	   " << 
//					  zTmps[kk] << " " << std::endl;
        G4GenericPolycone *aVolGP = new G4GenericPolycone(aNStr, 0.0, 360.0*CLHEP::degree, 4,
							  &rTmps[0], &zTmps[0]);
        G4LogicalVolume *aVolG = new G4LogicalVolume(aVolGP, myAlumIC, aNStr);
        new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolG, aNStr + std::string("_P"),
			  volMother, false, 1, true);
	if (kPhi < nSegDownstrIO/2) {
	    fRInCoordCDRevisedHornB.push_back(rTmps[1]);
	    fZCoordCDRevisedHornB.push_back(zTmps[0] - zZeroLocalCoord); // with respect to zZero. 
	    fRMaxHornB.push_back(radOuterInner);
	}
      }
    } // Downstream IO section. 

    //
    // The IC Downstream flange. 
    //
    double zLocalDwnstrICFlange = 0.0;
    const double radInnerFlDownstrtIO = 50.0*CLHEP::mm; // Drawing F10071312. 
    const double radOuterFlDownstrtIO = 24.5*CLHEP::mm; //
    const double phiStartInnerFlDownstrtIO = 0.083333; // eye-balled!!! 
    const double phiStartOuterFlDownstrtIO = 0.0; 
    const size_t nSegFlDownstrIO = 10;
    const double radICDwnstrFlA = radInnerOC - 4.5*CLHEP::mm; // 629.5*CLHEP::mm;
    {
      // First, the curved par of the IOC, leading to the flange. Make it a set of 4 pts polycone. 
      // same algorithm as above, over 90 instead of 180 degree.  
      const double yCenterOuterFlDownstrtIO = radOuterFlDownstrtIO + radOuterInnerDw; //525.0*CLHEP::mm; 
      const double yCenterInnerFlDownstrtIO = radInnerFlDownstrtIO + radOuterInnerDw - thickOuter; //517.0*CLHEP::mm; 
      const double zCenterFlDownstrtIO = zCoordLocalCurrent - 0.050*CLHEP::mm;
      const double deltaPhiFlDownstrIOInner = (M_PI/2.0 - phiStartInnerFlDownstrtIO)/nSegFlDownstrIO;
      const double deltaPhiFlDownstrIOOuter = (M_PI/2.0 - phiStartOuterFlDownstrtIO)/nSegFlDownstrIO;
//      std::cerr << " Installing curved ICtoInsulator, set of polygons,  zCenterFlDownstrtIO " 
//                << zCenterFlDownstrtIO << " YcOuter " << yCenterOuterFlDownstrtIO 
//		<< " YcInner " << yCenterInnerFlDownstrtIO << std::endl;

      for (size_t kPhi = 0; kPhi != nSegFlDownstrIO; kPhi++ ) {
        std::ostringstream aNStrStr; aNStrStr << header << "DwnstrFlIOSect" << kPhi; 
        std::string aNStr(aNStrStr.str());
        const double phi0Inner = phiStartInnerFlDownstrtIO + kPhi*deltaPhiFlDownstrIOInner + 1.0e-2;
        const double phi1Inner = phi0Inner + deltaPhiFlDownstrIOInner - 2.0e-2;
        const double phi0Outer = phiStartOuterFlDownstrtIO + kPhi*deltaPhiFlDownstrIOOuter + 1.0e-2;
        const double phi1Outer = phi0Outer + deltaPhiFlDownstrIOOuter - 2.0e-2;
        zTmps[0] = zCenterFlDownstrtIO - radOuterFlDownstrtIO*std::cos(phi0Outer);
        zTmps[1] = zCenterFlDownstrtIO - radOuterFlDownstrtIO*std::cos(phi1Outer);
        zTmps[2] = zCenterFlDownstrtIO - radInnerFlDownstrtIO*std::cos(phi1Inner);
        zTmps[3] = zCenterFlDownstrtIO - radInnerFlDownstrtIO*std::cos(phi0Inner);
        rTmps[0] = yCenterOuterFlDownstrtIO - radOuterFlDownstrtIO*std::sin(phi0Outer);
        rTmps[1] = yCenterOuterFlDownstrtIO - radOuterFlDownstrtIO*std::sin(phi1Outer);
        rTmps[2] = yCenterInnerFlDownstrtIO - radInnerFlDownstrtIO*std::sin(phi1Inner);
        rTmps[3] = yCenterInnerFlDownstrtIO - radInnerFlDownstrtIO*std::sin(phi0Inner);
//        std::cerr << " At kPhi " << kPhi << "  Phi0 " << phi0 << "  Phi1 " << phi1 << " rZVector " << std::endl;
//        for (size_t kk=0; kk != 4; kk++) std::cerr << "	  " << rTmps[kk] << "	   " << 
//					  zTmps[kk] << " " << std::endl;
        G4GenericPolycone *aVolGP = new G4GenericPolycone(aNStr, 0.0, 360.0*CLHEP::degree, 4,
							  &rTmps[0], &zTmps[0]);
        G4LogicalVolume *aVolG = new G4LogicalVolume(aVolGP, myAlumIC, aNStr);
        new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolG, aNStr + std::string("_P"),
			  volMother, false, 1, true);
      }
      // we now put the outer part of the flange, 25 mm thick       
      zTmps[0] = zCenterFlDownstrtIO - radOuterFlDownstrtIO;
      rTmps[0] = radICDwnstrFlA;
      zTmps[1] = zTmps[0];
      rTmps[1] = yCenterOuterFlDownstrtIO + 0.010*CLHEP::mm;
      zTmps[2] = zCenterFlDownstrtIO - radInnerFlDownstrtIO;;
      rTmps[2] = yCenterInnerFlDownstrtIO + 0.010*CLHEP::mm;;
      zTmps[3] = zTmps[2];
      rTmps[3] = rTmps[0];
      std::string aNStrTmpO(header); aNStrTmpO += std::string("ICDwnstrFlA");
      fHorn2IC.push_back(aNStrTmpO);      
      G4GenericPolycone* aVolDwnstrFlA =
	   new G4GenericPolycone(aNStrTmpO, 0.0, 360.0*CLHEP::degree, 4, &rTmps[0], &zTmps[0]);
      G4LogicalVolume *aVolDwnstrFlAG = new G4LogicalVolume(aVolDwnstrFlA, myAlumOC, aNStrTmpO);
      new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolDwnstrFlAG, aNStrTmpO + std::string("_P"),
                                                volMother, false, 1, true);
      zEndICIOFl = zTmps[0];					

    } // End of IC downstream flange  
    {
      // Again, a polycone.
      const double thickOC = 16.0*CLHEP::mm;  
      zTmps[0] = zLocalDwnstrOCFlange;
      rTmps[0] = radInnerOCFl; // 634.0*CLHEP::mm;
      zTmps[1] = zTmps[0] + 108.76*CLHEP::mm;
      rTmps[1] = radInnerOCFl + 68.2*CLHEP::mm; // 702.2*CLHEP::mm;
      zTmps[2] = zTmps[0] + 138.2*CLHEP::mm;
      rTmps[2] = radInnerOCFl + 73.5*CLHEP::mm; // 707.5*CLHEP::mm;
      zTmps[3] = zTmps[0] + 297.4*CLHEP::mm;
      rTmps[3] = radInnerOCFl + 57.0*CLHEP::mm; // 691.0*CLHEP::mm;
      zTmps[4] = zTmps[0] + 359.1*CLHEP::mm;
      rTmps[4] = radInnerOCFl + 17.0*CLHEP::mm; // 651.0*CLHEP::mm;
      zTmps[5] = zTmps[0] + 376.0*CLHEP::mm;
      rTmps[5] = radInnerOCFl + 17.0*CLHEP::mm; // 651.0*CLHEP::mm;
      zTmps[6] = zTmps[0] + 404.0*CLHEP::mm;
      rTmps[6] = radInnerOCFl; // 634.0*CLHEP::mm;
      zTmps[7] = zTmps[0] + 404.0*CLHEP::mm;
      rTmps[7] = radInnerOCFl; // 634.0*CLHEP::mm;
      for (size_t kk=0; kk != 8; kk++) { 
         zTmps[kk+8] = zTmps[7 - kk];
	 rTmps[kk+8] = rTmps[7 - kk] + thickOC;
      }
      rTmps[8] = radInnerOCFl + 63.0*CLHEP::mm; // 697.0*CLHEP::mm;
      rTmps[9] = radInnerOCFl + 132.5*CLHEP::mm; // 766.5*CLHEP::mm;
      rTmps[10] = radInnerOCFl + 132.5*CLHEP::mm; // 766.5*CLHEP::mm;
      std::string aNStrTmpO(header); aNStrTmpO += std::string("OCDwnstrFl");
      G4GenericPolycone* aVolDwnstrFlA =
	   new G4GenericPolycone(aNStrTmpO, 0.0, 360.0*CLHEP::degree, 16, &rTmps[0], &zTmps[0]);
      G4LogicalVolume *aVolDwnstrFlAG = new G4LogicalVolume(aVolDwnstrFlA, myAlumOC, aNStrTmpO);
      new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolDwnstrFlAG, aNStrTmpO + std::string("_P"),
			volMother, false, 1, true);  
       zLocalStartOCEQ = zTmps[7]; 					    
    }  
    // 
    // The insulator ring  Drawing/part F10060437
    //
    {
      const double thickInsulator = (70.0 - 0.050)*CLHEP::mm;  // 50 microns clearance. Position of OC not that accurate. 
      const double radInnerInsul = radInnerOCFl; // 634.0*CLHEP::mm; 
      const double radOuterInsul = radInnerOCFl + 60.0*CLHEP::mm; // 694.0*CLHEP::mm;
      std::string aNStrTmp(header); aNStrTmp += std::string("Insul");
      G4Tubs* aVolOCInsulG = new G4Tubs(aNStrTmp, radInnerInsul, radOuterInsul,  
					0.5*thickInsulator, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolOCInsulGL = new G4LogicalVolume(aVolOCInsulG, myAlumina, aNStrTmp);
      std::cerr << " Placing insulator ring, from zLocalStartICEQ " << zLocalStartICEQ << std::endl;
      // 
      G4ThreeVector posTmp(0.0, 0.0, zLocalStartOCEQ + 0.5*thickInsulator + 0.025*CLHEP::mm);
      std::cerr << " .... zLocalStartICEQ after installation of the insulator ring .. " << zLocalStartICEQ << std::endl; 
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolOCInsulGL, aNStrTmp + std::string("_P"),
			volMother, false, 1, true);
    
      zLocalStartICEQ = posTmp[2] + 0.5*thickInsulator + 0.050*CLHEP::mm; // for the insulator ring. 
    }
    // 
    // The IC EQ Connecting flanges.  Two of them, although they are only one piece in drawing F10071385
    // This piece is holding together the Inner conductor to it's inner current equalizer section  
    //
    {
      const double thickCon1 = 23.0*CLHEP::mm;  
      const double thickCon2 = (45.0 - thickCon1 - 0.050)*CLHEP::mm;
      const double radInnerCon1 = radICDwnstrFlA + 0.6*CLHEP::mm; // 630.1*CLHEP::mm; 
      const double radOuterCon1 = radICDwnstrFlA + 67.5*CLHEP::mm; // 697.0*CLHEP::mm; 
      const double radInnerCon2 = radICDwnstrFlA - 59.5*CLHEP::mm; // 570.0*CLHEP::mm; 
      const double radOuterCon2 = radOuterCon1; 
      std::string aNStrTmp1(header); aNStrTmp1 += std::string("Con1ICICEQ");
      G4Tubs* aVolOC1G = new G4Tubs(aNStrTmp1, radInnerCon1, radOuterCon1,  
				    0.5*thickCon1, 0.0, 360.0*CLHEP::degree); 
      std::string aNStrTmp2(header); aNStrTmp2 += std::string("Con2ICICEQ");
      G4Tubs* aVolOC2G = new G4Tubs(aNStrTmp2, radInnerCon2, radOuterCon2,  
				    0.5*thickCon2, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolOC1GL = new G4LogicalVolume(aVolOC1G, myAlumOC, aNStrTmp1);
      G4LogicalVolume *aVolOC2GL = new G4LogicalVolume(aVolOC2G, myAlumOC, aNStrTmp2);
      //
      // We push this flange and IC EQ by 1.2 mm downstream, accumulated error of IC lengths..
      //
      G4ThreeVector posTmp1(0.0, 0.0,  zLocalStartICEQ + 0.5*thickCon1  + 0.05*CLHEP::mm); 
      std::cerr << " Zstart of Inner IC connect Flange to EQ IC1 " << posTmp1[2] - 0.5*thickCon1 
                << " Zend of of the downstream IC flange " << zEndICIOFl << std::endl;
      std::cerr << " Dist Zstart of Inner IC connect Flange to EQ IC1 " << posTmp1[2] - 0.5*thickCon1 - zZeroLocalCoord  
                << " and dist Zend of of the downstream IC flange " << zEndICIOFl - zZeroLocalCoord << std::endl;
      //
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp1, aVolOC1GL, aNStrTmp1 + std::string("_P"),
			volMother, false, 1, true);
      std::cerr << " Z position of the connecting flange, inner  " << posTmp1[2] << std::endl;					 
      G4ThreeVector posTmp2(0.0, 0.0, posTmp1[2] + 0.5*thickCon1 + 0.5*thickCon2 + 0.015*CLHEP::mm);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp2, aVolOC2GL, aNStrTmp2 + std::string("_P"),
			volMother, false, 1, true);
      std::cerr << " Z position of the connecting flange, outer  " << posTmp2[2] << std::endl;					 
      zLocalDwnstrICFlange = posTmp2[2] + 0.5*thickCon2 + 0.025*CLHEP::mm;
      //std::cout<<"zLocalDwnstrICFlange = "<<zLocalDwnstrICFlange<<std::endl;

      const double radInnerCon3 = radOuterCon1 + 0.015*CLHEP::mm; 
      const double radOuterCon3 = 715.0*CLHEP::mm;
      const double thickCon3 = 12.9*CLHEP::mm;
      std::string aNStrTmp3(header); aNStrTmp3 += std::string("Con3ICICEQ");
      G4Tubs* aVolOC3G = new G4Tubs(aNStrTmp3, radInnerCon3, radOuterCon3,  
				    0.5*thickCon3, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolOC3GL = new G4LogicalVolume(aVolOC3G, myAlumOC, aNStrTmp3);
      G4ThreeVector posTmp3(0.0, 0.0,  zLocalDwnstrICFlange - 0.5*thickCon3  + 0.0125*CLHEP::mm); // not a typo in sign 
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp3, aVolOC3GL, aNStrTmp3 + std::string("_P"),
			volMother, false, 1, true);
    }
    //
    // The current equalizer sections, subsection that are include in the mother volume.  
    // Start with the IC one. 
    
    fLengthCurrEqICInMotherHorn2 = (922.5 - 0.050)*CLHEP::mm; //This does not include the connecting flange. 
    // Could be used to compute correction to the magnetic field.  
    std::cerr << " ... Installing the current equalizer section for IC , Starting at Z " << 
             zLocalDwnstrICFlange << " (In Horn2 coord sys.),  " << std::endl 
	     << " .....  length of mother " << lengthMother << 
	     " fLengthCurrEqICInMotherHorn2 = " << fLengthCurrEqICInMotherHorn2 << std::endl;
    
    {
      const double thickFlDWICICEQ = 27.31*CLHEP::mm;  
      const double radInnerICICEQ = 707.0*CLHEP::mm; 
      const double radOuterICICEQ = 715.0*CLHEP::mm; 
      const double radInnerFlDWICICEQ = 707.0*CLHEP::mm;
      const double radOuterFlDWICICEQ = 730.0*CLHEP::mm;
      fRadInnerICCurrEqHorn2 =  radInnerICICEQ;
      fRadOuterICCurrEqHorn2 =  radOuterICICEQ;
      std::string aNStrTmp1(header); aNStrTmp1 += std::string("ICCurrEq");
      G4Tubs* aVolOC1G = new G4Tubs(aNStrTmp1, radInnerICICEQ, radOuterICICEQ,  
				    0.5*fLengthCurrEqICInMotherHorn2, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolOC1GL = new G4LogicalVolume(aVolOC1G, myAlumOC, aNStrTmp1);
      
      G4ThreeVector posTmp(0.0, 0.0, zLocalDwnstrICFlange + 0.5*fLengthCurrEqICInMotherHorn2 + 0.0125*CLHEP::mm);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolOC1GL, aNStrTmp1 + std::string("_P"),
			volMother, false, 1, true);
      std::string aNStrTmp2(header); aNStrTmp2 += std::string("ICCurrEqFlo");
      G4Tubs* aVolOC2G = new G4Tubs(aNStrTmp2, radInnerFlDWICICEQ, radOuterFlDWICICEQ,  
				    0.5*thickFlDWICICEQ, 0.0, 360.0*CLHEP::degree); 
      G4ThreeVector posTmp2(0.0, 0.0, posTmp[2] + 0.5*fLengthCurrEqICInMotherHorn2 +
                                      0.0125*CLHEP::mm + 0.5*thickFlDWICICEQ);
      G4LogicalVolume *aVolOC2GL = new G4LogicalVolume(aVolOC2G, myAlumOC, aNStrTmp2);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp2, aVolOC2GL, aNStrTmp2 + std::string("_P"),
			volMother, false, 1, true);
      fLengthCurrEqICInMotherHorn2 += thickFlDWICICEQ + 28.0*CLHEP::mm; // 
      //
      // for sake of completion, the 4 Strip-line connecting pads. 
      //
      const double angleHalfWPad = 0.131; // in radians 
      const double radOuterPaDWICICEQ = 760.0*CLHEP::mm;
      const double radInnerPaDWICICEQ = (730.0+0.015)*CLHEP::mm;
      const double thickPaDWICICEQ = thickFlDWICICEQ;
      std::string aNStrTmp3(header); aNStrTmp3 += std::string("ICCurrEqFlo");
      double angleHalfPad = M_PI/4.0;
      for (size_t kk=0; kk !=4; kk++) {
        std::ostringstream aStrStrTmpK3; aStrStrTmpK3 << "_" << kk;
	std::string  aNStrTmpK3(aNStrTmp3);  aNStrTmpK3 += aStrStrTmpK3.str();
        G4Tubs* aVolOC3G = new G4Tubs(aNStrTmpK3, radInnerPaDWICICEQ, radOuterPaDWICICEQ,  
				      0.5*thickPaDWICICEQ, angleHalfPad-angleHalfWPad, 2.0*angleHalfWPad);
        G4LogicalVolume *aVolOC3GL = new G4LogicalVolume(aVolOC3G, myAlumOC, aNStrTmpK3);
			 
        new G4PVPlacement((G4RotationMatrix *) 0, posTmp2, aVolOC3GL, aNStrTmpK3 + std::string("_P"),
			  volMother, false, 1, true);
    	angleHalfPad += M_PI/2.0;
      }
    } // End of IC Current equalizer section. 
    //
    // The outer current equalizer sections, subsection that are include in the mother volume.  
    // Drawing F10071400.   
    //
    fLengthCurrEqOCInMotherHorn2 = (973.2 - 32.5 - 0.050)*CLHEP::mm;
    std::cerr << " ... Installing the current equalizer section for oC , Starting at Z " << 
             zLocalStartOCEQ << " (In Horn2 coord sys.),  " << std::endl 
	     << " .....  length of mother " << lengthMother << 
	     " fLengthCurrEqOCInMotherHorn2 = " << fLengthCurrEqOCInMotherHorn2 << std::endl;
    
    {
      const double thickFl1 = 32.5*CLHEP::mm;  
      const double lengthTube = fLengthCurrEqOCInMotherHorn2;  
      const double radInnerFl1 = 714.0*CLHEP::mm; 
      const double radOuterFl1 = 766.5*CLHEP::mm; 
      const double radInnerTube = 758.5*CLHEP::mm; 
      const double radOuterTube = radOuterFl1;
      fRadInnerOCCurrEqHorn2 = radInnerTube;
      fRadOuterOCCurrEqHorn2 = radOuterTube; // Could be used for magnetic field correction. 
      std::string aNStrTmp1(header); aNStrTmp1 += std::string("OCCurrEqFl");
      G4Tubs* aVolOC1G = new G4Tubs(aNStrTmp1, radInnerFl1, radOuterFl1,  
				    0.5*thickFl1, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolOC1GL = new G4LogicalVolume(aVolOC1G, myAlumOC, aNStrTmp1);
      
      G4ThreeVector posTmp(0.0, 0.0, zLocalStartOCEQ + 0.5*thickFl1 + 0.025*CLHEP::mm);
      std::cerr << " ZStart of EQOC upstrs flange " << posTmp[2] - 0.5*thickFl1 << " length " << thickFl1 << std::endl;
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolOC1GL, aNStrTmp1 + std::string("_P"),
			volMother, false, 1, true);
      std::string aNStrTmp2(header); aNStrTmp2 += std::string("OCCurrEq");
      G4Tubs* aVolOC2G = new G4Tubs(aNStrTmp2, radInnerTube, radOuterTube,
				    0.5*lengthTube, 0.0, 360.0*CLHEP::degree);
      G4LogicalVolume *aVolOC2GL = new G4LogicalVolume(aVolOC2G, myAlumOC, aNStrTmp2);
      G4ThreeVector posTmp2(0.0, 0.0, posTmp[2] + 0.5*thickFl1 + 0.5*lengthTube + 0.0125*CLHEP::mm);
      std::cerr << " ZStart of EQOC upstrs body " << posTmp2[2] - 0.5*lengthTube << " length " << lengthTube << std::endl;
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp2, aVolOC2GL, aNStrTmp2 + std::string("_P"),
			volMother, false, 1, true);
						 
      const double thickFl2 = 27.5*CLHEP::mm;
      const double radInnerFl2 = 766.5*CLHEP::mm; 
      const double radOuterFl2 = 773.5*CLHEP::mm;
      std::string aNStrTmp3(header); aNStrTmp3 += std::string("OCCurrEqFld");
      G4Tubs* aVolOC3G = new G4Tubs(aNStrTmp3, radInnerFl2, radOuterFl2,
				    0.5*thickFl2, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolOC3GL = new G4LogicalVolume(aVolOC3G, myAlumOC, aNStrTmp3);
      G4ThreeVector posTmp3(posTmp2);
      posTmp3[2] += 0.5*lengthTube + 0.5*thickFl2 + 0.050*CLHEP::mm;
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp3, aVolOC3GL, aNStrTmp3 + std::string("_P"),
			volMother, false, 1, true);
      //
      // again, the downstream flange to connect the striplines and the pad
      //
      const double radOuterPaDWOCOCEQ = 811.5*CLHEP::mm;
      const double angleHalfWPad = (210.*CLHEP::mm)/radOuterPaDWOCOCEQ; // in radians 
      const double radInnerPaDWOCOCEQ = (773.5+0.015)*CLHEP::mm;
      const double thickPaDWOCOCEQ = thickFl2;
      std::string aNStrTmp4(header); aNStrTmp4 += std::string("ICCurrEqFlo");
      double angleHalfPad = M_PI/4.0;
      for (size_t kk=0; kk !=4; kk++) {
        std::ostringstream aStrStrTmpK4; aStrStrTmpK4 << "_" << kk;
	std::string  aNStrTmpK4(aNStrTmp4); aNStrTmpK4 += aStrStrTmpK4.str();
        G4Tubs* aVolOC4G = new G4Tubs(aNStrTmpK4, radInnerPaDWOCOCEQ, radOuterPaDWOCOCEQ,
				      0.5*thickPaDWOCOCEQ, angleHalfPad-angleHalfWPad, 2.0*angleHalfWPad);
        G4LogicalVolume *aVolOC4GL = new G4LogicalVolume(aVolOC4G, myAlumOC, aNStrTmpK4);

        new G4PVPlacement((G4RotationMatrix *) 0, posTmp3, aVolOC4GL, aNStrTmpK4 + std::string("_P"),
			  volMother, false, 1, true);
    	angleHalfPad += M_PI/2.0;				 
      }
      fLengthCurrEqOCInMotherHorn2 += thickFl1 + thickFl2;
    }
    } // End original conceptual design

    // The remaining downstream I/O conductor & stripline volumes for the standardized design
    if (sB) {

	// S-shaped IC section just after first downstream cylinder (after the neck and its expanding cone)
	const double radICSShapedCyl = 0.5*1014.93*CLHEP::mm;
	const double thickTotal = 12.70*CLHEP::mm;
	//std::cout<<"Curved IC section just after first downstream cylinder after neck+cone"<<std::endl;       
	{
	    const size_t nSegDownstrIO = 20;
	    const size_t nSegDownstrIOBy2 = nSegDownstrIO/2;
	    
	    const double radOuterDownstrtIO = 0.5*(radICSShapedCyl + thickTotal - radInnerInnerDw)*CLHEP::mm;
	    const double thickTotalBy2 = thickTotal*0.5;
	    const double radInnerDownstrtIO = radOuterDownstrtIO - 0.5*(thickTotal + thickInner);
	    const double phiStartInnerDownstrtIO = 0.0;
	    const double yCenterInnerDownstrtIO = radInnerInnerDw + thickInner + radInnerDownstrtIO; 
	    const double yCenterOuterDownstrtIO = radInnerInnerDw + radOuterDownstrtIO; 
	    const double zCenterDownstrtIO = zCoordLocalCurrent;
	    //std::cout<<"zCenterDownstrtIO = "<<zCenterDownstrtIO<<std::endl;
	    //std::cout<<"radInnerDownstrtIO = "<<radInnerDownstrtIO<<std::endl;
	    //std::cout<<"radOuterDownstrtIO = "<<radOuterDownstrtIO<<std::endl;
	    const double deltaPhiDownstrIO = (M_PI*0.5 - phiStartInnerDownstrtIO)/nSegDownstrIOBy2;
	    const double zOuterLengthDownstrtIO2 = 0.5*(4183.07 - 3842.28)*ratioOC*CLHEP::mm; // half length
	    const double zInnerLengthDownstrtIO2 = zOuterLengthDownstrtIO2 - thickTotalBy2;
	    const double zEndDownstrtIO = zCenterDownstrtIO + 2.0*zOuterLengthDownstrtIO2;
	    
	    for (size_t kPhi = 0; kPhi != nSegDownstrIO; kPhi++) {

		std::ostringstream aNStrStr; aNStrStr << header << "DownstrIOSect" << kPhi;
		std::string aNStr(aNStrStr.str());
		fHorn2IC.push_back(aNStr);

		const double phi0 = phiStartInnerDownstrtIO + kPhi*deltaPhiDownstrIO + 1.0e-5;
		const double phi1 = phi0 + deltaPhiDownstrIO - 2.0e-5;

		if (kPhi < nSegDownstrIOBy2) {
		    zTmps[0] = zCenterDownstrtIO + zInnerLengthDownstrtIO2*std::sin(phi0);
		    zTmps[1] = zCenterDownstrtIO + zOuterLengthDownstrtIO2*std::sin(phi0);
		    zTmps[2] = zCenterDownstrtIO + zOuterLengthDownstrtIO2*std::sin(phi1);
		    zTmps[3] = zCenterDownstrtIO + zInnerLengthDownstrtIO2*std::sin(phi1);
		} else {
		    zTmps[0] = zEndDownstrtIO - zInnerLengthDownstrtIO2*std::sin(phi0) - thickTotalBy2;
		    zTmps[1] = zEndDownstrtIO - zOuterLengthDownstrtIO2*std::sin(phi0) - thickTotalBy2;
		    zTmps[2] = zEndDownstrtIO - zOuterLengthDownstrtIO2*std::sin(phi1) - thickTotalBy2;
		    zTmps[3] = zEndDownstrtIO - zInnerLengthDownstrtIO2*std::sin(phi1) - thickTotalBy2;
		}

		rTmps[0] = yCenterInnerDownstrtIO - radInnerDownstrtIO*std::cos(phi0);
		rTmps[1] = yCenterOuterDownstrtIO - radOuterDownstrtIO*std::cos(phi0);
		rTmps[2] = yCenterOuterDownstrtIO - radOuterDownstrtIO*std::cos(phi1);
		rTmps[3] = yCenterInnerDownstrtIO - radInnerDownstrtIO*std::cos(phi1);		

		if (kPhi == nSegDownstrIOBy2-1) {
		    rTmps[3] = rTmps[2];
		} else if (kPhi == nSegDownstrIOBy2) {
		    rTmps[0] = rTmps[1];
		}

		if (kPhi == nSegDownstrIO-1) {
		    zTmps[2] = zEndDownstrtIO;
		    zTmps[3] = zTmps[2];
		}
		
		/*std::cout << "At kPhi " << kPhi << "  Phi0 " << phi0 << "  Phi1 " << phi1 << " rZVector " << std::endl;
		for (size_t kk=0; kk != 4; kk++) {
		    std::cout << "r = "<< rTmps[kk] << ", z = " << zTmps[kk] << std::endl;
		}
		*/
		
		G4GenericPolycone *aVolGP = new G4GenericPolycone(aNStr, 0.0, 360.0*CLHEP::degree, 4,
								  &rTmps[0], &zTmps[0]);
		G4LogicalVolume *aVolG = new G4LogicalVolume(aVolGP, myAlumIC, aNStr);
		new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolG, aNStr + std::string("_P"),
				  volMother, false, 1, true);

		fRInCoordCDRevisedHornB.push_back(rTmps[1]);
		fZCoordCDRevisedHornB.push_back(zTmps[0] - zZeroLocalCoord); // with respect to zZero. 
		fRMaxHornB.push_back(radOuterInner);

	    } // kPhi loop

	    // Keep track of downstream length, with a small shift
	    zCoordLocalCurrent += 2.0*zOuterLengthDownstrtIO2 + 0.025*CLHEP::mm;
	    
	}
	// IC cylinder just after downstream S-shape curve
	const double lengthICCurrEq = (4595.27 - 224.99 + 111.0 - 4183.07)*ratioOC*CLHEP::mm;
	{
	    const double lengthICCurrEqO2 = lengthICCurrEq*0.5;
	    const double radInnerICCurrEq = radICSShapedCyl;
	    const double radOuterICCurrEq = radInnerICCurrEq + thickTotal;
	    std::string aNStr(header); aNStr += std::string("ICCurrEq");
	    fHorn2IC.push_back(aNStr);
	    
	    G4Tubs* aVolICCurrEq = new G4Tubs(aNStr, radInnerICCurrEq, radOuterICCurrEq,
					      lengthICCurrEqO2, 0.0, 360.0*CLHEP::degree);
	    G4LogicalVolume* aVolICCurrEqL = new G4LogicalVolume(aVolICCurrEq, myAlumIC, aNStr);

	    G4ThreeVector pos(0.0, 0.0, zCoordLocalCurrent + lengthICCurrEqO2);
	    new G4PVPlacement((G4RotationMatrix *) 0, pos, aVolICCurrEqL, aNStr + std::string("_P"),
			      volMother, false, 1, true);

	    // Start, mid and end points along the cylinder
	    fRInCoordCDRevisedHornB.push_back(radOuterICCurrEq);
	    fZCoordCDRevisedHornB.push_back(zCoordLocalCurrent - zZeroLocalCoord);
	    fRMaxHornB.push_back(radOuterInner);

	    fRInCoordCDRevisedHornB.push_back(radOuterICCurrEq);
	    fZCoordCDRevisedHornB.push_back(zCoordLocalCurrent + lengthICCurrEqO2 - zZeroLocalCoord);
	    fRMaxHornB.push_back(radOuterInner);

	    fRInCoordCDRevisedHornB.push_back(radOuterICCurrEq);
	    fZCoordCDRevisedHornB.push_back(zCoordLocalCurrent + lengthICCurrEq - zZeroLocalCoord);
	    fRMaxHornB.push_back(radOuterInner);

	    // Update local z location
	    zCoordLocalCurrent = pos[2] + lengthICCurrEqO2 + 0.025*CLHEP::mm;

	}
	// OC downstream bend around ceramic ring: use 3 cylinders
	const double radiusOCB1 = radOuterOC + 97.22*CLHEP::mm; // 692.62*CLHEP::mm;
	const double radiusOCB2 = radOuterOC + 71.82*CLHEP::mm; // 667.22*CLHEP::mm;
	const double radiusOCB3 = radOuterOC + 189.3*CLHEP::mm; // 784.70*CLHEP::mm;
	const double thickOCB1 = 41.27*CLHEP::mm;
	// Scale this to avoid upstream overlaps if varying the OC length
	const double thickOCB2 = ratioOC < 1.0 ? 138.11*ratioOC*CLHEP::mm : 138.11*CLHEP::mm;
	const double thickOCB3 = 25.4*CLHEP::mm;
	//const double OCEndZStart = zZeroLocalCoord + spacerUstrFlange + lengthOC + 0.010*CLHEP::mm;
	{
	    // Extend radially
	    std::string aNStr1(header); aNStr1 += std::string("OCDSBend1");
	    G4Tubs* aVol1 = new G4Tubs(aNStr1, radInnerOC, radiusOCB1, 0.5*thickOCB1,
				       0.0, 360.0*CLHEP::degree);

	    G4LogicalVolume* aVol1L = new G4LogicalVolume(aVol1, myAlumOC, aNStr1);
	    G4ThreeVector pos1(0.0, 0.0, zLocalDwnstrOCFlange + thickOCB1*0.5);
	    new G4PVPlacement((G4RotationMatrix*) 0, pos1, aVol1L, aNStr1 + std::string("_P"),
			      volMother, false, 1, true);

	    // Extend longitudinally
	    std::string aNStr2(header); aNStr2 += std::string("OCDSBend2");
	    G4Tubs* aVol2 = new G4Tubs(aNStr2, radiusOCB2, radiusOCB1, 0.5*thickOCB2,
				       0.0, 360.0*CLHEP::degree);

	    G4LogicalVolume* aVol2L = new G4LogicalVolume(aVol2, myAlumOC, aNStr2);
	    G4ThreeVector pos2(0.0, 0.0, zLocalDwnstrOCFlange + thickOCB1 + thickOCB2*0.5);
	    new G4PVPlacement((G4RotationMatrix*) 0, pos2, aVol2L, aNStr2 + std::string("_P"),
			      volMother, false, 1, true);

	    // Extend radially again
	    std::string aNStr3(header); aNStr3 += std::string("OCDSBend3");
	    G4Tubs* aVol3 = new G4Tubs(aNStr3, radiusOCB2, radiusOCB3, 0.5*thickOCB3,
				       0.0, 360.0*CLHEP::degree);

	    G4LogicalVolume* aVol3L = new G4LogicalVolume(aVol3, myAlumOC, aNStr3);
	    G4ThreeVector pos3(0.0, 0.0, zLocalDwnstrOCFlange + thickOCB1 + thickOCB2 + thickOCB3*0.5);
	    new G4PVPlacement((G4RotationMatrix*) 0, pos3, aVol3L, aNStr3 + std::string("_P"),
			      volMother, false, 1, true);
	    
	}	
	// Short downstream inner conductor radial equalization section
	const double endICEqLength = 28.58*ratioOC*CLHEP::mm;
	{
	    // Extend radially
	    std::string aNStr(header); aNStr += std::string("ICEq");
	    G4Tubs* aVol = new G4Tubs(aNStr, radICSShapedCyl, radInnerOC, 0.5*endICEqLength,
				      0.0, 360.0*CLHEP::degree);

	    G4LogicalVolume* aVolL = new G4LogicalVolume(aVol, myAlumIC, aNStr);
	    G4ThreeVector pos(0.0, 0.0, zCoordLocalCurrent + 0.5*endICEqLength);
	    new G4PVPlacement((G4RotationMatrix*) 0, pos, aVolL, aNStr + std::string("_P"),
			      volMother, false, 1, true);
	}
	// Ceramic ring, assume alumina i.e. aluminium oxide (Al2O3)
	const double radiusCeramic = radInnerOC + 51.19*CLHEP::mm;
	const double thickCeramic = zCoordLocalCurrent - zLocalDwnstrOCFlange - thickOCB1;
	//std::cout<<"thickCeramic = "<<zCoordLocalCurrent<<" - "<<zLocalDwnstrOCFlange<<" - "
	//         <<thickOCB1<<" = "<<thickCeramic<<std::endl;
	G4Material* alumina = G4Material::GetMaterial("Alumina");
	{
	    std::string aNStr(header); aNStr += std::string("OCCeramic");
	    G4Tubs* aVol = new G4Tubs(aNStr, radInnerOC, radiusCeramic, 0.5*thickCeramic,
				      0.0, 360.0*CLHEP::degree);

	    G4LogicalVolume* aVolL = new G4LogicalVolume(aVol, alumina, aNStr);
	    G4ThreeVector pos(0.0, 0.0, zLocalDwnstrOCFlange + thickOCB1 + 0.5*thickCeramic);
	    new G4PVPlacement((G4RotationMatrix*) 0, pos, aVolL, aNStr + std::string("_P"),
			      volMother, false, 1, true);
	}
	// Flange sections after ceramic ring for stripline connection; use outer conductor aluminium
	const double radiusConn3 = radiusCeramic + 20.83*CLHEP::mm;
	const double lengthConn3End = 25.4*CLHEP::mm;
	const double lengthConn3 = 115.89*CLHEP::mm; // don't subtract lengthConn3End to give gap with OC
	const double zConn3 = zLocalDwnstrOCFlange + thickOCB1 + thickCeramic - lengthConn3End + 0.5*lengthConn3;
	const double lengthConn4 = 25.4*CLHEP::mm;
	// Assume same radial extent as outer conductor end piece, starting from ceramic outer radius
	const double radiusConn4 = radiusCeramic + (radiusOCB3 - radiusOCB2);
	{
	    std::string aNStr1(header); aNStr1 += std::string("Conn1");
	    G4Tubs* aVol1 = new G4Tubs(aNStr1, radInnerOC, radiusCeramic, 0.5*endICEqLength,
				       0.0, 360.0*CLHEP::degree);

	    G4LogicalVolume* aVol1L = new G4LogicalVolume(aVol1, myAlumOC, aNStr1);
	    G4ThreeVector pos1(0.0, 0.0, zCoordLocalCurrent + 0.5*endICEqLength);
	    new G4PVPlacement((G4RotationMatrix*) 0, pos1, aVol1L, aNStr1 + std::string("_P"),
			      volMother, false, 1, true);

	    std::string aNStr2(header); aNStr2 += std::string("Conn2");
	    G4Tubs* aVol2 = new G4Tubs(aNStr2, radICSShapedCyl, radiusCeramic, 0.5*endICEqLength,
				       0.0, 360.0*CLHEP::degree);

	    G4LogicalVolume* aVol2L = new G4LogicalVolume(aVol2, myAlumOC, aNStr2);
	    G4ThreeVector pos2(0.0, 0.0, zCoordLocalCurrent + 1.5*endICEqLength);
	    new G4PVPlacement((G4RotationMatrix*) 0, pos2, aVol2L, aNStr2 + std::string("_P"),
			      volMother, false, 1, true);

	    std::string aNStr3(header); aNStr3 += std::string("Conn3");
	    G4Tubs* aVol3 = new G4Tubs(aNStr3, radiusCeramic, radiusConn3, 0.5*lengthConn3,
				       0.0, 360.0*CLHEP::degree);

	    G4LogicalVolume* aVol3L = new G4LogicalVolume(aVol3, myAlumOC, aNStr3);
	    G4ThreeVector pos3(0.0, 0.0, zConn3);
	    new G4PVPlacement((G4RotationMatrix*) 0, pos3, aVol3L, aNStr3 + std::string("_P"),
			      volMother, false, 1, true);

	    std::string aNStr4(header); aNStr4 += std::string("Conn4");
	    G4Tubs* aVol4 = new G4Tubs(aNStr4, radiusCeramic, radiusConn4, 0.5*lengthConn4,
				       0.0, 360.0*CLHEP::degree);

	    G4LogicalVolume* aVol4L = new G4LogicalVolume(aVol4, myAlumOC, aNStr4);
	    G4ThreeVector pos4(0.0, 0.0, zConn3 + 0.5*lengthConn3 + 0.5*lengthConn4);
	    new G4PVPlacement((G4RotationMatrix*) 0, pos4, aVol4L, aNStr4 + std::string("_P"),
			      volMother, false, 1, true);

	    // Track starting z location and radii for the striplines
	    fZStartEngHornBStripL = pos4[2] + 0.5*lengthConn4;
	    fRInStartEngHornBStripL = radICSShapedCyl;
	    fROutStartEngHornBStripL = radiusConn4;
	}

    }

    for (size_t k=0; k != fZCoordCDRevisedHornB.size(); k++) {
      fZCoordCDRevisedHornB[k] += distUpstreamToBeginIC + 0.050*CLHEP::mm;
    }
  
    //
    // Check the exact R/Z coordinates...
    //
    std::cerr << " Dump of the R/Z map, accurate, for the magnetic field " << std::endl; 
    for (size_t k=0; k != fZCoordCDRevisedHornB.size(); k++) {
	std::cerr << "  " << k << " " << fRInCoordCDRevisedHornB[k] << " " << fZCoordCDRevisedHornB[k] << std::endl;
    }

}
void LBNEVolumePlacements::PlaceFinalLBNFConceptStripLinesConnectHornB() {

    // Standardized Horn B design
    if (GetUseStandardEngHornB()) {
	this->PlaceLBNFStandardHornBStriplines();
	return;
    }

    // No striplines are put in the conceptual engineering design
    if (fRadInnerICCurrEqHorn2 > 500.) {
    
      std::cerr << " Conceptual desing, October/November 2016,  Skipping the installation of the strip lines, " << 
                   " as they are no longer in the beam aperture. " << std::endl
		 << "  .... Also, we do not have the updated drawings yet. " << std::endl;
      return;
    }
    
    std::string header("LBNFConceptHornBStrpL");
    const LBNEVolumePlacementData *plDatMotherTunnel = this->Find(header, "Tunnel", 
                  "LBNEVolumePlacements::PlaceFinalLBNFConceptStripLinesConnectHornB");
    const LBNEVolumePlacementData *plDatMotherHorn2 = this->Find(header, "LBNFSimpleHorn2Container", 
                  "LBNEVolumePlacements::PlaceFinalLBNFConceptHornB");
	  
    const double lengthHornB = plDatMotherHorn2->fParams[2];
    const double lengthStripZone = 870.25; // Drawing F10060435
    const double lengthStripZoneEff = lengthStripZone - fLengthCurrEqOCInMotherHorn2; // Already placed, see above. 
    const double zPosStripZone = plDatMotherHorn2->fPosition[2] + 0.5*lengthHornB 
                                  + 0.5*lengthStripZoneEff + 0.1*CLHEP::mm;    		  
    G4Material *myAlum = G4Material::GetMaterial("Aluminum");
    G4Material *myAir = G4Material::GetMaterial("Air");
    // A mother volume for convenience of top/down declaration of the geometry. 
    const double halfWidthZone = 561. + 47.5*CLHEP::mm;  // Clearance of 45 + 2.5 mm  , for the container box of rotate olumes 
    const double halfHeightZone = 0.5*(1560. + 0.5*CLHEP::mm);  // set by thetotal height of the strip line system.  
    std::string aNStrTmp1(header); aNStrTmp1 += std::string("Mother");
    G4Box* aVolM = new G4Box(aNStrTmp1, halfWidthZone, halfHeightZone, 0.5*lengthStripZoneEff);  
    G4LogicalVolume *volMotherLoc = new G4LogicalVolume(aVolM, myAir, aNStrTmp1);
    G4ThreeVector posTmpM(0., 0.,  zPosStripZone); // ..
    G4LogicalVolume *volMother = plDatMotherTunnel->fCurrent;
    new G4PVPlacement((G4RotationMatrix *) 0, posTmpM, volMotherLoc, aNStrTmp1 + std::string("_P"),
                                                 volMother, false, 1, true);
    bool doInstallCurrEq = true;
    bool doInstallStrplConn = true;
    bool doInstallStrpl = true;
    //
    // The remaining of the current equalizer sections. 
    //
    const double lengthCurrEqOC = 501.0*mm;
    const double lengthCurrEqOCHere = lengthCurrEqOC - fLengthCurrEqOCInMotherHorn2 - 0.050*CLHEP::mm;
    double zLocalCurrent = -0.5*lengthStripZoneEff + 0.025*CLHEP::mm;    
    std::cerr << " .... zLocalCurrent Before placing Current eq " 
              << zLocalCurrent << " lengthCurrEqOCHere " << lengthCurrEqOCHere << std::endl;
    if (doInstallCurrEq) {
       std::string aNStr1(header); aNStr1 += std::string("OCCurrEq");
       G4Tubs* aVolOC1G = new G4Tubs(aNStr1, fRadInnerOCCurrEqHorn2, fRadOuterOCCurrEqHorn2,  
                        0.5*lengthCurrEqOCHere, 0.0, 360.0*CLHEP::degree); 
       G4LogicalVolume *aVolOC1GL = new G4LogicalVolume(aVolOC1G, myAlum, aNStr1);
       G4ThreeVector posTmp1(0., 0.,  zLocalCurrent+ 0.5*lengthCurrEqOCHere); 
       new G4PVPlacement((G4RotationMatrix *) 0, posTmp1, aVolOC1GL, aNStr1 + std::string("_P"),
                                                volMotherLoc , false, 1, true);
 
       std::string aNStr2(header); aNStr2 += std::string("ICCurrEq");
       G4Tubs* aVolIC2G = new G4Tubs(aNStr2, fRadInnerICCurrEqHorn2, fRadOuterICCurrEqHorn2,  
                        0.5*lengthCurrEqOCHere, 0.0, 360.0*CLHEP::degree); // No typo, length are now the same 
       G4LogicalVolume *aVolIC2GL = new G4LogicalVolume(aVolIC2G, myAlum, aNStr2);
       new G4PVPlacement((G4RotationMatrix *) 0, posTmp1, aVolIC2GL, aNStr2 + std::string("_P"),
                                                volMotherLoc , false, 1, true);
       zLocalCurrent = posTmp1[2] + 0.5*lengthCurrEqOCHere + 0.025*CLHEP::mm;
       std::cerr << " .... zLocalCurrent after placing Current eq " << zLocalCurrent << std::endl;
       //
       // Two flanges.
       // 
       const double thickFlg = 25.0*CLHEP::mm;
       zLocalCurrent -= 0.5*thickFlg; 					
       std::string aNStr3(header); aNStr3 += std::string("OCCurrEqFl");
       G4Tubs* aVolOC3G = new G4Tubs(aNStr3, fRadOuterOCCurrEqHorn2+0.025*CLHEP::mm, 561.*CLHEP::mm,  
                        0.5*thickFlg, 0.0, 360.0*CLHEP::degree); 
       G4LogicalVolume *aVolOC3GL = new G4LogicalVolume(aVolOC3G, myAlum, aNStr3);
       G4ThreeVector posTmp3(0., 0.,  zLocalCurrent); 
       new G4PVPlacement((G4RotationMatrix *) 0, posTmp3, aVolOC3GL, aNStr3 + std::string("_P"),
                                                volMotherLoc , false, 1, true);
 
       std::string aNStr4(header); aNStr4 += std::string("ICCurrEqFl");
       G4Tubs* aVolIC4G = new G4Tubs(aNStr4, fRadOuterICCurrEqHorn2+0.025*CLHEP::mm, 388.*CLHEP::mm,  
                        0.5*thickFlg, 0.0, 360.0*CLHEP::degree); // No typo, length are now the same 
       G4LogicalVolume *aVolIC4GL = new G4LogicalVolume(aVolIC4G, myAlum, aNStr4);
       new G4PVPlacement((G4RotationMatrix *) 0, posTmp3, aVolIC4GL, aNStr4 + std::string("_P"),
                                                volMotherLoc , false, 1, true);
       zLocalCurrent += 0.5*thickFlg  + 0.025*CLHEP::mm;
       std::cerr << " After installing current equal downstream flanges , zLocalCurrent " 
                 << zLocalCurrent << std::endl;
   }
   //
   // The connection stripline to flange of current equalizer. Drawing F10061024
   //
   const double thickConnPlate = 9.52*CLHEP::mm;
   if (doInstallStrplConn) {
     //
     // We two kinds : the flat plate that terminate the sripline, flushed with the dowstream face 
     // of the  OC/IC flange, and, a 90 section of tube, curved section 
     //  
     // First, these flat plates. They have cut corners, which we neglect, however, the total volume is correct
     //
     const double widthConnPlate = 200.0*CLHEP::mm;
     const double heightConnPlateO = 56.875*CLHEP::mm; // the flull value is 58, but the surface 
     const double heightConnPlateI = 48.75*CLHEP::mm; // the flull value is 50, but the surface 
      // taken by the cut corner is 15 x 15 mm sq. 
     std::string aNStr1OO(header); aNStr1OO += std::string("ConnFlatO");
     G4Box* aVol1OOG = new G4Box(aNStr1OO, 0.5*widthConnPlate, 0.5*heightConnPlateO, 0.5*thickConnPlate);   
     G4LogicalVolume *aVol1OOGL = new G4LogicalVolume(aVol1OOG, myAlum, aNStr1OO);
     std::string aNStr1II(header); aNStr1II += std::string("ConnFlatI");
     G4Box* aVol1IIG = new G4Box(aNStr1II, 0.5*widthConnPlate, 0.5*heightConnPlateI, 0.5*thickConnPlate);   
     G4LogicalVolume *aVol1IIGL = new G4LogicalVolume(aVol1IIG, myAlum, aNStr1II);
      const double radInnerCurveConnPlate = 45.0*CLHEP::mm;
     const double radOuterCurveConnPlate = radInnerCurveConnPlate + thickConnPlate + 0.025*CLHEP::mm;
     
     const double radLocConnPlateOC = 0.5*(1122. - heightConnPlateO)*CLHEP::mm;
     const double radLocConnPlateIC = 0.5*(662.3 + heightConnPlateI - 1.5)*CLHEP::mm; // a bit more room for the curved section
     // Trick to get the right dimensions.. 
     const double radLocConnCurvedOC = 0.5*(1005. - 0.050)*CLHEP::mm - 0.5*radOuterCurveConnPlate;
     const double radLocConnCurvedIC = 0.5*(871.42  - radOuterCurveConnPlate + 1.5)*CLHEP::mm; // tight fit, to be adjusted..
     zLocalCurrent += 0.5*thickConnPlate + 0.025*CLHEP::mm;
     std::cerr << " Before installing ConnFlat, zLocalCurrent " << zLocalCurrent << std::endl;
     for (int kPhi=0; kPhi != 4; kPhi++) {
        std::ostringstream phiOCStrStr; phiOCStrStr << (kPhi+1);
        std::ostringstream phiICStrStr; phiICStrStr << (kPhi+5);
        fRotHornBStrpLineConnFlatB[kPhi] = new G4RotationMatrix;
	const double anglePhiPlate = (kPhi+1)*M_PI/2. - M_PI/4.; 
	fRotHornBStrpLineConnFlatB[kPhi]->rotateZ(anglePhiPlate);
	double xLocalPlateOC = radLocConnPlateOC*std::cos(anglePhiPlate);
	double yLocalPlateOC = radLocConnPlateOC*std::sin(anglePhiPlate);
        G4ThreeVector posTmp1OC(xLocalPlateOC,  yLocalPlateOC, zLocalCurrent); 
        new G4PVPlacement(fRotHornBStrpLineConnFlatB[kPhi], posTmp1OC, 
	                     aVol1OOGL, aNStr1OO + phiOCStrStr.str() + std::string("_P"),
                                                volMotherLoc , false, kPhi+1, true);
	double xLocalPlateIC = radLocConnPlateIC*std::cos(anglePhiPlate);
	double yLocalPlateIC = radLocConnPlateIC*std::sin(anglePhiPlate);
        G4ThreeVector posTmp1IC(xLocalPlateIC,  yLocalPlateIC, zLocalCurrent); 
        new G4PVPlacement(fRotHornBStrpLineConnFlatB[kPhi], posTmp1IC, 
	                     aVol1IIGL, aNStr1II + phiICStrStr.str() + std::string("_P"),
                                                volMotherLoc , false, kPhi+1, true);
     }
     //
     // Now the curved one. We install first a 1/4 (phi) tube section in a box, the tube is rotated in the box, 
     // and then we place the box 2x2 times around.  The rotations can not be combined, since the origin of 
     // axis of rotation are spatially disctinct. We need to define the 1/4 tube in two distinct quadrant..
     //
     
     std::string aNStr2Q1(header); aNStr2Q1 += std::string("ConnCurvQ1");
     G4Tubs* aVolTQ1G = new G4Tubs(aNStr2Q1, radInnerCurveConnPlate, 
                        radInnerCurveConnPlate + thickConnPlate, 0.5*widthConnPlate, 180.*CLHEP::degree, 90.0*CLHEP::degree);   
     G4LogicalVolume *aVolTQ1GL = new G4LogicalVolume(aVolTQ1G, myAlum, aNStr2Q1);
     std::string aNStr2Q1M(aNStr2Q1); aNStr2Q1M += std::string("M");
     G4Box* aVolTQ1MG = new G4Box(aNStr2Q1M, 
                                0.5*(widthConnPlate + 0.025*CLHEP::mm), 
				0.5*(radOuterCurveConnPlate + 0.025*CLHEP::mm), 
				0.5*(radOuterCurveConnPlate + 0.025*CLHEP::mm));  
     G4LogicalVolume *aVolTQ1MGL = new G4LogicalVolume(aVolTQ1MG, myAir, aNStr2Q1M);
     G4ThreeVector posTmpQ1MOC(0., 0.5*(radOuterCurveConnPlate-0.0125*CLHEP::mm), 
	                             0.5*(radOuterCurveConnPlate-0.0125*CLHEP::mm));
     fRotHornBStrpLineRotY = new G4RotationMatrix();
     fRotHornBStrpLineRotY->rotateY(M_PI/2.);
     new G4PVPlacement(fRotHornBStrpLineRotY, posTmpQ1MOC, 
	                     aVolTQ1GL, aNStr2Q1 + std::string("_P"),
                                               aVolTQ1MGL  , false, 1, true);
//
// 2nd quadrant. 
//    
     std::string aNStr2Q2(header); aNStr2Q2 += std::string("ConnCurvQ2");
     G4Tubs* aVolTQ2G = new G4Tubs(aNStr2Q2, radInnerCurveConnPlate, 
                        radInnerCurveConnPlate + thickConnPlate, 0.5*widthConnPlate, 90.*CLHEP::degree, 90.0*CLHEP::degree);   
     G4LogicalVolume *aVolTQ2GL = new G4LogicalVolume(aVolTQ2G, myAlum, aNStr2Q2);
     std::string aNStr2Q2M(aNStr2Q2); aNStr2Q2M += std::string("M");
     G4Box* aVolTQ2MG = new G4Box(aNStr2Q2M, 
                                0.5*(widthConnPlate + 0.025*CLHEP::mm), 
				0.5*(radOuterCurveConnPlate + 0.025*CLHEP::mm), 
				0.5*(radOuterCurveConnPlate + 0.025*CLHEP::mm));  
     G4LogicalVolume *aVolTQ2MGL = new G4LogicalVolume(aVolTQ2MG, myAir, aNStr2Q2M);
     G4ThreeVector posTmpQ2MOC(0., -0.5*(radOuterCurveConnPlate-0.0125*CLHEP::mm), 
	                             0.5*(radOuterCurveConnPlate-0.0125*CLHEP::mm));
     new G4PVPlacement(fRotHornBStrpLineRotY, posTmpQ2MOC, 
	                     aVolTQ2GL, aNStr2Q1 + std::string("_P"),
                                               aVolTQ2MGL  , false, 1, true);
     
//     zLocalCurrent += radInnerCurveConnPlate - thickConnPlate + 0.025*CLHEP::mm;
     zLocalCurrent += -0.5*thickConnPlate + 0.5*radOuterCurveConnPlate + 0.025*CLHEP::mm;
     std::cerr << " After installing ConnFlat, zLocalCurrent " << zLocalCurrent << std::endl;
     for (int kPhi=0; kPhi != 4; kPhi++) {
     
        std::ostringstream phiOCStrStr; phiOCStrStr << (kPhi+1);
	const double anglePhiCurve = (kPhi + 1)*M_PI/2. - M_PI/4.; // Oriented right (hopefully) 
	double xLocalCurvedOC = radLocConnCurvedOC*std::cos(anglePhiCurve);
	double yLocalCurvedOC = radLocConnCurvedOC*std::sin(anglePhiCurve);
        G4ThreeVector posTmp1OC(xLocalCurvedOC,  yLocalCurvedOC, zLocalCurrent);
	if ((kPhi == 0) || (kPhi ==2)) {
           new G4PVPlacement(fRotHornBStrpLineConnFlatB[kPhi], posTmp1OC, 
	                     aVolTQ1MGL, aNStr2Q1M + phiOCStrStr.str() + std::string("_P"),
                                                volMotherLoc , false, kPhi + 1, true);
	} else { 
	
           new G4PVPlacement(fRotHornBStrpLineConnFlatB[kPhi], posTmp1OC, 
	                     aVolTQ2MGL, aNStr2Q2M + phiOCStrStr.str() + std::string("_P"),
                                                volMotherLoc , false, kPhi + 1, true);
	
	}
						
    }
     
     for (int kPhi=0; kPhi != 4; kPhi++) {
     
        std::ostringstream phiICStrStr; phiICStrStr << (kPhi+5);
	const double anglePhiCurve = (kPhi + 1)*M_PI/2. - M_PI/4.; // Oriented right (hopefully) 
	double xLocalCurvedIC = radLocConnCurvedIC*std::cos(anglePhiCurve);
	double yLocalCurvedIC = radLocConnCurvedIC*std::sin(anglePhiCurve);
        G4ThreeVector posTmp1IC(xLocalCurvedIC,  yLocalCurvedIC, zLocalCurrent);
	if ((kPhi == 0) || (kPhi ==2)) {
           new G4PVPlacement(fRotHornBStrpLineConnFlatB[kPhi], posTmp1IC, 
	                     aVolTQ2MGL, aNStr2Q2M + phiICStrStr.str() + std::string("_P"),
                                                volMotherLoc , false, kPhi + 1, true);
	} else {
           new G4PVPlacement(fRotHornBStrpLineConnFlatB[kPhi], posTmp1IC, 
	                     aVolTQ1MGL, aNStr2Q1M + phiICStrStr.str() + std::string("_P"),
                                                volMotherLoc , false, kPhi + 1, true);
	}
    }
    zLocalCurrent += 0.5*radOuterCurveConnPlate + 0.025*CLHEP::mm;
  }
   
   std::cerr << " Before installing 45 degree stripline plates, zLocalCurrent " << zLocalCurrent << std::endl;
   if (doInstallStrpl) {
     //
     // We start with the 45 (+- 90, +180) degree plate that are oriented along the beam direction. 
     // Same roration matrices as the connector plates. 
     // 
     const double length45Deg = 275.0*CLHEP::mm;
     const double width45Deg = 200*CLHEP::mm; 
     std::string aNStr45D(header); aNStr45D += std::string("45D");
     G4Box* aVol45DG = new G4Box(aNStr45D, 0.5*width45Deg, 0.5*thickConnPlate, 0.5*length45Deg);   
     G4LogicalVolume *aVol45DGL = new G4LogicalVolume(aVol45DG, myAlum, aNStr45D);
     const double radLoc45DegOC = 0.5*896.82*CLHEP::mm + 0.5*thickConnPlate;
     const double radLoc45DegIC = 0.5*871.45*CLHEP::mm - 0.5*thickConnPlate;
     zLocalCurrent += 0.5*length45Deg + 0.025*CLHEP::mm;
     std::cerr << " Before installing 45 degree stripline section, 2nd check, zLocalCurrent " << zLocalCurrent << std::endl;
     for (int kPhi=0; kPhi != 4; kPhi++) {
        std::ostringstream phiOCStrStr; phiOCStrStr << (kPhi+1);
        std::ostringstream phiICStrStr; phiICStrStr << (kPhi+5);
	const double anglePhiPlate = (kPhi+1)*M_PI/2. - M_PI/4.; 
	double xLocalPlateOC = radLoc45DegOC*std::cos(anglePhiPlate);
	double yLocalPlateOC = radLoc45DegOC*std::sin(anglePhiPlate);
        G4ThreeVector posTmp1OC(xLocalPlateOC,  yLocalPlateOC, zLocalCurrent); 
        new G4PVPlacement(fRotHornBStrpLineConnFlatB[kPhi], posTmp1OC, 
	                     aVol45DGL, aNStr45D + phiOCStrStr.str() + std::string("_P"),
                                                volMotherLoc , false, 1, true);
	double xLocalPlateIC = radLoc45DegIC*std::cos(anglePhiPlate);
	double yLocalPlateIC = radLoc45DegIC*std::sin(anglePhiPlate);
        G4ThreeVector posTmp1IC(xLocalPlateIC,  yLocalPlateIC, zLocalCurrent); 
        new G4PVPlacement(fRotHornBStrpLineConnFlatB[kPhi], posTmp1IC, 
	                     aVol45DGL, aNStr45D + phiICStrStr.str() + std::string("_P"),
                                                volMotherLoc , false, 1, true);
     }
     //
     // We move further downstream. This time, we simplify quite a bit.  The 45/2 bends that are up down 
     // neglected, instead, we just extend the flat part of the strip at bit longer, such that the mount of material 
     // is almost conserved.  No rotation.. Note: we are moving further radially...  
     //
     const double lengthLateral = 200.0*CLHEP::mm;
     const double widthLateral = 195*CLHEP::mm; //Approximate... Total length including arcs is ~242, 
          //   but some of it will go to the vertical 
     const double widthTopConn = 98.43*CLHEP::mm;
     std::string aNStrLat(header); aNStrLat += std::string("Lat");
     G4Box* aVolLatG = new G4Box(aNStrLat, 0.5*widthLateral, 0.5*thickConnPlate, 0.5*lengthLateral);   
     G4LogicalVolume *aVolLatGL = new G4LogicalVolume(aVolLatG, myAlum, aNStrLat);
     const double xLocalLatOC = 0.5*widthTopConn + 0.5*widthLateral;
     const double yLocalLatOC = 0.5*814. + 0.5*thickConnPlate;
     G4ThreeVector posLatOC(xLocalLatOC,  yLocalLatOC, zLocalCurrent); 
     new G4PVPlacement((G4RotationMatrix*) 0, posLatOC, 
	                     aVolLatGL, aNStrLat + std::string("OCTopR_P"),
                                                volMotherLoc , false, 1, true);
     posLatOC[0] *= -1.;					
     new G4PVPlacement((G4RotationMatrix*) 0, posLatOC, 
	                     aVolLatGL, aNStrLat + std::string("OCTopL_P"),
                                                volMotherLoc , false, 2, true);
     posLatOC[1] *= -1.;					
     posLatOC[0] *= -1.;					
     new G4PVPlacement((G4RotationMatrix*) 0, posLatOC, 
	                     aVolLatGL, aNStrLat + std::string("OCBotL_P"),
                                                volMotherLoc , false, 3, true);
     posLatOC[0] *= -1.;					
     new G4PVPlacement((G4RotationMatrix*) 0, posLatOC, 
	                     aVolLatGL, aNStrLat + std::string("OCBotR_P"),
                                                volMotherLoc , false, 4, true);
    
     const double xLocalLatIC = 22.2*CLHEP::mm + 0.5*widthLateral;
     const double yLocalLatIC = 0.5*770.5 + 0.5*thickConnPlate;
     G4ThreeVector posLatIC(xLocalLatIC,  yLocalLatIC, zLocalCurrent); 
     new G4PVPlacement((G4RotationMatrix*) 0, posLatIC, 
	                     aVolLatGL, aNStrLat + std::string("ICTopR_P"),
                                                volMotherLoc , false, 5, true);
     posLatIC[0] *= -1.;					
     new G4PVPlacement((G4RotationMatrix*) 0, posLatIC, 
	                     aVolLatGL, aNStrLat + std::string("ICTopL_P"),
                                                volMotherLoc , false, 6, true);
    
     posLatIC[0] *= -1.;					
     posLatIC[1] *= -1.;					
     new G4PVPlacement((G4RotationMatrix*) 0, posLatIC, 
	                     aVolLatGL, aNStrLat + std::string("ICBotR_P"),
                                                volMotherLoc , false, 7, true);
     posLatIC[0] *= -1.;					
     new G4PVPlacement((G4RotationMatrix*) 0, posLatIC, 
	                     aVolLatGL, aNStrLat + std::string("ICBotL_P"),
                                                volMotherLoc , false, 8, true);
    //
    // 8 vertical slabs.  All same height. 
    //
    const double heightLateral = 230.*CLHEP::mm; //Approximate... Include some of the length above and 
    // and below the top/bottom connector plates. 
     std::string aNStrVert(header); aNStrVert += std::string("Vert");
     G4Box* aVolVertG = new G4Box(aNStrVert, 0.5*thickConnPlate, 0.5*heightLateral, 0.5*lengthLateral);   
     G4LogicalVolume *aVolVertGL = new G4LogicalVolume(aVolVertG, myAlum, aNStrVert);
     const double xLocalVertOC = 0.5*98.425*CLHEP::mm - 0.5*thickConnPlate;
     const double xLocalVertIC = 0.5*54.*CLHEP::mm - 0.5*thickConnPlate;
     const double yLocalVertAll = 0.5*1282 - 0.5*heightLateral + 10.0*CLHEP::mm; //literally cutting corners a bit. 
     G4ThreeVector posVertOC(xLocalVertOC,  yLocalVertAll, zLocalCurrent); 
     new G4PVPlacement((G4RotationMatrix*) 0, posVertOC, 
	                     aVolVertGL, aNStrVert + std::string("OCTopR_P"),
                                                volMotherLoc , false, 1, true);
     posVertOC[0] *= -1.0;
     new G4PVPlacement((G4RotationMatrix*) 0, posVertOC, 
	                     aVolVertGL, aNStrVert + std::string("OCTopL_P"),
                                                volMotherLoc , false, 2, true);
     posVertOC[1] *= -1.0;
     posVertOC[0] *= -1.0;
     new G4PVPlacement((G4RotationMatrix*) 0, posVertOC, 
	                     aVolVertGL, aNStrVert + std::string("OCBotR_P"),
                                                volMotherLoc , false, 3, true);
     posVertOC[0] *= -1.0;
     new G4PVPlacement((G4RotationMatrix*) 0, posVertOC, 
	                     aVolVertGL, aNStrVert + std::string("OCBotL_P"),
                                                volMotherLoc , false, 4, true);
						
     G4ThreeVector posVertIC(xLocalVertIC,  yLocalVertAll, zLocalCurrent); 
     new G4PVPlacement((G4RotationMatrix*) 0, posVertIC, 
	                     aVolVertGL, aNStrVert + std::string("ICTopR_P"),
                                                volMotherLoc , false, 5, true);
     posVertIC[0] *= -1.0;
     new G4PVPlacement((G4RotationMatrix*) 0, posVertIC, 
	                     aVolVertGL, aNStrVert + std::string("ICTopL_P"),
                                                volMotherLoc , false, 6, true);
     posVertIC[1] *= -1.0;
     posVertIC[0] *= -1.0;
     new G4PVPlacement((G4RotationMatrix*) 0, posVertIC, 
	                     aVolVertGL, aNStrVert + std::string("ICBotR_P"),
                                                volMotherLoc , false, 7, true);
     posVertIC[0] *= -1.0;
     new G4PVPlacement((G4RotationMatrix*) 0, posVertIC, 
	                     aVolVertGL, aNStrVert + std::string("ICBotL_P"),
                                                volMotherLoc , false, 8, true);
     //
     // The jumper block 
     //
     const double widthJumpBlck = 98.5*CLHEP::mm;
     const double heightJumpBlck = 145.0*CLHEP::mm;
     const double lengthJumpBlck = 20.0*CLHEP::mm;
     const double yLocJumpBlck = 0.5*1215.0 - 0.5*heightJumpBlck;
     std::string aNStrJmp(header); aNStrJmp += std::string("JmpB");
     G4Box* aVolJmpG = new G4Box(aNStrJmp, 0.5*widthJumpBlck, 0.5*heightJumpBlck, 0.5*lengthJumpBlck);   
     G4LogicalVolume *aVolJmpGL = new G4LogicalVolume(aVolJmpG, myAlum, aNStrJmp);
     const double offZJmp =  0.5*lengthLateral + 0.5*lengthJumpBlck + 5.0*CLHEP::mm;
     G4ThreeVector posJmpTopFr(0.,  yLocJumpBlck, zLocalCurrent - offZJmp);
     new G4PVPlacement((G4RotationMatrix*) 0, posJmpTopFr, 
	                     aVolJmpGL, aNStrJmp + std::string("TopFr"),
                                                volMotherLoc , false, 1, true);
     G4ThreeVector posJmpTopBck(0.,  yLocJumpBlck, zLocalCurrent + offZJmp); 
     new G4PVPlacement((G4RotationMatrix*) 0, posJmpTopBck, 
	                     aVolJmpGL, aNStrJmp + std::string("TopBck"),
                                                volMotherLoc , false, 1, true);
     G4ThreeVector posJmpBotFr(0.,  -1.0*yLocJumpBlck, zLocalCurrent - offZJmp); 
     new G4PVPlacement((G4RotationMatrix*) 0, posJmpBotFr, 
	                     aVolJmpGL, aNStrJmp + std::string("BotFr"),
                                                volMotherLoc , false, 1, true);
     G4ThreeVector posJmpBotBck(0.,  -1.0*yLocJumpBlck, zLocalCurrent + offZJmp); 
     new G4PVPlacement((G4RotationMatrix*) 0, posJmpBotBck, 
	                     aVolJmpGL, aNStrJmp + std::string("BotBck"),
                                                volMotherLoc , false, 1, true);
     //
     // good enough for now.. 
     //
     
   }
}

void LBNEVolumePlacements::PlaceLBNFStandardHornBStriplines()
{
    if (!GetUseStandardHornBStriplines()) {
	std::cout<<"Leaving out striplines for standardized Horn B design"<<std::endl;
	return;
    }
    
    std::cout<<"Placing striplines for the standardized Horn B design"<<std::endl;
    std::string header("LBNFStandardEngHornBStripL");
    std::string containerName("LBNFHorn2StriplineContainer");
    const LBNEVolumePlacementData *plDatMother = this->Find(header, "LBNFSimpleHorn2Container",
							    "LBNEVolumePlacements::PlaceFinalLBNFConceptHornB");
    bool downstream(true);
    std::vector<G4ThreeVector> corners = this->PlaceLBNFStandardHornStriplines(plDatMother, header, containerName,
									       fZStartEngHornBStripL, fRInStartEngHornBStripL,
									       fROutStartEngHornBStripL, downstream);
    size_t nCorners = corners.size();
    fHornBStriplineCorners.clear();
    fHornBStriplineCorners.reserve(nCorners);
    std::vector<G4ThreeVector>::iterator iter;
    for (iter = corners.begin(); iter != corners.end(); ++iter) {
	fHornBStriplineCorners.push_back(*iter);
    }

}

// Function for placing the striplines for either Horn B or C, returning the vector of stripline corners for its field
std::vector<G4ThreeVector>
LBNEVolumePlacements::PlaceLBNFStandardHornStriplines(const LBNEVolumePlacementData* plDatMother, const std::string& header,
						      const std::string& containerName, double zStart,
						      double rStartIn, double rStartOut, bool downstream) {

    // Store the "corner" points of the striplines in the XY plane so that we know
    // where to place the field regions in LBNFMagneticFieldStriplines.
    // Z coordinates store the local center z position of each stripline plate
    int nCorners(18);
    std::vector<G4ThreeVector> corners;
    corners.reserve(nCorners);
    for (int j = 0; j < nCorners; j++) {
	// Initialize to zero; these will be set below, but not in sequential order
	corners.push_back(G4ThreeVector(0.0,0.0,0.0));
    }

    // If the striplines are upstream, we need to subtract (not add) z positions as we build the plates
    double zSign(1.0);
    if (!downstream) {zSign = -1.0;}
    
    G4LogicalVolume *volBaseMother = plDatMother->fCurrent;
    //std::cout<<"Start z of stripline volumes = "<<zStart<<std::endl;
    //std::cout<<"rIn = "<<rStartIn<<", rOut = "<<rStartOut<<std::endl;
    G4Material *myAlum = G4Material::GetMaterial("Aluminum");

    // Define a mother container volume that will store all of the stripline subvolumes below
    const double containerInnerRad = plDatMother->fParams[0];
    const double containerOuterRad = plDatMother->fParams[1];
    const double containerLength   = 0.5*plDatMother->fParams[2] - zSign*zStart;
    //std::cout<<"Stripline Container L = "<<containerLength<<", d1 = "<<plDatMother->fParams[2]<<", z = "<<zStart<<std::endl;
    
    G4Tubs* containerVol = new G4Tubs(containerName, containerInnerRad, containerOuterRad,
				      0.5*containerLength, 0.0, 360.0*CLHEP::degree);
    G4LogicalVolume* volMother = new G4LogicalVolume(containerVol, G4Material::GetMaterial("Air"), containerName);
    
    G4ThreeVector containerPos(0.0, 0.0, zStart + 0.5*zSign*containerLength);
    //std::cout<<"ContainerPos = "<<containerPos<<std::endl;
    
    new G4PVPlacement((G4RotationMatrix*) 0, containerPos, volMother, containerName + std::string("_P"),
		      volBaseMother, false, 1, true);
    
    // General stripline thickness and gaps between them
    const double thickStrip = 9.52*CLHEP::mm;

    // Four plates at 45 degrees around the outer conductor connecting flange
    std::string plateAStr(header); plateAStr += std::string("PlateA");
    const double plateAWidth  = 241.30*CLHEP::mm;
    const double plateAHeight = rStartOut - rStartIn;
    G4Box* plateA = new G4Box(plateAStr, 0.5*plateAWidth, 0.5*plateAHeight, 0.5*thickStrip);
    G4LogicalVolume* plateAL = new G4LogicalVolume(plateA, myAlum, plateAStr);
    const double plateAMidRadius = rStartOut - 0.5*plateAHeight;
    // The z position inside the container volume. All other z positions are relative to this
    const double zPlateA = 0.5*zSign*(thickStrip - containerLength);

    // Four sets of two "S-shaped" 45 degree striplines that connect to the plates
    std::string connAStr(header); connAStr += std::string("ConnA");
    // Longitudinal length extending outwards, rotated by 45 deg in the XY plane
    const double connALength = 158.75*CLHEP::mm;
    G4Box* connA = new G4Box(connAStr, 0.5*plateAWidth, 0.5*thickStrip, 0.5*connALength);
    G4LogicalVolume* connAL = new G4LogicalVolume(connA, myAlum, connAStr);
    const double connAMidRadius = plateAMidRadius - 0.5*plateAHeight + 0.5*thickStrip;
    const double zConnA = zPlateA + 0.5*zSign*(thickStrip + connALength);

    // Continuing the previous stripline volumes
    std::string connBStr(header); connBStr += std::string("ConnB");
    const double connBLength = 361.95*CLHEP::mm - connALength;
    const double connBWidth  = 311.34*CLHEP::mm;
    G4Box* connB = new G4Box(connBStr, 0.5*connBWidth, 0.5*thickStrip, 0.5*connBLength);
    G4LogicalVolume* connBL = new G4LogicalVolume(connB, myAlum, connBStr);
    const double zConnB = zConnA + 0.5*zSign*(connALength + connBLength);
    const double connABWidthDiff = 0.5*(connBWidth - plateAWidth);
    const double invSqrtTwo = 1.0/sqrt(2.0);
    const double connABWDcos45 = connABWidthDiff*invSqrtTwo;
    const double connABWDsin45 = connABWidthDiff*invSqrtTwo;
    //std::cout<<"connABWidthDiff = "<<connABWidthDiff<<std::endl;

    // Short inner vertical sections
    std::string connCStr(header); connCStr += std::string("ConnC");
    const double connCHeight = 210.0*CLHEP::mm;
    G4Box* connC = new G4Box(connCStr, 0.5*thickStrip, 0.5*connCHeight, 0.5*connBLength);
    G4LogicalVolume* connCL = new G4LogicalVolume(connC, myAlum, connCStr);
    //std::cout<<"ConnC dim: "<<thickStrip<<", "<<connCHeight<<", "<<connBLength<<std::endl;
    
    // Horizontal lines that extend radially outward from the mid-section
    std::string connDStr(header); connDStr += std::string("ConnD");
    const double connDWidth0 = 352.42*CLHEP::mm - 12.0*thickStrip;

    // Vertical sections from previous lines
    std::string connEStr(header); connEStr += std::string("ConnE");
    const double connEHeight0 = 655.64*CLHEP::mm - 17.0*thickStrip;

    // Horizontal lines towards y axis (x = 0)
    std::string connFStr(header); connFStr += std::string("ConnF");
    // Final upward lines terminating at y = +80 cm
    std::string connGStr(header); connGStr += std::string("ConnG");
    const double connGMaxY = 800.0*CLHEP::mm;
    
    for (int kPhi = 0; kPhi != 4; kPhi++) {

	std::ostringstream phiStr; phiStr << "Phi" << kPhi;
	const double anglePhi = (kPhi + 1)*M_PI*0.5 - 0.25*M_PI;
	const double cosPhi = std::cos(anglePhi);
	const double sinPhi = std::sin(anglePhi);

	// Plates on the outer ring inclined at 45 degrees in xy plane
	const double xPlate = plateAMidRadius*cosPhi;
	const double yPlate = plateAMidRadius*sinPhi;

	G4ThreeVector platePos(xPlate, yPlate, zPlateA);
	//std::cout<<"kPhi = "<<kPhi<<", phi = "<<anglePhi<<", pos = "
	//	   <<xPlate<<", "<<yPlate<<", "<<zPlateA<<std::endl;
	G4RotationMatrix* rotM = new G4RotationMatrix();
	rotM->rotateZ(anglePhi);
	new G4PVPlacement(rotM, platePos, plateAL, plateAStr + phiStr.str() + std::string("_P"),
			  volMother, false, 1, true);

	double cosSign(1.0), sinSign(1.0);
	if (kPhi == 1 || kPhi == 2) {cosSign = -1.0;}
	if (kPhi == 2 || kPhi == 3) {sinSign = -1.0;}

	// Sections containing two parallel connections for each plate
	for (int iPar = 0; iPar < 2; iPar++) {

	    std::ostringstream parStr; parStr << iPar;
	    
	    // First set of two parallel connections from each 45 deg plate that extend outward
	    const double connARad = iPar == 0 ? connAMidRadius:
		                                connAMidRadius + 2.0*(thickStrip/invSqrtTwo);
	    const double xConnA = connARad*cosPhi;
	    const double yConnA = connARad*sinPhi;

	    std::string connAParStr(connAStr);
	    connAParStr += parStr.str(); connAParStr += phiStr.str();

	    G4ThreeVector connAPos(xConnA, yConnA, zConnA);
	    new G4PVPlacement(rotM, connAPos, connAL, connAParStr + std::string("_P"),
			      volMother, false, 1, true);

	    // Continuing the 45 degree striplines, directly attached to the previous volumes
	    std::string connBParStr(connBStr);
	    connBParStr += parStr.str(); connBParStr += phiStr.str();

	    const double xConnB = xConnA + cosSign*connABWDcos45;
	    const double yConnB = yConnA - sinSign*connABWDsin45;
	    G4ThreeVector connBPos(xConnB, yConnB, zConnB);
	    new G4PVPlacement(rotM, connBPos, connBL, connBParStr + std::string("_P"),
			      volMother, false, 1, true);

	    // Diagonal field corners A12 and A11
	    if (kPhi == 0 && iPar == 0) {
		corners[10] = G4ThreeVector(xConnB+0.5*(connBWidth-thickStrip)*invSqrtTwo,
					    yConnB-0.5*(connBWidth+thickStrip)*invSqrtTwo,
					    zConnB);
		corners[11] = G4ThreeVector(xConnB-0.5*(connBWidth+thickStrip)*invSqrtTwo,
					    yConnB+0.5*(connBWidth-thickStrip)*invSqrtTwo,
					    zConnB);
	    }
	    // Diagonal field corner A13
	    if (kPhi == 0 && iPar == 1) {
		corners[12] = G4ThreeVector(xConnB-0.5*(connBWidth-thickStrip)*invSqrtTwo,
					    yConnB+0.5*(connBWidth+thickStrip)*invSqrtTwo,
					    zConnB);
	    }
	    
	    // Short inner vertical sections emanating from the 45 degree lines.
	    // These give small curvature gaps, but avoids using complicated shapes
	    std::string connCParStr(connCStr);
	    connCParStr += parStr.str(); connCParStr += phiStr.str();

	    const double connCDiff = (connBWidth + thickStrip)*invSqrtTwo;
	    const double xConnC = xConnB + cosSign*0.5*connCDiff;
	    const double yConnC = yConnB - sinSign*0.5*(connCDiff + connCHeight);
	    G4ThreeVector connCPos(xConnC, yConnC, zConnB);
	    //std::cout<<"kPhi = "<<kPhi<<", iPar = "<<iPar<<": connCPos = "<<connCPos<<std::endl;
	    new G4PVPlacement((G4RotationMatrix*) 0, connCPos, connCL,
			      connCParStr + std::string("_P"), volMother, false, 1, true);

	    // Horizontal lines that extend radially outward from the mid-section. They all have different
	    // radial lengths, so we need to create new volumes as we place them, unlike the previous shapes
	    std::string connDParStr(connDStr);
	    connDParStr += parStr.str(); connDParStr += phiStr.str();
	    
	    double connDExtent(0.0);
	    if (kPhi < 2) {
		connDExtent = connDWidth0 + 4.0*(1 - iPar)*thickStrip;
	    } else {
		connDExtent = connDWidth0 + 8.0*thickStrip;
	    }
		       
	    G4Box* connD = new G4Box(connDParStr, 0.5*connDExtent, 0.5*thickStrip, 0.5*connBLength);
	    G4LogicalVolume* connDL = new G4LogicalVolume(connD, myAlum, connDParStr);

	    const double xConnD = xConnC + 0.5*cosSign*(thickStrip + connDExtent);
	    const double yConnD = yConnC + 0.5*sinSign*(thickStrip - connCHeight);
	    G4ThreeVector connDPos(xConnD, yConnD, zConnB);
	    new G4PVPlacement((G4RotationMatrix*) 0, connDPos, connDL, connDParStr + std::string("_P"),
			      volMother, false, 1, true);

	    // Field corners A14, A15 and A16
	    if (kPhi == 0 && iPar == 1) {
		corners[13] = G4ThreeVector(xConnD-0.5*connDExtent, yConnC+0.5*connCHeight,  zConnB);
		corners[14] = G4ThreeVector(xConnD-0.5*connDExtent, yConnD+0.5*thickStrip, zConnB);
		corners[15] = G4ThreeVector(xConnD+0.5*connDExtent-thickStrip, yConnD+0.5*thickStrip, zConnB);
	    }
	    
	    // Vertical sections from the radial mid-sections
	    std::string connEParStr(connEStr);
	    connEParStr += parStr.str(); connEParStr += phiStr.str();

	    double connEHeight(0.0);
	    if (kPhi < 2) {
		connEHeight = connEHeight0 + 4.0*(1 - iPar)*thickStrip;
	    } else {
		connEHeight = connEHeight0 + (12.0 + 4.0*iPar)*thickStrip;
	    }

	    G4Box* connE = new G4Box(connEParStr, 0.5*thickStrip, 0.5*connEHeight, 0.5*connBLength);
	    G4LogicalVolume* connEL = new G4LogicalVolume(connE, myAlum, connEParStr);

	    const double xConnE = xConnD + 0.5*cosSign*(connDExtent - thickStrip);
	    const double yConnE = yConnD + 0.5*(connEHeight + thickStrip);
	    G4ThreeVector connEPos(xConnE, yConnE, zConnB);
	    new G4PVPlacement((G4RotationMatrix*) 0, connEPos, connEL, connEParStr + std::string("_P"),
			      volMother, false, 1, true);

	    // Field corner A17
	    if (kPhi == 0 && iPar == 1) {
		corners[16] = G4ThreeVector(xConnE-0.5*thickStrip, yConnE+0.5*connEHeight, zConnB);
	    }
	    // Field corner A4
	    if (kPhi == 3 && iPar == 1) {
		corners[3] = G4ThreeVector(xConnE+0.5*thickStrip, yConnE+0.5*connEHeight+thickStrip, zConnB);
	    }

	    // Horizontal sections leading back to the y axis (x = 0)
	    std::string connFParStr(connFStr);
	    connFParStr += parStr.str(); connFParStr += phiStr.str();

	    double connFExtent(0.0);
	    if (kPhi < 2) {
		connFExtent = fabs(xConnE) - 2.0*(1 - iPar)*thickStrip;
	    } else {
		connFExtent = fabs(xConnE) - 2.0*(3 + iPar)*thickStrip;
	    }

	    G4Box* connF = new G4Box(connFParStr, 0.5*connFExtent, 0.5*thickStrip, 0.5*connBLength);
	    G4LogicalVolume* connFL = new G4LogicalVolume(connF, myAlum, connFParStr);

	    const double xConnF = xConnE - 0.5*cosSign*(connFExtent - thickStrip);
	    const double yConnF = yConnE + 0.5*(connEHeight + thickStrip);
	    G4ThreeVector connFPos(xConnF, yConnF, zConnB);
	    new G4PVPlacement((G4RotationMatrix*) 0, connFPos, connFL, connFParStr + std::string("_P"),
			      volMother, false, 1, true);

	    // Field corner A18
	    if (kPhi == 0 && iPar == 1) {
		corners[17] = G4ThreeVector(0.0, yConnF-0.5*thickStrip, zConnB);
	    }
	    
	    // Final vertical sections going upwards, near x = 0
	    std::string connGParStr(connGStr);
	    connGParStr += parStr.str(); connGParStr += phiStr.str();

	    const double connGHeight = connGMaxY - yConnF + 0.5*thickStrip;
	    G4Box* connG = new G4Box(connGParStr, 0.5*thickStrip, 0.5*connGHeight, 0.5*connBLength);
	    G4LogicalVolume* connGL = new G4LogicalVolume(connG, myAlum, connGParStr);

	    const double xConnG = xConnF - 0.5*cosSign*(connFExtent - thickStrip);
	    const double yConnG = yConnF + 0.5*(connGHeight + thickStrip);
	    G4ThreeVector connGPos(xConnG, yConnG, zConnB);
	    new G4PVPlacement((G4RotationMatrix*) 0, connGPos, connGL, connGParStr + std::string("_P"),
			      volMother, false, 1, true);
	    
	    // Field corner A1
	    if (kPhi == 0 && iPar == 1) {
		corners[0] = G4ThreeVector(0.0, yConnG+0.5*connGHeight, zConnB);
	    }
	    // Field corners A2 and A3
	    if (kPhi == 3 && iPar == 1) {
		corners[1] = G4ThreeVector(xConnG+0.5*thickStrip, yConnG+0.5*connGHeight, zConnB);
		corners[2] = G4ThreeVector(xConnG+0.5*thickStrip, yConnG-0.5*connGHeight, zConnB);
	    }

	    // Remaining striplines that are sandwiched between the others, originating on the x axis
	    if (kPhi < 2 && iPar == 0) {

		// Horizontal section extending outwards along the x axis
		std::string connDXParStr(connDStr);
		connDXParStr += std::string("X"); connDXParStr += phiStr.str();

		const double connDXExtent = connDWidth0 + 7.0*thickStrip;
		G4Box* connDX = new G4Box(connDXParStr, 0.5*connDXExtent, 0.5*thickStrip, 0.5*connBLength);
		G4LogicalVolume* connDXL = new G4LogicalVolume(connDX, myAlum, connDXParStr);

		const double xConnDX = xConnC + 0.5*cosSign*(connDXExtent - thickStrip);
		G4ThreeVector connDXPos(xConnDX, 0.0, zConnB);
		new G4PVPlacement((G4RotationMatrix*) 0, connDXPos, connDXL, connDXParStr + std::string("_P"),
				  volMother, false, 1, true);

		// Vertical section
		std::string connEXParStr(connEStr);
		connEXParStr += std::string("X"); connEXParStr += phiStr.str();

		const double connEXHeight = connEHeight0 + 8.0*thickStrip;
		G4Box* connEX = new G4Box(connEXParStr, 0.5*thickStrip, 0.5*connEXHeight, 0.5*connBLength);
		G4LogicalVolume* connEXL = new G4LogicalVolume(connEX, myAlum, connEXParStr);

		const double xConnEX = xConnDX + 0.5*cosSign*(connDXExtent - thickStrip);
		const double yConnEX = 0.5*(connEXHeight + thickStrip);
		G4ThreeVector connEXPos(xConnEX, yConnEX, zConnB);
		new G4PVPlacement((G4RotationMatrix*) 0, connEXPos, connEXL, connEXParStr + std::string("_P"),
				  volMother, false, 1, true);

		// Horizontal section towards y (x=0) axis
		std::string connFXParStr(connFStr);
		connFXParStr += std::string("X"); connFXParStr += phiStr.str();

		const double connFXExtent = fabs(xConnEX) - 4.0*thickStrip;
		G4Box* connFX = new G4Box(connFXParStr, 0.5*connFXExtent, 0.5*thickStrip, 0.5*connBLength);
		G4LogicalVolume* connFXL = new G4LogicalVolume(connFX, myAlum, connFXParStr);

		const double xConnFX = xConnEX - 0.5*cosSign*(connFXExtent - thickStrip);
		const double yConnFX = yConnEX + 0.5*(connEXHeight + thickStrip);
		G4ThreeVector connFXPos(xConnFX, yConnFX, zConnB);
		new G4PVPlacement((G4RotationMatrix*) 0, connFXPos, connFXL, connFXParStr + std::string("_P"),
				  volMother, false, 1, true);

		// Final vertical section towards y = +80 cm
		std::string connGXParStr(connGStr);
		connGXParStr += std::string("X"); connGXParStr += phiStr.str();

		const double connGXHeight = connGMaxY - yConnFX + 0.5*thickStrip;
		G4Box* connGX = new G4Box(connGXParStr, 0.5*thickStrip, 0.5*connGXHeight, 0.5*connBLength);
		G4LogicalVolume* connGXL = new G4LogicalVolume(connGX, myAlum, connGXParStr);

		const double xConnGX = xConnFX - 0.5*cosSign*(connFXExtent - thickStrip);
		const double yConnGX = yConnFX + 0.5*(connGXHeight + thickStrip);
		G4ThreeVector connGXPos(xConnGX, yConnGX, zConnB);
		new G4PVPlacement((G4RotationMatrix*) 0, connGXPos, connGXL, connGXParStr + std::string("_P"),
				  volMother, false, 1, true);
		
	    }

	} // iPar

    } // kPhi

    // Mirror image (y < 0) corner points
    G4ThreeVector A4  = corners[3];
    G4ThreeVector A15 = corners[14];
    corners[4] = G4ThreeVector(A4.x(), -A15.y(), zConnB); // A5
    corners[5] = G4ThreeVector(A15.x(),-A15.y(), zConnB); // A6
    G4ThreeVector A14 = corners[13];
    corners[6] = G4ThreeVector(A14.x(),-A14.y(), zConnB); // A7
    G4ThreeVector A13 = corners[12];
    corners[7] = G4ThreeVector(A13.x(),-A13.y(), zConnB); // A8
    G4ThreeVector A12 = corners[11];
    corners[8] = G4ThreeVector(A12.x(),-A12.y(), zConnB); // A9
    G4ThreeVector A11 = corners[10];
    corners[9] = G4ThreeVector(A11.x(),-A11.y(), zConnB); // A10

    /*for (size_t jk = 0; jk < corners.size(); jk++) {
	std::cout<<"Corner "<<jk+1<<" = "<<corners[jk]<<std::endl;
    }
    */
    
    // Store container volume parameters and common stripline sizes
    LBNEVolumePlacementData info;
    info.initialize();
    info.fIsPlaced = true;
    info.fParams.resize(7);
    info.fParams[0] = containerOuterRad;
    info.fParams[1] = containerLength;
    info.fParams[2] = plDatMother->fParams[2] - containerLength;
    info.fParams[3] = thickStrip;  // stripline thickness
    info.fParams[4] = connALength;
    info.fParams[5] = connBLength;
    info.fParams[6] = plateAWidth; // xy width of 45 deg plates directly connected to OC
    info.fCurrent = volMother;
    fSubVolumes.insert(std::pair<G4String, LBNEVolumePlacementData>(G4String(containerName.c_str()), info));

    return corners;
    
}

void LBNEVolumePlacements::PlaceFinalLBNFConceptHornC() {

    std::cerr << " LBNEVolumePlacements::PlaceFinalLBNFConceptHornC In progress...Drawing F10071767  " <<std::endl; 
    fZCoordCDRevisedHornC.clear();
    fRInCoordCDRevisedHornC.clear();
    fRMaxHornC.clear();
    
    // Boolean for using the standardized Horn C engineering design
    bool sC = GetUseStandardEngHornC();
    std::cout<<"Using standardized Horn C?"<<(int)sC<<std::endl;

    const double in = 25.4*CLHEP::mm;
    const std::string header("LBNFConceptHornC");
    const LBNEVolumePlacementData *plDatMother = this->Find(header, "LBNFSimpleHorn3Container", 
                  "LBNEVolumePlacements::PlaceFinalLBNFConceptHornC");
    G4LogicalVolume *volMother = plDatMother->fCurrent;
    const double lengthMother = plDatMother->fParams[2];
    const double zShiftMotherCoords = 0.005*CLHEP::mm; // We have little room in this case.. 

    const size_t nSegUpstrIO = 20;
    const double distUpstrCurrEQToBeginIC = sC ? 1340.0*CLHEP::mm : (926.0 + 0.025)*CLHEP::mm;

    // Ad-hoc z shift correction to align polygons for the standardized Horn C, since
    // PreparePolyconForConceptHornC() assumes dimensions and positions that are different
    const double zMotherShift = (926.0*CLHEP::mm - distUpstrCurrEQToBeginIC);

    const double deltaPhiUpstrIO = M_PI/nSegUpstrIO;
    const double radOuterUpstIO = 131.254*CLHEP::mm; // Drawing F10071765 accurate to ~100 microns 
    const double radInnerUpstIO = 125.25*CLHEP::mm; //
    const double radInnerInner = sC ? 270.0*CLHEP::mm : 284.0*CLHEP::mm;
    const double thickInner = 4.0*CLHEP::mm;
    fThickICDRevisedHornC = thickInner; // for the magnetic field accurate definition of fiducials.

    const double zZeroLocalCoord = -0.5*lengthMother + distUpstrCurrEQToBeginIC + 0.010*CLHEP::mm;
    const double zStartUpstrIOC = zZeroLocalCoord - radOuterUpstIO - 1.050*CLHEP::mm; // 1 mm from the clearance def. in mother volume
    
    // Variables for the upstream sections for the standardized horn that are used in various places
    const double lengthICCurrEq = (549.28 - 225.09)*CLHEP::mm;
    const double lengthICCurrEqO2 = lengthICCurrEq*0.5;
    const double radICSShapedCyl = 507.47*CLHEP::mm;
    const double thickTotal = 12.70*CLHEP::mm;
    const double radInnerICCurrEq = radICSShapedCyl;
    const double radOuterICCurrEq = radInnerICCurrEq + thickTotal;

    const double zStartUpstrIO = zZeroLocalCoord - 1.0*CLHEP::mm;
    const double zOuterLengthUpstrIO2 = 0.5*(225.09 + 90.31)*CLHEP::mm; // half length of S-shape
    const double zEndUpstrIO = zStartUpstrIO - 2.0*zOuterLengthUpstrIO2;

    // Outer conductor radii and length
    const double radInnerOC = sC ? fHornCOCInRad : 634.0*CLHEP::mm;
    const double radOuterOC = sC ? radInnerOC + 25.4*CLHEP::mm : 650.0*CLHEP::mm;
    const double lengthOCBody = sC ? fHornCOCLength : (1682.606 - 0.250)*CLHEP::mm;
    // Ratio of actual conductor length with nominal value. Ignore the upstream inner conductor (IC) S-shape
    // region, which remains fixed for all OC lengths, and rescale the rest of the downstream IC sections
    const double deltaL = lengthICCurrEq + 2.0*zOuterLengthUpstrIO2;
    const double ratioOC = sC ? (lengthOCBody - deltaL)/(fStandHornCOCLength - deltaL) : 1.0;
    std::cout<<"HornC OC length = "<<lengthOCBody<<" mm, nominal = "<<fStandHornCOCLength
	     <<" mm, deltaL = "<<deltaL<<" mm, ratio = "<<ratioOC<<std::endl;
    
    std::cerr << " .....Mother Volume name " << volMother->GetName() << "  zShiftMother "
	      << zShiftMotherCoords << ", zZeroLocalCoord " << zZeroLocalCoord << std::endl;
    
    std::vector<double> zTmps(10, 0.0); std::vector<double> rTmps(10, 0.0); // more room for later
    G4ThreeVector zeroC(0.0, 0.0, 0.0);
    
    G4Material *myAlumina = G4Material::GetMaterial("Alumina");      
    G4Material *myAlumIC = G4Material::GetMaterial(fHorn3InnerCondMat.c_str());
    G4Material *myAlumOC = G4Material::GetMaterial(fHorn3AllCondMat.c_str());
    if (fHorn3AllCondMat.find("Alum") != std::string::npos) {
	myAlumina = G4Material::GetMaterial(fHorn3AllCondMat.c_str());
    }
    G4Material *myWater = 0;
    if (fWaterLayerThickInHorns > 1.0e-6) {myWater = G4Material::GetMaterial("Water");}

    const size_t nSegUpstrIOBy2 = nSegUpstrIO/2;

    // Original conceptual design
    if (!sC) {

    fZCoordCDRevisedHornC.resize(nSegUpstrIOBy2);
    fRInCoordCDRevisedHornC.resize(nSegUpstrIOBy2);
    fRMaxHornC.resize(nSegUpstrIOBy2);

    for (size_t kPhi = 0; kPhi != nSegUpstrIO; kPhi++ ) {
      std::ostringstream aNStrStr; aNStrStr <<  header << "UpstrIOSect" << kPhi; 
      std::string aNStr(aNStrStr.str());
      fHorn2IC.push_back(aNStr);      // Why not switch to fHorn3IC?
      fHorn3IC.push_back(aNStr);      // Added 20220210 -Pierce Weatherly
      const double phi0 = kPhi*deltaPhiUpstrIO + 1.0e-5;
      const double phi1 = phi0 + deltaPhiUpstrIO - 2.0e-5;
      zTmps[0] = zStartUpstrIOC + radOuterUpstIO - radOuterUpstIO*std::sin(phi1);
      zTmps[1] = zStartUpstrIOC + radOuterUpstIO - radOuterUpstIO*std::sin(phi0);
      zTmps[2] = zStartUpstrIOC + radOuterUpstIO - radInnerUpstIO*std::sin(phi0);
      zTmps[3] = zStartUpstrIOC + radOuterUpstIO - radInnerUpstIO*std::sin(phi1);
      rTmps[0] = radInnerInner + radOuterUpstIO - radOuterUpstIO*std::cos(phi1);
      rTmps[1] = radInnerInner + radOuterUpstIO - radOuterUpstIO*std::cos(phi0);
      rTmps[2] = radInnerInner + thickInner + radInnerUpstIO - radInnerUpstIO*std::cos(phi0);
      rTmps[3] = radInnerInner + thickInner + radInnerUpstIO - radInnerUpstIO*std::cos(phi1);
      // std::cerr << " At kPhi " << kPhi << "  Phi0 " << phi0 << "  Phi1 " << phi1 << " rZVector " << std::endl;
      // for (size_t kk=0; kk != 4; kk++) std::cerr << "     " << rTmps[kk] << "      " <<
      // zTmps[kk] << " " << std::endl;
      G4GenericPolycone *aVolGP = new G4GenericPolycone(aNStr, 0.0, 360.0*CLHEP::degree, 4, &rTmps[0], &zTmps[0]);
      G4LogicalVolume *aVolG = new G4LogicalVolume(aVolGP, myAlumIC, aNStr);
      new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolG, aNStr + std::string("_P"),
			volMother, false, 1, true);
      if (kPhi < nSegUpstrIO/2) {
         fRInCoordCDRevisedHornC[nSegUpstrIOBy2 - 1 - kPhi] = rTmps[1];
         fZCoordCDRevisedHornC[nSegUpstrIOBy2 - 1 - kPhi] = zTmps[1] - zZeroLocalCoord; // with respect to zZero.
	 fRMaxHornC[nSegUpstrIOBy2 - 1 - kPhi] = radOuterOC;
	 // In local coordinate of the mother volume.  
      }					
    }
    //
    // The IC Upstream Out transition flange, nicely curved in the real model... We approximate
    // by a polycone. 
    //
    const double radOuterICFlTr = 628.0*CLHEP::mm; 
    const double radInnerICFlTr = 538.5*CLHEP::mm;
    {
      zTmps.resize(20); rTmps.resize(20);
      const double radInnerBig = 40.0*CLHEP::mm;
      const double radOuterSmall = 15.0*CLHEP::mm;
      const size_t numPtsBig = 8; 
      const size_t numPtsSmall = 4;
      const double phiStepBig = (M_PI/2)/numPtsBig;
      const double phiStepSmall = (M_PI/2)/numPtsSmall;
      for (size_t i=0; i!= numPtsBig+1; i++) {
       const double phiC = i*phiStepBig;
       zTmps[i] = radInnerBig*std::sin(phiC);
       rTmps[i] = radInnerICFlTr + radInnerBig - radInnerBig*std::cos(phiC);
      }
      zTmps[numPtsBig+1] = zTmps[numPtsBig];
      rTmps[numPtsBig+1] = radOuterICFlTr;
      zTmps[numPtsBig+2] = 15.0*CLHEP::mm;
      rTmps[numPtsBig+2] = radOuterICFlTr;
      for (size_t i=0; i != (numPtsSmall+1); i++) {
        const double phiC = i*phiStepSmall;
        zTmps[numPtsBig+3+i] = radOuterSmall*std::cos(phiC);
        rTmps[numPtsBig+3+i] = radInnerICFlTr + thickInner + radOuterSmall*(1.0 - std::sin(phiC));
      }
      for (size_t i=0; i != zTmps.size(); i++) {
	  zTmps[i] += zZeroLocalCoord + 0.050*CLHEP::mm;  // possible collision with I/O section
      }
      const size_t numPtsFinal = numPtsBig + 3 + numPtsSmall + 1;
      /*
      std::ofstream fOutTmp("./RZICUpstrFl.txt");					
      std::cerr << " Dump of Polycon for IC Upstream Flange " << std::endl; 
      fOutTmp  << " i Z R " << std::endl;					
      for(size_t i=0; i != numPtsFinal; i++) {
        fOutTmp << " " << i << " " << zTmps[i] << " " << rTmps[i] << std::endl;
      }
      std::cerr << " And Quit ... " << std::endl; exit(2);
      fOutTmp.close();
      */					
      std::string aNStrTmp(header); aNStrTmp += std::string("ICFlUTr");
      G4GenericPolycone *aVolICFlG = new G4GenericPolycone(aNStrTmp, 0.0, 360.0*CLHEP::degree, 
							   numPtsFinal, &rTmps[0], &zTmps[0]);
      G4LogicalVolume *aVolICFlGL = new G4LogicalVolume(aVolICFlG, myAlumIC, aNStrTmp);
      
      new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolICFlGL, aNStrTmp + std::string("_P"),
			volMother, false, 1, true);
    }
    } else {

	// Standardized Horn C. Use 3 points for the first cylinder then
	// nSegUpstrIO for the S-curve
	fZCoordCDRevisedHornC.resize(nSegUpstrIO+3);
	fRInCoordCDRevisedHornC.resize(nSegUpstrIO+3);
	fRMaxHornC.resize(nSegUpstrIO+3);
	
	std::string aNStr(header); aNStr += std::string("ICCurrEq");  // Add fHorn3IC? 20220210 -Pierce Weatherly
	fHorn3IC.push_back(aNStr);    
	G4Tubs* aVolICCurrEq = new G4Tubs(aNStr, radInnerICCurrEq, radOuterICCurrEq,
					  lengthICCurrEqO2, 0.0, 360.0*CLHEP::degree);
	G4LogicalVolume* aVolICCurrEqL = new G4LogicalVolume(aVolICCurrEq, myAlumIC, aNStr);

	G4ThreeVector pos(0.0, 0.0, zEndUpstrIO - lengthICCurrEqO2);
	new G4PVPlacement((G4RotationMatrix *) 0, pos, aVolICCurrEqL, aNStr + std::string("_P"),
			  volMother, false, 1, true);
       	
	// Start, mid and end points along the cylinder
	fRInCoordCDRevisedHornC[0] = radOuterICCurrEq;
	fZCoordCDRevisedHornC[0] = pos[2] - lengthICCurrEqO2 - zZeroLocalCoord;
	fRMaxHornC[0] = radOuterOC;
	
	fRInCoordCDRevisedHornC[1] = radOuterICCurrEq;
	fZCoordCDRevisedHornC[1] = pos[2] - zZeroLocalCoord;
	fRMaxHornC[1] = radOuterOC;
	
	fRInCoordCDRevisedHornC[2] = radOuterICCurrEq;
	fZCoordCDRevisedHornC[2] = pos[2] + lengthICCurrEqO2 - zZeroLocalCoord;
	fRMaxHornC[2] = radOuterOC;

	// Upstream inner conductor S-shape for the standardized horn design
	const double radInnerInnerDw = 270.0*CLHEP::mm;
	//std::cout<<"Curved Horn C upstream IC section"<<std::endl;
	    
	const double radOuterUpstrIO = 0.5*(radICSShapedCyl + thickTotal - radInnerInnerDw)*CLHEP::mm;
	const double thickTotalBy2 = thickTotal*0.5;
	const double radInnerUpstrIO = radOuterUpstrIO - 0.5*(thickTotal + thickInner);
	const double phiStartInnerUpstrIO = 0.0;
	const double yCenterInnerUpstrIO = radInnerInnerDw + thickInner + radInnerUpstrIO; 
	const double yCenterOuterUpstrIO = radInnerInnerDw + radOuterUpstrIO; 
	//std::cout<<"zStartUpstrIO = "<<zStartUpstrIO<<std::endl;
	//std::cout<<"radInnerUpstrIO = "<<radInnerUpstrIO<<std::endl;
	//std::cout<<"radOuterUpstrIO = "<<radOuterUpstrIO<<std::endl;
	const double dPhiUpstrIO = (M_PI*0.5 - phiStartInnerUpstrIO)/nSegUpstrIOBy2;
	const double zInnerLengthUpstrIO2 = zOuterLengthUpstrIO2 - thickTotalBy2;
	
	for (size_t kPhi = 0; kPhi != nSegUpstrIO; kPhi++) {
	    
	    std::ostringstream aNStrStr; aNStrStr << header << "UpstrIOSect" << kPhi;  // Add fHorn3IC? 20220210 -Pierce Weatherly
	    std::string aNStrPhi(aNStrStr.str());
	    
	    const double phi0 = phiStartInnerUpstrIO + kPhi*dPhiUpstrIO + 1.0e-5;
	    const double phi1 = phi0 + dPhiUpstrIO - 2.0e-5;
	    
	    if (kPhi < nSegUpstrIOBy2) {
		zTmps[0] = zStartUpstrIO - zInnerLengthUpstrIO2*std::sin(phi0);
		zTmps[1] = zStartUpstrIO - zOuterLengthUpstrIO2*std::sin(phi0);
		zTmps[2] = zStartUpstrIO - zOuterLengthUpstrIO2*std::sin(phi1);
		zTmps[3] = zStartUpstrIO - zInnerLengthUpstrIO2*std::sin(phi1);
	    } else {
		zTmps[0] = zEndUpstrIO + zInnerLengthUpstrIO2*std::sin(phi0) + thickTotalBy2;
		zTmps[1] = zEndUpstrIO + zOuterLengthUpstrIO2*std::sin(phi0) + thickTotalBy2;
		zTmps[2] = zEndUpstrIO + zOuterLengthUpstrIO2*std::sin(phi1) + thickTotalBy2;
		zTmps[3] = zEndUpstrIO + zInnerLengthUpstrIO2*std::sin(phi1) + thickTotalBy2;
	    }
	    
	    rTmps[0] = yCenterInnerUpstrIO - radInnerUpstrIO*std::cos(phi0);
	    rTmps[1] = yCenterOuterUpstrIO - radOuterUpstrIO*std::cos(phi0);
	    rTmps[2] = yCenterOuterUpstrIO - radOuterUpstrIO*std::cos(phi1);
	    rTmps[3] = yCenterInnerUpstrIO - radInnerUpstrIO*std::cos(phi1);		
	    
	    if (kPhi == nSegUpstrIOBy2-1) {
		rTmps[3] = rTmps[2];
	    } else if (kPhi == nSegUpstrIOBy2) {
		rTmps[0] = rTmps[1];
	    }
	    
	    if (kPhi == nSegUpstrIO-1) {
		zTmps[2] = zEndUpstrIO;
		zTmps[3] = zTmps[2];
	    }
	    
	    /*std::cout << "At kPhi " << kPhi << "  Phi0 " << phi0 << "  Phi1 "
	         	<< phi1 << " rZVector " << std::endl;
	    for (size_t kk = 0; kk != 4; kk++) {
		std::cout << "r = "<< rTmps[kk] << ", z = " << zTmps[kk] << std::endl;
	    }
	    */
	    
	    G4GenericPolycone *aVolGP = new G4GenericPolycone(aNStrPhi, 0.0, 360.0*CLHEP::degree, 4,
							      &rTmps[0], &zTmps[0]);
	    G4LogicalVolume *aVolG = new G4LogicalVolume(aVolGP, myAlumIC, aNStrPhi);
	    new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolG, aNStr + std::string("_P"),
			      volMother, false, 1, true);

	    size_t index = nSegUpstrIO - kPhi + 2; // Field order = reversed geometry order
	    fRInCoordCDRevisedHornC[index] = rTmps[1];
	    fZCoordCDRevisedHornC[index] = zTmps[0] - zZeroLocalCoord; // with respect to zZero
	    fRMaxHornC[index] = radOuterOC; // same for all points
	    	    
	} // kPhi loop

    }
    
    // Extend the conductor length from here if we need to using ratioOC.  
    // Here, the inner conductor is represented as a polygon with parameters that are specified
    // by PreparePolyconForConceptHornC() which is called *before* we can change the length
    // of the outer conductor by a macro command; we could try to call this function later, but
    // it drastically changes the mother volume position, since it depends on its parameters.
    // So we need to adjust the downstream sections as we extract the polygon z coordinates
    // to scale with any change to the outer conductor length

    double zEndOfIC = 0.0;
    { 
      size_t numPtsRinThickZ = fHornsPolyListRinThickZVects[2].size();
      size_t numPtsIC = 2*(numPtsRinThickZ - 5);
      // First point skipped, last 2 points are for the IOC transition, downstream
      std::vector<double> zc(numPtsIC);
      std::vector<double> rc(numPtsIC);
      double zValPrev(0.0), scaledZPrev(0.0);
      std::vector<G4ThreeVector>::const_iterator iRZPtr = fHornsPolyListRinThickZVects[2].begin();
      iRZPtr++; iRZPtr++; iRZPtr++; // Skip the first three
      for (size_t iPt = 0; iPt != numPtsIC; iPt++) {
        if (iPt < numPtsIC/2) {
          double zVal = -0.5*lengthMother + iRZPtr->z() + 0.025*CLHEP::mm; // small offset tune to avoid small overlap
	  // Corrections for standardized Horn, with potential scaling owing to OC length
	  if (sC) {
	      zVal -= zMotherShift;
	      double scaledZ(zVal);
	      if (iPt > 0) {
		  scaledZ = scaledZPrev + (zVal - zValPrev)*ratioOC;
	      }
	      zc[iPt] = scaledZ;
	      scaledZPrev = scaledZ;
	      //std::cout<<"iPt = "<<iPt<<", zc = "<<zc[iPt]<<", zVal = "<<zVal<<", zValPrev = "<<zValPrev
	      //	 <<", scaledZ = "<<scaledZ<<", scaledZPrev = "<<scaledZPrev<<std::endl;
	  } else {
	      zc[iPt] = zVal;
	  }
	  zValPrev = zVal;
	  rc[iPt] = iRZPtr->x();
          fZCoordCDRevisedHornC.push_back(zc[iPt] - zZeroLocalCoord);
          fRInCoordCDRevisedHornC.push_back(rc[iPt]);
	  fRMaxHornC.push_back(radOuterOC);
	} else {
	  size_t iPtBack = numPtsIC - iPt - 1;
          zc[iPt] = zc[iPtBack];
	  rc[iPt] = rc[iPtBack] + thickInner;
	}
        iRZPtr++;
      }
      zEndOfIC = zc[numPtsIC/2 - 1];
      std::cerr << " Dump of the IC Polygon .... zEndOfIC  " << zEndOfIC << " From start of IC " << 
		      zEndOfIC - zZeroLocalCoord << std::endl;
      for (size_t k=0; k != rc.size(); k++) {
	std::cerr << " " << k << " " << zc[k] << "  " << zc[k] - zZeroLocalCoord << " " << rc[k] << std::endl;
      }
      std::string aNStrTmp(header); aNStrTmp += std::string("ICPoly");
      G4GenericPolycone *aVolGP = new G4GenericPolycone(aNStrTmp, 0.0, 360.0*CLHEP::degree,
							numPtsIC, &rc[0], &zc[0]);
      G4LogicalVolume *aVolG = new G4LogicalVolume(aVolGP, myAlumIC, aNStrTmp);
      new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolG, aNStrTmp + std::string("_P"),
			volMother, false, 1, true);
            
    }
    //
    // The water layers 
    //
    if (fWaterLayerThickInHorns > 1.0e-6*CLHEP::mm) { 

      const double radInnerUW1 = radInnerInner + thickInner + 0.025*CLHEP::mm;
      const double radOuterUW1 = radInnerUW1 + fWaterLayerThickInHorns;
      const double lengthUW1 = (286.0 - 0.100)*ratioOC*CLHEP::mm;
      std::string aNStrUW1(header); aNStrUW1 += std::string("ICU1Water");
      G4Tubs* aVolUW1 = new G4Tubs(aNStrUW1, radInnerUW1, radOuterUW1, 0.5*lengthUW1, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolUW1L = new G4LogicalVolume(aVolUW1, myWater, aNStrUW1);
      G4ThreeVector posUW1(0.0, 0.0, zZeroLocalCoord + 0.5*lengthUW1 + 0.025);
      new G4PVPlacement((G4RotationMatrix *) 0, posUW1, aVolUW1L, aNStrUW1 + std::string("_P"),
			volMother, false, 1, true);

      //
      // we skip over the first weld. Put a polycone over a section of IC polycone.
      // This goes up to the spider support
      //
      if (!sC) {

	  size_t numPtsUW2SumTmp = 0;
	  for (size_t kkk=1; kkk != 6; kkk++) {numPtsUW2SumTmp += fLBNFOptimConceptDesignHornCNumStepIC[kkk];}
	  size_t numPtsUW2 = 2*(2 + numPtsUW2SumTmp + 1);
	  // a bit dangerous, I am relying on the geometry coded up in 
	  // PreparePolyconForConceptHornC
	  std::vector<double> zc(numPtsUW2);  
	  std::vector<double> rc(numPtsUW2);
	  std::vector<G4ThreeVector>::const_iterator iRZPtr = fHornsPolyListRinThickZVects[2].begin();
	  for (int i=0; i != 4; i++) iRZPtr++; // From the geometry of the IC... We skip one more, as we already have one layer. 
	  zc[0] = zZeroLocalCoord + (310.0 + 3.0)*CLHEP::mm;
	  rc[0] = iRZPtr->x() + thickInner + 0.025*CLHEP::mm;
	  for (size_t iPtUW2 = 1; iPtUW2 != numPtsUW2/2-1; iPtUW2++) {
	      zc[iPtUW2] = -0.5*lengthMother + iRZPtr->z() + 0.025*CLHEP::mm;
	      rc[iPtUW2] = iRZPtr->x() + thickInner + 0.025*CLHEP::mm;
	      iRZPtr++;
	  }
	  std::vector<G4ThreeVector>::const_iterator iRZPtrBefDwnstrCone = iRZPtr;
	  iRZPtrBefDwnstrCone--;
	  std::cerr << " Last iRZ point, beginning of downnstream cone, Z  " << iRZPtr->z() 
		    << " R " << iRZPtr->x() << std::endl;
	  zc[numPtsUW2/2-1] = zZeroLocalCoord + (866.0 - 0.6)*CLHEP::mm; // up to spider support.
	  rc[numPtsUW2/2-1] = (179.2558 + 0.1)*CLHEP::mm;
	  for (size_t iPtUW2 = numPtsUW2/2; iPtUW2 != numPtsUW2; iPtUW2++) {
	      size_t iPtUW2R = numPtsUW2 - iPtUW2 - 1;
	      zc[iPtUW2] = zc[iPtUW2R];
	      rc[iPtUW2] = rc[iPtUW2R] + fWaterLayerThickInHorns;
	  }
	  std::string aNStrUW2(header); aNStrUW2 += std::string("ICU2Water");
	  std::cerr << " Dump of the upstream Water Polygon ICU2Water " << std::endl;
	  for (size_t k=0; k != rc.size(); k++) {
	      std::cerr << " " << k << " " << zc[k] << "  " << zc[k] - zZeroLocalCoord << " " << rc[k] << std::endl;
	  }
	  
	  G4GenericPolycone *aVolGPUW2 = new G4GenericPolycone(aNStrUW2, 0.0, 360.0*CLHEP::degree,
							       numPtsUW2, &rc[0], &zc[0]);
	  G4LogicalVolume *aVolGUW2L = new G4LogicalVolume(aVolGPUW2, myAlumIC, aNStrUW2);
	  new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolGUW2L, aNStrUW2 + std::string("_P"),
			    volMother, false, 1, true);
	  
	  //
	  // We skip the spider support, Put a polycone over a section of IC polycone. Up to the downstream weld 
	  //
	  size_t numPtsCW0 = 2*(1 + fLBNFOptimConceptDesignHornCNumStepIC[7] + 1);
	  std::cerr << " Number of pst water layer, numPtsCW0 " << numPtsCW0 << std::endl; 
	  zc.resize(numPtsCW0);
	  rc.resize(numPtsCW0);
	  iRZPtr = iRZPtrBefDwnstrCone;
	  iRZPtr++;// This should be the beginning of the last curve.
	  // Again, if the IC description changes, this be must re-adjusted. (the 3 in the line above). 
	  zc[0] = zZeroLocalCoord + (893.8916 + 0.1)*CLHEP::mm;
	  rc[0] = (187.9 + thickInner + 0.025)*CLHEP::mm;
	  for (size_t iPtCW0 = 1; iPtCW0 != numPtsCW0/2-1; iPtCW0++) {
	      zc[iPtCW0] = -0.5*lengthMother + iRZPtr->z() + 0.025*CLHEP::mm;
	      rc[iPtCW0] = iRZPtr->x() + thickInner + 0.025*CLHEP::mm;
	      iRZPtr++;
	  }
	  zc[numPtsCW0/2-1] = zZeroLocalCoord + (1525.9205 - 0.1)*CLHEP::mm;
	  rc[numPtsCW0/2-1] = 366.0*CLHEP::mm + thickInner + 0.025*CLHEP::mm; // return back loop 
	  for (size_t iPtCW0 = numPtsCW0/2; iPtCW0 != numPtsCW0; iPtCW0++) {
	      size_t iPtCW0R = numPtsCW0 - iPtCW0 - 1;
	      zc[iPtCW0] = zc[iPtCW0R];
	      rc[iPtCW0] = rc[iPtCW0R] + fWaterLayerThickInHorns;
	  }
	  std::cerr << " Dump of the upstream Water Polygon ICDw0Water " << std::endl;
	  for (size_t k=0; k != rc.size(); k++) {
	      std::cerr << " " << k << " " << zc[k] << "  " << zc[k] - zZeroLocalCoord << " " << rc[k] << std::endl;
	  }
	  std::string aNStrCW0(header); aNStrCW0 += std::string("ICDw0Water");
	  G4GenericPolycone *aVolGPCW0 = new G4GenericPolycone(aNStrCW0, 0.0, 360.0*CLHEP::degree,
							       numPtsCW0, &rc[0], &zc[0]);
	  G4LogicalVolume *aVolGCW0L = new G4LogicalVolume(aVolGPCW0, myAlumIC, aNStrCW0);
	  new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolGCW0L, aNStrCW0 + std::string("_P"),
			    volMother, false, 1, true);
	  //
	  // Skip the weld again.. 
	  // 					
	  const double radInnerDW2 = 366.0*CLHEP::mm + 0.025*CLHEP::mm;
	  const double radOuterDW2 = radInnerDW2 + fWaterLayerThickInHorns;
	  const double lengthDW2 = (504.50 - 0.2)*CLHEP::mm;
	  std::string aNStrDW2(header); aNStrDW2 += std::string("ICD1Water");
	  G4Tubs* aVolDW2 = new G4Tubs(aNStrDW2, radInnerDW2, radOuterDW2, 0.5*lengthDW2, 0.0, 360.0*CLHEP::degree); 
	  G4LogicalVolume *aVolDW2L = new G4LogicalVolume(aVolDW2, myWater, aNStrDW2);
	  G4ThreeVector posDW2(0.0, 0.0, zZeroLocalCoord + 1549.7 + 0.5*lengthDW2 - 0.025*CLHEP::mm);
	  new G4PVPlacement((G4RotationMatrix *) 0, posDW2, aVolDW2L, aNStrDW2 + std::string("_P"),
			    volMother, false, 1, true);
      } else {

	  // Standardized horn water layer after first weld. Use the inner conductor polygon and only
	  // consider points between the weld and up to the spider support
	  size_t numPtsRinThickZ = fHornsPolyListRinThickZVects[2].size();
	  size_t numPtsIC = 2*(numPtsRinThickZ-5);

	  double zValPrev(0.0), scaledZPrev(0.0);
	  std::vector<G4ThreeVector>::const_iterator iRZPtr = fHornsPolyListRinThickZVects[2].begin();
	  iRZPtr++; iRZPtr++; iRZPtr++;// Skip the first three
	  std::vector<double> rcWater, zcWater;
	  std::vector<double> zc(numPtsIC);
	  std::vector<double> rc(numPtsIC);
	  // Hardcoded limits to specify z limits; not ideal but works
	  const double zwStart = 312.0*CLHEP::mm*ratioOC + zZeroLocalCoord;
	  const double zwEnd   = zwStart + 500.0*ratioOC*CLHEP::mm;
	  for (size_t iPt = 0; iPt != numPtsIC; iPt++) {
	      if (iPt < numPtsIC/2) { 
		  double zVal = -0.5*lengthMother + iRZPtr->z() + 0.025*CLHEP::mm;
		  // Corrections for standardized Horn
		  if (sC) {
		      zVal -= zMotherShift;
		      double scaledZ(zVal);
		      if (iPt > 0) {
			  scaledZ = scaledZPrev + (zVal - zValPrev)*ratioOC;
		      }
		      zc[iPt] = scaledZ;
		      scaledZPrev = scaledZ;
		      //std::cout<<"W: iPt = "<<iPt<<", zc = "<<zc[iPt]<<", zVal = "<<zVal<<", zValPrev = "<<zValPrev
		      //<<", scaledZ = "<<scaledZ<<", scaledZPrev = "<<scaledZPrev<<std::endl;		      
		  } else {
		      zc[iPt] = zVal;
		  }
		  zValPrev = zVal;
		  rc[iPt] = iRZPtr->x() + thickInner;
	      } else {
		  size_t iPtBack = numPtsIC - iPt - 1;
		  zc[iPt] = zc[iPtBack];
		  rc[iPt] = rc[iPtBack] + fWaterLayerThickInHorns;
	      }
	      iRZPtr++;
	      if (zc[iPt] > zwStart && zc[iPt] < zwEnd) {
		  rcWater.push_back(rc[iPt]);
		  zcWater.push_back(zc[iPt]);
	      }
	  }

	  // Small section going back to first weld, otherwise there is too much of a gap
	  const double radInnerUW1b = rcWater[0];
	  const double radOuterUW1b = radInnerUW1b + fWaterLayerThickInHorns;
	  const double lengthUW1b = 35.0*ratioOC*CLHEP::mm;
	  std::string aNStrUW1b(header); aNStrUW1b += std::string("ICU1bWater");
	  G4Tubs* aVolUW1b = new G4Tubs(aNStrUW1b, radInnerUW1b, radOuterUW1b, 0.5*lengthUW1b,
					0.0, 360.0*CLHEP::degree); 
	  G4LogicalVolume *aVolUW1Lb = new G4LogicalVolume(aVolUW1b, myWater, aNStrUW1b);
	  G4ThreeVector posUW1b(0.0, 0.0, zcWater[0] - 0.5*lengthUW1b);
	  new G4PVPlacement((G4RotationMatrix *) 0, posUW1b, aVolUW1Lb, aNStrUW1b + std::string("_P"),
			    volMother, false, 1, true);

	  // Main polygon
	  std::string aNStrUW2(header); aNStrUW2 += std::string("ICU2Water");
	  G4GenericPolycone *aVolGPUW2 = new G4GenericPolycone(aNStrUW2, 0.0, 360.0*CLHEP::degree,
							       rcWater.size(), &rcWater[0], &zcWater[0]);
	  G4LogicalVolume *aVolGUW2L = new G4LogicalVolume(aVolGPUW2, myAlumIC, aNStrUW2);
	  new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolGUW2L, aNStrUW2 + std::string("_P"),
			    volMother, false, 1, true);

	  // Conic water layer going up from the neck region to the spider support
	  std::string aNStrUW3(header); aNStrUW3 += std::string("ICU3Water");
	  size_t indexUW3 = zcWater.size()/2 - 1;
	  const double radInnerUW3In  = rcWater[indexUW3];
	  const double radInnerUW3Out = radInnerUW3In + fWaterLayerThickInHorns;
	  const double radOuterUW3In  = 174.0*CLHEP::mm;
	  const double radOuterUW3Out = radOuterUW3In + fWaterLayerThickInHorns;
	  const double lengthUW3      = 120.0*ratioOC*CLHEP::mm;
	  G4Cons* aVolUW3 = new G4Cons(aNStrUW3, radInnerUW3In, radInnerUW3Out, radOuterUW3In,
				       radOuterUW3Out, 0.5*lengthUW3, 0.0, 360.0*CLHEP::degree);
	  G4LogicalVolume* aVolUW3L = new G4LogicalVolume(aVolUW3, myWater, aNStrUW3);
	  // Using z information from spider support implemented later on
	  const double zUW3 = zcWater[indexUW3] + 0.5*lengthUW3;
	  G4ThreeVector posUW3(0.0, 0.0, zUW3);
	  new G4PVPlacement((G4RotationMatrix *) 0, posUW3, aVolUW3L, aNStrUW3 + std::string("_P"),
			    volMother, false, 1, true);


	  // Downstream water layers after spider support for the standardized design.
	  // Just use a cone and a cylinder, since the above polycones assume various
	  // dimensions that are not compatible
	  std::string aNStrCW0(header); aNStrCW0 += std::string("ICDw0Water");
	  const double radInnerW0In  = 181.45*CLHEP::mm;
	  const double radInnerW0Out = radInnerW0In + fWaterLayerThickInHorns;
	  const double radOuterW0In  = 362.0*CLHEP::mm + thickInner;
	  const double radOuterW0Out = radOuterW0In + fWaterLayerThickInHorns;
	  const double lengthW0      = 655.0*ratioOC*CLHEP::mm;
	  G4Cons* aVolW0 = new G4Cons(aNStrCW0, radInnerW0In, radInnerW0Out, radOuterW0In,
				      radOuterW0Out, 0.5*lengthW0, 0.0, 360.0*CLHEP::degree);
	  G4LogicalVolume* aVolW0L = new G4LogicalVolume(aVolW0, myWater, aNStrCW0);
	  // Using z information from spider support implemented later on
	  const double zW0 = zZeroLocalCoord + 0.5*lengthW0 + (866.4702 + 22.05 + 1.0)*ratioOC*CLHEP::mm;
	  G4ThreeVector posW0L(0.0, 0.0, zW0);
	  new G4PVPlacement((G4RotationMatrix *) 0, posW0L, aVolW0L, aNStrCW0 + std::string("_P"),
			    volMother, false, 1, true);

	  // Cylinder section
	  std::string aNStrDW2(header); aNStrDW2 += std::string("ICD1Water");
	  const double lengthDW2 = (2123.87 - 1565.69 + 15.0)*ratioOC*CLHEP::mm - 0.5*CLHEP::mm;
	  G4Tubs* aVolDW2 = new G4Tubs(aNStrDW2, radOuterW0In, radOuterW0Out, 0.5*lengthDW2,
				       0.0, 360.0*CLHEP::degree);
	  G4LogicalVolume *aVolDW2L = new G4LogicalVolume(aVolDW2, myWater, aNStrDW2);
	  G4ThreeVector posDW2(0.0, 0.0, zW0 + 0.5*(lengthW0 + lengthDW2));
	  new G4PVPlacement((G4RotationMatrix *) 0, posDW2, aVolDW2L, aNStrDW2 + std::string("_P"),
			    volMother, false, 1, true);
	      
      }

    } // End of water layer. 
    //
    // The welds, aluminum. 
    //
    {
      const double lengthFirstWeld = 8.0*CLHEP::mm; // we subtract ~5 mm on both sides..  
      const double radInnerWeld = radInnerInner + thickInner + 0.010;
      const double radOuterWeld = radInnerWeld + 4.0; // top of the bulge at 198.5, 4.5 mm thick max.
      // Approximate.. 
      std::string aNStrTmpWeld(header); aNStrTmpWeld += std::string("WeldUp");
      G4Tubs* aVolIC0GTWe = new G4Tubs(aNStrTmpWeld, radInnerWeld, radOuterWeld,
				       0.5*lengthFirstWeld, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolIC0GWe = new G4LogicalVolume(aVolIC0GTWe, myAlumIC, aNStrTmpWeld);
      G4ThreeVector posTmpWeld(0.0, 0.0, zZeroLocalCoord + 0.5*lengthFirstWeld + 288.5*ratioOC*CLHEP::mm);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmpWeld, aVolIC0GWe, aNStrTmpWeld + std::string("_P"),
			volMother, false, 1, true);
    }
    if (!sC) {
      const double length2ndWeld = 8.0*CLHEP::mm; // we subtract 5 mm to make room for the weld. 
      const double radInnerWeld = 366.0*CLHEP::mm + 0.010*CLHEP::mm;
      const double radOuterWeld = radInnerWeld + 4.0; // top of the bulge at 198.5, 4.5 mm thick max. 
      std::string aNStrTmpWeld(header); aNStrTmpWeld += std::string("WeldDw");
      G4Tubs* aVolIC0GTWe = new G4Tubs(aNStrTmpWeld, radInnerWeld, radOuterWeld, 0.5*length2ndWeld,
				       0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolIC0GWe = new G4LogicalVolume(aVolIC0GTWe, myAlumIC, aNStrTmpWeld);
      G4ThreeVector posTmpWeld(0.0, 0.0, zZeroLocalCoord + 0.5*length2ndWeld + 1527.5*CLHEP::mm);
      // added 1.5 mm from beginning.. 
      new G4PVPlacement((G4RotationMatrix *) 0, posTmpWeld, aVolIC0GWe, aNStrTmpWeld + std::string("_P"),
			volMother, false, 1, true);
    }
    //
    // The spider support.. Again, this is HornC Mostly cloned from HornB, with 
    // geometrical data updated. First a polygon 
    //
    double zCoordLocalCurrent = zZeroLocalCoord + (866.4702 - 1.0)*ratioOC*CLHEP::mm;
    {
      std::string aNStrTmpSp(header); aNStrTmpSp += std::string("SuppRing");
      std::vector<double> rTmpsSR(5, 0.0);
      std::vector<double> zTmpsSR(5, zCoordLocalCurrent);
      rTmpsSR[0] = sC ? 175.0*CLHEP::mm : (179.35 + 0.050)*CLHEP::mm;
      rTmpsSR[1] = rTmpsSR[0] + 11.97*CLHEP::mm; // (191.32 + 0.050)*CLHEP::mm;
      rTmpsSR[2] = rTmpsSR[1]; // (191.32 + 0.050)*CLHEP::mm;
      rTmpsSR[3] = sC ? rTmpsSR[0] + 7.0*CLHEP::mm : rTmpsSR[0] + 6.65*CLHEP::mm; // (186.0 + 0.050)*CLHEP::mm;
      rTmpsSR[4] = (rTmpsSR[0] - 0.0125)*CLHEP::mm;
      if (sC) {
	  zTmpsSR[1] += 3.55*ratioOC*CLHEP::mm;
	  zTmpsSR[2] += 20.0*ratioOC*CLHEP::mm;
	  zTmpsSR[3] += 22.0*ratioOC*CLHEP::mm;
      } else {
	  zTmpsSR[1] += 3.55*CLHEP::mm;
	  zTmpsSR[2] += 20.0*CLHEP::mm;
	  zTmpsSR[3] += 22.0*CLHEP::mm;
      }
      G4GenericPolycone *aVolGPCDSp = new G4GenericPolycone(aNStrTmpSp, 0.0, 360.0*CLHEP::degree,
							    5, &rTmpsSR[0], &zTmpsSR[0]);
      G4LogicalVolume *aVolGCDSp = new G4LogicalVolume(aVolGPCDSp, myAlumIC, aNStrTmpSp);
      G4ThreeVector posTmpCDZero(0.0, 0.0, 0.0);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmpCDZero, aVolGCDSp, aNStrTmpSp + std::string("_P"),
			volMother, false, 1, true);
      const double radRingSpiderSuppICOuter = rTmpsSR[2] + 0.025*CLHEP::mm;
      const double zSpiderSupport = 0.5*(zTmpsSR[1] + zTmpsSR[2]); 
      //
      // The spider support. almost same code as for HornA & HornB  
      // The connecting piece ring to the hangers.. There are three of them, at 120 degrees from each other. 
      //  
     std::string nameStrH(header); nameStrH+= std::string("Spider1Supp");
     G4String nameStr2(nameStrH); nameStr2 += G4String("Riser");
     const double heightRiser = 0.333*in - 0.020*CLHEP::mm;
     const double widthH = 1.5*in; // See drawing 8875.112-MD 363115
     const double thickH = 0.184*2*in;
     G4Box *aBoxRiser = new G4Box(nameStr2, widthH/2.0, heightRiser/2.0, thickH/2.0);  
     G4LogicalVolume *pCurrentRiser = new G4LogicalVolume(aBoxRiser, myAlumIC, nameStr2);
    
     G4String nameStr3(nameStrH); nameStr3 += G4String("Hanger");
     const double heightH = radInnerOC - radRingSpiderSuppICOuter - 1.0*CLHEP::mm - heightRiser;
     const double widthH2 = 1.0*in; // 363115 Note: we collapsed both hanger along the horizontal, transverse direction
     const double thickH2 = 0.031*in; 
     G4Box *aBoxHanger = new G4Box(nameStr3, widthH2/2.0, heightH/2.0, thickH2/2.0);
     G4LogicalVolume *pCurrentHanger = new G4LogicalVolume(aBoxHanger, myAlumIC, nameStr3);
  
     std::cerr << " ..... zSpiderSupport " << zSpiderSupport << std::endl;
     G4ThreeVector posTmp(0.0, 0.0, zSpiderSupport); 
  
     for (int iRot=0; iRot != 3; iRot++) {
       std::ostringstream rnStrStr; rnStrStr << "_" << (iRot+1);
       G4String rnStr(rnStrStr.str());
       // Same Z position as above... 
       G4RotationMatrix * rMatPr = 0;
       if (iRot == 1) {
        rMatPr = new G4RotationMatrix; 
        rMatPr->rotateZ(2.0*M_PI/3.0);
       } else if (iRot == 2) {
        rMatPr = new G4RotationMatrix; 
        rMatPr->rotateZ(-2.0*M_PI/3.0);
      }
    
      const double dHRiser = radRingSpiderSuppICOuter + 0.010*CLHEP::mm + heightRiser/2.0;
      posTmp[0] = 0.0;  posTmp[1] = dHRiser;
      if (iRot != 0) {
        posTmp[0] = dHRiser*rMatPr->xy();
        posTmp[1] = dHRiser*rMatPr->yy();
      }
      if (iRot == 0) { 
         new G4PVPlacement(rMatPr, posTmp, pCurrentRiser, nameStr2 + std::string("_P") + rnStr, 
			   volMother, false, iRot, fCheckVolumeOverLapWC);
      } else {
         new G4PVPlacement(G4Transform3D(*rMatPr, posTmp), pCurrentRiser, nameStr2 + std::string("_P") + rnStr, 
			   volMother, false, iRot, true);
      }
      // Now the hanger it self    
      const double dHHanger = radRingSpiderSuppICOuter + 0.010*CLHEP::mm + 0.5*CLHEP::mm + heightRiser + heightH/2.0;
      posTmp[0] = 0.0; posTmp[1] = dHHanger;
      if (iRot != 0) {
        posTmp[0] = dHHanger*rMatPr->xy();
        posTmp[1] = dHHanger*rMatPr->yy();
      }
      // Same Z position as above... 
      if (iRot == 0) { 
         new G4PVPlacement(rMatPr, posTmp, pCurrentHanger, nameStr3 + std::string("_P") + rnStr, 
			   volMother, false, iRot, fCheckVolumeOverLapWC);    
       } else {
         new G4PVPlacement(G4Transform3D(*rMatPr, posTmp), pCurrentHanger, nameStr3 + std::string("_P") + rnStr, 
			   volMother, false, iRot, true);
       } 
     } // on the 120 degree symmetry point.
     
   } // End of spider support 
   //
   // The Inner Outer transition region, downstream.. 
   //
   { 
      //Direct measurement on Drawing of IC, F10061161
      const double radInnerDownstrtIO = sC ? 0.5*(fHornCOCInRad - 362.0*CLHEP::mm - thickInner) : 122.1*CLHEP::mm;
      const double radOuterDownstrtIO = sC ? radInnerDownstrtIO + 6.5*CLHEP::mm : 128.1*CLHEP::mm;
      const double phiStartInnerDownstrtIO = 0.0;
      const double yCenterInnerDownstrtIO = 362.0*CLHEP::mm + thickInner + radInnerDownstrtIO; 
      const double yCenterOuterDownstrtIO = 362.0*CLHEP::mm + radOuterDownstrtIO; 
      const double zCenterDownstrtIO = zEndOfIC + 0.5*CLHEP::mm; // a bit of clearance needed..
      const size_t nSegDownstrIO = 30;
      const size_t nSegDownstrIOBy2 = nSegDownstrIO/2;
      const double deltaPhiDownstrIO = (M_PI - phiStartInnerDownstrtIO)/nSegDownstrIO;

      // Vector to keep track of outer radii
      std::vector<double> outerIORadVect;
      // This section is physically bigger, and is much more exposed to pion than the upstream one, 
      // make it more accurate..
      for (size_t kPhi = 0; kPhi != nSegDownstrIO; kPhi++) {
        std::ostringstream aNStrStr; aNStrStr << header << "DownstrIOSect" << kPhi; 
        std::string aNStr(aNStrStr.str());
	fHorn2IC.push_back(aNStr);	//Why not switch to fHorn3IC?
	fHorn3IC.push_back(aNStr);	//added 20220210 -Pierce Weatherly
        const double phi0 = phiStartInnerDownstrtIO + kPhi*deltaPhiDownstrIO + 1.0e-5;
        const double phi1 = phi0 + deltaPhiDownstrIO - 2.0e-5;
        zTmps[0] = zCenterDownstrtIO + radInnerDownstrtIO*std::sin(phi0);
        zTmps[1] = zCenterDownstrtIO + radOuterDownstrtIO*std::sin(phi0);
        zTmps[2] = zCenterDownstrtIO + radOuterDownstrtIO*std::sin(phi1);
        zTmps[3] = zCenterDownstrtIO + radInnerDownstrtIO*std::sin(phi1);
        rTmps[0] = yCenterInnerDownstrtIO - radInnerDownstrtIO*std::cos(phi0);
        rTmps[1] = yCenterOuterDownstrtIO - radOuterDownstrtIO*std::cos(phi0);
        rTmps[2] = yCenterOuterDownstrtIO - radOuterDownstrtIO*std::cos(phi1);
        rTmps[3] = yCenterInnerDownstrtIO - radInnerDownstrtIO*std::cos(phi1);
	// std::cerr << " At kPhi " << kPhi << "  Phi0 " << phi0 << "  Phi1 " << phi1 << " rZVector " << std::endl;
	// for (size_t kk=0; kk != 4; kk++) std::cerr << "	  " << rTmps[kk] << "	   " << 
	// zTmps[kk] << " " << std::endl;
        G4GenericPolycone *aVolGP = new G4GenericPolycone(aNStr, 0.0, 360.0*CLHEP::degree,
							  4, &rTmps[0], &zTmps[0]);
        G4LogicalVolume *aVolG = new G4LogicalVolume(aVolGP, myAlumIC, aNStr);
        new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolG, aNStr + std::string("_P"),
			  volMother, false, 1, true);
	if (kPhi < nSegDownstrIOBy2) {
          fZCoordCDRevisedHornC.push_back(zTmps[1] - zZeroLocalCoord);
          fRInCoordCDRevisedHornC.push_back(rTmps[1]);
	 } else {
	    outerIORadVect.push_back(rTmps[2]);
	}
      } // kPhi loop
      // Set field outer radius limits
      for (size_t kPhi = 0; kPhi < nSegDownstrIOBy2; kPhi++) {
	  const double radVal = outerIORadVect[nSegDownstrIOBy2 - kPhi - 1];
	  fRMaxHornC.push_back(radVal);
      }
      
    }
    //
    // IC IO Flange, downstream.. 
    // 
    const double radInnerICFlDwnTr = sC ? fHornCOCInRad : 614.0*CLHEP::mm;
    const double thickDwnICFlangeTr = sC ? 25.4*CLHEP::mm : 25.2*CLHEP::mm;
    {
      const double radOuterICFlDwnTr = sC ? radInnerICFlDwnTr + 62.97*CLHEP::mm : 671.1*CLHEP::mm;
     
      std::string aNStrTmp(header); aNStrTmp += std::string("ICFlDTr");
      G4Tubs* aVolICFlTrG = new G4Tubs(aNStrTmp, radInnerICFlDwnTr, radOuterICFlDwnTr,  
				       0.5*thickDwnICFlangeTr, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolICFlTrGL = new G4LogicalVolume(aVolICFlTrG, myAlumIC, aNStrTmp);
      
      G4ThreeVector posTmp(0.0, 0.0, zEndOfIC - 0.5*thickDwnICFlangeTr - 0.050*CLHEP::mm);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolICFlTrGL, aNStrTmp + std::string("_P"),
			volMother, false, 1, true);
    }
    //
    // ------------ O.K., the IC and its content, and IO transitions are complete. 
    //  Moving to the Outer Conductor, 3 tubes. (body + two flanges)  
    //      + downstream polygonal, for drainage bulge + flange.  
    //
    {
      // Upstream inner conductor dimensions, repeated here
      // Exclude the downstream polygonal section for the water drainage for original design
      std::string aNStrTmpB(header); aNStrTmpB += std::string("OC");
      G4Tubs* aVolOCbG = new G4Tubs(aNStrTmpB, radInnerOC, radOuterOC,
				    0.5*lengthOCBody, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolOCbGL = new G4LogicalVolume(aVolOCbG, myAlumOC, aNStrTmpB);
      
      G4ThreeVector posTmp(0.0, 0.0, 0.0);
      if (sC) {
	  posTmp[2] = zEndOfIC - thickDwnICFlangeTr - 0.5*lengthOCBody - 0.10*CLHEP::mm;
      } else {
	  posTmp[2] = zZeroLocalCoord + 0.5*lengthOCBody + 151.0*CLHEP::mm;
      }
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolOCbGL, aNStrTmpB + std::string("_P"),
			volMother, false, 1, true);

      if (!sC) {
	  const double radOuterOCFlU2 = 766.5*CLHEP::mm; 
	  const double radICOCFlU2 = radInnerOC; // Approximate.  There is curvature. 
	  const double lengthOCFlU2 = (30.0 - 0.025)*CLHEP::mm; // needs clearance..  
      
	  std::string aNStrTmpFlU2(header); aNStrTmpFlU2 += std::string("OCFlU2");
	  G4Tubs* aVolOCU2G = new G4Tubs(aNStrTmpFlU2, radICOCFlU2, radOuterOCFlU2, 
					 0.5*lengthOCFlU2, 0.0, 360.0*CLHEP::degree); 
	  G4LogicalVolume *aVolOCU2GL = new G4LogicalVolume(aVolOCU2G, myAlumOC, aNStrTmpFlU2);
      
	  G4ThreeVector posTmpU2(0.0, 0.0, zZeroLocalCoord + 0.5*lengthOCFlU2 + (120.5 - 0.0125)*CLHEP::mm);
	  new G4PVPlacement((G4RotationMatrix *) 0, posTmpU2, aVolOCU2GL, aNStrTmpFlU2 + std::string("_P"),
			    volMother, false, 1, true);
   
	  const double radOuterOCFlU1 = 697.*CLHEP::mm;
	  const double radICOCFlU1 = radInnerOC; 
	  const double lengthOCFlU1 = (15.0 - 0.025)*CLHEP::mm; // needs clearance..  
      
	  std::string aNStrTmpFlU1(header); aNStrTmpFlU1 += std::string("OCFlU1");
	  G4Tubs* aVolOCU1G = new G4Tubs(aNStrTmpFlU1, radICOCFlU1, radOuterOCFlU1, 
					 0.5*lengthOCFlU1, 0.0, 360.0*CLHEP::degree); 
	  G4LogicalVolume *aVolOCU1GL = new G4LogicalVolume(aVolOCU1G, myAlumOC, aNStrTmpFlU1);
	  
	  G4ThreeVector posTmpU1(0.0, 0.0, zZeroLocalCoord + 0.5*lengthOCFlU1 + (105.0 - 0.030)*CLHEP::mm);
	  new G4PVPlacement((G4RotationMatrix *) 0, posTmpU1, aVolOCU1GL, aNStrTmpFlU1 + std::string("_P"),
			    volMother, false, 1, true);

	  // The downstream section, conical + flange, make it a polygon.       
	  std::vector<double> rOCTmps(13, -1.0);
	  std::vector<double> zOCTmps(13, zZeroLocalCoord + lengthOCBody + 151*CLHEP::mm + 0.050*CLHEP::mm);
	  const double zOrigDwOCFl = 1727.34; // Absolute coord. in F10071767., start of this polygon. 
	  zOCTmps[1] += 1750.19*CLHEP::mm - zOrigDwOCFl;
	  zOCTmps[2] += 1849.84*CLHEP::mm - zOrigDwOCFl;
	  zOCTmps[3] += 1876.74*CLHEP::mm - zOrigDwOCFl;
	  zOCTmps[4] += 1893.24*CLHEP::mm - zOrigDwOCFl;
	  zOCTmps[5] += 1922.308*CLHEP::mm - zOrigDwOCFl - 0.6*CLHEP::mm; // subtract 700 microns, 
	  // clash with IC ..To be confirmed..if need be.. 
	  zOCTmps[6] = zOCTmps[5]; zOCTmps[7] = zOCTmps[4] + 1.0*CLHEP::mm; zOCTmps[8] = zOCTmps[4];
	  zOCTmps[9] = zOCTmps[3]; zOCTmps[10] = zOCTmps[2]; zOCTmps[11] =  zOCTmps[1];
	  zOCTmps[12] = zOCTmps[0];
	  const double thickOCNom = radOuterOC - radInnerOC; 
	  rOCTmps[0] = radInnerOC; rOCTmps[1] = 632.02; rOCTmps[2] = 621.52; 
	  rOCTmps[3] = 634.9*CLHEP::mm - thickOCNom;  rOCTmps[4] = rOCTmps[3] -2.0*CLHEP::mm;
	  rOCTmps[5] = rOCTmps[4] - 4.0*CLHEP::mm; rOCTmps[6] = 668.1*CLHEP::mm;
	  rOCTmps[7] = rOCTmps[6];
	  rOCTmps[8] = 0.5*(rOCTmps[7] + rOCTmps[4]); rOCTmps[9] = rOCTmps[3] + thickOCNom;
	  rOCTmps[10] = rOCTmps[2] + thickOCNom; rOCTmps[11] = rOCTmps[1] + thickOCNom;
	  rOCTmps[12] = rOCTmps[0] + thickOCNom;
	  std::string aNStrOCDwnEndFl(header); aNStrOCDwnEndFl += std::string("OCDwnEndFl");	// Add fHorn3IC? 20220210 -Pierce Weatherly
	  /*
	    std::ofstream fOutTmp("./RZOCDwnFl.txt");					
	    std::cerr << " Dump of Polycon for OC Flange " << std::endl; 
	    fOutTmp  << " i Z R " << std::endl;					
	    for(size_t i=0; i != 13; i++) {
	    fOutTmp << " " << i << " " << zOCTmps[i] << " " << rOCTmps[i] << std::endl;
	    }
	    std::cerr << " And Quit ... " << std::endl; exit(2);
	    fOutTmp.close();
	  */
	  G4GenericPolycone *aVolGPDwnOCEnd = new G4GenericPolycone(aNStrOCDwnEndFl, 0.0, 360.0*CLHEP::degree,
								    13, &rOCTmps[0], &zOCTmps[0]);
	  G4LogicalVolume *aVolGDwnOCEnd = new G4LogicalVolume(aVolGPDwnOCEnd, myAlumIC, aNStrOCDwnEndFl);
	  new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolGDwnOCEnd, aNStrOCDwnEndFl + std::string("_P"),
			    volMother, false, 1, true);

      } // OC downstream polygon original design
   }
   if (!sC) {

   //
   // The Insulator ring (part F10071768 ) 
   //
   {
      const double radOuterIns = 694.0*CLHEP::mm; 
      const double radInnerIns = radInnerOC;
      const double thickIns = 67.0 - 0.060*CLHEP::mm; // cheat a tiny bit.. clearance.  
     
      std::string aNStrTmp(header); aNStrTmp += std::string("InsulR");
      G4Tubs* aVolInsG = new G4Tubs(aNStrTmp,radInnerIns , radOuterIns,  
				    0.5*thickIns, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolInsGL = new G4LogicalVolume(aVolInsG, myAlumina, aNStrTmp);
      
      G4ThreeVector posTmp(0.0, 0.0, zZeroLocalCoord + 0.5*thickIns + (36.0 + 0.025)*CLHEP::mm);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolInsGL, aNStrTmp + std::string("_P"),
			volMother, false, 1, true);
   
   }
   //
   // Connecting IC to OC flange...  Included in the aVolGPDwnOCEnd polygon.. 
   //
   // The Current Equalizer sections.  At least, the downstream section that fits into
   // the mother volume contain all of the above (in this method) 
   // Implemented as 4 tubes. Starting from the most upstream, going downstream 
   //
   {
      const double radOuterICEQ1 = 760.0*CLHEP::mm; 
      const double radInnerICEQ1 = 715.025*CLHEP::mm;
      const double thickICEQ1 = (25.0 - 0.0125)*CLHEP::mm; // cheat a tiny bit.. clearance.  
	    // up to the upstream face of the HornC mother volume.  
      std::string aNStrTmp1(header); aNStrTmp1 += std::string("ICEQFl1");
      G4Tubs* aVol1G = new G4Tubs(aNStrTmp1,radInnerICEQ1, radOuterICEQ1,  
				  0.5*thickICEQ1, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVol1GL = new G4LogicalVolume(aVol1G, myAlumIC, aNStrTmp1);
      
      const double zZeroLocalICEQ = -0.5*lengthMother + 0.010*CLHEP::mm; // to be adjusted...
      // std::cerr << " Inner Conduct. Current Equal. Section, zZeroLocalICEQ " << zZeroLocalICEQ << std::endl;
      G4ThreeVector posTmp1(0.0, 0.0, zZeroLocalICEQ + 0.5*thickICEQ1 + 0.025*CLHEP::mm); 
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp1, aVol1GL, aNStrTmp1 + std::string("_P"),
			volMother, false, 1, true);
 
      const double radOuterICEQ2 = 715.0;
      const double radInnerICEQ2 = 707.0*CLHEP::mm;
      fRadOuterICCurrEqHornC = radOuterICEQ2;
      fRadInnerICCurrEqHornC = radInnerICEQ2;
      std::string  aNStrTmp2(header); aNStrTmp2 += std::string("ICEQbodyUp");
      const double lengthICEQ2 = (907.0 - 0.050)*CLHEP::mm;
      G4Tubs* aVol2G = new G4Tubs(aNStrTmp2,radInnerICEQ2, radOuterICEQ2,  
				  0.5*lengthICEQ2, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVol2GL = new G4LogicalVolume(aVol2G, myAlumIC, aNStrTmp2);
      
      G4ThreeVector posTmp2(0.0, 0.0, zZeroLocalICEQ + 0.5*lengthICEQ2 + 0.0125);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp2, aVol2GL, aNStrTmp2 + std::string("_P"),
			volMother, false, 1, true);
      fHorn3ICQLengthIntoHornMother = lengthICEQ2;
      //
      // The connecting flange.  Install as three tubes. 
      //
      const double radOuterICEQ3 = 715.0*CLHEP::mm; 
      const double radInnerICEQ3 = (570.0 - 0.10)*CLHEP::mm;
      const double thickICEQ3 = (13.0 - 0.0125)*CLHEP::mm; // cheat a tiny bit.. clearance.  
      std::string aNStrTmp3(header); aNStrTmp3 += std::string("ICEQFl3");
      G4Tubs* aVol3G = new G4Tubs(aNStrTmp3,radInnerICEQ3, radOuterICEQ3,  
				  0.5*thickICEQ3, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVol3GL = new G4LogicalVolume(aVol3G, myAlumIC, aNStrTmp3);
      
      G4ThreeVector posTmp3(0.0, 0.0, zZeroLocalICEQ + lengthICEQ2 + 0.5*thickICEQ3 + 0.0125*CLHEP::mm);
      // std::cerr << " Current Equl, vol  " << aNStrTmp3 << " At Z = " << posTmp3[2] << std::endl;
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp3, aVol3GL, aNStrTmp3 + std::string("_P"),
			volMother, false, 1, true);
      
      const double radOuterICEQ4 = 697.0*CLHEP::mm; 
      const double radInnerICEQ4 = (570.0 - 0.10)*CLHEP::mm;
      const double thickICEQ4 = (30.0 - 13.0 - 0.025)*CLHEP::mm; 
      std::string aNStrTmp4(header); aNStrTmp4 += std::string("ICEQFl4");
      G4Tubs* aVol4G = new G4Tubs(aNStrTmp4,radInnerICEQ4, radOuterICEQ4,  
				  0.5*thickICEQ4, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVol4GL = new G4LogicalVolume(aVol4G, myAlumIC, aNStrTmp4);
      
      G4ThreeVector posTmp4(0.0, 0.0, zZeroLocalICEQ + lengthICEQ2 + thickICEQ3 + 0.5*thickICEQ4 + 0.0125*CLHEP::mm); 
      // std::cerr << " Current Equl, vol  " << aNStrTmp4 << " At Z = " << posTmp4[2] << std::endl;
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp4, aVol4GL, aNStrTmp4 + std::string("_P"),
			volMother, false, 1, true);
      const double radOuterICEQ5 = 697.0*CLHEP::mm; 
      const double radInnerICEQ5 = (628.5 - 0.250)*CLHEP::mm;
      const double thickICEQ5 = (55.0 - (thickICEQ4 + thickICEQ3) - 0.050 )*CLHEP::mm; 
      std::string aNStrTmp5(header); aNStrTmp5 += std::string("ICEQFl5");
      G4Tubs* aVol5G = new G4Tubs(aNStrTmp5,radInnerICEQ5, radOuterICEQ5,  
				  0.5*thickICEQ5, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVol5GL = new G4LogicalVolume(aVol5G, myAlumIC, aNStrTmp5);
      
      G4ThreeVector posTmp5(0.0, 0.0, zZeroLocalICEQ + lengthICEQ2 + thickICEQ3 + thickICEQ4 +
			              0.5*thickICEQ5 + 0.075*CLHEP::mm); 
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp5, aVol5GL, aNStrTmp5 + std::string("_P"),
			volMother, false, 1, true);
      //
      // Same for the Outer Current Equalizer section. Part F10071771
      //
      const double radOuterOCEQ1 = 811.5*CLHEP::mm; 
      const double radInnerOCEQ1 = (766.5 + 0.025)*CLHEP::mm;
      const double thickOCEQ1 = (25.0 - 0.0125)*CLHEP::mm; // cheat a tiny bit.. clearance.  
	    // up to the upstream face of the HornC mother volume.  
      std::string aNStrTmp6(header); aNStrTmp6 += std::string("OCEQFlUp");
      G4Tubs* aVol6G = new G4Tubs(aNStrTmp6,radInnerOCEQ1, radOuterOCEQ1,  
				  0.5*thickOCEQ1, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVol6GL = new G4LogicalVolume(aVol6G, myAlumOC, aNStrTmp6);
      
      const double zZeroLocalOCEQ = -0.5*lengthMother + (45.0 - 0.10)*CLHEP::mm; // to be adjusted...
      G4ThreeVector posTmp6(0.0, 0.0, zZeroLocalOCEQ + 0.5*thickOCEQ1);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp6, aVol6GL, aNStrTmp6 + std::string("_P"),
			volMother, false, 1, true);
 
      const double radInnerOCEQ2 = 758.5*CLHEP::mm;
      const double radOuterOCEQ2 = radInnerOCEQ1 - 0.050*CLHEP::mm;
      const double lengthOCEQ2 = (998.0 - 0.050)*CLHEP::mm;
      fRadInnerOCCurrEqHornC = radInnerOCEQ2;
      std::string aNStrTmp7(header); aNStrTmp7 += std::string("OCEQbody");
      G4Tubs* aVol7G = new G4Tubs(aNStrTmp7,radInnerOCEQ2, radOuterOCEQ2,  
				  0.5*lengthOCEQ2, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVol7GL = new G4LogicalVolume(aVol7G, myAlumOC, aNStrTmp7);
      
      G4ThreeVector posTmp7(0.0, 0.0, zZeroLocalOCEQ + 0.5*lengthOCEQ2 + 0.020*CLHEP::mm);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp7, aVol7GL, aNStrTmp7 + std::string("_P"),
			volMother, false, 1, true);
      fHorn3OCQLengthIntoHornMother = lengthOCEQ2;
      // 
      // One more ...
      //
      const double radOuterOCEQ3 = radInnerOCEQ2 - 0.050*CLHEP::mm; 
      const double radInnerOCEQ3 = 714.0*CLHEP::mm;
      const double thickOCEQ3 = (25.0 - 0.0125)*CLHEP::mm; // cheat a tiny bit.. clearance.  
	    // up to the upstream face of the HornC mother volume.  
      std::string aNStrTmp8(header); aNStrTmp8 += std::string("OCEQF3Dw");
      G4Tubs* aVol8G = new G4Tubs(aNStrTmp8,radInnerOCEQ3, radOuterOCEQ3,  
				  0.5*thickOCEQ3, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVol8GL = new G4LogicalVolume(aVol8G, myAlumOC, aNStrTmp8);
      
      G4ThreeVector posTmp8(0.0, 0.0, zZeroLocalOCEQ + 973.0*CLHEP::mm + 0.5*thickOCEQ3);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp8, aVol8GL, aNStrTmp8 + std::string("_P"),
			volMother, false, 1, true);
       
      // Alumina insulators. skip for now.. They are at a radius of ~ 850 mm, 
      // Not that much materials .
      //
      
    }
   } else {
       
       // Standardized outer conductor upstream connections to stripline
       // OC bend around ceramic ring: use 3 cylinders; same as HornB.
       // Radii relative to outer conductor outer radius, usually 570 + 25.4 = 595.4 mm
       const double radiusOCB1 = radOuterOC + 97.22*CLHEP::mm; // 692.62*CLHEP::mm;
       const double radiusOCB2 = radOuterOC + 71.82*CLHEP::mm; // 667.22*CLHEP::mm;
       const double radiusOCB3 = radOuterOC + 189.3*CLHEP::mm; // 784.70*CLHEP::mm;
       const double thickOCB1 = 41.27*CLHEP::mm;
       // Scale this to avoid upstream overlaps if varying the OC length
       const double thickOCB2 = 138.11*ratioOC*CLHEP::mm;
       const double thickOCB3 = 25.4*CLHEP::mm;

       // Position of upstream end of the main outer conductor cylinder
       const double zLocalOCB = zEndOfIC - thickDwnICFlangeTr - lengthOCBody - 0.10*CLHEP::mm;
       {
	   // Extend radially
	   std::string aNStr1(header); aNStr1 += std::string("OCUSBend1");
	   G4Tubs* aVol1 = new G4Tubs(aNStr1, radInnerOC, radiusOCB1, 0.5*thickOCB1,
				      0.0, 360.0*CLHEP::degree);
	   
	   G4LogicalVolume* aVol1L = new G4LogicalVolume(aVol1, myAlumOC, aNStr1);
	   G4ThreeVector pos1(0.0, 0.0, zLocalOCB - thickOCB1*0.5);
	   new G4PVPlacement((G4RotationMatrix*) 0, pos1, aVol1L, aNStr1 + std::string("_P"),
			     volMother, false, 1, true);
	   
	   // Extend longitudinally
	   std::string aNStr2(header); aNStr2 += std::string("OCUSBend2");
	   G4Tubs* aVol2 = new G4Tubs(aNStr2, radiusOCB2, radiusOCB1, 0.5*thickOCB2,
				      0.0, 360.0*CLHEP::degree);
	   
	   G4LogicalVolume* aVol2L = new G4LogicalVolume(aVol2, myAlumOC, aNStr2);
	   G4ThreeVector pos2(0.0, 0.0, zLocalOCB - thickOCB1 - thickOCB2*0.5);
	   new G4PVPlacement((G4RotationMatrix*) 0, pos2, aVol2L, aNStr2 + std::string("_P"),
			     volMother, false, 1, true);
	   
	   // Extend radially again
	   std::string aNStr3(header); aNStr3 += std::string("OCUSBend3");
	   G4Tubs* aVol3 = new G4Tubs(aNStr3, radiusOCB2, radiusOCB3, 0.5*thickOCB3,
				      0.0, 360.0*CLHEP::degree);
	   
	   G4LogicalVolume* aVol3L = new G4LogicalVolume(aVol3, myAlumOC, aNStr3);
	   G4ThreeVector pos3(0.0, 0.0, zLocalOCB - thickOCB1 - thickOCB2 - thickOCB3*0.5);
	   new G4PVPlacement((G4RotationMatrix*) 0, pos3, aVol3L, aNStr3 + std::string("_P"),
			     volMother, false, 1, true);
       }

       // Short downstream inner conductor radial equalization section
       const double endICEqLength = 28.58*CLHEP::mm;
       {
	   // Extend radially
	   std::string aNStr(header); aNStr += std::string("ICEq");
	   G4Tubs* aVol = new G4Tubs(aNStr, radICSShapedCyl, radInnerOC, 0.5*endICEqLength,
				     0.0, 360.0*CLHEP::degree);
	   
	   G4LogicalVolume* aVolL = new G4LogicalVolume(aVol, myAlumIC, aNStr);
	   G4ThreeVector pos(0.0, 0.0, zEndUpstrIO - lengthICCurrEq - 0.5*endICEqLength);
	   new G4PVPlacement((G4RotationMatrix*) 0, pos, aVolL, aNStr + std::string("_P"),
			     volMother, false, 1, true);
       }

        // Ceramic ring, assume alumina i.e. aluminium oxide (Al2O3). Use same info from Horn B
	const double radiusCeramic = radInnerOC + 51.19*CLHEP::mm;
	// Length thickness given by z difference between the US bend and the short IC eq radial section
	const double thickCeramic = fabs((zEndUpstrIO - lengthICCurrEq) - (zLocalOCB - thickOCB1));
	G4Material* alumina = G4Material::GetMaterial("Alumina");
	{
	    std::string aNStr(header); aNStr += std::string("OCCeramic");
	    G4Tubs* aVol = new G4Tubs(aNStr, radInnerOC, radiusCeramic, 0.5*thickCeramic,
				      0.0, 360.0*CLHEP::degree);

	    G4LogicalVolume* aVolL = new G4LogicalVolume(aVol, alumina, aNStr);
	    G4ThreeVector pos(0.0, 0.0, zLocalOCB - thickOCB1 - 0.5*thickCeramic);
	    new G4PVPlacement((G4RotationMatrix*) 0, pos, aVolL, aNStr + std::string("_P"),
			      volMother, false, 1, true);
	}

	// Flange sections after ceramic ring for stripline connection; use outer conductor aluminium
	const double radiusConn3 = radiusCeramic + 20.83*CLHEP::mm;
	//const double lengthConn3End = 25.4*CLHEP::mm;
	const double lengthConn3 = 115.89*CLHEP::mm;
	const double zConn1 = zLocalOCB - thickOCB1 - thickCeramic - 0.5*endICEqLength;
	const double zConn3 = zConn1 - endICEqLength;
	const double lengthConn4 = 25.4*CLHEP::mm;
	// Assume same radial extent as outer conductor end piece, starting from ceramic outer radius
	const double radiusConn4 = radiusCeramic + (radiusOCB3 - radiusOCB2);
	{
	    std::string aNStr1(header); aNStr1 += std::string("Conn1");
	    G4Tubs* aVol1 = new G4Tubs(aNStr1, radInnerOC, radiusCeramic, 0.5*endICEqLength,
				       0.0, 360.0*CLHEP::degree);

	    G4LogicalVolume* aVol1L = new G4LogicalVolume(aVol1, myAlumOC, aNStr1);
	    G4ThreeVector pos1(0.0, 0.0, zConn1);
	    new G4PVPlacement((G4RotationMatrix*) 0, pos1, aVol1L, aNStr1 + std::string("_P"),
			      volMother, false, 1, true);

	    std::string aNStr2(header); aNStr2 += std::string("Conn2");
	    G4Tubs* aVol2 = new G4Tubs(aNStr2, radICSShapedCyl, radiusCeramic, 0.5*endICEqLength,
				       0.0, 360.0*CLHEP::degree);

	    G4LogicalVolume* aVol2L = new G4LogicalVolume(aVol2, myAlumOC, aNStr2);
	    G4ThreeVector pos2(0.0, 0.0, zConn1 - endICEqLength);
	    new G4PVPlacement((G4RotationMatrix*) 0, pos2, aVol2L, aNStr2 + std::string("_P"),
			      volMother, false, 1, true);

	    std::string aNStr3(header); aNStr3 += std::string("Conn3");
	    G4Tubs* aVol3 = new G4Tubs(aNStr3, radiusCeramic, radiusConn3, 0.5*lengthConn3,
				       0.0, 360.0*CLHEP::degree);

	    G4LogicalVolume* aVol3L = new G4LogicalVolume(aVol3, myAlumOC, aNStr3);
	    G4ThreeVector pos3(0.0, 0.0, zConn3);
	    new G4PVPlacement((G4RotationMatrix*) 0, pos3, aVol3L, aNStr3 + std::string("_P"),
			      volMother, false, 1, true);

	    std::string aNStr4(header); aNStr4 += std::string("Conn4");
	    G4Tubs* aVol4 = new G4Tubs(aNStr4, radiusCeramic, radiusConn4, 0.5*lengthConn4,
				       0.0, 360.0*CLHEP::degree);

	    G4LogicalVolume* aVol4L = new G4LogicalVolume(aVol4, myAlumOC, aNStr4);
	    G4ThreeVector pos4(0.0, 0.0, zConn3 - 0.5*lengthConn3 - 0.5*lengthConn4);
	    new G4PVPlacement((G4RotationMatrix*) 0, pos4, aVol4L, aNStr4 + std::string("_P"),
			      volMother, false, 1, true);

	    // Track starting z location and radii for the striplines
	    fZStartEngHornCStripL = pos4[2] - 0.5*lengthConn4;
	    fRInStartEngHornCStripL = radICSShapedCyl;
	    fROutStartEngHornCStripL = radiusConn4;
	    
	}
	
   } // End standardized sections connecting to upstream striplines

   
   for (size_t k=0; k != fZCoordCDRevisedHornC.size(); k++) {
       fZCoordCDRevisedHornC[k] += distUpstrCurrEQToBeginIC+ 0.050*CLHEP::mm; // From the beginning of the mother volume.
       if (sC) {fZCoordCDRevisedHornC[k] += zMotherShift;} // Extra correction for standardized horn from extending mother volume for striplines
   }
   //
   // Check the exact R/Z coordinates...
   //
   std::cerr << " Dump of the R/Z map, accurate, for the magnetic field " << std::endl; 
   for (size_t k=0; k != fZCoordCDRevisedHornC.size(); k++) {
       std::cerr << "  " << k << " " << fRInCoordCDRevisedHornC[k] << " " << fZCoordCDRevisedHornC[k] << std::endl;
   }
    
}

void LBNEVolumePlacements::PreparePolyconForConceptHornA() {
 
 // So we simplify. We remove the bulge at the downstream end. 
//
     SetUseHorn1PolyNumInnerPts(10);
     SetUseHornsPolyNumInnerPts(1, 10);
     // Dimension are based on the NX tool . 
     const double outRadMax = 220.52; // Drawing F10068454.  The inner radius of the OC, some 47 mm from the start of the target. 
                                          // The upstream out flange has an outer radius of 665. mm , 1 mm clearance
     const double outLengthMax = 2277. + 25.; // Drawing 10068454. Includes the Upstr and downstream Inner to Outer radius. 
      // Nore we will have to shift the mother volume by ~50.00 mm, the distance between the most upstream point 
      // of the I/O piece of the upstream I/O transition and the start of the inner conductor. 
      // Also add ~2 mm for the Outer I/O transition. Approximate
   // for the geometry with the bulge for downstream I/O section.
   // Oct 13 2016 
     
     G4ThreeVector v1(outRadMax, 1.2500,  0.00);
     SetHorn1PolyInnerThreeVect(0, v1);
     SetHornsPolyInnerThreeVect(1, 0, v1);
     const double inRadMinCyl = 43.0; // Inner Inner radius. for the cylindrical pieces
      //  Exact, Clearance of 150 microns or so in Horn1PolyM1  
      //  declaration...    See Drawing F10068382
     //
     // Tracking difficulty, the HornPolyM1 volume is too close to the IC.  we try to put more than 100 microns.. 
     // rare bug geomNav0003 problem. 
     G4ThreeVector v2(inRadMinCyl -3.0,  2.000,  1.00);
     SetHorn1PolyInnerThreeVect(1, v2);
     SetHornsPolyInnerThreeVect(1, 1, v2);
     const double endOfCylIC = 1170.5 + 25. + 25.; // include the thick piece of Al at a radius of 43 + 2 + 25. 
     
     G4ThreeVector v3(inRadMinCyl - 3.0,  2.000, endOfCylIC ); // Inner Rad starts decreasing . 100 microns
     // This is the tapered version.  
     SetHorn1PolyInnerThreeVect(2, v3);
     SetHornsPolyInnerThreeVect(1, 2, v3);
    // Now the conical section.  
     const double endOfIC = 2188. + 25.0 + 1.; // 25. to include the thickness of 
     // the bulk cylinder upstr of IC, from R 43+50 to R ~220 
     const double inRadMin = 33.0; 
     G4ThreeVector v4(inRadMin - 3.0,  2.000,  endOfIC); //  
     SetHorn1PolyInnerThreeVect(3, v4);
     SetHornsPolyInnerThreeVect(1, 3, v4);
     const double radOutIOC = 86.2;
     for (int kTheta = 1; kTheta != 6; kTheta++) {
       const double thetaIOC = kTheta*M_PI/10.; 
       
       G4ThreeVector vkTH(inRadMin - 0.1 + radOutIOC*(1.0-std::cos(thetaIOC)), 
                         2. + 5.*std::sin(thetaIOC),  
			 endOfIC + radOutIOC*std::sin(thetaIOC) + 2.0*CLHEP::mm); 
			 // It has curvature... 2 mm clearance... Maintainance headache, 
     // duplicate constants wit those in PlaceFinalLBNFConceptHornA
        SetHorn1PolyInnerThreeVect(3+kTheta, vkTH);
        SetHornsPolyInnerThreeVect(1, 3+kTheta, vkTH);
     }
    //
     G4ThreeVector v10(outRadMax,  0.020, outLengthMax+0.001 + 3.0*CLHEP::mm); // Thickness is virtual
     SetHorn1PolyInnerThreeVect(9, v10);
     SetHornsPolyInnerThreeVect(1, 9, v10);

     //fix mag field
     SetHorn1PolyOuterRadius(outRadMax); 
     SetHornsPolyOuterRadius(1, outRadMax);
     

}
 void LBNEVolumePlacements::PreparePolyconForConceptHornB() {

     SetUseHornsPolyNumInnerPts(2, 11);
     const double outRadMax = (811.5 + 2.0); // set by the Downstream OC current equalizer section connection pads  
     // Includes the upstream and downstream Inner to Outer transition. 
     // Also (the ~ 2 cm ) the thickness of the downstream flange, and the upstream few cm length of the 
     // current transition sections.  does not includes the downstream section of these. 
     const double distUpstreamToBeginIC = 242.25;      
     G4ThreeVector v1(outRadMax, 0.05,  0.00);
     SetHornsPolyInnerThreeVect(2, 0, v1);
     const double inRadMin = 159.0; // Inner Inner radius.  Exact, Clearance of 150 microns or so in Horn1PolyM1  
      //  declaration...    See Drawing F10071359
     G4ThreeVector v2(inRadMin,  3.000,  1.00);
     SetHornsPolyInnerThreeVect(2, 1, v2);
     double zzTmp = 1090. + distUpstreamToBeginIC; // We take the downstream edge.  
     G4ThreeVector v3(inRadMin,  3.0,  zzTmp); // Inner Rad starts increasing. 
     SetHornsPolyInnerThreeVect(2, 2, v3);
     zzTmp += 878.67;
     G4ThreeVector v4(81.0,  2.000, zzTmp); 
     SetHornsPolyInnerThreeVect(2, 3, v4);
     zzTmp += 62.368;
     G4ThreeVector v5(81.0,  3.0, zzTmp); //
     SetHornsPolyInnerThreeVect(2, 4, v5);
     zzTmp += 22.31;
     G4ThreeVector v6(83.6,  3.0, zzTmp); // This in reality a curve transition, but will be approximate as a straight cone. 
     SetHornsPolyInnerThreeVect(2, 5, v6);
     zzTmp += 640.38 ;
     G4ThreeVector v7(223.,  3.0, zzTmp); // Took the middle of a 2nd curve transtition, to the downstream cylindrical 
     SetHornsPolyInnerThreeVect(2, 6, v7);
     zzTmp += 1042.8 + 0.5; // the end of the last IC cylindrical section. 500 microns added. 
     G4ThreeVector v8(225.,  3.0, zzTmp); // Also approximate. Not essential
     SetHornsPolyInnerThreeVect(2, 7, v8);
     // We add now the downstream Inner to Outer transition section,  
     zzTmp += 150. + 1.0; // the end of the last of this transition
     G4ThreeVector v9(225.,  3.0, zzTmp); // Also approximate. Not essential
     SetHornsPolyInnerThreeVect(2, 8, v9);
     zzTmp += 975. - 151.; // the end current equlizer section.   
     G4ThreeVector v10(630.,  3.0, zzTmp); // Also approximate. Not essential
     SetHornsPolyInnerThreeVect(2, 9, v10);
     zzTmp += 0.5; // clearance.. near the end. 
     G4ThreeVector v11(outRadMax,  0.05, zzTmp);
     SetHornsPolyInnerThreeVect(2, 10, v11);
         
     SetHornsPolyOuterRadius(2, outRadMax);
     const double zStartHorn2Set = GetHornsPolyZStartPos(2);
     SetHornsPolyZStartPos(2, (zStartHorn2Set - 0.5*distUpstreamToBeginIC));
      //Place it such that the start of the effective field region is 1/2 way between the start of 
      // of the upstream IO trnasition, and the beginning of the IC at the same location as 
     std::cerr << " Shifting start of Horn2 magnetic field region from " << zStartHorn2Set 
               << " by " << -1.*distUpstreamToBeginIC << " to take into account I/O transition. " << std::endl;
     // for simplified (idealistic) horn) . Accurate to a ~ cm
     
}
//

void LBNEVolumePlacements::PreparePolyconForConceptHornC() {
//
// The current magnetic field map used the optimized, simple, polycone representation of the 
// inner conductor. We might as well doing it a bit more precisely than for Horn B, since the curved 
// section are a bit longer. If successul, we'll got back to HornB, at a later stage 
//  
// December 20-23: Revision 2, from drawing Nx9,  F10071767, and related.
//
     bool sC = GetUseStandardEngHornC();

     SetUseHornsPolyNumInnerPts(3, 33); /// Obtained by counting the number of instance of SetUseHornsPolyNumInnerPts
     const double outRadMax = (811.5 + 2.0)*CLHEP::mm; // Drawing F10071771.  with 2 mm clearance

     // Driven by the upstream Current Equalizer section outer, upstream flange.  
     // Includes the upstream and downstream Inner to Outer transition. 
     // Also (the ~ 2 cm ) the thickness of the downstream flange, and the upstream few cm length of the 
     // current transition sections.  does not includes the downstream section of these. 
     const double distUpstreamIOToBeginIC = (237.451 - 106.0479 + 0.025)*CLHEP::mm;
     const double distUpstrCurrEQToBeginIC = (926.0 + 0.025)*CLHEP::mm;
     G4ThreeVector v1(outRadMax, 0.05, 0.00);
     SetHornsPolyInnerThreeVect(3, 0, v1);
     const double inRadMinCurrEq = (707.0 - 1.0)*CLHEP::mm;
     G4ThreeVector v2(inRadMinCurrEq, 4.000, 1.00);
     SetHornsPolyInnerThreeVect(3, 1, v2);
     const double inRadMin = sC ? 270.0*CLHEP::mm : 284.0*CLHEP::mm; // Inner inner radius. Exact, clearance of 150 microns or so in Horn1PolyM1
                                                                     // declaration; see Drawing F10071765
     G4ThreeVector v2a(inRadMinCurrEq, 4.000, distUpstrCurrEQToBeginIC - 1.0*CLHEP::mm - distUpstreamIOToBeginIC);
     SetHornsPolyInnerThreeVect(3, 2, v2a);
     
     G4ThreeVector v2b(inRadMin, 4.000, distUpstrCurrEQToBeginIC - 1.0*CLHEP::mm);
     SetHornsPolyInnerThreeVect(3, 3, v2b);
     
     double zzTmp = (336.8430*CLHEP::mm + distUpstrCurrEQToBeginIC);
     G4ThreeVector v3(inRadMin, 4.0, zzTmp); // Inner radius starts increasing
     int iNumPt = 4;
     SetHornsPolyInnerThreeVect(3, iNumPt, v3);
     fLBNFOptimConceptDesignHornCNumStepIC[0] = 3;
     //
     // A radial curve
     const double distZPtU1 = (398.2670 - 336.8430)*CLHEP::mm;
     const double deltaRU1 = inRadMin - 262.9119*CLHEP::mm;
     const double thetaArcU1 = std::atan(deltaRU1/(0.5*distZPtU1));
     const double outRadU1 = distZPtU1/std::sin(thetaArcU1);
     const int numStepU1 = 8; // should be fine enough
     const double thetaStepU1 = thetaArcU1/numStepU1;
     for (int iStepU1 = 0; iStepU1 != numStepU1; iStepU1++) {
       const double thU1 = thetaStepU1*(iStepU1+1);
       const double rrU1 = inRadMin - outRadU1 * (1.0 - std::cos(thU1));
       const double dzU1 = outRadU1*std::sin(thU1);
       G4ThreeVector vTmpU1(rrU1, 4.0, zzTmp + dzU1);
       iNumPt++;
       SetHornsPolyInnerThreeVect(3, iNumPt, vTmpU1);
     }
     fLBNFOptimConceptDesignHornCNumStepIC[1] = numStepU1;
     
     zzTmp += 216.2623*CLHEP::mm; // Now we go straight to the next intersection
     const double distZPtU2 = (586.2743 - 553.1053)*CLHEP::mm; 
     const double inRadMinU2 = 142.3876*CLHEP::mm; 
     G4ThreeVector vU1ToU2(inRadMinU2, 4.000, zzTmp); iNumPt++;
     SetHornsPolyInnerThreeVect(3, iNumPt, vU1ToU2);
     fLBNFOptimConceptDesignHornCNumStepIC[2] = 1;
     const double innerRadNeck = 131.0*CLHEP::mm;
     const double deltaRadMinU32 = inRadMinU2 - innerRadNeck;
     const double distZPtU2byHalf = 0.5*distZPtU2;
     const double thetaArcU2 = std::atan(deltaRadMinU32/(distZPtU2byHalf));
     const int numStepU2 = 6; // should be fine enough 
     const double thetaStepU2 = thetaArcU2/numStepU2;
     const double outRad2 = distZPtU2/std::sin(thetaArcU2);
     double thetaCurrU2 = thetaArcU2;  
     for (int iStepU2 = 0; iStepU2 != numStepU2; iStepU2++) {
       thetaCurrU2 -= thetaStepU2;
       const double drrU2 = outRad2*(1.0-std::cos(thetaCurrU2));
       const double dzU2 = outRad2*std::sin(thetaCurrU2);
       G4ThreeVector vTmpU2(innerRadNeck + drrU2, 4.0, zzTmp + distZPtU2 - dzU2);
       iNumPt++;
       SetHornsPolyInnerThreeVect(3, iNumPt, vTmpU2);
     }
     zzTmp += distZPtU2;
     fLBNFOptimConceptDesignHornCNumStepIC[3] = numStepU2;
     //
     // Next we have the neck
     // 
     if (sC) {
	 zzTmp += (778.16 - 650.8)*CLHEP::mm;
     } else {
	 zzTmp += 118.9697*CLHEP::mm;
     }
     G4ThreeVector vNeckD(innerRadNeck, 4.000, zzTmp); iNumPt++;
     SetHornsPolyInnerThreeVect(3, iNumPt, vNeckD);
     fLBNFOptimConceptDesignHornCNumStepIC[4] = 1;
     //
     // Neck to downstream cone transition
     const double distZPtD1 = (147.8974 - 118.9697)*CLHEP::mm;
     const double innerRadD1 = 135.4465*CLHEP::mm;
     const double deltaInnerRadD1 = innerRadD1 - innerRadNeck;
     // const double thetaArcD1 = std::atan(deltaInnerRadD1/distZPtD1byHalf);
     // theta is a bit bigger than the other case... refine
     const double outRad3 = (distZPtD1*distZPtD1 + deltaInnerRadD1*deltaInnerRadD1)/(2.0*deltaInnerRadD1);
     const double thetaArcD1 = std::asin(distZPtD1/outRad3);
     const int numStepD1 = 4;
     const double thetaStepD1 = thetaArcD1/numStepD1;
     double thetaCurrD1 = 0.0;
     for (int iStepD1 = 0; iStepD1 != numStepD1; iStepD1++) {
       thetaCurrD1 += thetaStepD1;
       const double drrD1 = outRad3*(1.0-std::cos(thetaCurrD1));
       const double dzD1 = outRad3*std::sin(thetaCurrD1);
       G4ThreeVector vTmpD1(innerRadNeck + drrD1, 4.0, zzTmp + dzD1);
       iNumPt++;
       SetHornsPolyInnerThreeVect(3, iNumPt, vTmpD1);
     }
     zzTmp += distZPtD1;
     fLBNFOptimConceptDesignHornCNumStepIC[5] = numStepD1;
     //
     // The downstream cone. 
     //
     const double innerRadD2 = 357.7245*CLHEP::mm;
     const double distZPtD2 = sC ? (1565.69 - 778.16)*CLHEP::mm : 735.5382*CLHEP::mm;
     zzTmp += distZPtD2;
     G4ThreeVector vTmpD2(innerRadD2, 4.0, zzTmp);
     iNumPt++;
     SetHornsPolyInnerThreeVect(3, iNumPt, vTmpD2);
     fLBNFOptimConceptDesignHornCNumStepIC[6] = 1;
     //
     // The last curve section.
     //
     const double distZPtD3 = 28.9277*CLHEP::mm;
     const double distZPtD3byHalf = 0.5*distZPtD3;
     const double innerRadD3 = 362.0*CLHEP::mm;
     const double deltaInnerRadD3 = innerRadD3 - innerRadD2;
     const double thetaArcD3 = std::atan(deltaInnerRadD3/distZPtD3byHalf);
     const int numStepD3 = 4;
     const double thetaStepD3 = thetaArcD3/numStepD3;
     const double outRad5 = distZPtD3/std::sin(thetaArcD3);
     double thetaCurrD3 = thetaArcD3;
     for (int iStepD3 = 0; iStepD3 != numStepD3; iStepD3++) {
       thetaCurrD3 -= thetaStepD3;
       const double drrD3 = outRad5*(1.0-std::cos(thetaCurrD3));
       const double dzD3 = outRad5*std::sin(thetaCurrD3);
       G4ThreeVector vTmpD3(innerRadD3 - drrD3, 4.0, zzTmp + distZPtD3 - dzD3);
       iNumPt++;
       SetHornsPolyInnerThreeVect(3, iNumPt, vTmpD3);
     }
     zzTmp += distZPtD3;
     fLBNFOptimConceptDesignHornCNumStepIC[7] = numStepD3;
     // The downstream tube..
     if (sC) {
	 zzTmp += (2123.87 - 1565.69)*CLHEP::mm;
     } else {
	 zzTmp += 554.3802*CLHEP::mm;
     }
     G4ThreeVector vTmpD5(innerRadD3, 4.0, zzTmp);
     iNumPt++;
     SetHornsPolyInnerThreeVect(3, iNumPt, vTmpD5);
     // We add a 45 degree section for to the downstream torus 
     
     zzTmp += 138.0*CLHEP::mm; // with 10 mm clearance... 
     // The downstream tube.. 
     G4ThreeVector vTmpD6(innerRadD3, 4.0, zzTmp);
     iNumPt++;
     SetHornsPolyInnerThreeVect(3, iNumPt, vTmpD6);
     // Going up to the inner radius of the outer conductor 
     zzTmp += 0.5*CLHEP::mm;
     G4ThreeVector vTmpD7(701.0*CLHEP::mm, 4.0, zzTmp);
     iNumPt++;
     SetHornsPolyInnerThreeVect(3, iNumPt, vTmpD7);
     fLBNFOptimConceptDesignHornCNumStepIC[8] = 1;
         
     SetHornsPolyOuterRadius(3, outRadMax);
     const double zStartHorn3SetUser = this->GetHornsPolyZStartPos(3);
     const double zStartHorn3Set = this->GetHornsPolyZStartPos(3) - distUpstrCurrEQToBeginIC + 0.5*131.254*CLHEP::mm; 
     // last number is the radius of the upstream I/O transition. 
     this->SetHornsPolyZStartPos(3, zStartHorn3Set);
      //Place it such that the start of the effective field region is 1/2 way between the start of 
      // of the upstream IO trnasition, and the beginning of the IC at the same location as 
     std::cerr << " Shifting start of Horn3 magnetic field region from " << zStartHorn3SetUser 
               << " to " << zStartHorn3Set << " to take into account current Eq and  I/O transition. " << std::endl;
     //
     // Now we print the result... 
     //
     //     std::ofstream fOut("./HornCRZ.txt");
     //     fOut << " Z ZfIC R " << std::endl;
     //     for(std::vector<G4ThreeVector>::const_iterator itD = fHornsPolyListRinThickZVects[2].begin();
     //       itD != fHornsPolyListRinThickZVects[2].end(); itD++) {
     //       fOut << " " << itD->z() << " " << itD->z() - distUpstrCurrEQToBeginIC << " " << itD->x() << std::endl;
     //     }
     //     fOut.close();
     //     std::cerr << " And quit for now.... " << std::endl; exit(2);
}
void LBNEVolumePlacements::PlaceFinalLBNFConceptStripLinesConnectHornC() {
  
    // Standardized Horn C design
    if (GetUseStandardEngHornC()) {
	this->PlaceLBNFStandardHornCStriplines();
	return;
    }
   
    std::string header("LBNFConceptHornCStrpL");
    const LBNEVolumePlacementData *plDatMotherTunnel = this->Find(header, "Tunnel", 
                  "LBNEVolumePlacements::PlaceFinalLBNFConceptStripLinesConnectHornC");
    const LBNEVolumePlacementData *plDatMotherHorn3 = this->Find(header, "LBNFSimpleHorn3Container", 
                  "LBNEVolumePlacements::PlaceFinalLBNFConceptHornB");
	  
    const double lengthHornC = plDatMotherHorn3->fParams[2];
    const double lengthStripZoneEff = 376.75*CLHEP::mm ; // part F10071884
    const double zPosStripZone = plDatMotherHorn3->fPosition[2] - 0.5*lengthHornC 
                                  - 0.5*lengthStripZoneEff - 5.0*CLHEP::mm; // Such that we can study 
				  // misalignments. 
    const double halfWidthZone = 820.0; // 5 cm clearance. 			      		  
    G4Material *myAlum = G4Material::GetMaterial("Aluminum");
    G4Material *myAir = G4Material::GetMaterial("Air");
    // A mother volume for convenience of top/down declaration of the geometry. 
     // model dependent.. 
    std::string aNStrTmp1(header); aNStrTmp1 += std::string("Mother");
    G4Box* aVolM = new G4Box(aNStrTmp1, halfWidthZone, halfWidthZone, 0.5*lengthStripZoneEff);  
    G4LogicalVolume *volMotherLoc = new G4LogicalVolume(aVolM, myAir, aNStrTmp1);
    G4ThreeVector posTmpM(0., 0.,  zPosStripZone); // ..
    G4LogicalVolume *volMother = plDatMotherTunnel->fCurrent;
    new G4PVPlacement((G4RotationMatrix *) 0, posTmpM, volMotherLoc, aNStrTmp1 + std::string("_P"),
                                                 volMother, false, 1, true);
    // 
    // Crude installation, 4 x 3 volumes in all. 
    //
    const double stripThick = 9.5250*CLHEP::mm;
    const double stripWidth = 200.0*CLHEP::mm;
    const double stripConnBlock = 100.0*CLHEP::mm;
    const double radLoc45DegIOC = 800.50*CLHEP::mm; // Correct to a few mm.  
    
    //
    // The connection block, approximated as just one thick piece of Al. 
    // Assume the longitudinal gap between the strip line is zero. 
     //
     std::string aNStr45D(header); aNStr45D += std::string("Conn45D");
     G4Box* aVol45DG = new G4Box(aNStr45D, 0.5*stripWidth, 0.5*stripConnBlock, 2.0*0.5*stripThick); // 2 of them  
     G4LogicalVolume *aVol45DGL = new G4LogicalVolume(aVol45DG, myAlum, aNStr45D);
     const double zLocalCurrent = 0.5*lengthStripZoneEff - stripThick - 0.010*CLHEP::mm;
     //
     // The sections that are parallel to the Z axis., rotated by 45 degrees. 
     // 
     const double lengthLong45D = (345.0 - 0.5)*CLHEP::mm;
     std::string aNStrLongD(header); aNStrLongD += std::string("Long45D");
     G4Box* aVol45LG = new G4Box(aNStrLongD, 0.5*stripWidth, 2.0*0.5*stripThick*1.10, 0.5*lengthLong45D ); 
     // The exta 1.05 is to take into account the curve. Good to ~ 5 to 10 % in material budget.  
     G4LogicalVolume *aVol45LGL = new G4LogicalVolume(aVol45LG, myAlum, aNStrLongD);
     
     const double radLoc45LongIOC = (811.50 - 170.)*CLHEP::mm; // Correct to a few cm.  
     for (int kPhi=0; kPhi != 4; kPhi++) {
       std::ostringstream phiIOCStrStr; phiIOCStrStr << "phi" << kPhi;
       const double anglePhiPlate = (kPhi+1)*M_PI/2. - M_PI/4.; 
       fRotHornBStrpLineConnFlatC[kPhi] = new G4RotationMatrix;
       fRotHornBStrpLineConnFlatC[kPhi]->rotateZ(anglePhiPlate);
       double xLocalPlateIOC = radLoc45DegIOC*std::cos(anglePhiPlate);
       double yLocalPlateIOC = radLoc45DegIOC*std::sin(anglePhiPlate);
       G4ThreeVector posTmp1IOC(xLocalPlateIOC,  yLocalPlateIOC, zLocalCurrent); 
       new G4PVPlacement(fRotHornBStrpLineConnFlatC[kPhi], posTmp1IOC, 
	                     aVol45DGL, aNStr45D + phiIOCStrStr.str() + std::string("_P"),
                                                volMotherLoc , false, 1, true);
       double xLocalPlateIOL = radLoc45LongIOC*std::cos(anglePhiPlate);
       double yLocalPlateIOL = radLoc45LongIOC*std::sin(anglePhiPlate);
       G4ThreeVector posTmp1IOL(xLocalPlateIOL,  yLocalPlateIOL, -0.5*lengthStripZoneEff + 0.5*lengthLong45D + 0.01*CLHEP::mm);
//       std::cerr << " Position of long plate " << posTmp1IOL << std::endl;
       new G4PVPlacement(fRotHornBStrpLineConnFlatC[kPhi], posTmp1IOL, 
	                     aVol45LGL, aNStrLongD + phiIOCStrStr.str() + std::string("_P"),
                                                volMotherLoc , false, 1, true);
     }
     //
     // The 4 vertical segments, slight covering the Outer-Inner conductor region. 
     // So we put it in. 
     //
     const double heightVertStrip = 329.0*CLHEP::mm; // Good to 5 cm. Ugly Nx9 measurement. 
     const double widthVertStrip = 2.0*stripThick;
     const double depthVertStrip = stripWidth;
     const double xLocVertStrip = 537.0*CLHEP::mm;
     const double yLocVertStrip = 0.5*heightVertStrip + 5.0*CLHEP::mm;
     std::string aNStrVert(header); aNStrVert += std::string("Vert");
     G4Box* aVolVertLG = new G4Box(aNStrVert, 0.5*widthVertStrip, 0.5*heightVertStrip, 0.5*depthVertStrip); 
     // The exta 1.05 is to take into account the curve. Good to ~ 5 to 10 % in material budget.  
     G4LogicalVolume *aVolVertLGL = new G4LogicalVolume(aVolVertLG, myAlum, aNStrVert);
     G4ThreeVector posTmpIOV(0., 0.,  -0.5*lengthStripZoneEff + 0.5*depthVertStrip + 0.1*CLHEP::mm);
     std::string posXYStr;
     for (int kS=0; kS != 4; kS++) {
       switch (kS) {
         case 0:
	   posTmpIOV[0] = xLocVertStrip; posTmpIOV[1] = yLocVertStrip; 
	   posXYStr = std::string("UpLeft");
	   break;
         case 1:
	   posTmpIOV[0] = xLocVertStrip; posTmpIOV[1] = -1.*yLocVertStrip; 
	   posXYStr = std::string("DwnLeft");
	   break;
         case 2:
	   posTmpIOV[0] = -1.0*xLocVertStrip; posTmpIOV[1] = yLocVertStrip; 
	   posXYStr = std::string("UpRight");
	   break;
         case 3:
	   posTmpIOV[0] = -1.0*xLocVertStrip; posTmpIOV[1] = -1.*yLocVertStrip; 
	   posXYStr = std::string("DwnRight");
	   break;
       }
       new G4PVPlacement((G4RotationMatrix *) 0, posTmpIOV, aVolVertLGL, 
                                  aNStrVert + posXYStr + std::string("_P"),
                                                 volMotherLoc, false, 1, true);
     }
     // 
     // Lastly, the horizontal segment and their support. Rough guess!. 
     // Note that this volume will be located at radius greater than the outer Inner conductor region, mostly. 
     // Very crude dimension.  Could be reviewed at a later stage. 
     //
     const double heightHorzStrip = 1.05*(5.0*stripThick); // 5% more the connector plates. 
     // in front. 
     const double widthHorzStrip = 162.0; 
     const double depthHorzStrip = stripWidth*CLHEP::mm;
     const double xLocHorzStrip = 678.*CLHEP::mm; // also aproximate.
     std::string aNStrHorz(header); aNStrHorz += std::string("Horz");
     G4Box* aVolHorzLG = new G4Box(aNStrHorz, 0.5*widthHorzStrip, 0.5*heightHorzStrip, 0.5*depthHorzStrip); 
     // The exta 1.05 is to take into account the curve. Good to ~ 5 to 10 % in material budget.  
     G4LogicalVolume *aVolHorzLGL = new G4LogicalVolume(aVolHorzLG, myAlum, aNStrHorz);
     G4ThreeVector posTmpIOH(0., 0., -0.5*lengthStripZoneEff + 0.5*depthHorzStrip + 0.1*CLHEP::mm);
     for (int kS=0; kS != 2; kS++) {
       switch (kS) {
         case 0:
	   posTmpIOH[0] = xLocHorzStrip; 
	   posXYStr = std::string("Left");
	   break;
         case 1:
	   posTmpIOH[0] = -1.0*xLocHorzStrip; 
	   posXYStr = std::string("Right");
	   break;
       }
       new G4PVPlacement((G4RotationMatrix *) 0, posTmpIOH, aVolHorzLGL, 
                                  aNStrHorz + posXYStr + std::string("_P"),
                                                 volMotherLoc, false, 1, true);
     }     						 
}

void LBNEVolumePlacements::PlaceLBNFStandardHornCStriplines() {
    
    if (!GetUseStandardHornCStriplines()) {
	std::cout<<"Leaving out striplines for standardized Horn C design"<<std::endl;
	return;
    }

    std::cout<<"Placing striplines for the standardized Horn C design"<<std::endl;
    std::string header("LBNFStandardEngHornCStripL");
    std::string containerName("LBNFHorn3StriplineContainer");
    const LBNEVolumePlacementData *plDatMother = this->Find(header, "LBNFSimpleHorn3Container",
							    "LBNEVolumePlacements::PlaceFinalLBNFConceptHornC");
    bool downstream(false);
    std::vector<G4ThreeVector> corners = this->PlaceLBNFStandardHornStriplines(plDatMother, header, containerName,
									       fZStartEngHornCStripL, fRInStartEngHornCStripL,
									       fROutStartEngHornCStripL, downstream);
    size_t nCorners = corners.size();
    fHornCStriplineCorners.clear();
    fHornCStriplineCorners.reserve(nCorners);
    std::vector<G4ThreeVector>::iterator iter;
    for (iter = corners.begin(); iter != corners.end(); ++iter) {
	fHornCStriplineCorners.push_back(*iter);
    }

}

