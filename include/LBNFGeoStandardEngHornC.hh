#ifndef LBNFGEOSTANDARDENGHORNC_HH
#define LBNFGEOSTANDARDENGHORNC_HH 1

#include "LBNFGeoComponent.hh"

class G4MagneticField;
class G4FieldManager;

class LBNFGeoStandardEngHornC : public LBNFGeoComponent {
public:
  explicit LBNFGeoStandardEngHornC(const G4String& instanceName);

  void Construct(G4LogicalVolume* motherLV) override;
  void ConstructSDandField() override;
  
private:
  G4double fRadius;
  G4double fLength;

  std::unique_ptr<G4MagneticField> fField;
  std::unique_ptr<G4FieldManager> fFieldManager;

  //below copied from all g4lbnf to get things running. not sure if any is really needed.
  std::vector<int> fUseHornsPolyNumInnerPts;
  std::vector< std::vector<G4ThreeVector> > fHornsPolyListRinThickZVects;
  std::vector< std::vector<double> > fMotherHornsAllLengths; // [0] is the most upstream length.
  std::vector< std::vector<double> > fMotherHornsAllRads;
  std::vector<double> fHornsPolyOuterRadius;
  std::vector<double> fHornsPolyZStartPos;
  
  inline void SetUseHornsPolyNumInnerPts(size_t hornNumber, size_t nElem)  { 
     if (hornNumber > 5) {
       G4Exception("SetUseHornsPolyNumInnerPts",  " ", FatalErrorInArgument, "Valid Number are 1, 2, 3, 4 or 5 ");
     }
     fUseHornsPolyNumInnerPts[hornNumber-1] = nElem; 
     fHornsPolyListRinThickZVects[hornNumber-1].resize(nElem);
     fMotherHornsAllLengths[hornNumber-1].resize(nElem);
     fMotherHornsAllRads[hornNumber-1].resize(nElem);
  }
  inline void SetHornsPolyInnerThreeVect(size_t hornNumber, size_t iP, G4ThreeVector vVal) {
     if (hornNumber > 5) {
       G4Exception("SetUseHornsPolyInnerThreeVect",  " ", FatalErrorInArgument, "Valid Number are 1, 2, 3, 4 or 5 ");
     } 
     if (fHornsPolyListRinThickZVects[hornNumber-1].size() < iP) {
        size_t numMiss = iP - fHornsPolyListRinThickZVects[hornNumber-1].size();
        for (size_t ipp = 0; ipp != numMiss; ipp++) { 
          G4ThreeVector vNew; vNew[0] = 40.;  vNew[1] = 2; vNew[2] = 400.;
          fHornsPolyListRinThickZVects[hornNumber-1].push_back(vNew); 
        }
      }
      for (size_t kv=0; kv != 3; kv++) 
           fHornsPolyListRinThickZVects[hornNumber-1][iP][kv] = vVal[kv];
  }
 inline void SetHornsPolyOuterRadius(size_t hornNumber, double r) {
     if (hornNumber > 5) {
       G4Exception("SetUseHornsPolyOuterRadius",  " ", FatalErrorInArgument, "Valid Number are 1, 2, 3, 4 or 5 ");
     } 
     fHornsPolyOuterRadius[hornNumber-1] = r;
  }
  inline void SetHornsPolyZStartPos(size_t hornNumber, double z) {
     if (hornNumber > 5) {
       G4Exception("SetUseHornsPolyZStartPos",  " ", FatalErrorInArgument, "Valid Number are 1, 2, 3, 4 or 5 ");
     } 
     if ((hornNumber == 1) && (std::abs(z) > 5.0*CLHEP::mm)) {
       std::ostringstream mStrStr; mStrStr << " The Z start of the 1rst simple Horn must be at zero. Found value : " << z;
       std::string mStr(mStrStr.str()); 
       G4Exception("SetUseHornsPolyZStartPos",  " ", FatalErrorInArgument, mStr.c_str());
     } 
     
     fHornsPolyZStartPos[hornNumber-1] = z;
     
  }
    inline double GetHornsPolyZStartPos(size_t iH) const {
     if ((iH < 1) || (iH > fHornsPolyZStartPos.size()+1)) {
       G4cout<<"Horn "<<iH<<" out of "<<fHornsPolyZStartPos.size()<<G4endl;
       G4Exception("GetHornsPolyZStartPos",  " ", FatalErrorInArgument, "Illegal Horn number");

      }   
     
    return fHornsPolyZStartPos[(iH-1)];
  }



  
};

#endif
