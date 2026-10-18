#include "LBNETrackInformation.hh"
#include "LBNFLogger.hh"
#include "G4VProcess.hh"

G4Allocator<LBNETrackInformation> aTrackInformationAllocator;

LBNETrackInformation::LBNETrackInformation()
  :fDecayCode(0),
   fTGen(0),
   fNimpwt(1.0),
   fPerfectFocusingFlag(0),
   fParentMomentumAtThisProduction(0.0,0.0,0.0),
   fExtraMuProcessFlag(0),
   fPDGNucleus(0)
{
}

void LBNETrackInformation::Print() const
{
  LOG_INFO << "Track information:";
  LOG_INFO << "\tdecay code                     = " << fDecayCode;
  LOG_INFO << "\ttgen                           = " << fTGen;
  LOG_INFO << "\tnimpwt                         = " << fNimpwt;
  LOG_INFO << "\tPerfect Focusing flag          = " << fPerfectFocusingFlag;
  LOG_INFO << "\tMultiple muon decay flag       = " << fExtraMuProcessFlag;
  LOG_INFO << "\tParentMomentumAtThisProduction = " << fParentMomentumAtThisProduction;
}
