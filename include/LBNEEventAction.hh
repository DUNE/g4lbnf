#ifndef LBNEEventAction_h
#define LBNEEventAction_h 1

#include "globals.hh"
#include "G4UserEventAction.hh"

class LBNEEventAction : public G4UserEventAction
{
public:
  LBNEEventAction();
  ~LBNEEventAction();
  
  void BeginOfEventAction(const G4Event*);
  void EndOfEventAction(const G4Event*);
  
};

#endif
