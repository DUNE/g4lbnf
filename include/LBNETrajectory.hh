#ifndef LBNETrajectory_h
#define LBNETrajectory_h 1

#include <vector>

#include "G4VTrajectory.hh"
#include "G4Allocator.hh"
#include "G4ThreeVector.hh"

#include "LBNETrackInformation.hh"

class G4Polyline;
class G4Track;
class G4VTrajectoryPoint;
class G4ParticleDefinition;

typedef std::vector<G4VTrajectoryPoint*> LBNETrajectoryPointContainer;
typedef std::vector<G4ThreeVector> LBNETrajectoryMomentumContainer;
typedef std::vector<G4String> LBNETrajectoryVolumeName;
typedef std::vector<G4String> LBNETrajectoryMaterialName;
typedef std::vector<G4double> DVec;

class LBNETrajectory : public G4VTrajectory
{
public:
  LBNETrajectory();
  LBNETrajectory(const G4Track* aTrack);
  LBNETrajectory(LBNETrajectory &);
  LBNETrajectory(const LBNETrajectory* right);
  virtual ~LBNETrajectory();

  inline void* operator new(size_t);
  inline void  operator delete(void*);
  inline int operator == (const LBNETrajectory& right) const
  {return (this==&right);} 

  G4int         GetTrackID() const         override { return fTrackID; }
  G4int         GetParentID() const        override { return fParentID; }
  G4String      GetParticleName() const    override { return fParticleName; }
  G4double      GetCharge() const          override { return fPDGCharge; }
  G4int         GetPDGEncoding() const     override { return fPDGEncoding; }
  G4ThreeVector GetInitialMomentum() const override { return fMomentum; }                            
  G4int         GetPointEntries() const    override { return fPositionRecord->size(); }
  void          ShowTrajectory(std::ostream& o) const            override;
  void          DrawTrajectory() const                           override;
  const std::map<G4String,G4AttDef>* GetAttDefs() const          override;
  std::vector<G4AttValue>*           CreateAttValues() const     override;
  void          AppendStep(const G4Step* aStep)                  override;
  void          MergeTrajectory(G4VTrajectory* secondTrajectory) override;
  
  G4int GetDecayCode() const { return fTrackInformation.GetDecayCode();}
  G4double GetMass() const { return fParticleMass; }
  G4String GetMaterialName(G4int i)const {return (*fMaterialName)[i];}
  G4String GetMaterialName1rst() const { return fMaterialName1rst; }
  G4int GetMaterialNumber1rst() const {return fMaterialNumber1rst;}
  void SetMaterialNumber1rst(G4double matNum) {fMaterialNumber1rst = matNum;}
  G4int GetMaterialNumberLast() const {return fMaterialNumberLast;}
  void SetMaterialNumberLast(G4double matNum) {fMaterialNumberLast = matNum;}  
  G4ThreeVector GetMomentum(G4int i) const { return (*fMomentumRecord)[i]; }
  G4double GetNImpWt() const {return fTrackInformation.GetNImpWt();}
  const G4ThreeVector GetParentMomentumAtThisProduction() const {
    return fTrackInformation.GetParentMomentumAtThisProduction();
  }
  G4int GetPDGNucleus() const { return fPDGNucleus; }
  G4VTrajectoryPoint* GetPoint(G4int i) const { return (*fPositionRecord)[i]; }
  G4ThreeVector GetPolarization() const { return fPolarization;}
  G4String GetPreStepVolumeName(G4int i) const { return (*fPreStepVolume)[i]; }
  void Print() const;
  G4String GetProcessName() const { return fProcessName; }
  G4double GetStepLength(G4int i) const {return (*fStepLength)[i];}
  G4int GetTgen() const { return fTrackInformation.GetTgen();}
  G4double GetTimeStart() const {return fTimeStart;}
  LBNETrackInformation GetTrackInformation() {return fTrackInformation;};
  const G4ThreeVector& GetVertexPosition() const { return fVertexPosition; }
  G4String GetVolName1rst() const {return fVolName1rst;}

private:
  LBNETrajectoryMomentumContainer* fMomentumRecord;
  LBNETrajectoryPointContainer*    fPositionRecord;
  LBNETrackInformation             fTrackInformation;
  G4int                            fEventNo;
  G4int                            fTrackID;
  G4int                            fParentID;
  G4ParticleDefinition*            fParticleDefinition;
  G4String                         fParticleName;
  G4double                         fPDGCharge;
  G4int                            fPDGEncoding;
  G4ThreeVector                    fMomentum;
  G4ThreeVector                    fVertexPosition;
  G4double                         fParticleMass;
  LBNETrajectoryVolumeName*        fPreStepVolume;
  DVec*                            fStepLength;
  G4int	                           fMaterialNumber1rst; // at the first point
  G4String	                   fVolName1rst;        // at the first point
  G4int	                           fMaterialNumberLast; // at the last recorded point
  G4double                         fTimeStart;
  G4ThreeVector                    fPolarization;
  G4int                            fPDGNucleus;    // The nucleus that caused the scatter..
  G4String 			   fProcessName;   // Process name at creation time.
  G4ThreeVector                    fParentMomentumAtThisProduction; //for ppfx...A.Bashyal
  LBNETrajectoryMaterialName*      fMaterialName;  //for ppf....A.Bashyal
  G4String 		           fMaterialName1rst; // First material name where the corresponding track 
                                                       // has been created.
};
extern G4Allocator<LBNETrajectory> myTrajectoryAllocator;

inline void* LBNETrajectory::operator new(size_t)
{
  void* aTrajectory;
  aTrajectory = (void*)myTrajectoryAllocator.MallocSingle();
  return aTrajectory;
}

inline void LBNETrajectory::operator delete(void* aTrajectory)
{
  myTrajectoryAllocator.FreeSingle((LBNETrajectory*)aTrajectory);
}
#endif



