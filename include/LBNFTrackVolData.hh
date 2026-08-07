#ifndef LBNFTRACKVOLDATA
#define LBNFTRACKVOLDATA 1

#include "globals.hh"
#include <map>
#include <vector>
#include <string>

// Container class for Tracking Plane (Volume) ntuples
class LBNFTrackVolData
{
public:
  LBNFTrackVolData();
  ~LBNFTrackVolData();

  void Reset();

  static G4int GetProcessID(const G4String& processName);

  // Ntuple data memebers
  int    runID;
  int    eventID;
  int    trackID;
  
  double x,  y,  z;                // position
  double px, py, pz;               // momentum components
  double dx, dy, dz;               // momentum directions
  double pxpz, pypz;               // px/pz, py/pz
  double E;                        // energy
  double mass;                     // particle mass
  double prodX,  prodY,  prodZ;    // production position
  double prodPx, prodPy, prodPz;   // production momentum components
  double prodDX, prodDY, prodDZ;   // production momentum directions
  int    pdg;                      // pdg code
  int    impWeight;                // importance weight
  double edep, dL, dedx;           // energy deposited, dx, de/dx  
  int    processID;                // encoded process ID (see GetProcessID)
  std::string processName;         // geant4 process name
  
private:
  static const std::map<G4String, G4int>& GetProcessMap();
};

#endif
