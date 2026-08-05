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

  // Reset all members to default values (call at the start of each event)
  void Reset();

  static G4int GetProcessID(const G4String& processName);

  // Ntuple data memebers
  int    runID;
  int    eventID;
  int    trackID;
  
  double x,  y,  z;    // position
  double px, py, pz;   // momentum components
  double dx, dy, dz;   // momentum directions
  double pxpz, pypz;   
  double E;            // energy
  double mass;         // particle mass
  double prodX,  prodY,  prodZ;    // production position
  double prodPx, prodPy, prodPz;   // production momentum components
  double prodDX, prodDY, prodDZ;   // production momentum components
  int    pdg;
  int    impWeight;
  double edep, dL, dedx;
  
  int    processID;    // encoded process ID (see GetProcessID)
  std::string processName;
  
private:
  static const std::map<G4String, G4int>& GetProcessMap();
};

#endif
