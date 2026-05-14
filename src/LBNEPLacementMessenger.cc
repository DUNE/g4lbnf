//#include <fstream>

#include "LBNEDetectorConstruction.hh"

#include "G4UIdirectory.hh"
#include "G4UIcmdWithAString.hh"
#include "G4UIcmdWithABool.hh"
#include "G4UIcmdWithAnInteger.hh"
#include "G4UIcmdWithADoubleAndUnit.hh"
#include "G4UIcmdWithADouble.hh"
#include "G4UIcmdWithoutParameter.hh"
#include "G4UnitsTable.hh"
#include "LBNEPlacementMessenger.hh"

LBNEPlacementMessenger* LBNEPlacementMessenger::fInstance = 0;
LBNEPlacementMessenger* LBNEPlacementMessenger::Instance() {
  if (fInstance == 0) fInstance = new LBNEPlacementMessenger();
  return fInstance;
}

LBNEPlacementMessenger::~LBNEPlacementMessenger() {

}

LBNEPlacementMessenger::LBNEPlacementMessenger()
 {
   {
     fRemoveVolume = new G4UIcmdWithAString("/LBNE/det/removeVolume",this);
     fRemoveVolume->SetGuidance("Remove all daughters and sub volumes from a given volume. Volume itself is not removed");
     fRemoveVolume->SetParameterName("RemoveVolume",true);
     fRemoveVolume->SetDefaultValue(G4String(""));
     fRemoveVolume->AvailableForStates(G4State_PreInit);
   }
   //std::cerr << " LBNEPlacementMessenger::LBNEPlacementMessenger, contructor, starts " << std::endl;
   LBNEVolumePlacements* volP=LBNEVolumePlacements::Instance();
   {
   fDecayPipeLength  = new G4UIcmdWithADoubleAndUnit("/LBNE/det/decayPipeLength",this);
   fDecayPipeLength->SetGuidance("Length of the decay Pipe");
   fDecayPipeLength->SetParameterName("decayPipeLength",true);
   double value = volP->GetDecayPipeLength();
    fDecayPipeLength->SetDefaultValue (value);
   fDecayPipeLength->SetDefaultUnit ("m");
   fDecayPipeLength->SetUnitCandidates ("cm m");
   fDecayPipeLength->AvailableForStates(G4State_PreInit);
   }
   {
   fDecayPipeLongPosition  = new G4UIcmdWithADoubleAndUnit("/LBNE/det/decayPipeLongPosition",this);
   fDecayPipeLongPosition->SetGuidance("Longitudinal Position of the entrance window of the decay pipe with respect to target");
   fDecayPipeLongPosition->SetParameterName("decayPipeLongPosition",true);
   double value = volP->GetDecayPipeLongPosition();
    fDecayPipeLongPosition->SetDefaultValue (value);
   fDecayPipeLongPosition->SetDefaultUnit ("m");
   fDecayPipeLongPosition->SetUnitCandidates ("m cm");
   fDecayPipeLongPosition->AvailableForStates(G4State_PreInit);
   }
   {
   fDecayPipeRadius  = new G4UIcmdWithADoubleAndUnit("/LBNE/det/decayPipeRadius",this);
   fDecayPipeRadius->SetGuidance("Radius of the decay Pipe");
   fDecayPipeRadius->SetParameterName("decayPipeRadius",true);
   double value = volP->GetDecayPipeRadius();
    fDecayPipeRadius->SetDefaultValue (value);
   fDecayPipeRadius->SetDefaultUnit ("m");
   fDecayPipeRadius->SetUnitCandidates ("cm m");
   fDecayPipeRadius->AvailableForStates(G4State_PreInit);
   }
   {
   fDecayPipeUpstreamWindowThickness  = new G4UIcmdWithADoubleAndUnit("/LBNE/det/decayPipeUsptreamWindowThickness",this);
   fDecayPipeUpstreamWindowThickness->SetGuidance("Thickness of the upstream window of the decay pipe.");
   fDecayPipeUpstreamWindowThickness->SetParameterName("decayPipeUpstreamWindowThickness",true);
   double value = volP->GetDecayPipeUpstrWindowThick();
    fDecayPipeUpstreamWindowThickness->SetDefaultValue (value);
   fDecayPipeUpstreamWindowThickness->SetDefaultUnit ("mm");
   fDecayPipeUpstreamWindowThickness->SetUnitCandidates ("cm mm");
   fDecayPipeUpstreamWindowThickness->AvailableForStates(G4State_PreInit);
   }
   {
   fDecayPipeGas  = new G4UIcmdWithAString("/LBNE/det/decayPipeGas",this);
   fDecayPipeGas->SetGuidance("Gas inside of the decay Pipe. Only two options so far, Air or Helium ");
   fDecayPipeGas->SetParameterName("decayPipeGas",true);
   fDecayPipeGas->SetDefaultValue (G4String("Helium"));
   fDecayPipeGas->AvailableForStates(G4State_PreInit);
   }
   // Added elliptical decay pipe cross-sections, segmented decay pipe options 20210720 -Pierce Weatherly
   {
   fUseEllipticalDecayPipe  = new G4UIcmdWithABool("/LBNE/det/UseEllipticalDecayPipe",this);
   fUseEllipticalDecayPipe->SetGuidance("Use an elliptical decay pipe. Enables use of the elliptical parameters XA and YB, & deviations dXA and dYB commands");
   fUseEllipticalDecayPipe->SetParameterName("UseEllipticalDecayPipe",true);
   fUseEllipticalDecayPipe->SetDefaultValue (false);
   fUseEllipticalDecayPipe->AvailableForStates(G4State_PreInit);
   }
   {
   fDecayPipeEllipticalDeviationXA  = new G4UIcmdWithADoubleAndUnit("/LBNE/det/DecayPipeEllipticalDeviationXA",this);
   fDecayPipeEllipticalDeviationXA->SetGuidance("dXA = Deviation in the X-direction. A = R0 + dXA, where 1 = (X/A)^2 + (Y/B)^2.\nPos (Neg) X is Left (Right) direction; +Y is up, +Z points downstream.");
   fDecayPipeEllipticalDeviationXA->SetParameterName("DecayPipeEllipticalDeviationXA",true);
   double value = volP->GetDecayPipeEllipticalDeviationXA();
   fDecayPipeEllipticalDeviationXA->SetDefaultValue (value);
   fDecayPipeEllipticalDeviationXA->SetDefaultUnit ("cm");
   fDecayPipeEllipticalDeviationXA->SetUnitCandidates ("mm cm m");
   fDecayPipeEllipticalDeviationXA->AvailableForStates(G4State_PreInit);
   }
   {
   fDecayPipeEllipticalDeviationYB  = new G4UIcmdWithADoubleAndUnit("/LBNE/det/DecayPipeEllipticalDeviationYB",this);
   fDecayPipeEllipticalDeviationYB->SetGuidance("dYB = Deviation in the Y-direction. B = R0 + dYB, where 1 = (X/A)^2 + (Y/B)^2.\nPos (Neg) X is Left (Right) direction; +Y is up, +Z points downstream.");
   fDecayPipeEllipticalDeviationYB->SetParameterName("DecayPipeEllipticalDeviationYB",true);
   double value = volP->GetDecayPipeEllipticalDeviationYB();
   fDecayPipeEllipticalDeviationYB->SetDefaultValue (value);
   fDecayPipeEllipticalDeviationYB->SetDefaultUnit ("cm");
   fDecayPipeEllipticalDeviationYB->SetUnitCandidates ("mm cm m");
   fDecayPipeEllipticalDeviationYB->AvailableForStates(G4State_PreInit);
   }
   {
   fDecayPipeEllipseXA  = new G4UIcmdWithADoubleAndUnit("/LBNE/det/DecayPipeEllipseXA",this);
   fDecayPipeEllipseXA->SetGuidance("XA = ellipse X-axis parameter A, where 1 = (X/A)^2 + (Y/B)^2.\nPos (Neg) X is Left (Right) direction; +Y is up, +Z points downstream.");
   fDecayPipeEllipseXA->SetParameterName("DecayPipeEllipseXA",true);
   double value = volP->GetDecayPipeEllipseXA();
   fDecayPipeEllipseXA->SetDefaultValue (value);
   fDecayPipeEllipseXA->SetDefaultUnit ("m");
   fDecayPipeEllipseXA->SetUnitCandidates ("mm cm m");
   fDecayPipeEllipseXA->AvailableForStates(G4State_PreInit);
   }
   {
   fDecayPipeEllipseYB  = new G4UIcmdWithADoubleAndUnit("/LBNE/det/DecayPipeEllipseYB",this);
   fDecayPipeEllipseYB->SetGuidance("YB = ellipse Y-axis parameter B, where 1 = (X/A)^2 + (Y/B)^2.\nPos (Neg) X is Left (Right) direction; +Y is up, +Z points downstream.");
   fDecayPipeEllipseYB->SetParameterName("DecayPipeEllipseYB",true);
   double value = volP->GetDecayPipeEllipseYB();
   fDecayPipeEllipseYB->SetDefaultValue (value);
   fDecayPipeEllipseYB->SetDefaultUnit ("m");
   fDecayPipeEllipseYB->SetUnitCandidates ("mm cm m");
   fDecayPipeEllipseYB->AvailableForStates(G4State_PreInit);
   }
   // Add in segmented decay pipe from here. Someone can come in and turn this into a G4 vector command with a unit if they want -Pierce Weatherly
   {
   fUseSegmentedDecayPipe  = new G4UIcmdWithABool("/LBNE/det/UseSegmentedDecayPipe",this);
   fUseSegmentedDecayPipe->SetGuidance("Use a segmented decay pipe. Currently, only 3 segments are enabled.");
   fUseSegmentedDecayPipe->SetParameterName("UseSegmentedDecayPipe",true);
   fUseSegmentedDecayPipe->SetDefaultValue (false);
   fUseSegmentedDecayPipe->AvailableForStates(G4State_PreInit);
   }
   {
   fOffsetSegmentedDecayPipes  = new G4UIcmdWithABool("/LBNE/det/OffsetSegmentedDecayPipes",this);
   fOffsetSegmentedDecayPipes->SetGuidance("Transverse offset of the individual segments of the  segmented decay pipe. Currently, only 3 segments are enabled. ");
   fOffsetSegmentedDecayPipes->SetParameterName("OffsetSegmentedDecayPipes",true);
   fOffsetSegmentedDecayPipes->SetDefaultValue (false);
   fOffsetSegmentedDecayPipes->AvailableForStates(G4State_PreInit);
   }
   {
   fDecayPipeSegment1_XOffset  = new G4UIcmdWithADoubleAndUnit("/LBNE/det/DecayPipeSegment1_XOffset",this);
   fDecayPipeSegment1_XOffset->SetGuidance("X-axis offset of decay pipe segment 1/3 (upstream piece).");
   fDecayPipeSegment1_XOffset->SetParameterName("DecayPipeSegment1_XOffset",true);
   double value = volP->GetDecayPipeSegment1_XOffset();
   fDecayPipeSegment1_XOffset->SetDefaultValue (value);
   fDecayPipeSegment1_XOffset->SetDefaultUnit ("cm");
   fDecayPipeSegment1_XOffset->SetUnitCandidates ("mm cm m");
   fDecayPipeSegment1_XOffset->AvailableForStates(G4State_PreInit);
   }
   {
   fDecayPipeSegment1_YOffset  = new G4UIcmdWithADoubleAndUnit("/LBNE/det/DecayPipeSegment1_YOffset",this);
   fDecayPipeSegment1_YOffset->SetGuidance("Y-axis offset of decay pipe segment 1/3 (upstream piece).");
   fDecayPipeSegment1_YOffset->SetParameterName("DecayPipeSegment1_YOffset",true);
   double value = volP->GetDecayPipeSegment1_YOffset();
   fDecayPipeSegment1_YOffset->SetDefaultValue (value);
   fDecayPipeSegment1_YOffset->SetDefaultUnit ("cm");
   fDecayPipeSegment1_YOffset->SetUnitCandidates ("mm cm m");
   fDecayPipeSegment1_YOffset->AvailableForStates(G4State_PreInit);
   }
   {
   fDecayPipeSegment2_XOffset  = new G4UIcmdWithADoubleAndUnit("/LBNE/det/DecayPipeSegment2_XOffset",this);
   fDecayPipeSegment2_XOffset->SetGuidance("X-axis offset of decay pipe segment 2/3 (central piece).");
   fDecayPipeSegment2_XOffset->SetParameterName("DecayPipeSegment2_XOffset",true);
   double value = volP->GetDecayPipeSegment2_XOffset();
   fDecayPipeSegment2_XOffset->SetDefaultValue (value);
   fDecayPipeSegment2_XOffset->SetDefaultUnit ("cm");
   fDecayPipeSegment2_XOffset->SetUnitCandidates ("mm cm m");
   fDecayPipeSegment2_XOffset->AvailableForStates(G4State_PreInit);
   }
   {
   fDecayPipeSegment2_YOffset  = new G4UIcmdWithADoubleAndUnit("/LBNE/det/DecayPipeSegment2_YOffset",this);
   fDecayPipeSegment2_YOffset->SetGuidance("Y-axis offset of decay pipe segment 2/3 (central piece).");
   fDecayPipeSegment2_YOffset->SetParameterName("DecayPipeSegment2_YOffset",true);
   double value = volP->GetDecayPipeSegment2_YOffset();
   fDecayPipeSegment2_YOffset->SetDefaultValue (value);
   fDecayPipeSegment2_YOffset->SetDefaultUnit ("cm");
   fDecayPipeSegment2_YOffset->SetUnitCandidates ("mm cm m");
   fDecayPipeSegment2_YOffset->AvailableForStates(G4State_PreInit);
   }
   {
   fDecayPipeSegment3_XOffset  = new G4UIcmdWithADoubleAndUnit("/LBNE/det/DecayPipeSegment3_XOffset",this);
   fDecayPipeSegment3_XOffset->SetGuidance("X-axis offset of decay pipe segment 3/3 (downstream piece).");
   fDecayPipeSegment3_XOffset->SetParameterName("DecayPipeSegment3_XOffset",true);
   double value = volP->GetDecayPipeSegment3_XOffset();
   fDecayPipeSegment3_XOffset->SetDefaultValue (value);
   fDecayPipeSegment3_XOffset->SetDefaultUnit ("cm");
   fDecayPipeSegment3_XOffset->SetUnitCandidates ("mm cm m");
   fDecayPipeSegment3_XOffset->AvailableForStates(G4State_PreInit);
   }
   {
   fDecayPipeSegment3_YOffset  = new G4UIcmdWithADoubleAndUnit("/LBNE/det/DecayPipeSegment3_YOffset",this);
   fDecayPipeSegment3_YOffset->SetGuidance("Y-axis offset of decay pipe segment 3/3 (downstream piece).");
   fDecayPipeSegment3_YOffset->SetParameterName("DecayPipeSegment3_YOffset",true);
   double value = volP->GetDecayPipeSegment3_YOffset();
   fDecayPipeSegment3_YOffset->SetDefaultValue (value);
   fDecayPipeSegment3_YOffset->SetDefaultUnit ("cm");
   fDecayPipeSegment3_YOffset->SetUnitCandidates ("mm cm m");
   fDecayPipeSegment3_YOffset->AvailableForStates(G4State_PreInit);
   }
   // End of elliptical decay pipe cross-sections, segmented decay pipe options 20210720 -Pierce Weatherly
   // Added by Sudeshna Ganguly 07/2021
   {
     fApplyDecayPipeMagneticField = new G4UIcmdWithABool("/LBNE/det/ApplyDecayPipeMagneticField", this);
     fApplyDecayPipeMagneticField->SetGuidance("Apply magnetic field  Bx=0.1, By=-0.3, Bz=-0.07 gauss - on/off");
     fApplyDecayPipeMagneticField->SetParameterName("ApplyDecayPipeMagneticField",true);
     bool value = volP->GetApplyDecayPipeMagneticField(); //defined in LBNEVolumePlacements.hh 
     fApplyDecayPipeMagneticField->SetDefaultValue(value);
     fApplyDecayPipeMagneticField->AvailableForStates(G4State_PreInit);
   }

   {
     fDecayPipeMagneticFieldScale = new G4UIcmdWithADouble("/LBNE/det/DecayPipeMagneticFieldScale", this);
     G4String guidance("A unitless scale parameter to tune up decay pipe magnetic field set by default to 1\n  ");
     fDecayPipeMagneticFieldScale->SetGuidance(guidance);
     fDecayPipeMagneticFieldScale->SetParameterName("DecayPipeMagneticFieldScale",true);
     fDecayPipeMagneticFieldScale->SetDefaultValue(1.0);
     fDecayPipeMagneticFieldScale->AvailableForStates(G4State_PreInit);
   }

   // Tracking Planes
   {
     fUsePreTargetTrackingPlane = new G4UIcmdWithABool("/LBNE/det/UsePreTargetTrackingPlane", this);
     G4String guidance("Create Tracking Plane for PreTarget, i.e. for target backscatter & Be Wires upstream of the target & bafflet (& HornA).\n");
     fUsePreTargetTrackingPlane->SetGuidance(guidance);
     fUsePreTargetTrackingPlane->SetParameterName("UsePreTargetTrackingPlane", true);
     fUsePreTargetTrackingPlane->SetDefaultValue(false);
     fUsePreTargetTrackingPlane->AvailableForStates(G4State_PreInit);
   }
   {
     fIncludeProtonBeamInPreTargetTracking = new G4UIcmdWithABool("/LBNE/det/IncludeProtonBeamInPreTargetTracking", this);
     G4String guidance("Include the incident protons from the beam in the PreTarget Tracking Plane TTree output. By default, it they are not tracked.\n");
     fIncludeProtonBeamInPreTargetTracking->SetGuidance(guidance);
     fIncludeProtonBeamInPreTargetTracking->SetParameterName("IncludeProtonBeamInPreTargetTracking", true);
     fIncludeProtonBeamInPreTargetTracking->SetDefaultValue(false);
     fIncludeProtonBeamInPreTargetTracking->AvailableForStates(G4State_PreInit);
   }
   {
     fDistanceTrkPlanePreTarget = new G4UIcmdWithADoubleAndUnit("/LBNE/det/DistanceTrkPlanePreTarget", this);
     //G4String guidance("A unitless scale parameter to place tracking plane at a certain distance from volume set by default to 2 cm\n  ");
     G4String guidance("Place PreTarget tracking plane for backscattering/BeWires at a specific distance UPstream from horn volume (positive values shift upstream). Set by default to 2 cm\n.");
     fDistanceTrkPlanePreTarget->SetGuidance(guidance);
     fDistanceTrkPlanePreTarget->SetParameterName("DistanceTrkPlanePreTarget",true);
     fDistanceTrkPlanePreTarget->SetDefaultUnit ("cm");
     fDistanceTrkPlanePreTarget->SetUnitCandidates ("cm mm");
     fDistanceTrkPlanePreTarget->SetDefaultValue(0.0);
     fDistanceTrkPlanePreTarget->AvailableForStates(G4State_PreInit);
   }

   {
     fUseHorn1TrackingPlane = new G4UIcmdWithABool("/LBNE/det/UseHorn1TrackingPlane", this);
     G4String guidance("Specify if the tracking plane for Horn 1/A is to be used\n");
     fUseHorn1TrackingPlane->SetGuidance(guidance);
     fUseHorn1TrackingPlane->SetParameterName("UseHorn1TrackingPlane", true);
     fUseHorn1TrackingPlane->SetDefaultValue(false);
     fUseHorn1TrackingPlane->AvailableForStates(G4State_PreInit);
   }
   {
     fDistanceTrkPlane1 = new G4UIcmdWithADoubleAndUnit("/LBNE/det/DistanceTrkPlane1", this);
     //G4String guidance("A unitless scale parameter to place tracking plane at a certain distance from volume set by default to 2 cm\n  ");
     G4String guidance("Place tracking plane 1 for HornA at a certain distance downstream from horn volume. Set by default to 2 cm\n  ");
     fDistanceTrkPlane1->SetGuidance(guidance);
     fDistanceTrkPlane1->SetParameterName("DistanceTrkPlane1",true);
     fDistanceTrkPlane1->SetDefaultUnit ("cm");
     fDistanceTrkPlane1->SetUnitCandidates ("cm mm");
     fDistanceTrkPlane1->SetDefaultValue(2.0);
     fDistanceTrkPlane1->AvailableForStates(G4State_PreInit);
   }

   {
     fUseHorn2TrackingPlane = new G4UIcmdWithABool("/LBNE/det/UseHorn2TrackingPlane", this);
     G4String guidance("Specify if the tracking plane for Horn 2/B is to be used\n");
     fUseHorn2TrackingPlane->SetGuidance(guidance);
     fUseHorn2TrackingPlane->SetParameterName("UseHorn2TrackingPlane", true);
     fUseHorn2TrackingPlane->SetDefaultValue(false);
     fUseHorn2TrackingPlane->AvailableForStates(G4State_PreInit);
   }
   {
     fDistanceTrkPlane2 = new G4UIcmdWithADoubleAndUnit("/LBNE/det/DistanceTrkPlane2", this);
     //G4String guidance("A unitless scale parameter to place tracking plane at a certain distance from volume set by default to 2 cm\n  ");
     G4String guidance("Place tracking plane 2 for HornB at a certain distance downstream from horn volume. Set by default to 2 cm\n  ");
     fDistanceTrkPlane2->SetGuidance(guidance);
     fDistanceTrkPlane2->SetParameterName("DistanceTrkPlane2",true);
     fDistanceTrkPlane2->SetDefaultUnit ("cm");
     fDistanceTrkPlane2->SetUnitCandidates ("cm mm");
     fDistanceTrkPlane2->SetDefaultValue(2.0);
     fDistanceTrkPlane2->AvailableForStates(G4State_PreInit);
   }

   {
     fUseHorn3TrackingPlane = new G4UIcmdWithABool("/LBNE/det/UseHorn3TrackingPlane", this);
     G4String guidance("Specify if the tracking plane for Horn 3/C is to be used\n");
     fUseHorn3TrackingPlane->SetGuidance(guidance);
     fUseHorn3TrackingPlane->SetParameterName("UseHorn3TrackingPlane", true);
     fUseHorn3TrackingPlane->SetDefaultValue(false);
     fUseHorn3TrackingPlane->AvailableForStates(G4State_PreInit);
   }
   {
     fDistanceTrkPlane3 = new G4UIcmdWithADoubleAndUnit("/LBNE/det/DistanceTrkPlane3", this);
     //G4String guidance("A unitless scale parameter to place tracking plane at a certain distance from volume set by default to 2 cm\n  ");
     G4String guidance("Place tracking plane 3 for HornC at a certain distance downstream from horn volume. Set by default to 2 cm\n  ");
     fDistanceTrkPlane3->SetGuidance(guidance);
     fDistanceTrkPlane3->SetParameterName("DistanceTrkPlane3",true);
     fDistanceTrkPlane3->SetDefaultUnit ("cm");
     fDistanceTrkPlane3->SetUnitCandidates ("cm mm");
     fDistanceTrkPlane3->SetDefaultValue(2.0);
     fDistanceTrkPlane3->AvailableForStates(G4State_PreInit);
   }

   {
     fUseDecayPipeTrackingPlane = new G4UIcmdWithABool("/LBNE/det/UseDecayPipeTrackingPlane", this);
     G4String guidance("Specify if the upstream tracking plane for the Decay Pipe is to be used.\n");
     fUseDecayPipeTrackingPlane->SetGuidance(guidance);
     fUseDecayPipeTrackingPlane->SetParameterName("UseDecayPipeTrackingPlane", true);
     fUseDecayPipeTrackingPlane->SetDefaultValue(false);
     fUseDecayPipeTrackingPlane->AvailableForStates(G4State_PreInit);
   }
   {
     fDistanceTrkPlaneDecayPipe = new G4UIcmdWithADoubleAndUnit("/LBNE/det/DistanceTrkPlaneDecayPipe", this);
     //G4String guidance("A unitless scale parameter to place tracking plane at a certain distance from volume set by default to 2 cm\n  ");
     G4String guidance("Place tracking plane DecayPipe for HornC at a certain distance downstream from horn volume. Set by default to 2 cm\n  ");
     fDistanceTrkPlaneDecayPipe->SetGuidance(guidance);
     fDistanceTrkPlaneDecayPipe->SetParameterName("DistanceTrkPlaneDecayPipe",true);
     fDistanceTrkPlaneDecayPipe->SetDefaultUnit ("cm");
     fDistanceTrkPlaneDecayPipe->SetUnitCandidates ("cm mm");
     fDistanceTrkPlaneDecayPipe->SetDefaultValue(0.0);
     fDistanceTrkPlaneDecayPipe->AvailableForStates(G4State_PreInit);
   }

   {
     fUseHaDeSTrackingPlane = new G4UIcmdWithABool("/LBNE/det/UseHaDeSTrackingPlane", this);
     G4String guidance("Specify if the tracking plane for HaDeS Hadron Monitor is to be used\n");
     fUseHaDeSTrackingPlane->SetGuidance(guidance);
     fUseHaDeSTrackingPlane->SetParameterName("UseHaDeSTrackingPlane", true);
     fUseHaDeSTrackingPlane->SetDefaultValue(false);
     fUseHaDeSTrackingPlane->AvailableForStates(G4State_PreInit);
   }

   // Finished additions from Sudeshna Ganguly, -Pierce Weatherly

   fWaterLayerThickInHorn  = new G4UIcmdWithADoubleAndUnit("/LBNE/det/waterThickInHorn",this);
   fWaterLayerThickInHorn->SetGuidance("Water Thicknes on the inner conductor of the horn");
   fWaterLayerThickInHorn->SetParameterName("waterThickInHorn",true);
   fWaterLayerThickInHorn->SetDefaultValue (0.);
   fWaterLayerThickInHorn->SetDefaultUnit ("mm");
   fWaterLayerThickInHorn->SetUnitCandidates ("mm cm m");
   fWaterLayerThickInHorn->AvailableForStates(G4State_PreInit);
   { 
     fHorn1Length  = new G4UIcmdWithADoubleAndUnit("/LBNE/det/Horn1Length",this);
     G4String guidance("Length of Horn1.\n  ");
     guidance += std::string(" The length of the outer conductor, excludes the upstream transition inner/outer, \n");
     guidance += std::string("  and flanges with bolts. If extended by user, it is assumed that conductor are extended.. " ); 
     guidance += std::string("  NUMI Horn1, FNAL Drawing number 8875. 112-ME-363092 " ); 
     guidance += std::string(" Obsolete data card, use /LBNE/det/Horn1LongRescale instead ");
     fHorn1Length->SetGuidance(guidance);
     fHorn1Length->SetParameterName("Horn1Length",true);
     double value = volP->GetHorn1Length(); //  
     
     SetMyUnitsAndConditions(fHorn1Length, value);
   }
   {
     fHorn1InnerCondMat = new G4UIcmdWithAString("/LBNE/det/Horn1InnerConductorMaterial", this);
     G4String guidance("Material for the inner conductor  \n  ");
     guidance += std::string(" Aluminum is the base line and default. This option should only be used \n");
     guidance += std::string(" for studying the relevance of the material budget.  \n  " );
     guidance += std::string(" That is, run with a fictious Horn with air or vacuum as material carrying 200kA   \n  " );      
     fHorn1InnerCondMat->SetGuidance(guidance);
     fHorn1InnerCondMat->SetParameterName("Horn1InnerCondMaterial",true);
     G4String value = volP->GetHorn1InnerConductorMaterial(); //  
     fHorn1InnerCondMat->SetDefaultValue(value);
   }
   {
     fHorn1AllCondMat = new G4UIcmdWithAString("/LBNE/det/Horn1AllConductorMaterial", this);
     G4String guidance("Material for the All conductors in Horn1 (inner and outer)   \n  ");
     guidance += std::string(" Aluminum is the base line and default. This option should only be used \n");
     guidance += std::string(" for studying the relevance of the material budget.  \n  " );
     guidance += std::string(" That is, run with a fictious Horn with air or vacuum as material carrying 200kA   \n  " );      
     fHorn1AllCondMat->SetGuidance(guidance);
     fHorn1AllCondMat->SetParameterName("Horn1AllCondMaterial",true);
     G4String value = volP->GetHorn1AllConductorMaterial(); //  
     fHorn1AllCondMat->SetDefaultValue(value);
   }

   {
     fTargetSLengthGraphite = new G4UIcmdWithADoubleAndUnit("/LBNE/det/GraphiteTargetLength", this);
     G4String guidance("Length of the Graphite Target.\n  ");
     guidance += std::string(" Note: the length of the indiviudal fins are fixed to 2 cm. So, we will re-adjusted  \n");
     guidance += std::string(" abit to get an integer number of fins. For details, see LBNE-Doc-6100  " ); 
     fTargetSLengthGraphite->SetGuidance(guidance);
     fTargetSLengthGraphite->SetParameterName("GraphiteTargetLength",true);
     double value = volP->GetTargetSLengthGraphite(); //  
     SetMyUnitsAndConditions(fTargetSLengthGraphite, value);
   }
   {
     fTargetFinWidth = new G4UIcmdWithADoubleAndUnit("/LBNE/det/GraphiteTargetFinWidth", this);
     G4String guidance("Width of the Graphite Target Fins.\n  ");
     guidance += std::string(" For details, see LBNE-Doc-6100  " ); 
     fTargetFinWidth->SetGuidance(guidance);
     fTargetFinWidth->SetParameterName("GraphiteTargetFinWidth",true);
     double value = volP->GetTargetFinWidth(); //  
     SetMyUnitsAndConditions(fTargetFinWidth, value);
   }
   {
     fTargetNumFinsWithWings = new G4UIcmdWithAnInteger("/LBNF/det/GraphiteTargetNumWings", this);
     G4String guidance("Number of upstream fins with wings.\n  ");
     guidance += std::string(" For details, see talk with Jim H., Alberto M., Nikolai M. etc... " ); 
     fTargetNumFinsWithWings->SetGuidance(guidance);
     fTargetNumFinsWithWings->SetParameterName("GraphiteTargetNumWings",true);
     int value = static_cast<unsigned int>(volP->GetTargetNumFinsWithWings()); //  
     fTargetNumFinsWithWings->SetDefaultValue (value);
     fTargetNumFinsWithWings->AvailableForStates(G4State_PreInit);
   }
   {
     fTargetMaterial = new G4UIcmdWithAString("/LBNE/det/TargetMaterial", this);
     G4String guidance("Material for the target \n  ");
     guidance += std::string(" Note: Only Beryllium, Graphite and Aluminum accepted for now..   \n");
     guidance += std::string(" The physical length of the target is left unchanged upon use of this data card. \n  " );
     guidance += std::string(" Default value: graphite \n  " );      
     fTargetMaterial->SetGuidance(guidance);
     fTargetMaterial->SetParameterName("TargetMaterial",true);
     G4String value = volP->GetTargetMaterialName(); //  
     fTargetMaterial->SetDefaultValue(value);
   }
   
   {
     fPlugMaterial = new G4UIcmdWithAString("/LBNE/det/PlugMaterial", this);
     G4String guidance("Material for the 2n target or plug \n  ");
     guidance += std::string(
     " Note: If not usual materials (Beryllium, graphite.., please check that the material is defined in LBNEDetectorContruction   \n");
     guidance += std::string(" The physical length of the this target is left unchanged upon use of this data card. \n  " );
     guidance += std::string(" Default value: graphite \n  " );      
     fPlugMaterial->SetGuidance(guidance);
     fPlugMaterial->SetParameterName("PlugMaterial",true);
     G4String value = volP->GetPlugMaterial(); //  
     fPlugMaterial->SetDefaultValue(value);
   }
   {
     fTargetDensity = new G4UIcmdWithADoubleAndUnit("/LBNE/det/TargetDensity", this);
     G4String guidance("Density of the target. Only relevant for the graphite target. \n  ");
     fTargetDensity->SetGuidance(guidance);
     fTargetDensity->SetParameterName("TargetDensity",true);
     double value = volP->GetTargetDensity(); //  
     fTargetDensity->SetDefaultValue (value);
     fTargetDensity->SetDefaultUnit ("g/cm3");
     fTargetDensity->SetUnitCandidates ("g/cm3");
     fTargetDensity->AvailableForStates(G4State_PreInit);
   }
   {
     fTargetLengthIntoHorn = new G4UIcmdWithADoubleAndUnit("/LBNE/det/TargetLengthIntoHorn", this);
     G4String guidance("Length of the Graphite Target into the horn.\n  ");
     guidance += std::string(" More specifically, the length of graphite from MCZERO to the dowstream tip of graphite. \n");
     guidance += std::string(" FNAL Drawing number 8875. 112-ME-363092  " ); 
     guidance += std::string(" !!! Judged too confusing, discontinued command !!!!  " ); 
     fTargetLengthIntoHorn->SetGuidance(guidance);
     fTargetLengthIntoHorn->SetParameterName("TargetLengthIntoHorn",true);
     double value = volP->GetTargetLengthIntoHorn(); //  
     SetMyUnitsAndConditions(fTargetLengthIntoHorn, value);
   }
   {
     fTargetLengthOutsideHorn = new G4UIcmdWithADoubleAndUnit("/LBNE/det/TargetLengthOutsideHorn", this);
     G4String guidance("Length of the Graphite Target outside the horn.\n  ");
     guidance += std::string(" More specifically, the length of graphite from the most upstream point on \n ");
     guidance += std::string(" the 1rst vertical fin  to MCZERO. \n");
     guidance += std::string(" FNAL Drawing number 8875. 112-ME-363092  " ); 
     fTargetLengthOutsideHorn->SetGuidance(guidance);
     fTargetLengthOutsideHorn->SetParameterName("TargetLengthOutsideHorn",true);
     double value = volP->GetTargetLengthIntoHorn(); //  
     double valueL = volP->GetTargetSLengthGraphite(); //  
     SetMyUnitsAndConditions(fTargetLengthOutsideHorn, valueL - value);
   }
   {
     fSimpleTargetRadius = new G4UIcmdWithADoubleAndUnit("/LBNE/det/SimpleTargetRadius", this);
     G4String guidance("Radius of the simple target.\n  ");
     guidance += std::string(" Should the option UseSimpleCylindicalTarget be selected,  \n ");
     guidance += std::string(" this command sets the radius of the target. \n");
     guidance += std::string(" No FNAL Drawing number referenced  " ); 
     fSimpleTargetRadius->SetGuidance(guidance);
     fSimpleTargetRadius->SetParameterName("SimpleTargetRadius",true);
     double value = volP->GetSimpleTargetRadius(); //  
     SetMyUnitsAndConditions(fSimpleTargetRadius, value);
   }
   {
     fSimpleTargetLength = new G4UIcmdWithADoubleAndUnit("/LBNE/det/SimpleTargetLength", this);
     G4String guidance("Length of the simple target.\n  ");
     guidance += std::string(" Should the option UseSimpleCylindicalTarget (or UseSimpleBoxTarget  be selected,  \n ");
     guidance += std::string(" this command sets the length of the target. \n");
     guidance += std::string(" No FNAL Drawing number referenced  " ); 
     fSimpleTargetLength->SetGuidance(guidance);
     fSimpleTargetLength->SetParameterName("SimpleTargetLength",true);
     double value = volP->GetSimpleTargetLength(); //  
     SetMyUnitsAndConditions(fSimpleTargetLength, value);
   }
// August 2014, Quynh added new cards for multi sphere:
   {
     fMultiSphereTargetRadius = new G4UIcmdWithADoubleAndUnit("/LBNE/det/MultiSphereTargetRadius", this);
     G4String guidance("Radius of the multi sphere target.\n  ");
     guidance += std::string(" Should the option MultiSphereTargetRadius be selected,  \n ");
     guidance += std::string(" this command sets the radius of the target. \n");
     guidance += std::string(" No FNAL Drawing number referenced  " ); 
     fMultiSphereTargetRadius->SetGuidance(guidance);
     fMultiSphereTargetRadius->SetParameterName("MultiSphereTargetRadius",true);
     double value = volP->GetMultiSphereTargetRadius(); //  
     SetMyUnitsAndConditions(fMultiSphereTargetRadius, value);
   }
  { 
     fUseMultiSphereTarget = new G4UIcmdWithABool("/LBNE/det/UseMultiSphereTarget", this);
     G4String guidance("If true, the NUMI-style target is replaced by a simple spherical.  \n  ");
     guidance += std::string(" See MultiSphereTargetLength(Height) for setting it's dimensions,  \n ");
     fUseMultiSphereTarget->SetGuidance(guidance);
     fUseMultiSphereTarget->SetParameterName("UseMultiSphereTarget",true);
     bool value = volP->GetUseMultiSphereTarget(); //defined in LBNEVolumePlacements.hh     
     fUseMultiSphereTarget->SetDefaultValue(value);
   }
   {
     fSimpleTargetHeight = new G4UIcmdWithADoubleAndUnit("/LBNE/det/SimpleTargetHeight", this);
     G4String guidance("Height of the simple box-like target.\n  ");
     guidance += std::string(" Should the option UseSimpleBoxTarget be selected,  \n ");
     guidance += std::string(" this command sets the height of the target. \n");
     guidance += std::string(" No FNAL Drawing number referenced  " ); 
     fSimpleTargetHeight->SetGuidance(guidance);
     fSimpleTargetHeight->SetParameterName("SimpleTargetHeight",true);
     double value = volP->GetSimpleTargetHeight(); //  
     SetMyUnitsAndConditions(fSimpleTargetHeight, value);
   }
   {
     fSimpleTargetWidth = new G4UIcmdWithADoubleAndUnit("/LBNE/det/SimpleTargetWidth", this);
     G4String guidance("Width of the simple box-like target.\n  ");
     guidance += std::string(" Should the option UseSimpleBoxTarget be selected,  \n ");
     guidance += std::string(" this command sets the height of the target. \n");
     guidance += std::string(" No FNAL Drawing number referenced  " ); 
     fSimpleTargetWidth->SetGuidance(guidance);
     fSimpleTargetWidth->SetParameterName("SimpleTargetWidth",true);
     double value = volP->GetSimpleTargetWidth(); //  
     SetMyUnitsAndConditions(fSimpleTargetWidth, value);
   }
    { 
     fUseSimpleTargetBox = new G4UIcmdWithABool("/LBNE/det/UseSimpleBoxTarget", this);
     G4String guidance("If true, the NUMI-style target is replaced by a simple box.  \n  ");
     guidance += std::string(" See SimpleTargetLengthWidth (Height) for setting it's dimensions,  \n ");
     fUseSimpleTargetBox->SetGuidance(guidance);
     fUseSimpleTargetBox->SetParameterName("UseSimpleBoxTarget",true);
     bool value = volP->GetUseSimpleTargetBox(); //  
     fUseSimpleTargetBox->SetDefaultValue(value);
   }
    { 
     fRemoveTargetAlltogether = new G4UIcmdWithABool("/LBNE/det/RemoveTarget", this);
     G4String guidance("If true, the NUMI-style target is simply gone.  \n  ");
     guidance += std::string(" You got 3 pulses of beam to do your experiment, \n");
     guidance += std::string(" after which you'll have to rebuild the Hadron dump.  \n ");
     fRemoveTargetAlltogether->SetGuidance(guidance);
     fRemoveTargetAlltogether->SetParameterName("RemoveTarget",true);
     fRemoveTargetAlltogether->SetDefaultValue(false);
   }
    { 
     fConstructPlug = new G4UIcmdWithABool("/LBNE/det/ConstructPlug", this);
     G4String guidance("If true, a plug (or second target) will be placed either in horn 1, or in horn2, (Optimized design) ");
     fConstructPlug->SetGuidance(guidance);
     fConstructPlug->SetParameterName("ConstructPlug",true);
     bool value = volP->GetConstructPlug(); //  
     fConstructPlug->SetDefaultValue(value);
   }
    { 
     fConstructPlugInHorn1 = new G4UIcmdWithABool("/LBNE/det/ConstructPlugInHorn1", this);
     G4String guidance("If true, a graphite plug will be placed in the beamline downstream of the neck of Horn1, in Horn1.");
     fConstructPlugInHorn1->SetGuidance(guidance);
     fConstructPlugInHorn1->SetParameterName("ConstructPlugInHorn1",true);
     bool value = volP->GetConstructPlugInHorn1(); //  
     fConstructPlugInHorn1->SetDefaultValue(value);
   }
   {
     fPlugLength = new G4UIcmdWithADoubleAndUnit("/LBNE/det/PlugLength", this);

     G4String guidance("Length of the beam plug.\n  ");
     guidance += std::string(" Should the option ConstructPlug be selected,  \n ");
     fPlugLength->SetGuidance(guidance);
     fPlugLength->SetParameterName("PlugLength",true);
     double value = volP->GetPlugLength(); //  
     SetMyUnitsAndConditions(fPlugLength, value);
   fPlugLength->SetDefaultUnit ("cm");
   fPlugLength->SetUnitCandidates ("cm m");
   fPlugLength->AvailableForStates(G4State_PreInit);
   }
   {
     fPlugOuterRadius = new G4UIcmdWithADoubleAndUnit("/LBNE/det/PlugOuterRadius", this);
     G4String guidance("Outer radius of the beam plug.\n  ");
     guidance += std::string(" Should the option ConstructPlug be selected,  \n");
     guidance += std::string(" this command sets the outer radius of the plug.\n");
     guidance += std::string(" It needs to be smaller than the hole in horn2, or Horn1 ");
     fPlugOuterRadius->SetGuidance(guidance);
     fPlugOuterRadius->SetParameterName("PlugOuterRadius",true);
     double value = volP->GetPlugOuterRadius(); //  
     SetMyUnitsAndConditions(fPlugOuterRadius, value);
   fPlugOuterRadius->SetDefaultUnit ("cm");
   fPlugOuterRadius->SetUnitCandidates ("cm m");
   fPlugOuterRadius->AvailableForStates(G4State_PreInit);
   }
   {
     fPlugInnerRadius = new G4UIcmdWithADoubleAndUnit("/LBNE/det/PlugInnerRadius", this);
     G4String guidance("Inner radius of the beam plug.\n  ");
     guidance += std::string(" Should the option ConstructPlug be selected,  \n");
     guidance += std::string(" this command sets the inner radius of the plug. \n");
     guidance += std::string(" In general a solid plus should have this set to zero, the default  " ); 
     fPlugInnerRadius->SetGuidance(guidance);
     fPlugInnerRadius->SetParameterName("PlugInnerRadius",true);
     double value = volP->GetPlugInnerRadius(); //  
     SetMyUnitsAndConditions(fPlugInnerRadius, value);
   fPlugInnerRadius->SetDefaultUnit ("cm");
   fPlugInnerRadius->SetUnitCandidates ("cm m");
   fPlugInnerRadius->AvailableForStates(G4State_PreInit);
   }
   {
     fPlugZPosition = new G4UIcmdWithADoubleAndUnit("/LBNE/det/PlugZPosition", this);
     G4String guidance("The Z position of the beam plug.\n  ");
     guidance += std::string(" Should the option ConstructPlug be selected,  \n");
     guidance += std::string(" this is the shift upstream relative to the downstream end of horn2, or Horn1 if In Horn1 \n");
     fPlugZPosition->SetGuidance(guidance);
     fPlugZPosition->SetParameterName("PlugZPosition",true);
     double value = volP->GetPlugZPosition(); //  
     SetMyUnitsAndConditions(fPlugZPosition, value);
   fPlugZPosition->SetDefaultUnit ("cm");
   fPlugZPosition->SetUnitCandidates ("cm m");
   fPlugZPosition->AvailableForStates(G4State_PreInit);
   }

    { 
     fUseSimpleTargetCylinder = new G4UIcmdWithABool("/LBNE/det/UseSimpleCylindricalTarget", this);
     G4String guidance("If true, the NUMI-style target is replaced by a simple cylinder.  \n  ");
     guidance += std::string(" See SimpleTargetLengthWidth (Height) for setting it's dimensions,  \n ");
     fUseSimpleTargetCylinder->SetGuidance(guidance);
     fUseSimpleTargetCylinder->SetParameterName("UseSimpleCylindricalTarget",true);
     bool value = volP->GetUseSimpleTargetBox(); //  
     fUseSimpleTargetCylinder->SetDefaultValue(value);
   }
   
    {
     fTargetBerylCapThickness = new G4UIcmdWithADoubleAndUnit("/LBNE/det/TargetBerylliumCapThickness", this);
     G4String guidance("Thickness of the Beryllium cap, downstream end of the target Helium containment vessel .\n  ");
     guidance += std::string(" Use to study the relevance of adding/removing material in the target \n");
     fTargetBerylCapThickness->SetGuidance(guidance);
     fTargetBerylCapThickness->SetParameterName("TargetBerylliumCapThickness",true);
     double value = volP->GetTargetBerylDownstrWindowThick(); //  
     SetMyUnitsAndConditions(fTargetBerylCapThickness, value);
   }
  
   
    {
     fHorn1RadialRescale = new G4UIcmdWithADouble("/LBNE/det/Horn1RadialRescale", this);
     G4String guidance("A ratio between the actual radii for this run over the nominal values for Horn1 \n  ");
     guidance += std::string(" More specifically, all (excluding target elements in Horn1) will be rescale by  \n");
     guidance += std::string(" that factor. Suggested value for modification: no more than 105 for a start!..   \n");
     guidance += std::string(" FNAL Drawing number 8875. 112-ME-363096, 363097,... " ); 
     fHorn1RadialRescale->SetGuidance(guidance);
     fHorn1RadialRescale->SetParameterName("Horn1RadialRescale",true);
     fHorn1RadialRescale->SetDefaultValue(1.0);
    }
    { 
     fHorn1LongRescale = new G4UIcmdWithADouble("/LBNE/det/Horn1LongRescale", this);
     G4String guidance("A ratio between the actual lengths for this run over the nominal values for Horn1 \n  ");
     guidance += std::string(" FNAL Drawing number 8875. 112-ME-363096, 363097,...   " ); 
     guidance += std::string(" More specifically, all (excluding target elements in Horn1) will be rescale by  \n");
     guidance += std::string(" that factor. Suggested value for modification: no more than a few % change for start!..   \n");
     fHorn1LongRescale->SetGuidance(guidance);
     fHorn1LongRescale->SetParameterName("Horn1LongRescale",true);
     fHorn1LongRescale->SetDefaultValue(1.0);
   }
    { 
     fHorn1RadialSafetyMargin = new G4UIcmdWithADoubleAndUnit("/LBNE/det/TargetAndHorn1RadialSafety", this);
     G4String guidance(" A back door command to re-adjust the tolerance on the minimum distance  \n  ");
     guidance += std::string(" between the tip of the Target Helium tube and the Horn 1 inner conductor.   " ); 
     guidance += std::string(" To be used exclusively for target misalignment studies.   \n");
     fHorn1RadialSafetyMargin->SetGuidance(guidance);
     fHorn1RadialSafetyMargin->SetParameterName("TargetAndHorn1RadialSafety",true);
     const double valDef = volP->GetHorn1RadialSafetyMargin();
     SetMyUnitsAndConditions(fHorn1RadialSafetyMargin, valDef);
   }
    { 
     fHorn1RadiusBigEnough = new G4UIcmdWithABool("/LBNE/det/TargetAndHorn1RadiusBigEnough", this);
     G4String guidance(" A back door command to re-adjust the inner conductor radius   \n  ");
     guidance += std::string(" uspstream of the neck such that the 1 m. long target can be completly inserted .   " ); 
     guidance += std::string(" in Horn1, to maximize the neutrino flux.  \n");
     guidance += std::string(" The neck is left unchanged, so there is abrupt and unphysical change of ");
     guidance += std::string(" of the radius entering the neck.  ");
     fHorn1RadiusBigEnough->SetGuidance(guidance);
     fHorn1RadiusBigEnough->SetParameterName("TargetAndHorn1RadiusBigEnough",true);
     const bool valDef = volP->IsHorn1RadiusBigEnough();
     fHorn1RadiusBigEnough->SetDefaultValue(valDef);
    }
    {
     fHorn1StartRVertIOC = new G4UIcmdWithADoubleAndUnit("/LBNE/det/Horn1StartRVertIOC", this);
     G4String guidance("Radius of the tangent point for the inner/outer conductor of Horn1");
     fHorn1StartRVertIOC->SetGuidance(guidance);
     fHorn1StartRVertIOC->SetParameterName("Horn1StartRVertIOC", true);
     double value = volP->GetHorn1StartRVertIOC();
     SetMyUnitsAndConditions(fHorn1StartRVertIOC, value);
    }
    {
     fHorn1ICdz = new G4UIcmdWithADoubleAndUnit("/LBNE/det/Horn1ICdz", this);
     G4String guidance("z value of start of Horn1 inner cylindrical section");
     fHorn1ICdz->SetGuidance(guidance);
     fHorn1ICdz->SetParameterName("Horn1ICdz", true);
     double value = volP->GetHorn1ICdz();
     SetMyUnitsAndConditions(fHorn1ICdz, value);
    }
    {
     fHorn1UseUpCone = new G4UIcmdWithABool("/LBNE/det/Horn1UseUpCone", this);
     G4String guidance("Specify if the upstream endcap of Horn 1 is to be a cone");
     fHorn1UseUpCone->SetGuidance(guidance);
     fHorn1UseUpCone->SetParameterName("Horn1UseUpCone", true);
     const bool value = volP->GetHorn1UseUpCone();
     fHorn1UseUpCone->SetDefaultValue(value);
    }
    {
     fHorn2RadialRescale = new G4UIcmdWithADouble("/LBNE/det/Horn2RadialRescale", this);
     G4String guidance("A ratio between the actual radii for this run over the nominal values for Horn2 \n  ");
     guidance += std::string(" More specifically, all (excluding target elements in Horn2) will be rescale by  \n");
     guidance += std::string(" that factor. Suggested value for modification: no more than 105 for a start!..   \n");
     guidance += std::string(" FNAL Drawing number 8875.112 MD-363383 " ); 
     fHorn2RadialRescale->SetGuidance(guidance);
     fHorn2RadialRescale->SetParameterName("Horn2RadialRescale",true);
     fHorn2RadialRescale->SetDefaultValue(1.0);
    }
    {
     fHorn2RadialRescaleCst = new G4UIcmdWithADoubleAndUnit("/LBNE/det/Horn2RadialRescaleCst", this);
     G4String guidance("The new radial coordinates will now be = radialRescale*r_old + RadialRescaleCst \n  ");
     guidance += std::string(" More specifically, all (excluding target elements in Horn2) will be rescale by  \n");
     guidance += std::string(" that linear function.   \n");
     guidance += std::string(" Note: For this parameter to be effective, you must invoke Horn2RadialRescale   \n");
     guidance += std::string(" FNAL Drawing number 8875.112 MD-363383 " ); 
     fHorn2RadialRescaleCst->SetGuidance(guidance);
     fHorn2RadialRescaleCst->SetParameterName("Horn2RadialRescaleCst",true);
     fHorn2RadialRescaleCst->SetDefaultUnit ("mm");
     fHorn2RadialRescaleCst->SetUnitCandidates ("cm mm m");
     fHorn2RadialRescaleCst->SetDefaultValue(0.0); // Identity relation, by default. 
    }
    { 
     fHorn2LongRescale = new G4UIcmdWithADouble("/LBNE/det/Horn2LongRescale", this);
     G4String guidance("A ratio between the actual lengths for this run over the nominal values for Horn2 \n  ");
     guidance += std::string(" More specifically, all (excluding target elements in Horn2) will be rescale by  \n");
     guidance += std::string(" that factor. Suggested value for modification: no more than 105 for a start!..   \n");
     guidance += std::string(" FNAL Drawing number 8875.112 MD-363383 " ); 
     fHorn2LongRescale->SetGuidance(guidance);
     fHorn2LongRescale->SetParameterName("Horn2LongRescale",true);
     fHorn2LongRescale->SetDefaultValue(1.0);
   }
    { 
     fHorn2LongPosition = new G4UIcmdWithADoubleAndUnit("/LBNE/det/Horn2LongPosition", this);
     G4String guidance("The Z position of Horn2 with respect to the entrance of Horn1 (a.k.a MCZero) \n  ");
     fHorn2LongPosition->SetGuidance(guidance);
     fHorn2LongPosition->SetParameterName("Horn2LongPosition",true);
     double value = volP->GetHorn2LongPosition(); //  
     
     SetMyUnitsAndConditions(fHorn2LongPosition, value);
   }
   {
     fHorn2InnerCondMat = new G4UIcmdWithAString("/LBNE/det/Horn2InnerConductorMaterial", this);
     G4String guidance("Material for the inner conductor  \n  ");
     guidance += std::string(" Aluminum is the base line and default. This option should only be used \n");
     guidance += std::string(" for studying the relevance of the material budget.  \n  " );
     guidance += std::string(" That is, run with a fictious Horn with air or vacuum as material carrying 200kA   \n  " );      
     fHorn2InnerCondMat->SetGuidance(guidance);
     fHorn2InnerCondMat->SetParameterName("Horn2InnerCondMaterial",true);
     G4String value = volP->GetHorn2InnerConductorMaterial(); //  
     fHorn2InnerCondMat->SetDefaultValue(value);
   }
    {
     fHorn2AllCondMat = new G4UIcmdWithAString("/LBNE/det/Horn2AllConductorMaterial", this);
     G4String guidance("Material for all conductors, inner, outer, I/O transition, etc..   \n  ");
     guidance += std::string(" Aluminum is the base line and default. This option should only be used \n");
     guidance += std::string(" for studying the relevance of the material budget.  \n  " );
     guidance += std::string(" That is, run with a fictious Horn with air or vacuum as material carrying 200kA   \n  " );      
     fHorn2AllCondMat->SetGuidance(guidance);
     fHorn2AllCondMat->SetParameterName("Horn2AllCondMaterial",true);
     G4String value = volP->GetHorn2AllConductorMaterial(); //  
     fHorn2AllCondMat->SetDefaultValue(value);
   }
    {
     fHorn3InnerCondMat = new G4UIcmdWithAString("/LBNE/det/Horn3InnerConductorMaterial", this);
     G4String guidance("Material for the inner conductor  \n  ");
     guidance += std::string(" Aluminum is the base line and default. This option should only be used \n");
     guidance += std::string(" for studying the relevance of the material budget.  \n  " );
     guidance += std::string(" That is, run with a fictious Horn with air or vacuum as material carrying 200kA   \n  " );      
     fHorn3InnerCondMat->SetGuidance(guidance);
     fHorn3InnerCondMat->SetParameterName("Horn3InnerCondMaterial",true);
     G4String value = volP->GetHorn2InnerConductorMaterial(); //  
     fHorn3InnerCondMat->SetDefaultValue(value);
   }
    {
     fHorn3AllCondMat = new G4UIcmdWithAString("/LBNE/det/Horn3AllConductorMaterial", this);
     G4String guidance("Material for all conductors, inner, outer, I/O transition, etc..   \n  ");
     guidance += std::string(" Aluminum is the base line and default. This option should only be used \n");
     guidance += std::string(" for studying the relevance of the material budget.  \n  " );
     guidance += std::string(" That is, run with a fictious Horn with air or vacuum as material carrying 200kA   \n  " );      
     fHorn3AllCondMat->SetGuidance(guidance);
     fHorn3AllCondMat->SetParameterName("Horn3AllCondMaterial",true);
     G4String value = volP->GetHorn3AllConductorMaterial(); //  
     fHorn3AllCondMat->SetDefaultValue(value);
   }

    { 
     fUseMarsTargetHorns = new G4UIcmdWithABool("/LBNE/det/UseMarsTargetHorns", this);
     G4String guidance("If true (default is false) use GDML geometry exported from MARS rather than standard G4LBNE target/horns  \n  ");
     fUseMarsTargetHorns->SetGuidance(guidance);
     fUseMarsTargetHorns->SetParameterName("UseMarsTargetHorns",true);
     bool value = volP->GetUseMarsTargetHorns(); //  
     fUseMarsTargetHorns->SetDefaultValue(value);
   }

   {     
     fMarsTargetHornsGDMLFilename = new G4UIcmdWithAString("/LBNE/det/GDMLMarsTargetHornsFilename", this);
     G4String guidance("File name generated by MARS/ROOT describing the target/horns. \n  ");
     guidance += std::string(" Path name can be relative, if the executable runs from the correct directory  \n");
     guidance += std::string(" Typically .../g4lbne \n  " );
     guidance += std::string(" Or, absolute i.e, /scratch/.../g4blne/gdml/lbne_absorber_112912.gdml \n  " );      
     guidance += std::string(" The translation of an (eventual) Unix environment variable is currently not implemented \n  " );      
     fMarsTargetHornsGDMLFilename->SetGuidance(guidance);
     fMarsTargetHornsGDMLFilename->SetParameterName("GDMLMarsTargetHornsFilename",true);
     G4String value = volP->GetMarsTargetHornsGDMLFilename(); //  
     fMarsTargetHornsGDMLFilename->SetDefaultValue(value);
   }  

   {
     fAbsorberGDMLFilename = new G4UIcmdWithAString("/LBNE/det/GDMLAbsorberFilename", this);
     G4String guidance("File name generated by MARS/ROOT describing the Hadron absorber at the end of the beam line. \n  ");
     guidance += std::string(" Path name can be relative, if the executable runs from the correct directory  \n");
     guidance += std::string(" Typically .../g4lbne \n  " );
     guidance += std::string(" Or, absolute i.e, /scratch/.../g4blne/gdml/lbne_absorber_112912.gdml \n  " );      
     guidance += std::string(" The translation of an (eventual) Unix environment variable is currently not implement \n  " );      
     fAbsorberGDMLFilename->SetGuidance(guidance);
     fAbsorberGDMLFilename->SetParameterName("GDMLAbsorberFilename",true);
     G4String value = volP->GetAbsorberGDMLFilename(); //  
     fAbsorberGDMLFilename->SetDefaultValue(value);
   }  
    { 
     fInstallShield = new G4UIcmdWithABool("/LBNE/det/InstallShield", this);
     G4String guidance("If true (default) install beamline rotated rectangular chunck of steel surrounding the horns \n  ");
     fInstallShield->SetGuidance(guidance);
     fInstallShield->SetParameterName("InstallShieldAroundHorns",true);
     bool value = volP->GetDoInstallShield(); //  
     fInstallShield->SetDefaultValue(value);
   }
    { 
     fLengthOfRockDownstr = new G4UIcmdWithADoubleAndUnit("/LBNE/det/LengthOfRockDownstr", this);
     G4String guidance(" The length of rock  downstream of the muon alcove. \n  ");
     fLengthOfRockDownstr->SetGuidance(guidance);
     fLengthOfRockDownstr->SetParameterName("LengthOfRockDownstr",true);
     const double valDef = volP->GetLengthOfRockDownstreamAlcove();
     SetMyUnitsAndConditions(fLengthOfRockDownstr, valDef);
   }
   //
   // 1.2 MW option We keep the above data card as define above, but will have a "modal" flag when we work with the 1.2 MW option. 
   //
   { 
     fUse1p2MW = new G4UIcmdWithABool("/LBNE/det/Use1p2MW", this);
     G4String guidance("If true, the NUMI-style target will be adapted for 1.2 MW operation, prelimnary design.   \n  ");
     guidance += std::string(" See DocDB note 8639-v1 by J. Hylen  \n ");
     fUse1p2MW->SetGuidance(guidance);
     fUse1p2MW->SetParameterName("Use1p2MW",true);
     bool value = volP->GetUse1p2MW(); //  
     fUse1p2MW->SetDefaultValue(value);
   }
   { 
     fUse1p2MWSmallTgt = new G4UIcmdWithABool("/LBNE/det/Use1p2MWSmallTgt", this);
     G4String guidance("If true, the NUMI-style target will be adapted for 1.2 MW operation, prelimnary design.   \n  ");
     guidance += std::string("   \n ");
     fUse1p2MWSmallTgt->SetGuidance(guidance);
     fUse1p2MWSmallTgt->SetParameterName("Use1p2MWSmallTgT",true);
     fUse1p2MWSmallTgt->SetDefaultValue(false);
   }
   
   { 
     fUseRALTGTv1 = new G4UIcmdWithABool("/LBNE/det/UseRALTGTv1", this);
     G4String guidance("If true, the Rutherford accelerator lab target will be adapted for 1.2 MW operation, preliminary design.   \n  ");
     guidance += std::string("   \n ");
     fUseRALTGTv1->SetGuidance(guidance);
     fUseRALTGTv1->SetParameterName("UseRALTGTv1",true);
     fUseRALTGTv1->SetDefaultValue(false);
   }

   { 
     fDoubleRALTgt = new G4UIcmdWithABool("/LBNE/det/DoubleRALTgt", this);
     G4String guidance("If true, the Rutherford accelerator lab double target will be adapted for 1.2 MW operation, preliminary design.   \n  ");
     guidance += std::string("   \n ");
     fDoubleRALTgt->SetGuidance(guidance);
     fDoubleRALTgt->SetParameterName("DoubleRALTgt",true);
     fDoubleRALTgt->SetDefaultValue(false);
   }
   
   { 
     fUseCantileverTarget = new G4UIcmdWithABool("/LBNE/det/UseCantileverTarget", this);
     G4String guidance("Use the RAL cantilever target with upstream conic support, He cooling & bafflet\n  ");
     guidance += std::string("   \n ");
     fUseCantileverTarget->SetGuidance(guidance);
     fUseCantileverTarget->SetParameterName("UseCantileverTarget", true);
     fUseCantileverTarget->SetDefaultValue(true);
   }

   {
       fUseCantileverFins = new G4UIcmdWithABool("/LBNE/det/UseCantileverFins", this);
       G4String guidance("Use longitudinal fins to support the RAL target flow divider to the outer container\n");
       fUseCantileverFins->SetGuidance(guidance);
       fUseCantileverFins->SetParameterName("UseCantileverFins", true);
       fUseCantileverFins->SetDefaultValue(false);
   }

   {
       fNumCantileverFins = new G4UIcmdWithAnInteger("/LBNE/det/NumCantileverFins", this);
       G4String guidance("Specify up to 3 longitudinal fins to support the RAL target flow divider to the outer container\n");
       fNumCantileverFins->SetGuidance(guidance);
       fNumCantileverFins->SetParameterName("NumCantileverFins", true);
       fNumCantileverFins->SetDefaultValue(3);
   }

   {
       fCantileverFinHoleFrac = new G4UIcmdWithADouble("/LBNE/det/CantileverFinHoleFrac", this);
       G4String guidance("Fractional amount of material to remove from the center of each cantilever support fin\n");
       fCantileverFinHoleFrac->SetGuidance(guidance);
       fCantileverFinHoleFrac->SetParameterName("CantileverFinHoleFrac", true);
       fCantileverFinHoleFrac->SetDefaultValue(0.0);
   }

   {
       fTargetContainerUSThick = new G4UIcmdWithADouble("/LBNE/det/TargetContainerUSThick", this);
       G4String guidance("Upstream thickness of the cantilevered target container (mm)\n");
       fTargetContainerUSThick->SetGuidance(guidance);
       fTargetContainerUSThick->SetParameterName("TargetContainerUSThick", true);
       fTargetContainerUSThick->SetDefaultValue(3.0*CLHEP::mm);
   }

   {
       fTargetContainerMidThick = new G4UIcmdWithADouble("/LBNE/det/TargetContainerMidThick", this);
       G4String guidance("Middle thickness of the cantilevered target container (mm)\n");
       fTargetContainerMidThick->SetGuidance(guidance);
       fTargetContainerMidThick->SetParameterName("TargetContainerMidThick", true);
       fTargetContainerMidThick->SetDefaultValue(1.0*CLHEP::mm);
   }

   {
       fTargetContainerDSThick = new G4UIcmdWithADouble("/LBNE/det/TargetContainerDSThick", this);
       G4String guidance("Downstream thickness of the cantilevered target container (mm)\n");
       fTargetContainerDSThick->SetGuidance(guidance);
       fTargetContainerDSThick->SetParameterName("TargetContainerDSThick", true);
       fTargetContainerDSThick->SetDefaultValue(1.0*CLHEP::mm);
   }

   {
       fTargetLengthGap = new G4UIcmdWithADouble("/LBNE/det/TargetLengthGap", this);
       G4String guidance("dz gap between each graphite core section of the cantilever target (mm)\n");
       fTargetLengthGap->SetGuidance(guidance);
       fTargetLengthGap->SetParameterName("TargetLengthGap", true);
       fTargetLengthGap->SetDefaultValue(1.0*CLHEP::mm);
   }

   { 
     fUseRoundedTargetFins = new G4UIcmdWithABool("/LBNE/det/UseRoundedTargetFins", this);
     G4String guidance("If true, the vertical fins will rounded. Only implemented for 1.2 MW option. Default is true.    \n  ");
     guidance += std::string(" See IHEP target documentation, serial number 3, received on March 26 from J. Hylen  \n ");
     fUseRoundedTargetFins->SetGuidance(guidance);
     fUseRoundedTargetFins->SetParameterName("UseRoundedTargetFins",true);
     bool value = volP->GetUseRoundedTargetFins(); //  
     fUseRoundedTargetFins->SetDefaultValue(value);
   }
   //
   // September 2014: adding the arbitrary shaped Horn1 (G4Polycone type )
   //
   {
     fUseHorn1Polycone = new G4UIcmdWithABool("/LBNE/det/UseHorn1Polycone", this);
     G4String guidance("If true, Horn1 Inner conductor is a simple Polycone. See documentation on the g4lbne wiki for usage.    \n  ");
     fUseHorn1Polycone->SetGuidance(guidance);
     fUseHorn1Polycone->SetParameterName("UseHorn1Polycone",true);
     bool value = volP->GetUseHorn1Polycone(); // 
     fUseHorn1Polycone->SetDefaultValue(value);
   }
   {
     fUseHorn1PolyNumInnerPts = new G4UIcmdWithAnInteger("/LBNE/det/NumInnerPtsHorn1Polycone", this);
     G4String guidance("Number of inner points defining the Inner conductor. See documentation on the g4lbne wiki for usage.    \n  ");
     fUseHorn1PolyNumInnerPts->SetGuidance(guidance);
     fUseHorn1PolyNumInnerPts->SetParameterName("NumInnerPtsHorn1Polycone",true);
     fUseHorn1PolyNumInnerPts->SetDefaultValue(10);
   }
   {
     const size_t numCmdsHorn1PolyPts = 20;
     fHorn1PolyListRinThickZVects.resize(numCmdsHorn1PolyPts);
     G4String guidance("Inner Conductor pts, rInner, thicknes,, Zlocation See documentation on the g4lbne wiki for usage.      \n  ");
     for (size_t k=0; k !=numCmdsHorn1PolyPts; k++) {
       std::ostringstream tmpStrStr; 
       tmpStrStr << "/LBNE/det/Horn1PolyPt" << k << "RinThickZ";
       G4String tmpStr(tmpStrStr.str());
       fHorn1PolyListRinThickZVects[k] = new G4UIcmdWith3VectorAndUnit(tmpStr.c_str(), this);
       fHorn1PolyListRinThickZVects[k]->SetGuidance(guidance);
       fHorn1PolyListRinThickZVects[k]->SetParameterName("Horn1PolyPtxxxRin", "Horn1PolyPtxxxThick", "Horn1PolyPtxxxZCoord", true);
       fHorn1PolyListRinThickZVects[k]->SetDefaultUnit ("mm");
       fHorn1PolyListRinThickZVects[k]->SetUnitCandidates ("mm cm m");
     }
   }
   {
     fHorn1PolyOuterRadius =  new G4UIcmdWithADoubleAndUnit("/LBNE/det/Horn1PolyOuterRadius", this);
     G4String guidance("Horn1 Polycone Outer Radius conductor. See documentation on the g4lbne wiki for usage.    \n  ");
     fHorn1PolyOuterRadius->SetGuidance(guidance);
     fHorn1PolyOuterRadius->SetParameterName("Horn1PolyOuterRadius", true);
     bool value = volP->GetHorn1PolyOuterRadius(); // 
     fHorn1PolyOuterRadius->SetDefaultValue(value);
     fHorn1PolyOuterRadius->SetDefaultUnit ("mm");
     fHorn1PolyOuterRadius->SetUnitCandidates ("mm cm m");
   }
   //
   // August 2015: We add an arbitrary number of G4PolyCones, up to 5 of them..
   //
   {
      fUseNumberOfHornsPoly = new G4UIcmdWithAnInteger("/LBNE/det/NumberOfHornsPolycone", this);
      G4String guidance("Number of simplified Horns, type Polycones. See documentation on the g4lbne wiki for usage.    \n  ");
      guidance += std::string("..  Also used in defining the number of realistic horns, Conceptual Design, Dec. 2016 \n"); 
      fUseNumberOfHornsPoly->SetGuidance(guidance);
      fUseNumberOfHornsPoly->SetParameterName("NumberOfHornsPolycone",true);
      fUseNumberOfHornsPoly->SetDefaultValue(0);
   }
   //
   // October/November 2015, John LoSecco, P. L., adding the possibility of parabolic
   //  horns. 
   //
   {
      fSetPolyconeHornParabolic = new G4UIcmdWithAnInteger("/LBNE/det/SetPolyconeHornParabolic", this);
      G4String guidance("Set the Polycone horn's hape to parabolic.  Technically, still a G4Polycone shape \n");
      guidance += std::string(" but, linear segment radial increment of one mm, following a parabola, linear within 1 mm.    \n  ");
      guidance += std::string(" Valid Argument, integer, between 1 and 5 \n  ");
      fSetPolyconeHornParabolic->SetGuidance(guidance);
      fSetPolyconeHornParabolic->SetParameterName("SetPolyconeHornParabolic",true);
      fSetPolyconeHornParabolic->SetDefaultValue(0);
      
   }
   // Brute force.. Embarrasingly lengthy, horns by horns, 2 to 5, inclusive. 
   // Horn2 
   {
     fUseHorn2PolyNumInnerPts = new G4UIcmdWithAnInteger("/LBNE/det/NumInnerPtsHorn2Polycone", this);
     G4String guidance("Number of inner points defining the Inner conductor, for Horn2.  \n  ");
     fUseHorn2PolyNumInnerPts->SetGuidance(guidance);
     fUseHorn2PolyNumInnerPts->SetParameterName("NumInnerPtsHorn2Polycone",true);
     fUseHorn2PolyNumInnerPts->SetDefaultValue(10);
   }
   {
     const size_t numCmdsHorn2PolyPts = 20;
     fHorn2PolyListRinThickZVects.resize(numCmdsHorn2PolyPts);
     G4String guidance("Inner Conductor pts, rInner, thicknes,, for Horn2     \n  ");
     for (size_t k=0; k !=numCmdsHorn2PolyPts; k++) {
       std::ostringstream tmpStrStr; 
       tmpStrStr << "/LBNE/det/Horn2PolyPt" << k << "RinThickZ";
       G4String tmpStr(tmpStrStr.str());
       fHorn2PolyListRinThickZVects[k] = new G4UIcmdWith3VectorAndUnit(tmpStr.c_str(), this);
       fHorn2PolyListRinThickZVects[k]->SetGuidance(guidance);
       fHorn2PolyListRinThickZVects[k]->SetParameterName("Horn2PolyPtxxxRin", "Horn2PolyPtxxxThick", "Horn2PolyPtxxxZCoord", true);
       fHorn2PolyListRinThickZVects[k]->SetDefaultUnit ("mm");
       fHorn2PolyListRinThickZVects[k]->SetUnitCandidates ("mm cm m");
     }
   }
   {
     fHorn2PolyOuterRadius =  new G4UIcmdWithADoubleAndUnit("/LBNE/det/Horn2PolyOuterRadius", this);
     G4String guidance("Horn2 Polycone Outer Radius conductor, for Horn2    \n  ");
     fHorn2PolyOuterRadius->SetGuidance(guidance);
     fHorn2PolyOuterRadius->SetParameterName("Horn2PolyOuterRadius", true);
     bool value = 0.; // 
     fHorn2PolyOuterRadius->SetDefaultValue(value);
     fHorn2PolyOuterRadius->SetDefaultUnit ("mm");
     fHorn2PolyOuterRadius->SetUnitCandidates ("mm cm m");
   }
   {
     fHorn2PolyZStartPos =  new G4UIcmdWithADoubleAndUnit("/LBNE/det/Horn2PolyZStartPos", this);
     G4String guidance("Horn2 Polycone Starting Position (Z of the first inner coord, in G4 world syst., for Horn2    \n  ");
     fHorn2PolyZStartPos->SetGuidance(guidance);
     fHorn2PolyZStartPos->SetParameterName("Horn2PolyZStartPos", true);
     double value = -5.0e3*CLHEP::m; //
     fHorn2PolyZStartPos->SetDefaultValue(value);
     fHorn2PolyZStartPos->SetDefaultUnit ("mm");
     fHorn2PolyZStartPos->SetUnitCandidates ("mm cm m");
   }
   // 
   // Horn3 
   //
    {
     fUseHorn3PolyNumInnerPts = new G4UIcmdWithAnInteger("/LBNE/det/NumInnerPtsHorn3Polycone", this);
     G4String guidance("Number of inner points defining the Inner conductor, for Horn3.  \n  ");
     fUseHorn3PolyNumInnerPts->SetGuidance(guidance);
     fUseHorn3PolyNumInnerPts->SetParameterName("NumInnerPtsHorn3Polycone",true);
     fUseHorn3PolyNumInnerPts->SetDefaultValue(10);
   }
   {
     const size_t numCmdsHorn3PolyPts = 20;
     fHorn3PolyListRinThickZVects.resize(numCmdsHorn3PolyPts);
     G4String guidance("Inner Conductor pts, rInner, thicknes,, for Horn3     \n  ");
     for (size_t k=0; k !=numCmdsHorn3PolyPts; k++) {
       std::ostringstream tmpStrStr; 
       tmpStrStr << "/LBNE/det/Horn3PolyPt" << k << "RinThickZ";
       G4String tmpStr(tmpStrStr.str());
       fHorn3PolyListRinThickZVects[k] = new G4UIcmdWith3VectorAndUnit(tmpStr.c_str(), this);
       fHorn3PolyListRinThickZVects[k]->SetGuidance(guidance);
       fHorn3PolyListRinThickZVects[k]->SetParameterName("Horn3PolyPtxxxRin", "Horn3PolyPtxxxThick", "Horn3PolyPtxxxZCoord", true);
       fHorn3PolyListRinThickZVects[k]->SetDefaultUnit ("mm");
       fHorn3PolyListRinThickZVects[k]->SetUnitCandidates ("mm cm m");
     }
   }
   {
     fHorn3PolyOuterRadius =  new G4UIcmdWithADoubleAndUnit("/LBNE/det/Horn3PolyOuterRadius", this);
     G4String guidance("Horn3 Polycone Outer Radius conductor, for Horn3    \n  ");
     fHorn3PolyOuterRadius->SetGuidance(guidance);
     fHorn3PolyOuterRadius->SetParameterName("Horn3PolyOuterRadius", true);
     fHorn3PolyOuterRadius->SetDefaultValue(75.0*CLHEP::cm);
     fHorn3PolyOuterRadius->SetDefaultUnit ("mm");
     fHorn3PolyOuterRadius->SetUnitCandidates ("mm cm m");
   }
   {
     fHorn3PolyZStartPos =  new G4UIcmdWithADoubleAndUnit("/LBNE/det/Horn3PolyZStartPos", this);
     G4String guidance("Horn3 Polycone Starting Position (Z of the first inner coord, in G4 world syst., for Horn3    \n  ");
     fHorn3PolyZStartPos->SetGuidance(guidance);
     fHorn3PolyZStartPos->SetParameterName("Horn3PolyZStartPos", true);
     double value = -5.0e3*CLHEP::m; // 
     fHorn3PolyZStartPos->SetDefaultValue(value);
     fHorn3PolyZStartPos->SetDefaultUnit ("mm");
     fHorn3PolyZStartPos->SetUnitCandidates ("mm cm m");
   }
   //
   // Horn4 
   //
    {
     fUseHorn4PolyNumInnerPts = new G4UIcmdWithAnInteger("/LBNE/det/NumInnerPtsHorn4Polycone", this);
     G4String guidance("Number of inner points defining the Inner conductor, for Horn4.  \n  ");
     fUseHorn4PolyNumInnerPts->SetGuidance(guidance);
     fUseHorn4PolyNumInnerPts->SetParameterName("NumInnerPtsHorn4Polycone",true);
     fUseHorn4PolyNumInnerPts->SetDefaultValue(10);
   }
   {
     const size_t numCmdsHorn4PolyPts = 20;
     fHorn4PolyListRinThickZVects.resize(numCmdsHorn4PolyPts);
     G4String guidance("Inner Conductor pts, rInner, thicknes,, for Horn4     \n  ");
     for (size_t k=0; k !=numCmdsHorn4PolyPts; k++) {
       std::ostringstream tmpStrStr; 
       tmpStrStr << "/LBNE/det/Horn4PolyPt" << k << "RinThickZ";
       G4String tmpStr(tmpStrStr.str());
       fHorn4PolyListRinThickZVects[k] = new G4UIcmdWith3VectorAndUnit(tmpStr.c_str(), this);
       fHorn4PolyListRinThickZVects[k]->SetGuidance(guidance);
       fHorn4PolyListRinThickZVects[k]->SetParameterName("Horn4PolyPtxxxRin", "Horn4PolyPtxxxThick", "Horn4PolyPtxxxZCoord", true);
       fHorn4PolyListRinThickZVects[k]->SetDefaultUnit ("mm");
       fHorn4PolyListRinThickZVects[k]->SetUnitCandidates ("mm cm m");
     }
   }
   {
     fHorn4PolyOuterRadius =  new G4UIcmdWithADoubleAndUnit("/LBNE/det/Horn4PolyOuterRadius", this);
     G4String guidance("Horn4 Polycone Outer Radius conductor, for Horn4    \n  ");
     fHorn4PolyOuterRadius->SetGuidance(guidance);
     fHorn4PolyOuterRadius->SetParameterName("Horn4PolyOuterRadius", true);
     fHorn4PolyOuterRadius->SetDefaultValue(75.0*CLHEP::cm);
     fHorn4PolyOuterRadius->SetDefaultUnit ("mm");
     fHorn4PolyOuterRadius->SetUnitCandidates ("mm cm m");
   }
   {
     fHorn4PolyZStartPos =  new G4UIcmdWithADoubleAndUnit("/LBNE/det/Horn4PolyZStartPos", this);
     G4String guidance("Horn4 Polycone Starting Position (Z of the first inner coord, in G4 world syst., for Horn4    \n  ");
     fHorn4PolyZStartPos->SetGuidance(guidance);
     fHorn4PolyZStartPos->SetParameterName("Horn4PolyZStartPos", true);
     double value = -5.0e3*CLHEP::m; // 
     fHorn4PolyZStartPos->SetDefaultValue(value);
     fHorn4PolyZStartPos->SetDefaultUnit ("mm");
     fHorn4PolyZStartPos->SetUnitCandidates ("mm cm m");
   }
   //
   // Horn5 
   //
    {
     fUseHorn5PolyNumInnerPts = new G4UIcmdWithAnInteger("/LBNE/det/NumInnerPtsHorn5Polycone", this);
     G4String guidance("Number of inner points defining the Inner conductor, for Horn5.  \n  ");
     fUseHorn5PolyNumInnerPts->SetGuidance(guidance);
     fUseHorn5PolyNumInnerPts->SetParameterName("NumInnerPtsHorn5Polycone",true);
     fUseHorn5PolyNumInnerPts->SetDefaultValue(10);
   }
   {
     const size_t numCmdsHorn5PolyPts = 20;
     fHorn5PolyListRinThickZVects.resize(numCmdsHorn5PolyPts);
     G4String guidance("Inner Conductor pts, rInner, thicknes,, for Horn5     \n  ");
     for (size_t k=0; k !=numCmdsHorn5PolyPts; k++) {
       std::ostringstream tmpStrStr; 
       tmpStrStr << "/LBNE/det/Horn5PolyPt" << k << "RinThickZ";
       G4String tmpStr(tmpStrStr.str());
       fHorn5PolyListRinThickZVects[k] = new G4UIcmdWith3VectorAndUnit(tmpStr.c_str(), this);
       fHorn5PolyListRinThickZVects[k]->SetGuidance(guidance);
       fHorn5PolyListRinThickZVects[k]->SetParameterName("Horn5PolyPtxxxRin", "Horn5PolyPtxxxThick", "Horn5PolyPtxxxZCoord", true);
       fHorn5PolyListRinThickZVects[k]->SetDefaultUnit ("mm");
       fHorn5PolyListRinThickZVects[k]->SetUnitCandidates ("mm cm m");
     }
   }
   {
     fHorn5PolyOuterRadius =  new G4UIcmdWithADoubleAndUnit("/LBNE/det/Horn5PolyOuterRadius", this);
     G4String guidance("Horn5 Polycone Outer Radius conductor, for Horn5    \n  ");
     fHorn5PolyOuterRadius->SetGuidance(guidance);
     fHorn5PolyOuterRadius->SetParameterName("Horn5PolyOuterRadius", true);
     fHorn5PolyOuterRadius->SetDefaultValue(75.0*CLHEP::cm);
     fHorn5PolyOuterRadius->SetDefaultUnit ("mm");
     fHorn5PolyOuterRadius->SetUnitCandidates ("mm cm m");
   }
   {
     fHorn5PolyZStartPos =  new G4UIcmdWithADoubleAndUnit("/LBNE/det/Horn5PolyZStartPos", this);
     G4String guidance("Horn5 Polycone Starting Position (Z of the first inner coord, in G4 world syst., for Horn5    \n  ");
     fHorn5PolyZStartPos->SetGuidance(guidance);
     fHorn5PolyZStartPos->SetParameterName("Horn5PolyZStartPos", true);
     double value = -5.0e3*CLHEP::m; // 
     fHorn5PolyZStartPos->SetDefaultValue(value);
     fHorn5PolyZStartPos->SetDefaultUnit ("mm");
     fHorn5PolyZStartPos->SetUnitCandidates ("mm cm m");
   }
  
      
   //
   // October 2014: Adding the option of removing the decay pipe snout to leave more room for extend horns
   //
   {
     fRemoveDecayPipeSnout = new G4UIcmdWithABool("/LBNE/det/RemoveDecayPipeSnout", this);
     G4String guidance("If true, We will not place the decay pipe snout in fron of the entrance of decay pipe    \n  ");
     fRemoveDecayPipeSnout->SetGuidance(guidance);
     fRemoveDecayPipeSnout->SetParameterName("RemoveDecayPipeSnout",true);
     bool value = volP->GetRemoveDecayPipeSnout(); // 
     fRemoveDecayPipeSnout->SetDefaultValue(value);
   }
   //
   // March 2015: Adding a wire all the way down the beam pipe. 
   //
   /*{
     fRadiusMilindWire =  new G4UIcmdWithADoubleAndUnit("/LBNE/det/MillindWireRadius", this);
     G4String guidance("Set the radius of the write that runs down the beam pipe.     \n  ");
     fRadiusMilindWire->SetGuidance(guidance);
     fRadiusMilindWire->SetParameterName("MillindWireRadius", true);
     bool value = volP->GetRadiusMilindWire(); // 
     fRadiusMilindWire->SetDefaultValue(value);
     fRadiusMilindWire->SetDefaultUnit ("mm");
     fRadiusMilindWire->SetUnitCandidates ("mm cm");
     }*/
   /*{
     fCurrentMilindWire =  new G4UIcmdWithADoubleAndUnit("/LBNE/det/MillindWireCurrent", this);
     G4String guidance("Set the Current of the write that runs down the beam pipe.     \n  ");
     fCurrentMilindWire->SetGuidance(guidance);
     fCurrentMilindWire->SetParameterName("MillindWireCurrent", true);
     bool value = volP->GetCurrentMilindWire(); // 
     fCurrentMilindWire->SetDefaultValue(value);
     fCurrentMilindWire->SetDefaultUnit ("A");
     fCurrentMilindWire->SetUnitCandidates ("A");
     }*/
   // January 2016: Make writing out a gdml file easier:
   {
     fWriteGDMLFile = new G4UIcmdWithABool("/LBNE/det/WriteGDMLFile", this);
     G4String guidance("Write a GDML file containing the entire tunnel geometry    \n  ");
     fWriteGDMLFile->SetGuidance(guidance);
     fWriteGDMLFile->SetParameterName("WriteGDMLFile",true);
     fWriteGDMLFile->SetDefaultValue(false);
   }


   // John Back, March 2016: target module (e.g. SAT) options
   {
       fUseTargetModule = new G4UIcmdWithABool("/LBNE/det/UseTargetModule", this);
       G4String guidance("If true, the NuMI target is replaced by the Target Module\n");
       fUseTargetModule->SetGuidance(guidance);
       fUseTargetModule->SetParameterName("UseTargetModule", true);
       bool value = volP->GetUseTargetModule(); //defined in LBNEVolumePlacements.hh
       fUseTargetModule->SetDefaultValue(value);
   }
   {
       fUseTarget2Module = new G4UIcmdWithABool("/LBNE/det/UseTarget2Module", this);
       G4String guidance("If true, the NuMI target is replaced by a 2nd Target Module\n");
       fUseTarget2Module->SetGuidance(guidance);
       fUseTarget2Module->SetParameterName("UseTarget2Module", true);
       bool value = volP->GetUseTarget2Module(); //defined in LBNEVolumePlacements.hh
       fUseTarget2Module->SetDefaultValue(value);
   }
   {
       fTargetModuleType = new G4UIcmdWithAnInteger("/LBNE/det/TargetModuleType", this);
       G4String guidance("Set the type for the first target module: SAT = 0, Cylinder = 1\n");
       fTargetModuleType->SetGuidance(guidance);
       fTargetModuleType->SetParameterName("TargetModuleType", true);
       fTargetModuleType->SetDefaultValue(0);
   }
   {
       fTarget2ModuleType = new G4UIcmdWithAnInteger("/LBNE/det/Target2ModuleType", this);
       G4String guidance("Set the type for the 2nd target module: SAT = 0, Cylinder = 1\n");
       fTarget2ModuleType->SetGuidance(guidance);
       fTarget2ModuleType->SetParameterName("Target2ModuleType", true);
       fTarget2ModuleType->SetDefaultValue(0);
   }
   {
       fTarget2Material = new G4UIcmdWithAString("/LBNE/det/Target2Material", this);
       G4String guidance("Material for the 2nd target \n  ");
       //guidance += std::string(" Note: Only Beryllium, Graphite and Aluminum accepted for now..   \n");
       guidance += std::string(" The physical length of the target is left unchanged upon use of this data card. \n  " );
       guidance += std::string(" Default value: graphite \n  " );      
       fTarget2Material->SetGuidance(guidance);
       fTarget2Material->SetParameterName("Target2Material",true);
       G4String value = volP->GetTargetMaterialName(); //
       fTarget2Material->SetDefaultValue(value);
   }
   {
       fTargetRadius = new G4UIcmdWithADoubleAndUnit("/LBNE/det/TargetRadius", this);
       G4String guidance("Target object radius\n  ");
       guidance += std::string(" Should the option TargetRadius be selected (UseTargetModule=true), \n ");
       guidance += std::string(" this command sets the radius of each target object. \n");
       guidance += std::string(" No FNAL Drawing number referenced  " ); 
       fTargetRadius->SetGuidance(guidance);
       fTargetRadius->SetParameterName("TargetRadius",true);
       double value = volP->GetTargetRadius(); //  
       SetMyUnitsAndConditions(fTargetRadius, value);
   }
   {
       fTarget2Radius = new G4UIcmdWithADoubleAndUnit("/LBNE/det/Target2Radius", this);
       G4String guidance("Target 2 object radius\n  ");
       guidance += std::string(" Should the option Target2Radius be selected (UseTarget2Module=true), \n ");
       guidance += std::string(" this command sets the radius of each target object. \n");
       guidance += std::string(" No FNAL Drawing number referenced  " ); 
       fTarget2Radius->SetGuidance(guidance);
       fTarget2Radius->SetParameterName("Target2Radius",true);
       double value = volP->GetTarget2Radius(); //  
       SetMyUnitsAndConditions(fTarget2Radius, value);
   }
   {
       fTargetLength = new G4UIcmdWithADoubleAndUnit("/LBNE/det/TargetLength", this);
       G4String guidance("The length of the target object\n  ");
       guidance += std::string(" Should the option TargetLength be selected (UseTargetModule=true), \n ");
       guidance += std::string(" this command sets the length of the target object.\n");
       guidance += std::string(" No FNAL Drawing number referenced  " ); 
       fTargetLength->SetGuidance(guidance);
       fTargetLength->SetParameterName("TargetLength",true);
       double value = volP->GetTargetLength(); //  
       SetMyUnitsAndConditions(fTargetLength, value);
   }
   {
       fTarget2Length = new G4UIcmdWithADoubleAndUnit("/LBNE/det/Target2Length", this);
       G4String guidance("The length of the target 2 object\n  ");
       guidance += std::string(" Should the option TargetLength be selected (UseTarget2Module=true), \n ");
       guidance += std::string(" this command sets the length of the target object.\n");
       guidance += std::string(" No FNAL Drawing number referenced  " ); 
       fTarget2Length->SetGuidance(guidance);
       fTarget2Length->SetParameterName("Target2Length",true);
       double value = volP->GetTarget2Length(); //  
       SetMyUnitsAndConditions(fTarget2Length, value);
   }
   {
       fTargetNLambda = new G4UIcmdWithADouble("/LBNE/det/TargetNLambda", this);
       G4String guidance("Specify the target object length using nuclear interaction length lambda\n  ");
       guidance += std::string(" Should the option TargetNLambda be selected (UseTargetModule=true), \n ");
       guidance += std::string(" this command sets the length of the target object.\n");
       guidance += std::string(" No FNAL Drawing number referenced  " ); 
       fTargetNLambda->SetGuidance(guidance);
       fTargetNLambda->SetParameterName("TargetNLambda",true);
       double value = volP->GetTargetNLambda();
       fTargetNLambda->SetDefaultValue(value);
   }
   {
       fTarget2NLambda = new G4UIcmdWithADouble("/LBNE/det/Target2NLambda", this);
       G4String guidance("Specify the target 2 object length using nuclear interaction length lambda\n  ");
       guidance += std::string(" Should the option Target2NLambda be selected (UseTarget2Module=true), \n ");
       guidance += std::string(" this command sets the length of the target object.\n");
       guidance += std::string(" No FNAL Drawing number referenced  " ); 
       fTarget2NLambda->SetGuidance(guidance);
       fTarget2NLambda->SetParameterName("Target2NLambda",true);
       double value = volP->GetTarget2NLambda();
       fTarget2NLambda->SetDefaultValue(value);
   }
   {
       fTargetFracOutHornL = new G4UIcmdWithADouble("/LBNE/det/TargetFracOutHornL", this);
       G4String guidance("The fractional length of the target outside Horn1 \n  ");
       guidance += std::string(" Should the option TargetFracOutHornL be selected (UseTargetModule=true) , \n ");
       guidance += std::string(" this command will update the length of the target outside Horn1.\n");
       guidance += std::string(" No FNAL Drawing number referenced  " ); 
       fTargetFracOutHornL->SetGuidance(guidance);
       fTargetFracOutHornL->SetParameterName("TargetFracOutHornL",true);
       double value = volP->GetTargetFracOutHornL();
       fTargetFracOutHornL->SetDefaultValue(value);
   }
   {
       fTargetLengthOutsideExtra = new G4UIcmdWithADoubleAndUnit("/LBNE/det/TargetLengthOutsideExtra", this);
       G4String guidance("Set TargetLengthOutsideExtra to align the target if required\n  ");
       fTargetLengthOutsideExtra->SetGuidance(guidance);
       fTargetLengthOutsideExtra->SetParameterName("TargetLengthOutsideExtra",true);
       double value = volP->GetTargetLengthOutsideExtra(); //  
       SetMyUnitsAndConditions(fTargetLengthOutsideExtra, value);
   }
  //
  // June 2016: Implementing LBNF Optimize Conecptual Design horns. Logical flag onlu, all data hardcoded. 
  // for now. 
  { 
     fUseLBNFOptimConceptDesignHornA = new G4UIcmdWithABool("/LBNE/det/LBNFOptimConceptDesignHornA", this);
     G4String guidance("If true, we will be using the Horn A LBNF Optimized, Conceptual Design, F.Y. 2016/2017  \n  ");
     fUseLBNFOptimConceptDesignHornA->SetGuidance(guidance);
     fUseLBNFOptimConceptDesignHornA->SetParameterName("LBNFOptimConceptDesignHorn1",true);
     bool value = volP->GetUseLBNFOptimConceptDesignHornA(); //defined in LBNEVolumePlacements.hh     
     fUseLBNFOptimConceptDesignHornA->SetDefaultValue(value);
   }
   { 
     fUseLBNFOptimConceptDesignHornB = new G4UIcmdWithABool("/LBNE/det/LBNFOptimConceptDesignHornB", this);
     G4String guidance("If true, we will be using the Horn B LBNF Optimized, Conceptual Design, F.Y. 2016/2017  \n  ");
     fUseLBNFOptimConceptDesignHornB->SetGuidance(guidance);
     fUseLBNFOptimConceptDesignHornB->SetParameterName("LBNFOptimConceptDesignHorn2",true);
     bool value = volP->GetUseLBNFOptimConceptDesignHornB(); //defined in LBNEVolumePlacements.hh     
     fUseLBNFOptimConceptDesignHornB->SetDefaultValue(value);
   }
   { 
     fUseLBNFOptimConceptDesignHornC = new G4UIcmdWithABool("/LBNE/det/LBNFOptimConceptDesignHornC", this);
     G4String guidance("If true, we will be using the Horn C LBNF Optimized, Conceptual Design, F.Y. 2016/2017  \n  ");
     fUseLBNFOptimConceptDesignHornC->SetGuidance(guidance);
     fUseLBNFOptimConceptDesignHornC->SetParameterName("LBNFOptimConceptDesignHorn3",true);
     bool value = volP->GetUseLBNFOptimConceptDesignHornC(); //defined in LBNEVolumePlacements.hh     
     fUseLBNFOptimConceptDesignHornC->SetDefaultValue(value);
   }
   //
   // August 2 2016: Remove the baffle.. 
    { 
     fInstallBaffle = new G4UIcmdWithABool("/LBNE/det/InstallBaffle", this);
     G4String guidance("If true (default) install the baffle that protect the horn and target agains excessive beam deflections. \n  ");
     fInstallBaffle->SetGuidance(guidance);
     fInstallBaffle->SetParameterName("InstallBaffleUsptream of target ",true);
     bool value = volP->GetInstallBaffle(); //  
     fInstallBaffle->SetDefaultValue(value);
   }
   { 
     fInstallRALShortTarget = new G4UIcmdWithABool("/LBNE/det/InstallRALShortTarget", this);
     G4String guidance("If true (default) install the short target (1.5m) that does not need a downstream support. \n  ");
     fInstallRALShortTarget->SetGuidance(guidance);
     fInstallRALShortTarget->SetParameterName("InstallRALShortTarget (Downstream support option C from the RAL review) ",true);
     bool value = volP->GetInstallRALShortTarget(); //  
     fInstallRALShortTarget->SetDefaultValue(value);
   }
   {
   fRALSimpleTargetLength  = new G4UIcmdWithADoubleAndUnit("/LBNE/det/RALSimpleTargetLength",this);
   fRALSimpleTargetLength->SetGuidance("Length of Rutherford Target");
   fRALSimpleTargetLength->SetParameterName("RALSimpleTargetLength",true);
   double value = volP->GetRALSimpleTargetLength();
    fRALSimpleTargetLength->SetDefaultValue (value);
   fRALSimpleTargetLength->SetDefaultUnit ("mm");
   fRALSimpleTargetLength->SetUnitCandidates ("m mm");
   fRALSimpleTargetLength->AvailableForStates(G4State_PreInit);
   }
  {
       fNumTargetZBins = new G4UIcmdWithAnInteger("/LBNE/det/NumTargetZBins", this);
       G4String guidance("Number of target z bins for LBNFTargetZBinProcess\n");
       fNumTargetZBins->SetGuidance(guidance);
       fNumTargetZBins->SetParameterName("NumTargetZBins", true);
       fNumTargetZBins->SetDefaultValue(0);
   }
   {
     fRALTargetRadius = new G4UIcmdWithADoubleAndUnit("/LBNE/det/RALTargetRadius", this);
     fRALTargetRadius->SetGuidance("Radius of RAL target");
     fRALTargetRadius->SetParameterName("RALTargetRadius", true);
     double value = volP->GetRALTargetRadius();
     fRALTargetRadius->SetDefaultValue(value);
     fRALTargetRadius->SetDefaultUnit("mm");
     fRALTargetRadius->AvailableForStates(G4State_PreInit);
   }
   { 
     fRemoveRALBafflet = new G4UIcmdWithABool("/LBNE/det/RemoveRALBafflet", this);
     G4String guidance("If true (default) remove the RAL bafflet that protect the horn and target agains excessive beam deflections. \n  ");
     fRemoveRALBafflet->SetGuidance(guidance);
     fRemoveRALBafflet->SetParameterName("InstallBaffleUsptream of target ", true);
     bool value = volP->GetRemoveRALBafflet(); //  
     fRemoveRALBafflet->SetDefaultValue(value);
   }
    { 
     fInstallUpstreamHorizontalTarget = new G4UIcmdWithABool("/LBNE/det/InstallUpstreamHorizontalTarget", this);
     G4String guidance(
      "If true (default) install the UpstreamHorizontalTarget that protect the horn and target agains excessive beam deflections. \n  ");
     fInstallUpstreamHorizontalTarget->SetGuidance(guidance);
     fInstallUpstreamHorizontalTarget->SetParameterName("InstallUpstreamHorizontalTarget",true);
     bool value = volP->GetInstallUpstreamHorizontalTarget(); //  
     fInstallUpstreamHorizontalTarget->SetDefaultValue(value);
   }
   //
   // December 12 2016: allow for the removal of the downstream target support, to gauge the cost. 
   //
    { 
     fInstallDownstTargetSupport = new G4UIcmdWithABool("/LBNE/det/InstallDownstTargetSupport", this);
     G4String guidance(
      "If true (default) install the downstream target support, to leviate the cantilever problem for the 2m long target. \n  ");
     fInstallDownstTargetSupport->SetGuidance(guidance);
     fInstallDownstTargetSupport->SetParameterName("InstallUpstreamHorizontalTarget",true);
     bool value = volP->GetInstallUpstreamHorizontalTarget(); //  
     fInstallDownstTargetSupport->SetDefaultValue(value);
   }
   //
   // January 2017: Define one data card that defines the Optimized Horns, engineered (or "realistic") 
   //  CD - rev2,  This is a summary card. 
   //
   {
     fUseConceptDesignOptimEngineered  = new G4UIcmdWithABool("/LBNE/det/UseConceptDesignOptimEngineered", this);
     G4String guidance(
      "If true, we will be using the 3-horn system, optimized, engineered, Rev 2  \n  ");
     fUseConceptDesignOptimEngineered->SetGuidance(guidance);
     fUseConceptDesignOptimEngineered->SetParameterName("UseConceptualDesignOptimizeEngineeredRev2",true);
     fUseConceptDesignOptimEngineered->SetDefaultValue(false);
   }
   //
   // February 2017: Define one data card that defines the CDR Opyimized horns, which had only one 
   // Polycorn horn and Horn2, rescale. 
   //
   {
     fUseCDR2015Optimized  = new G4UIcmdWithABool("/LBNE/det/UseCDR2015Optimized", this);
     G4String guidance(
      "If true, we will be using the CDR 2015 optimized configuration (only 2 horns)   \n  ");
     fUseCDR2015Optimized->SetGuidance(guidance);
     fUseCDR2015Optimized->SetParameterName("UseConceptualDesignOptimizeEngineeredRev2",true);
     fUseCDR2015Optimized->SetDefaultValue(false);
   }
   
   {
     fUseStandardEngHornDesign = new G4UIcmdWithABool("/LBNE/det/UseStandardEngHornDesign", this);
     G4String guidance("Use 1.8 m RAL target with conic Horn A conductor and standardized Horn B and C\n");
     fUseStandardEngHornDesign->SetGuidance(guidance);
     fUseStandardEngHornDesign->SetParameterName("UseStandardEngHornDesign", true);
     fUseStandardEngHornDesign->SetDefaultValue(false);
   }

   {
     fUseStandardEngHornB = new G4UIcmdWithABool("/LBNE/det/UseStandardEngHornB", this);
     G4String guidance("Use standardized Horn B\n");
     fUseStandardEngHornB->SetGuidance(guidance);
     fUseStandardEngHornB->SetParameterName("UseStandardEngHornB", true);
     fUseStandardEngHornB->SetDefaultValue(false);
   }

   {
     fUseStandardEngHornC = new G4UIcmdWithABool("/LBNE/det/UseStandardEngHornC", this);
     G4String guidance("Use standardized Horn C\n");
     fUseStandardEngHornC->SetGuidance(guidance);
     fUseStandardEngHornC->SetParameterName("UseStandardEngHornC", true);
     fUseStandardEngHornC->SetDefaultValue(false);
   }

   {
     // This is only used if the standardized Horn (B) design is enabled
     fUseStandardHornBStriplines = new G4UIcmdWithABool("/LBNE/det/UseStandardHornBStriplines", this);
     G4String guidance("Use Horn B striplines for the standardized engineering design\n");
     fUseStandardHornBStriplines->SetGuidance(guidance);
     fUseStandardHornBStriplines->SetParameterName("UseStandardHornBStriplines", true);
     fUseStandardHornBStriplines->SetDefaultValue(true);
   }
   {
     // This is only used if the standardized Horn (B) striplines are enabled
     fUseHornBStriplineField = new G4UIcmdWithABool("/LBNE/det/UseHornBStriplineField", this);
     G4String guidance("Use Horn B stripline field for the standardized engineering design\n");
     fUseHornBStriplineField->SetGuidance(guidance);
     fUseHornBStriplineField->SetParameterName("UseHornBStriplineField", true);
     fUseHornBStriplineField->SetDefaultValue(true);
   }

   {
     // This is only used if the standardized Horn (C) design is enabled
     fUseStandardHornCStriplines = new G4UIcmdWithABool("/LBNE/det/UseStandardHornCStriplines", this);
     G4String guidance("Use Horn C striplines for the standardized engineering design\n");
     fUseStandardHornCStriplines->SetGuidance(guidance);
     fUseStandardHornCStriplines->SetParameterName("UseStandardHornCStriplines", true);
     fUseStandardHornCStriplines->SetDefaultValue(true);
   }
   {
     // This is only used if the standardized Horn (C) striplines are enabled
     fUseHornCStriplineField = new G4UIcmdWithABool("/LBNE/det/UseHornCStriplineField", this);
     G4String guidance("Use Horn C stripline field for the standardized engineering design\n");
     fUseHornCStriplineField->SetGuidance(guidance);
     fUseHornCStriplineField->SetParameterName("UseHornCStriplineField", true);
     fUseHornCStriplineField->SetDefaultValue(true);
   }

   {
     fDumpMagFields = new G4UIcmdWithABool("/LBNE/det/DumpMagFields", this);
     G4String guidance("Dump Horn B fields into ROOT files\n");
     fDumpMagFields->SetGuidance(guidance);
     fDumpMagFields->SetParameterName("DumpMagFields", true);
     fDumpMagFields->SetDefaultValue(false);
   }

   {
     fHornBOCInRad = new G4UIcmdWithADoubleAndUnit("/LBNE/det/HornBOCInRad", this);
     G4String guidance("Inner radius of standardized HornB outer conductor\n");
     fHornBOCInRad->SetGuidance(guidance);
     fHornBOCInRad->SetParameterName("HornBOCInRad", true);
     fHornBOCInRad->SetDefaultValue(600.0);
     fHornBOCInRad->SetDefaultUnit("mm");
     fHornBOCInRad->AvailableForStates(G4State_PreInit);     
   }
   {
     fHornCOCInRad = new G4UIcmdWithADoubleAndUnit("/LBNE/det/HornCOCInRad", this);
     G4String guidance("Inner radius of standardized HornC outer conductor\n");
     fHornCOCInRad->SetGuidance(guidance);
     fHornCOCInRad->SetParameterName("HornCOCInRad", true);
     fHornCOCInRad->SetDefaultValue(600.0);
     fHornCOCInRad->SetDefaultUnit("mm");
     fHornCOCInRad->AvailableForStates(G4State_PreInit);
   }
   {
     fHornBOCLength = new G4UIcmdWithADoubleAndUnit("/LBNE/det/HornBOCLength", this);
     G4String guidance("Inner radius of standardized HornB outer conductor\n");
     fHornBOCLength->SetGuidance(guidance);
     fHornBOCLength->SetParameterName("HornBOCLength", true);
     const double BOCLength = (4338.40 - 149.10)*CLHEP::mm;
     fHornBOCLength->SetDefaultValue(BOCLength);
     fHornBOCLength->SetDefaultUnit("mm");
     fHornBOCLength->AvailableForStates(G4State_PreInit);     
   }
   {
     fHornCOCLength = new G4UIcmdWithADoubleAndUnit("/LBNE/det/HornCOCLength", this);
     G4String guidance("Inner radius of standardized HornC outer conductor\n");
     fHornCOCLength->SetGuidance(guidance);
     fHornCOCLength->SetParameterName("HornCOCLength", true);
     fHornCOCLength->SetDefaultValue(600.0);
     fHornCOCLength->SetDefaultUnit("mm");
     fHornCOCLength->AvailableForStates(G4State_PreInit);
   }
   {
     fHornBFocalZPos = new G4UIcmdWithADoubleAndUnit("/LBNE/det/HornBFocalZPos", this);
     G4String guidance("HornB focal point z coordinate\n");
     fHornBFocalZPos->SetGuidance(guidance);
     fHornBFocalZPos->SetParameterName("HornBFocalZPos", true);
     const double zPos = 2957.0*CLHEP::mm;
     fHornBFocalZPos->SetDefaultValue(zPos);
     fHornBFocalZPos->SetDefaultUnit("mm");
     fHornBFocalZPos->AvailableForStates(G4State_PreInit);
   }
   {
     fHornCFocalZPos = new G4UIcmdWithADoubleAndUnit("/LBNE/det/HornCFocalZPos", this);
     G4String guidance("HornC focal point z coordinate\n");
     fHornCFocalZPos->SetGuidance(guidance);
     fHornCFocalZPos->SetParameterName("HornCFocalZPos", true);
     const double zPos = 17477.0*CLHEP::mm;
     fHornCFocalZPos->SetDefaultValue(zPos);
     fHornCFocalZPos->SetDefaultUnit("mm");
     fHornCFocalZPos->AvailableForStates(G4State_PreInit);
   }

}
// Just to avoid code bloat.. 

void LBNEPlacementMessenger::SetMyUnitsAndConditions(G4UIcmdWithADoubleAndUnit *cmd, double value) {

    cmd->SetDefaultValue (value);
    cmd->SetDefaultUnit ("m");
    cmd->SetUnitCandidates ("cm m");
    cmd->AvailableForStates(G4State_PreInit);
}
void LBNEPlacementMessenger::SetNewValue(G4UIcommand* command,  G4String newValue) {

  LBNEVolumePlacements* volP=LBNEVolumePlacements::Instance();
  if (command == fRemoveVolume) {
    volP->AddVolumeToRemoveList(newValue);
  }

   if (command == fWaterLayerThickInHorn) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     volP->SetWaterLayerThickInHorns(cmdWD->GetNewDoubleValue(newValue));
//     std::cerr << " Changed WaterLayerThickInHorns , o.k. " << std::endl;  // exit(2);
   }
   if (command == fDecayPipeLength) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     volP->SetDecayPipeLength(cmdWD->GetNewDoubleValue(newValue));
     std::cerr<<"  SetDecayPipeLength: "<< newValue <<std::endl;
   }
   if (command == fDecayPipeRadius) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     volP->SetDecayPipeRadius(cmdWD->GetNewDoubleValue(newValue));
     std::cerr<<"  SetDecayPipeRadius: "<< newValue <<std::endl;
   }
   if (command == fDecayPipeLongPosition) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     volP->SetDecayPipeLongPosition(cmdWD->GetNewDoubleValue(newValue));
     std::cerr<<"  SetDecayPipeLongPosition: "<< newValue <<std::endl;
   }
   if (command == fDecayPipeUpstreamWindowThickness) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     volP->SetDecayPipeUpstrWindowThick(cmdWD->GetNewDoubleValue(newValue));
   }
   if (command == fDecayPipeGas) {
     volP->SetDecayPipeGas(newValue);
   }
   // Added Elliptical and Segmented Decay Pipe options from here -Pierce Weathelry 20210720
 // Insert elliptical decay pipe commands from here
   if (command == fUseEllipticalDecayPipe) {
     G4UIcmdWithABool* cmdB = dynamic_cast<G4UIcmdWithABool*> (command);
     volP->SetUseEllipticalDecayPipe( cmdB->GetNewBoolValue(newValue.c_str()) );
     std::cerr<<"  SetUseEllipticalDecayPipe: "<< newValue <<std::endl;
   }
   if (command == fDecayPipeEllipticalDeviationXA) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     volP->SetDecayPipeEllipticalDeviationXA(cmdWD->GetNewDoubleValue(newValue));
     std::cerr<<"  SetDecayPipeEllipticalDeviationXA: "<< newValue <<std::endl;
   }
   if (command == fDecayPipeEllipticalDeviationYB) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     volP->SetDecayPipeEllipticalDeviationYB(cmdWD->GetNewDoubleValue(newValue));
     std::cerr<<"  SetDecayPipeEllipticalDeviationYB: "<< newValue <<std::endl;
   }
   if (command == fDecayPipeEllipseXA) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     volP->SetDecayPipeEllipseXA(cmdWD->GetNewDoubleValue(newValue));
     std::cerr<<"  SetDecayPipeEllipseXA: "<< newValue <<std::endl;
   }
   if (command == fDecayPipeEllipseYB) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     volP->SetDecayPipeEllipseYB(cmdWD->GetNewDoubleValue(newValue));
     std::cerr<<"  SetDecayPipeEllipseYB: "<< newValue <<std::endl;
   }
 // Elliptical decay pipe commands inserted to here
 // Segmented Decay Pipe from here
   if (command == fUseSegmentedDecayPipe) {
     G4UIcmdWithABool* cmdB = dynamic_cast<G4UIcmdWithABool*> (command);
     volP->SetUseSegmentedDecayPipe( cmdB->GetNewBoolValue(newValue.c_str()) );
     std::cerr<<"  SetUseSegmentedDecayPipe: "<< newValue <<std::endl;
   }
   if (command == fOffsetSegmentedDecayPipes) {
     G4UIcmdWithABool* cmdB = dynamic_cast<G4UIcmdWithABool*> (command);
     volP->SetOffsetSegmentedDecayPipes( cmdB->GetNewBoolValue(newValue.c_str()) );
     std::cerr<<"  SetOffsetSegmentedDecayPipes: "<< newValue <<std::endl;
   }
   if (command == fDecayPipeSegment1_XOffset) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     volP->SetDecayPipeSegment1_XOffset(cmdWD->GetNewDoubleValue(newValue));
     if(!volP->GetOffsetSegmentedDecayPipes()) volP->SetOffsetSegmentedDecayPipes(true);
     std::cerr<<"  SetDecayPipeSegment1_XOffset: "<< newValue <<std::endl;
   }
   if (command == fDecayPipeSegment1_YOffset) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     volP->SetDecayPipeSegment1_YOffset(cmdWD->GetNewDoubleValue(newValue));
     if(!volP->GetOffsetSegmentedDecayPipes()) volP->SetOffsetSegmentedDecayPipes(true);
     std::cerr<<"  SetDecayPipeSegment1_YOffset: "<< newValue <<std::endl;
   }
   if (command == fDecayPipeSegment2_XOffset) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     volP->SetDecayPipeSegment2_XOffset(cmdWD->GetNewDoubleValue(newValue));
     if(!volP->GetOffsetSegmentedDecayPipes()) volP->SetOffsetSegmentedDecayPipes(true);
     std::cerr<<"  SetDecayPipeSegment2_XOffset: "<< newValue <<std::endl;
   }
   if (command == fDecayPipeSegment2_YOffset) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     volP->SetDecayPipeSegment2_YOffset(cmdWD->GetNewDoubleValue(newValue));
     if(!volP->GetOffsetSegmentedDecayPipes()) volP->SetOffsetSegmentedDecayPipes(true);
     std::cerr<<"  SetDecayPipeSegment2_YOffset: "<< newValue <<std::endl;
   }
   if (command == fDecayPipeSegment3_XOffset) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     volP->SetDecayPipeSegment3_XOffset(cmdWD->GetNewDoubleValue(newValue));
     if(!volP->GetOffsetSegmentedDecayPipes()) volP->SetOffsetSegmentedDecayPipes(true);
     std::cerr<<"  SetDecayPipeSegment3_XOffset: "<< newValue <<std::endl;
   }
   if (command == fDecayPipeSegment3_YOffset) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     volP->SetDecayPipeSegment3_YOffset(cmdWD->GetNewDoubleValue(newValue));
     if(!volP->GetOffsetSegmentedDecayPipes()) volP->SetOffsetSegmentedDecayPipes(true);
     std::cerr<<"  SetDecayPipeSegment3_YOffset: "<< newValue <<std::endl;
   }
   // Added Elliptical and Segmented Decay Pipe options to here -Pierce Weathelry 20210720
   // Sudeshna Ganguly added Decay Pipe Geo. B-field, Horn Tracking Planes from here 07/2020
   if (command == fApplyDecayPipeMagneticField) {
     G4UIcmdWithABool* cmdWD = dynamic_cast<G4UIcmdWithABool*> (command);
     volP->SetApplyDecayPipeMagneticField(cmdWD->GetNewBoolValue(newValue));
     std::cerr<<"  SetApplyDecayPipeMagneticField: "<< newValue <<std::endl;
   }
   if (command == fDecayPipeMagneticFieldScale) {
     G4UIcmdWithADouble* cmdWD = dynamic_cast<G4UIcmdWithADouble*> (command);
     volP->SetDecayPipeMagneticFieldScale(cmdWD->GetNewDoubleValue(newValue));
     std::cerr<<"  SetDecayPipeMagneticFieldScale: "<< newValue <<std::endl;
   }

   // Added by Sudeshna Ganguly & updated by -Pierce Weatherly 20211004
   if (command == fUsePreTargetTrackingPlane) {
     G4UIcmdWithABool* cmdWD = dynamic_cast<G4UIcmdWithABool*>(command);
     volP->SetUsePreTargetTrackingPlane(cmdWD->GetNewBoolValue(newValue));
     std::cerr<<" SetUsePreTargetTrackingPlane: "<< newValue<<std::endl;
   }
   if (command == fIncludeProtonBeamInPreTargetTracking) {
     G4UIcmdWithABool* cmdWD = dynamic_cast<G4UIcmdWithABool*>(command);
     volP->SetIncludeProtonBeamInPreTargetTracking(cmdWD->GetNewBoolValue(newValue));
     std::cerr<<" SetIncludeProtonBeamInPreTargetTracking: "<< newValue<<std::endl;
   }
   if (command == fUseHorn1TrackingPlane) {
     G4UIcmdWithABool* cmdWD = dynamic_cast<G4UIcmdWithABool*>(command);
     volP->SetUseHorn1TrackingPlane(cmdWD->GetNewBoolValue(newValue));
     std::cerr<<" SetUseHorn1TrackingPlane: "<< newValue<<std::endl;
   }
   if (command == fUseHorn2TrackingPlane) {
     G4UIcmdWithABool* cmdWD = dynamic_cast<G4UIcmdWithABool*>(command);
     volP->SetUseHorn2TrackingPlane(cmdWD->GetNewBoolValue(newValue));
     std::cerr<<" SetUseHorn2TrackingPlane: "<< newValue<<std::endl;
   }
   if (command == fUseHorn3TrackingPlane) {
     G4UIcmdWithABool* cmdWD = dynamic_cast<G4UIcmdWithABool*>(command);
     volP->SetUseHorn3TrackingPlane(cmdWD->GetNewBoolValue(newValue));
     std::cerr<<" SetUseHorn3TrackingPlane: "<< newValue<<std::endl;
   }   
   if (command == fUseDecayPipeTrackingPlane) {
     G4UIcmdWithABool* cmdWD = dynamic_cast<G4UIcmdWithABool*>(command);
     volP->SetUseDecayPipeTrackingPlane(cmdWD->GetNewBoolValue(newValue));
     std::cerr<<" SetUseDecayPipeTrackingPlane: "<< newValue<<std::endl;
   }   
   if (command == fUseHaDeSTrackingPlane) {
     G4UIcmdWithABool* cmdWD = dynamic_cast<G4UIcmdWithABool*>(command);
     volP->SetUseHaDeSTrackingPlane(cmdWD->GetNewBoolValue(newValue));
     std::cerr<<" SetUseHaDeSTrackingPlane: "<< newValue<<std::endl;
   }   
   // Distance commands for tracking planes
   if (command == fDistanceTrkPlanePreTarget) {
     G4UIcmdWithADouble* cmdWD = dynamic_cast<G4UIcmdWithADouble*> (command);
     volP->SetDistanceTrkPlanePreTarget(cmdWD->GetNewDoubleValue(newValue));
     std::cerr<<"  SetDistanceTrkPlanePreTarget: "<< newValue <<std::endl;
   }
   if (command == fDistanceTrkPlane1) {
     G4UIcmdWithADouble* cmdWD = dynamic_cast<G4UIcmdWithADouble*> (command);
     volP->SetDistanceTrkPlane1(cmdWD->GetNewDoubleValue(newValue));
     std::cerr<<"  SetDistanceTrkPlane1: "<< newValue <<std::endl;
   }
   if (command == fDistanceTrkPlane2) {
     G4UIcmdWithADouble* cmdWD = dynamic_cast<G4UIcmdWithADouble*> (command);
     volP->SetDistanceTrkPlane2(cmdWD->GetNewDoubleValue(newValue));
     std::cerr<<"  SetDistanceTrkPlane2: "<< newValue <<std::endl;
   }
   if (command == fDistanceTrkPlane3) {
     G4UIcmdWithADouble* cmdWD = dynamic_cast<G4UIcmdWithADouble*> (command);
     volP->SetDistanceTrkPlane3(cmdWD->GetNewDoubleValue(newValue));
     std::cerr<<"  SetDistanceTrkPlane3: "<< newValue <<std::endl;
   }
   if (command == fDistanceTrkPlaneDecayPipe) {
     G4UIcmdWithADouble* cmdWD = dynamic_cast<G4UIcmdWithADouble*> (command);
     volP->SetDistanceTrkPlaneDecayPipe(cmdWD->GetNewDoubleValue(newValue));
     std::cerr<<"  SetDistanceTrkPlaneDecayPipe: "<< newValue <<std::endl;
   }
   // Sudeshna Ganguly added to here 07/2020, 20211004 -Pierce Weatherly
   if (command == fHorn1Length) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     G4Exception("LBNEPlacementMessenger::SetNewValue ", " ", FatalErrorInArgument,
           " Obsolete data card, use Horn1LongRescale instead ");
     volP->SetHorn1Length(cmdWD->GetNewDoubleValue(newValue));
   }
    
   if (command == fTargetSLengthGraphite) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     std::cerr << " Extending the target to L = " << cmdWD->GetNewDoubleValue(newValue) << std::endl;
     volP->SetTargetSLengthGraphite(cmdWD->GetNewDoubleValue(newValue));
     volP->SetSimpleTargetLength(cmdWD->GetNewDoubleValue(newValue)); // Used only if Simple target used.
     volP->SetMultiSphereTargetLength(cmdWD->GetNewDoubleValue(newValue));//Quynh. real target.(4). should i delete the above line?
     if (fUse1p2MWSmallTgt) volP->SegmentTargetSmallTgt();
     else volP->SegmentTarget();
   }
   if (command == fTargetFinWidth) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     volP->SetTargetFinWidth(cmdWD->GetNewDoubleValue(newValue));
     volP->SegmentTarget();
   }
   if (command == fTargetNumFinsWithWings) {
     G4UIcmdWithAnInteger* cmdWD = dynamic_cast<G4UIcmdWithAnInteger*> (command);
     volP->SetTargetNumFinsWithWings(static_cast<unsigned int>(cmdWD->GetNewIntValue(newValue)));
   }
   if (command == fTargetDensity) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     volP->SetTargetDensity(cmdWD->GetNewDoubleValue(newValue));
   }
   if (command == fTargetBerylCapThickness) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     std::cout << " !!! You have chosen a unusual thickness for the target He tube cap " 
              << newValue << " \n  .... Please check that the volume don't overlap in the listing..  " << std::endl;
     volP->SetTargetBerylDownstrWindowThick(cmdWD->GetNewDoubleValue(newValue));
   }
   if (command == fTargetMaterial) {
     std::cout << " !!! You have chosen to use " << newValue << " as target material " << std::endl;
     volP->SetTargetMaterialName(newValue);
   }
   if (command == fPlugMaterial) {
     std::cout << " !!! You have chosen to use " << newValue << " as 2n target (or plug) material " << std::endl;
     volP->SetPlugMaterial(newValue);
   }
   if (command == fTargetLengthIntoHorn) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     std::cout << " !!! You have chosen the seemingly confusing way to define the length of the target which \n "
               << " the horn.  This command should be deprecated. Please use TargetLengthOutsideHorn " << std::endl;     
     volP->SetTargetLengthIntoHorn(cmdWD->GetNewDoubleValue(newValue));
     volP->SegmentTarget();
   }
   if (command == fTargetLengthOutsideHorn) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     volP->SetTargetLengthOutsideHorn(cmdWD->GetNewDoubleValue(newValue) );
     /*
     ** Obsolete, August - Sept 2014. Assume from now on 
     double valueL = volP->GetTargetSLengthGraphite(); //
     const double lengthReturnFlow = 25.3*CLHEP::mm; //  empirically set.. Needs improvement. Must use variable in VolumePlacements. 
           volP->SetTargetLengthOutsideHorn(cmdWD->GetNewDoubleValue(newValue) );
     double valIH =  valueL - cmdWD->GetNewDoubleValue(newValue) + lengthReturnFlow;
     // Not sure what to do for the multiSphere target. Need more info about the extra space for return 
     // flow of Helium.  Also, study precedence of data cards!!!! P.L., August 2014. 
     if (valIH <  -2*CLHEP::mm) {
       if (!volP->GetUse1p2MW()) {
          std::ostringstream mStrStr;
          mStrStr << " The target is completely retracted from Horn1. We assume a \"Nova-like\" configuration. \n " 
	           << " However, the 700 kW target is selected. Unsupported for now.... Fatal ";
          G4String mStr(mStrStr.str());
          G4Exception("LBNEVolumePlacements::Create", " ", FatalErrorInArgument, mStr.c_str()); 
          
       } else {
         if (volP->GetHorn1MotherIsPolycone()) { // Hopefully obsolete. 
           std::cout << " The target is completely retracted from Horn1. We assume a \"Nova-like\" configuration. \n " 
	           << "  ........ valIH " << valIH << " target Length " << valueL << std::endl;
           volP->SetTargetLengthOutsideHorn(cmdWD->GetNewDoubleValue(newValue) );
	   volP->SetUsePseudoNova(true);
	 } else { 
	   volP->SetUsePseudoNova(false); // We no longer use this option, it stays false 
	 } 	   
       } 
     }
     else if ((!volP->GetHorn1MotherIsPolycone()) && (valIH <  (lengthReturnFlow + 5.0*CLHEP::mm)) && ( valIH > -2.0*CLHEP::mm)) {
          std::ostringstream mStrStr;
          mStrStr << " The target is almost completely retracted from Horn1. " <<
	          " The Upstream/Downstream arbitrary split cuts into the target end.  " 
	           << " Unsupported for now.... Fatal ";
          G4String mStr(mStrStr.str());
          G4Exception("LBNEVolumePlacements::Create", " ", FatalErrorInArgument, mStr.c_str());
     }          
//     volP->SetTargetLengthIntoHorn(valIH);
     // to have the first fin target at coord 0.3mm, to follow the convention. 
//     volP->SegmentTarget();
*/
   }
//Quynh, August 2014. 
   if (command == fUseMultiSphereTarget) {
     G4UIcmdWithABool* cmdB = dynamic_cast<G4UIcmdWithABool*> (command);
     volP->SetUseMultiSphereTarget(cmdB->GetNewBoolValue(newValue.c_str()));
     G4String aNameM("Beryllium");
     volP->SetTargetMaterialName(aNameM);
     volP->AdaptForMultiSphereTarget();
   }
   if (command == fUseSimpleTargetBox) {
     G4UIcmdWithABool* cmdB = dynamic_cast<G4UIcmdWithABool*> (command);
     volP->SetUseSimpleTargetBox(cmdB->GetNewBoolValue(newValue.c_str()));
     volP->SegmentTarget(); // To update the much simplified target... 
   }
    if (command == fRemoveTargetAlltogether) {
     G4UIcmdWithABool* cmdB = dynamic_cast<G4UIcmdWithABool*> (command);
     volP->SetRemoveTargetAlltogether(cmdB->GetNewBoolValue(newValue.c_str()));
   }
  
   
   if (command == fUseSimpleTargetCylinder) {
     G4UIcmdWithABool* cmdB = dynamic_cast<G4UIcmdWithABool*> (command);
     volP->SetUseSimpleTargetCylinder(cmdB->GetNewBoolValue(newValue.c_str()));
     volP->SegmentTarget(); // To update the much simplified target... 
   }
   if (command == fSimpleTargetRadius) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     if (!volP->GetUseSimpleTargetCylinder()) {
       std::cout << " !!! You are channging the radius of the simple cylindrical target, \n, but the " <<  
        " NUMI-style target is still installed. Consider using first the GUI command UseSimpleCylindricalTarget \n";
     } else {
       std::cerr << " Setting new target radius to " << cmdWD->GetNewDoubleValue(newValue) << std::endl;
     } 
     volP->SetSimpleTargetRadius(cmdWD->GetNewDoubleValue(newValue)); 
     volP->SegmentTarget(); // To update the much simplified target... 
   }
   if (command == fSimpleTargetLength) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     if (!volP->GetUseSimpleTargetCylinder()) {
       std::cout << " !!! You are channging the length of the simple cylindrical target, \n, but the " <<  
        " NUMI-style target is still installed. Consider using first the GUI command UseSimpleCylindricalTarget \n";
     } else {
       std::cerr << " Setting new targetlength to " << cmdWD->GetNewDoubleValue(newValue) << std::endl;
     } 
     volP->SetSimpleTargetLength(cmdWD->GetNewDoubleValue(newValue)); 
     volP->SegmentTarget(); // To update the much simplified target... 
   }
   if (command == fNumTargetZBins) {
       // For setting the number of target z bins for LBNFTargetZBinProcess
       G4UIcmdWithAnInteger* cmdWD = dynamic_cast<G4UIcmdWithAnInteger*>(command);
       const int N = cmdWD->GetNewIntValue(newValue);
       volP->SetNumTargetZBins(N);
   }
   if (command == fMultiSphereTargetRadius) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     if (!volP->GetUseMultiSphereTarget()) {
       std::cout << " !!! You are channging the radius of the multi sphere target, \n, but the " <<  
        " NUMI-style target is still installed. Consider using first the GUI command UseMultiSphereTarget \n";
     } else {
       std::cerr << " Setting new target sphere radii to " << cmdWD->GetNewDoubleValue(newValue) << std::endl;
     } 
     volP->SetMultiSphereTargetRadius(cmdWD->GetNewDoubleValue(newValue)); 
     volP->AdaptForMultiSphereTarget();
   }
   if (command == fSimpleTargetWidth) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     if (!volP->GetUseSimpleTargetBox()) {
       std::cout << " !!! You are channging the width of the simple box-like target, \n, but the " <<  
        " NUMI-style target is still installed. Consider using first the GUI command UseSimpleBoxTarget \n";
     } 
     volP->SetSimpleTargetWidth(cmdWD->GetNewDoubleValue(newValue)); 
     volP->SegmentTarget(); // To update the much simplified target... 
   }
   if (command == fSimpleTargetHeight) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     if (!volP->GetUseSimpleTargetBox()) {
       std::cout << " !!! You are channging the height of the simple box-like target, \n, but the " <<  
        " NUMI-style target is still installed. Consider using first the GUI command UseSimpleBoxTarget \n";
     } 
     volP->SetSimpleTargetHeight(cmdWD->GetNewDoubleValue(newValue)); 
     volP->SegmentTarget(); // To update the much simplified target... 
   }
   
   if (command == fHorn1InnerCondMat) {
    std::cout << " You are now using non-standard material " << newValue 
              << " for the Horn1 Inner Conductor material " << std::endl;
    volP->SetHorn1InnerConductorMaterial(newValue);
   }
   if (command == fHorn1AllCondMat) {
    std::cout << " You are now using non-standard material " << newValue 
              << " for all of the Horn1 Conductors (inner, outer, I/O transition.. " << std::endl;
    volP->SetHorn1InnerConductorMaterial(newValue);
    volP->SetHorn1AllConductorMaterial(newValue);
   }
   if (command == fHorn1RadialSafetyMargin ) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     const double val =   cmdWD->GetNewDoubleValue(newValue);    
     std::cout << " You are changing the safety margin in the minimum distance between \n";
     std::cout << " the downstream tip of the target and Horn1 inner conductor, from \n"; 
     std::cout << " the default of 2.5 mm down to " << val << std::endl;
     if (val < 0.) {
      G4Exception("LBNEPlacementMessenger::SetNewValue ", " ", FatalErrorInArgument,
           " The value the Horn radial safet margin can not be nergative ");
     }      
     volP->SetHorn1RadialSafetyMargin(val);
   }
   if (command == fHorn1RadiusBigEnough ) {
     G4UIcmdWithABool* cmdWD = dynamic_cast<G4UIcmdWithABool*> (command);
     const bool val =   cmdWD->GetNewBoolValue(newValue);    
     std::cout << " The inner conductor radius will be set large enough to accomodate \n";
     std::cout << " the Helium filled Target container vessel, up the ! 1 m. into the horn1.  \n"; 
     std::cout << " The default is false  " << val << std::endl;
     volP->SetHorn1RadiusBigEnough(val);
   }
   
   if (command == fHorn1StartRVertIOC) {
       G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*>(command);
       double val = cmdWD->GetNewDoubleValue(newValue);
       std::cout<<"Setting Horn1StartRVertIOC to "<<val<<std::endl;
       volP->SetHorn1StartRVertIOC(val);
   }

   if (command == fHorn1ICdz) {
       G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*>(command);
       double val = cmdWD->GetNewDoubleValue(newValue);
       std::cout<<"Setting Horn1ICdz to "<<val<<std::endl;
       volP->SetHorn1ICdz(val);
   }

   if (command == fHorn1UseUpCone) {
       G4UIcmdWithABool* cmdWB = dynamic_cast<G4UIcmdWithABool*>(command);
       const bool val = cmdWB->GetNewBoolValue(newValue);
       std::cout<<"Setting Horn1UseUpCone to "<<(int)val<<std::endl;
       volP->SetHorn1UseUpCone(val);
   }

   if (command == fHorn1RadialRescale) {
     G4UIcmdWithADouble* cmdWD = dynamic_cast<G4UIcmdWithADouble*> (command);
     volP->SetHorn1RadialRescale(cmdWD->GetNewDoubleValue(newValue));
     volP->RescaleHorn1Radially();
   }
   if (command == fHorn1LongRescale) {
     G4UIcmdWithADouble* cmdWD = dynamic_cast<G4UIcmdWithADouble*> (command);
     volP->SetHorn1LongRescale(cmdWD->GetNewDoubleValue(newValue));
     volP->RescaleHorn1Lengthwise();
   }
   if (command == fHorn2RadialRescale) {
     G4UIcmdWithADouble* cmdWD = dynamic_cast<G4UIcmdWithADouble*> (command);
     volP->SetHorn2RadialRescale(cmdWD->GetNewDoubleValue(newValue));
     volP->RescaleHorn2Radially();
   }
   if (command == fHorn2RadialRescaleCst) {
     G4UIcmdWithADouble* cmdWD = dynamic_cast<G4UIcmdWithADouble*> (command);
     volP->SetHorn2RadialRescaleCst(cmdWD->GetNewDoubleValue(newValue));
     volP->ShiftHorn2Radially();
   }
   if (command == fHorn2LongRescale) {
     G4UIcmdWithADouble* cmdWD = dynamic_cast<G4UIcmdWithADouble*> (command);
     volP->SetHorn2LongRescale(cmdWD->GetNewDoubleValue(newValue));
     volP->RescaleHorn2Lengthwise();
   }
   if (command == fHorn2InnerCondMat) {
    std::cout << " You are now using non-standard material " << newValue 
              << " for the Horn2 Inner Conductor material " << std::endl;
    volP->SetHorn2InnerConductorMaterial(newValue);
   }
   if (command == fHorn2AllCondMat) {
    std::cout << " You are now using non-standard material " << newValue 
              << " for all of the Horn2 Conductor material " << std::endl;
    volP->SetHorn2InnerConductorMaterial(newValue);
    volP->SetHorn2AllConductorMaterial(newValue);
   }
   if (command == fHorn2LongPosition) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     volP->SetHorn2LongPosition(cmdWD->GetNewDoubleValue(newValue));
   }
   if (command == fUseMarsTargetHorns) {
     volP->SetUseMarsTargetHorns(newValue);
   }

   if (command == fMarsTargetHornsGDMLFilename) {
          volP->SetMarsTargetHornsGDMLFilename(newValue);
   }
   if (command == fAbsorberGDMLFilename) {
          volP->SetAbsorberGDMLFilename(newValue);
   }
   if (command == fLengthOfRockDownstr) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     volP->SetLengthOfRockDownstreamAlcove(cmdWD->GetNewDoubleValue(newValue));
   }
   if (command == fInstallShield) {
     G4UIcmdWithABool* cmdB = dynamic_cast<G4UIcmdWithABool*> (command);
     volP->SetDoInstallShield(cmdB->GetNewBoolValue(newValue.c_str()));
   }
   if (command == fConstructPlug) {
     G4UIcmdWithABool* cmdB = dynamic_cast<G4UIcmdWithABool*> (command);
     volP->SetConstructPlug(cmdB->GetNewBoolValue(newValue.c_str()));
   }
   if (command == fConstructPlugInHorn1) {
     G4UIcmdWithABool* cmdB = dynamic_cast<G4UIcmdWithABool*> (command);
     volP->SetConstructPlugInHorn1(cmdB->GetNewBoolValue(newValue.c_str()));
   }
   if (command == fPlugLength) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     volP->SetPlugLength(cmdWD->GetNewDoubleValue(newValue));
   }
   // 1.2 MW options. 
   if (command == fUse1p2MW) {
      G4UIcmdWithABool* cmdB = dynamic_cast<G4UIcmdWithABool*> (command);
      volP->SetUse1p2MW(cmdB->GetNewBoolValue(newValue.c_str()));
      std::cout << " You are now using the 1.2 MW design, new version, Nov. 2016 " << std::endl;
      std::cout << " Adapted from J. Hylen by Cory Crowley, Nov. 2016. " << std::endl;
      std::cout << " See also option Use1p2MWSmallTgt, circa Feb 2014  " << std::endl;
      if (volP->GetUse1p2MW()) {
          volP->adaptTargetFor1p2MW();
	  volP->SegmentTarget();
      }
   }
   
   if (command == fUseRALTGTv1) {
   G4UIcmdWithABool* cmdB = dynamic_cast<G4UIcmdWithABool*> (command);
   volP->SetUseRALTGTv1(cmdB->GetNewBoolValue(newValue.c_str()));
   std::cout << " You are now using the Rutherford accelerator laboratory design, first version, circa May 2017 " << std::endl;
      if (volP->GetUseRALTGTv1()) {
          volP->adaptRALTGTv1();
//	  volP->SegmentRALTGTv1();
      }
   }
   
   if (command == fDoubleRALTgt) {
       G4UIcmdWithABool* cmdB = dynamic_cast<G4UIcmdWithABool*> (command);
       volP->SetDoubleRALTgt(cmdB->GetNewBoolValue(newValue.c_str()));
       if (volP->GetDoubleRALTgt()) {std::cout << "Enabling double RAL target" << std::endl;}
   }      
   
   if (command == fUseCantileverTarget) {

       G4UIcmdWithABool* cmdB = dynamic_cast<G4UIcmdWithABool*> (command);
       volP->SetUseCantileverTarget(cmdB->GetNewBoolValue(newValue.c_str()));
       if (volP->GetUseCantileverTarget()) {

	   std::cout << "Using the RAL cantilever target with conic upstream support, He cooling & bafflet" <<std::endl;
	   // We must have the upstream horn A cone
	   volP->SetHorn1UseUpCone(true);
	   // 14 cm tangent radius point, 40 cm cone length
	   volP->SetHorn1StartRVertIOC(140.0*CLHEP::mm);
	   volP->SetHorn1ICdz(400.0*CLHEP::mm);
	   
	   // Length = 1.5 m, radius = 8 mm, starting at MCZero
	   volP->SetRALSimpleTargetLength(1500.0*CLHEP::mm);
	   volP->SetRALTargetRadius(8.0*CLHEP::mm);

           // Use 3 solid Ti fins to support the flow divider to the outer container
           //volP->SetUseCantileverFins(true);
           //volP->SetNumberCantileverFins(3);
           //volP->SetCantileverFinHoleFrac(0.0);

	   // Use spacers not fins to support the flow divider to the outer container
	   volP->SetUseCantileverFins(false);

	   // Target outer container thickness
	   volP->SetTargetContainerUSThick(3.0*CLHEP::mm);
	   volP->SetTargetContainerMidThick(1.0*CLHEP::mm);
	   volP->SetTargetContainerDSThick(1.0*CLHEP::mm);

	   // dz gaps between the target core graphite sections
	   volP->SetTargetLengthGap(1.0*CLHEP::mm);

	   // Make sure the downstream support is disabled
	   volP->SetInstallDownstTargetSupport(false);

       }
       
   }

   if (command == fUseCantileverFins) {
       G4UIcmdWithABool* cmdB = dynamic_cast<G4UIcmdWithABool*> (command);
       const bool useFins = cmdB->GetNewBoolValue(newValue);
       volP->SetUseCantileverFins(useFins);
       if (useFins) {
	   volP->SetNumberCantileverFins(3);
	   volP->SetCantileverFinHoleFrac(0.0);
       } else {
	   volP->SetNumberCantileverFins(0);
       }
   }

   if (command == fNumCantileverFins) {
       G4UIcmdWithAnInteger* cmdWD = dynamic_cast<G4UIcmdWithAnInteger*>(command);
       const int NFins = cmdWD->GetNewIntValue(newValue);
       volP->SetNumberCantileverFins(NFins);
       if (NFins > 0) {
	   volP->SetUseCantileverFins(true);
       } else {
	   volP->SetUseCantileverFins(false);
       }
   }

   if (command == fCantileverFinHoleFrac) {
       G4UIcmdWithADouble* cmdWD = dynamic_cast<G4UIcmdWithADouble*>(command);
       double frac = cmdWD->GetNewDoubleValue(newValue);
       if (frac > 1.0) {
	   frac = 1.0;
       } else if (frac < 0.0) {
	   frac = 0.0;
       }       
       volP->SetCantileverFinHoleFrac(frac);
   }

   if (command == fTargetContainerUSThick) {
       G4UIcmdWithADouble* cmdWD = dynamic_cast<G4UIcmdWithADouble*>(command);
       double thickness = cmdWD->GetNewDoubleValue(newValue);
       std::cout << "Target container upstream thickness set to " << thickness << " mm" << std::endl;
       volP->SetTargetContainerUSThick(thickness);
   }

   if (command == fTargetContainerMidThick) {
       G4UIcmdWithADouble* cmdWD = dynamic_cast<G4UIcmdWithADouble*>(command);
       double thickness = cmdWD->GetNewDoubleValue(newValue);
       std::cout << "Target container middle thickness set to " << thickness << " mm" << std::endl;
       volP->SetTargetContainerMidThick(thickness);
   }

   if (command == fTargetContainerDSThick) {
       G4UIcmdWithADouble* cmdWD = dynamic_cast<G4UIcmdWithADouble*>(command);
       double thickness = cmdWD->GetNewDoubleValue(newValue);
       std::cout << "Target container downstream thickness set to " << thickness << " mm" << std::endl;
       volP->SetTargetContainerDSThick(thickness);
   }

   if (command == fTargetLengthGap) {
       G4UIcmdWithADouble* cmdWD = dynamic_cast<G4UIcmdWithADouble*>(command);
       double dz = cmdWD->GetNewDoubleValue(newValue);
       std::cout << "Target core gap length " << dz << " mm" << std::endl;
       if (dz < 0.0) {
	   std::cout << "Warning: setting negative length gap to 0.0 mm" << std::endl;
	   dz = 0.0;
       }
       volP->SetTargetLengthGap(dz);
   }

   if (command == fUse1p2MWSmallTgt) {
      G4UIcmdWithABool* cmdB = dynamic_cast<G4UIcmdWithABool*> (command);
      volP->SetUse1p2MWSmallTgt(cmdB->GetNewBoolValue(newValue.c_str()));
      std::cout << " You are now using the 1.2 MW design, first version, circa Feb 2014 " << std::endl;
      if (volP->GetUse1p2MWSmallTgt()) {
          volP->adaptTargetFor1p2MWSmallTgt();
	  volP->SegmentTargetSmallTgt();
      }
   }
   if (command == fUseRoundedTargetFins) {
      G4UIcmdWithABool* cmdB = dynamic_cast<G4UIcmdWithABool*> (command);
      volP->SetUseRoundedTargetFins(cmdB->GetNewBoolValue(newValue.c_str()));
      if (cmdB->GetNewBoolValue(newValue.c_str())) 
          std::cout << " You are now using the Rounded fins target, at it should be  " << std::endl;
      else std::cout << " You are now using thestraight edge fins for the target, " << std::endl << 
                         "  .... you should probably reduce the fins width a few % (1p2MW default thickness) " << std::endl;  
   }
   if (command == fPlugOuterRadius) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     volP->SetPlugOuterRadius(cmdWD->GetNewDoubleValue(newValue));
   }
   if (command == fPlugInnerRadius) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     volP->SetPlugInnerRadius(cmdWD->GetNewDoubleValue(newValue));
   }
   if (command == fPlugZPosition) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     volP->SetPlugZPosition(cmdWD->GetNewDoubleValue(newValue));
   }
   //
   // September 2014: Install the custom Horn1 Polycone. 
   //
   if (command == fUseHorn1Polycone) {
     G4UIcmdWithABool* cmdWD = dynamic_cast<G4UIcmdWithABool*> (command);
     volP->SetUseHorn1Polycone(cmdWD->GetNewBoolValue(newValue));
   }
   if (command == fUseHorn1PolyNumInnerPts) {
     G4UIcmdWithAnInteger* cmdWD = dynamic_cast<G4UIcmdWithAnInteger*> (command);
     volP->SetUseHorn1PolyNumInnerPts(cmdWD->GetNewIntValue(newValue));
     // August 2015:  Also update the new set of paramters... 
     volP->SetUseHornsPolyNumInnerPts(1, cmdWD->GetNewIntValue(newValue));
   }
   if (command == fHorn1PolyOuterRadius) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     volP->SetHorn1PolyOuterRadius(cmdWD->GetNewDoubleValue(newValue));
     volP->SetHornsPolyOuterRadius(1, cmdWD->GetNewDoubleValue(newValue));
   }
   for (size_t kCmd=0; kCmd != fHorn1PolyListRinThickZVects.size(); kCmd++) { 
     if (command == fHorn1PolyListRinThickZVects[kCmd]) {
       G4UIcmdWith3VectorAndUnit* cmdWD = dynamic_cast<G4UIcmdWith3VectorAndUnit*> (command);
       G4ThreeVector v = cmdWD->GetNew3VectorValue(newValue);
       volP->SetHorn1PolyInnerThreeVect(kCmd, v);
       volP->SetHornsPolyInnerThreeVect(1, kCmd, v);
       break;
     }
  }
  //
  // August 2015.. 
  //
  if (command == fUseNumberOfHornsPoly) {
    G4UIcmdWithAnInteger* cmdWD = dynamic_cast<G4UIcmdWithAnInteger*> (command);
    const int nn = cmdWD->GetNewIntValue(newValue);
    std::cout << " You are now using the optimized horns. Number of them requested  " << nn << std::endl;
    volP->SetTargetLengthOutsideHorn(0.);
    volP->SetNumberOfHornsPolycone(nn); // Backward compatibility with Optimization effort, during 2016 
    volP->SetUse1p2MW(true);
    volP->SetUse1p2MWSmallTgt(false);
    volP->adaptTargetFor1p2MW();
    volP->SegmentTarget();
    if (nn > 0) volP->SetHornsPolyZStartPos(1, 0.*CLHEP::mm);
    volP->SetTargetLengthOutsideHorn(0.);
  }
  //
  // October 2015.. John LoSecco, P.L. 
  //
  if (command == fSetPolyconeHornParabolic) {
    G4UIcmdWithAnInteger* cmdWD = dynamic_cast<G4UIcmdWithAnInteger*> (command);
    const int nn = cmdWD->GetNewIntValue(newValue);
    if ((nn < 1) || (nn > 5)) {
      G4Exception("LBNEPlacementMessenger::SetNewValue ", " ", FatalErrorInArgument,
           " SetPolyconeHornParabolic, valid argument between 1 and 5  ");
    }      
    volP->SetPolyconeHornParabolic(static_cast<size_t>(nn), true);
    if (nn == 1) volP->SetPolyconeHorn1Parabolic(true);
  }
  if (command == fUseHorn2PolyNumInnerPts) {
     G4UIcmdWithAnInteger* cmdWD = dynamic_cast<G4UIcmdWithAnInteger*> (command);
     volP->SetUseHornsPolyNumInnerPts(2, cmdWD->GetNewIntValue(newValue));
   }
   if (command == fHorn2PolyOuterRadius) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     volP->SetHornsPolyOuterRadius(2, cmdWD->GetNewDoubleValue(newValue));
   }
   for (size_t kCmd=0; kCmd != fHorn2PolyListRinThickZVects.size(); kCmd++) { 
     if (command == fHorn2PolyListRinThickZVects[kCmd]) {
       G4UIcmdWith3VectorAndUnit* cmdWD = dynamic_cast<G4UIcmdWith3VectorAndUnit*> (command);
       G4ThreeVector v = cmdWD->GetNew3VectorValue(newValue);
       volP->SetHornsPolyInnerThreeVect(2, kCmd, v);
       break;
     }
  }
   if (command == fHorn2PolyZStartPos) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     volP->SetHornsPolyZStartPos(2, cmdWD->GetNewDoubleValue(newValue));
   }
  // 
  // Repeat for Horns 3, 4, 5. 
  //
  if (command == fUseHorn3PolyNumInnerPts) {
     G4UIcmdWithAnInteger* cmdWD = dynamic_cast<G4UIcmdWithAnInteger*> (command);
     volP->SetUseHornsPolyNumInnerPts(3, cmdWD->GetNewIntValue(newValue));
   }
   if (command == fHorn3PolyOuterRadius) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     volP->SetHornsPolyOuterRadius(3, cmdWD->GetNewDoubleValue(newValue));
   }
   for (size_t kCmd=0; kCmd != fHorn3PolyListRinThickZVects.size(); kCmd++) { 
     if (command == fHorn3PolyListRinThickZVects[kCmd]) {
       G4UIcmdWith3VectorAndUnit* cmdWD = dynamic_cast<G4UIcmdWith3VectorAndUnit*> (command);
       G4ThreeVector v = cmdWD->GetNew3VectorValue(newValue);
       volP->SetHornsPolyInnerThreeVect(3, kCmd, v);
       break;
     }
  }
   if (command == fHorn3PolyZStartPos) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     volP->SetHornsPolyZStartPos(3, cmdWD->GetNewDoubleValue(newValue));
   }
   if (command == fUseHorn4PolyNumInnerPts) {
     G4UIcmdWithAnInteger* cmdWD = dynamic_cast<G4UIcmdWithAnInteger*> (command);
     volP->SetUseHornsPolyNumInnerPts(4, cmdWD->GetNewIntValue(newValue));
   }
   if (command == fHorn4PolyOuterRadius) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     volP->SetHornsPolyOuterRadius(4, cmdWD->GetNewDoubleValue(newValue));
   }
   for (size_t kCmd=0; kCmd != fHorn4PolyListRinThickZVects.size(); kCmd++) { 
     if (command == fHorn4PolyListRinThickZVects[kCmd]) {
       G4UIcmdWith3VectorAndUnit* cmdWD = dynamic_cast<G4UIcmdWith3VectorAndUnit*> (command);
       G4ThreeVector v = cmdWD->GetNew3VectorValue(newValue);
       volP->SetHornsPolyInnerThreeVect(4, kCmd, v);
       break;
     }
  }
   if (command == fHorn4PolyZStartPos) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     volP->SetHornsPolyZStartPos(4, cmdWD->GetNewDoubleValue(newValue));
   }
  if (command == fUseHorn5PolyNumInnerPts) {
     G4UIcmdWithAnInteger* cmdWD = dynamic_cast<G4UIcmdWithAnInteger*> (command);
     volP->SetUseHornsPolyNumInnerPts(5, cmdWD->GetNewIntValue(newValue));
   }
   if (command == fHorn5PolyOuterRadius) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     volP->SetHornsPolyOuterRadius(5, cmdWD->GetNewDoubleValue(newValue));
   }
   for (size_t kCmd=0; kCmd != fHorn5PolyListRinThickZVects.size(); kCmd++) { 
     if (command == fHorn5PolyListRinThickZVects[kCmd]) {
       G4UIcmdWith3VectorAndUnit* cmdWD = dynamic_cast<G4UIcmdWith3VectorAndUnit*> (command);
       G4ThreeVector v = cmdWD->GetNew3VectorValue(newValue);
       volP->SetHornsPolyInnerThreeVect(5, kCmd, v);
       break;
     }
  }
   if (command == fHorn5PolyZStartPos) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     volP->SetHornsPolyZStartPos(5, cmdWD->GetNewDoubleValue(newValue));
   }
  //
  // With a caveat: we may not have the room for decay pipe snout, so we remove it..  
  //
   if (command == fRemoveDecayPipeSnout) {
     G4UIcmdWithABool* cmdWD = dynamic_cast<G4UIcmdWithABool*> (command);
     volP->SetRemoveDecayPipeSnout(cmdWD->GetNewBoolValue(newValue));
   }
   //
   // Milind Wire in the decay pipe.. 
   //if (command == fRadiusMilindWire) {
   //G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
   //volP->SetRadiusMilindWire(cmdWD->GetNewDoubleValue(newValue));
   //}
    if (command == fCurrentMilindWire) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     volP->SetCurrentMilindWire(cmdWD->GetNewDoubleValue(newValue));
   }
 
   if (command == fWriteGDMLFile) {
     G4UIcmdWithABool* cmdWD = dynamic_cast<G4UIcmdWithABool*> (command);
     volP->SetWriteGDMLFile(cmdWD->GetNewBoolValue(newValue));
   }

   // John Back, March 2016: target module (e.g. SAT) options
   if (command == fUseTargetModule) {
       G4UIcmdWithABool* cmdB = dynamic_cast<G4UIcmdWithABool*> (command);
       volP->SetUseTargetModule(cmdB->GetNewBoolValue(newValue.c_str()));
       // Also initialise the fTargetLengthOutsideExtra to zero for now to ensure
       // no overlapping volumes for any Horn arrangement
       volP->SetTargetLengthOutsideExtra(0.0);
   }

   if (command == fUseTarget2Module) {
       G4UIcmdWithABool* cmdB = dynamic_cast<G4UIcmdWithABool*> (command);
       volP->SetUseTarget2Module(cmdB->GetNewBoolValue(newValue.c_str()));
   }

   if (command == fTargetModuleType) {
       G4UIcmdWithAnInteger* cmdB = dynamic_cast<G4UIcmdWithAnInteger*> (command);
       volP->SetTargetModuleType(cmdB->GetNewIntValue(newValue.c_str()));
   }

   if (command == fTarget2ModuleType) {
       G4UIcmdWithAnInteger* cmdB = dynamic_cast<G4UIcmdWithAnInteger*> (command);
       volP->SetTarget2ModuleType(cmdB->GetNewIntValue(newValue.c_str()));
   }

   if (command == fTarget2Material) {
     std::cout << " !!! You have chosen to use " << newValue << " as the 2nd target material " << std::endl;
     volP->SetTarget2MaterialName(newValue);
   }

   if (command == fTargetRadius) {
       G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
       if (!volP->GetUseTargetModule()) {
	   std::cerr << " !!! You are changing target object radius for the target module, \n, but the " <<  
	       " NUMI-style target is still installed. Consider using first the GUI command UseTargetModule. \n";
       } else {
	   std::cout << " Setting new target module object radius to " << cmdWD->GetNewDoubleValue(newValue) << std::endl;
       } 
       volP->SetTargetRadius(cmdWD->GetNewDoubleValue(newValue)); 

   }

   if (command == fTarget2Radius) {
       G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
       if (!volP->GetUseTarget2Module()) {
	   std::cerr << " !!! You are changing target object radius for the 2nd target module, \n, but the " <<  
	       " NUMI-style target is still installed. Consider using first the GUI command UseTarget2Module. \n";
       } else {
	   std::cout << " Setting new 2nd target module object radius to " << cmdWD->GetNewDoubleValue(newValue) << std::endl;
       } 
       volP->SetTarget2Radius(cmdWD->GetNewDoubleValue(newValue));

   }

   if (command == fTargetLength) {
       G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
       if (!volP->GetUseTargetModule()) {
	   std::cerr << " !!! You are changing the total length of the target module (object), \n, but the " <<  
	       " NUMI-style target is still installed. Consider using first the GUI command UseTargetModule. \n";
       } else {
	   std::cout << " Setting new target module object length to " << cmdWD->GetNewDoubleValue(newValue) << std::endl;
       } 
       volP->SetTargetLength(cmdWD->GetNewDoubleValue(newValue));

   }

   if (command == fTarget2Length) {
       G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
       if (!volP->GetUseTarget2Module()) {
	   std::cerr << " !!! You are changing the total length of the 2nd target module (object), \n, but the " <<  
	       " NUMI-style target is still installed. Consider using first the GUI command UseTarget2Module. \n";
       } else {
	   std::cout << " Setting new 2nd target module object length to " << cmdWD->GetNewDoubleValue(newValue) << std::endl;
       } 
       volP->SetTarget2Length(cmdWD->GetNewDoubleValue(newValue));

   }

   if (command == fTargetNLambda) {
       G4UIcmdWithADouble* cmdWD = dynamic_cast<G4UIcmdWithADouble*> (command);
       if (!volP->GetUseTargetModule()) {
	   std::cerr << " !!! You are specifying the number of interaction lengths for the target module (object), \n, but the " <<  
	       " NUMI-style target is still installed. Consider using first the GUI command UseTargetModule. \n";
       } else {
	   std::cout << " Setting number of interaction lengths to " << cmdWD->GetNewDoubleValue(newValue) << std::endl;
       } 
       volP->SetTargetNLambda(cmdWD->GetNewDoubleValue(newValue));

   }

   if (command == fTarget2NLambda) {
       G4UIcmdWithADouble* cmdWD = dynamic_cast<G4UIcmdWithADouble*> (command);
       if (!volP->GetUseTarget2Module()) {
	   std::cerr << " !!! You are specifying the number of interaction lengths for the 2nd target module (object), \n, but the " <<  
	       " NUMI-style target is still installed. Consider using first the GUI command UseTarget2Module. \n";
       } else {
	   std::cout << " Setting number of interaction lengths for 2nd module to " << cmdWD->GetNewDoubleValue(newValue) << std::endl;
       } 
       volP->SetTarget2NLambda(cmdWD->GetNewDoubleValue(newValue));

   }

   if (command == fTargetFracOutHornL) {
       G4UIcmdWithADouble* cmdWD = dynamic_cast<G4UIcmdWithADouble*> (command);
       if (!volP->GetUseTargetModule()) {
	   std::cerr << " !!! You are specifying the length fraction of the target module outside Horn1, \n, but the " <<  
	       " NUMI-style target is still installed. Consider using first the GUI command UseTargetModule. \n";
       } else {
	   std::cout << " Setting new length fraction of target module outside Horn1 to " << cmdWD->GetNewDoubleValue(newValue) << std::endl;
       } 
       volP->SetTargetFracOutHornL(cmdWD->GetNewDoubleValue(newValue));

   }

   if (command == fTargetLengthOutsideExtra) {
       G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
       std::cout << " Setting new TargetLengthOutsideExtra shift to " << cmdWD->GetNewDoubleValue(newValue) << std::endl;
       volP->SetTargetLengthOutsideExtra(cmdWD->GetNewDoubleValue(newValue));

   }

   if (command == fHorn3InnerCondMat) {
    std::cout << " You are now using non-standard material " << newValue 
              << " for the Horn3 (HornC)  Inner Conductor material " << std::endl;
    volP->SetHorn3InnerConductorMaterial(newValue);
   }
   if (command == fHorn3AllCondMat) {
    std::cout << " You are now using non-standard material " << newValue 
              << " for all of the Horn3 Conductor material " << std::endl;
    volP->SetHorn3InnerConductorMaterial(newValue);
    volP->SetHorn3AllConductorMaterial(newValue);
   }
   if (command == fUseLBNFOptimConceptDesignHornA ) {
     if (volP->GetNumberOfHornsPolycone() < 1) {
       std::string msg0(
        " You haven't defined the number of Polycone Horns. \n");
       msg0 += std::string(
       " Please use the infamous data card /LBNE/det/NumberOfHornsPolycone prior to set the horn style \n");
       std::cerr << msg0 << std::endl; 
       G4Exception("LBNEPlacementMessenger::SetNewValue ", " ", FatalErrorInArgument, msg0.c_str());
     }
     G4UIcmdWithABool* cmdWD = dynamic_cast<G4UIcmdWithABool*> (command);
     const bool val =   cmdWD->GetNewBoolValue(newValue);    
     if (val) std::cout << " We are using the LBNF, optimized, Conceptual Design F.Y. 2016, for Horn A  \n";
     if (!val) { 
        std::cout << " We are NOT using the LBNF, optimized, Conceptual Design F.Y. 2016, for Horn A  \n";
        std::cout << " Other data cards must be used to defined Horn1  \n";
	return;
     }
     	
//     volP->adaptTargetFor1p2MW();
//       volP->configureTargetForConceptHornARev2();  Now called from the above.
//     volP->SegmentTarget();
// The above is already done while defining the number of Polycone horns.. 
// 
     volP->SetUseLBNFOptimConceptDesignHornA(val);
     volP->PreparePolyconForConceptHornA();	
    
     
// This is now alsways called, but we allow for an eventual re-definition of the target fin width. 
//
     
   }

   if (command == fUseLBNFOptimConceptDesignHornB ) {
     if (volP->GetNumberOfHornsPolycone() < 2) {
       std::string msg0(
        " The number of Polycone Horns is less than 2.. I am confused....  \n");
       msg0 += std::string(
       " Please use the infamous data card /LBNE/det/NumberOfHornsPolycone prior to set the horn style \n");
       std::cerr << msg0 << std::endl; 
       G4Exception("LBNEPlacementMessenger::SetNewValue ", " ", FatalErrorInArgument, msg0.c_str());
     }
     G4UIcmdWithABool* cmdWD = dynamic_cast<G4UIcmdWithABool*> (command);
     const bool val =   cmdWD->GetNewBoolValue(newValue);    
     if (val) std::cout << " We are using the LBNF, optimized, Conceptual Design F.Y. 2016, for Horn B  \n";
     if (!val) { 
        std::cout << " We are NOT using the LBNF, optimized, Conceptual Design F.Y. 2016, for Horn B  \n";
        std::cout << " Other data cards must be used to defined Horn2  \n";
	return;
     }
     // Version Rev 2, November 22 2016. Drawing NX9 F10071359 
     volP->SetUseLBNFOptimConceptDesignHornB(val);
     volP->PreparePolyconForConceptHornB();	
    
   }
   if (command == fUseLBNFOptimConceptDesignHornC ) {
     if (volP->GetNumberOfHornsPolycone() < 3) {
       std::string msg0(
        " The number of Polycone Horns is less than 3.. I am confused....  \n");
       msg0 += std::string(
       " Please use the infamous data card /LBNE/det/NumberOfHornsPolycone prior to set the horn style \n");
       std::cerr << msg0 << std::endl; 
       G4Exception("LBNEPlacementMessenger::SetNewValue ", " ", FatalErrorInArgument, msg0.c_str());
     }
     G4UIcmdWithABool* cmdWD = dynamic_cast<G4UIcmdWithABool*> (command);
     const bool val =   cmdWD->GetNewBoolValue(newValue);    
     if (val) std::cout << " We are using the LBNF, optimized, Conceptual Design F.Y. 2016, for Horn C  \n";
     if (!val) { 
        std::cout << " We are NOT using the LBNF, optimized, Conceptual Design F.Y. 2016, for Horn C  \n";
        std::cout << " Other data cards must be used to defined Horn3  \n";
	return;
     }
     // Define with some level of detail, as this is used in computing the magnetic field. 
     // Node one for Horn B, but we will get back to it at some point... 
     //
     volP->SetUseLBNFOptimConceptDesignHornC(val);
     volP->PreparePolyconForConceptHornC();	
   }
   if (command == fInstallBaffle ) {
     G4UIcmdWithABool* cmdWD = dynamic_cast<G4UIcmdWithABool*> (command);
     const bool val =   cmdWD->GetNewBoolValue(newValue);    
     volP->SetInstallBaffle(val);
   }
   if (command == fRemoveRALBafflet ) {
     G4UIcmdWithABool* cmdWD = dynamic_cast<G4UIcmdWithABool*> (command);
     const bool val =   cmdWD->GetNewBoolValue(newValue);    
     volP->SetRemoveRALBafflet(val);
   }
   if (command == fRALSimpleTargetLength) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     volP->SetRALSimpleTargetLength(cmdWD->GetNewDoubleValue(newValue));
   }
   if (command == fRALTargetRadius) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*> (command);
     volP->SetRALTargetRadius(cmdWD->GetNewDoubleValue(newValue));
   }

   if (command == fInstallRALShortTarget ) {
     G4UIcmdWithABool* cmdWD = dynamic_cast<G4UIcmdWithABool*> (command);
     const bool val =   cmdWD->GetNewBoolValue(newValue);    
     volP->SetInstallRALShortTarget(val);
     // Set default length as 1.5 m. For a different length, say 1.2 m, call
     // "/LBNE/det/RALSimpleTargetLength 1200.0 mm" *after* using "/LBNE/det/InstallRALShortTarget True"
     if (val) {volP->SetRALSimpleTargetLength(1500.0*CLHEP::mm);}
   }
   if (command == fInstallUpstreamHorizontalTarget ) {
     G4UIcmdWithABool* cmdWD = dynamic_cast<G4UIcmdWithABool*> (command);
     const bool val =   cmdWD->GetNewBoolValue(newValue);    
     volP->SetInstallUpstreamHorizontalTarget(val);
   }
   if (command == fInstallDownstTargetSupport ) {
     G4UIcmdWithABool* cmdWD = dynamic_cast<G4UIcmdWithABool*> (command);
     const bool val =   cmdWD->GetNewBoolValue(newValue);    
     volP->SetInstallDownstTargetSupport(val);
   }
   
   if (command == fUseConceptDesignOptimEngineered ) {
     G4UIcmdWithABool* cmdWD = dynamic_cast<G4UIcmdWithABool*> (command);
     const bool val =   cmdWD->GetNewBoolValue(newValue);    
     if (val) {       
       volP->SetUse1p2MW(true);
       volP->SetUse1p2MWSmallTgt(false);
       volP->SetNumberOfHornsPolycone(3);
       volP->adaptTargetFor1p2MW();
//       volP->configureTargetForConceptHornARev2();  Now called from the above.
       volP->SegmentTarget();
       volP->SetHornsPolyZStartPos(1, 0.0*CLHEP::mm);
       volP->SetHornsPolyZStartPos(2, 2957.0*CLHEP::mm); // 2956.51		<< When and why did this change? 2020 Beam Focusing Uncertainties uses 2956.51 mm, since /LBNE/det/UseConceptDesignOptimEngineered true
       volP->SetHornsPolyZStartPos(3, 17477.0*CLHEP::mm); // 17806.949		<< When and why did this change? 2020 Beam Focusing Uncertainties uses 17806.949 mm 		-Pierce Weatherly
       volP->SetUseLBNFOptimConceptDesignHornA(true);
       volP->PreparePolyconForConceptHornA();	
       volP->SetUseLBNFOptimConceptDesignHornB(true);
       volP->PreparePolyconForConceptHornB();	
       volP->SetUseLBNFOptimConceptDesignHornC(true);
       volP->PreparePolyconForConceptHornC();	     
       volP->SetTargetLengthOutsideHorn(0.);
     }
   }

   if (command == fUseStandardEngHornDesign) {
     // March 2020: Horn A with conic upstream conductor, standardized Horn B & C shapes,
     // with RAL cylindrical cantilevered graphite target (updated Sept 2020)
     G4UIcmdWithABool* cmdWD = dynamic_cast<G4UIcmdWithABool*>(command);
     const bool val = cmdWD->GetNewBoolValue(newValue);    
     if (val) {

       volP->SetNumberOfHornsPolycone(3);
       volP->SetHornsPolyZStartPos(1, 0.0*CLHEP::mm);
       volP->SetHornsPolyZStartPos(2, 2957.0*CLHEP::mm);
       volP->SetHornsPolyZStartPos(3, 17477.0*CLHEP::mm);

       volP->SetUseLBNFOptimConceptDesignHornA(true);
       volP->PreparePolyconForConceptHornA();
       // Use upstream conic conductor shape
       volP->SetHorn1UseUpCone(true);
       // 13.15 cm tangent radius point, 40 cm cone length
       volP->SetHorn1StartRVertIOC(131.5*CLHEP::mm);
       volP->SetHorn1ICdz(400.0*CLHEP::mm);

       // Use most of the code for the optimized engineered horn designs but
       // apply changes to the equalization volumes, striplines and update other dimensions
       volP->SetUseLBNFOptimConceptDesignHornB(true);
       volP->SetUseStandardEngHornB(true);
       volP->PreparePolyconForConceptHornB();
       // Enable stripline volumes and field; can be turned off via macro commands
       volP->SetUseStandardHornBStriplines(true);
       volP->SetUseHornBStriplineField(true);

       volP->SetUseLBNFOptimConceptDesignHornC(true);
       volP->SetUseStandardEngHornC(true);
       volP->PreparePolyconForConceptHornC();
       // Enable stripline volumes and field; can be turned off via macro commands
       volP->SetUseStandardHornCStriplines(true);
       volP->SetUseHornCStriplineField(true);

       // Disable the old baffle geometry, which gets placed in LBNEDetectorConstruction
       // even if there is no target at all, and replace it with the new bafflet.
       // The UpstreamTargetAssembly is also always created, but we make this very small
       // in size (5 mm) so that it doesn't overlap with the bafflet (in LBNEVolumePlacements);
       // this is also done for the previous RAL target designs (fUseRALTGTv1 = true)
       volP->SetInstallBaffle(false);

       // Cantilevered target with bafflet (Sept 2020)
       volP->SetUseCantileverTarget(true);

       // Target length = 1.5 m, radius = 8 mm, starting at MCZero
       volP->SetRALSimpleTargetLength(1500.0*CLHEP::mm);
       volP->SetRALTargetRadius(8.0*CLHEP::mm);

       // Use 3 solid Ti fins to support the flow divider to the outer container
       //volP->SetUseCantileverFins(true);
       //volP->SetNumberCantileverFins(3);
       //volP->SetCantileverFinHoleFrac(0.0);

       // Use spacers not fins to support the flow divider to the outer container
       volP->SetUseCantileverFins(false);

       // Target outer container thickness
       volP->SetTargetContainerUSThick(3.0*CLHEP::mm);
       volP->SetTargetContainerMidThick(1.0*CLHEP::mm);
       volP->SetTargetContainerDSThick(1.0*CLHEP::mm);

       // Small dz gaps between the target core graphite sections
       volP->SetTargetLengthGap(1.0*CLHEP::mm);

       // Make sure the downstream support is disabled
       volP->SetInstallDownstTargetSupport(false);
       
     }
   }

   if (command == fUseStandardEngHornB) {
     G4UIcmdWithABool* cmdWD = dynamic_cast<G4UIcmdWithABool*>(command);
     const bool val = cmdWD->GetNewBoolValue(newValue);
     volP->SetUseStandardEngHornB(val);
     if (val) {volP->PreparePolyconForConceptHornB();}
   }

   if (command == fUseStandardEngHornC) {
     G4UIcmdWithABool* cmdWD = dynamic_cast<G4UIcmdWithABool*>(command);
     const bool val = cmdWD->GetNewBoolValue(newValue);
     volP->SetUseStandardEngHornC(val);
     if (val) {volP->PreparePolyconForConceptHornC();}
   }

   if (command == fUseStandardHornBStriplines) {
     G4UIcmdWithABool* cmdWD = dynamic_cast<G4UIcmdWithABool*>(command);
     const bool val = cmdWD->GetNewBoolValue(newValue);
     volP->SetUseStandardHornBStriplines(val);
   }

   if (command == fUseHornBStriplineField) {
     G4UIcmdWithABool* cmdWD = dynamic_cast<G4UIcmdWithABool*>(command);
     const bool val = cmdWD->GetNewBoolValue(newValue);
     volP->SetUseHornBStriplineField(val);
   }

   if (command == fUseStandardHornCStriplines) {
     G4UIcmdWithABool* cmdWD = dynamic_cast<G4UIcmdWithABool*>(command);
     const bool val = cmdWD->GetNewBoolValue(newValue);
     volP->SetUseStandardHornCStriplines(val);
   }

   if (command == fUseHornCStriplineField) {
     G4UIcmdWithABool* cmdWD = dynamic_cast<G4UIcmdWithABool*>(command);
     const bool val = cmdWD->GetNewBoolValue(newValue);
     volP->SetUseHornCStriplineField(val);
   }

   if (command == fDumpMagFields) {
     G4UIcmdWithABool* cmdWD = dynamic_cast<G4UIcmdWithABool*>(command);
     const bool val = cmdWD->GetNewBoolValue(newValue);
     volP->SetDumpMagFields(val);
   }

   if (command == fHornBOCInRad) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*>(command);
     volP->SetHornBOCInRad(cmdWD->GetNewDoubleValue(newValue));
   }

   if (command == fHornCOCInRad) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*>(command);
     volP->SetHornCOCInRad(cmdWD->GetNewDoubleValue(newValue));
   }

   if (command == fHornBOCLength) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*>(command);
     volP->SetHornBOCLength(cmdWD->GetNewDoubleValue(newValue));
   }

   if (command == fHornCOCLength) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*>(command);
     volP->SetHornCOCLength(cmdWD->GetNewDoubleValue(newValue));
   }

   if (command == fHornBFocalZPos) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*>(command);
     // Distance offset from LBNEVolumePlacements::PreparePolyconForConceptHornB()
     const double distUpstreamToBeginIC = 242.25*CLHEP::mm;
     const double val = cmdWD->GetNewDoubleValue(newValue);
     const double zPos = val - 0.5*distUpstreamToBeginIC;
     volP->SetHornsPolyZStartPos(2, zPos);
   }

   if (command == fHornCFocalZPos) {
     G4UIcmdWithADoubleAndUnit* cmdWD = dynamic_cast<G4UIcmdWithADoubleAndUnit*>(command);
     // Distance offset from LBNEVolumePlacements::PreparePolyconForConceptHornC()
     const double distUpstrCurrEQToBeginIC = (926.0 + 0.025)*CLHEP::mm;
     const double val = cmdWD->GetNewDoubleValue(newValue);
     const double zPos = val - distUpstrCurrEQToBeginIC + 0.5*131.254*CLHEP::mm;
     volP->SetHornsPolyZStartPos(3, zPos);
   }

   if (command == fUseCDR2015Optimized ) {
     G4UIcmdWithABool* cmdWD = dynamic_cast<G4UIcmdWithABool*> (command);
     const bool val =   cmdWD->GetNewBoolValue(newValue);
     volP->SetUseCDR2015Optimized(val);    
     volP->SetUse1p2MWSmallTgt(true);
     volP->adaptTargetFor1p2MWSmallTgt();
   }
   

}
