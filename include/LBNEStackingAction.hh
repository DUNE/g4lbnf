#ifndef LBNEStackingAction_H
#define LBNEStackingAction_H 1

#include <fstream>
#include "globals.hh"
#include "G4UserStackingAction.hh"

class G4Track;
class LBNERunManager;

class LBNEStackingAction : public G4UserStackingAction
{
  public:
  LBNEStackingAction();
  virtual ~LBNEStackingAction();
  
  G4ClassificationOfNewTrack ClassifyNewTrack(const G4Track* aTrack) override;
  
  void KillEMParticles(G4ClassificationOfNewTrack& classification, 
		       const G4Track* aTrack);
  void KillThresholdParticles(G4ClassificationOfNewTrack& classification, 
			      const G4Track * aTrack);
  void KillUnimportantParticles(G4ClassificationOfNewTrack& classification, 
				const G4Track * aTrack);
  void UnKillMuonAlcoveParticles(G4ClassificationOfNewTrack& classification, 
				 const G4Track * aTrack);
  
private:
  LBNERunManager * pRunManager;
  mutable double fStackingKillingThreshold; 
  
  mutable bool doImportanceWeightSelection; // True by default, as decided by g4numi
public:
  void SetDoImportanceWeightSelection( bool t) const { doImportanceWeightSelection = t; } // Pseudo Const.. 
  bool GetDoImportanceWeightSelection() const {return doImportanceWeightSelection; }
  void SetStackingKillingThreshold(double v) const { fStackingKillingThreshold = v;} //Pseudo const 
  double GetStackingKillingThreshold() const { return fStackingKillingThreshold;} 
};

#endif
