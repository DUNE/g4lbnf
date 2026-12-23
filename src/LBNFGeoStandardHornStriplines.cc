#include "LBNFGeoStandardHornStriplines.hh"
#include "LBNFGeoComponentFactory.hh"
#include "LBNFMagFieldStripline.hh"
#include "G4Material.hh"
#include "G4Tubs.hh"
#include "G4Box.hh"
#include "G4LogicalVolume.hh"
#include "G4PVPlacement.hh"
#include "G4FieldManager.hh"

LBNFGeoStandardHornStriplines::LBNFGeoStandardHornStriplines(const G4String& instanceName)
  : LBNFGeoComponent(instanceName) {

  auto& PR = LBNFParameterRegistry::Instance();
  fEnabled=PR.Register<G4bool>(fInstanceName, "Enabled", "", true);
  fIsDownstream = PR.Register<G4bool>(instanceName, "IsDownstream", "", false);
  fHornName     = PR.Register<G4String>(instanceName, "HornName", "", "HornC");
  fLength       = PR.Register<G4double>(instanceName, "Length", "mm", 570);
  // Store the "corner" points of the striplines in the XY plane so that we know
  // where to place the field regions in LBNFMagFieldStriplines.
  // Z coordinates store the local center z position of each stripline plate
  fCorners.resize(18);
}

void LBNFGeoStandardHornStriplines::Construct(G4LogicalVolume* motherLV) {
  if (!fEnabled)
    return;
  
  auto& PR = LBNFParameterRegistry::Instance();
  SetupMisalignmentTransform(G4ThreeVector()); // shouldn't really misalign this volume, just horn mother volume
  
  G4String header=fInstanceName;
  G4double zStart    = PR.GetValue<G4double>(fHornName,"ZStartEngStripL");
  G4double rStartIn  = PR.GetValue<G4double>(fHornName,"RInStartEngStripL");;
  G4double rStartOut = PR.GetValue<G4double>(fHornName,"ROutStartEngStripL");;

  for (size_t j = 0; j < fCorners.size(); j++) {
    // Initialize to zero; these will be set below, but not in sequential order
    fCorners[j]=G4ThreeVector(0.0,0.0,0.0);
  }
  
  // If the striplines are upstream, we need to subtract (not add) z positions as we build the plates
  double zSign(1.0);
  fIsDownstream=PR.GetValue<G4bool>(fInstanceName, "IsDownstream");
  if (!fIsDownstream) {zSign = -1.0;}
    
  G4LogicalVolume *volBaseMother = motherLV;
  G4Material *myAlum = G4Material::GetMaterial("Aluminum");

  // Define a mother container volume that will store all of the stripline subvolumes below
  // The container has the same cross section as the mother volume, which is either a box or a cylinder
  G4Box*  mvBox =dynamic_cast<G4Box*>(motherLV->GetSolid());
  G4Tubs* mvTubs=dynamic_cast<G4Tubs*>(motherLV->GetSolid());
  if (!mvBox && !mvTubs)
    G4Exception("LBNFGeoStandardHornStriplines::Construct", " ", FatalException,
		("Mother volume of "+fInstanceName+" has to be a G4Box or a G4Tubs.").c_str());
  const double mvHalfLength = mvBox ? mvBox->GetZHalfLength() : mvTubs->GetZHalfLength();
  // Radius enclosing the container; the stripline field is not evaluated beyond it
  const double containerOuterRad = mvBox ? std::hypot(mvBox->GetXHalfLength(), mvBox->GetYHalfLength())
					 : mvTubs->GetOuterRadius();
  const double containerLength   = mvHalfLength - zSign*zStart;
  fLength=containerLength;
  //store for magnetic field calculation
  PR.Register<G4double>(fInstanceName,"MotherVolumeLength","mm",mvHalfLength*2);
  //std::cout<<"Stripline Container L = "<<containerLength<<", d1 = "<<containerLength<<", z = "<<zStart<<std::endl;

  G4VSolid* containerVol = nullptr;
  if (mvBox)
    containerVol = new G4Box(fInstanceName, mvBox->GetXHalfLength(), mvBox->GetYHalfLength(),
			     0.5*containerLength);
  else
    containerVol = new G4Tubs(fInstanceName, mvTubs->GetInnerRadius(), mvTubs->GetOuterRadius(),
			      0.5*containerLength, 0.0, 360.0*CLHEP::degree);
  fTopLV = new G4LogicalVolume(containerVol, G4Material::GetMaterial("Air"), fInstanceName);
    
  G4ThreeVector containerPos(0.0, 0.0, zStart + 0.5*zSign*containerLength);
  //std::cout<<"ContainerPos = "<<containerPos<<std::endl;
    
  new G4PVPlacement((G4RotationMatrix*) 0, containerPos, fTopLV, fInstanceName + std::string("_P"),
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
		      fTopLV, false, 1, true);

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
			fTopLV, false, 1, true);

      // Continuing the 45 degree striplines, directly attached to the previous volumes
      std::string connBParStr(connBStr);
      connBParStr += parStr.str(); connBParStr += phiStr.str();

      const double xConnB = xConnA + cosSign*connABWDcos45;
      const double yConnB = yConnA - sinSign*connABWDsin45;
      G4ThreeVector connBPos(xConnB, yConnB, zConnB);
      new G4PVPlacement(rotM, connBPos, connBL, connBParStr + std::string("_P"),
			fTopLV, false, 1, true);

      // Diagonal field corners A12 and A11
      if (kPhi == 0 && iPar == 0) {
	fCorners[10] = G4ThreeVector(xConnB+0.5*(connBWidth-thickStrip)*invSqrtTwo,
				     yConnB-0.5*(connBWidth+thickStrip)*invSqrtTwo,
				     zConnB);
	fCorners[11] = G4ThreeVector(xConnB-0.5*(connBWidth+thickStrip)*invSqrtTwo,
				     yConnB+0.5*(connBWidth-thickStrip)*invSqrtTwo,
				     zConnB);
      }
      // Diagonal field corner A13
      if (kPhi == 0 && iPar == 1) {
	fCorners[12] = G4ThreeVector(xConnB-0.5*(connBWidth-thickStrip)*invSqrtTwo,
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
			connCParStr + std::string("_P"), fTopLV, false, 1, true);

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
			fTopLV, false, 1, true);

      // Field corners A14, A15 and A16
      if (kPhi == 0 && iPar == 1) {
	fCorners[13] = G4ThreeVector(xConnD-0.5*connDExtent, yConnC+0.5*connCHeight,  zConnB);
	fCorners[14] = G4ThreeVector(xConnD-0.5*connDExtent, yConnD+0.5*thickStrip, zConnB);
	fCorners[15] = G4ThreeVector(xConnD+0.5*connDExtent-thickStrip, yConnD+0.5*thickStrip, zConnB);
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
			fTopLV, false, 1, true);

      // Field corner A17
      if (kPhi == 0 && iPar == 1) {
	fCorners[16] = G4ThreeVector(xConnE-0.5*thickStrip, yConnE+0.5*connEHeight, zConnB);
      }
      // Field corner A4
      if (kPhi == 3 && iPar == 1) {
	fCorners[3] = G4ThreeVector(xConnE+0.5*thickStrip, yConnE+0.5*connEHeight+thickStrip, zConnB);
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
			fTopLV, false, 1, true);

      // Field corner A18
      if (kPhi == 0 && iPar == 1) {
	fCorners[17] = G4ThreeVector(0.0, yConnF-0.5*thickStrip, zConnB);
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
			fTopLV, false, 1, true);
	    
      // Field corner A1
      if (kPhi == 0 && iPar == 1) {
	fCorners[0] = G4ThreeVector(0.0, yConnG+0.5*connGHeight, zConnB);
      }
      // Field corners A2 and A3
      if (kPhi == 3 && iPar == 1) {
	fCorners[1] = G4ThreeVector(xConnG+0.5*thickStrip, yConnG+0.5*connGHeight, zConnB);
	fCorners[2] = G4ThreeVector(xConnG+0.5*thickStrip, yConnG-0.5*connGHeight, zConnB);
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
			  fTopLV, false, 1, true);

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
			  fTopLV, false, 1, true);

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
			  fTopLV, false, 1, true);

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
			  fTopLV, false, 1, true);
		
      }

    } // iPar

  } // kPhi

    // Mirror image (y < 0) corner points
  G4ThreeVector A4  = fCorners[3];
  G4ThreeVector A15 = fCorners[14];
  fCorners[4] = G4ThreeVector(A4.x(), -A15.y(), zConnB); // A5
  fCorners[5] = G4ThreeVector(A15.x(),-A15.y(), zConnB); // A6
  G4ThreeVector A14 = fCorners[13];
  fCorners[6] = G4ThreeVector(A14.x(),-A14.y(), zConnB); // A7
  G4ThreeVector A13 = fCorners[12];
  fCorners[7] = G4ThreeVector(A13.x(),-A13.y(), zConnB); // A8
  G4ThreeVector A12 = fCorners[11];
  fCorners[8] = G4ThreeVector(A12.x(),-A12.y(), zConnB); // A9
  G4ThreeVector A11 = fCorners[10];
  fCorners[9] = G4ThreeVector(A11.x(),-A11.y(), zConnB); // A10

  //Store variables needed for Magnetic Field calculation
  PR.SetValue<std::vector<G4ThreeVector> >(fInstanceName,"Corners",fCorners);
  PR.SetValue<G4double>(fInstanceName, "MaxR",containerOuterRad);
  PR.SetValue<G4double>(fInstanceName, "Length",fLength);
  PR.SetValue<G4double>(fInstanceName, "Thickness",thickStrip);
  PR.SetValue<G4double>(fInstanceName, "OuterWidth",plateAWidth);
  PR.SetValue<G4double>(fInstanceName, "ConnALength",connALength);
  PR.SetValue<G4double>(fInstanceName, "ConnBLength",connBLength);
  PR.SetValue<G4double>(fInstanceName, "StartZ",zStart);
    
  /*for (size_t jk = 0; jk < fCorners.size(); jk++) {
    std::cout<<"Corner "<<jk+1<<" = "<<fCorners[jk]<<std::endl;
    }
  */

}

void LBNFGeoStandardHornStriplines::ConstructSDandField() {
  fField = std::make_unique<LBNFMagFieldStripline>(fInstanceName);
  fFieldManager = std::make_unique<G4FieldManager>();
  fFieldManager->SetDetectorField(fField.get());
  fFieldManager->CreateChordFinder(fField.get());
  fTopLV->SetFieldManager(fFieldManager.get(), true);
}

// Makes this builder selectable from a macro as /LBNF/geo/addComponent StandardHornStriplines HornBStripline HornB
REGISTER_GEOMETRY_COMPONENT(LBNFGeoStandardHornStriplines, "StandardHornStriplines")
