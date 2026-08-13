#ifndef LBNERunActionMessenger_h
#define LBNERunActionMessenger_h 1

#include "globals.hh"
#include "G4UImessenger.hh"
#include "G4ios.hh"

class LBNERunAction;
class G4UIdirectory;
class G4UIcmdWithAnInteger;
class G4UIcmdWithADoubleAndUnit;
class G4UIcmdWithADouble;
class G4UIcmdWithAString;
class G4UIcmdWithABool;
class G4UIcmdWithoutParameter;

class LBNERunActionMessenger: public G4UImessenger
{
public:
  LBNERunActionMessenger(LBNERunAction* );
  ~LBNERunActionMessenger();
  
  void SetNewValue(G4UIcommand* ,G4String );
 
private:
   LBNERunAction*              runAction;
   //
   // /LBNF/rndm
   //
   G4UIdirectory*              rndmDir;
   G4UIcmdWithAString*         readRndmCmd;  
   G4UIcmdWithoutParameter*    showRndmCmd;
   G4UIcmdWithAnInteger*       setRndmSeedCmd;

   //
   // /LBNF/run
   //
   G4UIdirectory*              runDir;
   
   G4UIcmdWithAnInteger*       setRunID;
   G4UIcmdWithAString*         setDetectorPositionsFile;
   G4UIcmdWithABool*           setSelectionByImportanceWeight;
   G4UIcmdWithADoubleAndUnit*  killTrackingThreshold;
  
   //
   // /LBNF/output/
   //
   G4UIdirectory*              outputDir;

   G4UIcmdWithAString*         setOutputRootFile; 
   G4UIcmdWithABool*           createDk2NuOutput;
   G4UIcmdWithABool*           createAlcoveTrackingOutput;  
   G4UIcmdWithABool*           useRealisticNearDetectorVolume;
   //
   // June 2017, P.Lebrun with input from Diane Reitzner
   //
   G4UIcmdWithABool*           doComputeEDepInHornsMARSCmp;
   G4UIcmdWithABool*           doComputeEDepInGraphite;
   G4UIcmdWithABool*           doComputeEDepInArgonGasHorns;

};

#endif
