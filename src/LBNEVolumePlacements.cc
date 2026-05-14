//#include <fstream>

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
#include "G4EllipticalTube.hh" // Added for elliptical decay pipe -Pierce Weatherly 20210501
#include "G4Polycone.hh"
#include "G4Trap.hh"
#include "G4Cons.hh"
#include "G4Polycone.hh"
#include "G4GenericPolycone.hh"
#include "G4Torus.hh"
#include "G4Sphere.hh"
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
#include "G4Ellipsoid.hh"
#include "G4IntersectionSolid.hh"

#include "G4RunManager.hh"
#include "G4ExceptionSeverity.hh"

#include "G4VisExtent.hh"
#include "LBNEPlacementMessenger.hh"
#include "LBNESurveyor.hh"
#include "LBNERunManager.hh"

//---------------------------------------------------------------------------// 
// Handles the tricky volume placements 
//---------------------------------------------------------------------------// 
LBNEVolumePlacements *LBNEVolumePlacements::fInstance = 0;

LBNEVolumePlacements *LBNEVolumePlacements::Instance() {
  if (fInstance == 0) fInstance = new LBNEVolumePlacements;
  return fInstance;
}

LBNEVolumePlacements::LBNEVolumePlacements() {

   fCheckVolumeOverLapWC = true;
   fUse1p2MW = true; // We do make it true, August/September 2014.
   fUse1p2MWSmallTgt = true; // by default, we will use the short target.. Jan 2017  
   fUsePseudoNova = false;
   fConstructPlug = false;
   fConstructPlugInHorn1 = false;
   fRemoveDecayPipeSnout = false; // By default, we have the decay pipe snout, but 
                                  // if we optimize the Horn 1/2, then we may not have room for it. 
				  // We simplify our life by removing temporarely. See G4UI card of the same name. 
   fApplyDecayPipeMagneticField = false;
   fDecayPipeMagneticFieldScale = 1.0; // No units
   // These should not be here?
   fDistanceTrkPlanePreTarget = 0.0*CLHEP::cm; //cm 
   fDistanceTrkPlane1 = 2.0*CLHEP::cm; //cm  
   fDistanceTrkPlane2 = 2.0*CLHEP::cm; //cm 
   fDistanceTrkPlane3 = 2.0*CLHEP::cm; //cm 
   fDistanceTrkPlaneDecayPipe = 0.0*CLHEP::cm; //cm 

   fUseHorn1Polycone = false; // By default, we still use the NuMI Horn1 
                              // It's mother is now a Polycone, but the inner conductor 
			      // is still based on the set of equation froun in drawing 36309x 
			      // However, a simple polycone based Horn1 is available. 
			      // See wiki page for details 
			      // September 2014. 
   fUseHornsPolycone = false; //  
                              // August 2015, Extension to multiple simple horns. 
			      // Similar to Horn1Polycone. 
			      //
   fUseNumberOfHornsPoly = 0; // ditto 			       
   fHorn1RadiusBigEnough = false; // To fully contain (~ 1 m. long) the target.  October 2014: a rather stale command...
                                  // No longer recommended for use. 
   fUseRALTGTv1 = false;
   
   
   //
   // Ferbuary 2017:  Alberto would like to re-run the CDR Optim 2015 case.  We install a new switch, in principle, 
   // not needed, but to make sure we have the re-scale horn2 running..
   //
   fUseCDR2015Optimized = false;

   fArbitraryOffsetHystericalOne = 25.3*CLHEP::mm;
   const G4double in = 2.54*CLHEP::cm;
    // declaration of some constant which should not impact the physics at all, 
    // but are needed to build the G4 geometry. 
   fDecayPipeLength=203.7*CLHEP::m; // CDR, Vol 2 LBNE Doc Db 4317-v25
   fDecayPipeLengthCorrection = -1996*CLHEP::mm;  // Thic correction 
   // comes about the fact that the Hadron absorber had to be placed a bit recessed with respect to 
   // end of the decay pipe to avoid volume overlaps. The Hadron absorber is tilte by the beamline angle,
   // as it has be vertical for mechanical reasons. The value above for that correction has been obtained empirically 
   // by running geantino down the beam line. The shift makes sense, based on the height of the Hadron Absorber 
   // enclosure.
   fDecayPipeLength += fDecayPipeLengthCorrection;
   const double aRockLength = 2.0*(fDecayPipeLength + 160.*CLHEP::m ); 
      // Approximate.. 150 m. is for the target hall, Horn1 + horn2, and the Hadron absorber hall + muon alcove. 
   fLengthOfRockDownstr = 2.0*250.0*CLHEP::m; // to absorb muons.. 
   fTotalLength = aRockLength+fLengthOfRockDownstr;
   fDecayPipeRadius = 4.0*CLHEP::m/2.;
   fDecayPipeUpstrWindowThick = 1.3*CLHEP::mm; // After discussion with Alberto M., Sept 3 2013. Material is Berylium 
   fDecayPipeWallThick = 12.5*CLHEP::mm; // CDR, March 2012, Vol-2, p 3.130 
   fDecayPipeLongPosition = 22.2*CLHEP::m; // From the target, CDR-Vol2, March 2012, Decay pipe section, p. 3.130
   // The above will be overwritten in placing the DecayPipeHall, downstream of the decay pipe snout. 
   fDecayPipeGas = G4String("Helium");

   // Added for elliptical decay pipe by -Pierce Weatherly 20210501
   fUseEllipticalDecayPipe = false;
   fDecayPipeEllipticalDeviationXA = 0.*CLHEP::mm;
   fDecayPipeEllipticalDeviationYB = 0.*CLHEP::mm;
   fDecayPipeEllipseXA = -1.*CLHEP::mm; // Set Negative so that it can be fixed the first time it is encountered if not set by user.
   fDecayPipeEllipseYB = -1.*CLHEP::mm;

   fUseSegmentedDecayPipe = false;
   fNumberSegmentedDecayPipe = 3;
   fSegmentedDecayPipeLengths = fDecayPipeLength/fNumberSegmentedDecayPipe;             // was length_for_seg
   fOuterDecayPipeSegmentBuffer = 0.25*CLHEP::cm; // This is basically the default for most of the time.
   fDecayPipeSegment1_CentPosZ = -fSegmentedDecayPipeLengths;  // May need to use the set command
   fDecayPipeSegment2_CentPosZ = 0.*CLHEP::mm;  // May need to use the set command
   fDecayPipeSegment3_CentPosZ = fSegmentedDecayPipeLengths;  // May need to use the set command
   fOffsetSegmentedDecayPipes = false;
   fDecayPipeSegment1_XOffset = 0.*CLHEP::mm;
   fDecayPipeSegment1_YOffset = 0.*CLHEP::mm;
   fDecayPipeSegment2_XOffset = 0.*CLHEP::mm;
   fDecayPipeSegment2_YOffset = 0.*CLHEP::mm;
   fDecayPipeSegment3_XOffset = 0.*CLHEP::mm;
   fDecayPipeSegment3_YOffset = 0.*CLHEP::mm;
    
   fHorn1Length = 138.0*in; // Oversized.. Drawing 8875 - ME - 363093
   fHorn1DownstreamPlateLength = in*(0.00005); // To be defined later... 
		       // With respect to the center of the mother volume UpstreamTargetAssembly
		       // Obsolete, August 2014.. 
//
// Target The first quantity is the target length as far as the beam is concerned 
//  Can be changed vis G4UIMessenger command 
  fTargetSLengthGraphite = 953.8*CLHEP::mm; // Russian drawing 7589-00-00-00.  

  fTargetSLengthDownstrEnd = 0.964*in; // Doc db 6100. Consistent with Russian drawing. 
// 
// The following quantity can be changed via messenger command. 
// 
  fTargetLengthIntoHorn = fTargetSLengthGraphite - 350.*CLHEP::mm + fArbitraryOffsetHystericalOne; //  Integration drawing 8875.000-ME-363028
   //last number emprically set 
     // to have the first fin target at coord 0.3mm, to follow the convention. 
     // Related to the following quantity... 
     
  fTargetLengthOutsideHorn = 450.0*CLHEP::mm; // Default with 1.2 mW (to avoid overlap.. ) 
  fTargetMaterialName = G4String("Graphite");
  fTargetDensity =  1.78*CLHEP::g/CLHEP::cm3; // Assume density of POCO ZXF-5Q  graphite
  fTargetSpecificLambda = 85.8*CLHEP::g/CLHEP::cm2; // Specific nuclear interaction length (g/cm2) for graphite

  fUseRoundedTargetFins = (fUse1p2MW) ? true : false; // If need be, we "back implement" for the 700 kW option. 
  // No fTargetX0, Y0:  These would be surveyed point, part of the alignement 
  // realm, i.e. handled in the Surveyor class.
  fTargetFinHeight = 21.4*CLHEP::mm - 0.005*CLHEP::mm; // It includes half of the cooling tube, which will be inside the fins
    // Subract 200 microns such that the segments in the He containment tube. 
                             // Drawing 7589-01-50-02 
  // The round edges (grinded 
//  fTargetFinWidth = 6.4*CLHEP::mm;
  fTargetFinWidth = 7.4*CLHEP::mm; // 6.4 -> 7.4 Per discussion with Jim and Alberto, July 25 2013.
  fTargetFinWidthRequired =  fTargetFinWidth; // Used only for 1p2MW option..
  fTargetFinContainerWidth = fTargetFinWidth; // old behavior, prior to 1p2 MW upgrade. 
  fTargetFinLength = 20*CLHEP::mm; // 
   // We add the fin that span the Usptream target and downstream target part. 
  
 //  fTargetNumberFins = 47; //  LBNE Doc 6100.. But we have to compute it from the graphite target length 
  // Since fTargetSLengthGraphite can be changed..Use the same algorithm.. 
  fTargetZOffsetStart = 32.2*CLHEP::mm; // From Russian drawing 7589-00-00-00 
  fTargetUpstrUpstrMargin = 1.0*CLHEP::cm; // Perhaps one ought to extend it is Upstream vacuum flange thicker. 
  fTargetUpstrDwnstrMargin = 1.0*CLHEP::mm; 
  fTargetUpstrPlateMaterial = std::string("Aluminum");
  fTargetUpstrPlateHoleRadius = (35.0/2.)*CLHEP::mm;//From Russian drawing 7589-00-00-00
  fTargetUpstrPlateOuterRadius = (214./2.)*CLHEP::mm; //From Russian drawing 7589-00-00-00
  fTargetUpstrPlateThick = 18.4*CLHEP::mm; // From Russian drawing 7589-00-00-00
  fTargetCanMaterial = std::string("Aluminum");
  fTargetCanInnerRadius = (155./2.)*CLHEP::mm; // From Russian drawing 7589-00-00-00
  fTargetCanOuterRadius = fTargetCanInnerRadius + 6.6*CLHEP::mm;
  fTargetCanLength = 9.80*in; // read out from my scree from LBNE Doc 6100, page 1
  fTargetDownstrCanFlangeThick = 0.85*in;
  fTargetDownstrCanFlangeMaterial = std::string("Aluminum"); 
  fTargetDownstrCanFlangeInnerRadius = (155.0/2.)*CLHEP::mm;
  fTargetDownstrCanFlangeOuterRadius = 120.0*CLHEP::mm; // Approximate
  fThicknessWall = 0.5*CLHEP::mm;
//  fTargetDownstrCanFlangeThick = (3.0/8.0)*in; ??? mistake See above 
  fTargetFlangeMaterial = std::string("Steel316"); 
  fTargetFlangeInnerRadius =  15.8*CLHEP::mm; // Approximate... +- 0.5 mm 
  fTargetFlangeOuterRadius= (8.24/2.)*in;;
  fTargetFlangeThick = 25.*CLHEP::mm;
  fTargetCTubeMaterial = std::string("Titanium"); 
  fTargetCTubeOuterRadius = (3. + 0.2)*CLHEP::mm ; // Doc db 6100 
  fRALTargetRing = 10.*CLHEP::mm;
  fRALTargetRadius = 8.*CLHEP::mm;
  fTargetCTubeInnerRadius = 3.0*CLHEP::mm;
  fTargetCTubeUpstrLength = 9.621*in; // Length from the upstream bend to the fron the steel drawnstream flange  
  fTargetCTubeUpstrOffset = 2.32*in; // from the beam line tp to the center of the cooling tube. 
  fTargetCTubeUpstrRadCurve = 0.965*in;
  fTargetCTubeUpstrNumSegCurve = 12; // 30 degrees angles Should be good enough. 
  fTargetCTubeReturnHOffset = 0.1*in; // guess !!! barely at 3 sigma of the beam...
  fTargetCTubeReturnDownstrCutAngleStart = 0.35; 
  fTargetCTubeReturnDownstrCutAngleSize = M_PI - 2.0*fTargetCTubeReturnDownstrCutAngleStart;
  fTargetLengthOutsideExtra = 0.; // differ from zero only for the Pseudo Nova option. 
  // Above quantity obsolete, use a simple model for the downstream end of the Helium target return 
  // cooling pipe.   
  // We will model the bends in the cooling tube with a simple tubular section, of titanium, filled with water. 
  const double lEffCTubeReturnDownstr = 2.0*(0.6*in) + 15*CLHEP::mm;  // 1rst term is the bend, horizontal part, top & bottom. 
  const double vCTubeReturnDownstrTitanium = lEffCTubeReturnDownstr*M_PI*
     ( fTargetCTubeOuterRadius*fTargetCTubeOuterRadius - fTargetCTubeInnerRadius*fTargetCTubeInnerRadius);
  const double vCTubeReturnDownstrWater = lEffCTubeReturnDownstr*M_PI*
                                         fTargetCTubeInnerRadius*fTargetCTubeInnerRadius;
  fTargetCTubeReturnDownstrRadInner = 11.0*CLHEP::mm; // Rougly 14.5 - 3 - a bit, to make up the mass 
                                               // without increasing the thickness by too much
  fTargetCTubeReturnDownstrRadOuter = 14.25*CLHEP::mm;
  const double aSurfWedge = fTargetCTubeReturnDownstrRadOuter*fTargetCTubeReturnDownstrRadOuter - 
                          fTargetCTubeReturnDownstrRadInner*fTargetCTubeReturnDownstrRadInner;
  const double aWedgeRelSize = fTargetCTubeReturnDownstrCutAngleSize/(2.0*M_PI);
  fTargetCTubeReturnDownstrThickTitanium = 
      vCTubeReturnDownstrTitanium/(M_PI*aWedgeRelSize*aSurfWedge);
  fTargetCTubeReturnDownstrThickWater =
      vCTubeReturnDownstrWater/(M_PI*aWedgeRelSize*aSurfWedge);
//  std::cerr << " Effective thickness for cTube return, " << fTargetCTubeReturnDownstrThickTitanium <<
//               " Water " << fTargetCTubeReturnDownstrThickWater << std::endl;
 
  // A small correction for the tilt angle 
  fTargetDistFlangeToTargetStart = 32.2*CLHEP::mm;
  fTargetDistToStartOfFlange = 1180.51*CLHEP::mm;
  fTargetCTubeReturnLengthUpstr = fTargetDistFlangeToTargetStart + 10.25*in; // from the upstream end of target to 
                                 // Upstr bend return 
  fTargetCTubeReturnLengthUpstrEnd = 6.604*in - fTargetDistFlangeToTargetStart;
  fTargetHeContTubeThickness = 0.4*CLHEP::mm;
  fTargetHeContTubeInnerRadius = 30.0*CLHEP::mm/2.0 - fTargetHeContTubeThickness; // Doc DB 6100, page 1 
  fTargetAlignRingMaterial = std::string("Aluminum");
  
  fTargetAlignRingThick = 11.0*CLHEP::mm; // Accurate to +- 1 mm, from Russian drawing. Err on the excess side. 
  fTargetAlignRingInnerRadius = (18.0/2)*CLHEP::mm + 0.25*CLHEP::mm; // final tweak to avoid overlaps. compensate by increaing thickness.
  fTargetAlignRingOuterRadius = fTargetHeContTubeInnerRadius - 0.1*CLHEP::mm;
//  fTargetAlignRingCutAngle = 0.1735; // Assume atan(3.4 mm/fTargetAlignRingInnerRadius), to remove overlaps 
  fTargetAlignRingCutAngle = 0.45; // Too tight... increase it 
  fTargetAlignRingThick *= 1.0 + 2.0*fTargetAlignRingCutAngle/M_PI; // We compensate the deleted region of the rings 
                                                   // by increasing the thickness.                  // 
  fTargetAlignRingSpacing = 243.6*CLHEP::mm; // Such we can have 5 alignment rings over the entire distance. 
  fMaxNumAlignRings = 5; // assiming a target length of ~ 1 m. long 
  fTargetBerylDownstrWindowThick = 0.5*CLHEP::mm; // Docdb 6100 
  fTargetBerylDownstrWindowRadius = fTargetHeContTubeInnerRadius + fTargetHeContTubeThickness; 
  fTargetBerylUpstrWindowThick = 1.0*CLHEP::mm; // pure guess 
  fTargetBerylUpstrWindowRadius = 0.8425*in/2.; // ???? Again, guessing... 
//  
// Simple target code: 
//
  fUseSimpleTargetBox = false;  
  fRemoveTargetAlltogether = false;
  fRALSimpleTargetLength = 2197.33*CLHEP::mm;
  fSimpleTargetLength = fTargetSLengthGraphite; // default should be what NUMI used, respecting traditions. 
  fSimpleTargetRadius = 7.4*CLHEP::mm; // not used if box. 
  fThicknessBafflet = 1*CLHEP::mm;
  fSimpleTargetHeight = 20.0*CLHEP::mm; // not used if cylinder
  fTargetNumFinsWithWings = 3;
  fSimpleTargetWidth = 7.4*CLHEP::mm; // not used if cylinder 
  fNumTargetZBins = 0; // Number of z bins for the target for LBNFTargetZBinProcess
  
// Quynh, August 2014. 
  fUseMultiSphereTarget = false;//Quynh. Set by G4 UI card /LBNE/det/UseMultiSphereTarget
  fMultiSphereTargetLength = fTargetSLengthGraphite;// Quynh.real target.(1) - // Preliminary value, see AdaptForMultiSphereTarget
  fMultiSphereTargetRadius = 8.5*CLHEP::mm ; //controllabe by a UI card
  
  // Section of Horn1 which is the logical volume of the target Upstream Assembly.
  // Drawing NUMI HORN#1, TRANSITION INNER TO OUTER Drawing number 8875. 112-MD-363097
  // August 2014: "target" is now a misnomer, we place these volume in the Horn1PolyM1
  fFillHornsWithArgon = true; // momentarily... ! For CD1-Refresh (pre June 2015), this was Air. 
  fTargetHorn1InnerRadsUpstr.resize(5);
  fTargetHorn1InnerRadsDownstr.resize(5);
  fTargetHorn1TransThick.resize(5);
  fTargetHorn1Lengths.resize(5);
  fTargetHorn1ZPositions.resize(5);
  fTargetHorn1InnerRadsUpstr[0] = 1.88*in;
  fTargetHorn1InnerRadsUpstr[1] = 2.28*in;
  fTargetHorn1InnerRadsUpstr[2] = 2.78*in; // It will a G4tubs, not G4Cons
  fTargetHorn1InnerRadsUpstr[3] = 4.49*in;
  fTargetHorn1InnerRadsUpstr[4] = 5.10*in;
  fTargetHorn1InnerRadsDownstr[0] = 1.573*in;
  fTargetHorn1InnerRadsDownstr[1] = 1.88*in;
  fTargetHorn1InnerRadsDownstr[2] = 4.49*in; // It will a G4tubs, not G4Cons This is the outer radius 
  fTargetHorn1InnerRadsDownstr[3] = 5.10*in;
  fTargetHorn1InnerRadsDownstr[4] = 5.53*in;
  fTargetHorn1TransThick[0] = (0.25*in)/std::cos(M_PI*45./180.);
  fTargetHorn1TransThick[4] = (0.25*in)/std::cos(M_PI*45./180.);
  fTargetHorn1TransThick[1] = (0.25*in)/std::cos(M_PI*60./180.);
  fTargetHorn1TransThick[3] = (0.25*in)/std::cos(M_PI*60./180.);
  fTargetHorn1TransThick[2] = fTargetHorn1InnerRadsDownstr[2] -   fTargetHorn1InnerRadsUpstr[2];
  fTargetHorn1Lengths[0] = 0.457*in;
  fTargetHorn1Lengths[4] = fTargetHorn1Lengths[0];
  fTargetHorn1Lengths[1] = 0.410*in;
  fTargetHorn1Lengths[3] = fTargetHorn1Lengths[1];
  fTargetHorn1Lengths[2] = 0.370*in; // Increase thickness 
  // August 2014 Minor adjustments.. 
  const double aTotalPseudoTargetHorn1Length =  
           fTargetHorn1Lengths[0] +  fTargetHorn1Lengths[1] + fTargetHorn1Lengths[2] + 0.05*CLHEP::mm;
//  fTargetHorn1ZPositions[0] = -fTargetHorn1Lengths[0]/2.  - 2.5*CLHEP::mm ; // With respect to MCZero, or the dowstream end of Upstream Target Assembly
//                                                          // push them bacward a bit to avoid overlaps 
// With respecto the center of the container volume. (August 2014.. )   
  fTargetHorn1ZPositions[0] = aTotalPseudoTargetHorn1Length/2. - fTargetHorn1Lengths[0]/2. - 0.005;
  fTargetHorn1ZPositions[4] = fTargetHorn1ZPositions[0];
  fTargetHorn1ZPositions[1] = -aTotalPseudoTargetHorn1Length/2. + fTargetHorn1Lengths[2] + fTargetHorn1Lengths[1]/2.;
  fTargetHorn1ZPositions[3] = fTargetHorn1ZPositions[1];
  fTargetHorn1ZPositions[2] = -aTotalPseudoTargetHorn1Length/2. + fTargetHorn1Lengths[2]/2 + 0.005*CLHEP::mm; // 
   //
   // Basic algorithm to determine position of the target main daughter volumes 
   //
   // Details about the baffle 
   fBaffleInnerRadius = 6.5*CLHEP::mm; // Per discussion with Jim Hylen, July 22 2013 
   fBaffleOuterRadius = 28.3*CLHEP::mm; // from previous version and le010z185i_NumiDPHelium.input
   fBaffleLength = 1474.8*CLHEP::mm; // Drawing 8875.000-ME-363028
   fBaffleWindowThickness = 0.5*CLHEP::mm; // e-mail from Bob Zwaska to Minerva et al, August 2014. 
   fBaffleZPosition = -1.0e19; // to be determined one the Target Usptream segment is installed 
        // offset with respecto MCZERO of the center of target mother volume,  
  //
  // Horn1 initialization. 
  //
  fHorn1RadialRescaleCnt = 0;
  fHorn1LongRescaleCnt = 0;
  fHorn1RadialRescale = 1.0; // No units... a ratio between the actual dimensions implemented in Geant4 over the nominal 
                             // values found in drawing 8875.112-MD-363xxx
  fHorn1LongRescale = 1.0;
  fWaterLayerThickInHorns = 0.; 
  fWaterLayerThickInHorns = 1.*CLHEP::mm;  // Sept. 2014:New default value, e-mail from Cory Crowfields to Laura, March 26 2014. 
  fHorn1InnerCondMat = G4String("Aluminum");
  fHorn1AllCondMat = G4String("Aluminum");
  
  fHorn1StartRVertIOC = 94.0*CLHEP::mm;
  fHorn1ICdz = 0.0;
  fHorn1UseUpCone = false;
  
//   std::cerr << " LBNEVolumePlacements::LBNEVolumePlacements, O.K. done " << std::endl;
// Now configure the target.  Note: this method can be called from the messenger callback, should the 
// the users decide to run with non-standard target. 
//
   this->setEntireTargetDims();  // See below, first coded up August 18 2014. 
   if (fUseRALTGTv1) {
   std::cerr << "Using the RAL adapt and segment options" << std::endl;
        this -> adaptRALTGTv1();
	//this -> SegmentRALTGTv1();
   }
   
   
   if (fUse1p2MW) {
       if (fUse1p2MWSmallTgt && !fUseRALTGTv1) {
          std::cerr << "Using the adapt and segment options for the small target" << std::endl;
          this->adaptTargetFor1p2MWSmallTgt();
	  this->SegmentTargetSmallTgt();
        } else { 
	  std::cerr << "Using the adapt and segment options for the 1p2MW target" << std::endl;
          this->adaptTargetFor1p2MW();
	  this->SegmentTarget();
	}
   }  
   this->DeclareHorn1Dims();  // See in file LBNEDownstrVolPlacements.cc 
   this->setMotherVolumeForHorn1(); // We do not want top do this for the multiHorn Polygone, but it should not hurt... 
   
   fExtendChaseLength = 0.;
   
   this->DeclareHorn2Dims();  // See in file LBNEDownstrVolPlacements.cc 
   fHorn2InnerCondMat = G4String("Aluminum");
   fHorn2AllCondMat = G4String("Aluminum");
   fHorn3InnerCondMat = G4String("Aluminum");
   fHorn3AllCondMat = G4String("Aluminum");
   
       // Details about the plug 
   fPlugInnerRadius = 0.*CLHEP::mm; // Solid cylinder
   fPlugOuterRadius = 26.*CLHEP::mm; // To fit inside Horn2
   fPlugLength = 250.0*CLHEP::mm;; // Just a reasonable default
   fPlugZPosition = 1250.*CLHEP::mm; // An other reasonable  default.. Please check target length. 
   fPlugMaterial = std::string("GraphiteBaffle"); 
   // Default file name forthe GDML file describing the Hadron generator. 
//
// Add the decay pipe snout info, this is not very long... 
//
// Old NuMI definition 
//   fDecayPipeLongPosition = 17.3*CLHEP::m; // Tentatively fixzed!!! See "Location Plans and List of Drawing, LBNE CD1 review, CDR-30" 
   // However, for the purpose of Horn placement optimization, this could be overwritten in 
   // ExtendChaseLengthForHorn2 Paul Lebrun, Feb 2015
   // This will be the case for LBNF 
   //
   fDecayPipeWindowZLocation = fHorn2LongPosition +  (fHorn2LongRescale-1.0)*fHorn2Length + 201.484*in; 
//
     // The above has been kindly measured off the actual drawing 2251.000-ME-487107, by Glenn Waver, 
     // Sept 2013. It is the distance between the apex of the window 
     // and the point W.P. H.E. ACRNT2, which the entrance of Horn2.
     // We add to that the extra length of Horn2, should it be rescaled. 
     // However, if so, it is best to leave the decay pipe snout aside, until the 
     // the optimization of the Horn's dimensions and location is settled 
     // The RemoveDecayPipeSnout G4UI card has been introduced, late October 2014.  
     //
   fDecayPipeWindowRadiusBeryl = 7.874*in/2.0;
//   fDecayPipeWindowRadiusAlum = 33.0*in/2.0;
// Correction, April 9 2015, cross-checking again with the drawing 2251.000-ME-487107
   fDecayPipeWindowRadiusAlum = 39.370*in/2.0;
   fDecayPipeWindowThickBeryl = fDecayPipeUpstrWindowThick;  
   fDecayPipeWindowThickAlum = 0.064*in;  // make it a bit thicker, due to curvature. 
   // August 2015, CD1-R decision: 
   fChaseWidthForLBNF = 78.0*in;   
//   fAbsorberGDMLFilename = G4String("./gdml/lbne_absorber_112912.gdml");
//
// Received on  Sept 27 2013  a new version from Diane Reitzner 
//
   fUseMarsTargetHorns = false;

   char* g4lbne_path = getenv("G4LBNE_DIR");
   if(g4lbne_path == NULL) {
     std::cout<<"You have not set $G4LBNE_DIR.... I'm assuming it's your current working directory.  Please set $G4LBNE_DIR to the top level directory of your g4lbne installation if that's not the case."<<std::endl;
       g4lbne_path = static_cast<char *>(malloc(4));
       strncpy(g4lbne_path, "./\0",3);
   }

   fMarsTargetHornsGDMLFilename = G4String(g4lbne_path)+G4String("/gdml/mars_horns.gdml");
   
   fAbsorberGDMLFilename = G4String(g4lbne_path)+G4String("/gdml/TOP.gdml");
   
   std::cout << "Using absorber gdml file here: " << fAbsorberGDMLFilename <<std::endl;

//   fDoInstallShield = true;
   fDoInstallShield = false ;  // Jan 2017 Now the default for the extend Chase.  To be reviewed when 
                             // more info available from AD engineers  
   
//   std::cerr << " Removing the shields until the position of Horn1 is confirmed !!! " << std::endl;
//   fDoInstallShield = false;

// August 2015: restore it, even with Polycone Horns..
   
   //fRadiusMilindWire = 0.;
   //fCurrentMilindWire = 0.;

   fWriteGDMLFile = false;
   

//
// Octobre 2015, John LoSecco, P.L.  
//   
   fPolyconeHorn1IsParabolic = false; // default, overwrite with /LBNE/det/SetPolyconeHornParabolic

   // John Back, March 2016
   fUseTargetModule = false; // default, overwrite with /LBNE/det/UseTargetModule
   fTargetRadius = 8.5*CLHEP::mm;
   fTargetLength = 953.8*CLHEP::mm;
   // Specify the target module type: SAT, Cylinder
   fTargetModuleType = LBNEVolumePlacements::SAT; // overwrite with /LBNE/det/TargetModuleType
   // The fractional length of the full target outside the horn
   fTargetFracOutHornL = -1.0; // overwrite with /LBNE/det/TargetFracOutHornL
   // The number of interaction lengths for the target object. If =-1, use fTargetLength instead
   fTargetNLambda = -1.0; // overwrite with /LBNE/det/TargetNLambda

   // John Back, Jan 2017 for 2nd target module option
   fUseTarget2Module = false; // default, overwrite with /LBNE/det/UseTargetModule
   fTarget2MaterialName = G4String("Graphite"); // default, overwrite with /LBNE/det/Target2Material
   fTarget2Radius = 8.5*CLHEP::mm;
   fTarget2Length = 953.8*CLHEP::mm;
   // Specify the target module type: SAT, Cylinder
   fTarget2ModuleType = LBNEVolumePlacements::SAT; // overwrite with /LBNE/det/TargetModuleType
   // The number of interaction lengths for the 2nd target object. If =-1, use fTarget2Length instead
   fTarget2NLambda = -1.0; // overwrite with /LBNE/det/TargetNLambda

//
// June 2016 Installation of detailed Horns, conceptual design. 
//
  fUseLBNFOptimConceptDesignHornA = false;
  fUseLBNFOptimConceptDesignHornB = false;
  fUseLBNFOptimConceptDesignHornC = false;
  fZShiftConceptHornAStartIC = -101.29*CLHEP::mm; // New value, Oct. 14 2016, after installing the short HornA  
  fZHallHorn1ToHorn1PolyM1 = 200.0*CLHEP::mm; // Approximate.. Re-adjusted when we decide on a final position of 
                                              // downstream target supports..Done when position Horn1PolyM1 in Create
  fInstallBaffle = true;
//  fInstallUpstreamHorizontalTarget = true;
  // 
  // November 11 2016. This target segment now conflicts with the NuMI target.  This is true for Idealistic horns as 
  // well as realistic ones. 
  //
  fInstallUpstreamHorizontalTarget = false;
  // Complicated (helium cooled) downstream target support... 
  fInstallDownstTargetSupport = true;
  //
  // Lastly, we set again the hysterical, historical variable that sets the position of the horn, only we are using the 
  // NuMI horns, default position. 
  // This variable has been overwritten by Segment target, a call-back to pre-existing G4UI data cards. 
  //
  if (fUse1p2MWSmallTgt) fTargetLengthOutsideHorn = 45.0*CLHEP::cm; 
  //
  // To avoid valgrind complains, we initialized some variable that may not be used, by default, 
  // or will be set by the logic of the code.  
  //
  fHorn1PolyOuterRadius = 0.; // an illicit value.
  fHorn1NeckInnerRadius = 0.; // will be redefined in PlaceFinalNoSplitHorn1 
  fHorn2NeckInnerRadius = 0.; // will be redefined in PlaceFinalHorn2

  // Default values of the inner radii of the outer conductors for the standardized Horns B and C
  fHornBOCInRad = 600.0*CLHEP::mm;
  fHornCOCInRad = 600.0*CLHEP::mm;
  // Default values of the standardized outer conductor lengths for Horns B and C
  fStandHornBOCLength = (4338.40 - 149.10)*CLHEP::mm;
  fHornBOCLength = fStandHornBOCLength;
  // Add another 15 cm to the OC length to closely match Horn B OC-to-stripline dimensions
  fStandHornCOCLength = (2696.96 - 28.58 - 611.19 + 406.4 + 150.0)*CLHEP::mm;
  fHornCOCLength = fStandHornCOCLength;

  // For RAL cantilevered target
  fUseCantileverTarget = false;
  
}
//
// Compute the number of segments and adjust the overall length, and the spacing such that 
// We still have a fixed number of 2 cm long pieces of graphite. Do the crazy upstrea/downstream split. 
// Obsolete, August/Sept 2014. 
//  

void LBNEVolumePlacements::SegmentTarget() {
  
  if (fUse1p2MWSmallTgt) return; // we should not do the segmentation again, random calls from G4UI call-backs
  std::cerr << " LBNEVolumePlacements::SegmentTarget, NuMI style, long tgt, 1p2 MW " << std::endl; 
  const G4double in = 2.54*CLHEP::cm;
  // simplify the geometry if we have a simple target. No front can, all target related dimensions, including He Comtainment vessel, 
  // have no materail to speak off .. 
  //
  if (fUseSimpleTargetCylinder || fUseSimpleTargetBox) {
    fTargetSLength = fSimpleTargetLength;
    fTargetSLengthGraphite = fSimpleTargetLength+ 0.1*CLHEP::mm;
    fTargetCTubeMaterial = std::string("HeliumTarget");
    double effectiveRadius = fUseSimpleTargetCylinder ? fSimpleTargetRadius :
                        std::max(fSimpleTargetHeight, fSimpleTargetWidth);
    fTargetCTubeOuterRadius = effectiveRadius + 0.020*CLHEP::mm;
    fTargetCTubeInnerRadius = effectiveRadius + 0.010*CLHEP::mm;
    // We do not change the lengths, they won't create conflicts in the Russina-doll type of geometry we have.. 
    fTargetHeContTubeThickness = 0.005*CLHEP::mm;
    fTargetHeContTubeInnerRadius =  effectiveRadius + 0.025*CLHEP::mm;
    return;
  }

  fTargetSLength = fTargetSLengthDownstrEnd + fTargetSLengthGraphite; // Russian drawing 7589-00-00-00 
  if (!fUsePseudoNova) {
    fTargetLengthOutsideHorn = fTargetSLength - fTargetLengthIntoHorn + fTargetFinLength;
  } else {
      fTargetLengthOutsideExtra = fTargetLengthOutsideHorn - fTargetSLength;
      fTargetLengthOutsideHorn = fTargetSLength;
  }
  fTargetFinSpacingLength = 0.3*CLHEP::mm; // Nominal value.. 
  double  targetNumFinsNominal = fTargetSLengthGraphite/(fTargetFinLength + fTargetFinSpacingLength); 
  fTargetNumFins = (int) (targetNumFinsNominal + 0.5);
  double deltaNumFins =  targetNumFinsNominal - (double) fTargetNumFins; 
  if (deltaNumFins > 0.5) fTargetNumFins++;
  if (deltaNumFins < -0.5) fTargetNumFins--;
//  std::cerr << " LBNEVolumePlacements::SegmentTarget, total number of segments " << fTargetNumFins << 
//               " Delta Num fins " << deltaNumFins << std::endl;
//  std::cerr << " fTargetSLength " << fTargetSLength << " fTargetLengthOutsideHorn " << 	fTargetLengthOutsideHorn << std::endl; 
      
  if (fUsePseudoNova) fTargetNumFins++; // Add one to compensate for the fin that will be split.. 
  if ((!fUseSimpleTargetCylinder) && (!fUseSimpleTargetBox)) {  
    const double oldLength = fTargetSLengthGraphite;
    fTargetSLengthGraphite = fTargetNumFins*fTargetFinLength + (fTargetNumFins-1)*fTargetFinSpacingLength; 
    fTargetFinSpacingLength = (fTargetSLengthGraphite  - fTargetNumFins*fTargetFinLength)/(fTargetNumFins - 1); //   
    if (std::abs(oldLength - fTargetSLengthGraphite) > 0.001*fTargetSLengthGraphite)
       std::cout << " LBNEVolumePlacements::segmentTarget: Warning: re-adjust the target length from " <<
        oldLength <<  " to " << fTargetSLengthGraphite << " to get  an integer number of 2 cm long segments " << std::endl;
  }
  if (fUsePseudoNova) {	
    fTargetNumFinsUpstr = fTargetNumFins;
    fTargetNumFinsInHorn = 0; 
    fTargetHeContTubeLengthInHorn = 0.;
    fTargetZ0Upstr = 0.;
    fTargetZ0Downstr = 0. ;
  } else {
    // Compute the number of fins upstream and dowsntream of the break between target and horn1.
   
    double tempNFins = (fTargetLengthOutsideHorn - fTargetFinSpacingLength) /(fTargetFinLength + fTargetFinSpacingLength);
    fTargetNumFinsUpstr = (int) tempNFins;
    fTargetNumFinsInHorn = fTargetNumFins - fTargetNumFinsUpstr; //Note one fin will be split...  	
//  std::cerr << "  Num Fins Ups /Downstr " << fTargetNumFinsUpstr << " / " << fTargetNumFinsInHorn << std::endl;
    fTargetFinLengthSplitUpstr = fTargetLengthOutsideHorn - fTargetFinSpacingLength - 
                                 fTargetNumFinsUpstr*(fTargetFinLength + fTargetFinSpacingLength);
    fTargetFinLengthSplitDwnstr = fTargetFinLength - fTargetFinLengthSplitUpstr;
    if ((	fTargetFinLengthSplitDwnstr < 0.) ||
        (	fTargetFinLengthSplitDwnstr > (fTargetFinSpacingLength + fTargetFinLength)) ||
        (fTargetFinLengthSplitUpstr < 0.) || 
        (fTargetFinLengthSplitUpstr > (fTargetFinSpacingLength + fTargetFinLength))) {
        // split occurs in a spacing. Set this length to 0., we will not install this target segment
          std::ostringstream mStrStr; 
	  mStrStr << " Odd length for the splitted fin ..." << fTargetFinLengthSplitUpstr << " Downstr " << 	
          fTargetFinLengthSplitDwnstr << " tempNFins = " << tempNFins << std::endl;
	  G4String mStr(mStrStr.str());
          G4Exception("LBNEVolumePlacements::SegmentTarget", " ", JustWarning, mStr.c_str()); 
	  if (fTargetFinLengthSplitUpstr > fTargetFinLength) fTargetFinLengthSplitUpstr = fTargetFinLength;
	  if (fTargetFinLengthSplitDwnstr > fTargetFinLength) fTargetFinLengthSplitDwnstr = fTargetFinLength;
	// if lengths are negative, skip the placement
	
    }
  
  // more deduced variables.. 		       
//  fTargetHeContTubeLengthInHorn = fTargetLengthIntoHorn + fTargetSLengthDownstrEnd;
    fTargetHeContTubeLengthInHorn = fTargetLengthIntoHorn + 0.025*CLHEP::mm;
    fTargetZ0Upstr = (-1.0* (fTargetSLength - fTargetLengthIntoHorn))/2. ; // Obsolete... 
    fTargetZ0Downstr = fTargetLengthIntoHorn/2. ;
  }
  fTargetAlignRingSpacing *= fTargetSLengthGraphite/953.8*CLHEP::mm; // must fit 5 rings within the prescribed space. 
//  std::cerr << " Target after segmentation " <<  fTargetSLengthGraphite << std::endl;
  fTargetHeContTubeLengthUpstr = 2.0*in + fTargetCanLength  + fTargetDownstrCanFlangeThick + 
                                 fTargetFlangeThick + fTargetDistFlangeToTargetStart;
				 // Approximate... 
  fTargetAndBaffleLengthApprox = fBaffleLength + fTargetUpstrUpstrMargin  + fTargetUpstrPlateThick + fTargetCanLength 
	                   + fTargetDownstrCanFlangeThick + fTargetFlangeThick + 0.2*CLHEP::mm + 44.18*in + fTargetLengthOutsideExtra +
			   fTargetUpstrDwnstrMargin  +  fTargetDistFlangeToTargetStart + fTargetLengthOutsideHorn + 2.0*CLHEP::mm;
			    // NUMI Drawing 8875.000-ME-363028 with 2 mm margin of error. 
  
}
//
// August 2014, with Horn1 Mother is a Polycone. 
// 
void LBNEVolumePlacements::setEntireTargetDims() {

  const G4double in = 2.54*CLHEP::cm;
  fTargetSLength = fTargetSLengthDownstrEnd + fTargetSLengthGraphite; // Russian drawing 7589-00-00-00 
//  if (!fUsePseudoNova) { // Oboslete, August 2014. 
//    fTargetLengthOutsideHorn = fTargetSLength - fTargetLengthIntoHorn + fTargetFinLength;
//  } else {
//      fTargetLengthOutsideExtra = fTargetLengthOutsideHorn - fTargetSLength;
//      fTargetLengthOutsideHorn = fTargetSLength;
//  }
// Nominal does not defines fTargetLengthOutsideHorn..Must do it here... 
  fTargetLengthOutsideExtra = 95.53*CLHEP::mm; // due to various offsets in the upstream target...

  fTargetFinSpacingLength = 0.3*CLHEP::mm; // Nominal value.. 
  double  targetNumFinsNominal = fTargetSLengthGraphite/(fTargetFinLength + fTargetFinSpacingLength); 
  fTargetNumFins = (int) (targetNumFinsNominal + 0.5);
  double deltaNumFins =  targetNumFinsNominal - (double) fTargetNumFins; 
  if (deltaNumFins > 0.5) fTargetNumFins++;
//  std::cerr << " LBNEVolumePlacements::SetEntireTargetDims, total number of segments " << fTargetNumFins << 
//               " Delta Num fins " << deltaNumFins << std::endl;
//  std::cerr << " fTargetSLength " << fTargetSLength << " fTargetLengthOutsideHorn " << 	fTargetLengthOutsideHorn << std::endl; 
      
  const double oldLength = fTargetSLengthGraphite;
  fTargetSLengthGraphite = fTargetNumFins*fTargetFinLength + (fTargetNumFins-1)*fTargetFinSpacingLength; 
  fTargetFinSpacingLength = (fTargetSLengthGraphite  - fTargetNumFins*fTargetFinLength)/(fTargetNumFins - 1); //   
  if (std::abs(oldLength - fTargetSLengthGraphite) > 0.001*fTargetSLengthGraphite)
     std::cout << " LBNEVolumePlacements::setEntireTargetDims: Warning: re-adjust the target length from " <<
        oldLength <<  " to " << fTargetSLengthGraphite << " to get  an integer number of 2 cm long segments " << std::endl;
  fTargetZ0Upstr = 0.;    // ??? Possibly resurrect for Horn1Mother in one piece,/ Aug/Sept 2014. 
  fTargetZ0Downstr = 0. ;
  // More deduced variables. 
  fTargetHeContTubeLength = fTargetSLengthDownstrEnd + fTargetSLengthGraphite + 0.025*CLHEP::mm; // To bechecked, August/Sept 2014. 
  fTargetAlignRingSpacing *= fTargetSLengthGraphite/953.8*CLHEP::mm; // must fit 5 rings within the prescribed space. 
//  std::cerr << " Target after segmentation " <<  fTargetSLengthGraphite << std::endl;
  fTargetHeContTubeLengthUpstr = 2.0*in + fTargetCanLength  + fTargetDownstrCanFlangeThick + 
                                 fTargetFlangeThick + fTargetDistFlangeToTargetStart;
				 // Most likely obsolete variable..
  
} 

LBNEVolumePlacements::~LBNEVolumePlacements() {
  delete fPlacementMessenger;
}
void LBNEVolumePlacements::InitializeMessenger() {
//   std::cerr << " LBNEVolumePlacements::Initialize, about to instantiate PlacementMessengers " << std::endl;
//   fPlacementMessenger = new LBNEPlacementMessenger();
// Why twice ?? 
}
// Obsolete... Check who calls this... 
void LBNEVolumePlacements::Initialize(const G4LogicalVolume* matriarch) {

   fTopLogicalVolume = matriarch; 
   
}

LBNEVolumePlacementData* 
   LBNEVolumePlacements::Create(const G4String &name) {  

  // Check that it is not already defined. 
  
  std::map<G4String, LBNEVolumePlacementData>::const_iterator itDupl = fSubVolumes.find(name);
  if (itDupl != fSubVolumes.end()) {
      std::ostringstream mStrStr;
      mStrStr << " Volume named " << std::string(name) << " Already defined. Fatal ";
      G4String mStr(mStrStr.str());
      G4Exception("LBNEVolumePlacements::Create", " ", FatalErrorInArgument, mStr.c_str()); 
    }

   const G4double in = 2.54*CLHEP::cm;
  // look for a pre-existing placement.  If there, fatal error, exit 
  LBNEVolumePlacementData info;
  info.fAlignmentModel = eNominal;
  info.fIsPlaced = false;
  info.fRotation = G4RotationMatrix(); // a bit of a waste of space, as, in most cases, not rotations are applied. 
  info.fRotationIsUnitMatrix= true;
  info.fPosition = G4ThreeVector(0., 0., 0.);
  info.fParams.resize(3, 0.);
  info.fMother = 0;
  info.fTypeName = G4String("Tubs"); // most common type of volume.. 
  std::string volumeName(name); // volumeName += std::string("_solid"); Not necessary 
  if (name == G4String("Tunnel")) {
    info.fParams[0] = std::max((18.5*CLHEP::m), 2.0*(fDecayPipeRadius)); 
    info.fParams[1] = std::max((50*CLHEP::m), 2.0*(fDecayPipeRadius)); // Too tall... Set by the Hadron absorber requirement 
    // elliptical-cx decay pipe logic
    if(GetUseEllipticalDecayPipe()){ // Standard circular-cx decay pipe logic. Elliptical-cx case added 20210108 -Pierce Weatherly
      info.fParams[0] = std::max(info.fParams[0], 2.0*(fDecayPipeEllipseXA + fDecayPipeEllipticalDeviationXA) );
                // Add in fDecayPipeEllipseXA and fDecayPipeEllipseYB into these max checks 20210108 -Pierce Weatherly
      info.fParams[1] = std::max(info.fParams[1], 2.0*(fDecayPipeEllipseYB + fDecayPipeEllipticalDeviationYB) ); // Max can only compare 2 entries at a time, not a list.
    }
       // Note: the total volume is 60 m. wide => plenty enough rocks. The last term is for the Hadron Absorber cavern  
    info.fParams[2] = fTotalLength - fLengthOfRockDownstr -2.0*CLHEP::cm;
    std::cerr << " Total half length of the tunnel " << info.fParams[2]/2. << std::endl;
    std::cerr << " Total half Height of the tunnel " << info.fParams[1]/2. << std::endl;
    std::cerr << " Total half Width of the tunnel " << info.fParams[0]/2. << std::endl;
    G4Box* hallBox = new G4Box(volumeName, info.fParams[0]/2., info.fParams[1]/2., info.fParams[2]/2. ); 
    info.fCurrent = new G4LogicalVolume(hallBox, G4Material::GetMaterial("Air"), name); 
    info.fTypeName = G4String("Box");
  }
  if (name == G4String("TargetHallAndHorn1")) {

    // Initialise the target module (e.g. SAT) geometry parameters if required. 
    // This can affect the placement of the upstream section
    if (fUseTargetModule) {
	std::cout << "We are going to use the Target Module set-up" << std::endl;
	this->InitTargetModule();
	if (fUseTarget2Module) {
	    std::cout << "We are also going to use a 2nd mirror image target module" << std::endl;
	    this->InitTarget2Module();
	}
    }

    const LBNEVolumePlacementData *plInfo = Find(name, "Tunnel", "Create");
    for (size_t k=0; k != 2; ++k) 
      info.fParams[k] = plInfo->fParams[k] - 2.0*CLHEP::cm; 
    info.fParams[2] = fHorn1DownstreamPlateLength 
                      + fHorn1Length + 1.0*CLHEP::cm + fTargetAndBaffleLengthApprox  ; // 1 cm longitudinally for spare?  
// Release r0 : this implies a relatiion ship between MCZERO and the word coordinate in G4 that 
// depends on the tagert Length. 
// Since the tunnel is centered on Rock and TargetHallAndHorn1 is subdivied in the Upstream Target Assembly and the 
// the Horn1Hall, two volumes that do not have the same length, then MCZero is not Z = 0. in world coordinate. 
//    info.fPosition[2] = 0.; // Definiing MCZERO, Drawing 8875. 112-MD-363097, annotated by jim Hylen
// Jim H. - rightfully so, strongly asked for this to be fixed. We start here, by shifting this volume such that 
// Horn1 starts at Z = 0. 
// Formula found for placing Horn1 in TargetHallAndHorn1 (release r0) 
//    
//    info.fPosition[2] = -1.0*plInfoM->fParams[2]/2. + plInfoC->fParams[2] + info.fParams[2]/2. + 0.020*CLHEP::mm;
// 
    const double totalLengthHorn1 = fHorn1DownstreamPlateLength + fHorn1Length + 0.5*CLHEP::cm;
    const double totalLengthUpstr = fTargetAndBaffleLengthApprox;
    info.fParams[2] = totalLengthHorn1 + totalLengthUpstr; // Obsolete, August 2014.. 
     
    fTotalLengthUpstreamAssembly = fBaffleLength +  fTargetUpstrUpstrMargin  + fTargetUpstrPlateThick + fTargetCanLength 
     			+ fTargetDownstrCanFlangeThick + fTargetFlangeThick + 0.2*CLHEP::mm + 2.0*fBaffleWindowThickness + 
     			fTargetUpstrDwnstrMargin  +  fTargetDistFlangeToTargetStart; 
    info.fParams[2] = fHorn1Length + 1.0*CLHEP::cm + fTargetLengthOutsideHorn + 
    		      fTotalLengthUpstreamAssembly ; //To be adjusted..
   std::cerr << 
           " Defining length for mother of Horn1 and Target , fHorn1DownstreamPlateLength " 
	    << fHorn1DownstreamPlateLength << std::endl;
   std::cerr << " ............. fHorn1Length " << fHorn1Length	
             << " fTargetLengthOutsideHorn " << fTargetLengthOutsideHorn
             << " fTotalLengthUpstreamAssembly " <<   fTotalLengthUpstreamAssembly << std::endl;
//
// We now need room for the downstream target support structure. 
//		      
    if (fUseLBNFOptimConceptDesignHornA) info.fParams[2] += 400.0*CLHEP::mm; // within a few cm.
    fTotalLengthTargetAndHorn1Hall = info.fParams[2];
    std::cerr << " ....... Final fTotalLengthTargetAndHorn1Hall " << fTotalLengthTargetAndHorn1Hall << std::endl;
    G4Box* hallBox = new G4Box(volumeName, info.fParams[0]/2., info.fParams[1]/2., info.fParams[2]/2. );
    info.fCurrent = new G4LogicalVolume(hallBox, G4Material::GetMaterial("Air"), volumeName); 
    info.fPosition[2] = (info.fParams[2]/2 - totalLengthUpstr + 0.5*CLHEP::cm); // Defining MCZERO, Drawing 8875. 112-MD-363097, annotated by jim Hylen
    // Correction for Pseudo Nova: one must shift this volume by the extra length due to the comlete retraction.. 
    info.fPosition[2] -= fTargetLengthOutsideExtra; 
    const double distHorn1UpstrToZ0 = fTotalLengthTargetAndHorn1Hall/2. - (fHorn1Length 
    				       - 2.0*(2.436*in*fHorn1LongRescale) + 30.0*CLHEP::mm);
    info.fPosition[2] = -1.0*distHorn1UpstrToZ0 - 1.84*CLHEP::mm; // Last offset due to various margins.  Adjusted with Geantino's
    
    if (fUseLBNFOptimConceptDesignHornA) {
       info.fPosition[2] +=  -1.0*fZShiftConceptHornAStartIC + 298.3*CLHEP::mm; // Last term emprically set 
        // to align the Z start of the IC at Z = 0., per convention.  We are innocent victim of our past
	// see above for this historical burden. P.L., June 2016. 
	fZHallHorn1ToHorn1PolyM1 = 116.1*CLHEP::mm; // Used in positioning Horn1PolyM1  If this length changes, 
	                                     //, to be revisited..!!!
	fZHallHorn1ToHorn1PolyM1 += (90.0 + 150.0)*CLHEP::mm; // Correction, August 11-15 2016, based on Tyler J. work in 
	                                            // verification of the geometry, and further discussion with Laura
						    // the want the target insterted a bit more into the horn. 
						    // Move Horn1 a bit upstream, -15 cm.  
	// We also have to shift the field map.. 
	fHornsPolyZStartPos[0] = -150.88*CLHEP::mm; // Hardcoded. Minor correction to the -150., established 
	                                                     // by looking at geantinos... This is the start of 
							     // of the IC conductor, with respect to the start of the 
							     // Horn1PolyM1, the mother volume of the IC, in global coordinates. 
							     // This is not expected to change, it is the definition of our 
							     // global coordinates, unless the geometry of HornA changes. 					    				     
    }					         
      std::cerr << " Placing TargetHallAndHorn1 at " << info.fPosition[2] << "  length " <<  info.fParams[2]
    	      << " as upst off " << distHorn1UpstrToZ0 << std::endl << " ...... H1 Length " << fHorn1Length
    	      << " with fTargetLengthOutsideHorn = " <<  fTargetLengthOutsideHorn << std::endl;
   // Such that we keep the same global coordinate system. 
    info.fTypeName = G4String("Box");
  
  } else if (name == G4String("UpstreamTargetAssembly")) {
    const LBNEVolumePlacementData *plInfo = Find(name, G4String("TargetHallAndHorn1"), G4String("Create"));
    info.fParams[0] = 64*in - 1.0*CLHEP::cm;
    info.fParams[1] = 60*in - 1.0*CLHEP::cm; // approximate, we need room for the rotation (Horn is tilted with respect to 
                                      // true horizontal 
    if (fUseRALTGTv1 || fUseCantileverTarget) {fTotalLengthUpstreamAssembly = 5*CLHEP::mm;}				      
    info.fParams[2] = fTotalLengthUpstreamAssembly - 0.001*CLHEP::mm;
    info.fPosition[2] =-plInfo->fParams[2]/2. + fTotalLengthUpstreamAssembly/2.;
    // August 2014: Push the target into the horn, by pushing the whole assembly. 
    if (fUseSimpleTargetCylinder || fUseSimpleTargetBox || fUseCantileverTarget) {  // Remove geometrical constraint, such that 
     	info.fParams[0] = 2.0*(fTargetHeContTubeInnerRadius + 0.175*CLHEP::mm);
     	info.fParams[1] = info.fParams[0];
     	std::cerr << " Creating UpstreamTargetAssembly with transv. size " 
	          << info.fParams[0] << " fTotalLengthUpstreamAssembly "  
		  << fTotalLengthUpstreamAssembly << " Position " << info.fPosition[2] << std::endl; 
    } 
    info.fParams[2] = fTotalLengthUpstreamAssembly;
    info.fPosition[2] =-plInfo->fParams[2]/2. + info.fParams[2]/2. + 0.5*CLHEP::mm;

    bool check1 = (!fUseHorn1Polycone) && (!fUseHornsPolycone);
    // Checks for the target module z alignment
    bool check2 = fUseTargetModule && fUseHorn1Polycone;
    bool check3 = fUseTargetModule && fUseLBNFOptimConceptDesignHornA;

    if (check1 || check2 || check3) {info.fPosition[2] += fTargetLengthOutsideExtra;}

    std::cerr << " Correcting..  UpstreamTargetAssembly with transv. size " 
    	      << info.fParams[0] << " fTotalLengthUpstreamAssembly "  
    	      << fTotalLengthUpstreamAssembly << " Position " << info.fPosition[2] << std::endl; 
    G4Box* hallBox = new G4Box(volumeName, info.fParams[0]/2., info.fParams[1]/2., info.fParams[2]/2. );
    info.fCurrent = new G4LogicalVolume(hallBox, G4Material::GetMaterial("Air"), volumeName); 
    info.fTypeName = G4String("Box");
//    std::cerr << " LBNEVolumePlacements::Create " << name << " half length " << info.fParams[2]/2. << std::endl;
      
  } else if (name == G4String("Baffle")) {
  // more cases here... a long list.. a too long of a  list? 
  // We now go one level down in the hierachy. Start from upstream 
    const LBNEVolumePlacementData *plInfo = Find(name, G4String("UpstreamTargetAssembly"), G4String("Create"));
    info.fParams[0] = fBaffleInnerRadius; 
    info.fParams[1] = fBaffleOuterRadius; 
    info.fParams[2] = fBaffleLength - 0.75*CLHEP::mm; // to put the windows in... 
    G4Tubs* baffleTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.*CLHEP::degree);
    info.fCurrent = new G4LogicalVolume(baffleTube, G4Material::GetMaterial("GraphiteBaffle"), volumeName); 
    info.fPosition[2] = -plInfo->fParams[2]/2. + fBaffleLength/2.0 + 0.505*CLHEP::mm; 
  } else if (name == G4String("BaffleWindowUpstr")) {
  // more cases here... a long list.. a too long of a  list? 
  // We now go one level down in the hierachy. Start from upstream 
    const LBNEVolumePlacementData *plInfo = Find(name, G4String("UpstreamTargetAssembly"), G4String("Create"));
    info.fParams[0] = 0.; 
    info.fParams[1] = 1.5*fBaffleInnerRadius; // not critical 
    info.fParams[2] = fBaffleWindowThickness;
    G4Tubs* baffleTubeW = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.*CLHEP::degree);
    info.fCurrent = new G4LogicalVolume(baffleTubeW, G4Material::GetMaterial("Beryllium"), volumeName); 
    info.fPosition[2] = -plInfo->fParams[2]/2. + info.fParams[2]/2 + 0.005*CLHEP::mm; 
  } else if (name == G4String("BaffleWindowDownstr")) { // duplicate..except for position.  
  // more cases here... a long list.. a too long of a  list? 
  // We now go one level down in the hierachy. Start from upstream 
    const LBNEVolumePlacementData *plInfo = Find(name, G4String("UpstreamTargetAssembly"), G4String("Create"));
    info.fParams[0] = 0.; 
    info.fParams[1] = 1.5*fBaffleInnerRadius; // not critical  
    info.fParams[2] = fBaffleWindowThickness;
    G4Tubs* baffleTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.*CLHEP::degree);
    info.fCurrent = new G4LogicalVolume(baffleTube, G4Material::GetMaterial("Beryllium"), volumeName); 
    info.fPosition[2] = -plInfo->fParams[2]/2. + fBaffleLength + 0.050*CLHEP::mm + info.fParams[2]/2 + fBaffleWindowThickness;
  } 
  //
  // Target stuff.. Lots of it
  // 
  if (name.find("Target") != std::string::npos) {
//   if (!fUseRALTGTv1) { 

// Upstream Stuff 
    // End of Obsolete splitted target. Kept for bacward compatibility and checks.   
    // Volume definition for the target that will fit into the polycone. August, Sept 2014. 
    // 
     // Cloned from the obsolete section above, with volumes renamed.. 
    
   if ((name.find("TargetUpstr") != std::string::npos) || (name.find("TargetConcept") != std::string::npos)) {
      if (name == G4String("TargetUpstrMTop")) { 
         const LBNEVolumePlacementData *plInfo = Find(name, G4String("UpstreamTargetAssembly"), G4String("Create"));
         // Complete container the target Canister and the portion of the target outside the horn 
	 // Subject to misalignment!!!
         info.fParams[1] =  10.*in; // mother volume, must hold the Inner/Outer Horn1 transition. 
	 if (fUseSimpleTargetCylinder || fUseSimpleTargetBox) {
	   info.fParams[1] = plInfo->fParams[0]/2. - 0.025*CLHEP::mm; // radius is 1/2 the width (or height) 
	   std::cerr << " Creating TargetUpstrMTop .... with radius " << info.fParams[1] << std::endl;
         } 
         info.fParams[2] = fTargetUpstrUpstrMargin  + fTargetUpstrPlateThick + fTargetCanLength 
	                   + fTargetDownstrCanFlangeThick + fTargetFlangeThick + 0.05*CLHEP::mm +
			   fTargetUpstrDwnstrMargin  +  fTargetDistFlangeToTargetStart; 
	 std::cerr << " Length of TargetUpstrMTop, ( with Horn1 Mother is Polycone) " << info.fParams[2] << std::endl;
	    
         G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.*CLHEP::degree);
         info.fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial("Air"), volumeName); 
         info.fPosition[2] = plInfo->fParams[2]/2. - info.fParams[2]/2. - 0.01*CLHEP::mm; // Nominal: 
	           // Half length of UpstreamTargetAssembly - length of this  
		   
       } 
      if (name == G4String("TargetUpstrM0")) { // Complete container for the target Canister and flange  
         const LBNEVolumePlacementData *plInfo = Find(name, G4String("TargetUpstrMTop"), G4String("Create"));
         info.fParams[1] = fTargetDownstrCanFlangeOuterRadius + 1.0*CLHEP::cm; 
         info.fParams[2] = fTargetUpstrUpstrMargin  + fTargetUpstrPlateThick + fTargetCanLength 
	                   + fTargetDownstrCanFlangeThick + fTargetFlangeThick;
	   // This volume hierarchy could be cleanup some more, evidently. 
	   // August 27 2014.. Leave it as such for now.. 
         info.fParams[2] = plInfo->fParams[2] - 0.010*CLHEP::mm ; // room for the downstream window of the baffle.
	 std::cerr << " Length of TargetUpstrMTop, ( with Horn1 Mother is Polycone) " << info.fParams[2] << std::endl;
         G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.*CLHEP::degree);
         info.fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial("HeliumTarget"), volumeName); 
         info.fPosition[2] = -1.0*plInfo->fParams[2]/2. + info.fParams[2]/2. + 0.002*CLHEP::mm; // 
       } 
       if (name.find("TargetUpstrUpstr") != std::string::npos) {
          const LBNEVolumePlacementData *plInfo = Find(name, G4String("TargetUpstrM0"), G4String("Create"));
          if (name == G4String("TargetUpstrUpstrPlate")) { // 
            info.fParams[0] = fTargetUpstrPlateHoleRadius; 
            info.fParams[1] = fTargetUpstrPlateOuterRadius; 
            info.fParams[2] = fTargetUpstrPlateThick ;
            G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.*CLHEP::degree);
            info.fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial("Aluminum"), volumeName); 
            info.fPosition[2] = -1.0*plInfo->fParams[2]/2.0 + fTargetUpstrUpstrMargin + fTargetUpstrPlateThick/2.;
         } 
           if (name == G4String("TargetUpstrUpstrCan")) { // 
            info.fParams[0] = fTargetCanInnerRadius; 
            info.fParams[1] = fTargetCanOuterRadius; 
            info.fParams[2] = fTargetCanLength ;
            G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.*CLHEP::degree);
            info.fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial(fTargetCanMaterial), volumeName); 
            info.fPosition[2] = -1.0*plInfo->fParams[2]/2.0 + fTargetUpstrUpstrMargin +
	                        fTargetUpstrPlateThick + fTargetCanLength/2.0;
         } 
           if (name == G4String("TargetUpstrUpstrCanEndPlate")) { // 
            info.fParams[0] = fTargetCanInnerRadius; 
            info.fParams[1] = fTargetCanOuterRadius + 0.5*in; // ?? Guess  for the 1/2 inch extra. not critical 
            info.fParams[2] = fTargetDownstrCanFlangeThick;
            G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.*CLHEP::degree);
            info.fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial(fTargetCanMaterial), volumeName); 
            info.fPosition[2] = -1.0*plInfo->fParams[2]/2.0 + fTargetUpstrUpstrMargin +
	                        fTargetUpstrPlateThick + fTargetCanLength + fTargetDownstrCanFlangeThick/2.;
//      ????? info.fParams[2] = fTargetUpstrUpstrMargin  + fTargetUpstrPlateThick + fTargetCanLength // For M0
//	                   + fTargetDownstrCanFlangeThick + fTargetFlangeThick;
         } 
           if (name == G4String("TargetUpstrUpstrDwstrFlange")) { // 
            info.fParams[0] = fTargetFlangeInnerRadius; 
            info.fParams[1] = fTargetFlangeOuterRadius; 
            info.fParams[2] = fTargetFlangeThick ;
            G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.*CLHEP::degree);
            info.fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial(fTargetFlangeMaterial), volumeName); 
            info.fPosition[2] = -1.0*plInfo->fParams[2]/2.0 + fTargetUpstrUpstrMargin +
	                         fTargetUpstrPlateThick + fTargetCanLength + 
				 fTargetDownstrCanFlangeThick + fTargetFlangeThick/2.;
         }
           if (name == G4String("TargetUpstrUpstrCoolingTube")) { // 
            info.fParams[0] = 0.; // Solid tube of copper, we'll define water below 
            info.fParams[1] = fTargetCTubeOuterRadius; 
            info.fParams[2] = fTargetCTubeUpstrLength ;
            G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.*CLHEP::degree);
            info.fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial(fTargetCTubeMaterial), volumeName); 
	    // Leave the position blanks, as there will two copies (top and bottom.) 
	 }
           if (name == G4String("TargetUpstrUpstrCoolingTubeWater")) { // 
            info.fParams[0] = 0.; 
            info.fParams[1] = fTargetCTubeInnerRadius; 
            info.fParams[2] = fTargetCTubeUpstrLength ;
            G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.*CLHEP::degree);
            info.fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial(std::string("Water")), volumeName); 
	    // Leave the position blanks, as there will two copies (top and bottom.) 
	 }
           if (name == G4String("TargetUpstrUpstrSupportBlockTopLeft")) { // 
            info.fParams[0] = 15.0*CLHEP::mm; // A block of presumed steel to support cooling tubes. +- 2 mm or so. 
            info.fParams[1] = 10.0*CLHEP::mm; 
            info.fParams[2] = 10.0*CLHEP::mm;
            G4Box* aBox = new G4Box(volumeName, info.fParams[0]/2., info.fParams[1]/2, info.fParams[2]/2.);
            info.fCurrent = new G4LogicalVolume(aBox, G4Material::GetMaterial(std::string("Steel316")), volumeName); 
	    info.fPosition[0] = -1.0;// Drawing 7589-00-00-00  Approximate. +- 1 mm 
	    info.fPosition[1] = 22.5;// Drawing 7589-00-00-00
	    info.fPosition[2] = -1.0*plInfo->fParams[2]/2.0 + fTargetUpstrUpstrMargin +
	                         fTargetUpstrPlateThick + 140.*CLHEP::mm;// Drawing 7589-00-00-00
            info.fTypeName = G4String("Box");
	 }
           if (name == G4String("TargetUpstrUpstrSupportBlockBottomLeft")) { // 
            info.fParams[0] = 15.0*CLHEP::mm; // A block of presumed steel to support cooling tubes. +- 2 mm or so.  
            info.fParams[1] = 10.0*CLHEP::mm; 
            info.fParams[2] = 11.0*CLHEP::mm;
            G4Box* aBox = new G4Box(volumeName, info.fParams[0]/2., info.fParams[1]/2, info.fParams[2]/2.);
            info.fCurrent = new G4LogicalVolume(aBox, G4Material::GetMaterial(std::string("Steel316")), volumeName); 
	    info.fPosition[0] = -1.0*CLHEP::mm;// Drawing 7589-00-00-00
	    info.fPosition[1] = -20.0;// Drawing 7589-00-00-00
	    info.fPosition[2] = -1.0*plInfo->fParams[2]/2.0 + fTargetUpstrUpstrMargin +
	                         fTargetUpstrPlateThick + 140*CLHEP::mm;// Drawing 7589-00-00-00
            info.fTypeName = G4String("Box");
	 }
           if (name == G4String("TargetUpstrUpstrSupportBlockRight")) { // 
            info.fParams[0] = 10.0*CLHEP::mm; // A block of presumed steel to support cooling tubes. +- 2 mm or so.  
            info.fParams[1] = 15.0*CLHEP::mm; 
            info.fParams[2] = 11.0*CLHEP::mm;
            G4Box* aBox = new G4Box(volumeName, info.fParams[0]/2., info.fParams[1]/2, info.fParams[2]/2.);
            info.fCurrent = new G4LogicalVolume(aBox, G4Material::GetMaterial(std::string("Steel316")), volumeName); 
	    info.fPosition[0] = 14.0;// Drawing 7589-00-00-00
	    info.fPosition[1] = 7.5;// Drawing 7589-00-00-00
	    info.fPosition[2] = -1.0*plInfo->fParams[2]/2.0 + fTargetUpstrUpstrMargin +
	                         fTargetUpstrPlateThick + 140*CLHEP::mm;// Drawing 7589-00-00-00
            info.fTypeName = G4String("Box");
	 }
            if (name == G4String("TargetUpstrUpstrSupportRod")) { // 
            info.fParams[0] = 0.; // 
            info.fParams[1] = 12.*CLHEP::mm; // A bit oversize, the upstream part is thicker.. 
            info.fParams[2] = 163.0*CLHEP::mm; // Approx to ~ 3 mm. 
            G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.0*CLHEP::degree);
            info.fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial(std::string("Steel316")), volumeName); 
            // See special implementation due to multiple copies.  These rods will not be "surveyable"
	    
	 }
            if (name == G4String("TargetUpstrUpstrSupportSleeve")) { // 
            info.fParams[0] = fTargetFlangeInnerRadius - 0.2*CLHEP::mm; // 
            info.fParams[1] = info.fParams[0] + 3.0*CLHEP::mm; //  Approx to 500 microns
            info.fParams[2] = 72.0*CLHEP::mm;
            G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.0*CLHEP::degree );
            info.fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial(std::string("Steel316")), volumeName); 
	    info.fPosition[2] =-1.0*plInfo->fParams[2]/2.0 + fTargetUpstrUpstrMargin +
	                         fTargetUpstrPlateThick + fTargetCanLength 
				 + fTargetDownstrCanFlangeThick - info.fParams[2]/2. -0.1*CLHEP::mm;
	 }
          if (name == G4String("TargetUpstrUstrHorFin")) { // 
            info.fParams[0] = fTargetFinHeight; // X-Y inverted 
            info.fParams[1] = fTargetFinWidth; 
            info.fParams[2] = fTargetFinLength;
            G4Box* aBox = new G4Box(volumeName, info.fParams[0]/2., info.fParams[1]/2, info.fParams[2]/2.);
            info.fCurrent = new G4LogicalVolume(aBox, G4Material::GetMaterial(std::string("Target")), volumeName); 
	    info.fPosition[2] = -1.0*plInfo->fParams[2]/2.0 + fTargetUpstrUpstrMargin +
	                         fTargetUpstrPlateThick + 140*CLHEP::mm;// Drawing 7589-00-00-00
            info.fTypeName = G4String("Box");
	 }
	 // The following are probably too detailed, and too far away from axis. 
	 // Will not be used for now... 
           if (name == G4String("TargetUpstrUpstrCoolingTubeBendSection")) { // 
            info.fParams[0] = 0.; // Solid block of copper, we'll define water below 
            info.fParams[1] = fTargetCTubeOuterRadius; 
            info.fParams[2] = fTargetCTubeUpstrRadCurve/fTargetCTubeUpstrNumSegCurve - 0.1*CLHEP::mm; // 100 microns to avoid overlaps
            G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.*CLHEP::degree);
            info.fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial(fTargetCTubeMaterial), volumeName); 
	    // Leave the position blanks, as there will two copies (top and bottom.) 
	 }
           if (name == G4String("TargetUpstrUpstrCoolingTubeBendSectionWater")) { // 
            info.fParams[0] = 0.; // Solid block of copper, we'll define water below 
            info.fParams[1] = fTargetCTubeInnerRadius; 
            info.fParams[2] = fTargetCTubeUpstrRadCurve/fTargetCTubeUpstrNumSegCurve - 0.1*CLHEP::mm;
            G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.*CLHEP::degree);
            info.fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial(std::string("Water")), volumeName); 
	    // Leave the position blanks, as there will two copies (top and bottom.) 
	 }
           if (name == G4String("TargetUpstrUpstrCoolingTubeFlangeSection")) { // 
            info.fParams[0] = 0.; 
            info.fParams[1] = fTargetCTubeOuterRadius; 
            info.fParams[2] = fTargetFlangeThick;
            G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.*CLHEP::degree);
            info.fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial(fTargetCTubeMaterial), volumeName); 
	    // Leave the position blanks, as there will be two copies (top and bottom.) 
	 }
           if (name == G4String("TargetUpstrUpstrCoolingTubeFlangeSectionWater")) { // 
            info.fParams[0] = 0.; 
            info.fParams[1] = fTargetCTubeInnerRadius; 
            info.fParams[2] = fTargetFlangeThick;
            G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.*CLHEP::degree);
            info.fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial(std::string("Water")), volumeName); 
	    // at (0.,0., 0.) 
	 }
	 
	 
                 
       } // UpstreamTargetAssembly as mother volume. 
       

       if ((name.find("TargetUpstrDownstr") != std::string::npos) || (name.find("TargetConceptHelium") != std::string::npos)) {
          if (name == G4String("TargetUpstrDownstrHeContainer")) { //
	    if (fUseLBNFOptimConceptDesignHornA) {
	        std::cerr 
		 << " Suspicious volume TargetUpstrDownstrHeContainer created in LBNEVolumePlacement .. " << std::endl;
		 exit(2);
            }
            const LBNEVolumePlacementData *plInfoM = Find(name, G4String("TargetUpstrM1"), G4String("Create"));
            info.fParams[0] = 0.; 
            info.fParams[1] = fTargetHeContTubeInnerRadius + fTargetHeContTubeThickness; 
            info.fParams[2] = plInfoM->fParams[2]- .005*CLHEP::mm;
//	    if (fUseLBNFOptimConceptDesignHornA) info.fParams[2] = ????? 
            G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.*CLHEP::degree);
            info.fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial(std::string("Beryllium")), volumeName); 
            info.fPosition[2] = 0.; // possibly tweak for the margin... 
         }
          if (name == G4String("TargetUpstrDownstrHelium")) { // 
            const LBNEVolumePlacementData *plInfoM = Find(name, G4String("TargetUpstrDownstrHeContainer"), G4String("Create"));
            info.fParams[0] = 0.; 
            info.fParams[1] = fTargetHeContTubeInnerRadius; 
            info.fParams[2] = plInfoM->fParams[2]- .005*CLHEP::mm;
            G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.*CLHEP::degree);
            info.fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial(std::string("HeliumTarget")), volumeName); 
            info.fPosition[2] = 0.; // possibly tweak for the margin... 
         }
          if (name == G4String("TargetUpstrDownstrCoolingTube")) { // 
            info.fParams[0] = 0.; 
            info.fParams[1] = fTargetCTubeOuterRadius; 
            info.fParams[2] = fTargetFinLength+ 0.9*fTargetFinSpacingLength ;
            G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.*CLHEP::degree);
            info.fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial(std::string("Titanium")), volumeName); 
            info.fPosition[2] = fTargetFinHeight + 0.005*CLHEP::mm; // possibly tweak for the margin... 
         }
          if (name == G4String("TargetUpstrDownstrCoolingTubeWater")) { // 
            info.fParams[0] = 0.; 
            info.fParams[1] = fTargetCTubeInnerRadius; 
            info.fParams[2] = fTargetFinLength+ 0.9*fTargetFinSpacingLength ;
            G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.*CLHEP::degree);
            info.fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial(std::string("Water")), volumeName); 
         }
	 // 
	 // Used for the normal fins, normal (no wings) 
          if ((name == G4String("TargetConceptHeliumBoxSegment")) || 
	      (name == G4String("TargetConceptHeliumTubWWings")) || 
              (name == G4String("TargetUpstrDownstrSegment")) || 
	      (name == G4String("TargetUpstrDownstrSegmentLeft")) ||
	      (name == G4String("TargetUpstrDownstrSegmentRight")) ) { //
	      
            info.fParams[0] = fTargetFinContainerWidth + 0.025*CLHEP::mm; 
            info.fParams[1] = fTargetFinHeight + 2.0*fTargetCTubeOuterRadius + 0.025*CLHEP::mm; 
	    // To avoid having to place bits of graphit in the corner, extend the segment upwards/downwards 
	    // to completely encompass the cooling tubes
	    // Valid only for the old (circa 2014 NuMI short target ) (Jan 5 2017)  
	    if (fUse1p2MWSmallTgt)  info.fParams[1] += 2.0*fTargetCTubeOuterRadius;
	    if (fUse1p2MW && (name == G4String("TargetConceptHeliumBoxSegment"))) { // New NuMI-stlye target, but LBNF design.
	        // 
	        // October/November 2016.  
		// The width is set by either the fin width or the radius of the cooling pipe. We need two of them. 
		// and the vale between the two pipe (1 mm. ) add 150 microns.. 
	        info.fParams[0] = std::max(2.0*fTargetFinWidth + 0.050*CLHEP::mm, 4.0*fTargetCTubeOuterRadius + 1.150*CLHEP::mm);
		info.fParams[1] = 2.0*fTargetFinHeight + 2.0*fTargetCTubeOuterRadius + 0.175*CLHEP::mm;
	    }
	    if (name == G4String("TargetConceptHeliumTubWWings")) {
	       info.fParams[0] = 0.;
	       info.fParams[1] = fTargetHeContTubeInnerRadius - 3.0*CLHEP::mm;
	       // To reviewed when we have a drawing for the clamps. 
	    }
            info.fParams[2] = fTargetFinLength+ 0.95*fTargetFinSpacingLength ;
	    std::cerr << " Create Volume " << name << " fParams " << info.fParams[0] << " / " 
	                                   << info.fParams[1] << " / " << info.fParams[2] 
					   << " fin height " << fTargetFinHeight << std::endl;
	    if (name == G4String("TargetConceptHeliumTubWWings")) { 
              info.fTypeName = G4String("Box");
              G4Tubs* aTubs = new G4Tubs(volumeName, 0., info.fParams[1], info.fParams[2]/2., 0., 360.0*CLHEP::degree);
              info.fCurrent = new G4LogicalVolume(aTubs, G4Material::GetMaterial(std::string("HeliumTarget")), volumeName); 
	    } else {
              std::cerr << " Creation of TargetUpstrDownstrSegment, sizes " 
	              << info.fParams[0] << " " << info.fParams[1] << " " << info.fParams[2] << std::endl;
	    
              info.fTypeName = G4String("Box");
              G4Box* aBox = new G4Box(volumeName, info.fParams[0]/2., info.fParams[1]/2., info.fParams[2]/2.);
	      if (fUse1p2MWSmallTgt) 
                info.fCurrent = new G4LogicalVolume(aBox, G4Material::GetMaterial(std::string("Target")), volumeName); 
	      else  
                info.fCurrent = 
		  new G4LogicalVolume(aBox, G4Material::GetMaterial(std::string("HeliumTarget")), volumeName); 
	    }
         }
          if (name == G4String("TargetUpstrDownstrCoolingTubeLast")) { // 
            info.fParams[0] = 0.; 
            info.fParams[1] = fTargetCTubeOuterRadius; 
            info.fParams[2] = fTargetFinLengthSplitUpstr - 0.025*CLHEP::mm;
            G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.*CLHEP::degree);
            info.fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial(std::string("Titanium")), volumeName); 
            info.fPosition[2] = fTargetFinHeight + 0.005*CLHEP::mm; // possibly tweak for the margin... 
         }
          if (name == G4String("TargetUpstrDownstrCoolingTubeLastWater")) { // 
            info.fParams[0] = 0.; 
            info.fParams[1] = fTargetCTubeInnerRadius; 
            info.fParams[2] = fTargetFinLengthSplitUpstr - 0.03*CLHEP::mm;
            G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.*CLHEP::degree);
            info.fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial(std::string("Water")), volumeName); 
         }
          if ((name == G4String("TargetUpstrDownstrSegmentLast")) || 
	      (name == G4String("TargetUpstrDownstrSegmentLastLeft")) || 
	      (name == G4String("TargetUpstrDownstrSegmentLastRight"))) { // 
            info.fParams[0] = fTargetFinContainerWidth + 0.025*CLHEP::mm; 
            info.fParams[1] = fTargetFinHeight + 2.0*fTargetCTubeOuterRadius + 0.025*CLHEP::mm; 
 	    if (fUse1p2MW) info.fParams[1] += 2.0*fTargetCTubeOuterRadius;
            info.fParams[2] = fTargetFinLengthSplitUpstr - 0.01*CLHEP::mm;
	    
            G4Box* aBox = new G4Box(volumeName, info.fParams[0]/2., info.fParams[1]/2., info.fParams[2]/2.);
	    if (!fUse1p2MW) 
              info.fCurrent = new G4LogicalVolume(aBox, G4Material::GetMaterial(std::string("HeliumTarget")), volumeName); 
             else info.fCurrent = new G4LogicalVolume(aBox, G4Material::GetMaterial(std::string("Target")), volumeName); 
             info.fTypeName = G4String("Box");
        }
	 // 
       } // Downstream of the flange of the target canister. 
    } // Upstream Stuff 
    // End of Obsolete splitted target. Kept for bacward compatibility and checks.   
    // Volume definition for the target that will fit into the polycone. August, Sept 2014. 
    // 
     // Cloned from the obsolete section above, with volumes renamed..  


  if (!fUseRALTGTv1){
    if (name.find("TargetNoSplit") != std::string::npos) {
    	  std::cerr << " As the data card is off, we will be using the normal optimized design of target and cooling systems" << std::endl;
       if (name == G4String("TargetNoSplitM1")) { // Complete container volume placed in the Horn1 and target whole
                                                // to contain the downstream part of the target, i.e., the Helium container tube. 
	 std::cerr << " Creating TargetNoSplitM1 ... " << std::endl;					 
         info.fParams[0] = 0.;
         info.fParams[1] = fTargetHeContTubeInnerRadius + fTargetHeContTubeThickness + 0.1*CLHEP::mm; // August 2014, tighter 
	 // December 16 2014: save this radius for Perfect Focusing studies. 
	 LBNERunManager *pRunManager=static_cast<LBNERunManager*> (LBNERunManager::GetRunManager());
         const LBNEDetectorConstruction *pDetTmp = 
	    static_cast<const LBNEDetectorConstruction*> (pRunManager->GetUserDetectorConstruction());
	 pDetTmp->SetRCoordOutOfTarget(fTargetHeContTubeInnerRadius); // mutable here, casting away constness... 
	 // Now position in the mother... Mother name(s) hardcoded here. 
	 // Target configuration dependent.. Quite messy
	 if (fUseSimpleTargetCylinder || fUseSimpleTargetBox) {
	   info.fParams[2] = fTargetSLength + 0.2*CLHEP::mm;
	 } else {  
           info.fParams[2] = 
	       fTargetUpstrDwnstrMargin  +  fTargetDistFlangeToTargetStart + fTargetSLength + 0.01*CLHEP::mm;
         }
	 G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.*CLHEP::degree);
         info.fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial(std::string("Air")), volumeName); 
         double lengthMotherNow = 0.; 
	 if (fUse1p2MWSmallTgt) {
	   //special code for the retro fitted target, if need be... 
	   // for now, cloned from 1.2 MW, long target. 
	   const LBNEVolumePlacementData *plInfo = 
	       Find(name, G4String("TargetHallAndHorn1"), G4String("Create")); 
	   const LBNEVolumePlacementData *plInfoUp = Find(name, G4String("UpstreamTargetAssembly"), G4String("Create"));
	   lengthMotherNow  =  plInfo->fParams[2];
//
// We attached the real part of the target the upstream segment .
// 
	   info.fPosition[2] = -plInfo->fParams[2]/2. + plInfoUp->fParams[2] + 1.0*CLHEP::cm + info.fParams[2]/2.; 

           info.fPosition[2] += fTargetLengthOutsideExtra;
	   // easier to start from the downstream end . 
	 } else { 
//	  if (fUseLBNFOptimConceptDesignHornA) info.fParams[2] += 196.2*CLHEP::mm;
        //  Note:  fTargetHeContTubeLengthInHorn = 2243.0*CLHEP::mm; 
	//Approximate.. Taken indirectly with measurement tool. Drawing F10068454 
	// This is to extend the helium cooling tube to connect to the target containment vessel 
	// to the dowsntream support. 
	
           const LBNEVolumePlacementData *plInfo = Find(name, G4String("TargetUpstrMTop"), G4String("Create"));
           info.fPosition[2] = plInfo->fParams[2]/2. - info.fParams[2]/2. - 0.005*CLHEP::mm; // in TargetUpstrMTop To be checked, Aug - Sept 2014.  
	  // August 2014: the mother has to be the TargetHallAndHorn1, such that it can be instered in Horn1 
	  // to get the Z=0. at fTargetLengthOutsideHorn, start if the Horn A IC. 
	   plInfo = Find(name, G4String("TargetHallAndHorn1"), G4String("Create"));
	   lengthMotherNow  =  plInfo->fParams[2];
	   const LBNEVolumePlacementData *plInfoUp = Find(name, G4String("UpstreamTargetAssembly"), G4String("Create"));
//
// We attached the real part of the target the upstream segment .
// 
	   info.fPosition[2] = -plInfo->fParams[2]/2. + plInfoUp->fParams[2] + 1.0*CLHEP::cm + info.fParams[2]/2.; 
//	   if ((!fUseHorn1Polycone) && (!fUseHornsPolycone)) info.fPosition[2] += fTargetLengthOutsideExtra;
//
// P.L., L. F.,  Oct 7 2015:  	   
//  The above conditional move should be unconditional ... 
//  To keep consistency on the definition of the target position with v3r3p8, 
// where this move was done for the NuMI-stlye or the Polycone horn, 
// we now just have 
// Adjusted in HornA is conceptual design, revision 2. 
//

           info.fPosition[2] += fTargetLengthOutsideExtra;
           if (fUseLBNFOptimConceptDesignHornA) info.fPosition[2] += 0.01*CLHEP::mm; // To be adjusted, if target length changes. 		      
         // or the position of the downstream support. 
	 }
	 std::cerr << " ...............Done Creating TargetNoSplitM1, length of mother " 
	           << lengthMotherNow << " length of TargetNoSplitM1 " << info.fParams[2] << std::endl
		   << " ...... fTargetSLengthGraphite " << fTargetSLengthGraphite
		   << std::endl << " ............. Z pos relative to mother  "  
	           << info.fPosition[2] << std::endl;
       } else {
          if (name == G4String("TargetNoSplitHeContainer")) { // 
            const LBNEVolumePlacementData *plInfoM = 
	                Find(name, G4String("TargetNoSplitM1"), G4String("Create"));
            info.fParams[0] = 0.; 
            info.fParams[1] = fTargetHeContTubeInnerRadius + fTargetHeContTubeThickness; 
            info.fParams[2] = plInfoM->fParams[2]- .005*CLHEP::mm;
            G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.*CLHEP::degree);
	    // November 7 : realized that I never changed the material of the long cooling pipe.. as (sort of agreed upon a year or two 
	    // ago..) that beryllimun would too expensive and hard to manage... 
            info.fPosition[2] = 0.; // possibly tweak for the margin...
	    G4Material *myMatTube = G4Material::GetMaterial(std::string("Titanium"));
// temporary revert to Beryllium, to check the effect.. Same thickness. Unrealistic, perhaps... 
//	    G4Material *myMatTube = G4Material::GetMaterial(std::string("Beryllium"));
            info.fCurrent = new G4LogicalVolume(aTube,myMatTube , volumeName); 
	    std::cerr << " Defined TargetNoSplitHeContainer, " << myMatTube->GetName() << ", with inner radius "  
	              << fTargetHeContTubeInnerRadius << " Thickness " << fTargetHeContTubeThickness << std::endl; 
            std::cerr << " Length Mother " << plInfoM->fParams[2] 
	              << " Inner Radius " << plInfoM->fParams[0] << " Outer Radius " << plInfoM->fParams[1] << std::endl; 
         }
          if (name == G4String("TargetNoSplitHelium")) { // 
            const LBNEVolumePlacementData *plInfoM = Find(name, G4String("TargetNoSplitHeContainer"), G4String("Create"));
            info.fParams[0] = 0.; 
            info.fParams[1] = fTargetHeContTubeInnerRadius; 
            info.fParams[2] = plInfoM->fParams[2]- .005*CLHEP::mm;
            G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.*CLHEP::degree);
            info.fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial(std::string("HeliumTarget")), volumeName); 
	    std::cerr << " Length of TargetNoSplitHelium " << info.fParams[2] 
	              << " outer radius for helium " << fTargetHeContTubeInnerRadius << std::endl;
            info.fPosition[2] = 0.; // possibly tweak for the margin... 
         }
          if ((name == G4String("TargetNoSplitSegment")) || 
	      (name == G4String("TargetNoSplitSegmentLeft")) ||
	      (name == G4String("TargetNoSplitSegmentRight")) ) { //
	      
            info.fParams[0] = fTargetFinContainerWidth + 0.025*CLHEP::mm; 
            info.fParams[1] = fTargetFinHeight + 2.0*fTargetCTubeOuterRadius + 0.025*CLHEP::mm; 
	    // To avoid having to place bits of graphit in the corner, extend the segment upwards/downwards 
	    // to completely encompass the cooling tubes. 
	    if (fUse1p2MW) info.fParams[1] += 2.0*fTargetCTubeOuterRadius;
	    // the container vessel is bigger. 
	    std::cerr << " Creating " << name << " Height " << info.fParams[1] << std::endl;
            info.fParams[2] = fTargetFinLength+ 0.95*fTargetFinSpacingLength ;
            G4Box* aBox = new G4Box(volumeName, info.fParams[0]/2., info.fParams[1]/2., info.fParams[2]/2.);
	    if (!fUse1p2MW) 
              info.fCurrent = new G4LogicalVolume(aBox, G4Material::GetMaterial(std::string("HeliumTarget")), volumeName); 
             else info.fCurrent = new G4LogicalVolume(aBox, G4Material::GetMaterial(std::string("Target")), volumeName); 
            info.fTypeName = G4String("Box");
         }
          if (name == G4String("TargetNoSplitCoolingTubeLast")) { // 
            info.fParams[0] = 0.; 
            info.fParams[1] = fTargetCTubeOuterRadius; 
            info.fParams[2] = fTargetFinLengthSplitUpstr - 0.025*CLHEP::mm;
            G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.*CLHEP::degree);
            info.fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial(std::string("Titanium")), volumeName); 
            info.fPosition[2] = fTargetFinHeight + 0.005*CLHEP::mm; // possibly tweak for the margin... 
         }
          if (name == G4String("TargetNoSplitCoolingTubeLastWater")) { // 
            info.fParams[0] = 0.; 
            info.fParams[1] = fTargetCTubeInnerRadius; 
            info.fParams[2] = fTargetFinLengthSplitUpstr - 0.03*CLHEP::mm;
            G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.*CLHEP::degree);
            info.fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial(std::string("Water")), volumeName); 
         }
          if ((name == G4String("TargetNoSplitSegmentLast")) || 
	      (name == G4String("TargetNoSplitSegmentLastLeft")) || 
	      (name == G4String("TargetNoSplitSegmentLastRight"))) { // 
            info.fParams[0] = fTargetFinContainerWidth + 0.025*CLHEP::mm; 
            info.fParams[1] = fTargetFinHeight + 2.0*fTargetCTubeOuterRadius + 0.025*CLHEP::mm; 
 	    if (fUse1p2MW) info.fParams[1] += 2.0*fTargetCTubeOuterRadius;
            info.fParams[2] = fTargetFinLengthSplitUpstr - 0.01*CLHEP::mm;
	    
            G4Box* aBox = new G4Box(volumeName, info.fParams[0]/2., info.fParams[1]/2., info.fParams[2]/2.);
	    if (!fUse1p2MW) 
              info.fCurrent = new G4LogicalVolume(aBox, G4Material::GetMaterial(std::string("HeliumTarget")), volumeName); 
             else info.fCurrent = new G4LogicalVolume(aBox, G4Material::GetMaterial(std::string("Target")), volumeName); 
             info.fTypeName = G4String("Box");
        }
	 //
       } 
      } // Downstream of the flange of the target canister. 
     // Upstream Stuff      
    }
     
//------------------------------------------------------------------------------------------------------------------------------------------------------------  
  // Design RAL Target <<-----------    
  //In case we want to use the RAL target, the data card /LBNE/det/fUseRALTGTv1 will implement the following chain instead of the one above    
  
  
  else {
     
// From this point onwards, we start defining the target helium containment tubes 
// We will stick to previous defined TargetNoSplit volume and go from there


      if (name.find("TargetNoSplit") != std::string::npos) {
      
      	    if(fInstallRALShortTarget){
		//fTargetOutHeContTubeStraightLength = 1001*CLHEP::mm;
		//fTargetOutHeContTubeTaperedLength = 500*CLHEP::mm;
		//fTargetCTubeLength = 1500*CLHEP::mm;

		fTargetCTubeLength = fRALSimpleTargetLength;
		// Straight tube section. Was ~1m, now extended to be close to horn cone start
		fTargetOutHeContTubeStraightLength = 1150.0*CLHEP::mm;
		fTargetOutHeContTubeTaperedLength = fTargetCTubeLength - fTargetOutHeContTubeStraightLength + 1.0*CLHEP::mm;

		// Set a minimum tapered section length if the target is too short
		if (fTargetOutHeContTubeTaperedLength < 0.0) {
		    fTargetOutHeContTubeTaperedLength = 10.0*CLHEP::mm;
		}

	    }

            std::cerr << " Using RAL configuration for the target and target cooling systems" << std::endl;
            
	    if (name == G4String("TargetNoSplitM1")){
	    
            std::cerr << "TargetNoSplitM1...: Defines the outermost helium containment vessel" << std::endl;

    //Defining the parameters that describe the tapered section of the Outer He Cont tube.
    		
	 	info.fParams.resize(5);
		info.fParams[0] =  0*CLHEP::mm;
		info.fParams[1] =  fTargetOutHeContTubeOuterRadius;
		info.fParams[2] =  0*CLHEP::mm;
		info.fParams[3] =  fTargetOutHeContTubeOuterRadiusTapered;
		info.fParams[4] =  fTargetOutHeContTubeTaperedLength; 
	 
	 G4Cons* Outersurface = new G4Cons("Outersurface", info.fParams[0], info.fParams[1], info.fParams[2],
	                        info.fParams[3], info.fParams[4]/2., 0.*CLHEP::mm, 360.0*CLHEP::mm);
	 
	 	LBNERunManager *pRunManager=static_cast<LBNERunManager*> (LBNERunManager::GetRunManager());
	 	const LBNEDetectorConstruction *pDetTmp = 
	 	   static_cast<const LBNEDetectorConstruction*> (pRunManager->GetUserDetectorConstruction());
	 	pDetTmp->SetRCoordOutOfTarget(fTargetOutHeContTubeOuterRadius); // mutable here, casting away constness... 
	 
	 
    //Defining the parameters that describe the straight cylindrical section of the Outer He Cont tube.

	   G4Tubs* aTube = new G4Tubs("section1", 0*CLHEP::mm, fTargetOutHeContTubeOuterRadius,
	  		 fTargetOutHeContTubeStraightLength/2., 0., 360.*CLHEP::degree);
			 
	   G4ThreeVector zTrans(0., 0., fTargetOutHeContTubeTaperedLength/2. + fTargetOutHeContTubeStraightLength/2.); 
	   G4Material *myMatTube = G4Material::GetMaterial(std::string("TitaniumG5"));	
	 
	   
    //Merging the straight and tapered section into a new volume		
    
	 G4UnionSolid* unionMoved = new G4UnionSolid("totaloutersurface", aTube, Outersurface, 0, zTrans);
	 
    //Defining the volume that describes the half spherical tip of the Outer He Cont tube.
    
	 G4Sphere* Sphere = new G4Sphere("Sphere", 0*CLHEP::mm, fTargetOutHeContTubeOuterSphericalEndCap, 0*CLHEP::degree,
	                    360*CLHEP::degree, 0*CLHEP::degree, 90*CLHEP::degree);

    //Defining the displacement zTrans2 of the half spherical volume w.r.t. the Outer He Cont tube.
	 
	 G4ThreeVector zTrans2(0., 0., fTargetOutHeContTubeTaperedLength + fTargetOutHeContTubeStraightLength/2.);
	
    //Merging the spherical section with the rest of the Outer He Cont tube.
     
	 G4UnionSolid* unionMoved2 = new G4UnionSolid("With spherical end", unionMoved, Sphere, 0, zTrans2); 
	 info.fCurrent = new G4LogicalVolume(unionMoved2 ,myMatTube ,volumeName); 
	 
	 	double lengthMotherNow = 0.; 
	 
	 
	 if (fUse1p2MWSmallTgt) {
	 
	   const LBNEVolumePlacementData *plInfo = 
	       Find(name, G4String("TargetHallAndHorn1"), G4String("Create")); 
	       
	   const LBNEVolumePlacementData *plInfoUp = Find(name, G4String("UpstreamTargetAssembly"), G4String("Create"));
	   	lengthMotherNow  =  plInfo->fParams[2];

	   info.fPosition[2] = -plInfo->fParams[2]/2. + plInfoUp->fParams[2] + 1.0*CLHEP::cm + info.fParams[2]/2.; 

           info.fPosition[2] += fTargetLengthOutsideExtra;
	 
	 } else { 
	 
	   const LBNEVolumePlacementData *plInfo = Find(name, G4String("TargetUpstrMTop"), G4String("Create"));
          
	   plInfo = Find(name, G4String("TargetHallAndHorn1"), G4String("Create"));
	   lengthMotherNow  =  plInfo->fParams[2];
	   
	   const LBNEVolumePlacementData *plInfoHorn = 
	             Find(name, G4String("Horn1PolyM1"), G4String("Create")); 
   
	   // Extra 1 cm offset to position start of target core at z = 0
	   info.fPosition[2] = -plInfoHorn->fParams[2]/2. + plInfoHorn->fPosition[2] + fTargetOutHeContTubeStraightLength/2. + 
	                        fTargetHeContTubeSmallConeLength + fTargetHeContTubeSmallCylLength + fRALTargetRing - 
	                        fTargetLengthOutsideHorn - 1.0*CLHEP::cm;
	 }
	   
	 std::cerr << " ...............Done Creating TargetNoSplitM1, length of mother " 
	           << lengthMotherNow << " length of TargetNoSplitM1 " << info.fParams[4] +
		   fTargetOutHeContTubeStraightLength + fTargetOutHeContTubeOuterSphericalEndCap << std::endl
		   << " ............. Z pos relative to mother  "  
	           << info.fPosition[2] << "; target length outside Horn = " << fTargetLengthOutsideHorn << std::endl;
        } 

	 else {
	      if (name == G4String("TargetNoSplitHeContainer")) { 
	// Looking for mother volumes that define the Z position of the inner helium container

        //Defining the parameters that will describe the inner helium tube	 
	      	info.fParams.resize(3);
              	info.fParams[0] = fTargetCTubeInnerRadius;
              	info.fParams[1] = fTargetCTubeOuterRadius; 
             	info.fParams[2] = fTargetCTubeLength;
		
		 
        //Constructing the volume
	      G4Tubs* InnerHeliumTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1],
	      			        info.fParams[2]/2., 0.*CLHEP::mm, 360.*CLHEP::degree);
	     
	//Determines the position of the TargetNoSplitHeContainer inner radius of the outer helium containment tube       
       
	      info.fPosition[2] = - fTargetOutHeContTubeStraightLength/2. + fTargetCTubeLength/2.;
	      
	      G4Material *myMatTube = G4Material::GetMaterial(std::string("TitaniumG5"));
	      
              info.fCurrent = new G4LogicalVolume(InnerHeliumTube ,myMatTube , volumeName); 
	      
	      std::cerr << " Defined TargetNoSplitHeContainer, " << myMatTube->GetName() << ", with inner radius "  
	                << fTargetCTubeInnerRadius << " Outer radius " << fTargetHeContTubeInnerRadius << std::endl; 
                       
	 }
	 
   // The TitaniumG5 ring between the helium containment tube and the simple target	 
	 
	   
	  if (name == G4String("TargetNoSplitCoolingTubeLast")) { 
   //Defining the section of the helium cooling tube that connects the bafflet to the target
	  
      	    const LBNEVolumePlacementData *plInfoM2 = 
	             Find(name, G4String("TargetNoSplitLargeConeHe"), G4String("Create"));                 	  
	  
   //Defining the parameters of the small cylindrical section between the target and bafflet
   
   	    info.fParams.resize(6);
	    
	    info.fParams[0]   = fSimpleTargetRadius; 
            info.fParams[1]   = fSimpleTargetRadius + fThicknessBafflet; 
            info.fParams[2]   = fTargetHeContTubeSmallCylLength;
	    info.fParams[3]   = fTargetHeContTubeSmallConeInnerRad;
	    info.fParams[4]   = fTargetHeContTubeSmallConeOuterRad;
	    info.fParams[5]   = fTargetHeContTubeSmallConeLength;
	    
	    
   //Cylinder and Cone that make up the section between the bafflet and target
   	    	    
            G4Tubs* SmallCyl  = new G4Tubs("Hetubebafflet", info.fParams[0], info.fParams[1], info.fParams[2]/2., 
	    		       	      0.*CLHEP::degree, 360.*CLHEP::degree);
            G4Cons* SmallCone = new G4Cons("Conical section Helium Cont Tube", info.fParams[3], info.fParams[4],
	    		   	      info.fParams[0], info.fParams[1], fTargetHeContTubeSmallConeLength/2., 
			              0.*CLHEP::degree, 360.0*CLHEP::degree);
    
    
	    G4ThreeVector zTrans(0., 0., info.fParams[2]/2. + info.fParams[5]/2.);

	    G4UnionSolid* HeSection = new G4UnionSolid("Helium Tube Conical", SmallCone, SmallCyl, 0, zTrans); 
	    
   //Define the position of the this section within the mother volume TargetNoSplitLargeCone
            
	    info.fPosition[2]  = plInfoM2->fParams[4]/2. - info.fParams[5]/2. - info.fParams[2] - fRALTargetRing;


	    info.fCurrent      = new G4LogicalVolume(HeSection, G4Material::GetMaterial(std::string("TitaniumG5")),
	    		         volumeName); 

	  }  
	  
	  if (name == G4String("TargetNoSplitLargeCone")) { 
	  
   //Defining the large conical section upstream of the helium cooling tube that houses the target (incomplete)
	  
	    const LBNEVolumePlacementData *plInfoM1 = 
	             Find(name, G4String("Horn1PolyM1"), G4String("Create"));
		     
	    const LBNEVolumePlacementData *plInfoM = 
	             Find(name, G4String("TargetNoSplitHeContainer"), G4String("Create"));
		     
  	    info.fParams.resize(5); 
	    
   //Defining the parameters of the large conical section upstream of the helium cooling tube 
	       
	    info.fParams[0]   = 0.;
            info.fParams[1]   = fTargetHeContTubeLargeConeOuterRad;
            info.fParams[2]   = plInfoM->fParams[0]; //ZP: fixed while addressing various compiler warnings. no effect on flux with OfficialEngDesignSept2021.mac geometry 
	    info.fParams[3]   = plInfoM->fParams[1]; 
	    info.fParams[4]   = fTargetHeContTubeLargeConeLength;

            G4Cons* LargeCone = new G4Cons("LargeCone", info.fParams[0], info.fParams[1], 
	    			info.fParams[2], info.fParams[3], info.fParams[4]/2., 
				0.*CLHEP::degree, 360.0*CLHEP::degree);
				
				
	    G4Tubs* bafflet = new G4Tubs(volumeName, 0., fTargetHeContTubeSmallConeInnerRad + 
	    		          fThicknessBafflet, fTargetHeContTubeBaffletLength/2., 0., 360.*CLHEP::degree);

	    
	    G4ThreeVector zTrans(0., 0., fTargetHeContTubeLargeConeLength/2. - fTargetHeContTubeBaffletLength/2.
	     				  - fTargetHeContTubeSmallCylLength - fTargetHeContTubeSmallConeLength - fRALTargetRing);
	    
	    G4SubtractionSolid* subtraction = new G4SubtractionSolid("LargeCone-Tube", LargeCone, bafflet, 0, zTrans);
				
    
	    // Defining the position of the large conical section upstream of the helium cooling tube.
	    // Extra 1 cm offset to position start of target core at z = 0
	    info.fPosition[2] = plInfoM1->fPosition[2] - plInfoM1->fParams[2]/2. + fTargetHeContTubeSmallConeLength +
		                fTargetHeContTubeSmallCylLength + fRALTargetRing - fTargetHeContTubeLargeConeLength/2. - 
		                fTargetLengthOutsideHorn - 1.0*CLHEP::cm;

	    info.fCurrent     = new G4LogicalVolume(subtraction, G4Material::GetMaterial(std::string("TitaniumG5")), 
	    		        volumeName); 

	  }  
	  
	  if (name == G4String("TargetNoSplitLargeConeHe")) { 
	    
   //Filling the large conical section upstream of the helium cooling tube that houses the target (incomplete) with
   //helium
	    
  	    info.fParams.resize(5);  
	      
	    info.fParams[0]   = 0;
            info.fParams[1]   = fTargetHeContTubeLargeConeInnerRad;
            info.fParams[2]   = 0; 
	    info.fParams[3]   = fTargetCTubeInnerRadius; 
	    info.fParams[4]   = fTargetHeContTubeLargeConeLength;
	    
            G4Cons* Cone      = new G4Cons("LargeCone", info.fParams[0], info.fParams[1], info.fParams[2],
	    		            info.fParams[3], info.fParams[4]/2., 0.*CLHEP::degree, 360.0*CLHEP::degree);
    
    
	    G4Tubs* bafflet = new G4Tubs(volumeName, info.fParams[0], fTargetHeContTubeSmallConeInnerRad + 
	    		          fThicknessBafflet, fTargetHeContTubeBaffletLength/2., 0., 360.*CLHEP::degree);

	    
	    G4ThreeVector zTrans(0., 0., fTargetHeContTubeLargeConeLength/2. - fTargetHeContTubeBaffletLength/2.
	     				  - fTargetHeContTubeSmallCylLength - fTargetHeContTubeSmallConeLength - fRALTargetRing);
	    
	    G4SubtractionSolid* subtraction = new G4SubtractionSolid("Cone-Tube", Cone, bafflet, 0, zTrans);
	    info.fPosition[2] = 0.; 
	    
	    info.fCurrent     = new G4LogicalVolume(subtraction, G4Material::GetMaterial(std::string("Helium")), 
	    			volumeName);

	  }  
	  
	  
	  if (name == G4String("TargetNoSplitM1Helium")){
	     
   //Filling the entire outer helium pipe with helium 
	     
	    const LBNEVolumePlacementData *plInfoM = 
	             Find(name, G4String("TargetNoSplitM1"), G4String("Create"));     
		    
            info.fParams.resize(5);
		
	    info.fParams[0]  =  0;   
	    info.fParams[1]  =  plInfoM->fParams[1] - 1*CLHEP::mm;  
	    info.fParams[2]  =  0;
	    info.fParams[3]  =  plInfoM->fParams[3] - 1*CLHEP::mm; 
	    info.fParams[4]  =  plInfoM->fParams[4]; 

    //Redefining all the separate parts that build up the outer helium containment tube and shrinking it by a small 
    //amount in order to fill it with helium.
	 
	    G4Cons* HeOuter  = new G4Cons("HeOuter", info.fParams[0], info.fParams[1], info.fParams[2],
				       info.fParams[3], info.fParams[4]/2., 0.*CLHEP::mm, 360.0*CLHEP::mm);
	 
	    G4Tubs* aTube    = new G4Tubs("section1", 0, info.fParams[1], fTargetOutHeContTubeStraightLength/2., 0., 360.*CLHEP::degree);
				
	 		G4ThreeVector zTrans(0., 0., info.fParams[4]/2. + fTargetOutHeContTubeStraightLength/2.); 
			
	    G4UnionSolid* unionMoved = new G4UnionSolid("totaloutersurface", aTube, HeOuter, 0, zTrans);
	 
	    G4Sphere* Sphere = new G4Sphere("Sphere", 0., fTargetOutHeContTubeOuterSphericalEndCap - 1*CLHEP::mm, 0*CLHEP::degree, 
	    					360*CLHEP::degree, 0*CLHEP::degree, 90*CLHEP::degree);
	 
	 
	    G4ThreeVector zTrans2(0., 0., fTargetOutHeContTubeTaperedLength + fTargetOutHeContTubeStraightLength/2.);
	 
	    G4UnionSolid* unionMoved2 = new G4UnionSolid("With spherical end", unionMoved, Sphere, 0, zTrans2); 
	    
	    
	    G4Material *myMatTube = G4Material::GetMaterial(std::string("Helium"));	

	    info.fCurrent    = new G4LogicalVolume(unionMoved2 ,myMatTube ,volumeName); 
		
	    info.fPosition[2]= 0.;

	 }
	
	    
	 if (name == G4String("TargetNoSplitCoolingTubeFirstMoth")) { // 
            const LBNEVolumePlacementData *plInfoM1 = 
	             Find(name, G4String("Horn1PolyM1"), G4String("Create")); 

    //Defining the mother volume for the bafflet
		         
            info.fParams[0] = 0;//fTargetHeContTubeSmallConeInnerRad; 
            info.fParams[1] = fTargetHeContTubeSmallConeInnerRad + fThicknessBafflet; 
            info.fParams[2] = fTargetHeContTubeBaffletLength;
            
	    G4Tubs* bafflet = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 
	    		               0., 360.*CLHEP::degree);
            info.fCurrent = new G4LogicalVolume(bafflet, G4Material::GetMaterial(std::string("TitaniumG5")), volumeName); 

	    // Extra 1 cm offset to position start of target core at z = 0
	    info.fPosition[2] = plInfoM1->fPosition[2] - plInfoM1->fParams[2]/2. - info.fParams[2]/2. - fTargetLengthOutsideHorn - 1.0*CLHEP::cm;
         
	 }   
	 
	 if (name == G4String("TargetNoSplitCoolingTubeFirstHelium")) { //
	
    //Filling the mother volume for the bafflet with helium

	    const LBNEVolumePlacementData *plInfoMoth = 
	             Find(name, G4String("TargetNoSplitCoolingTubeFirstMoth"), G4String("Create")); 
    
		         
            info.fParams[0] = 0.*CLHEP::mm; 
            info.fParams[1] = plInfoMoth->fParams[1] - fThicknessBafflet;

            info.fParams[2] = plInfoMoth->fParams[2];
            
	    G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2.,
	    			       0., 360.*CLHEP::degree);
            info.fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial(std::string("Helium")), volumeName); 
            
	    info.fPosition[2] = 0;

         }   
         
	     if (name == G4String("TargetNoSplitSimpleBafflet")) { // 
    //Creating the bafflet and cutting out the outward flanging part by doing a subtraction
 
	    	     const LBNEVolumePlacementData *plInfoM0 = 
	                 Find(name, G4String("TargetNoSplitCoolingTubeFirstMoth"), G4String("Create")); 
		     
	    	     info.fParams.resize(5);		
	                  
             	     info.fParams[0] = fSimpleTargetRadius; 
                     info.fParams[1] = fTargetBaffletOutRadius; 
                     info.fParams[2] = fTargetHeContTubeBaffletLength;
	             info.fParams[3] = fTargetBaffletLengthNoFlange;
               	     info.fParams[4] = fTargetBaffletFlangeLength;
            
	    	     G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2.,
	    		      	     0., 360.*CLHEP::degree);
	    	     G4Cons* Cone  = new G4Cons("Baffletflange", 0, info.fParams[0], 0, plInfoM0->fParams[1] - fThicknessBafflet, info.fParams[4]/2.,
		     	 0.*CLHEP::degree, 360.0*CLHEP::degree);
	    
	    		G4ThreeVector zTrans(0., 0., info.fParams[3]/2.);

	    		G4SubtractionSolid* subtraction = new G4SubtractionSolid("Tube-Cone", aTube, Cone, 0, zTrans);
	   
            		info.fCurrent = new G4LogicalVolume(subtraction, G4Material::GetMaterial(std::string("TitaniumG5")), 
	    		    volumeName); 
            
	    		info.fPosition[2] = 0.;
         		}  

    //Defining the outward flanging section of the bafflet

	 
	if (name == G4String("TargetNoSplitSimpleBaffletFlange")) { // 

	    	    const LBNEVolumePlacementData *plInfoM0 = 
	                  Find(name, G4String("TargetNoSplitCoolingTubeFirstHelium"), G4String("Create")); 
		
           		  info.fParams.resize(4);	
	        
	    		  info.fParams[0] = fSimpleTargetRadius; 
            		  info.fParams[1] = fTargetBaffletOutRadius;      
	    		  info.fParams[2] = fTargetHeContTubeBaffletLength;
    	     		  info.fParams[3] = fTargetBaffletFlangeLength;


	    		  G4Cons* Cone2 = new G4Cons("Conical section Helium Cont Tube", info.fParams[0] - fThicknessWall, 
	    		 		    info.fParams[0], plInfoM0->fParams[1], 
				  	    plInfoM0->fParams[1], info.fParams[3]/2., 0.*CLHEP::degree, 360.0*CLHEP::degree);
	     
           		  info.fCurrent = new G4LogicalVolume(Cone2, G4Material::GetMaterial(std::string("TitaniumG5")), volumeName); 
            
	   		  info.fPosition[2] = fTargetBaffletLengthNoFlange/2.;
         		  }
           
	if (name == G4String("TargetNoSplitBaffletCold")) { // 
	   
    //Defining cylindrical cooling tube that delivers the cold helium flow

	    const LBNEVolumePlacementData *plInfoM = 
	             Find(name, G4String("TargetNoSplitSimpleBafflet"), G4String("Create"));
	    const LBNEVolumePlacementData *plInfoM1 = 
	             Find(name, G4String("Horn1PolyM1"), G4String("Create"));
	  
	    info.fParams[0] = 0; 
            info.fParams[1] = fTargetHeContTubeSmallConeInnerRad + fThicknessBafflet; 
            info.fParams[2] = fTargetHeContTubeColdHeCurvature;
	  
   	    G4Torus* Torus = new G4Torus("Torus", info.fParams[0], info.fParams[1], info.fParams[2] ,0., M_PI/2.);
    
	    info.fCurrent = new G4LogicalVolume(Torus, G4Material::GetMaterial(std::string("TitaniumG5")), volumeName); 
    
	    // Describing the rotation and translation to connect the curved tube to the bafflet helium containment tube.
	    // Extra 1 cm offset to position start of target core at z = 0            
	    info.fPosition[1] = info.fParams[2];
	    info.fPosition[2] = plInfoM1->fPosition[2] - plInfoM1->fParams[2]/2. - plInfoM->fParams[2] - fTargetLengthOutsideHorn - 1.0*CLHEP::cm;
	    info.fRotationIsUnitMatrix = false;
	    info.fRotation.rotateY(3./2.*M_PI);
	    info.fRotation.rotateZ(M_PI/2.);
	    
	    
	    
	}

	if (name == G4String("TargetNoSplitBaffletColdHe")) { //
	 
	 
    //Filling the cylindrical cooling tube that delivers the cold helium flow with actual helium

	    info.fParams[0] = 0.*CLHEP::mm; 
            info.fParams[1] = fTargetHeContTubeSmallConeInnerRad; 
            info.fParams[2] = fTargetHeContTubeColdHeCurvature;
	  
   	    G4Torus* Torus = new G4Torus("Torus", info.fParams[0], info.fParams[1], info.fParams[2] ,0., M_PI/2.);
    
	    info.fCurrent = new G4LogicalVolume(Torus, G4Material::GetMaterial(std::string("Helium")), volumeName); 

	    info.fPosition[2] = 0;
        
	}
	
	if (name == G4String("TargetNoSplitRingTube")) {

    //Describing the small ring that separates the small conical + cylindrical helium section from the target 
	 	
	    info.fParams[0]  = 0.;
            info.fParams[1]  = fSimpleTargetRadius;
	 	
	    G4Tubs* RingTube = new G4Tubs("Ring", 0., info.fParams[1] + fThicknessBafflet, fRALTargetRing/2., 0., 360.*CLHEP::deg);

	    info.fPosition[2]= fTargetHeContTubeLargeConeLength/2. - fRALTargetRing/2.;

       	    info.fCurrent    = new G4LogicalVolume(RingTube, G4Material::GetMaterial(std::string("TitaniumG5")), 
	    			   volumeName); 

	 	std::cerr << "Placing the TitaniumG5 ring between the target and the helium tube. " <<std::endl;

	   }
	   
	
	if (name == G4String("TargetNoSplitDSSupportConnectionRing")) {
	    
             	     info.fParams[0] = 0; 
                     info.fParams[1] = fTargetOutHeContTubeOuterRadiusTapered; 
                     info.fParams[2] = fTargetDSSupportConnRing;
	    
	     G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2.,
	    		     0., 360.*CLHEP::degree);	    
	    
      	     G4Sphere* Sphere = new G4Sphere("Sphere", 0,
	                    fTargetOutHeContTubeOuterSphericalEndCap, 0*CLHEP::degree,
	                    360*CLHEP::degree, 0*CLHEP::degree, 90*CLHEP::degree);
	     

	     G4ThreeVector zTrans(0., 0., - fTargetDSSupportConnRing/2.);

	     G4SubtractionSolid* subtraction = new G4SubtractionSolid("Ring-Sphere", aTube, Sphere, 0, zTrans);

	     info.fCurrent = new G4LogicalVolume(subtraction, G4Material::GetMaterial(std::string("TitaniumG5")), volumeName); 
     
	     const LBNEVolumePlacementData *plInfoM1 = 
	             Find(name, G4String("Horn1PolyM1"), G4String("Create"));
		     
	     info.fPosition[2] = plInfoM1->fPosition[2] - plInfoM1->fParams[2]/2. + fTargetOutHeContTubeStraightLength + fTargetOutHeContTubeTaperedLength +
	      			fTargetHeContTubeSmallConeLength + fTargetHeContTubeSmallCylLength + fRALTargetRing +
				info.fParams[2]/2.;
	    
	   }	
	
	if (name == G4String("TargetNoSplitDSSupportAlRing")) {
	
                     info.fParams[0] = fTargetDSSupportAlRingInnerRad; 
                     info.fParams[1] = fTargetOutHeContTubeOuterRadiusTapered; 
                     info.fParams[2] = fTargetDSSupportAlRingThickness;
	    
	     G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2.,
	    		     0., 360.*CLHEP::degree);	    
	          	      
	     info.fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial(std::string("Aluminum")), volumeName); 
          
	     const LBNEVolumePlacementData *plInfoM1 = 
	             Find(name, G4String("Horn1PolyM1"), G4String("Create"));
		     
	     info.fPosition[2] = plInfoM1->fPosition[2] - plInfoM1->fParams[2]/2. + fTargetOutHeContTubeStraightLength + fTargetOutHeContTubeTaperedLength +
	      			fTargetHeContTubeSmallConeLength + fTargetHeContTubeSmallCylLength + fRALTargetRing + 
				fTargetDSSupportConnRing + info.fParams[2]/2.;	
	
	   } 
	   
	   	   
	if (name == G4String("TargetNoSplitDSSupportLargeCones")) {
	    
	            info.fParams.resize(10);
	 	    info.fParams[0] =  fTargetDSSupportSmallConeSmallInnerRad;   
		    info.fParams[1] =  fTargetDSSupportSmallConeSmallOuterRad;
		    info.fParams[2] =  fTargetDSSupportSmallConeLargeInnerRad;
         	    info.fParams[3] =  fTargetDSSupportSmallConeLargeOuterRad;
	            info.fParams[4] =  fTargetDSSupportSmallConeLength; 
		    
	            info.fParams[5] =  fTargetDSSupportLargeConeLargeInnerRad;
		    info.fParams[6] =  fTargetDSSupportLargeConeLargeOuterRad;
		    info.fParams[7] =  fTargetDSSupportLargeConeSmallInnerRad;
         	    info.fParams[8] =  fTargetDSSupportLargeConeSmallOuterRad;
	            info.fParams[9] =  fTargetDSSupportLargeConeLength; 
		
	    
	    
	    G4Cons* ConeL  = new G4Cons("DSSupportLargeCone", info.fParams[5], info.fParams[6], info.fParams[7], 
	     	info.fParams[8], info.fParams[9]/2., 0.*CLHEP::degree, 360.0*CLHEP::degree);  
		
	   
	    
	    G4Cons* ConeS  = new G4Cons("DSSupportSmallCone", info.fParams[0], info.fParams[1], info.fParams[2], 
	       	info.fParams[3], info.fParams[4]/2., 0.*CLHEP::degree, 360.0*CLHEP::degree);	    
	    
	    
	    G4ThreeVector zTrans2(0., 0., 27.5*CLHEP::mm/2. + fTargetDSSupportSmallConeLength/2.);
	    G4UnionSolid* UnionMovedx3 = new G4UnionSolid("DSSupportLConeRings", ConeL, ConeS, 0, zTrans2);	    
	
	    
	    	    
	    
	    
            const LBNEVolumePlacementData *plInfoM1 = 
	             Find(name, G4String("Horn1PolyM1"), G4String("Create"));
		     
	    info.fPosition[2] = plInfoM1->fPosition[2] - plInfoM1->fParams[2]/2. + fTargetOutHeContTubeStraightLength + fTargetOutHeContTubeTaperedLength +
	      			fTargetHeContTubeSmallConeLength + fTargetHeContTubeSmallCylLength + fRALTargetRing + 
				fTargetDSSupportConnRing + fTargetDSSupportAlRingThickness - info.fParams[9]/2.;
	
	    
	    
	    info.fCurrent = new G4LogicalVolume(UnionMovedx3, G4Material::GetMaterial(std::string("TitaniumG5")), volumeName); 

	   }
	   
	   /* if (name == G4String("TargetNoSplitDSSupportRingCone")) {
	    
	   //Thicknesses were given vertically, but there were angles that had to be taken into account
	   	    info.fParams.resize(5);

	    	    info.fParams[0] =  fTargetDSSupportLargeConeLargeOuterRad;// + 0.2*CLHEP::mm;   
		    info.fParams[1] =  info.fParams[0] + 2.0219*CLHEP::mm;
		    info.fParams[2] =  38.7298*CLHEP::mm - 2.0219*CLHEP::mm;//38.775*CLHEP::mm - 2.0219*CLHEP::mm;// + 0.2*CLHEP::mm;   
		    info.fParams[3] =  info.fParams[2] + 2.0219*CLHEP::mm;
		    info.fParams[4] =  10.*CLHEP::mm;
	    
	    G4Cons* ConeExt  = new G4Cons("DSSupportLargeConeExt", info.fParams[0], info.fParams[1]
	    			, info.fParams[2], info.fParams[3], info.fParams[4]/2., 0.*CLHEP::degree, 360.0*CLHEP::degree);		    
	    
	    const LBNEVolumePlacementData *plInfoM1 = 
	             Find(name, G4String("Horn1PolyM1"), G4String("Create"));
	    
            info.fPosition[2] = plInfoM1->fPosition[2] - plInfoM1->fParams[2]/2. + fTargetOutHeContTubeStraightLength + fTargetOutHeContTubeTaperedLength +
	      			fTargetHeContTubeSmallConeLength + fTargetHeContTubeSmallCylLength + fRALTargetRing + 
				fTargetDSSupportConnRing + fTargetDSSupportAlRingThickness + info.fParams[4]/2. -
				fTargetDSSupportLargeConeLength;	
	
	    info.fCurrent = new G4LogicalVolume(ConeExt, G4Material::GetMaterial(std::string("TitaniumG5")), volumeName); 	   
	   
	   } */
	
	if (name == G4String("TargetNoSplitDSSupportHeLargeCone")) {
	
	//Thicknesses were given vertically, but there were angles that had to be taken into account

	
        	    info.fParams.resize(5);
	 	    info.fParams[0] =  37.72*CLHEP::mm + 0.63850*CLHEP::mm;   
		    info.fParams[1] =  info.fParams[0] + 1.1705*CLHEP::mm;
		    info.fParams[2] =  28.5293*CLHEP::mm;
         	    info.fParams[3] =  info.fParams[2] + 1.1705*CLHEP::mm;
	            info.fParams[4] =  28.1*CLHEP::mm; 
		
	    
	    G4Cons* ConeL  = new G4Cons("DSSupportLargeConeHe", info.fParams[0], info.fParams[1], info.fParams[2], 
	     	info.fParams[3], info.fParams[4]/2., 0.*CLHEP::degree, 360.0*CLHEP::degree);
		
		
	    G4Cons* ConeS  = new G4Cons("DSSupportSmallConeHe", fTargetDSSupportSmallConeSmallInnerRad + 0.6092559*CLHEP::mm + 0.105796188*CLHEP::mm,
	    				fTargetDSSupportSmallConeSmallInnerRad + 0.6092559*CLHEP::mm + 0.105796188*CLHEP::mm + 3.960163786*CLHEP::mm, 26.6*CLHEP::mm + 0.6092559*CLHEP::mm, 
				     	26.6*CLHEP::mm + 0.6092559*CLHEP::mm + 3.960163*CLHEP::mm, 5.3*CLHEP::mm/2., 0.*CLHEP::degree, 360.0*CLHEP::degree);  
		
	    G4ThreeVector zTrans(0., 0., 5.3*CLHEP::mm/2. + info.fParams[4]/2.);		
	    
	    G4UnionSolid* RingplusConeHe = new G4UnionSolid("DSSupportLConeRingHe", ConeL, ConeS, 0, zTrans);
	  
	    info.fPosition[2] = 0.6*CLHEP::mm;
	    info.fCurrent = new G4LogicalVolume(RingplusConeHe, G4Material::GetMaterial(std::string("Helium")), volumeName); 

	
	
	   }
	
	 if (name == G4String("TargetNoSplitDSSupportInnerRing")) {
	
		    const LBNEVolumePlacementData *plInfoM1 = 
	             Find(name, G4String("Horn1PolyM1"), G4String("Create"));
		     
		    const LBNEVolumePlacementData *plInfoM2 = 
	             Find(name, G4String("TargetNoSplitDSSupportLargeCones"), G4String("Create"));
		     
		    info.fParams.resize(4);
	 	    info.fParams[0] =  2*CLHEP::mm;   
		    info.fParams[1] =  3*CLHEP::mm;
		    info.fParams[2] =  677*CLHEP::mm - plInfoM2->fParams[3];
		    info.fParams[3] =  677*CLHEP::mm - plInfoM2->fParams[6] - 2.0219*CLHEP::mm;
	   
		    G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2.,
	    		     0., 360.*CLHEP::degree);
		            
	    	    G4RotationMatrix* xRot = new G4RotationMatrix;
		    xRot->rotateX(M_PI/9.*rad); 
		    xRot->rotateY(+ M_PI/75.*rad); 
		    
		    G4RotationMatrix* xRot2 = new G4RotationMatrix;
		    xRot2->rotateX(2*M_PI/3.*rad); 
		    xRot2->rotateY(M_PI - 1/200.*M_PI); 	
  	
	            G4RotationMatrix* xRot3 = new G4RotationMatrix;
		    xRot3->rotateX(14*M_PI/18.*rad); 
		    xRot3->rotateY(M_PI/75.*rad - M_PI/100.*rad); 	

		    G4RotationMatrix* xRot4 = new G4RotationMatrix;
		    xRot4->rotateX(4*M_PI/3.*rad);
		    xRot4->rotateY(M_PI - 1/200.*M_PI); 	
		    
		    G4RotationMatrix* xRot5 = new G4RotationMatrix;
		    xRot5->rotateX(26*M_PI/18.*rad);
		    xRot5->rotateY(M_PI/75.*rad - M_PI/100.*rad); 	
		    	
		    G4ThreeVector zTrans(std::sin(M_PI/75.*rad)*info.fParams[2]/2.,
		    			std::sin(M_PI/9.)*(677*CLHEP::mm/2. + plInfoM2->fParams[6] + 2.0219*CLHEP::mm),
					-(1-std::cos(M_PI/9.))*(677*CLHEP::mm/2. + plInfoM2->fParams[6] + 2.0219*CLHEP::mm));	
		    		
		    G4ThreeVector zTrans2(1*CLHEP::mm + std::sin(M_PI/200.*rad)*info.fParams[2]/2.,
		    			std::sin(M_PI/3.)*(info.fParams[2]/2.+ plInfoM2->fParams[3]),
					-(info.fParams[3]/2. + plInfoM2->fParams[6]) - std::cos(M_PI/3.)*(info.fParams[2]/2. + plInfoM2->fParams[3]));			
		    
		    G4ThreeVector zTrans3(std::sin(M_PI/75.*rad + M_PI/100.*rad)*info.fParams[2]/2.,
		    			std::sin(2*M_PI/9.)*(info.fParams[3]/2.+ plInfoM2->fParams[6]),
					-(info.fParams[3]/2. + plInfoM2->fParams[6]) - (std::cos(2*M_PI/9.))*(info.fParams[3]/2. + plInfoM2->fParams[6]));
			
		    G4ThreeVector zTrans4(1*CLHEP::mm + std::sin(M_PI/200.*rad)*info.fParams[2]/2.,
		    			-std::sin(M_PI/3.)*(info.fParams[2]/2.+ plInfoM2->fParams[3]),
					-(info.fParams[3]/2. + plInfoM2->fParams[6]) - std::cos(M_PI/3.)*(info.fParams[2]/2. + plInfoM2->fParams[3]));
			
		    G4ThreeVector zTrans5(std::sin(M_PI/75.*rad + M_PI/100.*rad)*info.fParams[2]/2.,
		    			- std::sin(4*M_PI/9.)*(info.fParams[3]/2. + plInfoM2->fParams[6]),
					-(info.fParams[3]/2. + plInfoM2->fParams[6]) - (std::cos(4*M_PI/9.))*(info.fParams[3]/2. + plInfoM2->fParams[6]));
			
	            G4UnionSolid* Spikes = new G4UnionSolid("DSSupportSpikes", aTube, aTube, xRot2, zTrans2);	
			
		    G4UnionSolid* Spikes2 = new G4UnionSolid("DSSupportSpikes", Spikes, aTube, xRot4, zTrans4);
			
    		    G4UnionSolid* Spikes3 = new G4UnionSolid("DSSupportSpikes", Spikes2, aTube, xRot, zTrans);

		    G4UnionSolid* Spikes4 = new G4UnionSolid("DSSupportSpikes", Spikes3, aTube, xRot3, zTrans3);
		    
		    G4UnionSolid* Spikes5 = new G4UnionSolid("DSSupportSpikes", Spikes4, aTube, xRot5, zTrans5);

			
		    G4Tubs* OUTERRING = new G4Tubs(volumeName, 677*CLHEP::mm, 697*CLHEP::mm, 20*CLHEP::mm/2.,
	    		     0., 360.*CLHEP::degree);	
		     
		    G4RotationMatrix* xRot6 = new G4RotationMatrix;
		    xRot6->rotateY(- 3./2.*M_PI + 1/200.*M_PI);
		    
		    G4ThreeVector zTrans6(10*CLHEP::mm, 0., -(plInfoM2->fParams[6] + info.fParams[2]/2 - 5*CLHEP::mm));
		    
		    G4UnionSolid* Spikes6 = new G4UnionSolid("DSSupportSpikes", Spikes5, OUTERRING, xRot6, zTrans6);

		    
		    
		    G4ThreeVector zTrans7(- fTargetDSSupportAlRingThickness + fTargetDSSupportLargeConeLength, 0., -(plInfoM2->fParams[6] + info.fParams[2]/2 - 5*CLHEP::mm));

    	    
		    G4Cons* ConeExt  = new G4Cons("DSSupportLargeConeExt", fTargetDSSupportLargeConeLargeOuterRad, fTargetDSSupportLargeConeLargeOuterRad+2.0219*CLHEP::mm
	    			, 38.7298*CLHEP::mm - 2.0219*CLHEP::mm, 38.7298*CLHEP::mm, 10.*CLHEP::mm/2., 0.*CLHEP::degree, 360.0*CLHEP::degree);	
				
				
		    G4Cons* ConeExt2sub  = new G4Cons("DSSupportLargeConeExt", 0., fTargetDSSupportLargeConeLargeOuterRad, 0., 38.7298*CLHEP::mm, 10.*CLHEP::mm/2., 0.*CLHEP::degree, 360.0*CLHEP::degree);		
					    
	    
			
		    G4UnionSolid* Spikes7 = new G4UnionSolid("DSSupportSpikes", Spikes6, ConeExt, xRot6, zTrans7);

	    	    G4SubtractionSolid* subtraction = new G4SubtractionSolid("Ring-Sphere", Spikes7, ConeExt2sub, xRot6, zTrans7);

		    
		    
		    info.fCurrent = new G4LogicalVolume(subtraction, G4Material::GetMaterial(std::string("TitaniumG5")), volumeName);  




		    info.fPosition[2] = plInfoM1->fPosition[2] - plInfoM1->fParams[2]/2. + fTargetOutHeContTubeStraightLength + fTargetOutHeContTubeTaperedLength +
	      			fTargetHeContTubeSmallConeLength + fTargetHeContTubeSmallCylLength + fRALTargetRing + 
				fTargetDSSupportConnRing + fTargetDSSupportAlRingThickness - info.fParams[1]/2.;
		    info.fPosition[0] = plInfoM2->fParams[6] + info.fParams[2]/2 - 5*CLHEP::mm;
		    
		    info.fRotationIsUnitMatrix = false;
	    	    info.fRotation.rotateY(3./2.*M_PI - 1/200.*M_PI);
		    
	   }
       }   
      } // Downstream of the flange of the target canister. 
     // Upstream Stuff 
    }
    }     
      
  //In case we want to use the RAL target, the data card /LBNE/det/fUseRALTGTv1 will implement the following chain instead of the one above    
    
    //
    // October November 2016: rename a few volume to make it clearer. 
    //
     if (name == G4String("TargetNormalCoolingTube")) { // 
       info.fParams[0] = 0.; 
       info.fParams[1] = fTargetCTubeOuterRadius; 
       info.fParams[2] = fTargetFinLength+ 0.9*fTargetFinSpacingLength ;
       G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.*CLHEP::degree);
       info.fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial(std::string("Titanium")), volumeName); 
       info.fPosition[1] = fTargetFinHeight - fTargetCTubeOuterRadius + 0.005*CLHEP::mm; // No longer in use..  
     }

     if (name == G4String("TargetNormalCoolingTubeWater")) { // 
       info.fParams[0] = 0.; 
       info.fParams[1] = fTargetCTubeInnerRadius; 
       info.fParams[2] = fTargetFinLength+ 0.9*fTargetFinSpacingLength ;
       G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.*CLHEP::degree);
       info.fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial(std::string("Water")), volumeName); 
     }
     if (name == G4String("TargetWWingsCoolingTube")) { // 
       info.fParams[0] = 0.; 
       info.fParams[1] = fTargetCTubeOuterRadius; 
       info.fParams[2] = fTargetFinLength - 0.150*CLHEP::mm; 
       G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.*CLHEP::degree);
       info.fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial(std::string("Titanium")), volumeName); 
       info.fPosition[1] = fTargetFinHeight - fTargetCTubeOuterRadius + 0.005*CLHEP::mm; // possibly tweak for the margin... 
     }
     if (name == G4String("TargetWWingsCoolingTubeWater")) { // 
       info.fParams[0] = 0.; 
       info.fParams[1] = fTargetCTubeInnerRadius; 
       info.fParams[2] = fTargetFinLength  - 0.150*CLHEP::mm;
       G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.*CLHEP::degree);
       info.fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial(std::string("Water")), volumeName); 
     }

//    
// December 2013 : Reverting back to a much simple target. 
       
       if (name == G4String("TargetSimpleUpstrTube")) { // 
          info.fParams[0] = 0.; 
          info.fParams[1] = fSimpleTargetRadius; 
	  info.fParams[2] = fTargetSLength; // To be recommissioned, August 28 2014. 
          G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.*CLHEP::degree);
          info.fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial(std::string("Target")), volumeName); 
          // at (0.,0., 0.) 
       }
       if (name == G4String("TargetSimpleUpstrBox")) { // 
          info.fParams[0] = fSimpleTargetWidth; 
          info.fParams[1] = fSimpleTargetHeight; 
	  info.fParams[2] = fTargetSLength;
          G4Box* aBox = new G4Box(volumeName, info.fParams[0]/2., info.fParams[1]/2., info.fParams[2]/2.);
          info.fCurrent = new G4LogicalVolume(aBox, G4Material::GetMaterial(std::string("Target")), volumeName); 
          // at (0.,0., 0.) 
       }

       if (name == G4String("TargetSimpleDownstrTube")) { //  Obsolete.. 
          info.fParams[0] = 0.; 
          info.fParams[1] = fSimpleTargetRadius; 
          info.fParams[2] = fTargetSLengthGraphite - fTargetLengthOutsideHorn ;
          G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.*CLHEP::degree);
          info.fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial(std::string("Target")), volumeName); 
          // at (0.,0., 0.) 
       }
       if (name == G4String("TargetSimpleDownstrBox")) { // 
          info.fParams[0] = fSimpleTargetWidth; 
          info.fParams[1] = fSimpleTargetHeight; 
          info.fParams[2] = fTargetSLengthGraphite - fTargetLengthOutsideHorn ;
          G4Box* aBox = new G4Box(volumeName, info.fParams[0]/2., info.fParams[1]/2., info.fParams[2]/2.);
          info.fCurrent = new G4LogicalVolume(aBox, G4Material::GetMaterial(std::string("Target")), volumeName); 
          // at (0.,0., 0.) 
       }

//Quynh added for multisphere.
       if (name == G4String("TargetMultiSphere")) { 
          info.fParams[0] = 0.; 
          info.fParams[1] = fMultiSphereTargetRadius; 
          info.fParams[2] = 0. ; 
          G4Sphere* aSphere = new G4Sphere(volumeName,
                                         info.fParams[0],//inner radius = 0
                                         info.fParams[1],//outer radius
                                         0.,360.*CLHEP::degree,0.,180.*CLHEP::degree); //Phi and Theta angles
          info.fCurrent = new G4LogicalVolume(aSphere, G4Material::GetMaterial(std::string("Target")), volumeName); 
          
       }
    //
    // Bits and pieces for the target itself. 
    //
    if (name == G4String("TargetFinVert")) { // 
            info.fParams[0] = fTargetFinWidth; 
            info.fParams[1] = fTargetFinHeight - 2.0*fTargetCTubeOuterRadius - 0.05*CLHEP::mm; 
            info.fParams[2] = fTargetFinLength ;
            G4Box* aBox = new G4Box(volumeName, info.fParams[0]/2, info.fParams[1]/2, info.fParams[2]/2.);
            info.fCurrent = new G4LogicalVolume(aBox, G4Material::GetMaterial(std::string("Target")), volumeName); 
            info.fTypeName = G4String("Box");
    }
    // October-November 2016: obsolote volume. 
    if (name == G4String("TargetFinVertExtra")) { //  Extra pieces to be place left and right of the center
             // of the cooling tube. This extends the target transversely 
	    if (fTargetFinExtraWidth < 0.) {
                  std::ostringstream mStrStr;
                  mStrStr << " Volume named " << name << " can not be handled, negative dimension  ";
                  G4String mStr(mStrStr.str());
                  G4Exception("LBNEVolumePlacements::Create", " ", FatalErrorInArgument, mStr.c_str()); 
	    }                   
            info.fParams[0] = fTargetFinExtraWidth; 
            info.fParams[1] = fTargetFinHeight - 0.05*CLHEP::mm; 
            info.fParams[2] = fTargetFinLength ;
            G4Box* aBox = new G4Box(volumeName, info.fParams[0]/2, info.fParams[1]/2, info.fParams[2]/2.);
            info.fCurrent = new G4LogicalVolume(aBox, G4Material::GetMaterial(std::string("Target")), volumeName); 
            info.fTypeName = G4String("Box");
    }
    if (name == G4String("TargetFinVertHeliumSide")) { //  The fin container is made of graphite, or whatever target material  
       // if so, we must replace some of back with helium, if the nominal target Fin width is smaller 
       // then the cooling tube radius, which sets the size of the container. 
            const double widthHe = 2.0*fTargetCTubeOuterRadius - fTargetFinWidthRequired - 0.005*CLHEP::mm; 
	    if (widthHe < 0.) {
                  std::ostringstream mStrStr;
                  mStrStr << " Volume named " << name << " can not be handled, negative dimension  ";
//                  G4String mStr(mStrStr.str());
//                  G4Exception("LBNEVolumePlacements::Create", " ", FatalErrorInArgument, mStr.c_str()); 
//  July 2017, can not run the CDR case due to this error..   False error, no need for this complication. 
//  I presume
                 return 0;
	    }                   
            info.fParams[0] = widthHe; 
            info.fParams[1] = fTargetFinHeight - 0.07*CLHEP::mm; 
            info.fParams[2] = fTargetFinLength ;
	    // exclude the round corners.. They will already filled with Helium  This is getting out of hand!.. 
	    
	    if (fUseRoundedTargetFins) {
	       info.fParams[2] -= 2.0*fTargetFinWidthRequired - 0.001*CLHEP::mm;
	    }
 	    std::cerr << " Creating TargetFinVertHeliumSide, width .." << widthHe 
	              << " heigth " <<  info.fParams[1] << std::endl;
           G4Box* aBox = new G4Box(volumeName, info.fParams[0]/2, info.fParams[1]/2, info.fParams[2]/2.);
            info.fCurrent = new G4LogicalVolume(aBox, G4Material::GetMaterial(std::string("HeliumTarget")), volumeName); 
            info.fTypeName = G4String("Box");
    }
    if (name.find("TargetFinVertHeliumRounded") != std::string::npos) { //  We carve out the rounded edges
       // We create 4 distinct volumes, because their orientation differ. 
       // all of them carved out the same box 
       info.fParams[0] = fTargetFinContainerWidth - 0.005*CLHEP::mm; 
       info.fParams[1] = fTargetFinWidthRequired;
       info.fParams[2] = fTargetFinHeight - 0.010*CLHEP::mm; // Along z. We'll rotate once the volume subtraction is done.
       std::string aCuboidName(name); aCuboidName += std::string("_Cuboid");
        // Not really a cuboid, only if 12 mm target width       
       G4Box* aCuboid = new G4Box(aCuboidName, info.fParams[0]/2, info.fParams[1]/2, info.fParams[2]/2.);
       info.fParams.resize(10);
       info.fParams[3] = 0.; 
       info.fParams[4] = fTargetFinWidthRequired; 
       info.fParams[5] = fTargetFinHeight - 0.0076*CLHEP::mm;
       if (name == G4String("TargetFinVertHeliumRoundedDownstrLeft")) {
         info.fParams[6] = 90.*CLHEP::degree;
	 info.fParams[7] = 180.*CLHEP::degree;
	 info.fParams[8] = info.fParams[0]/2.;
	 info.fParams[9] = -info.fParams[1]/2.;
       } else  if (name == G4String("TargetFinVertHeliumRoundedDownstrRight")) {
         info.fParams[6] = 0.*CLHEP::degree;
	 info.fParams[7] = 90.*CLHEP::degree;
	 info.fParams[8] = -info.fParams[0]/2.;
	 info.fParams[9] = -info.fParams[1]/2.;
       } else if (name == G4String("TargetFinVertHeliumRoundedUpstrRight")) {
         info.fParams[6] = 270.*CLHEP::degree;
	 info.fParams[7] = 360.*CLHEP::degree;
	 info.fParams[8] = -info.fParams[0]/2.;
	 info.fParams[9] = info.fParams[1]/2.;
       } else  if (name == G4String("TargetFinVertHeliumRoundedUpstrLeft")) {
         info.fParams[6] = 180.*CLHEP::degree;
	 info.fParams[7] = 270.*CLHEP::degree;
	 info.fParams[8] = info.fParams[0]/2.;
	 info.fParams[9] = info.fParams[1]/2.;
       }
       std::string aRodName(name); aRodName += std::string("_Rod");       
       G4Tubs* aRod = new G4Tubs(aRodName, info.fParams[3], info.fParams[4], info.fParams[5]/2., info.fParams[6], info.fParams[7]);
       G4ThreeVector xyTrans(info.fParams[8], info.fParams[9], 0.); 
       G4RotationMatrix Ra;
       G4Transform3D transform(Ra, xyTrans);  
       G4SubtractionSolid* subtraction = new G4SubtractionSolid("Box-Cylinder", aCuboid, aRod, transform);
       info.fCurrent = new G4LogicalVolume(subtraction, G4Material::GetMaterial(std::string("HeliumTarget")), volumeName); 
       info.fTypeName = G4String("Subtration");
       std::cerr << " Target Rounded Corners, defined for name " << name 
                 << " Params ";
       for (int k=0; k != 10; k++) std::cerr << " " << info.fParams[k];
       std::cerr << std::endl; 
    }

    // Oct. November 2016 
    if (name.find("TargetFinVertTargetCutV2") != std::string::npos) { //  We carve out the Cut edges
       // for the cooling tubes.  
       // We create 4 distinct volumes, because the cut for pipe. Unlike above, no need to rotate. 
       // but volume subtraction is needed for the cooling pipe.  
       // all of them carved out the same box 
       info.fParams[0] = fTargetFinWidth;
       info.fParams[1] = fTargetFinHeight;
       info.fParams[2] = fTargetFinLength - 0.010*CLHEP::mm;
       std::string aCuboidName(name); aCuboidName += std::string("_Cuboid");
        // Not really a cuboid, only if 12 mm target width       
       G4Box* aCuboid = new G4Box(aCuboidName, info.fParams[0]/2, info.fParams[1]/2, info.fParams[2]/2.);
       info.fParams.resize(8);
       info.fParams[3] = 0.; 
       info.fParams[4] = fTargetCTubeOuterRadius + 0.075*CLHEP::mm; 
       const double cTubeShift =  info.fParams[4] - 0.5*fTargetFinWidth + 0.500*CLHEP::mm; 
       info.fParams[5] = fTargetFinLength - 0.010*CLHEP::mm;
       if (name == G4String("TargetFinVertTargetCutV2UpLeft")) {
	 info.fParams[6] = -cTubeShift;
	 info.fParams[7] = +info.fParams[1]/2.;
	 // Now milling the graphite 
       } else  if (name == G4String("TargetFinVertTargetCutV2UpRight")) {
	 info.fParams[6] = +cTubeShift ;
	 info.fParams[7] = +info.fParams[1]/2.;
       } else if (name == G4String("TargetFinVertTargetCutV2DwnLeft")) {
	 info.fParams[6] = -cTubeShift;
	 info.fParams[7] = -info.fParams[1]/2.;
       } else  if (name == G4String("TargetFinVertTargetCutV2DwnRight")) {
	 info.fParams[6] = cTubeShift;
	 info.fParams[7] = -info.fParams[1]/2.;
       }
       std::string aRodName(name); aRodName += std::string("_Rod");       
       G4Tubs* aRod = new G4Tubs(aRodName, info.fParams[3], info.fParams[4], info.fParams[5]/2., 0., 360.*CLHEP::degree);
       G4ThreeVector xyTrans(info.fParams[6], info.fParams[7], 0.); 
       G4RotationMatrix Ra;
       G4Transform3D transform(Ra, xyTrans);  
       G4SubtractionSolid* subtraction = new G4SubtractionSolid("Box-Cylinder", aCuboid, aRod, transform);
       info.fCurrent = new G4LogicalVolume(subtraction, G4Material::GetMaterial(std::string("Target")), volumeName); 
       info.fTypeName = G4String("Subtration");
       std::cerr << " Target Graphite, defined for name " << name 
                 << " Params ";
       for (int k=0; k != 8; k++) std::cerr << " " << info.fParams[k];
       std::cerr << std::endl; 
    }

    if (name.find("TargetWWingCylinder") != std::string::npos) { //  These are the upstream fins. 
     // see also parameters. fTargetNumFinsWithWings
     // used in LBNEVolumePlacements::PlaceFinalUpstrTarget1p2MW, Conceptual design for HornA. 
     //
     info.fParams[0] = 0.; 
     info.fParams[1] = fTargetFinWWingRadius; 
     info.fParams[2] =  fTargetFinLength  - 0.100*CLHEP::mm; // they won't be rounded, so make them a bit shorter. 
     // P.L., minor input to the desgin, in absence of real drawing. 
     info.fParams.resize(9);
     info.fParams[3] = 0.; 
     info.fParams[4] = fTargetCTubeOuterRadius + 0.150*CLHEP::mm; 
     const double cTubeShift = fTargetCTubeOuterRadius + 0.5*CLHEP::mm + 0.025*CLHEP::mm; // Per phone discussion with 
     // Cory C., November 4 2016 
     info.fParams[5] = fTargetFinLength + 0.300*CLHEP::mm; //length can be extended.. 
     if (name == G4String("TargetWWingCylinderUpLeft")) {
	 info.fParams[6] = -cTubeShift;
	 info.fParams[7] = +info.fParams[1] - 0.025*CLHEP::mm;
	 info.fParams[8] = M_PI/2.;
	 // Now milling the graphite 
     } else  if (name == G4String("TargetWWingCylinderUpRight")) {
	 info.fParams[6] = +cTubeShift ;
	 info.fParams[7] = +info.fParams[1] - 0.025*CLHEP::mm;
	 info.fParams[8] = 0.;
     } else if (name == G4String("TargetWWingCylinderDwnLeft")) {
	 info.fParams[6] = -cTubeShift;
	 info.fParams[7] = -info.fParams[1] + 0.025*CLHEP::mm;
	 info.fParams[8] = M_PI;
     } else  if (name == G4String("TargetWWingCylinderDwnRight")) {
	 info.fParams[6] = cTubeShift;
	 info.fParams[7] = -info.fParams[1] + 0.025*CLHEP::mm;
	 info.fParams[8] = 3.0*M_PI/2.;
     }
     G4Tubs* aTub = new G4Tubs(volumeName, info.fParams[0]/2, info.fParams[1], 
                                    info.fParams[2]/2., info.fParams[8], 90.*CLHEP::degree);
     std::string aRodName(name); aRodName += std::string("_Rod");	
     G4Tubs* aRod = new G4Tubs(aRodName, info.fParams[3], info.fParams[4], 
                               info.fParams[5]/2., 0., 360.*CLHEP::degree);
     G4ThreeVector xyTrans(info.fParams[6], info.fParams[7], 0.); 
     G4RotationMatrix Ra;
     G4Transform3D transform(Ra, xyTrans);  
     G4SubtractionSolid* subtraction = new G4SubtractionSolid("Cylinder-Cylinder", aTub, aRod, transform);
     info.fCurrent = new G4LogicalVolume(subtraction, G4Material::GetMaterial(std::string("Target")), volumeName); 
     info.fTypeName = G4String("Subtration");
     std::cerr << " Target Graphite, defined for name " << name 
     	       << " Params ";
     for (int k=0; k != 9; k++) std::cerr << " " << info.fParams[k];
     std::cerr << std::endl; 
    }

    if (name == G4String("TargetFinVertLastHeliumSide")) { //  The fin container might be made of graphite. 
       // if so, we must replace some of back with helium, if the nominal target Fin width is smaller 
       // then the cooling tube radius, which sets the size of the container. 
            const double widthHe = 2.0*fTargetCTubeOuterRadius - fTargetFinWidth - 0.005*CLHEP::mm; 
	    if (widthHe < 0.) {
                  std::ostringstream mStrStr;
                  mStrStr << " Volume named " << name << " can not be handled, negative dimension  ";
                  G4String mStr(mStrStr.str());
                  G4Exception("LBNEVolumePlacements::Create", " ", FatalErrorInArgument, mStr.c_str()); 
	    }                   
            info.fParams[0] = widthHe; 
            info.fParams[1] = fTargetFinHeight - 0.07*CLHEP::mm; 
            info.fParams[2] =  fTargetFinLengthSplitUpstr  - 0.02*CLHEP::mm;
            G4Box* aBox = new G4Box(volumeName, info.fParams[0]/2, info.fParams[1]/2, info.fParams[2]/2.);
            info.fCurrent = new G4LogicalVolume(aBox, G4Material::GetMaterial(std::string("HeliumTarget")), volumeName); 
            info.fTypeName = G4String("Box");
    }

    if (name == G4String("TargetFinHorizontal")) { // only one of those, fixed size  
            info.fParams[0] = 62.0*CLHEP::mm; 
            info.fParams[1] = fTargetFinWidth; 
            info.fParams[2] = fTargetFinLength ;
            G4Box* aBox = new G4Box(volumeName, info.fParams[0]/2, info.fParams[1]/2, info.fParams[2]/2.);
            info.fCurrent = new G4LogicalVolume(aBox, G4Material::GetMaterial(std::string("Target")), volumeName); 
	    info.fPosition[0] = -info.fParams[0]/2. + 10.0*CLHEP::mm; // Russian drawing 7589-00-00 
            const LBNEVolumePlacementData *plInfo = Find(name, G4String("TargetUpstrM0"), G4String("Create"));
	    info.fPosition[0] = -info.fParams[0]/2.0 + 10.*CLHEP::mm;
	    info.fPosition[1] = 0.;
	    info.fPosition[2] = -1.0*plInfo->fParams[2]/2.0 + fTargetUpstrUpstrMargin +
	                         fTargetUpstrPlateThick + fTargetCanLength + fTargetDownstrCanFlangeThick
				 - 100.0*CLHEP::mm; // Russian drawing 7589-00-00 
            info.fTypeName = G4String("Box");
      } 

    if (name == G4String("TargetFinVertUpstrLast")) { // 
            info.fParams[0] = fTargetFinWidth; 
            info.fParams[1] = fTargetFinHeight - 2.0*fTargetCTubeOuterRadius - 0.1*CLHEP::mm; 
            info.fParams[2] = fTargetFinLengthSplitUpstr  - 0.02*CLHEP::mm; // 20 micron safety. 
            G4Box* aBox = new G4Box(volumeName, info.fParams[0]/2, info.fParams[1]/2, info.fParams[2]/2.);
            info.fCurrent = new G4LogicalVolume(aBox, G4Material::GetMaterial(std::string("Target")), volumeName);
            info.fTypeName = G4String("Box");
 // despite being a single copy, do the placement in a separate method. 	    
    }

    if (name == G4String("TargetFinVertExtraLast")) { //  Extra pieces to be place left and right of the center
             // of the cooling tube. This extends the target transversely 
	    if (fTargetFinExtraWidth < 0.) {
                  std::ostringstream mStrStr;
                  mStrStr << " Volume named " << name << " can not be handled, negative dimension  ";
                  G4String mStr(mStrStr.str());
                  G4Exception("LBNEVolumePlacements::Create", " ", FatalErrorInArgument, mStr.c_str()); 
	    }                   
            info.fParams[0] = fTargetFinExtraWidth; 
            info.fParams[1] = fTargetFinHeight - 2.0*fTargetCTubeOuterRadius - 0.05*CLHEP::mm; 
            info.fParams[2] = fTargetFinLengthSplitUpstr  - 0.02*CLHEP::mm; // 20 micron safety.;
            G4Box* aBox = new G4Box(volumeName, info.fParams[0]/2, info.fParams[1]/2, info.fParams[2]/2.);
            info.fCurrent = new G4LogicalVolume(aBox, G4Material::GetMaterial(std::string("Target")), volumeName); 
            info.fTypeName = G4String("Box");
     }	    

    // Adding 4 new small volumes to include the bit of graphite locate on each of the 4 corner 
    // Oct. 29 2013: 
    // Adding them as well for the last target segment, of the upstream section which has a different length. 
    // Perhaps an overzealous choice: there will also be 4 more such volumes for the first 
    // target segments of the downstream part of the target. 
     if (name.find("TargetFinVertCorner") != std::string::npos) { // 
       if (fUse1p2MW) {
//              this->declareTargetFinVertCorners(info); // simply to avoid too much code in this method. See LBNEVolumePlacementsAdd.cc
// Obsolete.. 
       } else { 
         info.fParams.resize(7);
         info.fParams[0] = fTargetFinContainerWidth/2. - 0.025*CLHEP::mm; 
         info.fParams[1] = fTargetCTubeOuterRadius - 0.025*CLHEP::mm; 
         info.fParams[2] = fTargetFinLength ;
 	 info.fParams[3] = 0.;
	 info.fParams[4] = fTargetCTubeOuterRadius + 0.250*CLHEP::mm;
	 info.fParams[5] = fTargetFinLength ;
	 if (name.find("TargetFinVertCornerUpstrLast") != std::string::npos) {
	   info.fParams[2] = fTargetFinLengthSplitUpstr  - 0.02*CLHEP::mm;
	   info.fParams[5] = fTargetFinLengthSplitUpstr  - 0.02*CLHEP::mm;
	 }
	 if (name.find("TargetFinVertCornerDownstrFirst") != std::string::npos) {
	   info.fParams[2] = fTargetFinLengthSplitDwnstr  - 0.02*CLHEP::mm;
	   info.fParams[5] = fTargetFinLengthSplitDwnstr  - 0.02*CLHEP::mm;
	 }
         G4Box* aBox = new G4Box(volumeName+G4String("Box"), 
	 			 info.fParams[0]/2, info.fParams[1]/2, info.fParams[2]/2.);
	 
	 G4Tubs* aTubs = new G4Tubs(volumeName+G4String("Tube"), 
	                            info.fParams[3], info.fParams[4], info.fParams[5]/2., 0., 360.0*CLHEP::degree);
	 G4ThreeVector trans(0., 0., 0.);
        if (name.find("UpLeft") != std::string::npos) { //
	    trans[0] = fTargetFinContainerWidth/4.; trans[1] = fTargetCTubeOuterRadius/2.; 
	} else if (name.find("UpRight") != std::string::npos) { 
	    trans[0] = -fTargetFinContainerWidth/4.; trans[1] = fTargetCTubeOuterRadius/2.;
	} else if (name.find("DwnLeft") != std::string::npos) {
	    trans[0] = fTargetFinContainerWidth/4.; trans[1] = -fTargetCTubeOuterRadius/2.;
	} else if (name.find("DwnRight") != std::string::npos) {
	    trans[0] = -fTargetFinContainerWidth/4.; trans[1] = -fTargetCTubeOuterRadius/2.;
	}    
	G4RotationMatrix unitMatrix;			
        G4Transform3D transform(unitMatrix, trans);
	G4SubtractionSolid *aRoundCorner = new G4SubtractionSolid(volumeName, aBox, aTubs, transform);  		
        info.fCurrent = new G4LogicalVolume(aRoundCorner, G4Material::GetMaterial(std::string("Target")), volumeName); 
        info.fTypeName = G4String("G4SubtractionSolid");
      }
    }  

    if (name == G4String("TargetAlignmentRingRight")) { // 
	    info.fParams.resize(5);
            info.fParams[0] = fTargetAlignRingInnerRadius;
            info.fParams[1] = fTargetAlignRingOuterRadius; 
            info.fParams[2] = fTargetAlignRingThick;
	    info.fParams[3] = M_PI/2. + fTargetAlignRingCutAngle ;
	    info.fParams[4] = M_PI - 2.0*fTargetAlignRingCutAngle ;
	    G4Tubs* aTubs = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2.,
				 info.fParams[3],   info.fParams[4]  );
            info.fCurrent =
	      new G4LogicalVolume(aTubs, G4Material::GetMaterial(fTargetAlignRingMaterial), volumeName);

//	    std::cerr << " Created TargetAlignmentRingRight, Params " ;
//	    for (size_t k=0; k!=5; k++) std::cerr << " " <<  info.fParams[k] << " / ";
//	    std::cerr << " dphi " << aTubs->GetDeltaPhiAngle();
//	    std::cerr << std::endl;
 // Multiple copies.. 
 	    
    }

    if (name == G4String("TargetAlignmentRingLeft")) { // 
	    info.fParams.resize(5);
            info.fParams[0] = fTargetAlignRingInnerRadius;
            info.fParams[1] = fTargetAlignRingOuterRadius; 
            info.fParams[2] = fTargetAlignRingThick;
	    info.fParams[3] = -M_PI/2. +  fTargetAlignRingCutAngle + 2.0*M_PI;
	    info.fParams[4] = M_PI - 2.0*fTargetAlignRingCutAngle ;
            G4Tubs* aTubs = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2.,
	                           info.fParams[3],   info.fParams[4]  );
            info.fCurrent = 
	     new G4LogicalVolume(aTubs, G4Material::GetMaterial(fTargetAlignRingMaterial), volumeName);
 // Multiple copies.. 
//	    std::cerr << " Created TargetAlignmentRingLeft, Params " ;
//	    for (size_t k=0; k!=5; k++) std::cerr << " " <<  info.fParams[k] << " / ";
//	    std::cerr << " dphi " << aTubs->GetDeltaPhiAngle();
//	    std::cerr << std::endl;
 	    
    } 

  // Things that are physically part of Horn1, but placed in at the dowstream end of the target volume 
  // These volumes are surrounding the target.
     if (name == G4String("UpstrHorn1TransInnerOuterCont")) { // Approximate!... 
            info.fParams[0] = fTargetHorn1InnerRadsDownstr[0] - 0.2*CLHEP::mm;
            info.fParams[1] = fTargetHorn1InnerRadsDownstr[4] + fTargetHorn1TransThick[4] + 1.*CLHEP::mm; 
            info.fParams[2] = fTargetHorn1Lengths[0] +  fTargetHorn1Lengths[1] + fTargetHorn1Lengths[2] + 0.05*CLHEP::mm;; // few mm safety... 
            G4Tubs* aTubs = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2.,
	                           0., 360.0*CLHEP::degree);
            info.fCurrent = new G4LogicalVolume(aTubs, G4Material::GetMaterial(std::string("Air")), volumeName);
	    // Pick volume Upstream TargetAssembly. 
            const LBNEVolumePlacementData *plInfo = Find(name, G4String("Horn1PolyM1"), G4String("Create"));
	   // Correction for Pseudo Nova: Shifted by the extra space we now have between the downstream end of the target. 
	   // The mother volume for this container volume will be Horn1Hall, and it will be placed a bit  upstream 
	   // of the Horn1TopLevelUpstr
	    double lHorn1Real = -10000.0*CLHEP::m;
            for (std::vector<double>::const_iterator il = fMotherHorn1AllLengths.begin(); il != fMotherHorn1AllLengths.end(); il++) 
                if (*il > lHorn1Real  ) lHorn1Real = *il;
	    info.fPosition[2] = -lHorn1Real/2. + info.fParams[2]/2; 
	    std::cerr << " Setting position for UpstrHorn1TransInnerOuterCont, length " << info.fParams[2] 
	              << " length mother " << plInfo->fParams[2] << " zRel " << info.fPosition[2] << std::endl;
       }
       
       if (name.find("UpstrHorn1TransInnerOuterPart") != std::string::npos) { // Still even more approximate!... 
            size_t nameIndex= name.find("UpstrHorn1TransInnerOuterPart") + name.length() - 1;
	    std::string nameIndexStr(name.substr(nameIndex));
	    std::istringstream nameIndexStrStr(nameIndexStr); 
	    int iPart = -1;
	    nameIndexStrStr >> iPart;
//	    std::cerr << " from LBNEVolumePlacements::Create, for " << name << " Part number " << iPart << std::endl;
	    if (iPart != 2) {
	      info.fParams.resize(5); 
              info.fParams[0] = fTargetHorn1InnerRadsUpstr[iPart];
              info.fParams[2] = fTargetHorn1InnerRadsDownstr[iPart]; 
              info.fParams[1] = fTargetHorn1InnerRadsUpstr[iPart] + fTargetHorn1TransThick[iPart];
              info.fParams[3] = fTargetHorn1InnerRadsDownstr[iPart] + fTargetHorn1TransThick[iPart];
	      info.fParams[4] = fTargetHorn1Lengths[iPart];
              G4Cons* aCons = new G4Cons(volumeName, info.fParams[0], info.fParams[1], info.fParams[2], info.fParams[3],
	                              info.fParams[4]/2., 0., 360.0*CLHEP::degree);
              info.fCurrent = new G4LogicalVolume(aCons, G4Material::GetMaterial(fHorn1AllCondMat), volumeName);
              info.fTypeName = G4String("Cons");
	    } else { 
              info.fParams[0] = fTargetHorn1InnerRadsUpstr[iPart];
              info.fParams[1] = fTargetHorn1InnerRadsUpstr[iPart] + fTargetHorn1TransThick[iPart];
	      info.fParams[2] = fTargetHorn1Lengths[iPart];
              G4Tubs* aTubs = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2.,
	                           0., 360.0*CLHEP::degree);
				   // Use Aluminum !  P.L. July 2014... 
              info.fCurrent = new G4LogicalVolume(aTubs, G4Material::GetMaterial(fHorn1AllCondMat), volumeName);
	    }
	    info.fPosition[0] = 0.; info.fPosition[1] = 0.; 
	    info.fPosition[2] = fTargetHorn1ZPositions[iPart];
      }

      //
      // October/November 2016. 
      // 
      if ((name == G4String("TargetCoolingTubeReturnLoopRight")) || 
          (name == G4String("TargetCoolingTubeReturnLoopLeft"))) { // 
	    info.fParams.resize(5);
            info.fParams[0] = 0.; //rMin
            info.fParams[1] = fTargetCTubeOuterRadius; // rMax
            info.fParams[2] = fTargetCTubeOuterRadius + fTargetFinHeight + 0.4*CLHEP::mm;
	    if (name.find("Right") != std::string::npos) {
	      info.fParams[3] = -M_PI/2.;
	      info.fParams[4] = M_PI;
	    } else if (name.find("Left") != std::string::npos) {
	      info.fParams[3] = M_PI/2.;
	      info.fParams[4] = M_PI;
	    }
	    std::cerr << " Rad max torus.. " << name << " = " << info.fParams[1] << " rSweep Torus " << info.fParams[2] << std::endl;
            G4Torus* aTorus = new G4Torus(volumeName, info.fParams[0], info.fParams[1], info.fParams[2],
	       info.fParams[3], info.fParams[4]);
             info.fCurrent = new G4LogicalVolume(aTorus, G4Material::GetMaterial(std::string("Titanium")), volumeName);
	     info.fTypeName=std::string("Torus");
	     info.fRotationIsUnitMatrix = false;
	     if (name.find("Right") != std::string::npos) {
	      info.fRotation.rotateY(M_PI/3.); // a bit arbitrary. 
	     } else if (name.find("Left") != std::string::npos) {
	      info.fRotation.rotateY(-M_PI/3.); // a bit arbitrary. 
	     }
	     
      }
      if ((name == G4String("TargetCoolingTubeReturnLoopRightWater")) || 
          (name == G4String("TargetCoolingTubeReturnLoopLeftWater"))) { // 
	    info.fParams.resize(5);
            info.fParams[0] = 0.; //rMin
            info.fParams[1] = fTargetCTubeInnerRadius; // rMin Titanium. 
            info.fParams[2] = fTargetCTubeOuterRadius + fTargetFinHeight + 0.4*CLHEP::mm;
	    std::cerr << " Rad max torus.. " << name << " = " << info.fParams[1] << " rSweep Torus " << info.fParams[2] << std::endl;
	    if (name.find("Right") != std::string::npos) {
	      info.fParams[3] = -M_PI/2. + 3.0e-3;
	      info.fParams[4] = M_PI - 6.0e-3;
	    } else if (name.find("Left") != std::string::npos) {
	      info.fParams[3] = M_PI/2. + 3.0e-3;
	      info.fParams[4] = M_PI - 6.0e-3;
	    }
	    info.fTypeName=std::string("Torus"); 
            G4Torus* aTorus = new G4Torus(volumeName, info.fParams[0], info.fParams[1], info.fParams[2],
	       info.fParams[3], info.fParams[4]);
             info.fCurrent = new G4LogicalVolume(aTorus, G4Material::GetMaterial(std::string("Water")), volumeName); 
      }

  //
  // Beginning of Horn1 declarations 
  //
  if (name.find("Horn1") == 0) { 
    if (name == G4String("Horn1Hall")) {
      const LBNEVolumePlacementData *plInfoM = Find(name, G4String("TargetHallAndHorn1"), G4String("Create"));
       const LBNEVolumePlacementData *plInfoC = Find(name, G4String("UpstreamTargetAssembly"), G4String("Create"));
       info.fParams[0] = 64.0*in - 1.0*CLHEP::cm;
       info.fParams[1] = 50.0*in - 1.0*CLHEP::cm;
       info.fParams[2] = fHorn1Length + fHorn1DownstreamPlateLength;
       G4Box* hallBox = new G4Box(volumeName, info.fParams[0]/2., info.fParams[1]/2., info.fParams[2]/2. );
       info.fCurrent = new G4LogicalVolume(hallBox, G4Material::GetMaterial("Air"), volumeName); 
       info.fPosition[2] = -1.0*plInfoM->fParams[2]/2. + plInfoC->fParams[2] + info.fParams[2]/2. + 0.020*CLHEP::mm;
    }  
    // Note: to optimize the geometry, we place the downstream end of the target into the 
    // horn1. Target is not a typo, nor misplaced in the information flow. 
    
    if (name == G4String("Horn1TargetCoolingTubeDwnRetTit")) { // 
	    info.fParams.resize(5);
            info.fParams[0] = fTargetCTubeReturnDownstrRadInner; 
            info.fParams[1] = fTargetCTubeReturnDownstrRadOuter; 
            info.fParams[2] = fTargetCTubeReturnDownstrThickTitanium/2.;
	    info.fParams[3] = M_PI/2. + fTargetCTubeReturnDownstrCutAngleStart;
	    info.fParams[4] = fTargetCTubeReturnDownstrCutAngleSize;
            G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2.,
	       info.fParams[3], info.fParams[4]);
             info.fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial(std::string("Titanium")), volumeName); 
	   // Two copies will be placed explictely  
//	   std::cerr << " Params for " << name << std::endl;
//	   for (size_t k=0; k != info.fParams.size(); k++) {
//	     std::cerr << " k " << k << " " << info.fParams[k] << std::endl; 
//	   }
    }
    if (name == G4String("Horn1TargetCoolingTubeDwnRetWater")) { //
           // 
	   // August 2014... This has been cloned from the 700 MW. target. we need to review these parameters 
	   // for the 1.2 MW target. 
	   //
            const LBNEVolumePlacementData *plInfoM;
            plInfoM = Find(name, G4String("TargetNoSplitHelium"), G4String("Create"));
	    info.fParams.resize(5);
            info.fParams[0] = fTargetCTubeReturnDownstrRadInner; 
            info.fParams[1] = fTargetCTubeReturnDownstrRadOuter; 
            info.fParams[2] = fTargetCTubeReturnDownstrThickWater;
	    info.fParams[3] = M_PI/2. + fTargetCTubeReturnDownstrCutAngleStart;
	    info.fParams[4] = fTargetCTubeReturnDownstrCutAngleSize;
            G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2.,
	       info.fParams[3], info.fParams[4]);
           info.fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial(std::string("Water")), volumeName); 
           info.fPosition[0] = 0.; info.fPosition[1] = 0.;
           info.fPosition[2] = 	plInfoM->fParams[2]/2 - 
	       fTargetCTubeReturnDownstrThickWater/2. - fTargetCTubeReturnDownstrThickTitanium/2 - 1.5*CLHEP::mm  ; // leave room for the cap. 
	   if (fUsePseudoNova) info.fPosition[2] += 0.1*CLHEP::mm; // A bit too tight is the target is not split
//	   std::cerr << " Params for " << name << std::endl;
//	   for (size_t k=0; k != info.fParams.size(); k++) {
//	     std::cerr << " k " << k << " " << info.fParams[k] << std::endl; 
//	   }
     }
     if (name == G4String("Horn1TargetDownstrHeContainerCap")) { // 
            const LBNEVolumePlacementData *plInfoM;
            plInfoM = Find(name, G4String("TargetNoSplitHelium"), G4String("Create"));
           info.fParams[0] = 0.; 
           info.fParams[1] = fTargetHeContTubeInnerRadius-0.010*CLHEP::mm; 
           info.fParams[2] = fTargetBerylDownstrWindowThick; // Nominal value 
           G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.*CLHEP::degree);
           info.fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial(std::string("Beryllium")), volumeName); 
	   info.fPosition[2] = plInfoM->fParams[2]/2 - info.fParams[2] - 0.5*CLHEP::mm;
     }
    //
    // End of target related stuff. 
    //
    if (name.find("Horn1IOTrans") == 0) { 
      if (name ==  G4String("Horn1IOTransCont")) {  // Transition Inner to Outer Drawing 8875-112-MD-363097
        // This is the part downstream of Z=0., MCZERO (not ACTRN1) 
        const LBNEVolumePlacementData *plInfoM = Find(name, G4String("Horn1PolyM1"), G4String("Create")); 
       info.fParams[0] = fHorn1IOTransInnerRad;
       info.fParams[1] = fHorn1IOTransOuterRad;        
       info.fParams[2] = fHorn1IOTransLength;
       std::cerr << " Params for " << name << " " << info.fParams[0] << " / " << info.fParams[1] 
		 << " / " << info.fParams[2] << "  mother length " << plInfoM->fParams[2] << std::endl;
       G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.*CLHEP::degree);
       info.fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial(std::string("Air")), volumeName); 
       info.fPosition[2] = -plInfoM->fParams[2]/2. + info.fParams[2]/2. + 0.025*CLHEP::mm; 
       info.fPosition[2] += (2.436*in - 30*CLHEP::mm)*fHorn1LongRescale; //  Worked on, for Horn1PolyM1 August 22 2014.
       std::cerr << " Checking long offset for " << name << " length of mother " 
                 << plInfoM->fParams[2] << " offset " << info.fPosition[2] << std::endl;
      }
      
    } // End of the Inner Outer Transition for Horn1 
    
    if (name ==  G4String("Horn1TopLevelUpstr")) {  // A container for the section of inner and outer conductors enveloping 
                                                   // the target.  Obsolete!!! Aug-Sept 2014. 
        const LBNEVolumePlacementData *plInfoM = Find(name, G4String("Horn1Hall"), G4String("Create"));
//        info.fParams[0] = fTargetHeContTubeInnerRadius + fTargetHeContTubeThickness + 1.5*CLHEP::mm;
// Above is not optimum if misalignment Use the equation set
// Improved a bit on March 25 2014. See below.. 
//  
        const double zMaxDC = fHorn1TopUpstrLength - 3.0*CLHEP::cm;
//	const size_t iEqn = (zMaxDC < (21.0888*in*fHorn1LongRescale)) ? 0 : 1;
// Better model with smooth change in equation number, as in the PlaceFinalHorn1. 
//
        const double rMinEqn1 = fHorn1Equations[0].GetVal(zMaxDC); // Equation 1 or 0
        const double rMinEqn2 = fHorn1Equations[1].GetVal(zMaxDC); // Equation 1 or 0
	const double ratio0vs1 = std::min(1.0, (zMaxDC/(21.0888*in*fHorn1LongRescale)));
        const double rMin = rMinEqn2*ratio0vs1 + (1.0-ratio0vs1)*rMinEqn1;
//	info.fParams[0] = rMin - 0.5*CLHEP::mm;
// Too loose !... Leave only 5 microns We get wrong overlap at 2.9 mm offset. 
	info.fParams[0] = rMin - 0.005*CLHEP::mm;
	if (fUsePseudoNova) info.fParams[0] = 1.0*CLHEP::mm;  // The above equation are not applicable if zMaxDC  ~ fHorn1TopUpstrLength
	const double rMaxOut = fTargetHeContTubeInnerRadius + fTargetHeContTubeThickness +0.050*CLHEP::mm;
	
	if ((!fUsePseudoNova) && (info.fParams[0] <  rMaxOut) && (!fHorn1RadiusBigEnough)) {
	  std::ostringstream mStrStr; 
	  mStrStr << " Can't create Horn1TopLevelUpstr, radial clash between Horn1 inner conductor, rMin " <<  
	    info.fParams[0] << " Target Helium tube + min. safety = " << rMaxOut << std::endl;
	  mStrStr << " Length into horn " << fTargetLengthIntoHorn  << std::endl;
	  G4String mStr(mStrStr.str());
          G4Exception("LBNEVolumePlacements::Create", " ", FatalErrorInArgument, mStr.c_str()); 
	} else {
	  std::cerr << " Successfull (preliminary check) of targetinto with max Z = " << zMaxDC 
	   << " (Drawing CS), rMin = " << rMin << std::endl;
	}
        info.fParams[1] = fHorn1TopUpstrOuterRad + 3.0*in;  // room for the flanges.        
        info.fParams[2] = fHorn1TopUpstrLength - 0.010*CLHEP::mm;
//        std::cerr << " Params for " << name << " " << info.fParams[0] << " / " << info.fParams[1] 
//		 << " / " << info.fParams[2] << std::endl;
//        std::cerr << "  .... into Horn1Hall " << plInfoM->fParams[0] << " / " << plInfoM->fParams[1] 
//		 << " / " << plInfoM->fParams[2] << std::endl;
        G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.*CLHEP::degree);
        info.fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial(std::string("Air")), volumeName); 
        info.fPosition[2] = -plInfoM->fParams[2]/2. + info.fParams[2]/2. + 0.005*CLHEP::mm;
	// Correction for Pseudo Nova: Shift by the extra space we now have between the downstream end of the target. 
	// and  Horn1.
	info.fPosition[2] += fTargetLengthOutsideExtra;
       // This is a surveyed volume, tweaked in PlaceFinal  
     }
    if (name ==  G4String("Horn1TopLevelDownstr")) {  // A container for the section of inner and outer conductors 
                                                      // downstream of the target 
        const LBNEVolumePlacementData *plInfoM = Find(name, G4String("Horn1Hall"), G4String("Create"));
        const LBNEVolumePlacementData *plInfoC =  Find(name, G4String("Horn1PolyM1"), G4String("Create")); 
       info.fParams[0] = 0.;
       info.fParams[1] = fHorn1TopDownstrOuterRad + 15.0*in;  // big stuff at the downstream end..       
       info.fParams[2] = fHorn1TopDownstrLength +  0.010*CLHEP::mm;
       G4Tubs* aTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.*CLHEP::degree);
       info.fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial(std::string("Air")), volumeName); 
       info.fPosition[2] = -plInfoM->fParams[2]/2. + plInfoC->fParams[2] + info.fParams[2]/2. + 0.005*CLHEP::mm;
       // This is a surveyed volume, tweaked in PlaceFinal  
	// Correction for Pseudo Nova: Shift by the extra space we now have between the downstream end of the target. 
	// and  Horn1.
	// Correction for the NoSplit configuration: Offsets to be checked, August 22 2014 
	info.fPosition[2] += fTargetLengthOutsideExtra;
	double rMin = 1.0e10*CLHEP::mm;
	for (std::vector<double>::const_iterator il=fMotherHorn1AllRads.begin(); il != fMotherHorn1AllRads.end(); il++) 
	   if (*il < rMin) rMin = *il;
	info.fParams[0] = rMin - 0.010*CLHEP::mm ;
	const double z30p150 = fHorn1LongRescale*30.150*in; //Equation change.  We will put the split Upst/Downstr here. 
        const double zOffsetDrawingUpstrEdge = 5.752*in*fHorn1LongRescale; // Drawing 363097 
	info.fPosition[2] = - plInfoC->fParams[2]/2. + zOffsetDrawingUpstrEdge + z30p150 + fHorn1TopDownstrLength/2. + 0.005*CLHEP::mm; 
	// see PlaceFinalNoSplitHorn1.. 
	std::cerr << " Checking long offset for " << name 
		  << " length of mother " << plInfoC->fParams[2] << " length " << info.fParams[2] << " ZPos " 
		  << info.fPosition[2] << std::endl;
     }

     if (name ==  G4String("Horn1PolyM1")) {  // A container for the section of inner and outer conductors 
                                                      // downstream of the target 
        const LBNEVolumePlacementData *plInfoM = Find(name, G4String("TargetHallAndHorn1"), G4String("Create"));
	std::cerr << " Horn1Poly Placement, mother info , long. info, length  " 
                  << plInfoM->fParams[2] << " at Z = " << plInfoM->fPosition[2] << std::endl;
        info.fParams[0] = 0.; info.fParams[1] = 0.; 
	info.fParams[2] = -100000.*CLHEP::m; 
	for (std::vector<double>::const_iterator il = fMotherHorn1AllLengths.begin(); il != fMotherHorn1AllLengths.end(); il++) 
	    if (*il > info.fParams[2]) info.fParams[2] = *il;
	//
	// We shift the Z position by half the length, such the relative definition is the same as for the other volumes. 
	std::vector<double> zz(fMotherHorn1AllLengths);
	for (std::vector<double>::iterator il = zz.begin(); il != zz.end(); il++) *il -= info.fParams[2]/2.;
	std::cerr << " Dump of Horn1 Polycon, mother,  parameters.. Ih Z r  " << std::endl; 
	for (size_t k=0; k!= zz.size(); k++) {
	  std::cerr << "        " << k << "    " << zz[k] << "     " << fMotherHorn1AllRads[k] << std::endl;
	}
        std::cerr << "   .... Total length HornPolyM1 " << info.fParams[2] << std::endl; 

        G4GenericPolycone* aPCon = new G4GenericPolycone(volumeName, 0.*CLHEP::degree, 360.0*CLHEP::degree,
							 static_cast<int>(fMotherHorn1AllLengths.size()), 
							 &fMotherHorn1AllRads[0], &zz[0]);

	// We need to reduce the polycone radius to allow a gap for the He inlet for the double target
	if (fDoubleRALTgt) {

	    // Define the polygon shape to subtract: dimensions in mm
	    double zArray[9] = {1061.5, 1072.9, 1084.3, 1095.6, 1107.0, 1118.4, 1129.8, 1141.2, 1152.55};
	    double r1Arr[9] = {210.0, 210.0, 207.5, 205.0, 200.0, 190.0, 180.0, 160.0, 120.0};
	    double r2Arr[9];
	    for (int ii = 0; ii < 9; ii++) {
		r2Arr[ii] = 697.3;
	    }
	    G4Polycone* subRegion = new G4Polycone("subRegion", 0.0, 360.0*CLHEP::degree, 9, zArray, r1Arr, r2Arr);

	    // Length of generic polycone region
	    double gpL = fMotherHorn1AllLengths[zz.size() - 1] - fMotherHorn1AllLengths[0];
	    // Relative z position of the subtraction solid w.r.t the first generic polycone
	    double subL = zArray[7] - zArray[0];
	    double zSub = 0.0; //0.5*(gpL - subL);
	    std::cout<<"gpL = "<<gpL<<", subL = "<<subL<<"; zSub = "<<zSub<<std::endl;

	    G4SubtractionSolid* region = new G4SubtractionSolid("region", aPCon, subRegion, 0, G4ThreeVector(0.0, 0.0, zSub));

	    if (fFillHornsWithArgon) {  				    
		info.fCurrent = new G4LogicalVolume(region, G4Material::GetMaterial(std::string("Argon")), volumeName);
	    } else {
		info.fCurrent = new G4LogicalVolume(region, G4Material::GetMaterial(std::string("Air")), volumeName);
	    }

        } else if (fUseCantileverTarget) {

	    // We need to adjust the polycone to more closely follow the inner conductor (inner radius/edge)
	    // otherwise the upstream target support needs to be placed inside Horn1PolyM1 which won't
	    // be available; LBNEDetectorConstructor first makes the target, then the first horn
	    std::vector<double> rVect, zVect;
	    // Left upper corner
	    rVect.push_back(fMotherHorn1AllRads[0]);
	    double z0 = zz[0];
	    zVect.push_back(z0);

	    // Start of upstream cone (usually r = 14 cm, z = -5 cm)
	    double deltaR = 0.1*CLHEP::mm;
	    rVect.push_back(fHorn1StartRVertIOC - deltaR);
	    zVect.push_back(z0);

	    // End of upstream cone, radius = inner conductor cylinder
	    double radInnerCyl = 43.0*CLHEP::mm;
	    rVect.push_back(radInnerCyl - deltaR);
	    double zUpConeEnd = z0 + fHorn1ICdz + 5.0*CLHEP::cm;
	    zVect.push_back(zUpConeEnd);

	    // inner conductor cylinder
	    double zCylEnd = z0 + (117.0 + 5.0)*CLHEP::cm;
	    rVect.push_back(radInnerCyl - deltaR);
	    zVect.push_back(zCylEnd);

	    // downstream cone from neck, plus a bit extra
	    double zConeEnd = zCylEnd + 100.0*CLHEP::cm;
	    double rConeEnd = 3.20*CLHEP::cm;
	    rVect.push_back(rConeEnd);
	    zVect.push_back(zConeEnd);
	    
	    // Now use the rest of the earlier polycone r,z values
	    for (size_t k = 0; k != zz.size(); k++) {

		double rVal = fMotherHorn1AllRads[k];
		double zVal = zz[k];
		if (zVal > zConeEnd) {

		    zVect.push_back(zVal);
		    rVect.push_back(rVal);
		}
	    }
	    //for (size_t k = 0; k < zVect.size(); k++) {
	    //std::cout<<"New poly: r = "<<rVect[k]<<", z = "<<zVect[k]<<std::endl;
	    //}
	    G4GenericPolycone* newPCon = new G4GenericPolycone(volumeName, 0.0*CLHEP::degree, 360.0*CLHEP::degree,
							       static_cast<int>(zVect.size()), &rVect[0], &zVect[0]);

	    if (fFillHornsWithArgon) {
		info.fCurrent = new G4LogicalVolume(newPCon, G4Material::GetMaterial(std::string("Argon")), volumeName);
	    } else {
		info.fCurrent = new G4LogicalVolume(newPCon, G4Material::GetMaterial(std::string("Air")), volumeName);
	    }
	    
	} else {
	    if (fFillHornsWithArgon) {
		info.fCurrent = new G4LogicalVolume(aPCon, G4Material::GetMaterial(std::string("Argon")), volumeName); 
	    } else {
		info.fCurrent = new G4LogicalVolume(aPCon, G4Material::GetMaterial(std::string("Air")), volumeName); 
	    }
	}
	
	const double lastCorrOnHorn1 = 9.99*CLHEP::mm*fHorn1LongRescale;
        info.fPosition[2] = plInfoM->fParams[2]/2. - info.fParams[2]/2. - lastCorrOnHorn1; // Probably needs corrections.
	// Indeed... No need for this last correction.. if Custom Horn1. November 7 2014. 
	if (fUseHorn1Polycone || fUseHornsPolycone)  
	  info.fPosition[2] = plInfoM->fParams[2]/2. - info.fParams[2]/2. - 0.005*CLHEP::mm;
	// June 2016: if we use the Conceptual design, and implement the complete I/O transition section, 
	// and keep Z = 0. at the same place, then we have to shift downstream the HornA mother Volume. 
//	info.fPosition[2] += fZShiftConceptHornAStartIC; done with TargetAndHorn1. 
	// if Horn1 is tilted, leave some room downstream.. Testing here, I should find out what that misalignment is.. 
	//
	if(fUseLBNFOptimConceptDesignHornA) 
	  info.fPosition[2] = plInfoM->fParams[2]/2. - info.fParams[2]/2. - fZHallHorn1ToHorn1PolyM1 - 0.005*CLHEP::mm;
	  	
        LBNESurveyor* theSurvey = LBNESurveyor::Instance();
	const std::string myHorn1SName("Horn1");
	// Use a fixed shift for now.  To be refine when (if ever) we do the systemac analysis on misalignment. 
        if (theSurvey->IsVolumeMisaligned(myHorn1SName)) info.fPosition[2] -= 5.0*CLHEP::mm;
	std::cerr << " Horn1Poly Placed, long. info, length  " 
                  << info.fParams[2] << " at Z = " << info.fPosition[2] << std::endl;
      }
  
  } // End of Horn1
  if (name.find("Horn2") == 0) {
     if (name == G4String("Horn2Hall")) { // not align-able. 
        const LBNEVolumePlacementData *plInfoTunnel = Find(name, G4String("Tunnel"), G4String("Create"));
        for (size_t k=0; k != 2; ++k) 
        info.fParams[k] = plInfoTunnel->fParams[k] - 0.5*CLHEP::cm; 
        info.fParams[2] = fHorn2Length + 4.0*fHorn2LengthMargin; // Add extra margin, 2 on each side, as there will 
	                                                         // be the container volume  
        G4Box* hallBox = new G4Box(volumeName, info.fParams[0]/2., info.fParams[1]/2., info.fParams[2]/2. );
        info.fCurrent = new G4LogicalVolume(hallBox, G4Material::GetMaterial("Air"), volumeName);
// The geometric center of tunnel is at z=0 (MCZERO=0), so, we simply have: 
        info.fPosition[2] = info.fParams[2]/2. + fHorn2LongPosition - fHorn2OffsetIOTr1;
    } 
     if (name == G4String("Horn2TopLevel")) { //  align-able. Use survey data in PlaceFinal
       info.fParams[0] = 0.; 
       info.fParams[1] = fHorn2OuterTubeOuterRadMax + 2.0*in;
       info.fParams[2] = fHorn2Length + 2.0*fHorn2LengthMargin; // Add extra margin, 2 on each side, as there will 
	                                                         // be the container volume  
        G4Tubs* tubs = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], 
	                           info.fParams[2]/2., 0. , 360.0*CLHEP::degree );
	if (fFillHornsWithArgon) {  				    
           info.fCurrent = new G4LogicalVolume(tubs, G4Material::GetMaterial(std::string("Argon")), volumeName); 
	} else {
           info.fCurrent = new G4LogicalVolume(tubs, G4Material::GetMaterial(std::string("Air")), volumeName); 
	}
        info.fPosition[2] = 0.;
    }
    // Other subvolume defined the usual way in PlaceFinalHorn2
  } // End of Horn2 
  //
  // LBNF design, Polycone Horns, generic design.  
  if (name.find("LBNFChaseDwnstrHorn1") == 0) {
        const LBNEVolumePlacementData *plInfoTunnel = Find(name, G4String("Tunnel"), G4String("Create"));
        for (size_t k=0; k != 2; ++k) 
        info.fParams[k] = plInfoTunnel->fParams[k] - 0.5*CLHEP::cm;
	const double zBeg = fHornsPolyZStartPos[1] - 1.0*CLHEP::mm;
	size_t lastIndex = fMotherHornsAllLengths[fHornsPolyZStartPos.size()-1].size() - 1;
	const double zEnd = fHornsPolyZStartPos[fHornsPolyZStartPos.size()-1] + 
	                    fMotherHornsAllLengths[fHornsPolyZStartPos.size()-1][lastIndex] + 1.0*CLHEP::mm;
			     
        info.fParams[2] = (zEnd - zBeg); //Simply.. They are ordered in Z.  
        G4Box* hallBox = new G4Box(volumeName, info.fParams[0]/2., info.fParams[1]/2., info.fParams[2]/2. );
        info.fCurrent = new G4LogicalVolume(hallBox, G4Material::GetMaterial("Air"), volumeName);
// The geometric center of tunnel is at z=0 (MCZERO=0), so, we simply have: 
        info.fPosition[2] = fHornsPolyZStartPos[1] + info.fParams[2]/2. - 0.5*CLHEP::mm;
  }
  
  if (name.find("LBNFSimpleHorn") == 0) {
        size_t ii = name.find("Horn"); ii+=4;
	char hornNumChr = name[ii];
//	const char *hornNumChrPtr = &hornNumChr; // What was this ? P.L. May 18 2016 
	size_t iH = hornNumChr - '0' - 1;
        const LBNEVolumePlacementData *plInfoM = Find(name, G4String("Tunnel"), G4String("Create"));
        for (size_t k=0; k != 2; ++k)  info.fParams[k] = plInfoM->fParams[k] - 0.2*CLHEP::mm;
        info.fParams[2] = fMotherHornsAllLengths[iH][fMotherHornsAllLengths[iH].size() -1] + 2.*CLHEP::mm; //Simply.. They are ordered in Z.  
//
// Make it a tube, such that we can stick a plug if need be. Pick the smallest radii 
//
        info.fParams[0] = 1.0e8;
	for (size_t k=0; k != fMotherHornsAllRads[iH].size(); k++)
	  info.fParams[0] = std::min(info.fParams[0], fMotherHornsAllRads[iH][k]);
	info.fParams[0] -= 0.1*CLHEP::mm;
	// Owing to code complexity, set the radii and total length of the standardized
	// Horn B and C "mother" cylindrical volumes here
	info.fParams[1] = fHornsPolyOuterRadius[iH] + 5.0*CLHEP::mm;
	if (fUseStandardEngHornB && iH == 1) {
	    info.fParams[0] = 0.0; info.fParams[1] = 1200.0*CLHEP::mm; info.fParams[2] += 700.0*CLHEP::mm;
	} else if (fUseStandardEngHornC && iH == 2) {
	    info.fParams[0] = 0.0; info.fParams[1] = 1200.0*CLHEP::mm; info.fParams[2] += 1100.0*CLHEP::mm;
	}
        G4Tubs* hallTube = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.0*CLHEP::degree );
        info.fCurrent = new G4LogicalVolume(hallTube, G4Material::GetMaterial("Air"), volumeName);
	// Assume the tunnel center is at Z = 0., G4 world coordinate.. 
	info.fPosition[2] = fHornsPolyZStartPos[iH] + info.fParams[2]/2.;
	// We need to increase the size of the standardized Horn C mother volume to fit in the striplines
	if (fUseStandardEngHornC && iH == 2) {
	    info.fPosition[2] -= 400.0*CLHEP::mm;
	}

	std::cerr << " .... Placing Mother volume " << volumeName << " r min " <<  info.fParams[0] 
	          << " rMax " << info.fParams[1] << " Length " 
		  << info.fParams[2] << " At Z = " << info.fPosition[2] << std::endl;
  }

  // Modifed Decay Pipe for segmentation (3 pieces) & elliptical cross-sections 20210719 -Pierce Weatherly
  //G4double InitialPipeXYPosition[3] = {0.*CLHEP::mm, 0.*CLHEP::mm, 0.*CLHEP::mm};   bool segmented_offset=false;
  if (name.find("DecayPipe") == 0) {
    if (name == G4String("DecayPipeHall")) { // Surveyable, for ease of convenience, let us do it at this level. 
       const LBNEVolumePlacementData *plInfoTunnel = Find(name, G4String("Tunnel"), G4String("Create"));
       for (size_t k=0; k != 2; ++k) 
          info.fParams[k] = plInfoTunnel->fParams[k] - 50.*CLHEP::cm; // 50 cm misalignement unlikely. 
       info.fParams[2] = fDecayPipeLength + 4.0*CLHEP::cm; // Add extra margin, 2 on each side, as there will 
	                                                         // be the container volume  
       G4Box* hallBox = new G4Box(volumeName, info.fParams[0]/2., info.fParams[1]/2., info.fParams[2]/2. );
       info.fCurrent = new G4LogicalVolume(hallBox, G4Material::GetMaterial("Air"), volumeName);
	// we decide to place the decay pipe after the snout, and save 
       std::cerr << " 00000000000000000000000000000000000000000 Decay Pipe Start 0000000000000000000000000000000000000000" <<std::endl;
       if (!fRemoveDecayPipeSnout) {              
            const LBNEVolumePlacementData *plInfoS = Find(name, G4String("DecayPipeSnout"), G4String("Create"));
	    fDecayPipeLongPosition = plInfoS->fPosition[2] + plInfoS->fParams[2]/2.;
       } else {
	   std::cerr << " The decay pipe will start " << fDecayPipeLongPosition 
	             << " meters from the start of Horn1, without Decay Pipe snout..  " << std::endl; 
       }
	// longitudinal position of the entrance of the decay pipe hall. 
       info.fPosition[2] = info.fParams[2]/2. +  fDecayPipeLongPosition + 2.0*CLHEP::cm;
       std::cerr << " VolumePlacement, decay pipe, position " <<  info.fPosition[2] << std::endl;
       std::cerr << " VolumePlacement, decay pipe hall, xyz-position (" <<  info.fPosition[0] <<", "<<  info.fPosition[1]<<", " <<  info.fPosition[2] <<")" << std::endl; // 20201130 -Pierce Weatherly
       std::cerr << "           Decay Pipe R = " << fDecayPipeRadius <<std::endl;
       std::cerr << "           Pipe Hall Length " << info.fParams[2] << std::endl;
       std::cerr << "           Dist upstream end of pipe from target: fDecayPipeLongPosition: "<< fDecayPipeLongPosition << std::endl;
    }  // end if (name == G4String("DecayPipeHall"))
    // Begin elliptical decay pipe, segmented decay pipe addition. 20210719	-Pierce Weatherly
    if(!fUseEllipticalDecayPipe){ // This is all the origional code for a normal circular-cx decay pipe. The hall / Tunnel should be unaffected(?) 20210108 -Pierce Weatherly
      std::cerr<<"  Creating Standard Decay Pipe " << name << std::endl;
      if (name == G4String("DecayPipeConcrete")) {
        const LBNEVolumePlacementData *plInfo = Find(name, G4String("DecayPipeHall"), G4String("Create"));
        info.fParams[0] = fDecayPipeRadius + 2.0*fDecayPipeWallThick + 20.0*CLHEP::cm + 2.0*CLHEP::cm;
        info.fParams[1] = std::min(plInfo->fParams[0], plInfo->fParams[1])/2.0 - 1.0*CLHEP::m;
        info.fParams[2] = fDecayPipeLength + 2.0*CLHEP::cm; // Add extra margin, 2 on each side, as there will be the container volume
        std::cout<<"        "<<name<<" info.fParams: "<<info.fParams[0]<<", "<<info.fParams[1]<<", "<<info.fParams[2]<<std::endl;
#define ENABLE_SEGMENTED_DECAY_PIPE
#ifndef ENABLE_SEGMENTED_DECAY_PIPE
          G4Tubs* tubs = new G4Tubs(volumeName, info.fParams[0], info.fParams[1],
                info.fParams[2]/2., 0., 360.0*CLHEP::degree );
          info.fCurrent = new G4LogicalVolume(tubs, G4Material::GetMaterial("Concrete"), volumeName);
#else
        if(!fUseSegmentedDecayPipe){ // Standard decay pipe volume
          // fill with concrete.  Rock is a bit different from concrete, but O.K. at such last distance from beam axis. Leave one meter for misalignment..
          G4Tubs* tubs = new G4Tubs(volumeName, info.fParams[0], info.fParams[1],
                info.fParams[2]/2., 0., 360.0*CLHEP::degree );
          info.fCurrent = new G4LogicalVolume(tubs, G4Material::GetMaterial("Concrete"), volumeName);
        }else{ // segmented decay pipe volume
          // fill with concrete.  Rock is a bit different from concrete, but O.K. at such last distance from beam axis. Leave one meter for misalignment..
          // We want to union the three pieces of decay pipe. There may be a simpler solution without having an intermediate object to hold the curent union(s).
          G4Tubs* concrete_solid = new G4Tubs(volumeName+"SolidVolume", 0., info.fParams[1], info.fParams[2]/2., 0., 360.0*CLHEP::degree );
          G4Tubs* pipe_segments[30];  // just have a large array. I don't know how many pipe segments there are, but it's probably not this many.
          G4VSolid* unioned_pipe_segments[30];
          G4double SegPosition[4];              // xyz, segment length
        /*
          G4double fSegmentedDecayPipeLengths = fDecayPipeLength/fNumberSegmentedDecayPipe;
          fDecayPipeSegment1_CentPosZ = -fSegmentedDecayPipeLengths;  // May need to use the set command. Probably don't need to offset by info.fPosition[2] as we are local coords?
          fDecayPipeSegment2_CentPosZ = 0.;  // May need to use the set command
          fDecayPipeSegment3_CentPosZ = fSegmentedDecayPipeLengths;  // May need to use the set command
        */
          for(int ipipeseg=0; ipipeseg<fNumberSegmentedDecayPipe; ipipeseg++){ // go from upstream to downstream
                for( int isegposition = 0; isegposition<2; isegposition++) SegPosition[isegposition] = info.fPosition[isegposition];
                SegPosition[2] = 0.*CLHEP::cm;
                SegPosition[3] = 0.*CLHEP::cm;
                switch(ipipeseg){ // use switch statement in lieu of arrays for xyz-offsets
                  case 0:       // upstream
                        SegPosition[0] += fOffsetSegmentedDecayPipes ? fDecayPipeSegment1_XOffset : 0.;
                        SegPosition[1] += fOffsetSegmentedDecayPipes ? fDecayPipeSegment1_YOffset : 0.;
                        SegPosition[2] = fDecayPipeSegment1_CentPosZ - 0.5*CLHEP::cm; // offset for the extra margin, 1cm for the outer ends, and will need to extend the length of the end pieces by 1 cm
                        SegPosition[3] = fSegmentedDecayPipeLengths/2. + 0.5*CLHEP::cm;  // slightly increase ends overall length by 1 cm (1/2 for half-length).
                        break;
                  case 1:       // center
                        SegPosition[0] += fOffsetSegmentedDecayPipes ? fDecayPipeSegment2_XOffset : 0.;
                        SegPosition[1] += fOffsetSegmentedDecayPipes ? fDecayPipeSegment2_YOffset : 0.;
                        SegPosition[2] = fDecayPipeSegment2_CentPosZ; // offset for the extra margin, 1cm for the outer ends, and will need to extend the length of the end pieces by 1 cm
                        SegPosition[3] = fSegmentedDecayPipeLengths/2.;  // slightly increase ends overall length by 1 cm (1/2 for half-length).
                        break;
                  default:      // downstream:
                        SegPosition[0] += fOffsetSegmentedDecayPipes ? fDecayPipeSegment3_XOffset : 0.;
                        SegPosition[1] += fOffsetSegmentedDecayPipes ? fDecayPipeSegment3_YOffset : 0.;
                        SegPosition[2] = fDecayPipeSegment3_CentPosZ + 0.5*CLHEP::cm; // offset for the extra margin, 1cm for the outer ends, and will need to extend the length of the end pieces by 1 cm
                        SegPosition[3] = fSegmentedDecayPipeLengths/2. + 0.5*CLHEP::cm;  // slightly increase ends overall length by 1 cm (1/2 for half-length).
                        break;
                }// end switch statement
                pipe_segments[ipipeseg] = new G4Tubs(volumeName+"PipeSegmentCavity"+std::to_string(ipipeseg), 0., info.fParams[0], SegPosition[3], 0.,360.0*CLHEP::degree );
                // Done with inner volume creation, Now build cavity. Then we will subtract the segmented pipe cavity from the solid concrete volume and store than in tubs
                if(ipipeseg==0) unioned_pipe_segments[ipipeseg] = new G4SubtractionSolid(volumeName+"SubtractPipeSection"+std::to_string(ipipeseg),
                                        concrete_solid, pipe_segments[ipipeseg], 0, G4ThreeVector(SegPosition[0],SegPosition[1],SegPosition[2]));
                else{
                    if(ipipeseg==fNumberSegmentedDecayPipe-1)
                                unioned_pipe_segments[ipipeseg] = new G4SubtractionSolid(volumeName, // final volume
                                        unioned_pipe_segments[ipipeseg-1], pipe_segments[ipipeseg], 0, G4ThreeVector(SegPosition[0],SegPosition[1],SegPosition[2]));
                    else        unioned_pipe_segments[ipipeseg] = new G4SubtractionSolid(volumeName+"SubtractPipeSection"+std::to_string(ipipeseg),
                                        unioned_pipe_segments[ipipeseg-1], pipe_segments[ipipeseg], 0, G4ThreeVector(SegPosition[0],SegPosition[1],SegPosition[2]));
                }
          }// done with build
          info.fCurrent = new G4LogicalVolume(unioned_pipe_segments[fNumberSegmentedDecayPipe-1], G4Material::GetMaterial("Concrete"), volumeName);
        }// end else segmented decay pipe volume
#endif
      }// end if (name == G4String("DecayPipeConcrete"))
      if (name == G4String("DecayPipeWall")) {
        std::cerr << "    Place "<<name<<" w/ Decay Pipe R = " << fDecayPipeRadius <<std::endl;
        info.fParams[0] = fDecayPipeRadius; // such that the decay pipe wall & volume can be surveyable.
        info.fParams[1] = fDecayPipeRadius + fDecayPipeWallThick;
        info.fParams[2] = fDecayPipeLength + 1.0*CLHEP::cm; // Add extra margin
#ifndef ENABLE_SEGMENTED_DECAY_PIPE
          G4Tubs* tubs = new G4Tubs(volumeName, info.fParams[0], info.fParams[1],
                                 info.fParams[2]/2., 0., 360.*CLHEP::degree);
          info.fCurrent = new G4LogicalVolume(tubs, G4Material::GetMaterial("Steel316"), volumeName);
#else
        if(!fUseSegmentedDecayPipe){ // Standard decay pipe volume
          // fill with concrete.  Rock is a bit different from concrete, but O.K. at such last distance from beam axis. Leave one meter for misalignment..
          G4Tubs* tubs = new G4Tubs(volumeName, info.fParams[0], info.fParams[1],
                                 info.fParams[2]/2., 0., 360.*CLHEP::degree);
          info.fCurrent = new G4LogicalVolume(tubs, G4Material::GetMaterial("Steel316"), volumeName);
        }else{ // segmented decay pipe volume
          // fill with concrete.  Rock is a bit different from concrete, but O.K. at such last distance from beam axis. Leave one meter for misalignment..
          // We want to union the three pieces of decay pipe. There may be a simpler solution without having an intermediate object to hold the curent union(s).
          G4Tubs* pipe_segments[30];  // just have a large array. I don't know how many pipe segments there are, but it's probably not this many.
          G4VSolid* unioned_pipe_segments[30];
          //segmented_offset=fOffsetSegmentedDecayPipes;
          //for(int iii=0; iii<3; iii++) InitialPipeXYPosition[iii] = info.fPosition[iii]; // Save the info for later
        /*
          G4double fSegmentedDecayPipeLengths = fDecayPipeLength/fNumberSegmentedDecayPipe;
          fDecayPipeSegment1_CentPosZ = -fSegmentedDecayPipeLengths;  // May need to use the set command
          fDecayPipeSegment2_CentPosZ = 0.;  // May need to use the set command
          fDecayPipeSegment3_CentPosZ = fSegmentedDecayPipeLengths;  // May need to use the set command
        */
          // So, the problem here is that there isn't a mother volume to embed the pipe in. So, first assume the central segment is centered in XY. If it isn't, then the offset will be applied to info.fPosition[0,1].
          G4double SegPosition[4][3];           // [centroid x,y,z, & 1/2 segment length][pipe segment]
          fOuterDecayPipeSegmentBuffer = 1.*CLHEP::cm / 4.;
          for(int ipipeseg=0; ipipeseg<fNumberSegmentedDecayPipe; ipipeseg++){ // go from upstream to downstream
                for( int isegposition = 0; isegposition<2; isegposition++) SegPosition[isegposition][ipipeseg] = info.fPosition[isegposition];
                SegPosition[2][ipipeseg] = 0.*CLHEP::cm;
                SegPosition[3][ipipeseg] = 0.*CLHEP::cm;
          }
          // DO each pipe segment manually
          // Central: Segment2  Store the SegPosition in XY for later use
          SegPosition[0][1] += fOffsetSegmentedDecayPipes ? fDecayPipeSegment2_XOffset : 0.;
          SegPosition[1][1] += fOffsetSegmentedDecayPipes ? fDecayPipeSegment2_YOffset : 0.;
          SegPosition[2][1] = fDecayPipeSegment2_CentPosZ; // offset for the extra margin, 1cm for the outer ends, and will need to extend the length of the end pieces by 1 cm
          SegPosition[3][1] = fSegmentedDecayPipeLengths/2.;  // slightly increase ends overall length by 1 cm (1/2 for half-length).
          pipe_segments[1] = new G4Tubs(volumeName+"PipeSegment2", info.fParams[0], info.fParams[1], SegPosition[3][1], 0.,360.0*CLHEP::degree );
          // Upstream: Segment1  Need to
          SegPosition[0][0] = fDecayPipeSegment1_XOffset - SegPosition[0][1]; // p1 - p2
          SegPosition[1][0] = fDecayPipeSegment1_YOffset - SegPosition[1][1];
          SegPosition[2][0] = fDecayPipeSegment1_CentPosZ - fOuterDecayPipeSegmentBuffer; // offset for the extra margin, 0.5cm for the outer ends, and will need to extend the length of the end pieces by .5 cm
          SegPosition[3][0] = fSegmentedDecayPipeLengths/2. + fOuterDecayPipeSegmentBuffer;  // slightly increase ends overall length by 1 cm (1/2 for half-length).
          pipe_segments[0] = new G4Tubs(volumeName+"PipeSegment1", info.fParams[0], info.fParams[1], SegPosition[3][0], 0.,360.0*CLHEP::degree );
          // Downstream: Segment3
          SegPosition[0][2] = fDecayPipeSegment3_XOffset - SegPosition[0][1];
          SegPosition[1][2] = fDecayPipeSegment3_YOffset - SegPosition[1][1];
          SegPosition[2][2] = fDecayPipeSegment3_CentPosZ + fOuterDecayPipeSegmentBuffer; // offset for the extra margin, 1cm for the outer ends, and will need to extend the length of the end pieces by 1 cm
          SegPosition[3][2] = fSegmentedDecayPipeLengths/2. + fOuterDecayPipeSegmentBuffer;  // slightly increase ends overall length by 1 cm (1/2 for half-length).
          pipe_segments[2] = new G4Tubs(volumeName+"PipeSegment3", info.fParams[0], info.fParams[1], SegPosition[3][2], 0.,360.0*CLHEP::degree );
          // Done with pipe segment creation, Now build the decay pipe object.
          unioned_pipe_segments[0] = new G4UnionSolid(volumeName+"UnionPipeSections12",pipe_segments[1],pipe_segments[0],0, G4ThreeVector(SegPosition[0][0],SegPosition[1][0],SegPosition[2][0]));
          unioned_pipe_segments[1] = new G4UnionSolid(volumeName+"UnionPipeSections123",unioned_pipe_segments[0],pipe_segments[2],0, G4ThreeVector(SegPosition[0][2],SegPosition[1][2],SegPosition[2][2]));
          info.fCurrent = new G4LogicalVolume(unioned_pipe_segments[1], G4Material::GetMaterial("Steel316"), volumeName);
          // Now shift the central position of the central segment by the amount we desire to move it off-axis. We only want to do this once...
          if( abs(info.fPosition[0]) < 1e-12*CLHEP::mm && abs(SegPosition[0][1]) > 1e-12*CLHEP::mm ) info.fPosition[0] += SegPosition[0][1];
          if( abs(info.fPosition[1]) < 1e-12*CLHEP::mm && abs(SegPosition[1][1]) > 1e-12*CLHEP::mm ) info.fPosition[1] += SegPosition[1][1];
        }// end segmented decay pipe volume
#endif
      } // end if (name == G4String("DecayPipeWall"))
      //if (name == G4String("DecayPipeOuterWall")) {        info.fParams[0] = fDecayPipeRadius + 20.0*CLHEP::cm + fDecayPipeWallThick; // such that the decay pipe wall & volume can be surveyable.         info.fParams[1] = fDecayPipeRadius + 2.0*fDecayPipeWallThi$
      if (name == G4String("DecayPipeOuterWall")) {
        info.fParams[0] = fDecayPipeRadius + 20.0*CLHEP::cm + fDecayPipeWallThick; // such that the decay pipe wall & volume can be surveyable.
        info.fParams[1] = fDecayPipeRadius + 2.0*fDecayPipeWallThick + 20.0*CLHEP::cm ;
        info.fParams[2] = fDecayPipeLength + 1.0*CLHEP::cm; // Add extra margin
#ifndef ENABLE_SEGMENTED_DECAY_PIPE
        G4Tubs* tubs = new G4Tubs(volumeName, info.fParams[0], info.fParams[1],
                                 info.fParams[2]/2., 0., 360.*CLHEP::degree);
        info.fCurrent = new G4LogicalVolume(tubs, G4Material::GetMaterial("Steel316"), volumeName);
#else
        if(!fUseSegmentedDecayPipe){ // Standard decay pipe volume
          G4Tubs* tubs = new G4Tubs(volumeName, info.fParams[0], info.fParams[1],
                                 info.fParams[2]/2., 0., 360.0*CLHEP::degree);
          info.fCurrent = new G4LogicalVolume(tubs, G4Material::GetMaterial("Steel316"), volumeName);
        }else{ //segmented decay pipe
          G4Tubs* pipe_segments[30];  // just have a large array. I don't know how many pipe segments there are, but it's probably not this many.
          G4VSolid* unioned_pipe_segments[30];
          //segmented_offset=fOffsetSegmentedDecayPipes;
          //for(int iii=0; iii<3; iii++) InitialPipeXYPosition[iii] = info.fPosition[iii]; // Save the info for later
        /*
          G4double fSegmentedDecayPipeLengths = fDecayPipeLength/fNumberSegmentedDecayPipe;
          fDecayPipeSegment1_CentPosZ = -fSegmentedDecayPipeLengths;  // May need to use the set command
          fDecayPipeSegment2_CentPosZ = 0.;  // May need to use the set command
          fDecayPipeSegment3_CentPosZ = fSegmentedDecayPipeLengths;  // May need to use the set command
        */
          // So, the problem here is that there isn't a mother volume to embed the pipe in. So, first assume the central segment is centered in XY. If it isn't, then the offset will be applied to info.fPosition[0,1].
          fOuterDecayPipeSegmentBuffer = 1.0*CLHEP::cm / 4.; // half of extra margin to apply to the outer segments (gets doubled by the z-drawing)
          G4double SegPosition[4][3];            // [centroid x,y,z, & 1/2 segment length][pipe segment]
          for(int ipipeseg=0; ipipeseg<fNumberSegmentedDecayPipe; ipipeseg++){ // go from upstream to downstream
                for( int isegposition = 0; isegposition<2; isegposition++) SegPosition[isegposition][ipipeseg] = info.fPosition[isegposition];
                SegPosition[2][ipipeseg] = 0.*CLHEP::cm;
                SegPosition[3][ipipeseg] = 0.*CLHEP::cm;
          }
          // DO each pipe segment manually
          // Central: Segment2  Store the SegPosition in XY for later use
          SegPosition[0][1] += fOffsetSegmentedDecayPipes ? fDecayPipeSegment2_XOffset : 0.;
          SegPosition[1][1] += fOffsetSegmentedDecayPipes ? fDecayPipeSegment2_YOffset : 0.;
          SegPosition[2][1] = fDecayPipeSegment2_CentPosZ; // offset for the extra margin, 1cm for the outer ends, and will need to extend the length of the end pieces by 1 cm
          SegPosition[3][1] = fSegmentedDecayPipeLengths/2.;  // slightly increase ends overall length by 1 cm (1/2 for half-length).
          pipe_segments[1] = new G4Tubs(volumeName+"PipeSegment2", info.fParams[0], info.fParams[1], SegPosition[3][1], 0.,360.0*CLHEP::degree );
          // Upstream: Segment1  Need to
          SegPosition[0][0] = fDecayPipeSegment1_XOffset - SegPosition[0][1]; // p1 - p2
          SegPosition[1][0] = fDecayPipeSegment1_YOffset - SegPosition[1][1];
          SegPosition[2][0] = fDecayPipeSegment1_CentPosZ - fOuterDecayPipeSegmentBuffer; // offset for the extra margin, 0.5cm for the outer ends, and will need to extend the length of the end pieces by .5 cm
          SegPosition[3][0] = fSegmentedDecayPipeLengths/2. + fOuterDecayPipeSegmentBuffer;  // slightly increase ends overall length by 1 cm (1/2 for half-length).
          pipe_segments[0] = new G4Tubs(volumeName+"PipeSegment1", info.fParams[0], info.fParams[1], SegPosition[3][0], 0.,360.0*CLHEP::degree );
          // Downstream: Segment3
          SegPosition[0][2] = fDecayPipeSegment3_XOffset - SegPosition[0][1];
          SegPosition[1][2] = fDecayPipeSegment3_YOffset - SegPosition[1][1];
          SegPosition[2][2] = fDecayPipeSegment3_CentPosZ + fOuterDecayPipeSegmentBuffer; // offset for the extra margin, 1cm for the outer ends, and will need to extend the length of the end pieces by 1 cm
          SegPosition[3][2] = fSegmentedDecayPipeLengths/2. + fOuterDecayPipeSegmentBuffer;  // slightly increase ends overall length by 1 cm (1/2 for half-length).
          pipe_segments[2] = new G4Tubs(volumeName+"PipeSegment3", info.fParams[0], info.fParams[1], SegPosition[3][2], 0.,360.0*CLHEP::degree );
          // Done with pipe segment creation, Now build the decay pipe object.
          unioned_pipe_segments[0] = new G4UnionSolid(volumeName+"UnionPipeSections12",pipe_segments[1],pipe_segments[0],0, G4ThreeVector(SegPosition[0][0],SegPosition[1][0],SegPosition[2][0]));
          unioned_pipe_segments[1] = new G4UnionSolid(volumeName+"UnionPipeSections123",unioned_pipe_segments[0],pipe_segments[2],0, G4ThreeVector(SegPosition[0][2],SegPosition[1][2],SegPosition[2][2]));
          info.fCurrent = new G4LogicalVolume(unioned_pipe_segments[1], G4Material::GetMaterial("Steel316"), volumeName);
          // Now shift the central position of the central segment by the amount we desire to move it off-axis. We only want to do this once...
          if( abs(info.fPosition[0]) < 1e-12*CLHEP::mm && abs(SegPosition[0][1]) > 1e-12*CLHEP::mm ) info.fPosition[0] += SegPosition[0][1];
          if( abs(info.fPosition[1]) < 1e-12*CLHEP::mm && abs(SegPosition[1][1]) > 1e-12*CLHEP::mm ) info.fPosition[1] += SegPosition[1][1];
        }// end else for if(!fUseSegmentedDecayPipe)
#endif
      }// end if (name == G4String("DecayPipeOuterWall"))

      //if (name == G4String("DecayPipeVolume")) {  info.fParams[0] = 0.; // such that the decay pipe wall & volume can be surveyable.         info.fParams[1] = fDecayPipeRadius - 0.010*CLHEP::mm;        info.fParams[2] = fDecayPipeLength ; G4Tubs* tubs = new G4T$
      if (name == G4String("DecayPipeVolume")) {
        info.fParams[0] = 0.; // such that the decay pipe wall & volume can be surveyable.
        info.fParams[1] = fDecayPipeRadius - 0.010*CLHEP::mm;
        info.fParams[2] = fDecayPipeLength ;
#ifndef ENABLE_SEGMENTED_DECAY_PIPE
        G4Tubs* tubs = new G4Tubs(volumeName, info.fParams[0], info.fParams[1],
                                 info.fParams[2]/2., 0., 360.0*CLHEP::degree);
        info.fCurrent = new G4LogicalVolume(tubs, G4Material::GetMaterial("DecayPipeGas"), volumeName);
#else
        if(!fUseSegmentedDecayPipe){ // Standard decay pipe volume
          G4Tubs* tubs = new G4Tubs(volumeName, info.fParams[0], info.fParams[1],
                                 info.fParams[2]/2., 0., 360.0*CLHEP::degree);
          info.fCurrent = new G4LogicalVolume(tubs, G4Material::GetMaterial("DecayPipeGas"), volumeName);
        }else{ //segmented decay pipe
          G4Tubs* pipe_segments[30];  // just have a large array. I don't know how many pipe segments there are, but it's probably not this many.
          G4VSolid* unioned_pipe_segments[30];
          //segmented_offset=fOffsetSegmentedDecayPipes;
          //for(int iii=0; iii<3; iii++) InitialPipeXYPosition[iii] = info.fPosition[iii]; // Save the info for later
        /*
          G4double fSegmentedDecayPipeLengths = fDecayPipeLength/fNumberSegmentedDecayPipe;
          fDecayPipeSegment1_CentPosZ = -fSegmentedDecayPipeLengths;  // May need to use the set command
          fDecayPipeSegment2_CentPosZ = 0.;  // May need to use the set command
          fDecayPipeSegment3_CentPosZ = fSegmentedDecayPipeLengths;  // May need to use the set command
        */
          // So, the problem here is that there isn't a mother volume to embed the pipe in. So, first assume the central segment is centered in XY. If it isn't, then the offset will be applied to info.fPosition[0,1].
          fOuterDecayPipeSegmentBuffer = 0.*CLHEP::cm;
          G4double SegPosition[4][3];            // [centroid x,y,z, & 1/2 segment length][pipe segment]
          for(int ipipeseg=0; ipipeseg<fNumberSegmentedDecayPipe; ipipeseg++){ // go from upstream to downstream
                for( int isegposition = 0; isegposition<2; isegposition++) SegPosition[isegposition][ipipeseg] = info.fPosition[isegposition];
                SegPosition[2][ipipeseg] = 0.*CLHEP::cm;
                SegPosition[3][ipipeseg] = 0.*CLHEP::cm;
          }
          // DO each pipe segment manually
          // Central: Segment2  Store the SegPosition in XY for later use
          SegPosition[0][1] += fOffsetSegmentedDecayPipes ? fDecayPipeSegment2_XOffset : 0.;
          SegPosition[1][1] += fOffsetSegmentedDecayPipes ? fDecayPipeSegment2_YOffset : 0.;
          SegPosition[2][1] = fDecayPipeSegment2_CentPosZ; // offset for the extra margin, 1cm for the outer ends, and will need to extend the length of the end pieces by 1 cm
          SegPosition[3][1] = fSegmentedDecayPipeLengths/2.;  // slightly increase ends overall length by 1 cm (1/2 for half-length).
          pipe_segments[1] = new G4Tubs(volumeName+"PipeSegment2", info.fParams[0], info.fParams[1], SegPosition[3][1], 0.,360.0*CLHEP::degree );
          // Upstream: Segment1  Need to
          SegPosition[0][0] = fDecayPipeSegment1_XOffset - SegPosition[0][1]; // p1 - p2
          SegPosition[1][0] = fDecayPipeSegment1_YOffset - SegPosition[1][1];
          SegPosition[2][0] = fDecayPipeSegment1_CentPosZ ;
          SegPosition[3][0] = fSegmentedDecayPipeLengths/2. ;
          pipe_segments[0] = new G4Tubs(volumeName+"PipeSegment1", info.fParams[0], info.fParams[1], SegPosition[3][0], 0.,360.0*CLHEP::degree );
          // Downstream: Segment3
          SegPosition[0][2] = fDecayPipeSegment3_XOffset - SegPosition[0][1];
          SegPosition[1][2] = fDecayPipeSegment3_YOffset - SegPosition[1][1];
          SegPosition[2][2] = fDecayPipeSegment3_CentPosZ ;
          SegPosition[3][2] = fSegmentedDecayPipeLengths/2. ;
          pipe_segments[2] = new G4Tubs(volumeName+"PipeSegment3", info.fParams[0], info.fParams[1], SegPosition[3][2], 0.,360.0*CLHEP::degree );
          // Done with pipe segment creation, Now build the decay pipe object.
          unioned_pipe_segments[0] = new G4UnionSolid(volumeName+"UnionPipeSections12",pipe_segments[1],pipe_segments[0],0, G4ThreeVector(SegPosition[0][0],SegPosition[1][0],SegPosition[2][0]));
          unioned_pipe_segments[1] = new G4UnionSolid(volumeName+"UnionPipeSections123",unioned_pipe_segments[0],pipe_segments[2],0, G4ThreeVector(SegPosition[0][2],SegPosition[1][2],SegPosition[2][2]));
          info.fCurrent = new G4LogicalVolume(unioned_pipe_segments[1], G4Material::GetMaterial("DecayPipeGas"), volumeName);
          // Now shift the central position of the central segment by the amount we desire to move it off-axis. We only want to do this once...
          if( abs(info.fPosition[0]) < 1e-12*CLHEP::mm && abs(SegPosition[0][1]) > 1e-12*CLHEP::mm ) info.fPosition[0] += SegPosition[0][1];
          if( abs(info.fPosition[1]) < 1e-12*CLHEP::mm && abs(SegPosition[1][1]) > 1e-12*CLHEP::mm ) info.fPosition[1] += SegPosition[1][1];
        }// end else for if(!fUseSegmentedDecayPipe)
#endif
      } // end if (name == G4String("DecayPipeVolume"))
    }else{
// 0000000000000000000000000000 if the user wishes to attempt to make an elliptical decay pipe  20210108 -Pierce Weatherly  000000000000000000000000000000000000000000000000
        // Set them if not set
      if(fDecayPipeEllipseXA < 0.){
        if(abs(fDecayPipeEllipticalDeviationXA) > 1e-7*CLHEP::mm )  SetDecayPipeEllipseXA(fDecayPipeRadius + fDecayPipeEllipticalDeviationXA);
        else SetDecayPipeEllipseXA(fDecayPipeRadius);
        std::cerr<<  "    >>SetDecayPipeEllipseXA: XA (or A) = R + dXA = "<< fDecayPipeEllipseXA << " = "<<fDecayPipeRadius <<" + "<<fDecayPipeEllipticalDeviationXA<<" [mm]"<<std::endl;
          // Now set fDecayPipeEllipticalDeviationXA to zero to fix the Elliptical Parameter A
          SetDecayPipeEllipticalDeviationXA(0.);
      }else{  // if using XA & dXA simultaneously
        if( abs(fDecayPipeEllipticalDeviationXA) > 1e-6*CLHEP::mm ){
          std::cerr<<"    >>SetDecayPipeEllipseXA: XA* (or A*) = XA + dXA = "<< fDecayPipeEllipseXA << " + "<< fDecayPipeEllipticalDeviationXA;
          SetDecayPipeEllipseXA(fDecayPipeEllipseXA + fDecayPipeEllipticalDeviationXA);
          std::cerr<<" = "<<fDecayPipeEllipseXA<<" [mm]"<<std::endl;
          // Now set fDecayPipeEllipticalDeviationXA to zero to fix the Elliptical Parameter A
          SetDecayPipeEllipticalDeviationXA(0.);
        }
      }
      if(fDecayPipeEllipseYB < 0.){
        if(abs(fDecayPipeEllipticalDeviationYB) > 1e-7*CLHEP::mm ) SetDecayPipeEllipseYB(fDecayPipeRadius + fDecayPipeEllipticalDeviationYB);
        else SetDecayPipeEllipseYB(fDecayPipeRadius);
        std::cerr<<  "    >>SetDecayPipeEllipseYB: YB (or B) = R + dYB = "<< fDecayPipeEllipseYB << " = "<<fDecayPipeRadius <<" + "<<fDecayPipeEllipticalDeviationYB<<" [mm]"<<std::endl;
          // Now set fDecayPipeEllipticalDeviationYB to zero to fix the Elliptical Parameter B
          SetDecayPipeEllipticalDeviationYB(0.);
      }else{  // if using YB & dYB simultaneously
        if( abs(fDecayPipeEllipticalDeviationYB) > 1e-6*CLHEP::mm ){
          std::cerr<<"    >>SetDecayPipeEllipseYB: YB* (or B*) = YB + dYB = "<< fDecayPipeEllipseYB << " + "<< fDecayPipeEllipticalDeviationYB;
          SetDecayPipeEllipseYB(fDecayPipeEllipseYB + fDecayPipeEllipticalDeviationYB);
          std::cerr<<" = "<<fDecayPipeEllipseYB<<" [mm]"<<std::endl;
          // Now set fDecayPipeEllipticalDeviationYB to zero to fix the Elliptical Parameter B
          SetDecayPipeEllipticalDeviationYB(0.);
        }
      }
      std::cerr << "  Now Creating Elliptical Decay Pipe Component: " << name <<std::endl;
        //      Keep outer concrete cyllindrical and subtract the solid G4EllipticalTube from solid cylinder/elliptical    https://www.researchgate.net/post/How_can_I_create_a_Hollow_box_in_Geant4_geometry
      if (name == G4String("DecayPipeConcrete")) {
        info.fParams.resize(5,0.);      // Expand to go from (r, r+dr, z) to (r, r+dr, z, a=dx, b=dy).
        const LBNEVolumePlacementData *plInfo = Find(name, G4String("DecayPipeHall"), G4String("Create"));
        info.fTypeName = G4String("EllipticalTube");
        // WAS: info.fParams[0] = std::min(fDecayPipeRadius, std::min(fDecayPipeEllipseXA, fDecayPipeEllipseYB)) + 2.0*fDecayPipeWallThick + 20.0*CLHEP::cm + 2.0*CLHEP::cm; // Semi-minor axis of of concrete ellipsoid
        info.fParams[0] = 0.; //Overly complicated, just make it solid instead by setting r_inner = 0.
        info.fParams[1] = std::min(plInfo->fParams[0], plInfo->fParams[1])/2.0 - 1.0*CLHEP::m;          // Outer radius of concrete tube is either the inner hall wall or a meter away from half the outer hall wall?
        // fill with concrete.  Rock is a bit different
        // from concrete, but O.K. at such last distance from beam axis. Leave one meter for misalignment..
        info.fParams[2] = fDecayPipeLength + 2.0*CLHEP::cm; // Add extra margin, 2 on each side, as there will be the container volume
        info.fParams[3] = fDecayPipeEllipseXA + 2.0*fDecayPipeWallThick + 20.0*CLHEP::cm + 2.0*CLHEP::cm;  // Inner radius of concrete, carved ellipsoid XA parameter
        info.fParams[4] = fDecayPipeEllipseYB + 2.0*fDecayPipeWallThick + 20.0*CLHEP::cm + 2.0*CLHEP::cm;  // Inner radius of concrete, carved ellipsoid YB parameter
        std::cout<<"        "<<name<<" info.fParams: "<<info.fParams[0]<<", "<<info.fParams[1]<<", "<<info.fParams[2]<< ", "<<info.fParams[3]<<", "<<info.fParams[4]<<std::endl;
        // Generate outer volume of DecayPipeConcrete
        G4Tubs* tubs0 = new G4Tubs(volumeName+"OuterSolidVolume", info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.0*CLHEP::degree );
        // Create Inner volumes to hollow out of DecayPipeConcreteOuterVolume
        G4EllipticalTube* elliptube0 = new G4EllipticalTube(volumeName+"EllipticalInnerCavity", info.fParams[3], info.fParams[4], info.fParams[2]/2.);  // A, B, Z
        // This will be the final volume       Old:  G4Tubs* tubs = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.0*CLHEP::degree );
        G4SubtractionSolid* tubs = new G4SubtractionSolid(volumeName, tubs0, elliptube0); // Solid volume. May need to use G4Solid* ? A subtracted volume: tubs = tubs0 - elliptube0
        info.fCurrent = new G4LogicalVolume(tubs, G4Material::GetMaterial("Concrete"), volumeName);
        std::cerr << "   DecayPipe Elliptical Cross-Section for " << name <<" ("<<volumeName<<")  Parameters "<<std::endl;
        std::cerr << "      OuterSolidVolume: r_inner = " << info.fParams[0] << " , r_outer = "<< info.fParams[1] << " , DecayPipeLength + 2 cm = "<< info.fParams[2] << std::endl;
        std::cerr << "      EllipticalInnerCavity: A = " << info.fParams[3] << " , B = "<< info.fParams[4] << std::endl;
        // Now, re-store the info for the survey. [1] and [2] are the same
        info.fParams[0] = std::min(info.fParams[3], info.fParams[4]);
        info.fParams.resize(3,0.);      // Expand to go from (r, r+dr, z) to (r, r+dr, z, a=dx, b=dy).

      }// end DecayPipeConcrete EllipticalCX
      if (name == G4String("DecayPipeWall")) {
        info.fParams.resize(5,0.);      // Expand to go from (r, r+dr, z) to (z, a_inner, b_inner, a_outer, b_outer).
        info.fTypeName = G4String("EllipticalTube");
        //see comments on "DecayPipeConcrete" build above
        info.fParams[0] = fDecayPipeLength + 1.0*CLHEP::cm; // z, Add extra margin
        info.fParams[1] = fDecayPipeEllipseXA;  // Inner radius of concrete, carved ellipsoid XA parameter      was) fDecayPipeRadius; // such that the decay pipe wall & volume can be surveyable.
        info.fParams[2] = fDecayPipeEllipseYB;  //      fDecayPipeRadius + fDecayPipeWallThick;
        info.fParams[3] = fDecayPipeEllipseXA + fDecayPipeWallThick;  // Inner radius of concrete, carved ellipsoid XA parameter
        info.fParams[4] = fDecayPipeEllipseYB + fDecayPipeWallThick ;  // Inner radius of concrete, carved ellipsoid YB parameter
        std::cout<<"        "<<name<<" info.fParams: "<<info.fParams[0]<<", "<<info.fParams[1]<<", "<<info.fParams[2]<< ", "<<info.fParams[3]<<", "<<info.fParams[4]<<std::endl;

        // was)        G4Tubs* tubs = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.*CLHEP::degree);
        G4EllipticalTube* elliptube_inner = new G4EllipticalTube(volumeName+"EllipInnerShell", info.fParams[1], info.fParams[2], info.fParams[0]/2.);
        G4EllipticalTube* elliptube_outer = new G4EllipticalTube(volumeName+"EllipOuterShell", info.fParams[3], info.fParams[4], info.fParams[0]/2.);
        G4SubtractionSolid* tubs = new G4SubtractionSolid(volumeName,elliptube_outer,elliptube_inner);
        info.fCurrent = new G4LogicalVolume(tubs, G4Material::GetMaterial("Steel316"), volumeName);
        std::cerr << "   DecayPipe Elliptical Cross-Section for " << name <<" ("<<volumeName<<")  Parameters "<<std::endl;
        std::cerr << "      Length + 1 cm = "<< info.fParams[0] <<" , thickness = "<< fDecayPipeWallThick << std::endl;
        std::cerr << "      InnerSolidVolume:  A = " << info.fParams[1] << " , B = "<< info.fParams[2] <<std::endl;
        std::cerr << "      OuterHollowCavity: A + thickness = " << info.fParams[3] << " , B + thickness = "<< info.fParams[4] << std::endl;
        // Now, re-store the info for the survey. [1] and [2] are the same
        info.fParams[0] = std::min(info.fParams[1], info.fParams[2]);
        info.fParams[1] = std::max(info.fParams[3], info.fParams[4]);
        info.fParams[2] = fDecayPipeLength + 1.0*CLHEP::cm;
        info.fParams.resize(3,0.);      // Expand to go from (r, r+dr, z) to (r, r+dr, z, a=dx, b=dy).
      }// end DecayPipeWall EllipticalCX
      if (name == G4String("DecayPipeOuterWall")) {
        info.fTypeName = G4String("EllipticalTube");
        info.fParams.resize(5,0.);      // Expand to go from (r, r+dr, z) to (r, r+dr, z, a=dx, b=dy).
        info.fParams[0] = fDecayPipeLength + 1.0*CLHEP::cm;     // z, add extra margin
        info.fParams[1] = fDecayPipeEllipseXA + 20.0*CLHEP::cm + fDecayPipeWallThick;    // such that the decay pipe wall & volume  can be surveyable.
        info.fParams[2] = fDecayPipeEllipseYB + 20.0*CLHEP::cm + fDecayPipeWallThick;    // such that the decay pipe wall & volume  can be surveyable.
        info.fParams[3] = fDecayPipeEllipseXA + 2.0*fDecayPipeWallThick + 20.0*CLHEP::cm ;
        info.fParams[4] = fDecayPipeEllipseYB + 2.0*fDecayPipeWallThick + 20.0*CLHEP::cm ;
        std::cout<<"        "<<name<<" info.fParams: "<<info.fParams[0]<<", "<<info.fParams[1]<<", "<<info.fParams[2]<< ", "<<info.fParams[3]<<", "<<info.fParams[4]<<std::endl;
        //      G4Tubs* tubs = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.*CLHEP::degree);
        G4EllipticalTube* elliptube_inner = new G4EllipticalTube(volumeName+"EllipInnerShell", info.fParams[1], info.fParams[2], info.fParams[0]/2.);
        G4EllipticalTube* elliptube_outer = new G4EllipticalTube(volumeName+"EllipOuterShell", info.fParams[3], info.fParams[4], info.fParams[0]/2.);
        G4SubtractionSolid* tubs = new G4SubtractionSolid(volumeName,elliptube_outer,elliptube_inner);
        info.fCurrent = new G4LogicalVolume(tubs, G4Material::GetMaterial("Steel316"), volumeName);
        std::cerr << "   DecayPipe Elliptical Cross-Section for " << name <<" ("<<volumeName<<")  Parameters "<<std::endl;
        std::cerr << "      Length + 1 cm = "<< info.fParams[0] <<" , thickness*2 +20cm = "<< 2.0*fDecayPipeWallThick + 20.0*CLHEP::cm << std::endl;
        std::cerr << "      InnerSolidVolume:  A = " << info.fParams[1] << " , B = "<< info.fParams[2] << std::endl;
        std::cerr << "      OuterHollowCavity: A + thickness = " << info.fParams[3] << " , B + thickness = "<< info.fParams[4] << std::endl;
        info.fParams[0] = std::min(info.fParams[1], info.fParams[2]);
        info.fParams[1] = std::max(info.fParams[3], info.fParams[4]);
        info.fParams[2] = fDecayPipeLength + 1.0*CLHEP::cm;
        info.fParams.resize(3,0.);      // Expand to go from (r, r+dr, z) to (r, r+dr, z, a=dx, b=dy).
      }// end DecayPipeOuterWall EllipticalCX
       if (name == G4String("DecayPipeVolume")) {
        info.fTypeName = G4String("EllipticalTube");
        info.fParams.resize(3,0.);      // Expand to go from (r, r+dr, z) to (r, r+dr, z, a=dx, b=dy).
                //Old)  info.fParams[0] = 0.; // such that the decay pipe wall & volume can be surveyable.         info.fParams[1] = fDecayPipeRadius - 0.010*CLHEP::mm;
        info.fParams[0] = fDecayPipeEllipseXA - 0.010*CLHEP::mm;
        info.fParams[1] = fDecayPipeEllipseYB - 0.010*CLHEP::mm;
        info.fParams[2] = fDecayPipeLength ;
        std::cout<<"        "<<name<<" info.fParams: "<<info.fParams[0]<<", "<<info.fParams[1]<<", "<<info.fParams[2]<<std::endl;
        // G4Tubs* tubs =       new G4Tubs(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2., 0., 360.0*CLHEP::degree);
        G4EllipticalTube* tubs =        new G4EllipticalTube(volumeName, info.fParams[0], info.fParams[1], info.fParams[2]/2.);
        info.fCurrent = new G4LogicalVolume(tubs, G4Material::GetMaterial("DecayPipeGas"), volumeName);
        std::cerr << "   DecayPipe Elliptical Cross-Section for " << name <<" ("<<volumeName<<")  Parameters "<<std::endl;
        std::cerr << "      Length = "<< info.fParams[2]  << std::endl;
        std::cerr << "      GasSolidVolume:  A - 10 um= " << info.fParams[0] << " , B - 10 um = "<< info.fParams[1] <<std::endl;
      }// end DecayPipeVolume (gas vol) EllipticalCX
   }// end elliptical-cx decay pipe


/*	// Old simple decay pipe code start; kept for posterity
    if (name == G4String("DecayPipeConcrete")) {
       const LBNEVolumePlacementData *plInfo = Find(name, G4String("DecayPipeHall"), G4String("Create"));       
        info.fParams[0] = fDecayPipeRadius + 2.0*fDecayPipeWallThick + 20.0*CLHEP::cm + 2.0*CLHEP::cm;
        info.fParams[1] = std::min(plInfo->fParams[0], plInfo->fParams[1])/2.0 - 1.0*CLHEP::m; 
	// fill with concrete.  Rock is a bit different 
	// from concrete, but O.K. at such last distance from beam axis. Leave one meter for misalignment..
        info.fParams[2] = fDecayPipeLength + 2.0*CLHEP::cm; // Add extra margin, 2 on each side, as there will 
	                                                         // be the container volume  
        G4Tubs* tubs = new G4Tubs(volumeName, info.fParams[0], info.fParams[1],
	                            info.fParams[2]/2., 0., 360.0*CLHEP::degree );
        info.fCurrent = new G4LogicalVolume(tubs, G4Material::GetMaterial("Concrete"), volumeName);
    }
    if (name == G4String("DecayPipeWall")) {
        info.fParams[0] = fDecayPipeRadius; // such that the decay pipe wall & volume 
	  // can be surveyable. 
        info.fParams[1] = fDecayPipeRadius + fDecayPipeWallThick;
        info.fParams[2] = fDecayPipeLength + 1.0*CLHEP::cm; // Add extra margin 
        G4Tubs* tubs = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], 
	                         info.fParams[2]/2., 0., 360.*CLHEP::degree);
        info.fCurrent = new G4LogicalVolume(tubs, G4Material::GetMaterial("Steel316"), volumeName);
    }
    if (name == G4String("DecayPipeOuterWall")) {
        info.fParams[0] = fDecayPipeRadius + 20.0*CLHEP::cm + fDecayPipeWallThick; // such that the decay pipe wall & volume 
	  // can be surveyable. 
        info.fParams[1] = fDecayPipeRadius + 2.0*fDecayPipeWallThick + 20.0*CLHEP::cm ;
        info.fParams[2] = fDecayPipeLength + 1.0*CLHEP::cm; // Add extra margin 
        G4Tubs* tubs = new G4Tubs(volumeName, info.fParams[0], info.fParams[1], 
	                         info.fParams[2]/2., 0., 360.*CLHEP::degree);
        info.fCurrent = new G4LogicalVolume(tubs, G4Material::GetMaterial("Steel316"), volumeName);
    }

     if (name == G4String("DecayPipeVolume")) {
        info.fParams[0] = 0.; // such that the decay pipe wall & volume 
	  // can be surveyable. 
        info.fParams[1] = fDecayPipeRadius - 0.010*CLHEP::mm;
        info.fParams[2] = fDecayPipeLength ; 
        G4Tubs* tubs = new G4Tubs(volumeName, info.fParams[0], info.fParams[1],
	                         info.fParams[2]/2., 0., 360.0*CLHEP::degree);
        info.fCurrent = new G4LogicalVolume(tubs, G4Material::GetMaterial("DecayPipeGas"), volumeName);
    }
	// Old simple decay pipe code end. Replaced with segmented, elliptical enabled decay pipe	20210719 -Pierce Weatherly
*/
     //Resume normal code from elliptical/segmented addition

     // Don't know if snout should be made elliptical or not for the elliptical decay pipe study? 20210112 -Pierce Weatherly
     if (name == G4String("DecayPipeSnout")) {
	LBNERunManager *pRunManager=static_cast<LBNERunManager*> (LBNERunManager::GetRunManager());
        const LBNEDetectorConstruction *pDet = 
	    static_cast<const LBNEDetectorConstruction*> (pRunManager->GetUserDetectorConstruction());
        info.fParams[0] = 0.; // Centered  
	  // can be surveyable. 
        info.fParams[1] = ((50.0*in*std::sqrt(2.))/std::cos(pDet->GetBeamlineAngle()) + 1.0*CLHEP::cm)/2.;
        info.fParams[2] = 25.5*in +
	                  25.0*in*std::abs(std::sin(pDet->GetBeamlineAngle())) + 15.0*in + 201.*in;
			  // 15 in is the space upstream of the window box 
			  // and the upstream part is the window holder, which will have to be rotated. 
			  // the distance between the downstream end of the window unit and the beginning of 
			  // the decay pipe. 
			  // Ref Drawing 2251.000-ME-487107 + drawing from Rich Stefaneck, who obtained it
			  // from Diane Reiztner
			  // see also Doc db 5339-v5, page 30 
	std::cerr << " radius of the snout " << info.fParams[1] << " Length " << info.fParams[2] << std::endl;		  
        G4Tubs* tubs = new G4Tubs(volumeName, info.fParams[0], info.fParams[1],
	                            info.fParams[2]/2., 0., 360.*CLHEP::degree);
        info.fCurrent = new G4LogicalVolume(tubs, G4Material::GetMaterial("DecayPipeGas"), volumeName);
	info.fPosition[2] = fDecayPipeWindowZLocation + info.fParams[2]/2. - 19.84*in; 
	 // This last number is the distance 
	 // between the upstream side of the container volume and the window itself, 
	 // and the length of the buffer volume, snout to snout container.  
	std::cerr << " Z Position  of the snout window " << info.fPosition[2] << std::endl;
	// the last number deduced from drawing 2251.000-ME-487107, right side (Scale 1/4 ) Correct within an inch 
	// or so 
     }

  } // End if decay pipe. 
  fSubVolumes.insert(std::pair<G4String, LBNEVolumePlacementData>(name, info));
  return &(fSubVolumes.find(name)->second);

}

// Place a volume, single copy. 
G4PVPlacement* LBNEVolumePlacements::PlaceFinal(const G4String &name, G4VPhysicalVolume *mother) {
	
    const bool debugIsOn = false;			       
    G4LogicalVolume *lMother=mother->GetLogicalVolume();			       
    std::map<G4String, LBNEVolumePlacementData>::iterator it = fSubVolumes.find(name);
    if (it == fSubVolumes.end()) {
      std::ostringstream mStrStr;
      mStrStr << " Internal error for " << name << " Mother Volume not found " << std::endl;
      G4String mStr(mStrStr.str());
      G4Exception("LBNEVolumePlacements::PlaceFinal", " ", FatalErrorInArgument, mStr.c_str()); 
    }  
    std::string surveyedPtName("blank");
    if (debugIsOn) std::cerr << " LBNEVolumePlacements::PlaceFinal, name is " << name << std::endl;
    // List of suported cases, nomenclature confusion.. Otherwise, name Surveyed point would get too long. 
    if (name == G4String("UpstreamTargetAssembly")) surveyedPtName = std::string("Canister");
    if (name == G4String("TargetUpstrDownstrHeContainer")) surveyedPtName = std::string("HeTube");
    if (name == G4String("Horn1TargetDownstrHeContainer")) surveyedPtName = std::string("HeTube");
    if (name == G4String("Horn1TopLevelUpstr")) surveyedPtName = std::string("Horn1");
    if (name == G4String("Horn1TopLevelDownstr")) surveyedPtName = std::string("Horn1");
    // Simplified geometry, Horn1 Mother volume is polycone and contains the entire Horn1 
    if (name == G4String("TargetNoSplitHeContainer")) surveyedPtName = std::string("HeTube");
    if (name == G4String("Horn1PolyM1")) surveyedPtName = std::string("Horn1");
    if (name == G4String("LBNFSimpleHorn1Container")) surveyedPtName = std::string("Horn1");
    if (name == G4String("LBNFSimpleHorn2Container")) surveyedPtName = std::string("Horn2");
    if (name == G4String("LBNFSimpleHorn3Container")) surveyedPtName = std::string("Horn3");
    if (name == G4String("Horn2Hall")) surveyedPtName = std::string("Horn2");
    if (name == G4String("DecayPipeHall")) surveyedPtName = std::string("DecayPipe");
   
    LBNEVolumePlacementData &info=it->second;
    info.fMother  =  mother; 
    LBNESurveyor* theSurvey = LBNESurveyor::Instance();
    std::vector<double> posA(3,0.); 
    for (size_t k=0; k!=3; ++k) posA[k] = info.fPosition[k]; 
    if (debugIsOn) std::cerr << " LBNEVolumePlacements::PlaceFinal, Prior to alignment " << name << " half size " 
		<< info.fParams[2]/2. << " position X " << info.fPosition[0] 
	       << " Y " << info.fPosition[1] << " Z  " << info.fPosition[2] << std::endl;
    if (theSurvey->size() != 0) {
      G4ThreeVector deltaUpstrLeft(0., 0., 0.); 
      G4ThreeVector deltaUpstrRight(0., 0., 0.); 
      G4ThreeVector deltaDownstrLeft(0., 0., 0.); 
      G4ThreeVector deltaDownstrRight(0., 0., 0.); 
      std::vector<double> deltaUpstr(3, 0.); 
      std::vector<double> deltaDownstr(3, 0.); 
      std::vector<double> deltaSlopes(2, 0.); 
      // This code could be optimize a bit, by removing extra vector copies.. 
      for(std::vector<LBNESurveyedPt>::const_iterator itSurv = theSurvey->begin(); 
            itSurv != theSurvey->end(); itSurv++) {
	    if (itSurv->GetName().find(surveyedPtName) == std::string::npos) continue;
	      if (itSurv->GetName().find("Upstr") !=  std::string::npos) {
	        if (itSurv->GetName().find("Left") !=  std::string::npos) deltaUpstrLeft = itSurv->GetPosition(); 
		else if (itSurv->GetName().find("Right") !=  std::string::npos) deltaUpstrRight = itSurv->GetPosition(); 
	      } else if (itSurv->GetName().find("Downstr") !=  std::string::npos) {
	        if (itSurv->GetName().find("Left") !=  std::string::npos) deltaDownstrLeft = itSurv->GetPosition(); 
		else if (itSurv->GetName().find("Right") !=  std::string::npos) deltaDownstrRight = itSurv->GetPosition(); 
	      } 
       }
      for (size_t k=0; k != 3; ++k)  {
         if ((std::abs(deltaUpstrLeft[k]) > 2.0e-3*CLHEP::mm) && (std::abs(deltaUpstrLeft[k]) > 2.0e-3*CLHEP::mm)) 
	   deltaUpstr[k] = 0.5*(deltaUpstrLeft[k] + deltaUpstrRight[k]);
	 else if (std::abs(deltaUpstrLeft[k]) > 2.0e-3*CLHEP::mm)  deltaUpstr[k] = deltaUpstrLeft[k];
	 else if (std::abs(deltaUpstrRight[k]) > 2.0e-3*CLHEP::mm)  deltaUpstr[k] = deltaUpstrRight[k];
         if ((std::abs(deltaDownstrLeft[k]) > 2.0e-3*CLHEP::mm) && (std::abs(deltaDownstrLeft[k]) > 2.0e-3*CLHEP::mm)) 
	   deltaDownstr[k] = 0.5*(deltaDownstrLeft[k] + deltaDownstrRight[k]);
	 else if (std::abs(deltaDownstrLeft[k]) > 2.0e-3*CLHEP::mm)  deltaDownstr[k] = deltaDownstrLeft[k];
	 else if (std::abs(deltaDownstrRight[k]) > 2.0e-3*CLHEP::mm)  deltaDownstr[k] = deltaDownstrRight[k];
	 // Special case for the Helium tube that contains the target segments: 
	 // Only the dowstream measurements make sense 
	 if ((name == "TargetUpstrDownstrHeContainer") || (name == "Horn1TargetDownstrHeContainer"))  { 
//	   if (std::abs(deltaUpstr[k]) >  2.0e-3*CLHEP::mm) {
//	     std::cerr << " LBNEVolumePlacements::PlaceFinal The upstream section of the He Container is misaligned." << std::endl; 
//	     std::cerr << "   This makes little sense from a mechanical point of view. " << std::endl; 
//	     std::cerr << "   Suggested action: misaling the target canister instead. " << std::endl;
//	     std::cerr << "   Meanwhile, setting the deltaUpstream to 0. " << std::endl;
//	     deltaUpstr[k] = 0.;
//	   }
	 }
	 if (k != 2) {// Case by case for composite volumes..
           if (surveyedPtName == std::string("Horn1")) {
	      const double aTotalLength = fHorn1TopUpstrLength + fHorn1TopDownstrLength;
	
	      deltaSlopes[k] = (deltaDownstr[k] - deltaUpstr[k])/aTotalLength;
              if(name == G4String("Horn1TopLevelUpstr")) {
	        info.fPosition[k] += deltaUpstr[k] + deltaSlopes[k]*(fHorn1TopUpstrLength/2.) ;
	      } else if(name == G4String("Horn1TopLevelDownstr")) {
	        info.fPosition[k] += deltaUpstr[k] + deltaSlopes[k]*
	        	    (fHorn1TopUpstrLength + fHorn1TopDownstrLength/2.) ;
	      } 
           } else { //generic surveyed volume .
//	       std::cerr << " Valgrind unhappy, LBNEVolumePlacements, line 2251, k " << 
//	                k << " deltas " << deltaUpstr[k] << " " << deltaDownstr[k] << std::endl;
// Valgrind too picky.  Things are properly initialized in std::vector constructor. 
	      info.fPosition[k] += 0.5*(deltaUpstr[k] + deltaDownstr[k]);
              deltaSlopes[k] = (deltaDownstr[k] - deltaUpstr[k])/info.fParams[2]; 
	   }
	 }
      }
// Valgrind too picky.  Things are properly initialized in std::vector constructor. 
      if ((std::abs(deltaSlopes[0]) > 2.0e-9) || (std::abs(deltaSlopes[1]) > 2.0e-9)) { 
        info.fRotationIsUnitMatrix = false;
        info.fRotation.rotateY(-1.0*deltaSlopes[0]); // change sign?????? 	
        info.fRotation.rotateX(deltaSlopes[1]); // rotation in the YZ plane, axis is then X Commutative for small angles.. 
	// Shift the volume longitudinally if a signficant slope exists. 
	const double maxSlope = std::max(std::abs(deltaSlopes[0]), std::abs(deltaSlopes[1]));
	// assume they are tubes..for now, all surveyed points are assigned to tubes..Shift everything downstream 
	// (an convention arbitrary convention!...) 
	info.fParams[2] += std::sin(maxSlope)*info.fParams[1];
	// Note: position might have to revised as well.. On a case by case basis? 	
      }
    } // End of alignment. 
    if (debugIsOn)   std::cerr << " LBNEVolumePlacements::PlaceFinal, " << name << " half size " 
		<< info.fParams[2]/2. << " position X " << info.fPosition[0] 
	       << " Y " << info.fPosition[1] << " Z  " << info.fPosition[2] << std::endl;
    std::map<G4String, LBNEVolumePlacementData>::iterator itMother = 
       fSubVolumes.find(lMother->GetName());
    if (itMother != fSubVolumes.end()) {
//       LBNEVolumePlacementData &infoMother=itMother->second;
//      std::cerr << " .... Params for mother ";
//      for (size_t k=0; k!= infoMother.fParams.size(); k++) std::cerr << " " << infoMother.fParams[k] << ",";
//      std::cerr << " . " << std::endl;

    }
    G4PVPlacement *placement=0;
    G4String vpName(name); vpName += G4String("_P");
    if (name == "Horn1IOTransCont") {
      std::cerr << " PlaceFinal, Z-offset for " << name << " is " << info.fPosition << std::endl;
    }
//    std::cerr << " PlaceFinal , " << info.fCurrent->GetName() << " Last Position " 
//              << info.fPosition << " Length " << info.fParams[2] << std::endl;
    if (info.fRotationIsUnitMatrix) 
        placement=new G4PVPlacement((G4RotationMatrix *) 0, 
	                             info.fPosition, info.fCurrent, vpName, lMother, false, 0, fCheckVolumeOverLapWC);
    else {    
        std::cerr << " Rotated element, slope  X= " << info.fRotation.xz() << " Y " 
	          << info.fRotation.yz() << std::endl;
        placement=new G4PVPlacement(&info.fRotation, info.fPosition, info.fCurrent, 
	                             vpName, lMother, false, 0, fCheckVolumeOverLapWC);
    }
//    std::cerr << " PlaceFinal, done for volume " << name << std::endl;			     
    info.fIsPlaced = true;
    // Optionally, we could test for overlap after installing each new volume here. 				     
    return placement;			       
}
//



void LBNEVolumePlacements::PlaceFinalUpstrTarget(G4PVPlacement *mother) {
//
// We no longer support the 700 kW option, nor the implementation of the split target.. 
// However, the type of NuMI target we have to use depends on its length... 
//  The 2m. long target require larger diameter cooling tubes, taller fins => bigger Helium container 
// containment vessel. 
// 
    if (fUseCantileverTarget) {
	this->PlaceCantileverTarget();
	return;
    }
    
    if (!fUseRALTGTv1){
	if (fUse1p2MWSmallTgt || fUseCDR2015Optimized) {
	    std::cerr << " LBNEVolumePlacements::PlaceFinalUpstrTarget, small NuMI tgt selected " << std::endl;
	    this->PlaceFinalSmallTarget1p2MW(mother);
	} else {
	    std::cerr << " LBNEVolumePlacements::PlaceFinalUpstrTarget, NuMI target, 4mm cooling tube, November 2016.  " << std::endl;        		       
	    this->PlaceFinalUpstrTarget1p2MW(mother);
	}	
    } else {
	std::cerr << " LBNEVolumePlacements::PlaceFinalUpstrTarget, Simple target, 8mm radius rod, June 2017.  " << std::endl;        		       
       if (fDoubleRALTgt) {
            // Two RAL targets, e.g. 2m split into 2 x 1m
            this->PlaceDoubleRALTgt(mother);
        } else {
            this->PlaceRALTGTv1(mother);
        }

    }
}

void LBNEVolumePlacements::PrintAll() const {

 std::cout << "======================================================================================" << std::endl;
 std::cout << " Dump of all the Placed Volumes " << std::endl;
 for (std::map<G4String, LBNEVolumePlacementData>::const_iterator it= fSubVolumes.begin(); it!=fSubVolumes.end();
                              it++) {
			      
    const LBNEVolumePlacementData &info = it->second;
    std::cout << " SubVolume " << it->first << " of type " << info.fTypeName;
    if (info.fMother == 0) std::cout << " has no assigned mother volume" << std::endl;
    else std::cout << " is in logical volume " << info.fMother->GetLogicalVolume()->GetName() << std::endl;
    std::cout << " .... Params Values ";
    for (std::vector<double>::const_iterator ip=info.fParams.begin(); ip!=info.fParams.end(); ip++) 
      std::cout << " " << (*ip) << ", ";
    std::cout << std::endl;  
    std::cout << " .... Position " << info.fPosition;
    std::cout << std::endl;  
    if (!info.fRotationIsUnitMatrix) {
     std::cout << " .......... Has a rotation matrix ";
     info.fRotation.print(std::cout);
    }  
    std::cout << "-----------------------------------------------------------------------------------" << std::endl;
    
  }
  std::cout << "======================================================================================" << std::endl;
}
			       

const LBNEVolumePlacementData* LBNEVolumePlacements::Find(const G4String &name, 
                                                          const char *motherName, const char *descr) const {
  std::map<G4String, LBNEVolumePlacementData>::const_iterator itM = fSubVolumes.find(G4String(motherName));
  if (itM == fSubVolumes.end()) {
      std::ostringstream mStrStr;
      mStrStr << " Internal error for " << name << " to be placed in " 
              << motherName << "; mother not found " << "  descriptor " << G4String(descr) <<  std::endl;
      G4String mStr(mStrStr.str());
      G4String origin("LBNEVolumePlacements::Find");    
      G4Exception(origin, " ", FatalErrorInArgument, mStr.c_str());
      return 0; 
  }
  return &(itM->second); 
}  
//
// Currently a clone of G4PVPlacement::CheckOverlaps.  But we plan to upgrade it 
// to handle volume that interesct each other at tiny surfaces. 
// 
bool LBNEVolumePlacements::CheckOverlaps(const G4PVPlacement *plVol, G4int res, G4double tol, G4bool verbose) const {

  if (res<=0) { return false; }

  G4VSolid* solid = plVol->GetLogicalVolume()->GetSolid();
  G4LogicalVolume* motherLog = plVol->GetMotherLogical();
  if (!motherLog) { return false; }

  G4VSolid* motherSolid = motherLog->GetSolid();

  if (verbose)
  {
    G4cout << "Checking overlaps for volume " << plVol->GetName() << " ... ";
  }

  // Create the transformation from daughter to mother
  //
  G4AffineTransform Tm( plVol->GetRotation(), plVol->GetTranslation() );

  for (G4int n=0; n<res; n++)
  {
    // Generate a random point on the solid's surface
    //
    G4ThreeVector point = solid->GetPointOnSurface();

    // Transform the generated point to the mother's coordinate system
    //
    G4ThreeVector mp = Tm.TransformPoint(point);

    // Checking overlaps with the mother volume
    //
    if (motherSolid->Inside(mp)==kOutside)
    {
      G4double distin = motherSolid->DistanceToIn(mp);
      if (distin > tol)
      {
        if (verbose) G4cout << G4endl;
        if (verbose) G4cout << "WARNING - G4PVPlacement::CheckOverlaps()" << G4endl
               << "          Overlap is detected for volume "
               << plVol->GetName() << G4endl
               << "          with its mother volume "
               << motherLog->GetName() << G4endl
               << "          at mother local point " << mp << ", "
               << "overlapping by at least: " << G4BestUnit(distin, "Length")
               << G4endl;
        if (verbose) G4Exception("G4PVPlacement::CheckOverlaps()", "InvalidSetup",
                    JustWarning, "Overlap with mother volume !");
        return true;
      }
    }

    // Checking overlaps with each 'sister' volume
    //
    for (G4int i=0; i<motherLog->GetNoDaughters(); i++)
    {
      G4VPhysicalVolume* daughter = motherLog->GetDaughter(i);

      if (daughter == plVol) { continue; }

      // Create the transformation for daughter volume and transform point
      //
      G4AffineTransform Td( daughter->GetRotation(),
                            daughter->GetTranslation() );
      G4ThreeVector md = Td.Inverse().TransformPoint(mp);

      G4VSolid* daughterSolid = daughter->GetLogicalVolume()->GetSolid();
      if (daughterSolid->Inside(md)==kInside)
      {
        G4double distout = daughterSolid->DistanceToOut(md);
        if (distout > tol)
        {
         if (verbose)  G4cout << G4endl;
         if (verbose)  G4cout << "WARNING - G4PVPlacement::CheckOverlaps()" << G4endl
                 << "          Overlap is detected for volume "
                 << plVol->GetName() << G4endl
                 << "          with " << daughter->GetName() << " volume's"
                 << G4endl
                 << "          local point " << md << ", "
                 << "overlapping by at least: " << G4BestUnit(distout,"Length")
                 << G4endl;
         if (verbose)  G4Exception("G4PVPlacement::CheckOverlaps()", "InvalidSetup",
                      JustWarning, "Overlap with volume already placed !");
          return true;
        }
      }

      // Now checking that 'sister' volume is not totally included and
      // overlapping. Do it only once, for the first point generated
      //
      if (n==0)
      {
        // Generate a single point on the surface of the 'sister' volume
        // and verify that the point is NOT inside the current volume

        G4ThreeVector dPoint = daughterSolid->GetPointOnSurface();

        // Transform the generated point to the mother's coordinate system
        // and finally to current volume's coordinate system
        //
        G4ThreeVector mp2 = Td.TransformPoint(dPoint);
        G4ThreeVector msMp2 = Tm.Inverse().TransformPoint(mp2);

        if (solid->Inside(msMp2)==kInside)
        {
          if (verbose)  G4cout << G4endl;
          if (verbose)  G4cout << "WARNING - G4PVPlacement::CheckOverlaps()" << G4endl
                  << "          Overlap is detected for volume "
                  << plVol->GetName() << G4endl
                  << "          apparently fully encapsulating volume "
                  << daughter->GetName() << G4endl
                  << "          at the same level !" << G4endl;
          if (verbose)  G4Exception("G4PVPlacement::CheckOverlaps()", "InvalidSetup",
                       JustWarning, "Overlap with volume already placed !");
          return true;
        }
      }
    }
  }

  if (verbose)
  {
    G4cout << "OK! " << G4endl;
  }

  return false;
}
double LBNEVolumePlacements::GetMaxRadiusMotherHorn1() {
  double maxR=-1.0;
  for (size_t k=0; k!= fMotherHorn1AllRads.size(); k++) maxR = std::max(fMotherHorn1AllRads[k], maxR);
  return maxR; 
}

