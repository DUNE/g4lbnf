#include "Randomize.hh"

#include "globals.hh"
#include "G4UIdirectory.hh"
#include "G4UIcmdWithAnInteger.hh"
#include "G4UIcmdWithADoubleAndUnit.hh"
#include "G4UIcmdWithADouble.hh"
#include "G4UIcmdWithAString.hh"
#include "G4UIcmdWithABool.hh"
#include "G4UIcmdWithoutParameter.hh"
#include "G4ios.hh"

#include "LBNERunManager.hh"
#include "LBNERunActionMessenger.hh"
#include "LBNERunAction.hh"

LBNERunActionMessenger::LBNERunActionMessenger(LBNERunAction* RA)
  :runAction (RA)
{
//  LBNEData=LBNEDataInput::GetLBNEDataInput();

  //
  // /LBNF/rndm
  //
  rndmDir = new G4UIdirectory("/LBNF/rndm/");
  rndmDir->SetGuidance("Rndm status control.");
  
  readRndmCmd = new G4UIcmdWithAString("/LBNF/rndm/read",this);
  readRndmCmd->SetGuidance("get rndm status from an external file.");
  readRndmCmd->SetParameterName("fileName",true);
  readRndmCmd->SetDefaultValue ("");
  readRndmCmd->AvailableForStates(G4State_PreInit,G4State_Idle);  

  showRndmCmd = new G4UIcmdWithoutParameter("/LBNF/rndm/show",this);
  showRndmCmd->SetGuidance("show rndm status.");
  showRndmCmd->AvailableForStates(G4State_PreInit,G4State_Idle);

  setRndmSeedCmd = new G4UIcmdWithAnInteger("/LBNF/rndm/setRndmSeed",this);
  setRndmSeedCmd->SetGuidance("set rndm seed.");
  setRndmSeedCmd->SetParameterName("rndmSeed",true);
  setRndmSeedCmd->SetDefaultValue (0);
  setRndmSeedCmd->AvailableForStates(G4State_PreInit,G4State_Idle);

  //
  // /LBNF/run
  //
  runDir = new G4UIdirectory("/LBNF/run/");
  runDir->SetGuidance("LBNF run management");

  physicsListName = new G4UIcmdWithAString("/LBNF/run/PhysicsList",this);
  physicsListName->SetGuidance("Set The physics List (QGSP_BERT, FTFP_BERT, etc ");
  physicsListName->SetParameterName("PhysicsList",true);
  physicsListName->AvailableForStates(G4State_Idle);
  
  //Data Card to enable and disable the Tracking plane outputs Amit Bashyal
  particlefromTargetOutput = new G4UIcmdWithABool("/LBNF/run/ParticlefromTargetoutput",this);
  particlefromTargetOutput->SetGuidance("Set the tracking plane output on and off ");	// Where is this tracking plane??? Or is this for general tracking?
  particlefromTargetOutput->SetParameterName("ParticlefromTargetoutput",true);
  particlefromTargetOutput->SetDefaultValue (false);
  particlefromTargetOutput->AvailableForStates(G4State_Idle);
    
  setSelectionByImportanceWeight = new G4UIcmdWithABool("/LBNF/run/SetSelectionByImportanceWeight",this);
  setSelectionByImportanceWeight->SetGuidance("Turn off the pion selection by importance weight (driven solely by pios energy \n");
  setSelectionByImportanceWeight->SetParameterName("SetSelectionByImportanceWeight",true);
  setSelectionByImportanceWeight->SetDefaultValue (true); // G4numi legacy code , so, to keep tradition, set on. 
  setSelectionByImportanceWeight->AvailableForStates(G4State_Idle);
  
  inputNtpFileName = new G4UIcmdWithAString("/LBNF/run/InputNtpFileName",this);
  inputNtpFileName->SetGuidance("set input (fluka/mars) ntuple file name");
  inputNtpFileName->SetParameterName("extNtupleFileName",true);
  inputNtpFileName->SetDefaultValue (G4String("none"));
  inputNtpFileName->AvailableForStates(G4State_PreInit,G4State_Idle);
  
  setDetectorPositionsFile = new G4UIcmdWithAString("/LBNF/run/DetectorPositionFileName",this);
  setDetectorPositionsFile->SetGuidance("User defined Detector Position file name");
  setDetectorPositionsFile->SetParameterName("DetectorPositionFileName",true);
  setDetectorPositionsFile->SetDefaultValue (G4String(""));
  setDetectorPositionsFile->AvailableForStates(G4State_PreInit,G4State_Idle);

  setNEvents = new G4UIcmdWithAnInteger("/LBNF/run/NEvents",this);
  setNEvents->SetGuidance("Set the number of Events to process");
  setNEvents->SetParameterName("NEvents",true);
  setNEvents->SetDefaultValue (50000);
  setNEvents->AvailableForStates(G4State_PreInit,G4State_Idle);

  setRunID = new G4UIcmdWithAnInteger("/LBNF/run/setRunID",this);
  setRunID->SetGuidance("set run ID.");
  setRunID->SetParameterName("run ID number",true);
  setRunID->SetDefaultValue (0);
  setRunID->AvailableForStates(G4State_PreInit,G4State_Idle); 

  killTrackingThreshold = new G4UIcmdWithADoubleAndUnit("/LBNF/run/KillTrackingThreshold",this);
  killTrackingThreshold->SetGuidance("Sets Kill Tracking on or off");
  killTrackingThreshold->SetParameterName("KillTrackingThreshold",true);
  killTrackingThreshold->SetDefaultValue(0.050*CLHEP::GeV);
  killTrackingThreshold->AvailableForStates(G4State_PreInit,G4State_Idle);

  useFlukaInput = new G4UIcmdWithABool("/LBNF/run/useFlukaInput",this);
  useFlukaInput->SetGuidance("use fluka input ntuple");
  useFlukaInput->SetParameterName("useFlukaInput",true);
  useFlukaInput->SetDefaultValue (false);
  useFlukaInput->AvailableForStates(G4State_PreInit,G4State_Idle);

  useMarsInput = new G4UIcmdWithABool("/LBNF/run/useMarsInput",this);
  useMarsInput->SetGuidance("use mars input ntuple");
  useMarsInput->SetParameterName("useMarsInput",true);
  useMarsInput->SetDefaultValue (false);
  useMarsInput->AvailableForStates(G4State_PreInit,G4State_Idle);

  //
  // /LBNF/output/
  //
  outputDir = new G4UIdirectory("/LBNF/output/");
  outputDir->SetGuidance("LBNE output management");

  createDk2NuOutput = new G4UIcmdWithABool("/LBNF/output/CreateDk2NuOutput",this);
  createDk2NuOutput->SetGuidance("Create Output Ntuple, full Ancestry list based on Dk2nu package (true/false)");
  createDk2NuOutput->SetParameterName("CreateDk2NuOutput",true);
  createDk2NuOutput->SetDefaultValue(false);
  createDk2NuOutput->AvailableForStates(G4State_PreInit,G4State_Idle);

  setOutputRootFile = new G4UIcmdWithAString("/LBNF/output/OutputRootFileName",this);
  setOutputRootFile->SetGuidance("Set root output file name");
  setOutputRootFile->SetParameterName("OutputRootFileName",true);
  setOutputRootFile->SetDefaultValue (G4String(""));
  setOutputRootFile->AvailableForStates(G4State_PreInit,G4State_Idle);

  //end Dk2Nu
  useRealisticNearDetectorVolume = new G4UIcmdWithABool("/LBNF/output/UseRealisticNearDetectorVolume",this);
  useRealisticNearDetectorVolume->SetGuidance("Calculate location weights spread over a near detector volume, rather than just at the center of the detector (default)");
  useRealisticNearDetectorVolume->SetParameterName("UseRealisticNearDetectorVolume",true);
  useRealisticNearDetectorVolume->SetDefaultValue(false);
  useRealisticNearDetectorVolume->AvailableForStates(G4State_PreInit,G4State_Idle);

  doComputeEDepInGraphite = new G4UIcmdWithABool("/LBNF/output/DoComputeEDepInGraphite",this);
  doComputeEDepInGraphite->SetGuidance("All tracks kept in graphite, compute total energy deposition ");
  doComputeEDepInGraphite->SetParameterName("DoComputeEDepInGraphite",true);
  doComputeEDepInGraphite->SetDefaultValue(false);
  doComputeEDepInGraphite->AvailableForStates(G4State_PreInit,G4State_Idle);

  doComputeEDepInArgonGasHorns = new G4UIcmdWithABool("/LBNF/output/DoComputeEDepInArgonGasHorns",this);
  doComputeEDepInArgonGasHorns->SetGuidance("All tracks kept in ArgonGasHorns, target to compute total energy deposition in Argon  ");
  doComputeEDepInArgonGasHorns->SetParameterName("DoComputeEDepInArgonGasHorns",true);
  doComputeEDepInArgonGasHorns->SetDefaultValue(false);
  doComputeEDepInArgonGasHorns->AvailableForStates(G4State_PreInit,G4State_Idle);

  //----sculpted absorber alcove tracking plane
  createAlcoveTrackingOutput = new G4UIcmdWithABool("/LBNF/output/CreateAlcoveTrackingOutput",this);
  createAlcoveTrackingOutput->SetGuidance("Create Tracking Plane Output, stores particles passing through absorber muon alcove test plane (true/false)");
  createAlcoveTrackingOutput->SetParameterName("CreateAlcoveTrackingOutput",true);
  createAlcoveTrackingOutput->SetDefaultValue(false);
  createAlcoveTrackingOutput->AvailableForStates(G4State_PreInit,G4State_Idle);
 
  //
  // June 2017: MARS dedx comapre 
  doComputeEDepInHornsMARSCmp = new G4UIcmdWithABool("/LBNF/output/DoComputeEDepInHornsMARSCmp",this);
  doComputeEDepInHornsMARSCmp->SetGuidance("Tally energy deposition in Horns, to compare with MARS  ");
  doComputeEDepInHornsMARSCmp->SetParameterName("DoComputeEDepInHornsMARSCmp",true);
  doComputeEDepInHornsMARSCmp->SetDefaultValue(false);
  doComputeEDepInHornsMARSCmp->AvailableForStates(G4State_PreInit,G4State_Idle);
}

LBNERunActionMessenger::~LBNERunActionMessenger()
{
   delete         rndmDir;
   delete         readRndmCmd;  
   delete         showRndmCmd;
   delete         setRndmSeedCmd;
   
   delete         runDir;
   delete         physicsListName;
   delete         particlefromTargetOutput;
   delete         setSelectionByImportanceWeight;

   delete         inputNtpFileName;
   delete         setNEvents;   
   delete         setRunID;
   delete         killTrackingThreshold;
   delete         useFlukaInput;
   delete         useMarsInput;

   delete         outputDir;
   delete         setOutputRootFile;
   delete         createDk2NuOutput;
   delete         setDetectorPositionsFile;
   delete         useRealisticNearDetectorVolume;
   delete         doComputeEDepInGraphite;
   delete         doComputeEDepInArgonGasHorns;
   delete         createAlcoveTrackingOutput;
   delete         doComputeEDepInHornsMARSCmp;
}

void LBNERunActionMessenger::SetNewValue(G4UIcommand* command,G4String newValues)
{
   LBNERunManager* runManager = dynamic_cast<LBNERunManager *>(G4RunManager::GetRunManager());   
   //
   // /LBNF/rndm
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
   // /LBNF/run
   //
   if (command == physicsListName)
   {
      std::cerr << " Physics List Name is now  " << newValues << std::endl;
      runManager->SetPhysicsListName(newValues);
      runManager->InitializePhysics();
      std::cerr << " G4 Physics has been re-initialized .... " << std::endl;
   }

   if (command == particlefromTargetOutput)
   {
     runManager->SetCreateTargetOutput(particlefromTargetOutput->GetNewBoolValue(newValues));
   } 

   if (command == setSelectionByImportanceWeight) {
       const LBNEStackingAction *staAct = reinterpret_cast<const LBNEStackingAction *> (runManager->GetUserStackingAction());
       staAct->SetDoImportanceWeightSelection(setSelectionByImportanceWeight->GetNewBoolValue(newValues));
       if (staAct->GetDoImportanceWeightSelection()) 
           std::cout << " Selection following Inportance weight will be applied. Importance weight might be computed " << std::endl;
       else std::cout << " Selection following Inportance is turned off, importance weight set to 1 at stacking & tracking time " << std::endl;
       const LBNETrackingAction *traAct = reinterpret_cast<const LBNETrackingAction *> (runManager->GetUserTrackingAction());
       traAct->SetDoImportanceWeightSelection(setSelectionByImportanceWeight->GetNewBoolValue(newValues));
   }
  
   if (command == inputNtpFileName)
   {
      runManager->SetNptInputFileName(newValues);
   }

   if (command == setNEvents)
   {
      runManager->nEvents  = setNEvents->GetNewIntValue(newValues);     
   }   
   if (command == setRunID)
   {
      runManager->SetRunIDCounter(setRunID->GetNewIntValue(newValues));
   }
   if (command== killTrackingThreshold)
   {
       runManager->GetLBNESteppingManager()->SetKillTrackingThreshold(killTrackingThreshold->GetNewDoubleValue(newValues));
       const LBNEStackingAction *act = reinterpret_cast<const LBNEStackingAction *> (runManager->GetUserStackingAction());
       act->SetStackingKillingThreshold(killTrackingThreshold->GetNewDoubleValue(newValues));
   }
   if (command == useFlukaInput)         
   { 
      runManager->SetUseFlukaInput(useFlukaInput->GetNewBoolValue(newValues));
   }
   if (command == useMarsInput)          
   { 
      runManager->SetUseMarsInput(useMarsInput->GetNewBoolValue(newValues)); 
   }
    if (command == setDetectorPositionsFile)
   {
      runManager->SetDetectorLocationFileName(newValues);
   }
   
   //
   //LBNE/output
   //
   if (command == setOutputRootFile)
   {
      runManager->SetOutputRootFileName(newValues);
   }
   
   if (command == createDk2NuOutput)
   {
      runManager->SetCreateDk2NuOutput(createDk2NuOutput->GetNewBoolValue(newValues));
   }

   if (command == useRealisticNearDetectorVolume)
   {
      runManager->SetUseRealisticNearDetectorVolume(useRealisticNearDetectorVolume->GetNewBoolValue(newValues));
      std::cout<<"Realistic Detector Volume: "<<useRealisticNearDetectorVolume->GetNewBoolValue(newValues)<<std::endl;
   }

   if (command == doComputeEDepInGraphite)
   {
      const LBNERunAction *ra = reinterpret_cast<const LBNERunAction *> (runManager->GetUserRunAction());
      ra->SetDoComputeEDepInGraphite(doComputeEDepInGraphite->GetNewBoolValue(newValues));
   }
   if (command == doComputeEDepInArgonGasHorns)
   {
      const LBNERunAction *ra = reinterpret_cast<const LBNERunAction *> (runManager->GetUserRunAction());
      ra->SetDoComputeEDepInArgonGas(doComputeEDepInArgonGasHorns->GetNewBoolValue(newValues));
   }
  
   if (command == createAlcoveTrackingOutput)
   {
     runManager->SetCreateAlcoveTrackingOutput(createAlcoveTrackingOutput->GetNewBoolValue(newValues));

   }
   if (command == doComputeEDepInHornsMARSCmp) {
      const LBNERunAction *ra = reinterpret_cast<const LBNERunAction *> (runManager->GetUserRunAction());
     ra->SetDoComputeEDepInHorns(doComputeEDepInHornsMARSCmp->GetNewBoolValue(newValues));
   }

}

