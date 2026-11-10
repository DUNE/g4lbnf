#include "LBNFTrackVolData.hh"

LBNFTrackVolData::LBNFTrackVolData()
  : runID(-1), eventID(-1), trackID(-1),
    x(0.), y(0.), z(0.),
    px(0.), py(0.), pz(0.),
    dx(0.), dy(0.), dz(0.),
    pxpz(0.), pypz(0.), 
    E(0.), mass(0.),
    prodX(0.), prodY(0.), prodZ(0.),
    prodPx(0.), prodPy(0.), prodPz(0.),
    prodDX(0.), prodDY(0.), prodDZ(0.),
    pdg(0), impWeight(1),
    edep(0), dL(0), dedx(0),
    processID(0), processName("NA")
{}

LBNFTrackVolData::~LBNFTrackVolData()
{}

void LBNFTrackVolData::Reset()
{
  runID = eventID = trackID = -1;
  x = y = z = 0.;
  px = py = pz = 0.;
  dx = dy = dz = 0.;
  pxpz = pypz =0;
  E = 0.;
  mass = 0.;
  prodX = prodY = prodZ = 0;
  prodPx = prodPy = prodPz = 0;
  prodDX = prodDY = prodDZ = 0;
  pdg = processID = 0;
  impWeight = 1;
  edep = dL = dedx = 0;
  processName = "NA";
}

const std::map<G4String, G4int>& LBNFTrackVolData::GetProcessMap()
{
  static const std::map<G4String, G4int> processMap = {
    {"alphaInelastic",            1},
    {"AntiLambdaInelastic",       2},
    {"AntiNeutronInelastic",      3},
    {"AntiProtonInelastic",       4},
    {"AntiSigmaMinusInelastic",   5},
    {"AntiSigmaPlusInelastic",    6},
    {"AntiXiMinusInelastic",      7},
    {"Decay",                     8},
    {"hadElastic",                9},
    {"KaonPlusInelastic",        10},
    {"KaonMinusInelastic",       11},
    {"KaonZeroLInelastic",       12},
    {"KaonZeroSInelastic",       13},
    {"LambdaInelastic",          14},
    {"NeutronInelastic",         15},
    {"PionMinusInelastic",       16},
    {"PionPlusInelastic",        17},
    {"ProtonInelastic",          18},
    {"SigmaMinusInelastic",      19},
    {"SigmaPlusInelastic",       20},
    {"XiMinusInelastic",         21},
    {"XiZeroInelastic",          22},
    {"tInelastic",               23},

  };
  return processMap;
}

G4int LBNFTrackVolData::GetProcessID(const G4String& processName)
{
  const auto& processMap = GetProcessMap();
  auto it = processMap.find(processName);
  if (it != processMap.end()) {
    return it->second;
  }
  return 25; // unknown / unmapped process
}
