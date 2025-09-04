//
// LBNETrackInformation.hh
//
#ifndef LBNETrackInformation_h
#define LBNETrackInformation_h 1

#include "globals.hh"
#include "G4ThreeVector.hh"
#include "G4ParticleDefinition.hh"
#include "G4Track.hh"
#include "G4Allocator.hh"
#include "G4VUserTrackInformation.hh"

class LBNETrackInformation : public G4VUserTrackInformation 
{
  public:
    LBNETrackInformation();
    LBNETrackInformation(const LBNETrackInformation* aTrackInfo);
    LBNETrackInformation(const LBNETrackInformation& aTrackInfo);
    LBNETrackInformation(LBNETrackInformation* aTrackInfo);
    LBNETrackInformation(LBNETrackInformation& aTrackInfo);
    virtual ~LBNETrackInformation();
  
    inline void *operator new(size_t);
    inline void operator delete(void *aTrackInfo);
    LBNETrackInformation & operator =(const LBNETrackInformation& right);
    LBNETrackInformation & operator =(LBNETrackInformation& right);

    inline G4int GetDecayCode() const 
    {return decay_code;}
    inline void SetDecayCode(G4int decaycode)
    {decay_code=decaycode;}
  
    inline G4int GetTgen() const 
    {return tgen;}
    inline void SetTgen(G4int tgeneration)
    {tgen=tgeneration;}

    inline G4double GetNImpWt() const 
    {return Nimpwt;}
    inline void SetNImpWt(G4double nimpweight)
    {Nimpwt=nimpweight;}
    
    void Print() const;

  void Print(const G4Track *aTrack) const;
  inline G4ThreeVector GetParentMomentumAtThisProduction() const {
        return fParentMomentumAtThisProduction;
    }
   
    inline void SetParentMomentumAtThisProduction( G4ThreeVector mom) {
        fParentMomentumAtThisProduction = mom;
    }
  private:
    G4int              decay_code;
    G4int              tgen;
    G4double           Nimpwt;
    G4int              fPerfectFocusingFlag;
    G4ThreeVector      fParentMomentumAtThisProduction;
    G4int              fExtraMuProcessFlag;
    
  public:
  
     inline int GetPFFlag() const { return  fPerfectFocusingFlag; } 
     inline void SetPFFlag(int f) { fPerfectFocusingFlag = f; }
     inline int GetExtraMuProcessFlag() const { return fExtraMuProcessFlag; }
     inline void SetExtraMuProcessFlag(int f) {fExtraMuProcessFlag = f; }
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

