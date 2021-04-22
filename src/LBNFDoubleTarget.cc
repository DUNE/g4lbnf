// Implement double RAL target with extra supports
#include "LBNEVolumePlacements.hh"

#include "G4Material.hh"
#include "G4LogicalVolume.hh"
#include "G4PVPlacement.hh"
#include "G4RotationMatrix.hh"
#include "G4Sphere.hh"
#include "G4ThreeVector.hh"
#include "G4Tubs.hh"
#include "G4VPhysicalVolume.hh"
#include "G4UnionSolid.hh"
#include "G4SubtractionSolid.hh"
#include "G4Cons.hh"
#include "G4Trd.hh"

#include "LBNERunManager.hh"
#include "LBNEPrimaryGeneratorAction.hh"

#include <iostream>
#include <sstream>

void LBNEVolumePlacements::PlaceDoubleRALTgt(G4PVPlacement*)
{
    std::cout<<"Placing double RAL target"<<std::endl;
    this->PlaceUpstreamBaffle();
    this->PlaceTarget1();
    this->PlaceTarget2();
    this->PlaceDownstreamSupports();
}


void LBNEVolumePlacements::PlaceUpstreamBaffle()
{

    // Cylinder containment tube for bafflet
    G4String targetNSBaffletMoth("TargetNoSplitCoolingTubeFirstMoth");
    Create(targetNSBaffletMoth); 
    G4PVPlacement* HeCont2 = PlaceFinal(targetNSBaffletMoth, fTargetHorn1HallPhysPtr);  

    // Helium inside tube
    G4String targetNSBaffletMothHe("TargetNoSplitCoolingTubeFirstHelium");
    Create(targetNSBaffletMothHe); 
    G4PVPlacement *MothHelium = PlaceFinal(targetNSBaffletMothHe, HeCont2); 

    // Bafflet
    G4String targetNSBafflet("TargetNoSplitSimpleBafflet");
    Create(targetNSBafflet); 
    PlaceFinal(targetNSBafflet, MothHelium);  

    G4String targetNSBaffletFlangeOut("TargetNoSplitSimpleBaffletFlange");
    Create(targetNSBaffletFlangeOut); 
    PlaceFinal(targetNSBaffletFlangeOut, MothHelium);

    // Construction of the curved cold helium tube that is connected to the bafflet containment tube     
    G4String targetNSBaffletCold("TargetNoSplitBaffletCold");
    Create(targetNSBaffletCold); 
    G4PVPlacement* HeCont1 = PlaceFinal(targetNSBaffletCold, fTargetHorn1HallPhysPtr);  
          
    // Helium filling of the curved cold helium tube that is connected to the bafflet containment tube   
    G4String targetNSBaffletColdHe("TargetNoSplitBaffletColdHe");
    Create(targetNSBaffletColdHe); 
    PlaceFinal(targetNSBaffletColdHe, HeCont1);     

    // Constructing the large conical section upstream of the helium cooling tube that houses the target (incomplete)
    // This requires TargetNoSplitHeContainer which we don't have, so we modify the original function call
    G4String targetBaffletFlange("TargetNoSplitLargeCone");
    CreateDoubleTargetVol(targetBaffletFlange);
    G4PVPlacement* HeCont3 = PlaceFinal(targetBaffletFlange, fTargetHorn1HallPhysPtr); 
     
    // He filling of the large conical section upstream of the helium cooling tube
    G4String targetBaffletFlangeHe("TargetNoSplitLargeConeHe");
    Create(targetBaffletFlangeHe); 
    G4PVPlacement* vmt3 = PlaceFinal(targetBaffletFlangeHe, HeCont3);
     
    // Construction of the ring that separates the target from the incoming helium flow        
    G4String targetRingTube("TargetNoSplitRingTube");
    Create(targetRingTube); 
    PlaceFinal(targetRingTube, vmt3); 
        
    // Construction of the conical + cylindrical section between the target and bafflet    
    G4String targetNSCTube("TargetNoSplitCoolingTubeLast");
    Create(targetNSCTube); 
    PlaceFinal(targetNSCTube, vmt3);

}

void LBNEVolumePlacements::PlaceTarget1()
{

    // First outer containment region: tube and spherical end section
    G4String tgtOutCont1Str("TargetOutContainer1");
    this->CreateDoubleTargetVol(tgtOutCont1Str);
    G4PVPlacement* targetOutContainer1 = PlaceFinal(tgtOutCont1Str, fTargetHorn1HallPhysPtr);

    // Helium gas filling the containment region
    G4String tgtHeCont1Str("TargetHeContainer1");
    this->CreateDoubleTargetVol(tgtHeCont1Str);
    G4PVPlacement* targetHeContainer1 = PlaceFinal(tgtHeCont1Str, targetOutContainer1);

    // Thin inner flow tube containment: cylindrical Ti shell
    G4String tgtInCont1Str("TargetInContainer1");
    this->CreateDoubleTargetVol(tgtInCont1Str);
    PlaceFinal(tgtInCont1Str, targetHeContainer1);
   
    // Graphite target core
    G4String tgtCore1Str("TargetCore1");
    this->CreateDoubleTargetVol(tgtCore1Str);
    PlaceFinal(tgtCore1Str, targetHeContainer1);

}

void LBNEVolumePlacements::PlaceTarget2()
{

    // Second outer containment region: tube and spherical start section
    G4String tgtOutCont2Str("TargetOutContainer2");
    this->CreateDoubleTargetVol(tgtOutCont2Str);
    G4PVPlacement* targetOutContainer2 = PlaceFinal(tgtOutCont2Str, fTargetHorn1HallPhysPtr);
    
    // Helium gas filling the containment region
    G4String tgtHeCont2Str("TargetHeContainer2");
    this->CreateDoubleTargetVol(tgtHeCont2Str);
    G4PVPlacement* targetHeContainer2 = PlaceFinal(tgtHeCont2Str, targetOutContainer2);
    
    // Thin inner flow tube containment: cylindrical Ti shell
    G4String tgtInCont2Str("TargetInContainer2");
    this->CreateDoubleTargetVol(tgtInCont2Str);
    PlaceFinal(tgtInCont2Str, targetHeContainer2);
 
    // Graphite target core
    if (fTarget2Length > 0.0) {
	G4String tgtCore2Str("TargetCore2");
	this->CreateDoubleTargetVol(tgtCore2Str);
	PlaceFinal(tgtCore2Str, targetHeContainer2);
    }

}

void LBNEVolumePlacements::PlaceDownstreamSupports()
{

    // The thin Ti inclined metal sheets and connection
    G4String DSSupportCone("TargetDSSupportCone");
    this->CreateDoubleTargetVol(DSSupportCone);
    G4PVPlacement* DSCone = PlaceFinal(DSSupportCone, fTargetHorn1HallPhysPtr);

    // The He gas filling the metal sheet region, including below the pyramid (r = 0 to 1 cm)
    G4String DSSupportHeCone("TargetDSSupportHeCone");
    this->CreateDoubleTargetVol(DSSupportHeCone);
    G4PVPlacement* DSHeCone = PlaceFinal(DSSupportHeCone, DSCone);

    // Inner thin tube below metal sheet pyramid
    G4String DSSupportInTube("TargetDSSupportInTube");
    this->CreateDoubleTargetVol(DSSupportInTube);
    G4PVPlacement* DSInTube = PlaceFinal(DSSupportInTube, fTargetHorn1HallPhysPtr);

    // He gas inside beam pipe below metal sheet pyramid
    G4String DSSupportHeTube("TargetDSSupportHeTube");
    this->CreateDoubleTargetVol(DSSupportHeTube);
    PlaceFinal(DSSupportHeTube, DSInTube);

    // The 6 supporting "spokes" inside the gas pyramid bounded by the metal sheets
    G4String DSSupportSpokes("TargetDSSupportSpokes");
    this->CreateDoubleTargetVol(DSSupportSpokes);
    PlaceFinal(DSSupportSpokes, DSHeCone);

    // The downstream outer window
    G4String DSOutWindow("TargetDSOutWindow");
    this->CreateDoubleTargetVol(DSOutWindow);
    G4PVPlacement* outWindow = PlaceFinal(DSOutWindow, fTargetHorn1HallPhysPtr);

    // The downstream window He gas region
    G4String DSHeWindow("TargetDSHeWindow");
    this->CreateDoubleTargetVol(DSHeWindow);
    G4PVPlacement* heWindow = PlaceFinal(DSHeWindow, outWindow);    

    // The downstream inner window
    G4String DSInWindow("TargetDSInWindow");
    this->CreateDoubleTargetVol(DSInWindow);
    PlaceFinal(DSInWindow, heWindow);

    // He inlet: Ti surface
    G4String DSInlet("TargetDSInlet");
    this->CreateDoubleTargetVol(DSInlet);
    G4PVPlacement* inlet = PlaceFinal(DSInlet, fTargetHorn1HallPhysPtr);

    // He inlet gas
    G4String DSHeInlet("TargetDSHeInlet");
    this->CreateDoubleTargetVol(DSHeInlet);
    PlaceFinal(DSHeInlet, inlet);

    // He outlet: Ti surface
    G4String DSOutlet("TargetDSOutlet");
    this->CreateDoubleTargetVol(DSOutlet);
    G4PVPlacement* outlet = PlaceFinal(DSOutlet, fTargetHorn1HallPhysPtr);

    // He outlet gas
    G4String DSHeOutlet("TargetDSHeOutlet");
    this->CreateDoubleTargetVol(DSHeOutlet);
    PlaceFinal(DSHeOutlet, outlet);

}

LBNEVolumePlacementData* LBNEVolumePlacements::CreateDoubleTargetVol(const G4String &volName) 
{

    // Based on LBNEVolumePlacements::Create() but put here in order to reduce
    // the huge size of that function...

    // Check to see if the volume has already been created
    std::map<G4String, LBNEVolumePlacementData>::const_iterator itDupl = fSubVolumes.find(volName);
    if (itDupl != fSubVolumes.end()) {
	std::ostringstream mStrStr;
	mStrStr << " Volume named " << volName << " Already defined. Fatal ";
	G4String mStr(mStrStr.str());
	G4Exception("LBNEVolumePlacements::CreateDoubleTargetVol", " ", FatalErrorInArgument, mStr.c_str()); 
    }

    LBNEVolumePlacementData info;
    info.initialize();

    G4String targetLabel("Target");

    if (!volName.contains("Target")) {return 0;}

    if (volName == "TargetNoSplitLargeCone") {

	const LBNEVolumePlacementData *plInfoM1 = 
	    Find(volName, G4String("Horn1PolyM1"), G4String("Create"));

	info.fParams.resize(5); 
	    
	//Defining the parameters of the large conical section upstream of the helium cooling tube	       
	info.fParams[0] = 0.0;
	info.fParams[1] = fTargetHeContTubeLargeConeOuterRad;
	info.fParams[2] = 0.0;
	info.fParams[3] = fTargetCTubeOuterRadius; // TargetNoSplitHeContainer par 1
	info.fParams[4] = fTargetHeContTubeLargeConeLength;
	    
	G4Cons* LargeCone = new G4Cons("LargeCone", info.fParams[0], info.fParams[1], 
				       info.fParams[2], info.fParams[3], info.fParams[4]/2., 
				       0.*CLHEP::degree, 360.0*CLHEP::degree);

	G4Tubs* bafflet = new G4Tubs(volName, 0., fTargetHeContTubeSmallConeInnerRad + 
				     fThicknessBafflet, fTargetHeContTubeBaffletLength/2., 0., 360.*CLHEP::degree);

	G4ThreeVector zTrans(0., 0., fTargetHeContTubeLargeConeLength/2. - fTargetHeContTubeBaffletLength/2.
			     - fTargetHeContTubeSmallCylLength - fTargetHeContTubeSmallConeLength - fRALTargetRing);

	G4SubtractionSolid* subtraction = new G4SubtractionSolid("LargeCone-Tube", LargeCone, bafflet, 0, zTrans);
    
	//Defining the position of the large conical section upstream of the helium cooling tube
	info.fPosition[2] = plInfoM1->fPosition[2] - plInfoM1->fParams[2]/2. + fTargetHeContTubeSmallConeLength +
	    fTargetHeContTubeSmallCylLength + fRALTargetRing - fTargetHeContTubeLargeConeLength/2.;  

	info.fCurrent = new G4LogicalVolume(subtraction, G4Material::GetMaterial(std::string("TitaniumG5")), 
					    volName);

    } else if (volName == "TargetOutContainer1") {

	// Container for 1st target: tube and spherical end section
	double tubeR = 38.0*CLHEP::mm; // outer cylinder radius = fTargetOutHeContTubeOuterRadius;
	double tubeL = 1027.0*CLHEP::mm;
	double halfTubeL = 0.5*tubeL;

	G4Tubs* tube = new G4Tubs("Tube1", 0.0, tubeR, halfTubeL, 0.0, 360.0*CLHEP::degree);
			 
	// Flow tube length; its end is the centre of the half sphere bulb/window
	double flowL = 1013.5*CLHEP::mm;
	double diffL = tubeL - flowL;

	// Half sphere, radius = 4 cm, center z_c = 1013.5 mm, subtended angle = acos(diffL/r);
	double sphR = 40.0*CLHEP::mm;
	double angle = acos(diffL/sphR)*180.0/M_PI;
	G4Sphere* hSphere = new G4Sphere("hSphere1", 0.0, sphR, 0.0*CLHEP::degree, 
					 360.0*CLHEP::degree, 0.0*CLHEP::degree, angle*CLHEP::degree);

	// Combine shapes: 4th zero argument = no rotation matrix	
	G4UnionSolid* theContainer = new G4UnionSolid(volName, tube, hSphere, 0, G4ThreeVector(0.0, 0.0, halfTubeL - diffL));

	G4Material *contMat = G4Material::GetMaterial(std::string("TitaniumG5"));

	info.fParams.resize(5);
	info.fParams[0] = 0.0; // inner radius
	info.fParams[1] = tubeR;
	info.fParams[2] = tubeL;
	info.fParams[3] = sphR;
	info.fParams[4] = angle;

	std::cout<<"OutContainer: tubeR = "<<tubeR<<", tubeL = "<<tubeL<<", sphR = "<<sphR<<", angle = "<<angle<<std::endl;

	// First horn: mother volume
	const LBNEVolumePlacementData *mother = Find(volName.data(), "Horn1PolyM1", "");

	// Position of horn1 wrt its mother volume TargetHallAndHorn1
	double z0 = mother->fPosition[2];
	double hornHalfL = 0.5*mother->fParams[2];

	// Not sure why we need another 0.5 factor for the horn half length, but this offset
	// positions the container using the fTargetHorn1HallPhysPtr as the mother volume,
	// with an additional correction
	info.fPosition[2] = z0 - 0.5*hornHalfL - 1.4*CLHEP::mm;

	//std::cout<<"1st container: z0 = "<<z0<<", hornHalfL = "<<hornHalfL<<", l1 = "
	//	 <<fTargetHeContTubeSmallConeLength<<", l2 = "<<fTargetHeContTubeSmallCylLength<<std::endl;

	std::cout<<"TargetOutContainer1 rel z pos = "<<info.fPosition[2]<<std::endl;

	info.fCurrent = new G4LogicalVolume(theContainer, contMat, volName);

    } else if (volName == "TargetHeContainer1") {

	// Helium volume inside the 1st target container

	// Get the mother volume: the outer Ti container
	const LBNEVolumePlacementData* mother = Find(volName, G4String("TargetOutContainer1"), "");

	double tubeR = mother->fParams[1] - 1.0*CLHEP::mm; // slightly reduced radius
	double tubeL  = mother->fParams[2]; // Same tube section length
	double halfTubeL = 0.5*tubeL;
	
	// Cylinder 
	G4Tubs* tube = new G4Tubs("Tube1", 0.0, tubeR, halfTubeL, 0.0, 360.0*CLHEP::degree);

	// Flow tube length; its end is the centre of the half sphere bulb/window
	double flowL = 1013.5*CLHEP::mm;
	double diffL = tubeL - flowL;

	// Half sphere
	double sphR = mother->fParams[3] - 1.0*CLHEP::mm;
	double angle = acos(diffL/sphR)*180.0/M_PI;

	G4Sphere* hSphere = new G4Sphere("hSphere1", 0.0, sphR, 0.0*CLHEP::degree, 
					 360.0*CLHEP::degree, 0.0*CLHEP::degree, angle*CLHEP::degree);

	// Combine shapes: 4th zero argument = rotation matrix	
	G4UnionSolid* theContainer = new G4UnionSolid(volName, tube, hSphere, 0, G4ThreeVector(0.0, 0.0, halfTubeL - diffL));

	G4Material *contMat = G4Material::GetMaterial(std::string("Helium"));

	info.fParams.resize(5);
	info.fParams[0] = 0.0; // inner radius
	info.fParams[1] = tubeR;
	info.fParams[2] = tubeL;
	info.fParams[3] = sphR;
	info.fParams[4] = angle;

	std::cout<<"HeContainer: tubeR = "<<tubeR<<", tubeL = "<<tubeL<<", sphR = "<<sphR<<", angle = "<<angle<<std::endl;

	info.fPosition[2] = 0.0; // same coordinates as mother volume (1st tube)

	info.fCurrent = new G4LogicalVolume(theContainer, contMat, volName);  
   
    } else if (volName == "TargetInContainer1") {

	// The thin Ti cylinder tube inside the He gas region

	// Get the mother volume: the He container region
	const LBNEVolumePlacementData* mother = Find(volName, G4String("TargetHeContainer1"), "");
		     
	double r1 = 15.0*CLHEP::mm;
	double r2 = 15.5*CLHEP::mm;

	// Length = flow tube length
	double L  = 1013.5*CLHEP::mm;
	double halfL = 0.5*L;

	double tubeL = mother->fParams[2];
	double dz = 0.5*(L - tubeL);
	std::cout<<"TargetInContainer1: L = "<<L<<", dz = "<<dz<<std::endl;

	G4Tubs* InnerHeliumTube = new G4Tubs(volName, r1, r2, halfL, 0.0*CLHEP::mm, 360.0*CLHEP::degree);
	     
	// Origin of the TargetHeContainer1 volume is the same as its first tube section, not the centre of
	// the combined volume!
	info.fPosition[2] = dz;
	      
	G4Material *myMatTube = G4Material::GetMaterial(std::string("TitaniumG5"));
	info.fParams.resize(3);
	info.fParams[0] = r1;
	info.fParams[1] = r2;
	info.fParams[2] = L;

	info.fCurrent = new G4LogicalVolume(InnerHeliumTube, myMatTube, volName);

    } else if (volName == "TargetCore1") {

	// The graphite core target 1, mother volume is the outer He gas region inside the container
	const LBNEVolumePlacementData* mother = Find(volName, G4String("TargetHeContainer1"), "");

	double radius = fRALTargetRadius;
	double tubeL = mother->fParams[2];

	double L = 990.0*CLHEP::mm;
	double halfL = 0.5*L;

	std::cout<<"First target core length = "<<L<<", radius = "<<radius<<std::endl;

	double dz = 0.5*(L - tubeL);

	G4Tubs* aTube = new G4Tubs(volName, 0.0, radius, halfL, 0.0, 360.0*CLHEP::deg);

	info.fParams.resize(3);
	info.fParams[0] = 0.0;
	info.fParams[1] = radius;
	info.fParams[2] = L;

	info.fPosition[2] = dz;

	G4Material* mat = G4Material::GetMaterial("Target");
	std::cout<<"First target material: "<<mat->GetName()<<": rho = "<<mat->GetDensity()*CLHEP::cm3/CLHEP::g
		 <<", lambda = "<<mat->GetNuclearInterLength()/CLHEP::cm<<std::endl;

        info.fCurrent = new G4LogicalVolume(aTube, mat, volName);

    } else if (volName == "TargetOutContainer2") {

	// Container for 2nd target: tube and spherical end section
	double tubeR = 28.8*CLHEP::mm;
	double tubeL = 1046.0*CLHEP::mm; // 222.5 - 117.9
	double halfTubeL = 0.5*tubeL;

	G4Tubs* tube = new G4Tubs("Tube2", 0.0, tubeR, halfTubeL, 0.0, 360.0*CLHEP::degree);
			 
	// Half sphere, normal pointing upstream
	double sphR = 35.0*CLHEP::mm;
	// Sphere centre pos
	double sphZC = 1200.0*CLHEP::mm;
	// z position of start of tube section
	double tubeZ1 = 1179.0*CLHEP::mm;

	double diffL = sphZC - tubeZ1;
	// Subtended angle by the sphere
	double theta = acos(diffL/sphR)*180.0/M_PI;

	// Sphere pointing upstream
	G4Sphere* hSphere = new G4Sphere("hSphere2", 0.0, sphR, 0.0*CLHEP::degree, 
					 360.0*CLHEP::degree, (180.0-theta)*CLHEP::degree, 180*CLHEP::degree);

	// Combine shapes: 4th zero argument = rotation matrix	
	G4UnionSolid* section1 = new G4UnionSolid("section1", tube, hSphere, 0, 
						  G4ThreeVector(0.0, 0.0, -halfTubeL+diffL));

	// Conic end section: approx 30 degree angle around z axis => tanTheta = 1/sqrt(3)
	double coneL = 26.0*CLHEP::mm; // 225.3 - 222.5 = 2.8 cm; subtract another 2mm from (long) cylinder part
	double angle = 30.0*M_PI/180.0;
	double tanA = tan(angle);
	double dr = coneL*tanA + tubeR;

	double halfConeL = coneL*0.5;
	G4Cons* cone = new G4Cons("cone1", 0.0, tubeR, 0.0, dr, halfConeL, 0.0, 360.0*CLHEP::degree);

        // Combine all shapes so far
        G4UnionSolid* section2 = new G4UnionSolid("section2", section1, cone, 0,
						  G4ThreeVector(0.0, 0.0, halfTubeL + halfConeL));

	// Subtract metal sheet volume intersection. Use a conic section here, where inner
	// radius is the end radius of the inner flow tube and the outer radius is 
	// the intersection point with the inclined metal sheet
	double incline = 5.0*M_PI/180.0;
	double tanI = tan(incline);
	double a1 = 10.0*CLHEP::mm;
	double dL = tanI*(dr - a1);
	double halfdL = 0.5*dL;

	std::cout<<"Wedge dL = "<<dL<<", dr = "<<dr<<std::endl;


	//double dL = coneL*tanA*tan(incline); //5.0*CLHEP::mm; // 7.5
	G4Cons* wedge = new G4Cons("wedge", 0.0, a1, 0.0, dr, halfdL, 0.0, 360.0*CLHEP::degree);

	G4SubtractionSolid* theContainer = new G4SubtractionSolid("theContainer", section2, wedge, 0,
								  G4ThreeVector(0.0, 0.0, halfTubeL + coneL - halfdL));

	G4Material *contMat = G4Material::GetMaterial(std::string("TitaniumG5"));

	info.fParams.resize(8);
	info.fParams[0] = 0.0; // inner radius
	info.fParams[1] = tubeR; // outer radius
	info.fParams[2] = tubeL; // tube length
	info.fParams[3] = dr; // cone end radius
	info.fParams[4] = coneL; // cone axial length
	info.fParams[5] = a1;
	info.fParams[6] = dL;
	info.fParams[7] = sphR;

	std::cout<<"OutContainer: r = "<<tubeR<<", tubeL = "<<tubeL<<", dr = "<<dr<<", dz = "<<coneL<<std::endl;

	// First horn: mother volume
	const LBNEVolumePlacementData *mother = Find(volName.data(), "Horn1PolyM1", "");

	// Position of horn1 wrt its mother volume TargetHallAndHorn1
	double z0 = mother->fPosition[2];
	// Half length?
	double hornHalfL = 0.5*mother->fParams[2];
	std::cout<<"TargetOutContainer2: z0 = "<<z0<<", hornHalfL = "<<hornHalfL<<std::endl;

	// Set this by hand for now
	info.fPosition[2] = 1380.0*CLHEP::mm;

	info.fCurrent = new G4LogicalVolume(theContainer, contMat, volName);

    } else if (volName == "TargetHeContainer2") {

	// Helium volume inside the 2nd target container

	// Get the mother volume: the outer Ti container
	const LBNEVolumePlacementData* mother = Find(volName, G4String("TargetOutContainer2"), "");

	double tubeR = mother->fParams[1] - 0.8*CLHEP::mm; // 0.8 mm thickness
	double tubeL  = mother->fParams[2]; // Same tube section length
	double halfTubeL = 0.5*tubeL;
	
	// Cylinder 
	G4Tubs* tube = new G4Tubs("Tube2", 0.0, tubeR, halfTubeL, 0.0, 360.0*CLHEP::degree);

	// Half sphere, normal pointing upstream
	double sphR = mother->fParams[7] - 0.8*CLHEP::mm;
	// Sphere centre pos
	double sphZC = 1200.0*CLHEP::mm;
	// z position of start of tube section
	double tubeZ1 = 1179.0*CLHEP::mm;

	double diffL = sphZC - tubeZ1;
	// Subtended angle by the sphere
	double theta = acos(diffL/sphR)*180.0/M_PI;

	G4Sphere* hSphere = new G4Sphere("hSphere2", 0.0, sphR, 0.0*CLHEP::degree,
					 360.0*CLHEP::degree, (180.0-theta)*CLHEP::degree, 180.0*CLHEP::degree);

	// Combine shapes: 4th zero argument = rotation matrix	
	G4UnionSolid* section1 = new G4UnionSolid("section1", tube, hSphere, 0, 
						  G4ThreeVector(0.0, 0.0, -halfTubeL+diffL));

	// Conic end section: 30 degree angle around z axis => tanTheta = 1/sqrt(3)
	double coneL = mother->fParams[4];
	double dr = mother->fParams[3] - 0.8*CLHEP::mm;
	double halfConeL = 0.5*coneL;

	G4Cons* cone = new G4Cons("cone1", 0.0, tubeR, 0.0, dr, halfConeL, 0.0, 360.0*CLHEP::degree);

	// Combine these two shapes first
	G4UnionSolid* section2 = new G4UnionSolid("section2", section1, cone, 0, 
						  G4ThreeVector(0.0, 0.0, halfTubeL + halfConeL));

	// Subtract metal sheet volume intersection. Use a conic section here, where inner
	// radius is the end radius of the inner flow tube and the outer radius is 
	// the intersection point with the inclined metal sheet
	double a1 = mother->fParams[5];
	double b2 = dr;
	double dL = mother->fParams[6];
	double halfdL = 0.5*dL;
	G4Cons* wedge = new G4Cons("wedge", 0.0, a1, 0.0, b2, halfdL, 0.0, 360.0*CLHEP::degree);

	G4SubtractionSolid* theContainer = new G4SubtractionSolid("theContainer", section2, wedge, 0,
								  G4ThreeVector(0.0, 0.0, halfTubeL + coneL - halfdL));

	G4Material *contMat = G4Material::GetMaterial(std::string("Helium"));

	info.fParams.resize(8);
	info.fParams[0] = 0.0; // inner radius
	info.fParams[1] = tubeR; // outer radius
	info.fParams[2] = tubeL; // tube length
	info.fParams[3] = dr; // cone end radius
	info.fParams[4] = coneL; // cone axial length
	info.fParams[5] = a1;
	info.fParams[6] = dL;
	info.fParams[7] = sphR;

	std::cout<<"HeContainer2: r = "<<tubeR<<", tubeL = "<<tubeL<<std::endl;

	info.fPosition[2] = 0.0; // same coordinates as mother volume (1st tube)

	info.fCurrent = new G4LogicalVolume(theContainer, contMat, volName);  
   
    } else if (volName == "TargetInContainer2") {

	// The thin Ti cylinder flow tube inside the He gas region for the 2nd target

	// Get the mother volume: the He container region
	//const LBNEVolumePlacementData* mother = Find(volName, G4String("TargetHeContainer2"), "");
		     
	// Main flow tube
	double r1 = 17.0*CLHEP::mm; // fTargetCTubeInnerRadius
	double r2 = r1 + 0.5*CLHEP::mm; // fTargetCTubeOuterRadius

	double tubeL = 1052.0*CLHEP::mm; // 224.0 - 118.8 cm
	double halfL = 0.5*tubeL;

	G4Tubs* innerTube = new G4Tubs("innerTube", r1, r2, halfL, 0.0*CLHEP::mm, 360.0*CLHEP::degree);

	// End section that reduces tube radius
	double a1 = 9.5*CLHEP::mm;
	double a2 = a1 + 0.5*CLHEP::mm;
	double dz = 10.0*CLHEP::mm;
	double halfDz = 0.5*dz;

	G4Cons* endCone = new G4Cons("endCone", r1, r2, a1, a2, halfDz, 0.0, 360.0*CLHEP::degree);

	// Combine tube with cone
	G4UnionSolid* flowTube = new G4UnionSolid("flowTube", innerTube, endCone, 0,
						  G4ThreeVector(0.0, 0.0, halfL + halfDz));

	// Origin of the TargetHeContainer2 volume is the same as the first cylinder tube section, 
	// not the centre of the combined volume
	info.fPosition[2] = 10.0*CLHEP::mm;
	      
	G4Material *myMatTube = G4Material::GetMaterial(std::string("TitaniumG5"));
	info.fParams.resize(6);
	info.fParams[0] = r1;
	info.fParams[1] = r2;
	info.fParams[2] = tubeL;
	info.fParams[3] = a1;
	info.fParams[4] = a2;
	info.fParams[5] = dz;

	info.fCurrent = new G4LogicalVolume(flowTube, myMatTube, volName);

    } else if (volName == "TargetCore2") {

	// The graphite core target 2, mother volume is the outer He gas region inside the container
	//const LBNEVolumePlacementData* mother = Find(volName, G4String("TargetHeContainer2"), "");

	double radius = fRALTargetRadius;
	double L = fTarget2Length; // 980.0*CLHEP::mm;
	double halfL = 0.5*L;
	
	std::cout<<"Second target core length = "<<L<<", radius = "<<radius<<std::endl;

	G4Tubs* aTube = new G4Tubs(volName, 0.0, radius, halfL, 0.0, 360.0*CLHEP::deg);

	info.fParams.resize(3);
	info.fParams[0] = 0.0;
	info.fParams[1] = radius;
	info.fParams[2] = L;

	// Try to position end at z = 2.2 m
	//info.fPosition[2] = 17.0*CLHEP::mm;

	// Position relative to TargetHeContainer2
	info.fPosition[2] = (halfL - 490.0*CLHEP::mm) + 11.0*CLHEP::mm;

	// Choose target material depending on /LBNE/det/Target2Material value
	G4Material* mat = G4Material::GetMaterial("Target2");
	std::cout<<"Second material: "<<mat->GetName()<<": rho = "<<mat->GetDensity()*CLHEP::cm3/CLHEP::g
		 <<", lambda = "<<mat->GetNuclearInterLength()/CLHEP::cm<<std::endl;

        info.fCurrent = new G4LogicalVolume(aTube, mat, volName); 

    } else if (volName == "TargetDSSupportCone") {

	// The first downstream Ti sheet support cone. Need dimensions from TargetOutContainer2
	const LBNEVolumePlacementData* cont2 = Find(volName, G4String("TargetOutContainer2"), "");

	// First outer radius
	double r1 = 10.0*CLHEP::mm;

	// Second outer radius
	double r2 = 235.0*CLHEP::mm;

	// Length of cone along z axis; vertical angle = 5 degrees; tanAngle = dz/r2
	double angle = 5.0*M_PI/180.0;
	double coneL = (r2 - r1)*tan(angle);
	double halfConeL = 0.5*coneL;
	
	// First inclined sheet
	G4Cons* cone1 = new G4Cons("cone1", r1, r1, r1, r2, halfConeL, 0.0, 360.0*CLHEP::degree);

	// Cylindrical connection between the two inclined planes, including lateral size of each plane
	double dL = 13.7*CLHEP::mm; //(2283.33 - 2269.67)*CLHEP::mm;
	double halfdL = 0.5*dL;
	G4Tubs* cyl = new G4Tubs("cyl", r1, r2, halfdL, 0.0, 360.0*CLHEP::degree);

	// Combine these shapes
	G4UnionSolid* section1 = new G4UnionSolid("section1", cone1, cyl, 0,
						  G4ThreeVector(0.0, 0.0, halfConeL + halfdL));

	// Second inclined sheet
	G4Cons* cone2 = new G4Cons("cone2", r1, r2, r1, r1, halfConeL, 0.0, 360*CLHEP::degree);

	// Combine shapes
	G4UnionSolid* allSections = new G4UnionSolid("allSections", section1, cone2, 0,
						     G4ThreeVector(0.0, 0.0, coneL + dL));

	// We are going to place this volume within Horn1PolyM1. First get position for 
	// TargetOutContainer2 w.r.t Horn1PolyM1
	double z0 = cont2->fPosition[2];

	// Get the length of the 2nd outer container
	// Tube and cone section lengths; the tube is the 1st union volume and is the one used
	// for the placement, not the initial spherical bulb part
	double tubeInL = cont2->fParams[2]; // first volume in union combinations
	double coneInL = cont2->fParams[4];
	double wedgeL = cont2->fParams[6];

	double zPlace = z0 + 0.5*tubeInL + coneInL + halfConeL - wedgeL;
	//std::cout<<"zPlace = "<<zPlace<<", z0 = "<<z0<<", tubeInL = "<<tubeInL
	//	 <<", coneInL = "<<coneInL<<", halfConeL = "<<halfConeL<<", wL = "<<wedgeL<<std::endl;
	info.fPosition[2] = zPlace;

	G4Material* mat = G4Material::GetMaterial(std::string("TitaniumG5"));

	info.fParams.resize(6);
	info.fParams[0] = 0.0;
	info.fParams[1] = r1;
	info.fParams[2] = r2;
	info.fParams[3] = coneL;
	info.fParams[4] = dL;
	info.fParams[5] = 2.0*coneL + dL; // total length of section

	info.fCurrent = new G4LogicalVolume(allSections, mat, volName);

    } else if (volName == "TargetDSSupportHeCone") {

	// The first downstream Ti sheet support cone. We need the end radius of the
	// conic section of TargetOutContainer2
	const LBNEVolumePlacementData* motherCone = Find(volName, G4String("TargetDSSupportCone"), "");

	// Sheet thickness, inclined at an angle 5 degrees to the vertical
	double dr = 2.0*CLHEP::mm;

	// First outer radius
	double r1 = motherCone->fParams[1];

	// Second outer radius
	double rOut = motherCone->fParams[2];
	double r2 = rOut - dr;

	// Cone length
	double L0 = motherCone->fParams[3];
	double coneL = L0*(r2 - r1)/(rOut - r1);

	//double angle = atan2(coneL, r2-r1)*180.0/M_PI;
	//G4cout<<"CONE R1 = "<<r1/CLHEP::cm<<", R2 = "<<r2/CLHEP::cm<<", L0 = "<<L0/CLHEP::cm
	//      <<", cL = "<<coneL/CLHEP::cm<<", dz = "<<(L0 - coneL)/CLHEP::cm<<", angle = "
	//      <<angle<<", dr = "<<dr/CLHEP::cm<<G4endl;

	double halfConeL = 0.5*coneL;

	// First cone for He gas region
	G4Cons* cone1 = new G4Cons("cone1", r1, r1, r1, r2, halfConeL, 0.0, 360.0*CLHEP::degree);

	// Cylindrical connection between the two inclined planes
	double L1 = motherCone->fParams[4];
	double dL = L1 - 2.0*dr;
	double halfdL = 0.5*dL;
	G4Tubs* cyl = new G4Tubs("cyl", r1, r2, halfdL, 0.0, 360.0*CLHEP::degree);

	// Combine these shapes
	G4UnionSolid* section1 = new G4UnionSolid("section1", cone1, cyl, 0,
						  G4ThreeVector(0.0, 0.0, halfConeL + halfdL));

	// Second inclined sheet inner region
	G4Cons* cone2 = new G4Cons("cone2", r1, r2, r1, r1, halfConeL, 0.0, 360*CLHEP::degree);

	// Combine shapes so far
	G4UnionSolid* allSections = new G4UnionSolid("allSections", section1, cone2, 0,
						     G4ThreeVector(0.0, 0.0, coneL + dL));

	info.fPosition[2] = dr;

	G4Material* mat = G4Material::GetMaterial(std::string("Helium"));

	info.fParams.resize(7);
	info.fParams[0] = 0.0;
	info.fParams[1] = r1;
	info.fParams[2] = r2;
	info.fParams[3] = coneL;
	info.fParams[4] = dL;
	info.fParams[5] = 2.0*coneL + dL;
	info.fParams[6] = 2.0*L0 + L1;

	info.fCurrent = new G4LogicalVolume(allSections, mat, volName);

    } else if (volName == "TargetDSSupportInTube") {

	const LBNEVolumePlacementData* coneVol = Find(volName, G4String("TargetDSSupportCone"), "");

	double r1 = coneVol->fParams[1];
	double L  = coneVol->fParams[5];
	double halfL = 0.5*L;

	G4Tubs* cyl = new G4Tubs("cyl", 0.0, r1, halfL, 0.0, 360.0*CLHEP::degree);

	info.fParams.resize(3);
	info.fParams[0] = 0.0;
	info.fParams[1] = r1;
	info.fParams[2] = L;

	G4Material* mat = G4Material::GetMaterial(std::string("TitaniumG5"));

	// Centre w.r.t 1st sub-volume centre of mother volume
	double coneL = coneVol->fParams[3];

	double z0 = coneVol->fPosition[2];
	info.fPosition[2] = z0 + 0.5*(L - coneL);

	std::cout<<"InTube: z0 = "<<z0<<", coneL = "<<coneL<<", L = "<<L<<std::endl;

	info.fCurrent = new G4LogicalVolume(cyl, mat, volName);

    } else if (volName == "TargetDSSupportHeTube") {

	const LBNEVolumePlacementData* mother = Find(volName, G4String("TargetDSSupportInTube"), "");

	double r1 = mother->fParams[1] - 0.5*CLHEP::mm;
	double L  = mother->fParams[2];
	double halfL = 0.5*L;

	G4Tubs* cyl = new G4Tubs("cyl", 0.0, r1, halfL, 0.0, 360.0*CLHEP::degree);

	info.fParams.resize(3);
	info.fParams[0] = 0.0;
	info.fParams[1] = r1;
	info.fParams[2] = L;

	G4Material* mat = G4Material::GetMaterial(std::string("Helium"));

	info.fPosition[2] = 0.0;

	info.fCurrent = new G4LogicalVolume(cyl, mat, volName);

    } else if (volName == "TargetDSSupportSpokes") {

	// 6 support spokes inside the pyramid He gas region bounded by the inclined sheets
	const LBNEVolumePlacementData* mother = Find(volName, G4String("TargetDSSupportHeCone"), "");

	// Trapezoid shape for each 2mm-thick spoke. First one is along the global x axis,
	// then the others are 60 degrees apart in the global xy plane.
	int nSpokes(6);

	// Half-lengths along the shape's x, y and z axes, where xy is its cross section plane.
	// The first spoke's z axis is along the global x one
	double d1 = mother->fParams[5];
	double d2 = mother->fParams[4];
	double thickness = 2.0*CLHEP::mm;

	// Offset to avoid overlaps
	double offset = 0.25*CLHEP::mm;
	double dx1 = 0.5*d1 - offset;
	double dx2 = 0.5*d2 - offset;
	double dy = 0.5*thickness;

	double r1 = mother->fParams[1];
	double r2 = mother->fParams[2];
	double height = 0.99*(r2 - r1);
	double halfH = 0.5*height;

	// The mid point "height" of each spoke
	double midH = 0.5*(r1 + r2) + 2.0*offset;
	//double shiftL = 2.0*midH;
	double phi = 2.0*M_PI/(1.0*nSpokes); // angle subtended by each spoke

	// Add each spoke individually, building on the last one created. Can't use
	// a loop otherwise there are memory access issues...

	// Define the shape of each spoke
	G4Trd* aSpoke = new G4Trd("aSpoke", dx1, dx2, dy, dy, halfH);

	// Combine the 1st two
	double phase2 = phi;
	double zS1 = midH;

	double yS2 = midH*sin(phase2);
	double zS2 = midH*cos(phase2);
	G4ThreeVector disp2(0.0, yS2, zS2 - zS1);
	G4RotationMatrix* rot2 = new G4RotationMatrix();
	rot2->rotateX(phase2);
	G4UnionSolid* spokesA = new G4UnionSolid("SpokesA", aSpoke, aSpoke, rot2, disp2);

	// Add 3rd
	double phase3 = 2.0*phi;
	double yS3 = midH*sin(phase3);
	double zS3 = midH*cos(phase3);
	G4ThreeVector disp3(0.0, yS3, zS3 - zS1);
	G4RotationMatrix* rot3 = new G4RotationMatrix();
	rot3->rotateX(phase3);
	G4UnionSolid* spokesB = new G4UnionSolid("SpokesB", spokesA, aSpoke, rot3, disp3);

	// Add 4th
	double phase4 = 3.0*phi;
	double yS4 = midH*sin(phase4);
	double zS4 = midH*cos(phase4);
	G4ThreeVector disp4(0.0, yS4, zS4 - zS1);
	G4RotationMatrix* rot4 = new G4RotationMatrix();
	rot4->rotateX(phase4);
	G4UnionSolid* spokesC = new G4UnionSolid("SpokesC", spokesB, aSpoke, rot4, disp4);

	// Add 5th
	double phase5 = 4.0*phi;
	double yS5 = midH*sin(phase5);
	double zS5 = midH*cos(phase5);
	G4ThreeVector disp5(0.0, yS5, zS5 - zS1);
	G4RotationMatrix* rot5 = new G4RotationMatrix();
	rot5->rotateX(phase5);
	G4UnionSolid* spokesD = new G4UnionSolid("SpokesD", spokesC, aSpoke, rot5, disp5);

	// Add 6th
	double phase6 = 5.0*phi;
	double yS6 = midH*sin(phase6);
	double zS6 = midH*cos(phase6);
	G4ThreeVector disp6(0.0, yS6, zS6 - zS1);
	G4RotationMatrix* rot6 = new G4RotationMatrix();
	rot6->rotateX(phase6);
	G4UnionSolid* theSpokes = new G4UnionSolid("DSSpokes", spokesD, aSpoke, rot6, disp6);

	G4Material* mat = G4Material::GetMaterial(std::string("TitaniumG5"));

	// Centre is w.r.t the 1st sub-volume centre of mother volume
	double L1 = mother->fParams[3];
	double L2 = mother->fParams[4];
	info.fPosition[2] = 0.5*(L1 + L2);
	// Rotate 1st spoke to be along the global x axis. The other spokes will
	// rotate with it

	info.fRotationIsUnitMatrix = false;
	info.fRotation.rotateY(-M_PI*0.5);

	// Position of the 1st spoke w.r.t its mother volume (the He gas region)
	info.fPosition[0] = midH;
	info.fPosition[1] = 0.0;

	//std::cout<<"YSHIFT = "<<info.fPosition[1]<<std::endl;

	info.fCurrent = new G4LogicalVolume(theSpokes, mat, volName);

    } else if (volName == "TargetDSOutWindow") {

	// Get DS cone region info for placing the window
	const LBNEVolumePlacementData* DSCone = Find(volName, G4String("TargetDSSupportCone"), "");

	// z of cone face r1
	double z1 = 2303.0*CLHEP::mm;
	// cone angle w.r.t vertical
	// double angle = 5.0*M_PI/180.0;
	// cone width along z
	double r2 = DSCone->fParams[2];
	double r1 = DSCone->fParams[1];
	double coneL  = DSCone->fParams[3];
	//double w = coneL; //(r2 - r1)*tan(angle);

	// Sphere portion
	double radius = 65.46*CLHEP::mm;
	double zc = 2256.67*CLHEP::mm; // z center
	double innerR = z1 - zc; // We need to cut off the inner sphere portion outside the cone
	double theta = 50.0; // degrees
	G4Sphere* hSphere = new G4Sphere("hSphere", innerR, radius, 0.0*CLHEP::degree, 
					 360.0*CLHEP::degree, 0.0*CLHEP::degree, theta*CLHEP::degree);
	
	// Subtract cone section
	G4Cons* hCone = new G4Cons("hCone", 0.0, r2, 0.0, r1, 0.5*coneL, 0.0, 360.0*CLHEP::degree);

	// Relative position of cone center w.r.t sphere center zc
	double dz = z1 - zc - 0.5*coneL;

	G4SubtractionSolid* window = new G4SubtractionSolid("window", hSphere, hCone, 0, 
							    G4ThreeVector(0.0, 0.0, dz));

	info.fParams.resize(7);
	info.fParams[0] = innerR;
	info.fParams[1] = radius;
	info.fParams[2] = theta;
	info.fParams[3] = r1;
	info.fParams[4] = r2;
	info.fParams[5] = coneL;
	info.fParams[6] = dz;

	G4Material* mat = G4Material::GetMaterial(std::string("TitaniumG5"));

	// z0 position w.r.t Horn1 placement coords
	double z0 = DSCone->fPosition[2];

	// Relative position of sphere center with 1st cone part of DSCone
	double zRel = DSCone->fParams[5] - 0.5*coneL - (z1 - zc);

	info.fPosition[2] = z0 + zRel;

	info.fCurrent = new G4LogicalVolume(window, mat, volName);

    } else if (volName == "TargetDSHeWindow") {

	// Get the outer DS window info
	const LBNEVolumePlacementData* outWindow = Find(volName, G4String("TargetDSOutWindow"), "");

	// Sphere portion
	double thickness = 0.5*CLHEP::mm;
	double innerR = outWindow->fParams[0];
	double radius = outWindow->fParams[1] - thickness;
	double theta = outWindow->fParams[2];

	G4Sphere* hSphere = new G4Sphere("hSphere", innerR, radius, 0.0*CLHEP::degree, 
					 360.0*CLHEP::degree, 0.0*CLHEP::degree, theta*CLHEP::degree);

	// Subtract cone section
	double r1 = outWindow->fParams[3];
	double r2 = outWindow->fParams[4];
	double coneL = outWindow->fParams[5];
	G4Cons* hCone = new G4Cons("hCone", 0.0, r2, 0.0, r1, 0.5*coneL, 0.0, 360.0*CLHEP::degree);

	double dz = outWindow->fParams[6];
	G4SubtractionSolid* window = new G4SubtractionSolid("window", hSphere, hCone, 0, 
							    G4ThreeVector(0.0, 0.0, dz));
	info.fParams.resize(7);
	info.fParams[0] = innerR;
	info.fParams[1] = radius;
	info.fParams[2] = theta;
	info.fParams[3] = r1;
	info.fParams[4] = r2;
	info.fParams[5] = coneL;
	info.fParams[6] = dz;

	G4Material* mat = G4Material::GetMaterial(std::string("Helium"));

	info.fPosition[2] = 0.0;

	info.fCurrent = new G4LogicalVolume(window, mat, volName);

    } else if (volName == "TargetDSInWindow") {

	// Get the DS window He gas region
	const LBNEVolumePlacementData* heWindow = Find(volName, G4String("TargetDSHeWindow"), "");

	// Spherical end bulb size
	double zc = 2299.26*CLHEP::mm; // sphere z center
	double z1 = 2309.00*CLHEP::mm; // cylinder and sphere intersection z
	// double z2 = 2313.25*CLHEP::mm; // sphere z edge
	double inR  = 13.5*CLHEP::mm;
	double outR = 14.0*CLHEP::mm;
	double dzc1 = z1 - zc;

	// Cylinder part
	double r1 = 9.5*CLHEP::mm;
	double r2 = r1 + 0.5*CLHEP::mm;
	double zCyl = 2303.0*CLHEP::mm; // z start of cylinder
	double L = (z1 - zCyl)*CLHEP::mm;
	double halfL = 0.5*L;
	G4Tubs* cyl = new G4Tubs("cyl", r1, r2, halfL, 0.0, 360.0*CLHEP::degree);

	// Spherical end
	double theta = atan2(r2, dzc1)*180.0/M_PI; // degrees
	G4Sphere* sph = new G4Sphere("sph", inR, outR, 0.0*CLHEP::degree, 360.0*CLHEP::degree,
				     0.0*CLHEP::degree, theta*CLHEP::degree);

	// Union of the two parts
	// Distance between cylinder and sphere centers
	double zdist = halfL - dzc1;
	G4UnionSolid* window = new G4UnionSolid(volName, cyl, sph, 0,
						G4ThreeVector(0.0, 0.0, zdist));

	// Relative position of center of cylinder section with center of (1st) sphere in He window region
	double dz = heWindow->fParams[6];
	double coneL = heWindow->fParams[5];
	info.fPosition[2] = dz + 0.5*coneL + halfL;

	G4Material *mat = G4Material::GetMaterial(std::string("TitaniumG5"));

	info.fCurrent = new G4LogicalVolume(window, mat, volName);

    } else if (volName == "TargetDSInlet") {

	// The Ti tube for the He outlet

	// Retrieve info from the support cone
	const LBNEVolumePlacementData* motherCone = Find(volName, G4String("TargetDSSupportCone"), "");

	double r1 = 205.0*CLHEP::mm;
	double r2 = 235.0*CLHEP::mm;
	double rC = motherCone->fParams[2];
	double tubeL = 70.0*CLHEP::mm; // 226.95 - 219.5, reduced to avoid overlap with horn1 Ar gas boundary
	double halfTubeL = 0.5*tubeL;

	G4Tubs* tube = new G4Tubs("tube", r1, r2, halfTubeL, 0.0, 360.0*CLHEP::degree);

	// Subtract inclined metal sheet small overlap region
	double incline = 5.0*M_PI/180.0; // 5 degree vertical incline (in rad)
	double dz = (rC - r1)*tan(incline);
	double hdz = 0.5*dz;
	G4Cons* cone = new G4Cons("cone", 0.0, r1, 0.0, rC, hdz, 0.0, 360.0*CLHEP::degree);

	double zOffset = halfTubeL - hdz;
	G4SubtractionSolid* inlet = new G4SubtractionSolid("inlet", tube, cone, 0, 
							   G4ThreeVector(0.0, 0.0, zOffset));

	G4Material* mat = G4Material::GetMaterial(std::string("TitaniumG5"));

	double coneL = motherCone->fParams[3];
        info.fPosition[2] = motherCone->fPosition[2] + 0.5*coneL - halfTubeL;

	info.fParams.resize(5);
	info.fParams[0] = 0.0;
	info.fParams[1] = r1;
	info.fParams[2] = r2;
	info.fParams[3] = rC;
	info.fParams[4] = tubeL;

        info.fCurrent = new G4LogicalVolume(inlet, mat, volName);

    } else if (volName == "TargetDSHeInlet") {

	// The He gas region of the inlet

	// Retrieve info from the support cone
	const LBNEVolumePlacementData* motherInlet = Find(volName, G4String("TargetDSInlet"), "");

	double r1 = motherInlet->fParams[1] + 2.0*CLHEP::mm;
	double r2 = motherInlet->fParams[2] - 2.0*CLHEP::mm;
	double rC = motherInlet->fParams[3];
	double mothL = motherInlet->fParams[4];

	double delta = 10.0*CLHEP::mm;
	double tubeL = mothL - delta;
	double halfTubeL = 0.5*tubeL;

	G4Tubs* tube = new G4Tubs("tube", r1, r2, halfTubeL, 0.0, 360.0*CLHEP::degree);

	// Subtract inclined metal sheet small overlap region
	double incline = 5.0*M_PI/180.0; // 5 degree vertical incline (in rad)
	double dz = (rC - r1)*tan(incline);
	double hdz = 0.5*dz;
	G4Cons* cone = new G4Cons("cone", 0.0, r1, 0.0, rC, hdz, 0.0, 360.0*CLHEP::degree);

	double zOffset = halfTubeL - hdz;
	G4SubtractionSolid* inlet = new G4SubtractionSolid("inlet", tube, cone, 0, 
							   G4ThreeVector(0.0, 0.0, zOffset));

	G4Material* mat = G4Material::GetMaterial(std::string("Helium"));

	info.fPosition[2] = 0.5*delta;

	info.fParams.resize(5);
	info.fParams[0] = 0.0;
	info.fParams[1] = r1;
	info.fParams[2] = r2;
	info.fParams[3] = rC;
	info.fParams[4] = tubeL;

        info.fCurrent = new G4LogicalVolume(inlet, mat, volName);

    } else if (volName == "TargetDSOutlet") {

	// The Ti tube for the He outlet

	// Retrieve info from the support cone
	const LBNEVolumePlacementData* motherCone = Find(volName, G4String("TargetDSSupportCone"), "");

	double r1 = 205.0*CLHEP::mm;
	double r2 = 235.0*CLHEP::mm;
	double rC = motherCone->fParams[2];
	double tubeL = 70.0*CLHEP::mm;
	double halfTubeL = 0.5*tubeL;

	G4Tubs* tube = new G4Tubs("tube", r1, r2, halfTubeL, 0.0, 360.0*CLHEP::degree);

	// Subtract inclined metal sheet small overlap region
	double incline = 5.0*M_PI/180.0; // 5 degree vertical incline (in rad)
	double dz = (rC - r1)*tan(incline);
	double hdz = 0.5*dz;
	G4Cons* cone = new G4Cons("cone", 0.0, rC, 0.0, r1, hdz, 0.0, 360.0*CLHEP::degree);

	double zOffset = halfTubeL - hdz;
	G4SubtractionSolid* outlet = new G4SubtractionSolid("outlet", tube, cone, 0, 
							   G4ThreeVector(0.0, 0.0, -zOffset));

	G4Material* mat = G4Material::GetMaterial(std::string("TitaniumG5"));

	double coneL = motherCone->fParams[3];
	double dL = motherCone->fParams[4];
        info.fPosition[2] = motherCone->fPosition[2] + 0.5*coneL + dL + halfTubeL;

	info.fParams.resize(5);
	info.fParams[0] = 0.0;
	info.fParams[1] = r1;
	info.fParams[2] = r2;
	info.fParams[3] = rC;
	info.fParams[4] = tubeL;

        info.fCurrent = new G4LogicalVolume(outlet, mat, volName);

    } else if (volName == "TargetDSHeOutlet") {

	// The He gas region of the outlet

	// Retrieve info from the support cone
	const LBNEVolumePlacementData* motherOutlet = Find(volName, G4String("TargetDSOutlet"), "");

	double r1 = motherOutlet->fParams[1] + 2.0*CLHEP::mm;
	double r2 = motherOutlet->fParams[2] - 2.0*CLHEP::mm;
	double rC = motherOutlet->fParams[3];
	double mothL = motherOutlet->fParams[4];

	double delta = 10.0*CLHEP::mm;
	double tubeL = mothL - delta;
	double halfTubeL = 0.5*tubeL;

	G4Tubs* tube = new G4Tubs("tube", r1, r2, halfTubeL, 0.0, 360.0*CLHEP::degree);

	// Subtract inclined metal sheet small overlap region
	double incline = 5.0*M_PI/180.0; // 5 degree vertical incline (in rad)
	double dz = (rC - r1)*tan(incline);
	double hdz = 0.5*dz;
	G4Cons* cone = new G4Cons("cone", 0.0, rC, 0.0, r1, hdz, 0.0, 360.0*CLHEP::degree);

	double zOffset = halfTubeL - hdz;
	G4SubtractionSolid* outlet = new G4SubtractionSolid("outlet", tube, cone, 0, 
							   G4ThreeVector(0.0, 0.0, -zOffset));

	G4Material* mat = G4Material::GetMaterial(std::string("Helium"));

	info.fPosition[2] = -0.5*delta;

	info.fParams.resize(5);
	info.fParams[0] = 0.0;
	info.fParams[1] = r1;
	info.fParams[2] = r2;
	info.fParams[3] = rC;
	info.fParams[4] = tubeL;

        info.fCurrent = new G4LogicalVolume(outlet, mat, volName);

    }

    // Keep track of the volume we've made
    fSubVolumes.insert(std::pair<G4String, LBNEVolumePlacementData>(volName, info));
    
    return &(fSubVolumes.find(volName)->second);

}
