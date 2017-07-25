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
  
  TrackingPlaneHorn1Output = new G4UIcmdWithABool("/LBNE/run/TrackingPlaneHorn1output",this);
  TrackingPlaneHorn1Output->SetGuidance("set the tracking plane output on and off ");
  TrackingPlaneHorn1Output->SetParameterName("TrackingPlaneHorn1output",true);
  TrackingPlaneHorn1Output->SetDefaultValue (false);
  TrackingPlaneHorn1Output->AvailableForStates(G4State_Idle);
  
  TrackingPlaneHorn2Output = new G4UIcmdWithABool("/LBNE/run/TrackingPlaneHorn2output",this);
  TrackingPlaneHorn2Output->SetGuidance("set the tracking plane output on and off ");
  TrackingPlaneHorn2Output->SetParameterName("TrackingPlaneHorn2output",true);
  TrackingPlaneHorn2Output->SetDefaultValue (false);
  TrackingPlaneHorn2Output->AvailableForStates(G4State_Idle);
  
  TrackingPlaneDecayPipeOutput = new G4UIcmdWithABool("/LBNE/run/TrackingPlaneDecayPipeoutput",this);
  TrackingPlaneDecayPipeOutput->SetGuidance("set the tracking plane output on and off ");
  TrackingPlaneDecayPipeOutput->SetParameterName("TrackingPlaneDecayPipeoutput",true);
  TrackingPlaneDecayPipeOutput->SetDefaultValue (false);
  TrackingPlaneDecayPipeOutput->AvailableForStates(G4State_Idle);
  
  ParticlefromTargetOutput = new G4UIcmdWithABool("/LBNE/run/ParticlefromTargetoutput",this);
  ParticlefromTargetOutput->SetGuidance("set the tracking plane output on and off ");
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
  CreateAlcoveTrackingOutput->SetGuidance("Create Tracking Plane Output, stores particles passing through sculpted absorber alcove test plane (true/false)");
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


}

LBNERunActionMessenger::~LBNERunActionMessenger()
{
   delete         RndmDir;
   delete         readRndmCmd;  
   delete         showRndmCmd;
   delete         setRndmSeedCmd;
   
   
   delete         LBNERunDir;
   delete         PhysicsListName;
   delete         TrackingPlaneHorn1Output;
   delete         TrackingPlaneHorn2Output;
   delete         ParticlefromTargetOutput;
   delete         ParticlefromTargetOutputASCII;
   delete         SetSelectionByImportanceWeight;
   delete         TrackingPlaneDecayPipeOutput;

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
     if (command == TrackingPlaneDecayPipeOutput)
   {
     runManager->SetCreateTrkPlaneDPOutput(TrackingPlaneDecayPipeOutput->GetNewBoolValue(newValues));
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

   //

   if (command == setDk2NuNtupleFile)
   {
      runManager->SetOutputDk2NuFileName(newValues);
   }
   if (command == CreateDk2NuOutput)
   {
      runManager->SetCreateDk2NuOutput(CreateDk2NuOutput->GetNewBoolValue(newValues));
   }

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
  
}

