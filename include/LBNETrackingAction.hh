#ifndef LBNETrackingAction_h
#define LBNETrackingAction_h 1

#include "G4UserTrackingAction.hh"

class LBNERunManager;
class LBNEPrimaryGeneratorAction;
class G4Track;

class LBNETrackingAction : public G4UserTrackingAction
{
  public:
    LBNETrackingAction();
    virtual ~LBNETrackingAction();

    void PreUserTrackingAction(const G4Track*) override;
    void PostUserTrackingAction(const G4Track*) override;

   void SetPreLBNETrackInformation(const G4Track* aTrack);
   void SetPostLBNETrackInformation(const G4Track* aTrack);
   void AnalyzeIfNeutrino(const G4Track* aTrack);

  private:
   LBNERunManager *pRunManager;
   LBNEPrimaryGeneratorAction *NPGA;
   mutable bool doImportanceWeightSelection; // True by default, as decided by g4numi

public:
    void SetDoImportanceWeightSelection( bool t) const { doImportanceWeightSelection = t; } // Pseudo Const.. 
    bool GetDoImportanceWeightSelection() const {return doImportanceWeightSelection; }
   
};
#endif
