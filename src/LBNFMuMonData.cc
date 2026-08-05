#include "LBNFMuMonData.hh"
#include "LBNFLogger.hh"

LBNFMuMonData::LBNFMuMonData()
{
  Reset();
}

LBNFMuMonData::~LBNFMuMonData()
{}

void LBNFMuMonData::Reset()
{
  run   = -1;
  event = -1;
  np    =  0;
  alcoveBool.clear();
  ID.clear();
  PDG.clear();
  impwt.clear();
  x.clear();
  y.clear();
  z.clear();
  t.clear();
  E.clear();
  m.clear();
  px.clear();
  py.clear();
  pz.clear();
  startE.clear();
  startx.clear();
  starty.clear();
  startz.clear();
  startPxDir.clear();
  startPyDir.clear();
  startPzDir.clear();
  cosTheta.clear();
  dEdx.clear();
  dEdx_ion.clear();
  edep.clear();
  edep_ion.clear();
  nsteps.clear();
  ParID.clear();
  parPDG.clear();
  parX.clear();
  parY.clear();
  parZ.clear();
  parE.clear();
  parPX.clear();
  parPY.clear();
  parPZ.clear();
  isExtra.clear();
  
}
void LBNFMuMonData::Resize(int size)
{
  int currSize=ID.size();
  if (size<currSize) {
    LOG_ERROR<<"Can't resize from "<<currSize<<" to "<<size; 
    return;
  }  
  for (int i = 0; i<size-currSize; i++) {
    alcoveBool.resize(size, std::vector<bool>(3, false));
    ID.resize(size, std::vector<int>(3, false));
    PDG.resize(size, std::vector<int>(3, false));
    impwt.resize(size, std::vector<double>(3, false));
    x.resize(size, std::vector<double>(3, false));
    y.resize(size, std::vector<double>(3, false));
    z.resize(size, std::vector<double>(3, false));
    t.resize(size, std::vector<double>(3, false));
    E.resize(size, std::vector<double>(3, false));
    m.resize(size, std::vector<double>(3, false));
    px.resize(size, std::vector<double>(3, false));
    py.resize(size, std::vector<double>(3, false));
    pz.resize(size, std::vector<double>(3, false));
    startE.resize(size, std::vector<double>(3, false));
    startx.resize(size, std::vector<double>(3, false));
    starty.resize(size, std::vector<double>(3, false));
    startz.resize(size, std::vector<double>(3, false));
    startPxDir.resize(size, std::vector<double>(3, false));
    startPyDir.resize(size, std::vector<double>(3, false));
    startPzDir.resize(size, std::vector<double>(3, false));
    cosTheta.resize(size, std::vector<double>(3, false));
    dEdx.resize(size, std::vector<double>(3, false));
    dEdx_ion.resize(size, std::vector<double>(3, false));
    edep.resize(size, std::vector<double>(3, false));
    edep_ion.resize(size, std::vector<double>(3, false));
    nsteps.resize(size, std::vector<int>(3, false));
    ParID.resize(size, std::vector<int>(3, false));
    parPDG.resize(size, std::vector<int>(3, false));
    parX.resize(size, std::vector<double>(3, false));
    parY.resize(size, std::vector<double>(3, false));
    parZ.resize(size, std::vector<double>(3, false));
    parE.resize(size, std::vector<double>(3, false));
    parPX.resize(size, std::vector<double>(3, false));
    parPY.resize(size, std::vector<double>(3, false));
    parPZ.resize(size, std::vector<double>(3, false));
    isExtra.resize(size, std::vector<int>(3, false));
  }
}
