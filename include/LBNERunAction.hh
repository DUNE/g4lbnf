#ifndef LBNERunAction_h
#define LBNERunAction_h 1

#include "G4UserRunAction.hh"

class LBNERunActionMessenger;

class LBNERunAction : public G4UserRunAction
{
public:
  LBNERunAction();
  ~LBNERunAction();

  void BeginOfRunAction(const G4Run*) override;
  void EndOfRunAction(const G4Run*) override;

  void SetDebugLevel(bool t) { fVerboseLevel = t; }  
  bool GetDebugLevel() const { return fVerboseLevel; }  

private:
  int fVerboseLevel;
  LBNERunActionMessenger* runMessenger;

};

#endif

