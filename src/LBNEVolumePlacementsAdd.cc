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
#include "G4Polycone.hh"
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
#include "G4SubtractionSolid.hh"

#include "G4RunManager.hh"
#include "G4ExceptionSeverity.hh"

#include "G4VisExtent.hh"
#include "LBNEPlacementMessenger.hh"
#include "LBNESurveyor.hh"
#include "LBNERunManager.hh"

//---------------------------------------------------------------------------// 
// Additional code for placing the volume and supporting multiple options
// We start here with the 1.2 MW plan, as of February 2014. 
// Paul L. G. Lebrun
//---------------------------------------------------------------------------// 
void LBNEVolumePlacements::adaptTargetFor1p2MW() {
    fTargetHeContTubeInnerRadius = 35.2*mm/2.; // LBNE Docdb 8639-v1
    fTargetCTubeOuterRadius = 3.0*mm;
    fTargetCTubeInnerRadius = 5.2*mm/2.;
    fTargetFinHeight = 2.0*(13.3675 - 3.0 + 0.005)*mm; // This excludes the cooling tubes.
    fTargetFinWidth = 10*mm; // // ajustable via G4 UI data card. 
    fTargetFinWidth /= 2; // we divide by 2:We will place two of them, side by side, center offset of fTargetFinWidth/2. 
    fTargetFinWidthRequired =  fTargetFinWidth;
    fTargetFinContainerWidth = 2.0*fTargetCTubeOuterRadius + 0.010*mm;
    fTargetFinExtraWidth = -1.0*mm; // No additional piece on the side, by defaul 
    fBaffleInnerRadius = 17.0*mm/2.;
    // 
    // The longitudinal segmentation of the target will be unchanged. 
    // April 11 2014 : set the default the target length outside Horn1 to 450 mm.  
    // I put it to 500 mm originally because of the presumed need for more tolerance  
    // near the neck, but 450 mm. is good enough after revision of the Horn1 geometry.. 
    // 
//    fTargetLengthIntoHorn = fTargetSLengthGraphite - 500.*mm + 25.3; //  Integration drawing 8875.000-ME-363028
    fTargetLengthIntoHorn = fTargetSLengthGraphite - 450.*mm + fArbitraryOffsetHystericalOne; //  Integration drawing 8875.000-ME-363028
    fHorn1RadialSafetyMargin = 0.25*mm;
    fRotVertical.set(CLHEP::HepRotationX(-90.0*deg));
    fUseRoundedTargetFins = (fUse1p2MW) ? true : false; // If need be, we "back implement" for the 700 kW option. 
}

//
// Clone of v3r0p12 PlaceFinalUpstrTarget.
// Cloning is always a bad idea with respect to maintenance, but it is somewhat unlikely 
// that we will have to maintain the previous iteration. 
//
// August 2014: Avoid now to split the target, as the mother volume for Horn1 is a G4Polycone. 
// Thus, the "Upstr" substring in the name of this method is superfluous, but kept for backwards readability. 
// 
void LBNEVolumePlacements::PlaceFinalUpstrTarget1p2MW(G4PVPlacement *mother) {
			       
    // Define in LBNEDetectorConstruction..    
    //Start by defining the top level of the target container volume, which includes the canister (TargetUpstrM0) 
   // and the target section which is outside Horn1 (TargetUpstrM1)
   
   // 
   // We leave all the volume that are upstream of the first graphite target segment identical..
   // We have no mechanicl drawing for this part yet.
   // 
    Create("TargetUpstrMTop");
    G4PVPlacement *vMTop = PlaceFinal(std::string("TargetUpstrMTop"), mother); // Obsolete.. But keep for reference 
    if (fRemoveTargetAlltogether) {
       G4Exception("LBNEVolumePlacements::PlaceFinalUpstrTarget1p2MW", "No target! ", JustWarning, "Target has been removed");
       return;
    }
    if (fUseSimpleTargetCylinder || fUseSimpleTargetBox) { // Only valid for fHorn1MotherIsPolycone set to true, which is default 
      Create("TargetNoSplitM1");
      G4PVPlacement *vMt1 = PlaceFinal(std::string("TargetNoSplitM1"),  fTargetHorn1HallPhysPtr);
      Create("TargetNoSplitHeContainer");
      G4PVPlacement *vMt2 = PlaceFinal(std::string("TargetNoSplitHeContainer"), vMt1);
      if (fUseSimpleTargetCylinder) {
        PlaceFinalUpstrTargetSimpleCylinder(vMt2);
      } else {
        PlaceFinalUpstrTargetSimpleBox(vMt2);
      }
      return;
   }
    
//    std::cerr << " TargetUpstrMTop  created and placed ... " << std::endl;
    LBNEVolumePlacementData *plM0 = Create("TargetUpstrM0");
//    std::cerr << " TargetUpstrM0  created ... " << std::endl;
//    std::cerr << " TargetUpstrM1  created ... " << std::endl;
    G4PVPlacement *vM0 = PlaceFinal(std::string("TargetUpstrM0"), vMTop);
    std::cerr << " TargetUpstrM0  placed ... " << std::endl;
    G4String targetTopStr; LBNEVolumePlacementData *plM1; G4PVPlacement *vM1=0;
    if (!fHorn1MotherIsPolycone) { // Obsolete code. 
      G4String targetTopStr = std::string("TargetUpstrM1");
      plM1 = Create(targetTopStr);
      vM1 = PlaceFinal(targetTopStr, vMTop);
    } else {
      targetTopStr = std::string("TargetNoSplitM1");
      plM1 = Create(targetTopStr);
      vM1 = PlaceFinal(targetTopStr, fTargetHorn1HallPhysPtr);
      std::cerr << " .. " <<  targetTopStr 
                << " is now placed in PlaceFinalUpstrTarget1p2MW...in fTargetHorn1HallPhysPtr " << std::endl;
      
     
    }
    std::string tUpUp("TargetUpstrUpstr");
    Create(tUpUp + std::string("Plate"));
    Create(tUpUp + std::string("Can"));
    Create(tUpUp + std::string("CanEndPlate"));
    Create(tUpUp + std::string("DwstrFlange"));
    Create(tUpUp + std::string("CoolingTube"));
    Create(tUpUp + std::string("CoolingTubeWater"));
    Create(tUpUp + std::string("SupportBlockTopLeft"));
    Create(tUpUp + std::string("SupportBlockBottomLeft"));
    Create(tUpUp + std::string("SupportBlockRight"));
    Create(tUpUp + std::string("SupportSleeve"));
    // None of these are surveyable, position is fixed. 
    PlaceFinal(tUpUp + std::string("Plate"), vM0);
    PlaceFinal(tUpUp + std::string("Can"), vM0);
    PlaceFinal(tUpUp + std::string("CanEndPlate"), vM0);
    PlaceFinal(tUpUp + std::string("DwstrFlange"), vM0);
    // Cooling tubes: two copies. This breaks the Placement data model. Never mind, assume here that misalignment 
    // of these cooling tube has negligible effect on the physics. 
    
    G4String nameTmp5(tUpUp + std::string("CoolingTube"));
    std::map<G4String, LBNEVolumePlacementData>::iterator itTmp = fSubVolumes.find(nameTmp5);
    LBNEVolumePlacementData &infoTmp = itTmp->second;
    G4ThreeVector posTmp;
    posTmp[0] = 0.;
    posTmp[1] = 0.5*fTargetFinHeight;
    posTmp[2] = -1.0*plM0->fParams[2]/2.0 + fTargetUpstrUpstrMargin +
	                         fTargetUpstrPlateThick + fTargetCanLength + 
				 fTargetDownstrCanFlangeThick + fTargetFlangeThick - infoTmp.fParams[2]/2 - 1.0*mm;
    G4String vpNameTmp5(nameTmp5);				 			 
//    std::cerr << " Position for " << vpNameTmp5+G4String("_PTop") << " X = " 
//                                  << posTmp[0] << " Y " << posTmp[1] << " Z " << posTmp[2] << std::endl;  
    G4PVPlacement *vCoolingTubeTop = new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, infoTmp.fCurrent, vpNameTmp5+G4String("_PTop"),
				     vM0->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC );
    posTmp[1] = -0.5*fTargetFinHeight;
    G4PVPlacement *vCoolingTubeBottom = new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, infoTmp.fCurrent, vpNameTmp5+std::string("_PBottom"),
				     vM0->GetLogicalVolume(), false, 1, fCheckVolumeOverLapWC);
    
    PlaceFinal(tUpUp + std::string("CoolingTubeWater"), vCoolingTubeTop);
    PlaceFinal(tUpUp + std::string("CoolingTubeWater"), vCoolingTubeBottom);
    PlaceFinal(tUpUp + std::string("SupportBlockTopLeft"), vM0);
    PlaceFinal(tUpUp + std::string("SupportBlockBottomLeft"), vM0);
    PlaceFinal(tUpUp + std::string("SupportBlockRight"), vM0);
    PlaceFinal(tUpUp + std::string("SupportSleeve"), vM0);
    // We need three support/alignment rods. Identical volume, but at different locations. 
    std::string nameTmp10(tUpUp + std::string("SupportRod"));
    Create(nameTmp10);
    itTmp = fSubVolumes.find(nameTmp10);
    infoTmp = itTmp->second;
    // Top Left alignment/support rod. 
    posTmp[0] = -20.5*mm; // Again, accurate to +- 1 mm or so. 
    posTmp[1] = 24.0*mm;
    posTmp[2] = -1.0*plM0->fParams[2]/2.0 + fTargetUpstrUpstrMargin +
	                         fTargetUpstrPlateThick + fTargetCanLength + 
				 fTargetDownstrCanFlangeThick - infoTmp.fParams[2]/2 - 1.0*mm;
    G4String vpNameTmp10(nameTmp10);				 			 
    new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, infoTmp.fCurrent, vpNameTmp10+std::string("_PTopLeft"), 
				            vM0->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
    posTmp[0] = -15.5*mm; // Again, accurate to +- 1 mm or so. 
    posTmp[1] = -36.0*mm;
    new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, infoTmp.fCurrent, vpNameTmp10+std::string("_PBottomLeft"),
				     vM0->GetLogicalVolume(), false, 1, fCheckVolumeOverLapWC);
    posTmp[0] = 33.0*mm; // Again, accurate to +- 1 mm or so. 
    posTmp[1] = 5.0*mm;
    new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, infoTmp.fCurrent, vpNameTmp10+std::string("_PRight"), 
				    vM0->GetLogicalVolume(), false, 2, fCheckVolumeOverLapWC);
    
//  Horizontal fin for beam alignment. Most important thing in the canister, in terms of material budget 

    if ((!fUseSimpleTargetCylinder) &&  (!fUseSimpleTargetBox)) { 
      std::string nameTmp11("TargetFinHorizontal");
      Create(nameTmp11);
       PlaceFinal(nameTmp11, vM0);
    }
    // Done with the target canister..Now assemble the upstream part of the target it self. (Upstream of the horn1)  
    std::string tUpDown("TargetUpstrDownstr"); 
    if (fHorn1MotherIsPolycone) tUpDown = std::string("TargetNoSplit");
    Create(tUpDown + std::string("HeContainer")); 
    G4PVPlacement *vHeTube = PlaceFinal(tUpDown + std::string("HeContainer"), vM1); // Surveyable 
    LBNEVolumePlacementData *plHelium = Create(tUpDown + std::string("Helium")); 
    G4PVPlacement *vHelium = PlaceFinal(tUpDown + std::string("Helium"), vHeTube); // Fixed 
    if (fUseMultiSphereTarget) {
      PlaceFinalMultiSphereTarget(plHelium, vHelium);
      return;
    }
    // First alignment ring, locate flush with the end plate (within 1 mm ) , left and right 
    // As suggested during the Feb 20 th meeting, remove the alignment rings for now.. 
    //      
//    LBNEVolumePlacementData *infoTmpRLeft = Create(G4String("TargetAlignmentRingLeft"));
//    LBNEVolumePlacementData *infoTmpRRight = Create(G4String("TargetAlignmentRingRight"));
//
//    posTmp[0] = 0.; // The alignment rings are always centered.. 
//    posTmp[1] = 0.;
//    posTmp[2] = -1.0*plHelium->fParams[2]/2.0 + infoTmpRLeft->fParams[2]/2. + 1.0*mm; // 1 mm spacing Left and right have the same thickness. 
//    int copyNumber = 0;
//    while (true) {
//      std::ostringstream cNumStrStr; cNumStrStr << "_P" << copyNumber;
//      new G4PVPlacement((G4RotationMatrix *) 0, 
//				  posTmp, infoTmpRLeft->fCurrent, G4String("TargetAlignmentRingLeft")+cNumStrStr.str(), 
//					vHelium->GetLogicalVolume(), false, copyNumber, fCheckVolumeOverLapWC);
//      new G4PVPlacement((G4RotationMatrix *) 0, 
//				posTmp, infoTmpRRight->fCurrent, G4String("TargetAlignmentRingRight")+ cNumStrStr.str(), 
//				      vHelium->GetLogicalVolume(), false, copyNumber, fCheckVolumeOverLapWC);
//      posTmp[2] += fTargetAlignRingSpacing;      
//      copyNumber++;
//      if ( posTmp[2] > (plM1->fParams[2]/2.0 - 1.0*mm)) break;
//    }				  
    //
    G4String nameTgtUpDownSegLeft("");
    G4String nameTgtUpDownSegRight("");
    LBNEVolumePlacementData *plTargetCoolingTube = 0; 
    LBNEVolumePlacementData  *plTargetCoolingTubeWater = 0;
    LBNEVolumePlacementData *plTargetGenSegmentLeft = 0;
    if (!fHorn1MotherIsPolycone) { 
      plTargetCoolingTube = Create(G4String("TargetUpstrDownstrCoolingTube"));    
      plTargetCoolingTubeWater = Create(G4String("TargetUpstrDownstrCoolingTubeWater"));
//    LBNEVolumePlacementData *plTargetFin = Create(G4String("TargetFinVert"));
      nameTgtUpDownSegLeft = G4String("TargetUpstrDownstrSegmentLeft");
      plTargetGenSegmentLeft = Create(nameTgtUpDownSegLeft);
      nameTgtUpDownSegRight = G4String("TargetUpstrDownstrSegmentRight");    
    } else {
      plTargetCoolingTube = Create(G4String("TargetNoSplitCoolingTube"));    
      plTargetCoolingTubeWater = Create(G4String("TargetNoSplitCoolingTubeWater"));
//    LBNEVolumePlacementData *plTargetFin = Create(G4String("TargetFinVert"));
      nameTgtUpDownSegLeft = G4String("TargetNoSplitSegmentLeft");
      plTargetGenSegmentLeft = Create(nameTgtUpDownSegLeft);
      nameTgtUpDownSegRight = G4String("TargetNoSplitSegmentRight");    
    }   
    std::vector< std::string > namesSegment(2,"");
    namesSegment[0] = nameTgtUpDownSegLeft;
    namesSegment[1] = nameTgtUpDownSegRight;
    LBNEVolumePlacementData *plTargetUpstrDownstrSegmentRight = Create(nameTgtUpDownSegRight);
    std::cerr << "LBNEVolumePlacements::PlaceFinalUpstrTarget1p2MW,  fTargetFinExtraWidth " 
              << fTargetFinExtraWidth << " central width " << fTargetFinWidth << std::endl;
    LBNEVolumePlacementData *plTargetFinExtra = (fTargetFinExtraWidth > 0.) ? 
                                                 Create(G4String("TargetFinVertExtra")) :  0;						 
    LBNEVolumePlacementData *plTargetFinHeSide = (fTargetFinExtraWidth < 0.) ? 
                                                 Create(G4String("TargetFinVertHeliumSide")) :  0;
    LBNEVolumePlacementData *plTargetRoundCornerUpstrLeft = (fUseRoundedTargetFins) ?
                                                           Create(G4String("TargetFinVertHeliumRoundedUpstrLeft")) :  0;	 					 
    LBNEVolumePlacementData *plTargetRoundCornerUpstrRight = (fUseRoundedTargetFins) ?
                                                           Create(G4String("TargetFinVertHeliumRoundedUpstrRight")) :  0;
    LBNEVolumePlacementData *plTargetRoundCornerDownstrLeft = (fUseRoundedTargetFins) ?
                                                           Create(G4String("TargetFinVertHeliumRoundedDownstrLeft")) :  0;	 					 
    LBNEVolumePlacementData *plTargetRoundCornerDownstrRight = (fUseRoundedTargetFins) ?
                                                           Create(G4String("TargetFinVertHeliumRoundedDownstrRight")) :  0;
    G4PVPlacement *vSeg[2];
    double zCoordTmp = -1.0*plM1->fParams[2]/2.0;
    if (!fHorn1MotherIsPolycone) zCoordTmp += fTargetZOffsetStart;
    else zCoordTmp += 0.050*mm;
    int copyNumberT = 0;
    int numSegHere = fHorn1MotherIsPolycone ? fTargetNumFins : fTargetNumFinsUpstr-1;
    for (int iSeg=0; iSeg != numSegHere; iSeg++) { // Place with no misalignment,  The last segment is placed below  
      posTmp[0] = -0.5*fTargetFinContainerWidth - 0.023*mm; posTmp[1] = 0.;      
      posTmp[2] =  zCoordTmp
                  + plTargetGenSegmentLeft->fParams[2]/2. + iSeg*(fTargetFinLength + fTargetFinSpacingLength);
//      std::cerr << " Placing target segments...  At Z = " << posTmp[2] << std::endl;	  
      std::ostringstream cNumStrStrL; cNumStrStrL << "_PLeft" << iSeg;
      vSeg[0] = new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetGenSegmentLeft->fCurrent, 
				      nameTgtUpDownSegLeft+cNumStrStrL.str(), 
				          vHelium->GetLogicalVolume(), false, copyNumberT, fCheckVolumeOverLapWC);
      copyNumberT ++;
      posTmp[0] *= -1.0;
      std::ostringstream cNumStrStrR; cNumStrStrR << "_PRight" << iSeg;
      vSeg[1] = new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetUpstrDownstrSegmentRight->fCurrent, 
				      nameTgtUpDownSegRight+cNumStrStrR.str(), 
				          vHelium->GetLogicalVolume(), false, copyNumberT, fCheckVolumeOverLapWC);

       if (plTargetFinExtra != 0) {
         posTmp[0] = -1.0*fTargetFinContainerWidth  - 0.5*fTargetFinExtraWidth -0.040*mm;
	 new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetFinExtra->fCurrent, 
				      namesSegment[0] + std::string("Extra")+cNumStrStrL.str(), 
				          vHelium->GetLogicalVolume(), false, copyNumberT, fCheckVolumeOverLapWC); 
         posTmp[0] *= -1.0;
	 new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetFinExtra->fCurrent, 
				    namesSegment[1] + std::string("Extra")+cNumStrStrR.str(), 
				          vHelium->GetLogicalVolume(), false, copyNumberT, fCheckVolumeOverLapWC); 
       
       }      				  
//      std::cerr << " Placing target at Zs " << 	posTmp[2] << std::endl;			  
    }
//    std::cerr << " Placing Cooling tube at height " << posTmp[1] << std::endl;
    	
    for (size_t kLeftRight=0; kLeftRight !=2; kLeftRight++) {
      posTmp[0] = 0.; posTmp[1] = fTargetFinHeight/2. + fTargetCTubeOuterRadius - 0.005*mm; posTmp[2] =	0.;
      std::cerr <<  " Height of the cooling tube Up... .. " << posTmp[1] <<std::endl;
      G4PVPlacement *vTubeUp =  new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetCoolingTube->fCurrent, 
				      namesSegment[kLeftRight]+G4String("CoolingTubeUp_PTop"), 
				          vSeg[kLeftRight]->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
					  
      posTmp[1] *= -1.0;			  
      std::cerr <<  " Height of the cooling tube Down... .. "<< posTmp[1] << std::endl;
      G4PVPlacement *vTubeDwn = new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetCoolingTube->fCurrent,
				     namesSegment[kLeftRight]+ G4String("CoolingTubeUp_PBottom"), 
				          vSeg[kLeftRight]->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
      posTmp[0] = 0.; posTmp[1] = 0.; posTmp[2] = 0.;			  
      new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetCoolingTubeWater->fCurrent,
				    namesSegment[kLeftRight]+ G4String("CoolingTubeWater_PUp"), 
				          vTubeUp->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);

      new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetCoolingTubeWater->fCurrent,
				    namesSegment[kLeftRight]+ G4String("CoolingTubeWater_PDwn"), 
				          vTubeDwn->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
      
//
// This is no longer really needed, as we the container is graphite.. but keep it, for 
// debugging the geometry.. 
//      posTmp[0] = (kLeftRight == 0) ?  -1.0*( fTargetFinContainerWidth - fTargetFinWidth)/2. -0.010:
//                                      ( fTargetFinContainerWidth - fTargetFinWidth)/2. + 0.010;
//      std::cerr << " TargetFin Horizontal shift " <<  posTmp[0] 
//                << " Container width " << fTargetFinContainerWidth << " TargetFin Width " << fTargetFinWidth << std::endl;
//      posTmp[1] = 0.;				      
//      new G4PVPlacement((G4RotationMatrix *) 0, 
//	                            posTmp, plTargetFin->fCurrent, 
//				          namesSegment[kLeftRight]+G4String("TargetFinVert_P"), 
//				          vSeg[kLeftRight]->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
//
//   Put back some helium into the container.. 
//
      if (plTargetFinHeSide != 0) {
        const double heThick = plTargetFinHeSide->fParams[0];
	const double heThickShift =  -0.5*fTargetFinContainerWidth + 0.5*heThick + 0.0175*mm;
	std::cerr << " Helium back fill.. width " << heThick 
	          << " Container width " << fTargetFinContainerWidth << " shift " << heThickShift << std::endl;
        posTmp[0] = (kLeftRight == 0) ? heThickShift : -1.0*heThickShift;
        posTmp[1] = 0.;				      
        new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetFinHeSide->fCurrent, 
				          namesSegment[kLeftRight]+G4String("TargetFinVertHeSide_P"), 
				          vSeg[kLeftRight]->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
      }
      if (fUseRoundedTargetFins) {
	 posTmp[0] = 0.;
	 posTmp[1] = 0.;
	 if (kLeftRight == 0) {
	   posTmp[2] = plTargetGenSegmentLeft->fParams[2]/2. - plTargetRoundCornerDownstrLeft->fParams[1]/2. - 0.001*mm;
	   std::cerr << " Z shift for round cornres .. DownstrLeft " << posTmp[2] << " half length Target " << 
	              plTargetGenSegmentLeft->fParams[2]/2. << " cuboid width " << 
		      plTargetRoundCornerDownstrLeft->fParams[0]/2. << std::endl;
           new G4PVPlacement(&fRotVertical, posTmp, 
	                       plTargetRoundCornerDownstrLeft->fCurrent, 
				          namesSegment[kLeftRight]+G4String("TargetFinVertRoundCornerDL_P"), 
				          vSeg[kLeftRight]->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
	   posTmp[2] *= -1.0;		       
           new G4PVPlacement(&fRotVertical, posTmp, 
	                       plTargetRoundCornerUpstrLeft->fCurrent, 
				          namesSegment[kLeftRight]+G4String("TargetFinVertRoundCornerUL_P"), 
				          vSeg[kLeftRight]->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
	  } else {
	   posTmp[2] = plTargetUpstrDownstrSegmentRight->fParams[2]/2. - plTargetRoundCornerDownstrRight->fParams[1]/2. - 0.001*mm;
           new G4PVPlacement(&fRotVertical, posTmp, 
	                       plTargetRoundCornerDownstrRight->fCurrent, 
				          namesSegment[kLeftRight]+G4String("TargetFinVertRoundCornerDR_P"), 
				          vSeg[kLeftRight]->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
	   posTmp[2] *= -1.0;		       
           new G4PVPlacement(&fRotVertical, posTmp, 
	                       plTargetRoundCornerUpstrRight->fCurrent, 
				          namesSegment[kLeftRight]+G4String("TargetFinVertRoundCornerUR_P"), 
				          vSeg[kLeftRight]->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
	 }
					  
      }					  
//      				  
    }					  
    // Repeat the last few mantra for the last segment ... But we skip the round corner.. 
    if (((!fHorn1MotherIsPolycone) && (!fUsePseudoNova)) && (fTargetFinLengthSplitUpstr > 0.3*mm)) {
       std::cerr << " Installing the last target segment upstream of Horn1 .. " << std::endl; 
      LBNEVolumePlacementData *plTargetCoolingTubeLast = Create(G4String("TargetUpstrDownstrCoolingTubeLast"));    
      LBNEVolumePlacementData *plTargetCoolingTubeWaterLast = Create(G4String("TargetUpstrDownstrCoolingTubeLastWater"));
//      LBNEVolumePlacementData *plTargetFinLast = Create(G4String("TargetFinVertUpstrLast"));
      G4String nameTgtUpDownSegLastLeft("TargetUpstrDownstrSegmentLastLeft");
      LBNEVolumePlacementData *plTargetUpstrDownstrSegmentLastLeft = Create(nameTgtUpDownSegLastLeft);
      G4String nameTgtUpDownSegLastRight("TargetUpstrDownstrSegmentLastRight");
      LBNEVolumePlacementData *plTargetUpstrDownstrSegmentLastRight = Create(nameTgtUpDownSegLastRight);
      LBNEVolumePlacementData *plTargetFinExtra = (fTargetFinExtraWidth > 0.) ?
                                                 Create(G4String("TargetFinVertExtraLast")) :  0;
      namesSegment[0] = nameTgtUpDownSegLastLeft;
      namesSegment[1] = nameTgtUpDownSegLastRight;
      LBNEVolumePlacementData *plTargetFinHeSide = (fTargetCTubeOuterRadius > fTargetFinWidth) ? 
                                                 Create(G4String("TargetFinVertLastHeliumSide")) :  0;
      posTmp[0] = -0.5*fTargetFinContainerWidth - 0.023*mm; posTmp[1] = 0.;
      posTmp[2] = zCoordTmp + plTargetUpstrDownstrSegmentLastLeft->fParams[2]/2. + 
		  (fTargetNumFinsUpstr-1)*(fTargetFinLength + fTargetFinSpacingLength);
      vSeg[0] = new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetUpstrDownstrSegmentLastLeft->fCurrent, 
				      G4String("TargetUpstrDowstrSegmentLastLeft"),
				          vHelium->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
      posTmp[0] *= -1.0;				  
      vSeg[1] = new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetUpstrDownstrSegmentLastRight->fCurrent, 
				      G4String("TargetUpstrDowstrSegmentLastRight"),
				          vHelium->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
       if (plTargetFinExtra != 0) {
         posTmp[0] = -1.0*fTargetFinContainerWidth  - 0.5*fTargetFinExtraWidth - 0.040*mm;
	 new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetFinExtra->fCurrent, 
				      std::string("TargetUpstrDowstrSegmentLastExtraFinLeft"), 
				          vHelium->GetLogicalVolume(), false, copyNumberT, fCheckVolumeOverLapWC); 
         posTmp[0] *= -1.0;
	 new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetFinExtra->fCurrent, 
				      std::string("TargetUpstrDowstrSegmentLastExtraFinRight"), 
				          vHelium->GetLogicalVolume(), false, copyNumberT, fCheckVolumeOverLapWC); 
       
       }      				  
      for (size_t kLeftRight=0; kLeftRight !=2; kLeftRight++) { 				  
        posTmp[0] = 0.; posTmp[1] = fTargetFinHeight/2. + fTargetCTubeOuterRadius - 0.005*mm; posTmp[2] = 0.;			  
        G4PVPlacement *vTubeUp =  new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetCoolingTubeLast->fCurrent, 
				    G4String("TargetUpstrDownstrCoolingTubeUpLast_PTop"), 
				          vSeg[kLeftRight]->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
					  
        posTmp[1] *= -1.0;			  
         G4PVPlacement *vTubeDwn =  new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetCoolingTubeLast->fCurrent, 
				    G4String("TargetUpstrDownstrCoolingTubeUpLast_PBottom"), 
				          vSeg[kLeftRight]->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
        posTmp[0] = 0.; posTmp[1] = 0.; posTmp[2] = 0.;			  
        new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetCoolingTubeWaterLast->fCurrent, 
				    namesSegment[kLeftRight]+G4String("CoolingTubeWater_P"), 
				          vTubeUp->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
        new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetCoolingTubeWaterLast->fCurrent, 
				    namesSegment[kLeftRight]+G4String("CoolingTubeWater_P"), 
				          vTubeDwn->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
					  
//         posTmp[0] = (kLeftRight == 0) ?  -1.0*( fTargetFinContainerWidth - fTargetFinWidth)/2. -0.010:
//                                      ( fTargetFinContainerWidth - fTargetFinWidth)/2. + 0.010;
//         posTmp[1] = 0.;				      
//         new G4PVPlacement((G4RotationMatrix *) 0, 
//	                            posTmp, plTargetFinLast->fCurrent, G4String("TargetFinVertLast_P"), 
//				          vSeg[kLeftRight]->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
//
//   Put back some helium into the container.. 
//
        if (plTargetFinHeSide != 0) {
           const double heThick = plTargetFinHeSide->fParams[0];
	   const double heThickShift =  -0.5*fTargetFinContainerWidth + 0.5*heThick + 0.0175*mm;
           posTmp[0] = (kLeftRight == 0) ? heThickShift : -1.0*heThickShift;
           posTmp[1] = 0.;				      
           new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetFinHeSide->fCurrent, 
				          namesSegment[kLeftRight]+G4String("TargetFinVertHeSide_P"), 
				          vSeg[kLeftRight]->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
        }					  
     } // Left right/segment of the dual fins (physically one one volume, split for reason of programming convenience. )
   }
   
   if (fUsePseudoNova || fHorn1MotherIsPolycone) { // Include now the target downstream parts that used to be inside 
     
      // Now the end 
      LBNEVolumePlacementData *plCoolingTubeReturn = Create("Horn1TargetCoolingTubeDwnRetTit");
      posTmp[0] = 0.; posTmp[1] = 0.; 
      posTmp[2] = plHelium->fParams[2]/2 - 
	       fTargetCTubeReturnDownstrThickWater - 1.5*fTargetCTubeReturnDownstrThickTitanium/2. - 1.5*mm;
	       //  Hopefully some roo to spare..Hummm not really. 
      std::cerr << " Placing Horn1TargetCoolingTubeDwnRetTit, front, length of helium " <<  plHelium->fParams[2]/2  
	          <<  " at Z =  "  <<  posTmp[2] << std::endl;   			  
      new G4PVPlacement(&plCoolingTubeReturn->fRotation, 
	                            posTmp, plCoolingTubeReturn->fCurrent, 
				    G4String("Horn1TargetCoolingTubeDwnRetTit_PFront"), 
				          vHelium->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
      posTmp[2] = plHelium->fParams[2]/2 -  0.5*fTargetCTubeReturnDownstrThickTitanium/2. - 1.3*mm;			  
      std::cerr << " Placing Horn1TargetCoolingTubeDwnRetTit, back, length of helium " << posTmp[2] << std::endl;   			  
      new G4PVPlacement(&plCoolingTubeReturn->fRotation, 
				  posTmp, plCoolingTubeReturn->fCurrent, 
				  G4String("Horn1TargetCoolingTubeDwnRetTit_PBack"), 
					vHelium->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
    
      Create("Horn1TargetCoolingTubeDwnRetWater");
      PlaceFinal("Horn1TargetCoolingTubeDwnRetWater", vHelium); 
      
      Create("Horn1TargetDownstrHeContainerCap");
      PlaceFinal("Horn1TargetDownstrHeContainerCap", vHelium);					  				  
   }					  				  
    // End for the segment of the target which is outside Horn1
   if (!fHorn1MotherIsPolycone) { 
      // We now have to include at the end of VM1 the parts of the transition Inner to Outer from Horn1. 
      // No misalignment implemented, dimensions are too crude to start with, material too far from the 
      // beam line anyway. 
      G4String nameHorn1IO("TargetHorn1TransInnerOuter");
      G4String nameHorn1IOCont(nameHorn1IO + G4String("Cont"));
      Create(nameHorn1IOCont);
//    G4PVPlacement *motherIOC = fUsePseudoNova ? dynamic_cast<G4PVPlacement *>(fTargetHorn1HallPhysPtr) : vM1;
      G4PVPlacement *motherIOC = fUsePseudoNova ? fHorn1HallPhysPtr : vM1;
      std::cerr << " Placing motherIOC, mother volume will be " <<  motherIOC->GetLogicalVolume()->GetName() << std::endl;
      G4PVPlacement *vHorn1IOCont = PlaceFinal(nameHorn1IOCont, motherIOC);
      for (size_t iPartIO = 0; iPartIO != fTargetHorn1InnerRadsUpstr.size(); iPartIO++) {
        std::ostringstream nameStrStr; nameStrStr << nameHorn1IO << "Part" << iPartIO;
        G4String nameStr(nameStrStr.str());
        Create(nameStr);
        PlaceFinal(nameStr, vHorn1IOCont);
      }
    }
}

// We need eight little corner volumes (2 x 4, asymmetric volume subtraction. )
// No, we don't !! The container volume are now made of graphite, so we have a bit of extra material 
// on top of the cooling tube.  

// void LBNEVolumePlacements::declareTargetFinVertCorners(LBNEVolumePlacementData &info) {
  // In this method we need to define of the 8 little corner piece of graphite 
  // on top/bottom of the graphite fin, left and right of the cooling tube. 
  // Since the fin is split into two logical part, this is twice as many as in the 700 kW version.. 
  //
  // Too complicated, and running out of time.. 
  // Note the in the new version, the segment is made of graphite, si these little corner are included. 
  //


//}

void LBNEVolumePlacements::PlaceFinalDownstrTarget1p2MW(G4PVPlacement *mother) {
    
    // Obsolete code... 
    Create("Horn1TargetDownstrHeContainer");
    G4PVPlacement *vMTop = PlaceFinal(std::string("Horn1TargetDownstrHeContainer"), mother);
    LBNEVolumePlacementData *plDowstrHe = Create("Horn1TargetDownstrHelium");
     G4PVPlacement *vMHe = PlaceFinal(std::string("Horn1TargetDownstrHelium"), vMTop);
    // Skip the alignment ring for now.. 
    // Deal with alignment ring located in the dowstream part of the target. We assume here that 
    // they have been already defined while dealing with the Upstream target portion 
    // First alignment ring, locate flush with the end plate (within 1 mm ) , left and right      
//    std::map<G4String, LBNEVolumePlacementData>::iterator itTmpRLeft = fSubVolumes.find(G4String("TargetAlignmentRingLeft"));
//    LBNEVolumePlacementData &infoTmpRLeft = itTmpRLeft->second;
//    std::map<G4String, LBNEVolumePlacementData>::iterator itTmpRRight = fSubVolumes.find(G4String("TargetAlignmentRingRight"));
//    LBNEVolumePlacementData &infoTmpRRight = itTmpRRight->second;
    std::map<G4String, LBNEVolumePlacementData>::iterator itMother = fSubVolumes.find(G4String("Horn1TargetDownstrHelium"));
//    LBNEVolumePlacementData *plMother = &itMother ->second;
//    if (fUseSimpleTargetCylinder) { 
//        PlaceFinalDownstrTargetSimpleCylinder(plMother, vMHe);
//	return;
//    }
    LBNEVolumePlacementData *plTargetFinExtra = 0;
    if (fTargetFinExtraWidth > 0.) {
        std::map<G4String, LBNEVolumePlacementData>::iterator itM5 = fSubVolumes.find(G4String("TargetFinVertExtra"));
	plTargetFinExtra = &itM5->second;
    }
                             
    G4ThreeVector posTmp(3, 0.);
//    posTmp[0] = 0.; // The alignment rings are always centered.. 
//    posTmp[1] = 0.; // We start upstream to keep the separation among rings. 
//    posTmp[2] = -1.0*plM1->fParams[2]/2.0 + infoTmpRLeft.fParams[2]/2. + 1.0*mm; // 1 mm spacing Left and right have the same thickness. 
//    while (true) {
//      if (!transitionDone) {
//         posTmp[2] += fTargetAlignRingSpacing;      
//         copyNumber++;
//	 if (posTmp[2] > plM1->fParams[2]/2.0) {
//	   transitionDone = true;
//	   const double offset = posTmp[2] - plM1->fParams[2]/2.0;
//	   posTmp[2] =  -1.0*plMother->fParams[2]/2.0 + infoTmpRLeft.fParams[2]/2. + offset ;
//	 }
//      } else {
//        std::ostringstream cNumStrStr; cNumStrStr << "_P" << copyNumber;
// 	if (copyNumber == (fMaxNumAlignRings -1)) {
//	 // retract the last one a bit by 5 mm to place the return cooling pipe. 
//	 posTmp[2] -= 10.0*mm;
//	}				  
//        new G4PVPlacement((G4RotationMatrix *) 0, 
//	                            posTmp, infoTmpRLeft.fCurrent, G4String("TargetAlignmentRingLeft")+cNumStrStr.str(), 
//				          vMHe->GetLogicalVolume(), false, copyNumberHere, fCheckVolumeOverLapWC);
//        new G4PVPlacement((G4RotationMatrix *) 0, 
//	                            posTmp, infoTmpRRight.fCurrent, G4String("TargetAlignmentRingRight")+ cNumStrStr.str(), 
//				          vMHe->GetLogicalVolume(), false, copyNumberHere, fCheckVolumeOverLapWC);
//        posTmp[2] += fTargetAlignRingSpacing;      
//        copyNumber++; copyNumberHere++; 
//        if ( copyNumber == fMaxNumAlignRings) break;
//      }
//    }
    // Deal with the first, split, target segment.  
    LBNEVolumePlacementData *infoTargSegFirstLeft = 0;
//    LBNEVolumePlacementData *infoTargSegFirstRight = 0;
    G4String nameTgtUpDownSegFirst("Horn1TargetDownstrSegmentFirst");
    if (fTargetFinLengthSplitDwnstr > 0.3*mm) { 
      LBNEVolumePlacementData *plTargetFinExtra = (fTargetFinExtraWidth > 0.) ?
                                                 Create(G4String("Horn1TargetFinVertExtraFirst")) :  0;
      infoTargSegFirstLeft = Create("Horn1TargetSegmentFirstLeft"); 
      LBNEVolumePlacementData *infoTargSegFirstRight = Create("Horn1TargetSegmentFirstRight"); 
      G4PVPlacement *vTargSegFirst[2];
      posTmp[0] = -0.5*fTargetFinContainerWidth - 0.023*mm;  posTmp[1] = 0.;
    
      posTmp[2] = infoTargSegFirstLeft->fPosition[2];
      vTargSegFirst[0] = new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, infoTargSegFirstLeft->fCurrent, 
				      G4String("TargetUpstrDowstrSegmentFirstLeft"),
				          vMHe->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
      posTmp[0] *= -1.0;				  
      vTargSegFirst[1] = new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, infoTargSegFirstRight->fCurrent, 
				      G4String("TargetUpstrDowstrSegmentFirstRight"),
				          vMHe->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
       if (plTargetFinExtra != 0) {
         posTmp[0] = -1.0*fTargetFinContainerWidth  - 0.5*fTargetFinExtraWidth - 0.040*mm;
	 posTmp[1] = 0.; posTmp[2] = infoTargSegFirstLeft->fPosition[2]; 
	 new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetFinExtra->fCurrent, 
				      nameTgtUpDownSegFirst + std::string("ExtraLeft"), 
				          vMHe->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC); 
         posTmp[0] *= -1.0;
	 new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetFinExtra->fCurrent, 
				      nameTgtUpDownSegFirst + std::string("ExtraRight"), 
				          vMHe->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC); 
       }      				  

//       LBNEVolumePlacementData *infoFinVert  = Create("Horn1TargetFinVertFirst");
       LBNEVolumePlacementData *plCoolingTubeFirst = Create("Horn1TargetCoolingTubeFirst");
       LBNEVolumePlacementData *plCoolingTubeWaterFirst = Create("Horn1TargetCoolingTubeFirstWater");
       LBNEVolumePlacementData *plTargetFinHeSide = (2.0*fTargetCTubeOuterRadius > fTargetFinWidth) ? 
                                                 Create(G4String("Horn1TargetFinVertFirstHeliumSide")) :  0;
       for (size_t kLeftRight=0; kLeftRight !=2; kLeftRight++) { 				  
     
          posTmp[0] = 0.; posTmp[1] = fTargetFinHeight/2. + fTargetCTubeOuterRadius - 0.005*mm; posTmp[2] = 0.;			  
          G4PVPlacement *vTubeUp = new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plCoolingTubeFirst->fCurrent, 
				    G4String("Horn1TargetSegmentCoolingTubeFirst_PTop"), 
				          vTargSegFirst[kLeftRight]->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
          posTmp[1] *= -1.0;			  
          G4PVPlacement *vTubeDown =  new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plCoolingTubeFirst->fCurrent, 
				    G4String("Horn1TargetSegmentCoolingTubeFirst_PBottom"), 
				          vTargSegFirst[kLeftRight]->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
          posTmp[0] = 0.; posTmp[1] = 0.; posTmp[2] = 0.;			  
          new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plCoolingTubeWaterFirst->fCurrent, 
				    nameTgtUpDownSegFirst+G4String("CoolingTubeWater_PTop"), 
				          vTubeUp->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
          new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plCoolingTubeWaterFirst->fCurrent, 
				    nameTgtUpDownSegFirst+G4String("CoolingTubeWater_PBottom"), 
				          vTubeDown->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
      
//          posTmp[0] = (kLeftRight == 0) ? ( fTargetFinContainerWidth - fTargetFinWidth) :
//                                      -1.0*( fTargetFinContainerWidth - fTargetFinWidth);
//          posTmp[1]=0.; posTmp[2]=0.;
//          new G4PVPlacement((G4RotationMatrix *) 0, 
//	                            posTmp, infoFinVert->fCurrent, 
//				    G4String("Horn1TargetFinVertFirst_PLeft"), 
//				          vTargSegFirst[kLeftRight]->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
//      					  
//
//   Put back some helium into the target segment, if target is thinner that the cooling tube diameter. 
//
        if (plTargetFinHeSide != 0) {
           const double heThick = plTargetFinHeSide->fParams[0];
	   const double heThickShift =  -0.5*fTargetFinContainerWidth + 0.5*heThick + 0.0175*mm;
           posTmp[0] = (kLeftRight == 0) ? heThickShift : -1.0*heThickShift;
           posTmp[1] = 0.;
//	   std::cerr << " Positioning helium side at X " << heThickShift << " width " << heThick << std::endl;				      
           new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetFinHeSide->fCurrent, 
				           nameTgtUpDownSegFirst+G4String("TargetFinVertHeSide_P"), 
				          vTargSegFirst[kLeftRight]->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
        }					  
       } // left/right part of the target. 
     }
     
    // Now place the previously defined standard target segment. Note: they already contain their cooling and 
    // real target. 
//    LBNEVolumePlacementData  *plHorn1TargetSegment = Create("Horn1TargetSegment");
    std::map<G4String, LBNEVolumePlacementData>::iterator itTargSegLeft = 
              fSubVolumes.find(G4String("TargetUpstrDownstrSegmentLeft"));
    std::map<G4String, LBNEVolumePlacementData>::iterator itTargSegRight = 
              fSubVolumes.find(G4String("TargetUpstrDownstrSegmentRight"));
    LBNEVolumePlacementData  *plTargetUpstrDownstrSegmentLeft= &itTargSegLeft->second;    
    LBNEVolumePlacementData  *plTargetUpstrDownstrSegmentRight= &itTargSegRight->second;    
    
    double zCoordTmp = (infoTargSegFirstLeft == 0) ? 
                       (-1.0*plDowstrHe->fParams[2]/2. + plTargetUpstrDownstrSegmentLeft->fParams[2]/2. + 0.005*mm) :
                        ( infoTargSegFirstLeft->fPosition[2] + infoTargSegFirstLeft->fParams[2]/2. + 
                       plTargetUpstrDownstrSegmentLeft->fParams[2]/2. + 0.002*mm);	       
    int copyNumberT = 100;
//    G4PVPlacement *vSeg[2];
    std::string nameTgtUpDownSegLeft("Horn1TargetDownstrSegLeft");
    std::string nameTgtUpDownSegRight("Horn1TargetDownstrSegRight");
    if (fTargetFinExtraWidth > 0.) { 
      std::map<G4String, LBNEVolumePlacementData>::iterator itExtraThin = 
              fSubVolumes.find(G4String("TargetFinVertExtra"));
      plTargetFinExtra = &itExtraThin->second;
    }
    for (int iSeg=0; iSeg != fTargetNumFinsInHorn; iSeg++) { // Place with no misalignment
      posTmp[0] = -0.5*fTargetFinContainerWidth - 0.023*mm;    
      posTmp[1] = 0.;
      posTmp[2] =  zCoordTmp;
      std::ostringstream cNumStrStr; cNumStrStr << "_PDwnstr" << iSeg;
      new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetUpstrDownstrSegmentLeft->fCurrent, 
				      nameTgtUpDownSegLeft+cNumStrStr.str(), 
				          vMHe->GetLogicalVolume(), false, copyNumberT, fCheckVolumeOverLapWC);
      copyNumberT ++;
      posTmp[0] *= -1.0;
      new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetUpstrDownstrSegmentRight->fCurrent, 
				      nameTgtUpDownSegRight+cNumStrStr.str(), 
				          vMHe->GetLogicalVolume(), false, copyNumberT, fCheckVolumeOverLapWC);

       if (plTargetFinExtra != 0) {
         posTmp[0] = -1.0*fTargetFinContainerWidth  - 0.5*fTargetFinExtraWidth - 0.040*mm; 
	 // to avoid false overlap errors. 
	 new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetFinExtra->fCurrent, 
				      nameTgtUpDownSegLeft + std::string("Extra")+cNumStrStr.str(), 
				          vMHe->GetLogicalVolume(), false, copyNumberT, fCheckVolumeOverLapWC); 
         posTmp[0] *= -1.0;
	 new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetFinExtra->fCurrent, 
				      nameTgtUpDownSegRight + std::string("Extra")+cNumStrStr.str(), 
				          vMHe->GetLogicalVolume(), false, copyNumberT, fCheckVolumeOverLapWC); 
       
       }      				  
      zCoordTmp += (fTargetFinLength + fTargetFinSpacingLength);
    }
    
    // Now the end 
    LBNEVolumePlacementData *plCoolingTubeReturn = Create("Horn1TargetCoolingTubeDwnRetTit");
    posTmp[0] = 0.; posTmp[1] = 0.; 
    posTmp[2] = plDowstrHe->fParams[2]/2 - 
	       fTargetCTubeReturnDownstrThickWater - 1.5*fTargetCTubeReturnDownstrThickTitanium/2. - 2.0*mm;
	       //  Hopefully some roo to spare.. 
    new G4PVPlacement(&plCoolingTubeReturn->fRotation, 
	                            posTmp, plCoolingTubeReturn->fCurrent, 
				    G4String("Horn1TargetCoolingTubeDwnRetTit_PFront"), 
				          vMHe->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
    posTmp[2] = plDowstrHe->fParams[2]/2 -  0.5*fTargetCTubeReturnDownstrThickTitanium/2. - 1.3*mm;			  
    new G4PVPlacement(&plCoolingTubeReturn->fRotation, 
				  posTmp, plCoolingTubeReturn->fCurrent, 
				  G4String("Horn1TargetCoolingTubeDwnRetTit_PBack"), 
					vMHe->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
    
    Create("Horn1TargetCoolingTubeDwnRetWater");
    PlaceFinal("Horn1TargetCoolingTubeDwnRetWater", vMHe);

    Create("Horn1TargetDownstrHeContainerCap");
    PlaceFinal("Horn1TargetDownstrHeContainerCap", vMHe);					  				  
}
void LBNEVolumePlacements::PlaceFinalUpstrTargetSimpleCylinder(G4PVPlacement *mother) {
//     std::cerr << " Entering LBNEVolumePlacements::PlaceFinalUpstrTargetSimpleCylinder ...radius  " 
//               << fSimpleTargetRadius <<  std::endl;
     // 
     // Straight G4 coding.  No alignment needed. Simple is Simple 
     //
     std::vector<double> fParams(3,0.);
     fParams[1] = fSimpleTargetRadius ; 
     fParams[2] = fSimpleTargetLength;
     std::string volumeName("TargetUsptreamSimpleCylinder");
     G4Tubs* aTube = new G4Tubs(volumeName, fParams[0], fParams[1], fParams[2]/2., 0., 360.*deg);
     G4LogicalVolume* fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial("Target"), volumeName); 
     G4ThreeVector posTmp; posTmp[1] = 0.;  posTmp[1] = 0.;  posTmp[2] = 0.; 
     new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, fCurrent, 
				    G4String("TargetUsptreamSimpleCylinder_P"), 
				   mother->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
}
void LBNEVolumePlacements::PlaceFinalUpstrTargetSimpleBox(G4PVPlacement *mother) {
//     std::cerr << " Entering LBNEVolumePlacements::PlaceFinalUpstrTargetSimpleCylinder ...radius  " 
//               << fSimpleTargetRadius <<  std::endl;
     // 
     // Straight G4 coding.  No alignment needed. Simple is Simple 
     //
     std::vector<double> fParams(3,0.);
     fParams[0] = fSimpleTargetWidth; 
     fParams[1] = fSimpleTargetHeight; 
     fParams[2] = fSimpleTargetLength;
     std::string volumeName("TargetUsptreamSimpleBox");
     G4Box* aBox = new G4Box(volumeName, fParams[0]/2, fParams[1]/2, fParams[2]/2.);
     G4LogicalVolume* fCurrent = new G4LogicalVolume(aBox, G4Material::GetMaterial("Target"), volumeName); 
     G4ThreeVector posTmp; posTmp[1] = 0.;  posTmp[1] = 0.;  posTmp[2] = 0.; 
     new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, fCurrent, 
				    G4String("TargetUsptreamSimpleCylinder_P"), 
				   mother->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
}

void LBNEVolumePlacements::PlaceFinalDownstrTargetSimpleCylinder(LBNEVolumePlacementData *plHelium, G4PVPlacement *mother) {

//     std::cerr << " Entering LBNEVolumePlacements::PlaceFinalDownstrTargetSimpleCylinder ... " << std::endl;
     std::vector<double> fParams(3,0.);
     fParams[1] = fSimpleTargetRadius ; 
     fParams[2] = std::min(plHelium->fParams[2] - 0.025*mm, fTargetLengthIntoHorn);     
     std::string volumeName("Horn1TargetSimpleCylinder");
     G4Tubs* aTube = new G4Tubs(volumeName, fParams[0], fParams[1], fParams[2]/2., 0., 360.*deg);
     G4LogicalVolume* fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial("Target"), volumeName); 
     G4ThreeVector posTmp; posTmp[1] = 0.;  posTmp[1] = 0.;
     posTmp[2] = 0.5*( -1.0*plHelium->fParams[2] + fParams[2]) + 0.005*mm;
//     std::cerr << " Placing the volume .. Z lengths, He  " << plHelium->fParams[2] << " graphite " << fParams[2] << std::endl;
     new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, fCurrent, 
				    G4String("Horn1TargetSimpleCylinder_P"), 
				   mother->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);

} 
// Quynh, August 2014. 
void LBNEVolumePlacements::AdaptForMultiSphereTarget() { 

    fTargetSLengthGraphite = 969.285*mm ;//953.8*mm; // Quynh calculation . real target.(7). 57 spheres x (17mm diameter + 0.005 tolerance) 

    fTargetSLengthDownstrEnd = 0; // Quynh. remove this. real target. (8). not sure. based on T2K target, add 9mm for Helium return when calculate target position.
// 
// The following quantity can be changed via messenger command. 
// 
//    fTargetLengthIntoHorn = fTargetSLengthGraphite- 400*mm; //Quynh -> this can be overwritten by a data card
//	fTargetLengthIntoHorn = fTargetSLengthGraphite - 350.*mm + 25.3; //  Integration drawing 8875.000-ME-363028
// Does not belong here!. P.L. 
   //last number emprically set 
     // to have the first fin target at coord 0.3mm, to follow the convention. 
    double  targetNumSphereNominal = fTargetSLengthGraphite/(fMultiSphereTargetRadius*2+0.005*mm); 
    std::cout << "---Sphere Diameter: " << fMultiSphereTargetRadius*2;
    std::cout << "---Nominal number of Sphere: "<< targetNumSphereNominal <<std::endl;

    fTargetNumSphere = (int) (targetNumSphereNominal + 0.5); //rounding-fTargetNumSphere has been defined as int in .hh
 	 std::cout << "fTargetNumSphere is rounded to: "<< fTargetNumSphere <<std::endl;

    double deltaNumSphere =  targetNumSphereNominal - (double) fTargetNumSphere; 
 	 
    std::cout << "LBNEVolumePlacements::SegmentTarget, total number of sphere:  " << fTargetNumSphere << 
"---Delta Num of Sphere: " << deltaNumSphere << std::endl; 
    std::cout << "fTargetSLength: " << fTargetSLength << "---fTargetLengthOutsideHorn before adjustment: " 
 						 <<	 fTargetLengthOutsideHorn << std::endl; 

     const double oldLength = fTargetSLengthGraphite;
     std::cout << "Input fTargetsLengthGraphite: "<< oldLength <<std::endl;
     fTargetSLengthGraphite = fTargetNumSphere*(fMultiSphereTargetRadius*2 + 0.005*mm); //tolerance 5 micron
 	 std::cout	 <<"---fTargetSLengthGraphite adjusted to " <<fTargetSLengthGraphite<<"="<<	 fTargetNumSphere <<"x ("
 						 <<	 fMultiSphereTargetRadius<<"x 2 + 0.005mm)"<<std::endl;
 			 
 	 
     if (std::abs(oldLength - fTargetSLengthGraphite) > 0.001*mm)
    	  std::cout << "LBNEVolumePlacements::segmentTarget: Warning: re-adjust the target length from " <<
      	oldLength <<  " to " << fTargetSLengthGraphite << " to get  an integer number of spheres " << std::endl;
    // 
    // Change the diameter of the Helium Tube 
    // 	
    fTargetHeContTubeInnerRadius = 35.2*mm/2.; // T2K drawing, August 2014. To be reviewed, Alberto in contact with Rutherford. 
}

void LBNEVolumePlacements::PlaceFinalMultiSphereTarget(LBNEVolumePlacementData *plHelium, G4PVPlacement *mother) {
//Quynh. real target . (8)
     LBNEVolumePlacementData* plInfo = this->Create(G4String("TargetMultiSphere"));
     G4ThreeVector posTmp;
//     const double zCoordTmp = -1.0*fParams[2]/2.+(fParams[2]-fTargetLengthOutsideHorn)+(fMultiSphereTargetRadius+0.005*mm);//Quynh.. the container is longer than target and need to be fixed. not sure how
     const double zCoordTmp = -plHelium->fParams[2]/2. +  fMultiSphereTargetRadius + 0.005*mm ; // Simplify... P.L. 
     posTmp[0] = 0.; posTmp[1] = 0.;
     for (int iSphere=0; iSphere !=fTargetNumSphere; iSphere++) {
	posTmp[2] = zCoordTmp + iSphere*(fMultiSphereTargetRadius*2+0.005*mm);
	std::ostringstream cNumStrStr; cNumStrStr << iSphere;
	new G4PVPlacement((G4RotationMatrix *) 0, posTmp, plInfo->fCurrent, 
		          (G4String("TargetUsptreamMultiSphere_P") + cNumStrStr.str()),
		          mother->GetLogicalVolume(), false, iSphere, fCheckVolumeOverLapWC);	//copy Number = iSphere 
//	std::cout<<"sphere: "<< iSphere<< std::endl;
    }
		
}
void LBNEVolumePlacements::PlaceFinalNoSplitHorn1(G4PVPlacement* mother, G4PVPlacement* motherTop) {

   std::cerr << " Entering LBNEVolumePlacements::PlaceFinalNoSplitHorn1, mother name  " << 
             mother->GetLogicalVolume()->GetName() << std::endl; 
//
   if (fHorn1RadiusBigEnough) {
     std::cerr << " Obsolete data card /LBNE/det/TargetAndHorn1RadiusBigEnough used, quit here for good ! " << std::endl;
     G4Exception("LBNEVolumePlacements::PlaceFinalNoSplitHorn1", "InvalidSetup", FatalErrorInArgument, "Wrong data card");
   }
   const bool doCheckOverlapNoG4ConsBug = false; // in v4.9.6., this check is worthless.
//   const bool doCheckOverlapNoG4ConsBug = true; 
    // in v4.9.6., bug corrected by Tatiana, Sept. 3 2014, if G4Cons source file added to this directory..
   
   //
   // New Plug Code. Based on what John LoSecco did. Adapted for the new geometry, August 31 2014. 
   // 
  if(fConstructPlugInHorn1){
    G4ThreeVector posTmp; posTmp[0] =0.; posTmp[1] =0.; 
    G4Tubs* plugTube = new G4Tubs("Plug", fPlugInnerRadius, fPlugOuterRadius, fPlugLength*.5, 0., 360.*deg);
    G4LogicalVolume *plugl = new G4LogicalVolume(plugTube, G4Material::GetMaterial("GraphiteBaffle"), "PlugInHorn1");
    const LBNEVolumePlacementData *plMotherTop = Find(G4String("pluggingHorn1"), "TargetHallAndHorn1", G4String("Create"));
    const double posHorn1 = plMotherTop->fPosition[2]; // With respect to Z = 0 (MCZERO, drawing 36309x)
    posTmp[2] = -1.0*posHorn1 + fPlugZPosition;
    new G4PVPlacement((G4RotationMatrix *) 0, posTmp, plugl, "PlugInHorn1_P",
		      motherTop->GetLogicalVolume(), false, 1, fCheckVolumeOverLapWC);
  }
  if (fUseHorn1Polycone) {
     PlaceFinalSimpleHorn1Poly(mother);
     return;
  }
  if (fUseHornsPolycone) {
     std::cerr << "LBNEVolumePlacements::PlaceFinalNoSplitHorn1, calling for Simple Horn PolyNumber 1 " << std::endl;
     PlaceFinalSimpleHornPolyNumber(0, mother);
     return;
  }
// 
// Start with upstream Inner to Out transition.
//
{
      G4String nameHorn1IO("UpstrHorn1TransInnerOuter");
      G4String nameHorn1IOCont(nameHorn1IO + G4String("Cont"));
      Create(nameHorn1IOCont);
      G4PVPlacement *vHorn1IOCont = PlaceFinal(nameHorn1IOCont, mother);
      for (size_t iPartIO = 0; iPartIO != fTargetHorn1InnerRadsUpstr.size(); iPartIO++) {
        std::ostringstream nameStrStr; nameStrStr << nameHorn1IO << "Part" << iPartIO;
        G4String nameStr(nameStrStr.str());
        Create(nameStr);
        PlaceFinal(nameStr, vHorn1IOCont);
      }
   }
   const double in = 2.54*cm;
//   const double innerConductThicknessNeck = 4.0*mm; // only relevant if fHorn1RadiusBigEnough is true. 
//   const double fHorn1RMinAllBG = fTargetHeContTubeInnerRadius + fTargetHeContTubeThickness + 1.25*mm; // Only 250 micron tolerance.  
//
//   std::cerr << " Start testing PlaceFinalHorn1, mother Logical volume name " << mother->GetLogicalVolume()->GetName() << std::endl;
   if ((std::abs(fHorn1LongRescale - 1.0) < 1.0e-5) && (std::abs(fHorn1RadialRescale - 1.0) < 1.0e-5)) 
                  fHorn1Equations[0].test1(); // this supposed to work.  But not if we rescale the Horn1, 
		  // since we compare with hardtyped data extracted from a blue print 
//   std::cerr << " Test 1 passed " << std::endl;
//   fHorn1Equations[3].test1(); // This supposed to fail... 
   LBNEVolumePlacementData *plTrUpst = this->Create("Horn1IOTransCont");
   G4PVPlacement *vTrUpst = this->PlaceFinal("Horn1IOTransCont", mother); //August 21, check longitudinal offsets here... 
   //
   // These sub-volumes will be never misaligned with respect to each other, or the container volume 
   // above.  So skip the VolumePlacement utilities. Code bloat here instead in the Create method.. Oh well.. 
   //
   for (size_t k=0; k!=fHorn1UpstrLengths.size(); k++) {
     std::ostringstream nameStrStr; nameStrStr << "Horn1IOTransInnerPart" << k;
     G4String nameStr(nameStrStr.str());
     G4Cons *aCons = new G4Cons(nameStr, fHorn1UpstrInnerRadsUpstr[k],fHorn1UpstrInnerRadsOuterUpstr[k],
                                         fHorn1UpstrInnerRadsDownstr[k],fHorn1UpstrInnerRadsOuterDownstr[k],
	                              fHorn1UpstrLengths[k]/2., 0., 360.0*deg);
     G4LogicalVolume *pCurrent = new G4LogicalVolume(aCons, G4Material::GetMaterial(fHorn1InnerCondMat), nameStr);
     G4ThreeVector posTmp; posTmp[0] = 0.; posTmp[1] = 0.;  
     posTmp[2] = -1.0*(plTrUpst->fParams[2])/2. + fHorn1UpstrZPositions[k];			      
     new G4PVPlacement((G4RotationMatrix *) 0,	posTmp, pCurrent, nameStr + std::string("_P"), 
                        vTrUpst->GetLogicalVolume(), false, 1, (fCheckVolumeOverLapWC && doCheckOverlapNoG4ConsBug));
//     const G4PVPlacement *plHorn1IO = new G4PVPlacement((G4RotationMatrix *) 0,	posTmp, pCurrent, nameStr + std::string("_P"), 
//                        vTrUpst->GetLogicalVolume(), false, 1, (fCheckVolumeOverLapWC && doCheckOverlapNoG4ConsBug));
// Debugging misshaped volume, Oct 28 2013. 
//     if (k == 3) {
//        this->CheckOverlaps(plHorn1IO, 10000, 1.0e-5, true); 	
//        std::cerr << " Placing IOTrans Sub elem " << k << " at z = " << fHorn1UpstrZPositions[k] << " (abs), rel " << 
//            posTmp[2] << " length " << fHorn1UpstrLengths[k] << std::endl;
//        std::cerr << " RIUps " << fHorn1UpstrInnerRadsUpstr[k] << " ROUps " << fHorn1UpstrInnerRadsOuterUpstr[k];  			    
//        std::cerr << " RIDwn " << fHorn1UpstrInnerRadsDownstr[k] << " RODwn " << fHorn1UpstrInnerRadsOuterDownstr[k] << std::endl; 
//     }			    
   }
   
   for (size_t k=0; k!= fHorn1UpstrOuterIOTransInnerRads.size(); k++) {
     std::ostringstream nameStrStr; nameStrStr << "Horn1IOTransOuterPart" << k;
     G4String nameStr(nameStrStr.str());
     G4Tubs *aTubs = new G4Tubs(nameStr, fHorn1UpstrOuterIOTransInnerRads[k],
                                          fHorn1UpstrOuterIOTransInnerRads[k] + fHorn1UpstrOuterIOTransThicks[k],
	                              fHorn1UpstrOuterIOTransLengths[k]/2., 0., 360.0*deg);
     G4ThreeVector posTmp; posTmp[0] = 0.; posTmp[1] = 0.;  
     posTmp[2] = -1.0*(plTrUpst->fParams[2])/2. + fHorn1UpstrOuterIOTransPositions[k];			      
     G4LogicalVolume *pCurrent = new G4LogicalVolume(aTubs, G4Material::GetMaterial(fHorn1AllCondMat), nameStr);
     new G4PVPlacement(	(G4RotationMatrix *) 0,	posTmp, pCurrent, nameStr + std::string("_P"), 
                        vTrUpst->GetLogicalVolume(), false, 1, (fCheckVolumeOverLapWC && doCheckOverlapNoG4ConsBug));	      
   }
   //
   // We place more volumes in the mother volume
   //
   G4PVPlacement *vUpst = mother;
   const LBNEVolumePlacementData *plHUpst = Find(G4String("InnerConductors"), "Horn1PolyM1", G4String("Create"));
  
// Start by checking possible radial overlap at the downstream end of the target. 
// The size and position of Horn1TopLevelUpstr and Horn1TargetDownstrHeContainer

  fZHorn1ACRNT1Shift = 3.316*in*fHorn1LongRescale; //  Drawing 8875.112-MD-363097
  // Correct here for the new dimension of the "No split" mother volume. 

  this->CheckHorn1InnerConductAndTargetRadii();

  const double z21p088 = fHorn1LongRescale*21.088*in; //Equation change.  
  const double zOffsetDrawingUpstrEdge = 5.752*in*fHorn1LongRescale; // On the inner conductor, excluding I/O trans. Drawing 363097 
     
  double lengthInnerConductUpstr = z21p088 - (3.316*in*fHorn1LongRescale) - 0.010*mm; // Up to Z = 21.088, Drawing coordinate system.  
  
  int numSubSect = GetNumberOfInnerHornSubSections(0, 0., lengthInnerConductUpstr, 10);
   // Fill with it one or more inner conductor conical section
   // We require a precision of 5 microns in the radius. 
   const double deltaZ = lengthInnerConductUpstr/numSubSect;
   for (int iSub=0; iSub != numSubSect; iSub++) { 
     //
      const double zzBegin = fZHorn1ACRNT1Shift + (iSub*deltaZ); // from the 
      const double zzEnd = zzBegin + deltaZ;
     std::ostringstream nameStrStr; nameStrStr << "Horn1UpstrSubSect" << iSub;
     G4String nameStr(nameStrStr.str());
// Smooth transition between equation 1 and 2 
     const double rMin1Eqn1 = fHorn1Equations[0].GetVal(zzBegin); // Equation 1 or 0
     const double rMin2Eqn1 = fHorn1Equations[0].GetVal(zzEnd);
     const double rMin1Eqn2 = fHorn1Equations[1].GetVal(zzBegin); // Equation 1 or 0
     const double rMin2Eqn2 = fHorn1Equations[1].GetVal(zzEnd);
     const double ratio10vs1 = std::min(1.0, (zzBegin/(21.0888*in*fHorn1LongRescale)));
     double rMin1 = rMin1Eqn2*ratio10vs1 + (1.0-ratio10vs1)*rMin1Eqn1;
     const double ratio20vs1 = std::min(1.0, (zzEnd/(21.0888*in*fHorn1LongRescale)));
     double rMin2 = rMin2Eqn2*ratio20vs1 + (1.0-ratio20vs1)*rMin2Eqn1;
     double rMax1 = fHorn1Equations[5].GetVal(zzBegin) + fWaterLayerThickInHorns + 0.0025*mm; 
       // Equation 6 (Drawing 8875.112-MD 363104)
     double rMax2 = fHorn1Equations[5].GetVal(zzEnd) + fWaterLayerThickInHorns + 0.0025*mm;     
     std::cerr << " Inner radius for section " << nameStr << " At zzBegin " << zzBegin << " to " << zzEnd 
               << " rMin1 " << rMin1 << " rMin2 " << rMin2 
	       << " rMax1 " << rMax1 << " rMax2 " << rMax2 << std::endl;
     G4Cons *aCons = new G4Cons(nameStr, rMin1, rMax1,rMin2, rMax2,
	                              (deltaZ - 0.005*mm)/2., 0., 360.0*deg);
     G4LogicalVolume *pCurrent = new G4LogicalVolume(aCons, G4Material::GetMaterial(fHorn1InnerCondMat), nameStr);
     G4ThreeVector posTmp; posTmp[0] = 0.; posTmp[1] = 0.;
     // plHUpst constain part of the Inner Outer Transition. Shift downtream by it's length 
     posTmp[2] = -1.0*(plHUpst->fParams[2])/2. + zOffsetDrawingUpstrEdge + deltaZ/2. + iSub*deltaZ + 0.055*mm;
     std::cerr << " Placing section " << nameStr << " at z = " << posTmp[2] << std::endl;			      
     std::cerr << " Beginning of the volume with respect to upstre edge "
               << posTmp[2] + plHUpst->fParams[2]/2 - deltaZ/2. << " downstrEdge " << 
	       posTmp[2] + plHUpst->fParams[2]/2 + deltaZ/2. << std::endl;
// Shift in Z until no clash?????
//     posTmp[2]  += 30*mm;
// Unresolved clash here!!! 
//	       
     G4PVPlacement *vSub = new G4PVPlacement((G4RotationMatrix *) 0, posTmp, pCurrent, nameStr + std::string("_P"), 
                        vUpst->GetLogicalVolume(), false, 1, (fCheckVolumeOverLapWC && doCheckOverlapNoG4ConsBug));	
			
    if (fWaterLayerThickInHorns	> 0.002*mm) {
     std::ostringstream nameStrStr; nameStrStr << "Horn1UpstrSubSect" << iSub << "Water";
     G4String nameStr(nameStrStr.str());
     G4Cons *aCons = new G4Cons(nameStr, rMax1 - fWaterLayerThickInHorns, rMax1-0.001*mm,
                                         rMax2 - fWaterLayerThickInHorns, rMax2-0.001*mm,
	                              (deltaZ - 0.0075*mm)/2., 0., 360.0*deg);
     G4LogicalVolume *pCurrent = new G4LogicalVolume(aCons, G4Material::GetMaterial(std::string("Water")), nameStr);
     G4ThreeVector posTmp; posTmp[0] = 0.; posTmp[1] = 0.; posTmp[2] =0.;			      
     new G4PVPlacement((G4RotationMatrix *) 0, posTmp, pCurrent, nameStr + std::string("_P"), 
                        vSub->GetLogicalVolume(), false, 1, (fCheckVolumeOverLapWC && doCheckOverlapNoG4ConsBug));	
    }
   }
    // on the number of subsections for the inner conductor, for the upstream part of Horn1 
   // Now add the welding joint between the most upstream part of the inner conductor and the Inner Outer transition section
   // Drawing Drawing 8875.112-MD 363104
   {
     G4String nameStr("Horn1UpstrSubSect0WeldUpstr");
     const double length = 12.0*mm; // Make it a bit shorter, it is rounded... 
     double rTmp1 = fHorn1Equations[5].GetVal(3.2645*in) 
                              + 0.02*mm + fWaterLayerThickInHorns;
			      
        // place it a little more detached..Also, the weld is on top of the layer of water.. Oh well.. 
      const double rTmp2 = rTmp1 + 1.8*mm; // 
     G4Tubs *aTubs = new G4Tubs(nameStr, rTmp1, rTmp2, 
	                           length/2.   , 0., 360.0*deg);
     G4LogicalVolume *pCurrent = new G4LogicalVolume(aTubs, G4Material::GetMaterial(fHorn1InnerCondMat), nameStr);
     G4ThreeVector posTmp; posTmp[0] = 0.; posTmp[1] = 0.;
     posTmp[2] = -1.0*(plHUpst->fParams[2])/2. + zOffsetDrawingUpstrEdge + length/2. + 1.0*mm; // extra space..
     
     std::cerr << " Placing section " << nameStr << " at z = " << posTmp[2] << " radii " 
               << rTmp1 << " , " <<  rTmp2  << " length " << length << std::endl;			      
     new G4PVPlacement((G4RotationMatrix *) 0, posTmp, pCurrent, nameStr + std::string("_P"), 
                        vUpst->GetLogicalVolume(), false, 1, fCheckVolumeOverLapWC);	
   
   }
   // Now place the first support ring, and the spider hang
   const double lengthHangerRing = fHorn1LongRescale*0.750*in;
   std::cerr << " First Spider Hanger is in Horn1Upstr section " << std::endl;
   
   G4String nameStrFirstHanger("Horn1UpstrSpiderHanger");
   const double zPosCenterMotherVolume = -1.0*(plHUpst->fParams[2])/2.  + 2.436*in + 0.5*mm + 
                                         19.347*in*fHorn1LongRescale + lengthHangerRing/2. ;  // Drawing 363093 and  363097			   
   const double zPosUpstrDrawingCoord = 19.347*in*fHorn1LongRescale; 			   
   
   this->Horn1InstallSpiderHanger(nameStrFirstHanger, zPosUpstrDrawingCoord, 
	                                    zPosCenterMotherVolume, vUpst );			       
   // Outer tube 
   const double zShiftDrawingDownstr = 2.436*in*fHorn1LongRescale; 
      // from now, a better orgin is the upstram point on mother Horn1PolyM1
   
   G4String nameStr("Horn1OutrTube");
   const double lengthOutT = (127.550 - 1.510)*in*fHorn1LongRescale - 1.0*mm;
   // displace 100 microns to avoid clash with spider hanger.  
   G4Tubs *aTubs = new G4Tubs(nameStr, fHorn1OuterTubeInnerRad + 0.1*mm, 
                                        fHorn1OuterTubeOuterRad + 0.1*mm, lengthOutT/2.   , 0., 360.0*deg);
   G4LogicalVolume *pCurrent = new G4LogicalVolume(aTubs, G4Material::GetMaterial(fHorn1AllCondMat), nameStr);
   G4ThreeVector posTmp; posTmp[0] = 0.; posTmp[1] = 0.;
   const double zOffOut = 3.316*in*fHorn1LongRescale;
   posTmp[2] = -1.0*(plHUpst->fParams[2])/2. + zShiftDrawingDownstr + zOffOut + lengthOutT/2. + 0.25*mm;			      
   std::cerr << " Installing Outer tube sptream at " << posTmp[2] << " lengthOutT " << lengthOutT << std::endl;
   new G4PVPlacement((G4RotationMatrix *) 0, posTmp, pCurrent, nameStr + std::string("_P"), 
                        vUpst->GetLogicalVolume(), false, 1, fCheckVolumeOverLapWC);
				
   // Outer Tube Upstream flange. See drawing  363094
   G4String nameStrOutFlUpstr("Horn1UpstrOutrTubeFlange");
   const double lengthOutFlUpstr = 1.0*in*fHorn1LongRescale; //Not cleanly shown on drawing 363094 
   const double rTmpOutFlUpstrInner = fHorn1OuterTubeOuterRad + 0.1*mm;
   const double rTmpOutFlUpstrOuter = rTmpOutFlUpstrInner + 2.5*in*fHorn1RadialRescale; // Still a guess.. Probably a bit oversized.  
   aTubs = new G4Tubs(nameStrOutFlUpstr,  rTmpOutFlUpstrInner, rTmpOutFlUpstrOuter, lengthOutFlUpstr/2.0, 0., 360.0*deg);
   pCurrent = new G4LogicalVolume(aTubs, G4Material::GetMaterial(fHorn1AllCondMat), nameStrOutFlUpstr);
   posTmp[0] = 0.; posTmp[1] = 0.;
   posTmp[2] = -1.0*(plHUpst->fParams[2])/2. + zShiftDrawingDownstr + zOffOut + lengthOutFlUpstr + 0.055*mm;
   new G4PVPlacement((G4RotationMatrix *) 0, posTmp, pCurrent, nameStrOutFlUpstr + std::string("_P"), 
                        vUpst->GetLogicalVolume(), false, 1, fCheckVolumeOverLapWC);
			//
   
   double lengthToTheNeck = (30.3150 - 21.088)*in*fHorn1LongRescale; // Drawing 363105 
   
   // Downstream of the neck, we install everything in Horn1PolyM1.. Simpler.. 
   
   // Let us call this the mid-section.. Historical notation.. It will install in the upstream section.. 
  //
  // Install the length of inner conductor, from downstream end of the target to Zdrawing 21.0888 inches 
  //
//  std::cerr << " ... Length to the neck " << lengthToTheNeck << std::endl;
  {
     int numSubSect = 4; 
     const double deltaZ = lengthToTheNeck/numSubSect;
     const double zOffStart = 21.088*in*fHorn1LongRescale + 0.025*mm;
//     std::cerr << " ...... delta z to 21.0888 " << deltaZ << std::endl;
     for (int iSub = 0; iSub != numSubSect; iSub++) {					      
       const double zzBegin = z21p088 + iSub*deltaZ;
       const double zzEnd = zzBegin + deltaZ;
       std::ostringstream nameStrStr; nameStrStr << "Horn1ToNeckPartM0SubSect" << iSub;
       G4String nameStr(nameStrStr.str());
       const double rMin1Eqn1 = fHorn1Equations[0].GetVal(zzBegin); // Equation 1 or 0
       const double rMin2Eqn1 = fHorn1Equations[0].GetVal(zzEnd);
       const double rMin1Eqn2 = fHorn1Equations[1].GetVal(zzBegin); // Equation 1 or 0
       const double rMin2Eqn2 = fHorn1Equations[1].GetVal(zzEnd);
       const double rMin1 = ((numSubSect - iSub -1)*rMin1Eqn1 + ((iSub+1)*rMin1Eqn2))/numSubSect;
       const double rMin2 = ((numSubSect - iSub -1)*rMin2Eqn1 + ((iSub+1)*rMin2Eqn2))/numSubSect;
       const double rMax1 = fHorn1Equations[5].GetVal(zzBegin) + fWaterLayerThickInHorns + 0.0025; 
       // Equation 6 (Drawing 8875.112-MD 363104)
       const double rMax2 = fHorn1Equations[5].GetVal(zzEnd) + fWaterLayerThickInHorns + 0.0025;
       const double lengthTmp = deltaZ - 0.050*mm;    
       G4Cons *aCons = new G4Cons(nameStr, rMin1, rMax1,rMin2, rMax2, lengthTmp/2., 0., 360.0*deg);
       G4LogicalVolume *pCurrent = new G4LogicalVolume(aCons, G4Material::GetMaterial(fHorn1InnerCondMat), nameStr);
       G4ThreeVector posTmp; posTmp[0] = 0.; posTmp[1] = 0.;
       posTmp[2] = -1.0*(plHUpst->fParams[2])/2. + zShiftDrawingDownstr + zOffStart + deltaZ/2. + iSub*deltaZ;
       std::cerr << " Installing mid section Horn1, length " << lengthTmp << " at Z = " << posTmp[2] 
                 << " Rads " << rMin1 << " , " << rMin2 << " max " << rMax1 << " " << rMax2 << std::endl;
       G4PVPlacement *vSub = new G4PVPlacement((G4RotationMatrix *) 0, posTmp, pCurrent, nameStr + std::string("_P"), 
                        vUpst->GetLogicalVolume(), false, 1, (fCheckVolumeOverLapWC && doCheckOverlapNoG4ConsBug));	
			
      if (fWaterLayerThickInHorns	> 0.002*mm) {
       std::ostringstream nameStrStr; nameStrStr << "Horn1ToNeckPartM0SubSect" << iSub << "Water";
       G4String nameStr(nameStrStr.str());
       G4Cons *aCons = new G4Cons(nameStr, rMax1 - fWaterLayerThickInHorns, rMax1-0.001*mm,
                                         rMax2 - fWaterLayerThickInHorns, rMax2-0.001*mm,
	                              (lengthTmp - 0.0075*mm)/2., 0., 360.0*deg);
       G4LogicalVolume *pCurrent = new G4LogicalVolume(aCons, G4Material::GetMaterial(std::string("Water")), nameStr);
       G4ThreeVector posTmp; posTmp[0] = 0.; posTmp[1] = 0.; posTmp[2] =0.;			      
       new G4PVPlacement((G4RotationMatrix *) 0, posTmp, pCurrent, nameStr + std::string("_P"), 
                        vSub->GetLogicalVolume(), false, 1, (fCheckVolumeOverLapWC && doCheckOverlapNoG4ConsBug));	
      }
    } // of the number of subsections in the upstream part of the neck region (zDrawing = 21.0888 inches) 
  }
    // The first weld for this section. 
   {
     G4String nameStr("Horn1UpstrSubSect1Weld0");
     G4ThreeVector posTmp; posTmp[0] = 0.; posTmp[1] = 0.;
     double length = 24.0*mm; //Cover two real sections... 
     posTmp[2] = -1.0*(plHUpst->fParams[2])/2. + z21p088 + length/2 + zShiftDrawingDownstr; // with respecto the upstr edge of Horn1TopLevelDownstr
     double rTmp1 = fHorn1Equations[5].GetVal(z21p088 - length - 1.0*mm) 
                         + 0.015*mm + fWaterLayerThickInHorns;
        // place it a little more detached..The radius is estimated on the upstream side, biggest radius.
     double rTmp2 = rTmp1 + 1.8*mm; //
     G4Tubs *aTubs = new G4Tubs(nameStr, rTmp1, rTmp2, length/2.   , 0., 360.0*deg);
     std::cerr << " Installing the weld   " << nameStr << " at Z " << posTmp[2] << std::endl;
     G4LogicalVolume *pCurrent = new G4LogicalVolume(aTubs, G4Material::GetMaterial(fHorn1InnerCondMat), nameStr);
     new G4PVPlacement((G4RotationMatrix *) 0, posTmp, pCurrent, nameStr + std::string("_P"), 
                        vUpst->GetLogicalVolume(), false, 1, fCheckVolumeOverLapWC);	
   }
   // 
   // Now the dowstream section. We no longer create the mother volume for it. We will install it directly in 
   // Horn1PolyM1.  				
   //
   //
   //
   // Now, the neck. Just a tube 
   //
   {
     G4String nameStr("Horn1Neck");
     const double zNeckDrawing = fHorn1LongRescale*(30.3150)*in; //start of the neck.. 
     double rTmp1 = fHorn1RadialRescale*(0.709*in/2.); // Drawing 8875.112-MD 363105
     double rTmp2 = fHorn1RadialRescale*(1.063*in/2.) + fWaterLayerThickInHorns + 0.025*mm; 
      // Drawing 8875.112-MD 363105
     fHorn1NeckInnerRadius = rTmp1; // For use in computing the magnetic field 
//     fHorn1NeckOuterRadius = rTmp2; // For use in computing the magnetic field 
// Bug fix, September 2014 : there are no skin depth effect in water!... 
     fHorn1NeckOuterRadius = rTmp2 - fWaterLayerThickInHorns - 0.025*mm; // For use in computing the magnetic field 
     const double length = fHorn1LongRescale*1.5680*in - 0.050*mm; // last term to absord 
        // small shifts in the upstream part.. 
     G4Tubs *aTubs = new G4Tubs(nameStr, rTmp1, rTmp2, 
	                           length/2.   , 0., 360.0*deg);
     G4LogicalVolume *pCurrent = new G4LogicalVolume(aTubs, G4Material::GetMaterial(fHorn1InnerCondMat), nameStr);
     G4ThreeVector posTmp; posTmp[0] = 0.; posTmp[1] = 0.;
     posTmp[2] = -1.0*(plHUpst->fParams[2])/2. + zNeckDrawing  + zShiftDrawingDownstr + length/2. + 0.025*mm;
     			      
     G4PVPlacement* vSub = new G4PVPlacement((G4RotationMatrix *) 0, posTmp, pCurrent, nameStr + std::string("_P"), 
                        mother->GetLogicalVolume(), false, 1, fCheckVolumeOverLapWC);
     if (fWaterLayerThickInHorns > 0.002*mm) {
       G4String nameStrW(nameStr); nameStrW += G4String("Water");
       G4Tubs *aTubsW = new G4Tubs(nameStrW, rTmp2-fWaterLayerThickInHorns-0.012*mm, rTmp2-0.012*mm, 
	                           length/2.   , 0., 360.0*deg);
       G4LogicalVolume *pCurrentW = new G4LogicalVolume(aTubsW, 
                             G4Material::GetMaterial(std::string("Water")), nameStrW);
       G4ThreeVector posTmp; posTmp[0] = 0.; posTmp[1] = 0.; posTmp[2] =0.;			      
       new G4PVPlacement((G4RotationMatrix *) 0, posTmp, pCurrentW, nameStrW + std::string("_P"), 
                        vSub->GetLogicalVolume(), false, 1, fCheckVolumeOverLapWC);	
      }
   }				
    // The downstream part of the real section that has the neck.  
   {
     const double zStartDrawing =  fHorn1LongRescale*31.8827*in;
     const double zEndDrawing = fHorn1LongRescale*(41.0776)*in;
     fHorn1ZDEndNeckRegion = zEndDrawing;
     int numSubSect = GetNumberOfInnerHornSubSections(3, zStartDrawing, 
                                                      zEndDrawing, 10); // These Z position are from the start of the inner conductor.   
     const double deltaZ = (zEndDrawing - zStartDrawing)/numSubSect;
     for (int iSub = 0; iSub != numSubSect; iSub++) {					      
       const double zzBegin = zStartDrawing + iSub*deltaZ;
       const double zzEnd = zzBegin + deltaZ;
       std::ostringstream nameStrStr; nameStrStr << "Horn1DownstrPart1SubSect" << iSub;
       G4String nameStr(nameStrStr.str());
       double rMin1 = fHorn1Equations[3].GetVal(zzBegin); 
       double rMin2 = fHorn1Equations[3].GetVal(zzEnd);
       double rMax1 = fHorn1Equations[7].GetVal(zzBegin) + fWaterLayerThickInHorns + 0.0025; 
                 // Equation 6 (Drawing 8875.112-MD 363104)
       double rMax2 = fHorn1Equations[7].GetVal(zzEnd) + fWaterLayerThickInHorns + 0.0025;     
       G4Cons *aCons = new G4Cons(nameStr, rMin1, rMax1,rMin2, rMax2,
	                              (deltaZ - 0.005*mm)/2., 0., 360.0*deg);
       G4LogicalVolume *pCurrent = new G4LogicalVolume(aCons, G4Material::GetMaterial(fHorn1InnerCondMat), nameStr);
       G4ThreeVector posTmp; posTmp[0] = 0.; posTmp[1] = 0.;
       posTmp[2] = -1.0*(plHUpst->fParams[2])/2. + zzBegin   + zShiftDrawingDownstr + deltaZ/2.;			      
       G4PVPlacement *vSub = new G4PVPlacement((G4RotationMatrix *) 0, posTmp, pCurrent, nameStr + std::string("_P"), 
                        mother->GetLogicalVolume(), false, 1, (fCheckVolumeOverLapWC && doCheckOverlapNoG4ConsBug));	
			
      if (fWaterLayerThickInHorns > 0.002*mm) {
       std::ostringstream nameStrStr; nameStrStr << "Horn1DownstrPart1SubSect" << iSub << "Water";
       G4String nameStr(nameStrStr.str());
       G4Cons *aCons = new G4Cons(nameStr, rMax1 - fWaterLayerThickInHorns, rMax1-0.001*mm,
                                         rMax2 - fWaterLayerThickInHorns, rMax2-0.001*mm,
	                              (deltaZ - 0.0075*mm)/2., 0., 360.0*deg);
       G4LogicalVolume *pCurrent = new G4LogicalVolume(aCons, G4Material::GetMaterial(std::string("Water")), nameStr);
       G4ThreeVector posTmp; posTmp[0] = 0.; posTmp[1] = 0.; posTmp[2] =0.;			      
       new G4PVPlacement((G4RotationMatrix *) 0, posTmp, pCurrent, nameStr + std::string("_P"), 
                        vSub->GetLogicalVolume(), false, 1, (fCheckVolumeOverLapWC && doCheckOverlapNoG4ConsBug));	
      }
    } // of the number of subsection to the neck
    // The weld at the end  
   {
     G4String nameStr("Horn1DownstrPart1Weld1");
     const double zWW = fHorn1LongRescale*(41.0776)*in;; 
      const double length = 24.0*mm; //Cover two real sections... 
     const double rTmp1 = fHorn1Equations[7].GetVal(zWW + length) + 0.150*mm + fWaterLayerThickInHorns;
        // place it a little more detached..Also, the weld is on top of the layer of water.. Oh well.. 
      const double rTmp2 = rTmp1 + 1.8*mm; // 
     G4Tubs *aTubs = new G4Tubs(nameStr, rTmp1, rTmp2, 
	                           length/2.   , 0., 360.0*deg);
     G4LogicalVolume *pCurrent = new G4LogicalVolume(aTubs, G4Material::GetMaterial(fHorn1InnerCondMat), nameStr);
     G4ThreeVector posTmp; posTmp[0] = 0.; posTmp[1] = 0.;
     posTmp[2] =  -1.0*(plHUpst->fParams[2])/2. + zWW  + zShiftDrawingDownstr + length/2.;			      
     new G4PVPlacement((G4RotationMatrix *) 0, posTmp, pCurrent, nameStr + std::string("_P"), 
                        mother->GetLogicalVolume(), false, 1, fCheckVolumeOverLapWC);	
   }
  } // The downstream part horn1, starting downstream of the real section that has the neck
  // More Inner conductors, covering the drawings 8875.112-MD 363105 through 363109 included.
  // Radial equation 5 and 8 (indices 4 and 7 in our arrays) 
  // From ZDrawing 41.0576 to 117.126
  {
     const double zStartDrawing =  fHorn1LongRescale*41.108*in;
     const double zEndDrawing = fHorn1LongRescale*117.126*in;
     fHorn1ZEndIC = zEndDrawing; // For use in the Magnetic field class. 
     int numSubSect = GetNumberOfInnerHornSubSections(4, zStartDrawing, 
                                                      zEndDrawing, 10); // These Z position are from the start of the inner conductor.   
     const double deltaZ = (zEndDrawing - zStartDrawing)/numSubSect;
//     std::cerr << " Number of subsection for the downstream half of Horn1 " << numSubSect 
//                 << " deltaz " << deltaZ << std::endl;
     for (int iSub = 0; iSub != numSubSect; iSub++) {					      
       const double zzBegin = zStartDrawing + iSub*deltaZ;
       const double zzEnd = zzBegin + deltaZ;
       std::ostringstream nameStrStr; nameStrStr << "Horn1DownstrPart1SubSect" << iSub;
       G4String nameStr(nameStrStr.str());
       const double rMin1 = fHorn1Equations[4].GetVal(zzBegin); // Equation 1
       const double rMin2 = fHorn1Equations[4].GetVal(zzEnd);
       const double rMax1 = fHorn1Equations[7].GetVal(zzBegin) + fWaterLayerThickInHorns + 0.0025; 
          // Equation 6 (Drawing 8875.112-MD 363104)
       const double rMax2 = fHorn1Equations[7].GetVal(zzEnd) + fWaterLayerThickInHorns + 0.0025;     
       G4Cons *aCons = new G4Cons(nameStr, rMin1, rMax1,rMin2, rMax2,
	                              (deltaZ - 0.005*mm)/2., 0., 360.0*deg);
       G4LogicalVolume *pCurrent = new G4LogicalVolume(aCons, G4Material::GetMaterial(fHorn1InnerCondMat), nameStr);
       G4ThreeVector posTmp; posTmp[0] = 0.; posTmp[1] = 0.;
       posTmp[2] = -1.0*(plHUpst->fParams[2])/2. + zzBegin  + zShiftDrawingDownstr + deltaZ/2.;			      
       G4PVPlacement *vSub = new G4PVPlacement((G4RotationMatrix *) 0, posTmp, pCurrent, nameStr + std::string("_P"), 
                        mother->GetLogicalVolume(), false, 1, (fCheckVolumeOverLapWC && doCheckOverlapNoG4ConsBug));	
			
      if (fWaterLayerThickInHorns > 0.002*mm) {
       std::ostringstream nameStrStr; nameStrStr << "Horn1DownstrPart1SubSect" << iSub << "Water";
       G4String nameStr(nameStrStr.str());
       G4Cons *aCons = new G4Cons(nameStr, rMax1 - fWaterLayerThickInHorns, rMax1-0.001*mm,
                                         rMax2 - fWaterLayerThickInHorns, rMax2-0.001*mm,
	                              (deltaZ - 0.0075*mm)/2., 0., 360.0*deg);
       G4LogicalVolume *pCurrent = new G4LogicalVolume(aCons, G4Material::GetMaterial(std::string("Water")), nameStr);
       G4ThreeVector posTmp; posTmp[0] = 0.; posTmp[1] = 0.; posTmp[2] =0.;			      
       new G4PVPlacement((G4RotationMatrix *) 0, posTmp, pCurrent, nameStr + std::string("_P"), 
                        vSub->GetLogicalVolume(), false, 1, (fCheckVolumeOverLapWC && doCheckOverlapNoG4ConsBug));	
      }
    } // of the number of subsection to the neck 
   {
     // Now the Hangers. (two of them.. ) 
     {
       G4String nameStrFirstHanger("Horn1DownstrSecondSpiderHanger");
       double zLocDrawing = zStartDrawing + fHorn1LongRescale*1.416*in;
       double zLocPosM =  -1.0*(plHUpst->fParams[2])/2. + zLocDrawing + zShiftDrawingDownstr + 0.375*in*fHorn1LongRescale; // with respect to the center of 
       // of the mother volume. 
       this->Horn1InstallSpiderHanger( nameStrFirstHanger, zLocDrawing, zLocPosM, mother); 
       
       G4String nameStrSecondHanger("Horn1DownstrThirdSpiderHanger");
       zLocDrawing = fHorn1LongRescale*(80.9951 + 1.791)*in;
//       zLocPosM =   -1.0*(plHUpst->fParams[2])/2. + -1.0*(plHUpst->fParams[2])/2. + zLocDrawing + zShiftDrawingDownstr + 0.375*in*fHorn1LongRescale;
// Typo, unveiled looking at the HEPRep representation, by Laura F., Aug 4-5 2015. 
       zLocPosM =   -1.0*(plHUpst->fParams[2])/2. + zLocDrawing + zShiftDrawingDownstr + 0.375*in*fHorn1LongRescale;
       this->Horn1InstallSpiderHanger( nameStrSecondHanger, zLocDrawing, zLocPosM, mother); 
     }
     // now a few welds.. 
     std::vector<double> zLocWelds(4,0.); // Drawing coordinate system
     zLocWelds[0] = fHorn1LongRescale*61.0464*in;
     zLocWelds[1] = fHorn1LongRescale*81.0151*in;
     zLocWelds[2] = fHorn1LongRescale*100.9839*in;
     zLocWelds[3] = fHorn1LongRescale*116.5*in; // Cheat a bit, place it upstream to make sure it does not overlap with the end
     // April 2 .. Zeongtae notice this cheat, it manifest itself as a visible gap of a bout 1/2 inch in Z 
     // Let us fix this by re-adjusting the position of this weld, which, after checking the end and 
     // beginning of the sub section number 5 and flange below, we now have: 
     zLocWelds[3] = fHorn1LongRescale*117.1126*in - 12.0*mm; 
     // final adjustment to avoid collision with the flange.. Wehereby substract 1/2 of the length., + 
     for (size_t iW=0; iW !=zLocWelds.size(); iW++) { 
       std::ostringstream nameStrStr; nameStrStr << "Horn1DownstrPart1Weld" << iW+2;
       G4String nameStr(nameStrStr.str());
       const double length = 24.0*mm; //Cover two real sections... 
       const double zW = zLocWelds[iW];   
       double rTmp1 = fHorn1Equations[7].GetVal(zW + length) + 0.015*mm + fWaterLayerThickInHorns;
       // To make it a bit nice on fancy plots. 
       if (iW == 3) rTmp1 += 0.150*mm; // To be safe at the downstream end. 
       const double rTmp2 = rTmp1 + 1.8*mm; // 
       G4Tubs *aTubs = new G4Tubs(nameStr, rTmp1, rTmp2, 
	                           length/2.   , 0., 360.0*deg);
       std::cerr << " Horn1, Weld " << iW  << " volume name " << nameStr << " rTmp1 " 
                 << rTmp1 << " rTmp2 " << rTmp2 << std::endl;			   
       G4LogicalVolume *pCurrent = new G4LogicalVolume(aTubs, G4Material::GetMaterial(fHorn1InnerCondMat), nameStr);
       G4ThreeVector posTmp; posTmp[0] = 0.; posTmp[1] = 0.;
       posTmp[2] =  -1.0*(plHUpst->fParams[2])/2. + zW + zShiftDrawingDownstr + length/2.;			      
       new G4PVPlacement((G4RotationMatrix *) 0, posTmp, pCurrent, nameStr + std::string("_P"), 
                        mother->GetLogicalVolume(), false, 1, fCheckVolumeOverLapWC);	
     }
   }
    {
   //Flange for the Inner Downstream, drawing 8875-112 363096 .. Two tubes
       // Upstream part 
       G4String nameStr("Horn1InnerDownstrFlangePart0");
       const double rTmp1 = fHorn1RadialRescale*(7.750*in/2.0);
       const double rTmp2 = fHorn1RadialRescale*(8.50*in/2.0);; // 
       const double length = fHorn1LongRescale*(12.244 - 1.10)*in - 12.5*mm; 
       // Subtract the 1/2 the length weld to avoid collision with the Horn1DownstrPart1Weld
       G4Tubs *aTubs = new G4Tubs(nameStr, rTmp1, rTmp2, length/2.   , 0., 360.0*deg);
       G4LogicalVolume *pCurrent = new G4LogicalVolume(aTubs, G4Material::GetMaterial(fHorn1InnerCondMat), nameStr);
       G4ThreeVector posTmp; posTmp[0] = 0.; posTmp[1] = 0.;
       const double zDrawing = fHorn1LongRescale*(117.1126*in) + 12.5*mm; // small shift to handle collisions 
       posTmp[2] = -1.0*(plHUpst->fParams[2])/2. + zDrawing + zShiftDrawingDownstr + length/2.;			      
       new G4PVPlacement((G4RotationMatrix *) 0, posTmp, pCurrent, nameStr + std::string("_P"), 
                        mother->GetLogicalVolume(), false, 1, fCheckVolumeOverLapWC);	
      }
     {
   //Flange per-se drawing 8875-112 363096 ..
       G4String nameStr("Horn1InnerDownstrFlangePart1");
       const double rTmp1 = fHorn1RadialRescale*7.750*in/2.0 + 1.0*mm;
       const double rTmp2 = fHorn1RadialRescale*11.271*in/2.0 + 1.0*mm; // 
       const double length = fHorn1LongRescale*(1.25)*in; // Add a bit for the connectors.
       G4Tubs *aTubs = new G4Tubs(nameStr, rTmp1, rTmp2, length/2.   , 0., 360.0*deg);
       G4LogicalVolume *pCurrent = new G4LogicalVolume(aTubs, G4Material::GetMaterial(fHorn1InnerCondMat), nameStr);
       G4ThreeVector posTmp; posTmp[0] = 0.; posTmp[1] = 0.;
       const double zDrawing = fHorn1LongRescale*117.1126*in + fHorn1LongRescale*((12.244 - 1.10)*in + 0.5*mm); 
       posTmp[2] =  -1.0*(plHUpst->fParams[2])/2. + zDrawing + zShiftDrawingDownstr + length/2.;			      
       new G4PVPlacement((G4RotationMatrix *) 0, posTmp, pCurrent, nameStr + std::string("_P"), 
                        mother->GetLogicalVolume(), false, 1, fCheckVolumeOverLapWC);	
      }
   
   
  }  // The downstream part of the real section that has the neck. 
  
  // The outer flange (downstream connector and bulk heads) Just a relatively thick tube. 
   {
       G4String nameStr("Horn1OuterTubeDowsntreamFlanges");
       const double rTmp1 = fHorn1OuterTubeOuterRad + 2.0*mm;
       const double rTmp2 = 23.5*in/2.; // 
       const double length = 3.0*in; 
       const double zDrawing =  (117.1126 + 6.0)*in*fHorn1LongRescale; // 6" is still aproximate
       G4Tubs *aTubs = new G4Tubs(nameStr, rTmp1, rTmp2, length/2.   , 0., 360.0*deg);
       G4LogicalVolume *pCurrent = new G4LogicalVolume(aTubs, G4Material::GetMaterial(fHorn1AllCondMat), nameStr);
       G4ThreeVector posTmp; posTmp[0] = 0.; posTmp[1] = 0.; 
       posTmp[2] =-1.0*(plHUpst->fParams[2])/2. + zDrawing + zShiftDrawingDownstr + length/2.;	;
       new G4PVPlacement((G4RotationMatrix *) 0, posTmp, pCurrent, nameStr + std::string("_P"), 
                        mother->GetLogicalVolume(), false, 1, fCheckVolumeOverLapWC);	
  }
 
  
}
//
// Simple Horn1, based on a Polycone, for 1rst stage optimization of Horn1 September 2014. 
//
void LBNEVolumePlacements::UpdateParamsForHorn1MotherPoly() {
 //
 // Convert the array of 3-vector to the fMotherHorn1AllLengths, AllRads
 //
 
 fMotherHorn1AllLengths.clear();
 fMotherHorn1AllRads.clear();
 if (fHorn1PolyListRinThickZVects.size() != static_cast<size_t>(fUseHorn1PolyNumInnerPts)) {
   G4Exception("LBNEVolumePlacements::UpdateParamsForHorn1MotherPoly", 
              " ", FatalErrorInArgument, "Inconsistency in sizing Hor1 Polycone "); 
 }
 const double epsil = 0.050*CLHEP::mm;
 const double thickInnerAtZStart = fHorn1PolyListRinThickZVects[0][1];
 //
 // This "fMotherHornsAll" Lengths/Radiis is used to defined  
 // The first point in these arrays is located on the external surface of the outer conductor, most upstream point
 // We set the point to be epsil away from the physical conductor. We add the thickness of the innerconductor 
 // to avoid volume overlap when we will define the IC, and the water layer.  This is clearly unphysical, but avoids 
 // the complexity of having to define more volumes. 
 // Note the water layer thickness is assumed to be uniform across the length of the device. Clearly wrong...
 // This is a more serious approximation...
 //
 const double rOut = fHorn1PolyOuterRadius +  2.5*CLHEP::cm + epsil + thickInnerAtZStart + fWaterLayerThickInHorns;
 fHorn1OuterTubeOuterRad = rOut;
 fMotherHorn1AllRads.push_back(rOut);
 fMotherHorn1AllLengths.push_back(0.);
 for(size_t k=0; k != fHorn1PolyListRinThickZVects.size(); k++) {
    const double r =  fHorn1PolyListRinThickZVects[k][0] - epsil ;
    // Should be needed for k != 0, but easier this way.  The location of the IC will be off by epsil, 
    // no physics inplications..
    const double z =  fHorn1PolyListRinThickZVects[k][2] + epsil;
    fMotherHorn1AllLengths.push_back(z);
    fMotherHorn1AllRads.push_back(r);
  }
  if (std::abs(fHorn1PolyListRinThickZVects[0][2]) > 1.0e-10) {
   G4Exception("LBNEVolumePlacements::UpdateParamsForHorn1MotherPoly", 
              " ", FatalErrorInArgument, " The first point must be at Z =0., for consistency...  "); 
  }
  //
  // Now the outer...extended a bit (kind of arbitrary at this point in time.. ) 
  // 
  const double zLast = fHorn1PolyListRinThickZVects[fHorn1PolyListRinThickZVects.size()-1][2] + 2.0*epsil;
  fMotherHorn1AllLengths.push_back(zLast);
  fMotherHorn1AllRads.push_back(rOut);
  fHorn1Length = zLast + 1.0*CLHEP::mm;
  std::cerr << " LBNEVolumePlacements::UpdateParamsForHorn1MotherPoly, total length of Horn1 " << 
            zLast << " Outer Radius " << rOut << std::endl; 
}
//
// Generalization for multiple simple horns, ranging from 0 to 4. 
//
void LBNEVolumePlacements::UpdateParamsForHornMotherPolyNum(size_t iH) {
 //
 // Convert the array of 3-vector to the fMotherHorn1AllLengths, AllRads
 //
 if (fMotherHornsAllLengths.size() != static_cast<size_t>(fUseNumberOfHornsPoly)) {
   G4Exception("LBNEVolumePlacements::UpdateParamsForHornsMotherPoly", 
              " ", FatalErrorInArgument, "Inconsistency in the number of simple Polycone Horns "); 
 }
 if ((iH >= fMotherHornsAllLengths.size()) || (iH >= fMotherHornsAllRads.size())) {
   G4Exception("LBNEVolumePlacements::UpdateParamsForHornsMotherPoly", 
              " ", FatalErrorInArgument, "Inconsistency in indexing simple Polycone Horns number"); 
 }
 fMotherHornsAllLengths[iH].clear();
 fMotherHornsAllRads[iH].clear();
 
 if (fHornsPolyListRinThickZVects[iH].size() != static_cast<size_t>(fUseHornsPolyNumInnerPts[iH])) {
   std::ostringstream message; message << " Inconsistency in sizing Horn Polycone " << iH;
   std::string messStr(message.str());
   G4Exception("LBNEVolumePlacements::UpdateParamsForHornsMotherPoly", 
              " ", FatalErrorInArgument, messStr.c_str()); 
 }
 //
 // This "fMotherHornsAll" Lengths/Radiis is used to defined  
 // The first point in these arrays is located on the external surface of the outer conductor, most upstream point
 // We set the point to be epsil away from the physical conductor. We add the thickness of the innerconductor 
 // to avoid volume overlap when we will define the IC, and the water layer.  This is clearly unphysical, but avoids 
 // the complexity of having to define more volumes. 
 // Note the water layer thickness is assumed to be uniform across the length of the device. Clearly wrong...
 // This is a more serious approximation...
 //
 const double epsil = 0.050*CLHEP::mm;
 const double thickInnerAtZStart = fHornsPolyListRinThickZVects[iH][0][1];
 const double rOut = fHorn1PolyOuterRadius +  2.5*CLHEP::cm + epsil + thickInnerAtZStart + fWaterLayerThickInHorns;
 fHorn1OuterTubeOuterRad = rOut;
 fMotherHornsAllRads[iH].push_back(rOut);
 fMotherHornsAllLengths[iH].push_back(0.);
 for(size_t k=0; k != fHornsPolyListRinThickZVects[iH].size(); k++) {
    const double r =  fHornsPolyListRinThickZVects[iH][k][0] - epsil;
    const double z =  fHornsPolyListRinThickZVects[iH][k][2] + epsil;
    const double thick = fHornsPolyListRinThickZVects[iH][k][1];
    // Not the last point
    if (fPolyconeHornsAreParabolic[iH]) { 
      if(k+1!=fHorn1PolyListRinThickZVects.size()){
      // If the radius changes it could be a parabola
        if(fHornsPolyListRinThickZVects[iH][k][0]!=fHornsPolyListRinThickZVects[iH][k+1][0]){
          double a=(fHornsPolyListRinThickZVects[iH][k][2]-fHornsPolyListRinThickZVects[iH][k+1][2])/
	           (fHornsPolyListRinThickZVects[iH][k][0]*fHornsPolyListRinThickZVects[iH][k][0]-
		     fHornsPolyListRinThickZVects[iH][k+1][0]*fHornsPolyListRinThickZVects[iH][k+1][0]);
         // z=a*r^2+c  --> a=(z1-z2)/(r1^2-r2^2)
// Check for a flange ... a flange is a very rapid change in r over small change in z
//      if(std::abs(a)<1.e-4)continue;
         if(std::abs(a)<1.e-4){
          fMotherHornsAllLengths[iH].push_back(z);
          fMotherHornsAllRads[iH].push_back(r);
          fMotherHornsAllThick[iH].push_back(fHornsPolyListRinThickZVects[iH][k][1]);
         } else {
          double c= fHornsPolyListRinThickZVects[iH][k][2]
	            -a*fHornsPolyListRinThickZVects[iH][k][0]*fHornsPolyListRinThickZVects[iH][k][0];
      // 1 mm radial spacing?  Number of points
          int np=((int)std::abs(fHornsPolyListRinThickZVects[iH][k][0]-fHornsPolyListRinThickZVects[iH][k+1][0]))+1;
          double rstep=(fHornsPolyListRinThickZVects[iH][k][0]-fHornsPolyListRinThickZVects[iH][k+1][0])/(double)np;
      //      std::cout<<"HornsPoly Param "<<a<<" "<<c<<" "<<np<<" "<<rstep<<" "<<k<<std::endl; /* for debugging */
          for(int numr=0; numr<np; numr++){
	    double rad=fHornsPolyListRinThickZVects[iH][k][0]-numr*rstep;
	    double zl=a*(rad*rad)+c-epsil;
	    double rl = (rad>epsil) ? (rad-epsil) : rad;
	    fMotherHornsAllLengths[iH].push_back(zl);
	    fMotherHornsAllRads[iH].push_back(rl);
	    fMotherHornsAllThick[iH].push_back(fHornsPolyListRinThickZVects[iH][k][1]);
	    //	std::cout<<"HornsPoly "<<zl<<" "<<rl<<std::endl; /* for debugging */
          }
        }
      } else { // If no change in radius just a pipe.  Change z keep r fixed
          fMotherHornsAllLengths[iH].push_back(z);
          fMotherHornsAllRads[iH].push_back(r);
          fMotherHornsAllThick[iH].push_back(fHornsPolyListRinThickZVects[iH][k][1]);
        }
      }  else { // the last point
        fMotherHornsAllLengths[iH].push_back(z);
        fMotherHornsAllRads[iH].push_back(r);
        fMotherHornsAllThick[iH].push_back(fHornsPolyListRinThickZVects[iH][k][1]);
      }
    } else { // linear horns.. 
      fMotherHornsAllLengths[iH].push_back(z);
      fMotherHornsAllRads[iH].push_back(r);
      fMotherHornsAllThick[iH].push_back(thick);
    }
  } // on number of segments. 
  
   const G4ThreeVector dataRZT = fHornsPolyListRinThickZVects[iH][0];
   if (dataRZT[2] > 1.0e-10) {
     std::ostringstream message; message << " The first point must be at Z =0., for consistency.. Horn " << (iH +1);
     std::string messStr(message.str());
     G4Exception("LBNEVolumePlacements::UpdateParamsForHornMotherPoly", 
              " ", FatalErrorInArgument, messStr.c_str()); 
  }
  const double zLast = fHornsPolyListRinThickZVects[iH][fHornsPolyListRinThickZVects[iH].size()-1][2] + 2.0*epsil;
  fMotherHornsAllLengths[iH].push_back(zLast);
  fMotherHornsAllRads[iH].push_back(rOut);
  fHornsLength[iH] = zLast + 2.0*epsil;
  std::cerr << " LBNEVolumePlacements::UpdateParamsForHornMotherPoly, total length of Horn " << (iH + 1) << 
            " = " <<  zLast << std::endl;
  //
  // Check the consistency 
  //
  for (size_t iHH = 0; iHH != static_cast<size_t>(fUseNumberOfHornsPoly);  iHH++) {
//    std::cerr << " LBNEVolumePlacements::UpdateParamsForHornMotherPolyNum, checks, at Horn " << (iHH+1) 
//              << " ZStart " <<  fHornsPolyZStartPos[iHH] << std::endl;
    if (fHornsPolyZStartPos[iHH] < -5000.*CLHEP::m) continue; // Not declared yet. 
    if ((iHH != 0) && (fHornsPolyZStartPos[iHH-1] > fHornsPolyZStartPos[iHH-1])) {
        std::ostringstream mStrStr; mStrStr 
	<< " The Polycones Horns must be declared in sequential order along the beam axis, \n "
	<< " Upstream to downstream. Problem for Horn  " 
                                           << (iHH) << " to " << (iHH+1);
       std::string mStr(mStrStr.str()); 
           G4Exception("LBNEVolumePlacements::UpdateParamsForHornMotherPolyNum",
	               " ", FatalErrorInArgument, mStr.c_str());
   
    }
    double zCurr = fHornsPolyZStartPos[iHH] + fMotherHornsAllLengths[iHH][fMotherHornsAllLengths[iHH].size()-1] + 1.0*CLHEP::mm;
    bool badLength= false;
    if (iHH == static_cast<size_t>(fUseNumberOfHornsPoly-1)) {
      badLength = (zCurr > fDecayPipeLongPosition);
    } else { 
      badLength = ((zCurr + 1.0*CLHEP::mm) > fHornsPolyZStartPos[(iHH+1)]); 
    }
    if (badLength) {
       std::ostringstream mStrStr; mStrStr << " Likely longitudinal overlap for Horn  " 
                                           << (iHH+1) << " Z End of this horn " << zCurr/CLHEP::m << " meters" << std::endl  
					   << " zcurr " << zCurr << " ZStart  " << fHornsPolyZStartPos[iHH] ;
       std::string mStr(mStrStr.str()); 
           G4Exception("LBNEVolumePlacements::UpdateParamsForHornMotherPolyNum",
	               " ", FatalErrorInArgument, mStr.c_str());
    }
    const bool badOutRadius = (fHornsPolyOuterRadius[iH] > (fChaseWidthForLBNF - 152.4*CLHEP::mm));
    if (badOutRadius) {
    
       std::ostringstream mStrStr;
        mStrStr << "  Horn  " << (iHH+1) 
                << " will not fit easily into the Chase, outer radius too big, " << fHornsPolyOuterRadius[iH] << " meters";
       std::string mStr(mStrStr.str()); 
           G4Exception("LBNEVolumePlacements::UpdateParamsForHornMotherPolyNum",
	               " ", FatalErrorInArgument, mStr.c_str());
    
    }
  } 	    
  if (iH == 0) { // copy the parameters to the old (Sept. 2014 ) arrays for Horn1 
    fMotherHorn1AllLengths = fMotherHornsAllLengths[iH];
    fMotherHorn1AllRads = fMotherHornsAllRads[iH];
    fMotherHorn1AllThick = fMotherHornsAllThick[iH];
    fHorn1Length = fMotherHornsAllLengths[iH][fMotherHornsAllLengths[iH].size()-1] + 1.0*CLHEP::mm;
    std::cerr << " LBNEVolumePlacements::UpdateParamsForHornMotherPolyNum, setting Horn1 length to " << 
       fHorn1Length << std::endl;
  }
  this->DumpAllHornsPolyconeParameters();
}

void LBNEVolumePlacements::DumpAllHornsPolyconeParameters() {
  const double epsil = 0.050*CLHEP::mm;
  for (size_t iH=0; iH != fMotherHornsAllLengths.size(); iH++) {
    std::ostringstream aNStrStr; aNStrStr << "./AllHornsPolyconeParametersHorn_" << (iH+1) << ".txt"; 
    std::string aNStr(aNStrStr .str());
    std::ofstream fOut(aNStr.c_str());
    fOut << " ip Z Rin ROut " << std::endl;
    for (size_t k=0; k != fMotherHornsAllLengths[iH].size(); k++) {
      fOut << " " << k << " " << fMotherHornsAllLengths[iH][k] - epsil 
           << " " <<  fMotherHornsAllRads[iH][k] + epsil << " " 
	   << fMotherHornsAllRads[iH][k] + epsil + fMotherHornsAllThick[iH][k] << std::endl; // Not counting the water layer. 
    } 
    fOut.close();
  }
}
void LBNEVolumePlacements::PlaceFinalSimpleHorn1Poly(G4PVPlacement *mother) {
//
// Place the inner conductor. A G4Polycone, fitting inside the mother G4Polycone. 
//
//  const LBNEVolumePlacementData *plInfoM =
//     Find(G4String("PlaceFinalSimpleHorn1Poly"), G4String("Horn1PolyM1"), G4String("Create"));
//  std::cerr << " Entering  PlaceFinalSimpleHorn1Poly, length of mother volume " <<
//      plInfoM->fParams[2] << " Number of inner Pts " 
//                         << fUseHorn1PolyNumInnerPts << " check " << fHorn1PolyListRinThickZVects.size() << std::endl;  
  std::vector<double> innerRads(2*fUseHorn1PolyNumInnerPts, 0.);
  std::vector<double> innerZs(2*fUseHorn1PolyNumInnerPts, 0.);
  for (size_t k=0; k != static_cast<size_t>(fUseHorn1PolyNumInnerPts); k++) {
    innerRads[k] = fHorn1PolyListRinThickZVects[k][0];
    innerZs[k] = fHorn1PolyListRinThickZVects[k][2];
  }
  size_t kBack = fUseHorn1PolyNumInnerPts;
  for (int ki=fUseHorn1PolyNumInnerPts-1; ki != -1; ki--) {
    size_t kk = static_cast<size_t>(ki);
    innerRads[kBack] = fHorn1PolyListRinThickZVects[kk][0] + fHorn1PolyListRinThickZVects[kk][1] +
                       fWaterLayerThickInHorns;
    innerZs[kBack] = fHorn1PolyListRinThickZVects[kk][2];
    kBack++;
  }
//  std::cerr << " Dump of the inner Conductor Coords " << std::endl;
//  for (size_t k=0; k!= innerZs.size(); k++) {
//    std::cerr << " Pts " << k << " r " << innerRads[k] << " l " << innerZs[k] << std::endl; 
//  }
  std::vector<double> zz(innerZs);
  G4String vNameInner("Horn1PolyInnerC");
//
// Move the most upstream end and downstream inwards to avoid overlaps 
//
  double absZmax = -1.0e9;
  for (std::vector<double>::const_iterator il = zz.begin(); il != zz.end(); il++) {
    if (std::abs((*il)) > absZmax) absZmax = std::abs((*il));
  }
  for (std::vector<double>::iterator il = zz.begin(); il != zz.end(); il++) {
     *il -= absZmax/2.; 
    (*il) *= 0.9999; // to fit inside
  }   
  innerRads[fUseHorn1PolyNumInnerPts-1] -= 0.050*mm; // To fit inside.. 
  innerRads[fUseHorn1PolyNumInnerPts] -= 0.050*mm; // To fit inside.. 
  innerRads[0] -= 0.050*mm; // To fit inside.. 
  innerRads[2*fUseHorn1PolyNumInnerPts-1] -= 0.050*mm; // To fit inside.. 
//  std::cerr << " Dump of the inner Conductor Coords, after adjustment to fit inside " << std::endl;
//  for (size_t k=0; k!= zz.size(); k++) {
//    std::cerr << " Pts " << k << " r " << innerRads[k] << " l " << zz[k] << std::endl; 
//  }
  G4Polycone* aPCon = new G4Polycone(vNameInner, 0.*deg, 360.0*deg, static_cast<int>(zz.size()), 
	                                    &innerRads[0], &zz[0]);
  G4ThreeVector posTmp; posTmp[0] = 0.; posTmp[1] = 0.;   posTmp[2] = 0.;  
  G4LogicalVolume *pCurrent = new G4LogicalVolume(aPCon, 
                                                  G4Material::GetMaterial(std::string(fHorn1InnerCondMat)), vNameInner);
  G4PVPlacement* vInC =   new G4PVPlacement((G4RotationMatrix *) 0, 
                          posTmp, pCurrent, vNameInner + std::string("_P"), 
                        mother->GetLogicalVolume(), false, 1, fCheckVolumeOverLapWC);	      
  if (std::abs(fWaterLayerThickInHorns) > 0.00002*mm) {
    std::vector<double> zzW(zz);
//    for (std::vector<double>::iterator il = zzW.begin(); il != zzW.end(); il++) (*il) *= 0.9999; // to fit inside
    G4String vNameInnerW("Horn1PolyInnerCWaterL");
    std::vector<double> innerRadsW(innerRads);
    for (size_t kR=0; kR != static_cast<size_t>(fUseHorn1PolyNumInnerPts); kR++) {
      innerRadsW[kR] = fHorn1PolyListRinThickZVects[kR][0] + fHorn1PolyListRinThickZVects[kR][1] + 0.0025*mm ;
    }
    for (size_t kR=fUseHorn1PolyNumInnerPts; kR != 2*static_cast<size_t>(fUseHorn1PolyNumInnerPts); kR++) {
      innerRadsW[kR] -= 0.0025*mm;
    }
    innerRadsW[fUseHorn1PolyNumInnerPts-1] -= 0.050*mm; // To fit inside.. 
    innerRadsW[fUseHorn1PolyNumInnerPts] -= 0.050*mm; // To fit inside.. 
    innerRadsW[0] -= 0.050*mm; // To fit inside.. 
    innerRadsW[2*fUseHorn1PolyNumInnerPts-1] -= 0.050*mm; // To fit inside.. 
    G4Polycone* aPCon = new G4Polycone(vNameInnerW, 0.*deg, 360.0*deg, static_cast<int>(zzW.size()), 
	                                    &innerRadsW[0], &zzW[0]);
    G4ThreeVector posTmp; posTmp[0] = 0.; posTmp[1] = 0.;   posTmp[2] = 0.;  
    G4LogicalVolume *pCurrent = new G4LogicalVolume(aPCon, 
                                                  G4Material::GetMaterial(std::string("Water")), vNameInner);
    new G4PVPlacement((G4RotationMatrix *) 0, 
                          posTmp, pCurrent, vNameInnerW + std::string("_P"), 
                        vInC->GetLogicalVolume(), false, 1, fCheckVolumeOverLapWC);	      
  }
  //
  // Now the outer Tube
  //
  const double rOuterInner = fHorn1PolyOuterRadius - 0.250*25.4*mm - 0.1*mm;
  const double rOuterOuter = fHorn1PolyOuterRadius - 0.1*mm;
  const double lengthOT = fHorn1PolyListRinThickZVects[fUseHorn1PolyNumInnerPts-1][2] - 1.0*mm;
  G4String nameOT("Horn1OuterC");
  G4Tubs *aTubs = new G4Tubs(nameOT, rOuterInner, rOuterOuter, lengthOT/2., 0., 360.0*deg);
  G4LogicalVolume *pCurrentOT = new G4LogicalVolume(aTubs, G4Material::GetMaterial(fHorn1InnerCondMat), nameOT);
  new G4PVPlacement((G4RotationMatrix *) 0, 
                          posTmp, pCurrentOT, nameOT + std::string("_P"), 
                        mother->GetLogicalVolume(), false, 1, fCheckVolumeOverLapWC);	      
  
}
void LBNEVolumePlacements::PlaceFinalSimpleHornPolyNumber(size_t iH, G4PVPlacement *mother) {
//
// Place the inner conductor. A G4Polycone, fitting inside the mother G4Polycone, or the tube.  
//
  std::vector<double> innerRads(2*fUseHornsPolyNumInnerPts[iH], 0.);
  std::vector<double> innerZs(2*fUseHornsPolyNumInnerPts[iH], 0.);
  for (size_t k=0; k != static_cast<size_t>(fUseHornsPolyNumInnerPts[iH]); k++) {
    innerRads[k] = fHornsPolyListRinThickZVects[iH][k][0];
    innerZs[k] = fHornsPolyListRinThickZVects[iH][k][2];
  }
  size_t kBack = fUseHornsPolyNumInnerPts[iH];
  for (int ki=fUseHornsPolyNumInnerPts[iH]-1; ki != -1; ki--) {
    size_t kk = static_cast<size_t>(ki);
    innerRads[kBack] = fHornsPolyListRinThickZVects[iH][kk][0] + fHornsPolyListRinThickZVects[iH][kk][1] +
                       fWaterLayerThickInHorns;
    innerZs[kBack] = fHornsPolyListRinThickZVects[iH][kk][2];
    kBack++;
  }
//  std::cerr << " Dump of the inner Conductor Coords " << std::endl;
//  for (size_t k=0; k!= innerZs.size(); k++) {
//    std::cerr << " Pts " << k << " r " << innerRads[k] << " l " << innerZs[k] << std::endl; 
//  }
  std::vector<double> zz(innerZs);
  std::ostringstream vNameInnerStr; vNameInnerStr << "Horn" << (iH+1) << "PolyInnerC";
  G4String vNameInner(vNameInnerStr.str());
//
// Move the most upstream end and downstream inwards to avoid overlaps 
//
  double absZmax = -1.0e9;
  for (std::vector<double>::const_iterator il = zz.begin(); il != zz.end(); il++) {
    if (std::abs((*il)) > absZmax) absZmax = std::abs((*il));
  }
  for (std::vector<double>::iterator il = zz.begin(); il != zz.end(); il++) {
     *il -= absZmax/2.; 
    (*il) *= 0.9999; // to fit inside
  }   
  innerRads[fUseHornsPolyNumInnerPts[iH]-1] -= 0.050*mm; // To fit inside.. 
  innerRads[fUseHornsPolyNumInnerPts[iH]] -= 0.050*mm; // To fit inside.. 
  innerRads[0] -= 0.050*mm; // To fit inside.. 
  innerRads[2*fUseHornsPolyNumInnerPts[iH]-1] -= 0.050*mm; // To fit inside.. 
//  std::cerr << " Dump of the inner Conductor Coords, after adjustment to fit inside " << std::endl;
//  for (size_t k=0; k!= zz.size(); k++) {
//    std::cerr << " Pts " << k << " r " << innerRads[k] << " l " << zz[k] << std::endl; 
//  }
  G4Polycone* aPCon = new G4Polycone(vNameInner, 0.*deg, 360.0*deg, static_cast<int>(zz.size()), 
	                                    &innerRads[0], &zz[0]);
  G4ThreeVector posTmp; posTmp[0] = 0.; posTmp[1] = 0.;   posTmp[2] = 0.;  
  G4LogicalVolume *pCurrent = new G4LogicalVolume(aPCon, 
                                                  G4Material::GetMaterial(std::string(fHorn1InnerCondMat)), vNameInner);
  G4PVPlacement* vInC =   new G4PVPlacement((G4RotationMatrix *) 0, 
                          posTmp, pCurrent, vNameInner + std::string("_P"), 
                        mother->GetLogicalVolume(), false, 1, fCheckVolumeOverLapWC);	      
  if (std::abs(fWaterLayerThickInHorns) > 0.00002*mm) {
    std::vector<double> zzW(zz);
//    for (std::vector<double>::iterator il = zzW.begin(); il != zzW.end(); il++) (*il) *= 0.9999; // to fit inside
    std::ostringstream vNameInnerWStr; vNameInnerWStr << "Horn" << (iH+1) << "PolyInnerCWaterL";
    G4String vNameInnerW(vNameInnerWStr.str());
    std::vector<double> innerRadsW(innerRads);
    for (size_t kR=0; kR != static_cast<size_t>(fUseHornsPolyNumInnerPts[iH]); kR++) {
      innerRadsW[kR] = fHornsPolyListRinThickZVects[iH][kR][0] + fHornsPolyListRinThickZVects[iH][kR][1] + 0.0025*mm ;
    }
    for (size_t kR=fUseHornsPolyNumInnerPts[iH]; kR != 2*static_cast<size_t>(fUseHornsPolyNumInnerPts[iH]); kR++) {
      innerRadsW[kR] -= 0.0025*mm;
    }
    innerRadsW[fUseHornsPolyNumInnerPts[iH]-1] -= 0.050*mm; // To fit inside.. 
    innerRadsW[fUseHornsPolyNumInnerPts[iH]] -= 0.050*mm; // To fit inside.. 
    innerRadsW[0] -= 0.050*mm; // To fit inside.. 
    innerRadsW[2*fUseHornsPolyNumInnerPts[iH]-1] -= 0.050*mm; // To fit inside.. 
    G4Polycone* aPCon = new G4Polycone(vNameInnerW, 0.*deg, 360.0*deg, static_cast<int>(zzW.size()), 
	                                    &innerRadsW[0], &zzW[0]);
    G4ThreeVector posTmp; posTmp[0] = 0.; posTmp[1] = 0.;   posTmp[2] = 0.;  
    G4LogicalVolume *pCurrent = new G4LogicalVolume(aPCon, 
                                                  G4Material::GetMaterial(std::string("Water")), vNameInner);
    new G4PVPlacement((G4RotationMatrix *) 0, 
                          posTmp, pCurrent, vNameInnerW + std::string("_P"), 
                        vInC->GetLogicalVolume(), false, 1, fCheckVolumeOverLapWC);	      
  }
  //
  // Now the outer Tube
  //
  const double rOuterInner = fHornsPolyOuterRadius[iH] - 0.250*25.4*mm - 0.1*mm;
  const double rOuterOuter = fHornsPolyOuterRadius[iH] - 0.1*mm;
  const double lengthOT = fHornsPolyListRinThickZVects[iH][fUseHornsPolyNumInnerPts[iH]-1][2] - 1.0*mm;
  std::ostringstream nameOTStr; nameOTStr << "Horn" << (iH+1) << "OuterC";
  G4String nameOT(nameOTStr.str());
  G4Tubs *aTubs = new G4Tubs(nameOT, rOuterInner, rOuterOuter, lengthOT/2., 0., 360.0*deg);
  G4LogicalVolume *pCurrentOT = new G4LogicalVolume(aTubs, G4Material::GetMaterial(fHorn1InnerCondMat), nameOT);
  new G4PVPlacement((G4RotationMatrix *) 0, 
                          posTmp, pCurrentOT, nameOT + std::string("_P"), 
                        mother->GetLogicalVolume(), false, 1, fCheckVolumeOverLapWC);	      
  
}
