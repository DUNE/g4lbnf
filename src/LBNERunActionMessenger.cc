//----------------------------------------------------------------------
// $Id
//----------------------------------------------------------------------

#include "LBNERunActionMessenger.hh"
#include "LBNERunAction.hh"
#include "G4UIdirectory.hh"
#include "G4UIcmdWithAnInteger.hh"
#include "G4UIcmdWithADoubleAndUnit.hh"
#include "G4UIcmdWithADouble.hh"
#include "G4UIcmdWithAString.hh"
#include "G4UIcmdWithABool.hh"
#include "G4UIcmdWithoutParameter.hh"
#include "G4ios.hh"
#include "globals.hh"
#include "Randomize.hh"
#include "LBNERunManager.hh"

LBNERunActionMessenger::LBNERunActionMessenger(LBNERunAction* RA)
  :runAction (RA)
{
//  LBNEData=LBNEDataInput::GetLBNEDataInput();

  //
  //LBNE/rndm
  //
  RndmDir = new G4UIdirectory("/LBNE/rndm/");
  RndmDir->SetGuidance("Rndm status control.");
  
  readRndmCmd = new G4UIcmdWithAString("/LBNE/rndm/read",this);
  readRndmCmd->SetGuidance("get rndm status from an external file.");
  readRndmCmd->SetParameterName("fileName",true);
  readRndmCmd->SetDefaultValue ("");
  readRndmCmd->AvailableForStates(G4State_PreInit,G4State_Idle);  

  showRndmCmd = new G4UIcmdWithoutParameter("/LBNE/rndm/show",this);
  showRndmCmd->SetGuidance("show rndm status.");
  showRndmCmd->AvailableForStates(G4State_PreInit,G4State_Idle);

  setRndmSeedCmd = new G4UIcmdWithAnInteger("/LBNE/rndm/setRndmSeed",this);
  setRndmSeedCmd->SetGuidance("set rndm seed.");
  setRndmSeedCmd->SetParameterName("rndmSeed",true);
  setRndmSeedCmd->SetDefaultValue (0);
  setRndmSeedCmd->AvailableForStates(G4State_PreInit,G4State_Idle);
  //
  //LBNE/run
  //
  LBNERunDir = new G4UIdirectory("/LBNE/run/");
  LBNERunDir->SetGuidance("LBNE run management");


  PhysicsListName = new G4UIcmdWithAString("/LBNE/run/PhysicsList",this);
  PhysicsListName->SetGuidance("set The physics List (QGSP_BERT, FTFP_BERT, etc ");
  PhysicsListName->SetParameterName("PhysicsList",true);
  PhysicsListName->AvailableForStates(G4State_Idle);
  
  //Data Card to enable and disable the Tracking plane outputs Amit Bashyal

  //---- PreTarget tracking plane for backscatter & BeWires	20210827 --Pierce Weatherly	  // PreTarget added later, same functionality as  CreateTrkPlanePreTargetOutput  
  TrackingPlanePreTargetOutput = new G4UIcmdWithABool("/LBNE/run/TrackingPlanePreTargetoutput",this);
  TrackingPlanePreTargetOutput->SetGuidance("Create Tracking Plane for PreTarget, i.e. for target backscatter & Be Wires upstream of the target & bafflet (& HornA)");
  TrackingPlanePreTargetOutput->SetParameterName("TrackingPlanePreTargetOutput",true);
  TrackingPlanePreTargetOutput->SetDefaultValue(false);
  TrackingPlanePreTargetOutput->AvailableForStates(G4State_PreInit,G4State_Idle);

  
  //---- Horn 1/A Tracking Plane	Same functionality as CreateTrkPlaneH1Output
  TrackingPlaneHorn1Output = new G4UIcmdWithABool("/LBNE/run/TrackingPlaneHorn1output",this);
  TrackingPlaneHorn1Output->SetGuidance("set the tracking plane output on and off ");
  TrackingPlaneHorn1Output->SetParameterName("TrackingPlaneHorn1output",true);
  TrackingPlaneHorn1Output->SetDefaultValue (false);
  TrackingPlaneHorn1Output->AvailableForStates(G4State_PreInit,G4State_Idle);
  
  //---- Horn 2/B Tracking Plane	Same functionality as CreateTrkPlaneH2Output
  TrackingPlaneHorn2Output = new G4UIcmdWithABool("/LBNE/run/TrackingPlaneHorn2output",this);
  TrackingPlaneHorn2Output->SetGuidance("set the tracking plane output on and off ");
  TrackingPlaneHorn2Output->SetParameterName("TrackingPlaneHorn2output",true);
  TrackingPlaneHorn2Output->SetDefaultValue (false);
  TrackingPlaneHorn2Output->AvailableForStates(G4State_PreInit,G4State_Idle);

  //---- Horn 3/C Tracking Plane	Same functionality as CreateTrkPlaneH3Output
  TrackingPlaneHorn3Output = new G4UIcmdWithABool("/LBNE/run/TrackingPlaneHorn3output",this);
  TrackingPlaneHorn3Output->SetGuidance("set the tracking plane output on and off ");
  TrackingPlaneHorn3Output->SetParameterName("TrackingPlaneHorn3output",true);
  TrackingPlaneHorn3Output->SetDefaultValue (false);
  TrackingPlaneHorn3Output->AvailableForStates(G4State_PreInit,G4State_Idle);  

  //---- Decay Pipe Tracking Plane	Same functionality as CreateTrkPlaneDPOutput
  TrackingPlaneDecayPipeOutput = new G4UIcmdWithABool("/LBNE/run/TrackingPlaneDecayPipeoutput",this);
  TrackingPlaneDecayPipeOutput->SetGuidance("set the tracking plane output on and off ");
  TrackingPlaneDecayPipeOutput->SetParameterName("TrackingPlaneDecayPipeoutput",true);
  TrackingPlaneDecayPipeOutput->SetDefaultValue (false);
  TrackingPlaneDecayPipeOutput->AvailableForStates(G4State_PreInit,G4State_Idle);

  //---- HaDeS Hadron Monitor tracking plane	20210803 -Pierce Weatherly	  // HaDeS added later, same functionality as  CreateTrkPlaneHaDeSOutput  
  TrackingPlaneHaDeSOutput = new G4UIcmdWithABool("/LBNE/run/TrackingPlaneHaDeSoutput",this);
  TrackingPlaneHaDeSOutput->SetGuidance("Create Tracking Plane for HaDeS hadron monitor output");
  TrackingPlaneHaDeSOutput->SetParameterName("TrackingPlaneHaDeSOutput",true);
  TrackingPlaneHaDeSOutput->SetDefaultValue(false);
  TrackingPlaneHaDeSOutput->AvailableForStates(G4State_PreInit,G4State_Idle);

  ParticlefromTargetOutput = new G4UIcmdWithABool("/LBNE/run/ParticlefromTargetoutput",this);
  ParticlefromTargetOutput->SetGuidance("set the tracking plane output on and off ");	// Where is this tracking plane??? Or is this for general tracking?
  ParticlefromTargetOutput->SetParameterName("ParticlefromTargetoutput",true);
  ParticlefromTargetOutput->SetDefaultValue (false);
  ParticlefromTargetOutput->AvailableForStates(G4State_Idle);
  
  ParticlefromTargetOutputASCII = new G4UIcmdWithABool("/LBNE/run/ParticlefromTargetoutputASCII",this);
  std::string aGuide("Turn on the tracking cylinder surrounding the target. Done in Stepping Action \n");
  aGuide += std::string(" with G4 Stepper going from TargetUsptreamSimpleCylinder to TargetNoSplitHelium \n");
  ParticlefromTargetOutputASCII->SetGuidance(aGuide.c_str());
  ParticlefromTargetOutputASCII->SetParameterName("ParticlefromTargetoutputASCII",true);
  ParticlefromTargetOutputASCII->SetDefaultValue (false);
  ParticlefromTargetOutputASCII->AvailableForStates(G4State_Idle);
  
  SetSelectionByImportanceWeight = new G4UIcmdWithABool("/LBNE/run/SetSelectionByImportanceWeight",this);
  SetSelectionByImportanceWeight->SetGuidance("Turn off the pion selection by importance weight (driven solely by pion energy \n");
  SetSelectionByImportanceWeight->SetParameterName("SetSelectionByImportanceWeight",true);
  SetSelectionByImportanceWeight->SetDefaultValue (true); // G4numi legacy code , so, to keep tradition, set on. 
  SetSelectionByImportanceWeight->AvailableForStates(G4State_Idle);
  
  SimulationName = new G4UIcmdWithAString("/LBNE/run/Simulation",this);
  SimulationName->SetGuidance("set external (fluka/mars) ntuple file name");
  SimulationName->SetParameterName("Simulation",true);
  SimulationName->AvailableForStates(G4State_PreInit,G4State_Idle);

  InputNtpTreeName = new G4UIcmdWithAString("/LBNE/run/InputNtpTreeName",this);
  InputNtpTreeName->SetGuidance("Set the name of the ROOT Tree in the Input Ntuple");
  InputNtpTreeName->SetParameterName("InputNtpTreeName",true);
  InputNtpTreeName->AvailableForStates(G4State_PreInit,G4State_Idle);

  InputNtpFileName = new G4UIcmdWithAString("/LBNE/run/InputNtpFileName",this);
  InputNtpFileName->SetGuidance("set input (fluka/mars) ntuple file name");
  InputNtpFileName->SetParameterName("extNtupleFileName",true);
  InputNtpFileName->SetDefaultValue (G4String("none"));
  InputNtpFileName->AvailableForStates(G4State_PreInit,G4State_Idle);
  
  setDetectorPositionsFile = new G4UIcmdWithAString("/LBNE/run/DetectorPositionFileName",this);
  setDetectorPositionsFile->SetGuidance("User defined Detector Position file name");
  setDetectorPositionsFile->SetParameterName("DetectorPositionFileName",true);
  setDetectorPositionsFile->SetDefaultValue (G4String(""));
  setDetectorPositionsFile->AvailableForStates(G4State_PreInit,G4State_Idle);


  DebugLevel = new G4UIcmdWithAnInteger("/LBNE/run/DebugLevel",this);
  DebugLevel->SetGuidance("Output some debugging info. Level sets the importance of the information printed.");
  DebugLevel->SetParameterName("DebugLevel",true);
  DebugLevel->SetDefaultValue (RA->GetDebugLevel());
  DebugLevel->AvailableForStates(G4State_PreInit,G4State_Idle);

  setNEvents = new G4UIcmdWithAnInteger("/LBNE/run/NEvents",this);
  setNEvents->SetGuidance("Set the number of Events to process");
  setNEvents->SetParameterName("NEvents",true);
  setNEvents->SetDefaultValue (50000);
  setNEvents->AvailableForStates(G4State_PreInit,G4State_Idle);

  setRunID = new G4UIcmdWithAnInteger("/LBNE/run/setRunID",this);
  setRunID->SetGuidance("set run ID.");
  setRunID->SetParameterName("run ID number",true);
  setRunID->SetDefaultValue (0);
  setRunID->AvailableForStates(G4State_PreInit,G4State_Idle); 

  FlukaNumiTgtShiftCmd = new G4UIcmdWithADoubleAndUnit("/LBNE/run/AddExtraFlukaNumiTargetZShift",this);
  FlukaNumiTgtShiftCmd->SetGuidance("ONLY effects FLUKA05 Numi files. Add an extra shift in z to Fluka05 Numi Target files.");
  FlukaNumiTgtShiftCmd->SetParameterName("Size",false);
  FlukaNumiTgtShiftCmd->SetUnitCategory("Length");
  FlukaNumiTgtShiftCmd->AvailableForStates(G4State_PreInit,G4State_Idle);

  KillTrackingThreshold = new G4UIcmdWithADoubleAndUnit("/LBNE/run/KillTrackingThreshold",this);
  KillTrackingThreshold->SetGuidance("Sets Kill Tracking on or off");
  KillTrackingThreshold->SetParameterName("KillTrackingThreshold",true);
  KillTrackingThreshold->SetDefaultValue(0.050*CLHEP::GeV);
  KillTrackingThreshold->AvailableForStates(G4State_PreInit,G4State_Idle);

  setStepLimit = new G4UIcmdWithADoubleAndUnit("/LBNE/run/setStepLimit",this);
  setStepLimit->SetGuidance("Maximum step size in magnetized horns");
  setStepLimit->SetParameterName("setStepLimit",true);
  setStepLimit->SetDefaultValue(0.0);
  setStepLimit->SetRange("setStepLimit>=0.");
  setStepLimit->SetUnitCategory("Length");
  setStepLimit->AvailableForStates(G4State_PreInit,G4State_Idle);

  
  useNImpWeight = new G4UIcmdWithABool("/LBNE/run/useNImpWeight",this);
  useNImpWeight->SetGuidance("use importance weighting (true/false)");
  useNImpWeight->SetParameterName("NImpWeight",true);
  useNImpWeight->SetDefaultValue (true);
  useNImpWeight->AvailableForStates(G4State_PreInit,G4State_Idle);

  useFlukaInput = new G4UIcmdWithABool("/LBNE/run/useFlukaInput",this);
  useFlukaInput->SetGuidance("use fluka input ntuple");
  useFlukaInput->SetParameterName("useFlukaInput",true);
  useFlukaInput->SetDefaultValue (false);
  useFlukaInput->AvailableForStates(G4State_PreInit,G4State_Idle);

  useMarsInput = new G4UIcmdWithABool("/LBNE/run/useMarsInput",this);
  useMarsInput->SetGuidance("use mars input ntuple");
  useMarsInput->SetParameterName("useMarsInput",true);
  useMarsInput->SetDefaultValue (false);
  useMarsInput->AvailableForStates(G4State_PreInit,G4State_Idle);

  KillTracking=new G4UIcmdWithABool("/LBNE/run/KillTracking",this);
  KillTracking->SetGuidance("Sets Kill Tracking on or off");
  KillTracking->SetParameterName("KillTracking",true);
  KillTracking->SetDefaultValue(true);
  KillTracking->AvailableForStates(G4State_PreInit,G4State_Idle);

  //
  //LBNE/output/
  //
  LBNEOutputDir = new G4UIdirectory("/LBNE/output/");
  LBNEOutputDir->SetGuidance("LBNE output management");

  setNuNtupleFile = new G4UIcmdWithAString("/LBNE/output/OutputNtpFileName",this);
  setNuNtupleFile->SetGuidance("set output ntuple file name");
  setNuNtupleFile->SetParameterName("fileName",true);
  setNuNtupleFile->SetDefaultValue (G4String(""));
  setNuNtupleFile->AvailableForStates(G4State_PreInit,G4State_Idle);

  setASCIIFile = new G4UIcmdWithAString("/LBNE/output/setASCIIFile",this);
  setASCIIFile->SetGuidance("set ASCII file name");
  setASCIIFile->SetParameterName("fileName",true);
  setASCIIFile->SetDefaultValue (G4String(""));
  setASCIIFile->AvailableForStates(G4State_PreInit,G4State_Idle);

  CreateOutput = new G4UIcmdWithABool("/LBNE/output/CreateOutput",this);
  CreateOutput->SetGuidance("Create Output Ntuple (true/false)");
  CreateOutput->SetParameterName("CreateOutput",true);
  CreateOutput->SetDefaultValue(false);
  CreateOutput->AvailableForStates(G4State_PreInit,G4State_Idle);

  CreateDk2NuOutput = new G4UIcmdWithABool("/LBNE/output/CreateDk2NuOutput",this);
  CreateDk2NuOutput->SetGuidance("Create Output Ntuple, full Ancestry list based on Dk2nu package (true/false)");
  CreateDk2NuOutput->SetParameterName("CreateDk2NuOutput",true);
  CreateDk2NuOutput->SetDefaultValue(false);
  CreateDk2NuOutput->AvailableForStates(G4State_PreInit,G4State_Idle);

  setDk2NuNtupleFile = new G4UIcmdWithAString("/LBNE/output/OutputDk2NuFileName",this);
  setDk2NuNtupleFile->SetGuidance("set output ntuple, Dk2Nu (full ancestry) file name");
  setDk2NuNtupleFile->SetParameterName("fileNameDk2Nu",true);
  setDk2NuNtupleFile->SetDefaultValue (G4String(""));
  setDk2NuNtupleFile->AvailableForStates(G4State_PreInit,G4State_Idle);



  //Dk2Nu Output Options

  //20191120 -Pierce Weatherly: Keep the Dk2Nu information pertinent to the flux calculations.
  MinimizeDk2NuOutputKeepingFlux = new G4UIcmdWithABool("/LBNE/output/MinimizeDk2NuOutputKeepingFlux",this);
  MinimizeDk2NuOutputKeepingFlux->SetGuidance("True: Only produce Dk2Nu files with information used to perform Flux calculations.\n");
  MinimizeDk2NuOutputKeepingFlux->SetGuidance("False: This command is ignored.\n");
  MinimizeDk2NuOutputKeepingFlux->SetGuidance("Can be used simultaneously with /LBNE/output/MinimizeDk2NuOutputKeepingNu2Mu which includes info necessary for Nu2Mu calculations, which also needs information necessary for the Flux calculations.\n");
  MinimizeDk2NuOutputKeepingFlux->SetGuidance("Keeps: Decay.\n");
  MinimizeDk2NuOutputKeepingFlux->SetGuidance("Removes: Ancestor, Traj, vint, vdbl, flagbits by setting values to (-9999)\n");
  MinimizeDk2NuOutputKeepingFlux->SetGuidance("Also Removes ppvx, ppvy, ppvz, NuRay, and TgtExit by setting values to (-9999) if /LBNE/output/MinimizeDk2NuOutputKeepingNu2Mu is not set to True\n");
  MinimizeDk2NuOutputKeepingFlux->SetParameterName("MinimizeDk2NuOutputKeepingFlux",true);
  MinimizeDk2NuOutputKeepingFlux->SetDefaultValue(false);
  MinimizeDk2NuOutputKeepingFlux->AvailableForStates(G4State_PreInit,G4State_Idle);

  //20191120 -Pierce Weatherly: Keep the Dk2Nu information pertinent to the Muon Monitor Tracking via Nu2Mu.
  MinimizeDk2NuOutputKeepingNu2Mu = new G4UIcmdWithABool("/LBNE/output/MinimizeDk2NuOutputKeepingNu2Mu",this);
  MinimizeDk2NuOutputKeepingNu2Mu->SetGuidance("True: Only produce Dk2Nu files with information used to perform Nu2Mu calculations.\n");
  MinimizeDk2NuOutputKeepingNu2Mu->SetGuidance("False: This command is ignored.\n");
  MinimizeDk2NuOutputKeepingNu2Mu->SetGuidance("Can be used simultaneously with /LBNE/output/MinimizeDk2NuOutputKeepingFlux which includes info necessary for Flux calculations.\n");
  MinimizeDk2NuOutputKeepingNu2Mu->SetGuidance("Note: Even if /LBNE/output/MinimizeDk2NuOutputKeepingFlux is not declared as true in the macro, it will be treated as such \nif this option is set as true, and the decay structure will be included in the output.\n");
  MinimizeDk2NuOutputKeepingNu2Mu->SetGuidance("Keeps: Decay, ppvx, ppvy, ppvz, NuRay, and TgtExit\n");
  MinimizeDk2NuOutputKeepingNu2Mu->SetGuidance("Removes: Ancestor, Traj, vint, vdbl, flagbits by setting values to (-9999)\n");
  MinimizeDk2NuOutputKeepingNu2Mu->SetParameterName("MinimizeDk2NuOutputKeepingNu2Mu",true);
  MinimizeDk2NuOutputKeepingNu2Mu->SetDefaultValue(false);
  MinimizeDk2NuOutputKeepingNu2Mu->AvailableForStates(G4State_PreInit,G4State_Idle);

  //20211223 -Pierce Weatherly: Keep the Dk2Nu information pertinent to the PPFX (& flux) calculations.
  MinimizeDk2NuOutputKeepingPPFX = new G4UIcmdWithABool("/LBNE/output/MinimizeDk2NuOutputKeepingPPFX",this);
  MinimizeDk2NuOutputKeepingPPFX->SetGuidance("True: Only produce Dk2Nu files with information used to perform PPFX (& flux) calculations.\n");
  MinimizeDk2NuOutputKeepingPPFX->SetGuidance("False: This command is ignored.\n");
  MinimizeDk2NuOutputKeepingPPFX->SetGuidance("Can be used simultaneously with /LBNE/output/MinimizeDk2NuOutputKeepingNu2Mu which includes info necessary for Nu2Mu calculations, which also needs information necessary for the PPFX (& flux) calculations.\n");
  MinimizeDk2NuOutputKeepingPPFX->SetGuidance("Keeps: All Decay, NuRay (wgt & E), and most of TgtExit, & Ancestor info. PPFX info also saved in vdbl & vint.\n");
  MinimizeDk2NuOutputKeepingPPFX->SetGuidance("Removes: Traj, flagbits by setting values to (-9999)\n");
  MinimizeDk2NuOutputKeepingPPFX->SetGuidance("Also Removes ppvx, ppvy, ppvz by setting values to (-9999) if /LBNE/output/MinimizeDk2NuOutputKeepingNu2Mu is not set to True\n");
  MinimizeDk2NuOutputKeepingPPFX->SetParameterName("MinimizeDk2NuOutputKeepingPPFX",true);
  MinimizeDk2NuOutputKeepingPPFX->SetDefaultValue(false);
  MinimizeDk2NuOutputKeepingPPFX->AvailableForStates(G4State_PreInit,G4State_Idle);


  //20191122 -Pierce Weatherly: Add in additional options to selects which structs/objects in Dk2Nu to "turn off" for the output. Only dummy values will be stored in the output, so that additional code doesn't break.
  	// Will Modify MinimizeDk2NuOutputKeepingFlux && MinimizeDk2NuOutputKeepingNu2Mu to use the following options in LBNEAnalysis.cc

        // Remove Decay struct from output by setting to only dummy values
  RemoveFromDk2NuOutputDecay = new G4UIcmdWithABool("/LBNE/output/RemoveFromDk2NuOutputDecay",this);
  RemoveFromDk2NuOutputDecay->SetGuidance("True:\tRemove Decay struct from output by setting to only dummy values (-9999).\n");
  RemoveFromDk2NuOutputDecay->SetGuidance("False:\tRetain Decay struct values in output file.\n");
  RemoveFromDk2NuOutputDecay->SetGuidance("\tIndependent of && Overrides /LBNE/output/MinimizeDk2NuOutputKeepingFlux and/or /LBNE/output/MinimizeDk2NuOutputKeepingNu2Mu options.\n");
  RemoveFromDk2NuOutputDecay->SetParameterName("RemoveFromDk2NuOutputDecay",true);
  RemoveFromDk2NuOutputDecay->SetDefaultValue(false);  // Want this default as false.
  RemoveFromDk2NuOutputDecay->AvailableForStates(G4State_PreInit,G4State_Idle);

        // Remove NuRay struct from output by setting to only dummy values
  RemoveFromDk2NuOutputNuRay = new G4UIcmdWithABool("/LBNE/output/RemoveFromDk2NuOutputNuRay",this);
  RemoveFromDk2NuOutputNuRay->SetGuidance("True:\tRemove NuRay struct from output by setting to only dummy values (-9999).\n");
  RemoveFromDk2NuOutputNuRay->SetGuidance("False:\tRetain NuRay struct values in output file.\n");
  RemoveFromDk2NuOutputNuRay->SetGuidance("\tIndependent of && Overrides /LBNE/output/MinimizeDk2NuOutputKeepingFlux and/or /LBNE/output/MinimizeDk2NuOutputKeepingNu2Mu options.\n");
  RemoveFromDk2NuOutputNuRay->SetParameterName("RemoveFromDk2NuOutputNuRay",true);
  RemoveFromDk2NuOutputNuRay->SetDefaultValue(false);  // Want this default as false.
  RemoveFromDk2NuOutputNuRay->AvailableForStates(G4State_PreInit,G4State_Idle);

	// Remove Ancestor struct from output by setting to only dummy values
  RemoveFromDk2NuOutputAncestor = new G4UIcmdWithABool("/LBNE/output/RemoveFromDk2NuOutputAncestor",this);
  RemoveFromDk2NuOutputAncestor->SetGuidance("True:\tRemove Ancestor struct from output by setting to only dummy values (-9999).\n");
  RemoveFromDk2NuOutputAncestor->SetGuidance("False:\tRetain Ancestor struct values in output file.\n");
  RemoveFromDk2NuOutputAncestor->SetGuidance("\tIndependent of && Overrides /LBNE/output/MinimizeDk2NuOutputKeepingFlux and/or /LBNE/output/MinimizeDk2NuOutputKeepingNu2Mu options.\n");
  RemoveFromDk2NuOutputAncestor->SetParameterName("RemoveFromDk2NuOutputAncestor",true);
  RemoveFromDk2NuOutputAncestor->SetDefaultValue(false);  // Want this default as false.
  RemoveFromDk2NuOutputAncestor->AvailableForStates(G4State_PreInit,G4State_Idle);
  
        // Remove PPVxyz values (ppvx, ppvy, and ppvz variables) from output by setting to only dummy values
  RemoveFromDk2NuOutputPPVxyz = new G4UIcmdWithABool("/LBNE/output/RemoveFromDk2NuOutputPPVxyz",this);
  RemoveFromDk2NuOutputPPVxyz->SetGuidance("True:\tRemove PPVxyz (i.e. ppvx, ppvy, ppvz) from output by setting to only dummy values (-9999).\n");
  RemoveFromDk2NuOutputPPVxyz->SetGuidance("False:\tRetain PPVxyz (i.e. ppvx, ppvy, ppvz) values in output file.\n");
  RemoveFromDk2NuOutputPPVxyz->SetGuidance("\tIndependent of && Overrides /LBNE/output/MinimizeDk2NuOutputKeepingFlux and/or /LBNE/output/MinimizeDk2NuOutputKeepingNu2Mu options.\n");
  RemoveFromDk2NuOutputPPVxyz->SetParameterName("RemoveFromDk2NuOutputPPVxyz",true);
  RemoveFromDk2NuOutputPPVxyz->SetDefaultValue(false);  // Want this default as false.
  RemoveFromDk2NuOutputPPVxyz->AvailableForStates(G4State_PreInit,G4State_Idle);

        // Remove TgtExit struct from output by setting to only dummy values
  RemoveFromDk2NuOutputTgtExit = new G4UIcmdWithABool("/LBNE/output/RemoveFromDk2NuOutputTgtExit",this);
  RemoveFromDk2NuOutputTgtExit->SetGuidance("True:\tRemove TgtExit struct from output by setting to only dummy values (-9999).\n");
  RemoveFromDk2NuOutputTgtExit->SetGuidance("False:\tRetain TgtExit struct values in output file.\n");
  RemoveFromDk2NuOutputTgtExit->SetGuidance("\tIndependent of && Overrides /LBNE/output/MinimizeDk2NuOutputKeepingFlux and/or /LBNE/output/MinimizeDk2NuOutputKeepingNu2Mu options.\n");
  RemoveFromDk2NuOutputTgtExit->SetParameterName("RemoveFromDk2NuOutputTgtExit",true);
  RemoveFromDk2NuOutputTgtExit->SetDefaultValue(false);  // Want this default as false.
  RemoveFromDk2NuOutputTgtExit->AvailableForStates(G4State_PreInit,G4State_Idle);

        // Remove Traj struct from output by setting to only dummy values
  RemoveFromDk2NuOutputTraj = new G4UIcmdWithABool("/LBNE/output/RemoveFromDk2NuOutputTraj",this);
  RemoveFromDk2NuOutputTraj->SetGuidance("True:\tRemove Traj struct from output by setting to only dummy values (-9999).\n");
  RemoveFromDk2NuOutputTraj->SetGuidance("False:\tRetain Traj struct values in output file.\n");
  RemoveFromDk2NuOutputTraj->SetGuidance("\tIndependent of && Overrides /LBNE/output/MinimizeDk2NuOutputKeepingFlux and/or /LBNE/output/MinimizeDk2NuOutputKeepingNu2Mu options.\n");
  RemoveFromDk2NuOutputTraj->SetParameterName("RemoveFromDk2NuOutputTraj",true);
  RemoveFromDk2NuOutputTraj->SetDefaultValue(false);  // Want this default as false.
  RemoveFromDk2NuOutputTraj->AvailableForStates(G4State_PreInit,G4State_Idle);

        // Remove Flagbits struct from output by setting to only dummy values
  RemoveFromDk2NuOutputFlagbits = new G4UIcmdWithABool("/LBNE/output/RemoveFromDk2NuOutputFlagbits",this);
  RemoveFromDk2NuOutputFlagbits->SetGuidance("True:\tRemove Bool Flagbits from output by setting to only dummy values (-9999).\n");
  RemoveFromDk2NuOutputFlagbits->SetGuidance("False:\tRetain Bool Flagbits values in output file.\n");
  RemoveFromDk2NuOutputFlagbits->SetGuidance("\tIndependent of && Overrides /LBNE/output/MinimizeDk2NuOutputKeepingFlux and/or /LBNE/output/MinimizeDk2NuOutputKeepingNu2Mu options.\n");
  RemoveFromDk2NuOutputFlagbits->SetParameterName("RemoveFromDk2NuOutputFlagbits",true);
  RemoveFromDk2NuOutputFlagbits->SetDefaultValue(false);  // Want this default as false.
  RemoveFromDk2NuOutputFlagbits->AvailableForStates(G4State_PreInit,G4State_Idle);

        // Remove Vint struct from output by setting to only dummy values
  RemoveFromDk2NuOutputVint = new G4UIcmdWithABool("/LBNE/output/RemoveFromDk2NuOutputVint",this);
  RemoveFromDk2NuOutputVint->SetGuidance("True:\tRemove Vint Vector from output by setting to only dummy values (-9999).\n");
  RemoveFromDk2NuOutputVint->SetGuidance("False:\tRetain Vint Vector values in output file.\n");
  RemoveFromDk2NuOutputVint->SetGuidance("\tIndependent of && Overrides /LBNE/output/MinimizeDk2NuOutputKeepingFlux and/or /LBNE/output/MinimizeDk2NuOutputKeepingNu2Mu options.\n");
  RemoveFromDk2NuOutputVint->SetParameterName("RemoveFromDk2NuOutputVint",true);
  RemoveFromDk2NuOutputVint->SetDefaultValue(false);  // Want this default as false.
  RemoveFromDk2NuOutputVint->AvailableForStates(G4State_PreInit,G4State_Idle);


        // Remove Vdbl struct from output by setting to only dummy values
  RemoveFromDk2NuOutputVdbl = new G4UIcmdWithABool("/LBNE/output/RemoveFromDk2NuOutputVdbl",this);
  RemoveFromDk2NuOutputVdbl->SetGuidance("True:\tRemove Vdbl Vector from output by setting to only dummy values (-9999).\n");
  RemoveFromDk2NuOutputVdbl->SetGuidance("False:\tRetain Vdbl Vector values in output file.\n");
  RemoveFromDk2NuOutputVdbl->SetGuidance("\tIndependent of && Overrides /LBNE/output/MinimizeDk2NuOutputKeepingFlux and/or /LBNE/output/MinimizeDk2NuOutputKeepingNu2Mu options.\n");
  RemoveFromDk2NuOutputVdbl->SetParameterName("RemoveFromDk2NuOutputVdbl",true);
  RemoveFromDk2NuOutputVdbl->SetDefaultValue(false);  // Want this default as false.
  RemoveFromDk2NuOutputVdbl->AvailableForStates(G4State_PreInit,G4State_Idle);

  //end Dk2Nu

  outputASCIIFile = new G4UIcmdWithABool("/LBNE/output/outputASCIIFile",this);
  outputASCIIFile->SetGuidance("output ASCII file (true/false)");
  outputASCIIFile->SetParameterName("outputASCIIFile",true);
  outputASCIIFile->SetDefaultValue (false);
  outputASCIIFile->AvailableForStates(G4State_PreInit,G4State_Idle);

  //----tracking planes
  CreateTrkPlaneOutput = new G4UIcmdWithABool("/LBNE/output/CreateTrkPlaneOutput",this);
  CreateTrkPlaneOutput->SetGuidance("Create Tracking Plane Output, stores particles passing through test plane (true/false)");
  CreateTrkPlaneOutput->SetParameterName("CreateTrkPlaneOutput",true);
  CreateTrkPlaneOutput->SetDefaultValue(false);
  CreateTrkPlaneOutput->AvailableForStates(G4State_PreInit,G4State_Idle);

  UseRealisticNearDetectorVolume = new G4UIcmdWithABool("/LBNE/output/UseRealisticNearDetectorVolume",this);
  UseRealisticNearDetectorVolume->SetGuidance("Calculate location weights spread over a near detector volume, rather than just at the center of the detector (default)");
  UseRealisticNearDetectorVolume->SetParameterName("UseRealisticNearDetectorVolume",true);
  UseRealisticNearDetectorVolume->SetDefaultValue(false);
  UseRealisticNearDetectorVolume->AvailableForStates(G4State_PreInit,G4State_Idle);


  DoComputeEDepInGraphite = new G4UIcmdWithABool("/LBNE/output/DoComputeEDepInGraphite",this);
  DoComputeEDepInGraphite->SetGuidance("All tracks kept in graphite, compute total energy deposition ");
  DoComputeEDepInGraphite->SetParameterName("DoComputeEDepInGraphite",true);
  DoComputeEDepInGraphite->SetDefaultValue(false);
  DoComputeEDepInGraphite->AvailableForStates(G4State_PreInit,G4State_Idle);

  DoComputeEDepInArgonGasHorns = new G4UIcmdWithABool("/LBNE/output/DoComputeEDepInArgonGasHorns",this);
  DoComputeEDepInArgonGasHorns->SetGuidance("All tracks kept in ArgonGasHorns, target to compute total energy deposition in Argon  ");
  DoComputeEDepInArgonGasHorns->SetParameterName("DoComputeEDepInArgonGasHorns",true);
  DoComputeEDepInArgonGasHorns->SetDefaultValue(false);
  DoComputeEDepInArgonGasHorns->AvailableForStates(G4State_PreInit,G4State_Idle);

  //----sculpted absorber alcove tracking plane
  CreateAlcoveTrackingOutput = new G4UIcmdWithABool("/LBNE/output/CreateAlcoveTrackingOutput",this);
  CreateAlcoveTrackingOutput->SetGuidance("Create Tracking Plane Output, stores particles passing through absorber muon alcove test plane (true/false)");
  CreateAlcoveTrackingOutput->SetParameterName("CreateAlcoveTrackingOutput",true);
  CreateAlcoveTrackingOutput->SetDefaultValue(false);
  CreateAlcoveTrackingOutput->AvailableForStates(G4State_PreInit,G4State_Idle);
 
  //
  // June 2017: MARS dedx comapre 
  DoComputeEDepInHornsMARSCmp = new G4UIcmdWithABool("/LBNE/output/DoComputeEDepInHornsMARSCmp",this);
  DoComputeEDepInHornsMARSCmp->SetGuidance("Tally energy deposition in Horns, to compare with MARS  ");
  DoComputeEDepInHornsMARSCmp->SetParameterName("DoComputeEDepInHornsMARSCmp",true);
  DoComputeEDepInHornsMARSCmp->SetDefaultValue(false);
  DoComputeEDepInHornsMARSCmp->AvailableForStates(G4State_PreInit,G4State_Idle);

  //---- PreTarget tracking plane for backscatter & BeWires	20210827 --Pierce Weatherly
  CreateTrkPlanePreTargetOutput = new G4UIcmdWithABool("/LBNE/output/CreateTrkPlanePreTargetOutput",this);
  CreateTrkPlanePreTargetOutput->SetGuidance("Create Tracking Plane for PreTarget, i.e. for target backscatter & Be Wires upstream of the target & bafflet (& HornA)");
  CreateTrkPlanePreTargetOutput->SetParameterName("CreateTrkPlanePreTargetOutput",true);
  CreateTrkPlanePreTargetOutput->SetDefaultValue(false);
  CreateTrkPlanePreTargetOutput->AvailableForStates(G4State_PreInit,G4State_Idle);

  //----Include incident protons from the beam in the PreTarget tracking plane ttree output for incident beam monitoring purposes 20210929 -Pierce Weatherly
  IncludeProtonBeamInPreTargetTracking = new  G4UIcmdWithABool("/LBNE/output/IncludeProtonBeamInPreTargetTracking",this);
  IncludeProtonBeamInPreTargetTracking->SetGuidance("Include the incident protons from the beam in the PreTarget Tracking Plane TTree output. By default, it they are not tracked.");
  IncludeProtonBeamInPreTargetTracking->SetParameterName("IncludeProtonBeamInPreTargetTracking",true);
  IncludeProtonBeamInPreTargetTracking->SetDefaultValue(false);
  IncludeProtonBeamInPreTargetTracking->AvailableForStates(G4State_PreInit,G4State_Idle);

  //----sculpted Horn1 tracking plane                                                                                                                         
  CreateTrkPlaneH1Output = new G4UIcmdWithABool("/LBNE/output/CreateTrkPlaneH1Output",this);
  CreateTrkPlaneH1Output->SetGuidance("Create Tracking Plane Horn 1 Output");
  CreateTrkPlaneH1Output->SetParameterName("CreateTrkPlaneH1Output",true);
  CreateTrkPlaneH1Output->SetDefaultValue(false);
  CreateTrkPlaneH1Output->AvailableForStates(G4State_PreInit,G4State_Idle);

  //----sculpted Horn2 tracking plane                                                                                                                                  
  CreateTrkPlaneH2Output = new G4UIcmdWithABool("/LBNE/output/CreateTrkPlaneH2Output",this);
  CreateTrkPlaneH2Output->SetGuidance("Create Tracking Plane Horn 2 Output");
  CreateTrkPlaneH2Output->SetParameterName("CreateTrkPlaneH2Output",true);
  CreateTrkPlaneH2Output->SetDefaultValue(false);
  CreateTrkPlaneH2Output->AvailableForStates(G4State_PreInit,G4State_Idle);

  //----sculpted Horn3 tracking plane                                                                                                                                  
  CreateTrkPlaneH3Output = new G4UIcmdWithABool("/LBNE/output/CreateTrkPlaneH3Output",this);
  CreateTrkPlaneH3Output->SetGuidance("Create Tracking Plane Horn 3 Output");
  CreateTrkPlaneH3Output->SetParameterName("CreateTrkPlaneH3Output",true);
  CreateTrkPlaneH3Output->SetDefaultValue(false);
  CreateTrkPlaneH3Output->AvailableForStates(G4State_PreInit,G4State_Idle);

  //----sculpted Deacy piipe tracking plane                                                                                                                                   
  CreateTrkPlaneDPOutput = new G4UIcmdWithABool("/LBNE/output/CreateTrkPlaneDPOutput",this);
  CreateTrkPlaneDPOutput->SetGuidance("Create Tracking Plane for upstream Deacy pipe Output)");
  CreateTrkPlaneDPOutput->SetParameterName("CreateTrkPlaneH1Output",true);
  CreateTrkPlaneDPOutput->SetDefaultValue(false);
  CreateTrkPlaneDPOutput->AvailableForStates(G4State_PreInit,G4State_Idle);

  //---- HaDeS Hadron Monitor tracking plane	20210803 -Pierce Weatherly	was  TrackingPlaneHaDeSOutput 
  CreateTrkPlaneHaDeSOutput = new G4UIcmdWithABool("/LBNE/output/CreateTrkPlaneHaDeSOutput",this);
  CreateTrkPlaneHaDeSOutput->SetGuidance("Create Tracking Plane for HaDeS hadron monitor output");
  CreateTrkPlaneHaDeSOutput->SetParameterName("CreateTrkPlaneHaDeSOutput",true);
  CreateTrkPlaneHaDeSOutput->SetDefaultValue(false);
  CreateTrkPlaneHaDeSOutput->AvailableForStates(G4State_PreInit,G4State_Idle);

}

LBNERunActionMessenger::~LBNERunActionMessenger()
{
   delete         RndmDir;
   delete         readRndmCmd;  
   delete         showRndmCmd;
   delete         setRndmSeedCmd;
   
   
   delete         LBNERunDir;
   delete         PhysicsListName;
   delete         TrackingPlanePreTargetOutput;		// 20210927 --Pierce Weatherly PreTarget Tracking Plane for backscatter & Be Wires
   delete         TrackingPlaneHorn1Output;
   delete         TrackingPlaneHorn2Output;
   delete         TrackingPlaneHorn3Output;
   delete         TrackingPlaneDecayPipeOutput;
   delete         TrackingPlaneHaDeSOutput;		// 20210903 --Pierce Weatherly Hadron Monitor
   delete         ParticlefromTargetOutput;
   delete         ParticlefromTargetOutputASCII;
   delete         SetSelectionByImportanceWeight;

   delete         SimulationName;
   delete         InputNtpTreeName;
   delete         InputNtpFileName;
   delete         DebugLevel;
   delete         setNEvents;   
   delete         setRunID;
   delete         FlukaNumiTgtShiftCmd; 
   delete         KillTrackingThreshold;
   delete         setStepLimit;
   delete         useNImpWeight;
   delete         useFlukaInput;
   delete         useMarsInput;
   delete         KillTracking;

   delete         LBNEOutputDir;
   delete         setNuNtupleFile;
   delete         setDk2NuNtupleFile;
   delete 	  MinimizeDk2NuOutputKeepingFlux;  	//20191120 -Pierce Weatherly: Keep the Dk2Nu information pertinent to the flux calculations.
   delete 	  MinimizeDk2NuOutputKeepingNu2Mu;	//20191120 -Pierce Weatherly: Keep the Dk2Nu information pertinent to the Muon Monitor Tracking via Nu2Mu.
   delete 	  MinimizeDk2NuOutputKeepingPPFX;  	//20211223 -Pierce Weatherly: Keep the Dk2Nu information pertinent to the PPFX & flux calculations.
   delete 	  RemoveFromDk2NuOutputDecay;
   delete 	  RemoveFromDk2NuOutputNuRay;
   delete  	  RemoveFromDk2NuOutputAncestor;
   delete 	  RemoveFromDk2NuOutputPPVxyz;
   delete 	  RemoveFromDk2NuOutputTgtExit;
   delete 	  RemoveFromDk2NuOutputTraj;
   delete 	  RemoveFromDk2NuOutputFlagbits;
   delete 	  RemoveFromDk2NuOutputVint;
   delete 	  RemoveFromDk2NuOutputVdbl;	//20191120 -Pierce Weatherly: Added as override options for MinimizeDk2NuOutputKeepingFlux & MinimizeDk2NuOutputKeepingNu2Mu
   delete         setASCIIFile;
   delete         CreateOutput;
   delete         CreateDk2NuOutput;
   delete         outputASCIIFile;
   delete         setDetectorPositionsFile;
   delete         CreateTrkPlaneOutput;
   delete         UseRealisticNearDetectorVolume;
   delete         DoComputeEDepInGraphite;
   delete         DoComputeEDepInArgonGasHorns;
   delete         CreateAlcoveTrackingOutput;
   delete         DoComputeEDepInHornsMARSCmp;
   delete         CreateTrkPlanePreTargetOutput;	// 20210827 --Pierce Weatherly PreTarget Tracking Plane for backscatter & Be Wires
   delete         IncludeProtonBeamInPreTargetTracking;	// 20210829 --Pierce Weatherly PreTarget Tracking Plane includes tracking of protons from beam
   delete         CreateTrkPlaneH1Output;
   delete         CreateTrkPlaneH2Output;
   delete         CreateTrkPlaneH3Output;
   delete         CreateTrkPlaneDPOutput;
   delete         CreateTrkPlaneHaDeSOutput;	// 20210803 -Pierce Weatherly

}

void LBNERunActionMessenger::SetNewValue(G4UIcommand* command,G4String newValues)
{

//   LBNEDataInput *LBNEData = LBNEDataInput::GetLBNEDataInput();
   
   LBNERunManager* runManager = dynamic_cast<LBNERunManager *>(G4RunManager::GetRunManager());
   
   //
   //LBNE/rndm
   //
   if (command == readRndmCmd)
   { 
      G4cout << "\n---> rndm status restored from file: " << newValues << G4endl;
      G4String rndmFile="rndm/";
      rndmFile.append(newValues);
      CLHEP::HepRandom::restoreEngineStatus(rndmFile);
   }   
   
   if (command == showRndmCmd)
   { 
      CLHEP::HepRandom::showEngineStatus();
   }  
   
   if (command == setRndmSeedCmd)
   { 
      CLHEP::HepRandom::setTheSeed(setRndmSeedCmd->GetNewIntValue(newValues));
   }
   //


   //
   //LBNE/run
   //
   if (command == SimulationName)
   {
      std::cerr << " Command Simulation Name obsolete, nothing been done " << std::endl;
//      LBNEData->SetSimulation(newValues);
   }
   if (command == PhysicsListName)
   {
      std::cerr << " Physics List Name is now  " << newValues << std::endl;
//      std::cerr << " .... And quit nonsense physics list  " << std::endl; exit(2);
      runManager->SetPhysicsListName(newValues);
      runManager->InitializePhysics();
      std::cerr << " G4 Physics has been re-initialized .... " << std::endl;
      
//      LBNEData->SetSimulation(newValues);
   }

   if (command == TrackingPlaneHorn1Output)
   {
   	runManager->SetCreateTrkPlaneH1Output(TrackingPlaneHorn1Output->GetNewBoolValue(newValues));
   }
   if (command == TrackingPlaneHorn2Output)
   {
   	runManager->SetCreateTrkPlaneH2Output(TrackingPlaneHorn2Output->GetNewBoolValue(newValues));
   } 
   if (command == TrackingPlaneHorn3Output)
   {
   	runManager->SetCreateTrkPlaneH3Output(TrackingPlaneHorn3Output->GetNewBoolValue(newValues));
   }
   if (command == TrackingPlaneDecayPipeOutput)
   {
   	runManager->SetCreateTrkPlaneDPOutput(TrackingPlaneDecayPipeOutput->GetNewBoolValue(newValues));
   }
   if (command == TrackingPlaneHaDeSOutput)	// 20210803 -Pierce Weatherly Hadron Monitor
   {
   	runManager->SetCreateTrkPlaneHaDeSOutput(TrackingPlaneHaDeSOutput->GetNewBoolValue(newValues));
   }
   if (command == TrackingPlanePreTargetOutput)	// 20210827 -Pierce Weatherly PreTarget Tracking Plane for backscatter & Be Wires
   {
   	runManager->SetCreateTrkPlanePreTargetOutput(TrackingPlanePreTargetOutput->GetNewBoolValue(newValues));
   }
   if (command == IncludeProtonBeamInPreTargetTracking)	// 20210829 -Pierce Weatherly PreTarget Tracking Plane data includes incident protons from beam.
   {
   	runManager->SetIncludeProtonBeamInPreTargetTracking(IncludeProtonBeamInPreTargetTracking->GetNewBoolValue(newValues));
   }

   if (command == ParticlefromTargetOutput)
   {
     runManager->SetCreateTargetOutput(ParticlefromTargetOutput->GetNewBoolValue(newValues));
   } 
   if (command == ParticlefromTargetOutputASCII)
   {
     runManager->SetCreateTrackingTargetOutASCII(ParticlefromTargetOutputASCII->GetNewBoolValue(newValues));
   } 
   if (command == SetSelectionByImportanceWeight) {
    
       const LBNEStackingAction *staAct = reinterpret_cast<const LBNEStackingAction *> (runManager->GetUserStackingAction());
       staAct->SetDoImportanceWeightSelection(SetSelectionByImportanceWeight->GetNewBoolValue(newValues));
       if (staAct->GetDoImportanceWeightSelection()) 
           std::cout << " Selection following Inportance weight will be applied. Importance weight might be computed " << std::endl;
       else std::cout << " Selection following Inportance is turned off, importance weight set to 1 at stacking & tracking time " << std::endl;
       const LBNETrackingAction *traAct = reinterpret_cast<const LBNETrackingAction *> (runManager->GetUserTrackingAction());
       traAct->SetDoImportanceWeightSelection(SetSelectionByImportanceWeight->GetNewBoolValue(newValues));
   
   }
   if (command == InputNtpTreeName)
   {
      std::ostringstream mStrStr;
      mStrStr << " Input NptTreeName not yet supported, Fatal ";
      G4String mStr(mStrStr.str());
      G4Exception("LBNERunActionMessenger::SetNewValue", " ", FatalErrorInArgument, mStr.c_str()); 
//      LBNEData->SetInputNtpTreeName(newValues);
   }
   if (command == InputNtpFileName)
   {
      runManager->SetNptInputFileName(newValues);
   }

   if (command == DebugLevel)
   { 
      std::cerr << " Command Debug Level obsolete, Use standard Geant4 debug level  " << std::endl;      
   }
   if (command == setNEvents)
   {
      runManager->nEvents  = setNEvents->GetNewIntValue(newValues);     
   }   
   if (command == setRunID)
   {
      runManager->SetRunIDCounter(setRunID->GetNewIntValue(newValues));
   }

   if ( command == FlukaNumiTgtShiftCmd ) 
   {
      std::cerr << " Command FlukaNumiTgtShiftCmd obsolete, nothing been done " << std::endl;
//      LBNEData->SetExtraFlukaNumiTargetZShift(FlukaNumiTgtShiftCmd->GetNewDoubleValue(newValues));
   }
   if (command== KillTrackingThreshold)
   {
       runManager->GetLBNESteppingManager()->SetKillTrackingThreshold(KillTrackingThreshold->GetNewDoubleValue(newValues));
       const LBNEStackingAction *act = reinterpret_cast<const LBNEStackingAction *> (runManager->GetUserStackingAction());
       act->SetStackingKillingThreshold(KillTrackingThreshold->GetNewDoubleValue(newValues));
   }
   if (command == setStepLimit)
   {
      std::cerr << " Command Step Limit probably obsolete in Geant4, do nothing...  " << std::endl;
//      runManager->GetSteppingManager()->SetStepLimit(setStepLimit->GetNewDoubleValue(newValues));
   }  

   if (command == useNImpWeight)    
   { 
      std::cerr << " use NImpWeight no longer effective.  Please use /LBNE/run/SetSelectionByImportanceWeight  " << std::endl;
      G4Exception("LBNERunActionMessenger::SetNewValue", " ", FatalException, 
                    " Please use /LBNE/run/SetSelectionByImportanceWeight");
//      LBNEData->SetNImpWeightOn(useNImpWeight->GetNewBoolValue(newValues)); 
   }
   if (command == useFlukaInput)         
   { 
      runManager->SetUseFlukaInput(useFlukaInput->GetNewBoolValue(newValues));
   }
   if (command == useMarsInput)          
   { 
      runManager->SetUseMarsInput(useMarsInput->GetNewBoolValue(newValues)); 
   }
   if (command== KillTracking)
   {
      std::cerr << " useKill Tracking not yet implemented... Or obsolete " << std::endl;
//     LBNEData->SetKillTracking(KillTracking->GetNewBoolValue(newValues));
   }
  
    if (command == setDetectorPositionsFile)
   {
      runManager->SetDetectorLocationFileName(newValues);
   }
  //
   
   //
   //LBNE/output
   //
   if (command == setNuNtupleFile)
   {
      runManager->SetOutputNtpFileName(newValues);
   }
   if (command == setASCIIFile)
   {
      runManager->SetOutputASCIIFileName(newValues);
   }

   if (command == CreateOutput)
   {
      runManager->SetCreateOutput(CreateOutput->GetNewBoolValue(newValues));
   }
   if (command == outputASCIIFile)
   {
      runManager->SetCreateASCIIOutput(outputASCIIFile->GetNewBoolValue(newValues));
   }

   //dk2nu

   if (command == setDk2NuNtupleFile)
   {
      runManager->SetOutputDk2NuFileName(newValues);
   }
   if (command == CreateDk2NuOutput)
   {
      runManager->SetCreateDk2NuOutput(CreateDk2NuOutput->GetNewBoolValue(newValues));
   }


	//dk2nu output options
   if (command == MinimizeDk2NuOutputKeepingFlux)	//20191120 -Pierce Weatherly: Keep the Dk2Nu information pertinent to the flux calculations.
   {
	runManager->SetMinimizeDk2NuOutputKeepingFlux(MinimizeDk2NuOutputKeepingFlux->GetNewBoolValue(newValues));
	if(!runManager->GetMinimizeDk2NuOutputKeepingNu2Mu() && !runManager->GetMinimizeDk2NuOutputKeepingPPFX() ){ // if KeepNu2Mu is not true AND keep PPFX not true
		// Set RemoveFromDk2NuOutput***** to false except for Decay
		// The things that must be set, don't check if it has been set yet or not. Must have decay struct for flux calcs
		//  if(!runManager->GetRemoveFromDk2NuOutputIsSetForDecay()) 
			runManager->SetRemoveFromDk2NuOutputDecay(false);
		if(!runManager->GetRemoveFromDk2NuOutputIsSetForNuRay()) runManager->SetRemoveFromDk2NuOutputNuRay(true);
		if(!runManager->GetRemoveFromDk2NuOutputIsSetForAncestor()) runManager->SetRemoveFromDk2NuOutputAncestor(true);
		if(!runManager->GetRemoveFromDk2NuOutputIsSetForPPVxyz()) runManager->SetRemoveFromDk2NuOutputPPVxyz(true);
		if(!runManager->GetRemoveFromDk2NuOutputIsSetForTgtExit()) runManager->SetRemoveFromDk2NuOutputTgtExit(true);
		if(!runManager->GetRemoveFromDk2NuOutputIsSetForTraj()) runManager->SetRemoveFromDk2NuOutputTraj(true);
		if(!runManager->GetRemoveFromDk2NuOutputIsSetForFlagbits()) runManager->SetRemoveFromDk2NuOutputFlagbits(true);
		if(!runManager->GetRemoveFromDk2NuOutputIsSetForVint()) runManager->SetRemoveFromDk2NuOutputVint(true);
		if(!runManager->GetRemoveFromDk2NuOutputIsSetForVint()) runManager->SetRemoveFromDk2NuOutputVdbl(true);
	}
   }
   if (command == MinimizeDk2NuOutputKeepingNu2Mu)	//20191120 -Pierce Weatherly: Keep the Dk2Nu information pertinent to the Muon Monitor Tracking via Nu2Mu.
   {
	runManager->SetMinimizeDk2NuOutputKeepingNu2Mu(MinimizeDk2NuOutputKeepingNu2Mu->GetNewBoolValue(newValues));
        // Set RemoveFromDk2NuOutput***** to false except for Decay, NuRay, PPVxyz, TgtExit
		// The things that must be set, don't check if it has been set yet or not.
                // if(!runManager->GetRemoveFromDk2NuOutputIsSetForDecay()) 
			runManager->SetRemoveFromDk2NuOutputDecay(false);
                // if(!runManager->GetRemoveFromDk2NuOutputIsSetForNuRay()) 
			runManager->SetRemoveFromDk2NuOutputNuRay(false);
                // if(!runManager->GetRemoveFromDk2NuOutputIsSetForPPVxyz()) 
			runManager->SetRemoveFromDk2NuOutputPPVxyz(false);
                // if(!runManager->GetRemoveFromDk2NuOutputIsSetForTgtExit()) 
			runManager->SetRemoveFromDk2NuOutputTgtExit(false);

	    	if(!runManager->GetMinimizeDk2NuOutputKeepingPPFX()){ // if ppfx is set (prior to Nu2Mu, keep ancestor)
                	if(!runManager->GetRemoveFromDk2NuOutputIsSetForAncestor())	runManager->SetRemoveFromDk2NuOutputAncestor(true);
                	if(!runManager->GetRemoveFromDk2NuOutputIsSetForVint()) 	runManager->SetRemoveFromDk2NuOutputVdbl(true);			
                	if(!runManager->GetRemoveFromDk2NuOutputIsSetForVint()) 	runManager->SetRemoveFromDk2NuOutputVint(true);
		}// ppfx or not

                if(!runManager->GetRemoveFromDk2NuOutputIsSetForTraj()) runManager->SetRemoveFromDk2NuOutputTraj(true);
                if(!runManager->GetRemoveFromDk2NuOutputIsSetForFlagbits()) runManager->SetRemoveFromDk2NuOutputFlagbits(true);

   }
   if (command == MinimizeDk2NuOutputKeepingPPFX)	//20211223 -Pierce Weatherly: Keep the Dk2Nu information pertinent to the PPFX & flux calculations.
   {
	runManager->SetMinimizeDk2NuOutputKeepingPPFX(MinimizeDk2NuOutputKeepingPPFX->GetNewBoolValue(newValues));
		// Set RemoveFromDk2NuOutput***** to true except for nuray, decay, ancestor, and tgtexit
		// if(!runManager->GetRemoveFromDk2NuOutputIsSetForDecay())
		 	runManager->SetRemoveFromDk2NuOutputDecay(false);
		// if(!runManager->GetRemoveFromDk2NuOutputIsSetForNuRay())
		 	runManager->SetRemoveFromDk2NuOutputNuRay(false);
		// if(!runManager->GetRemoveFromDk2NuOutputIsSetForAncestor())//
		 	runManager->SetRemoveFromDk2NuOutputAncestor(false);
		// if(!runManager->GetRemoveFromDk2NuOutputIsSetForVint())
		 	runManager->SetRemoveFromDk2NuOutputVdbl(false); // apparently something needed by ppfx is saved here. Some kind of weight or track info? It's track info
		// if(!runManager->GetRemoveFromDk2NuOutputIsSetForVint()) 	
			runManager->SetRemoveFromDk2NuOutputVint(false); // same as vdbl. Amit saved required info in these vector objects, so we must retain them. They are only ~1% total file size

		if(!runManager->GetMinimizeDk2NuOutputKeepingNu2Mu()){ 	// be sure to keep PPVxyz if Nu2Mu is used
			if(!runManager->GetRemoveFromDk2NuOutputIsSetForPPVxyz())	runManager->SetRemoveFromDk2NuOutputPPVxyz(true);
			if(!runManager->GetRemoveFromDk2NuOutputIsSetForTgtExit()) 	runManager->SetRemoveFromDk2NuOutputTgtExit(true);
		}// nu2mu
		if(!runManager->GetRemoveFromDk2NuOutputIsSetForTraj()) 	runManager->SetRemoveFromDk2NuOutputTraj(true);
		if(!runManager->GetRemoveFromDk2NuOutputIsSetForFlagbits()) 	runManager->SetRemoveFromDk2NuOutputFlagbits(true);
   }

   if (command == RemoveFromDk2NuOutputDecay)      //20191122 -Pierce Weatherly: Decay Output Option, Overrides MinimizeDk2NuOutputKeepingFlux & MinimizeDk2NuOutputKeepingNu2Mu
   {
        runManager->SetRemoveFromDk2NuOutputDecay(RemoveFromDk2NuOutputDecay->GetNewBoolValue(newValues));
	runManager->SetRemoveFromDk2NuOutputIsSetForDecay(true); // So that order doesn't matter in the macro
   }
   if (command == RemoveFromDk2NuOutputNuRay)      //20191122 -Pierce Weatherly: NuRay Output Option, Overrides MinimizeDk2NuOutputKeepingFlux & MinimizeDk2NuOutputKeepingNu2Mu
   {
        runManager->SetRemoveFromDk2NuOutputNuRay(RemoveFromDk2NuOutputNuRay->GetNewBoolValue(newValues));
	runManager->SetRemoveFromDk2NuOutputIsSetForNuRay(true); // So that order doesn't matter in the macro
   }
   if (command == RemoveFromDk2NuOutputAncestor)      //20191122 -Pierce Weatherly: Ancestor Output Option, Overrides MinimizeDk2NuOutputKeepingFlux & MinimizeDk2NuOutputKeepingNu2Mu
   {
        runManager->SetRemoveFromDk2NuOutputAncestor(RemoveFromDk2NuOutputAncestor->GetNewBoolValue(newValues));
	runManager->SetRemoveFromDk2NuOutputIsSetForAncestor(true); // So that order doesn't matter in the macro
   }
   if (command == RemoveFromDk2NuOutputPPVxyz)      //20191122 -Pierce Weatherly: PPVxyz Output Option, Overrides MinimizeDk2NuOutputKeepingFlux & MinimizeDk2NuOutputKeepingNu2Mu
   {
        runManager->SetRemoveFromDk2NuOutputPPVxyz(RemoveFromDk2NuOutputPPVxyz->GetNewBoolValue(newValues));
	runManager->SetRemoveFromDk2NuOutputIsSetForPPVxyz(true); // So that order doesn't matter in the macro
   }
   if (command == RemoveFromDk2NuOutputTgtExit)      //20191122 -Pierce Weatherly: TgtExit Output Option, Overrides MinimizeDk2NuOutputKeepingFlux & MinimizeDk2NuOutputKeepingNu2Mu
   {
        runManager->SetRemoveFromDk2NuOutputTgtExit(RemoveFromDk2NuOutputTgtExit->GetNewBoolValue(newValues));
	runManager->SetRemoveFromDk2NuOutputIsSetForTgtExit(true); // So that order doesn't matter in the macro
   }
   if (command == RemoveFromDk2NuOutputTraj)      //20191122 -Pierce Weatherly: Traj Output Option, Overrides MinimizeDk2NuOutputKeepingFlux & MinimizeDk2NuOutputKeepingNu2Mu
   {
        runManager->SetRemoveFromDk2NuOutputTraj(RemoveFromDk2NuOutputTraj->GetNewBoolValue(newValues));
	runManager->SetRemoveFromDk2NuOutputIsSetForTraj(true); // So that order doesn't matter in the macro
   }
   if (command == RemoveFromDk2NuOutputFlagbits)      //20191122 -Pierce Weatherly: Flagbits Output Option, Overrides MinimizeDk2NuOutputKeepingFlux & MinimizeDk2NuOutputKeepingNu2Mu
   {
        runManager->SetRemoveFromDk2NuOutputFlagbits(RemoveFromDk2NuOutputFlagbits->GetNewBoolValue(newValues));
	runManager->SetRemoveFromDk2NuOutputIsSetForFlagbits(true); // So that order doesn't matter in the macro
   }
   if (command == RemoveFromDk2NuOutputVint)      //20191122 -Pierce Weatherly: Vint Output Option, Overrides MinimizeDk2NuOutputKeepingFlux & MinimizeDk2NuOutputKeepingNu2Mu
   {
        runManager->SetRemoveFromDk2NuOutputVint(RemoveFromDk2NuOutputVint->GetNewBoolValue(newValues));
	runManager->SetRemoveFromDk2NuOutputIsSetForVint(true); // So that order doesn't matter in the macro
   }
   if (command == RemoveFromDk2NuOutputVdbl)      //20191122 -Pierce Weatherly: Vdbl Output Option, Overrides MinimizeDk2NuOutputKeepingFlux & MinimizeDk2NuOutputKeepingNu2Mu
   {
        runManager->SetRemoveFromDk2NuOutputVdbl(RemoveFromDk2NuOutputVdbl->GetNewBoolValue(newValues));
	runManager->SetRemoveFromDk2NuOutputIsSetForVdbl(true); // So that order doesn't matter in the macro
   }
   // Done with Dk2Nu options

   if (command == UseRealisticNearDetectorVolume)
   {
      runManager->SetUseRealisticNearDetectorVolume(UseRealisticNearDetectorVolume->GetNewBoolValue(newValues));
      std::cout<<"Realistic Detector Volume: "<<UseRealisticNearDetectorVolume->GetNewBoolValue(newValues)<<std::endl;
   }

   if (command == CreateTrkPlaneOutput)
   {
      runManager->SetCreateTrkPlaneOutput(CreateTrkPlaneOutput->GetNewBoolValue(newValues));
   }

   if (command == DoComputeEDepInGraphite)
   {
      const LBNERunAction *ra = reinterpret_cast<const LBNERunAction *> (runManager->GetUserRunAction());
      ra->SetDoComputeEDepInGraphite(DoComputeEDepInGraphite->GetNewBoolValue(newValues));
   }
   if (command == DoComputeEDepInArgonGasHorns)
   {
      const LBNERunAction *ra = reinterpret_cast<const LBNERunAction *> (runManager->GetUserRunAction());
      ra->SetDoComputeEDepInArgonGas(DoComputeEDepInArgonGasHorns->GetNewBoolValue(newValues));
   }
  
   if (command == CreateAlcoveTrackingOutput)
   {
     runManager->SetCreateAlcoveTrackingOutput(CreateAlcoveTrackingOutput->GetNewBoolValue(newValues));

   }
   if (command == DoComputeEDepInHornsMARSCmp) {
      const LBNERunAction *ra = reinterpret_cast<const LBNERunAction *> (runManager->GetUserRunAction());
     ra->SetDoComputeEDepInHorns(DoComputeEDepInHornsMARSCmp->GetNewBoolValue(newValues));
   }

   if (command == CreateTrkPlanePreTargetOutput)	// 20210927 -Pierce Weatherly	PreTarget Tracking Plane for backscatter & Be Wires
   {
       runManager->SetCreateTrkPlanePreTargetOutput(CreateTrkPlanePreTargetOutput->GetNewBoolValue(newValues));
   }
   if (command == IncludeProtonBeamInPreTargetTracking)	// 2021929 -Pierce Weatherly	PreTarget Tracking Plane info includes incident protons from beam
   {
       runManager->SetIncludeProtonBeamInPreTargetTracking(IncludeProtonBeamInPreTargetTracking->GetNewBoolValue(newValues));
   }
   if (command == CreateTrkPlaneH1Output)
   {
       runManager->SetCreateTrkPlaneH1Output(CreateTrkPlaneH1Output->GetNewBoolValue(newValues));
   }
   if (command == CreateTrkPlaneH2Output)
   {
       runManager->SetCreateTrkPlaneH2Output(CreateTrkPlaneH2Output->GetNewBoolValue(newValues));
   }  
   if (command == CreateTrkPlaneH3Output)
   {
       runManager->SetCreateTrkPlaneH3Output(CreateTrkPlaneH3Output->GetNewBoolValue(newValues));
   }
   if (command == TrackingPlaneDecayPipeOutput)
   {
       runManager->SetCreateTrkPlaneDPOutput(TrackingPlaneDecayPipeOutput->GetNewBoolValue(newValues));
   }
   if (command == CreateTrkPlaneHaDeSOutput)	// 20210803 -Pierce Weatherly	Hadron Monitor
   {
       runManager->SetCreateTrkPlaneHaDeSOutput(CreateTrkPlaneHaDeSOutput->GetNewBoolValue(newValues));
   }
}

