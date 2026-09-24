#ifndef LBNESteppingAction_H
#define LBNESteppingAction_H 1

#include "G4UserSteppingAction.hh"

class LBNERunManager;
class G4EventManager;
class LBNEEventAction;

class LBNESteppingAction : public G4UserSteppingAction
{  
public:
  LBNESteppingAction();
  virtual ~LBNESteppingAction();
  
  virtual void UserSteppingAction(const G4Step*);

  void KillNonNuThresholdParticles(const G4Step * theStep);
  void CheckDecay(const G4Step * theStep);
  void SetMomentumInfoForParticle(const G4Step * theStep);//A. Bashyal ...ppfx
   
private:   
  LBNERunManager  *pRunManager;
  mutable double fKillTrackingThreshold;

  int fNConsecutivSmallSteps;
  int fNumTracksKilledAsStuck;
  mutable int fNumStepsCurrentTrack;

public:
  void CheckInAlcoveTrackingPlane(const G4Step *theStep);
  void SetKillTrackingThreshold(double t) const {fKillTrackingThreshold = t;} 
  double GetKillTrackingThreshold() const {return fKillTrackingThreshold;} 
  int GetNumTracksKilledAsStuck() const { return fNumTracksKilledAsStuck;}
  void ResetNumSteps() const {fNumStepsCurrentTrack = 0;}
};

#endif

