#ifndef LBNETrackInformation_h
#define LBNETrackInformation_h 1

#include <vector>
#include <map>

#include "G4ThreeVector.hh"
#include "G4Allocator.hh"
#include "G4VUserTrackInformation.hh"

class LBNETrackInformation : public G4VUserTrackInformation 
{
public:
  LBNETrackInformation();
  
  inline void *operator new(size_t);
  inline void operator delete(void *aTrackInfo);

  G4int         GetDecayCode() const {return fDecayCode;}
  void          SetDecayCode(G4int code) {fDecayCode=code;}
  G4int         GetTgen() const {return fTGen;}
  void          SetTgen(G4int tgen) {fTGen=tgen;}
  G4double      GetNImpWt() const {return fNimpwt;}
  void          SetNImpWt(G4double nimpwt) {fNimpwt=nimpwt;}
  int           GetPFFlag() const { return  fPerfectFocusingFlag; } 
  void          SetPFFlag(int f) { fPerfectFocusingFlag = f; }
  int           GetExtraMuProcessFlag() const { return fExtraMuProcessFlag; }
  void          SetExtraMuProcessFlag(int f) {fExtraMuProcessFlag = f; }
  G4int         GetPDGNucleus() const {return fPDGNucleus;}
  void          SetPDGNucleus(G4int pdg) {fPDGNucleus=pdg;}
  G4ThreeVector GetParentMomentumAtThisProduction() const {
    return fParentMomentumAtThisProduction;
  }
  void SetParentMomentumAtThisProduction( G4ThreeVector mom) {
    fParentMomentumAtThisProduction = mom;
  }
  std::map<G4String, G4double> GetEdep() const {return fEdep;};
  G4double GetEdep(G4String volName) const {
    auto it = fEdep.find(volName);
    return (it != fEdep.end()) ? it->second : 0;
  }
  std::map<G4String, G4double> GetPathLength() const {return fPathLength;};
  G4double GetPathLength(G4String volName) const {
    auto it = fPathLength.find(volName);
    return (it != fPathLength.end()) ? it->second : 0;
  }

  void AddStep(G4String volName, G4double edep, G4double dx) {
    if (fEdep.find(volName) == fEdep.end()) {
      fEdep[volName] = 0;
      fPathLength[volName] = 0;
    }
    fEdep[volName]+=edep;
    fPathLength[volName]+=dx;
  };
  void Print() const;
  
private:
  G4int              fDecayCode;
  G4int              fTGen;
  G4double           fNimpwt;
  G4int              fPerfectFocusingFlag;
  G4ThreeVector      fParentMomentumAtThisProduction;
  G4int              fExtraMuProcessFlag;
  G4int              fPDGNucleus; // target nucleus of the interaction that created this track, set at stacking
  std::map<G4String, G4double> fEdep; // keep track of deposited energy in given volume
  std::map<G4String, G4double> fPathLength; // keep track of path length in given volume

};

extern G4Allocator<LBNETrackInformation> aTrackInformationAllocator;

inline void* LBNETrackInformation::operator new(size_t)
{ void* aTrackInfo;
  aTrackInfo = (void*)aTrackInformationAllocator.MallocSingle();
  return aTrackInfo;
}

inline void LBNETrackInformation::operator delete(void *aTrackInfo)
{ aTrackInformationAllocator.FreeSingle((LBNETrackInformation*)aTrackInfo);}

#endif

