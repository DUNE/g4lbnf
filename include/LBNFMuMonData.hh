#ifndef LBNFMuMonData_h
#define LBNFMuMonData_h 1

#include "globals.hh"
#include "TObject.h"
#include <map>
#include <vector>

// Container class for muon monitor data
class LBNFMuMonData 
{
  public:
    LBNFMuMonData();
    ~LBNFMuMonData();

    // Reset all members to default values (call at the start of each event)
  void Reset();
  void Resize(int size);
  
  int        run;
  int        event;
  int        np;
  std::vector<std::vector<int> >    ID;
  std::vector<std::vector<int> >    PDG;
  std::vector<std::vector<bool> >   alcoveBool;
  std::vector<std::vector<double> > impwt;
  std::vector<std::vector<double> > x,y,z,t;
  std::vector<std::vector<double> > E, m, px, py, pz;
  std::vector<std::vector<double> > startx, starty, startz;
  std::vector<std::vector<double> > startE, startPxDir, startPyDir, startPzDir; // Chinmay Murthy 20250715
  std::vector<std::vector<double> > cosTheta;
  std::vector<std::vector<double> > dEdx, dEdx_ion, edep, edep_ion;
  std::vector<std::vector<int> >    nsteps;
  std::vector<std::vector<int> >    ParID;
  std::vector<std::vector<int> >    parPDG;
  std::vector<std::vector<double> > parX, parY, parZ;
  std::vector<std::vector<double> > parE, parPX, parPY, parPZ;
  std::vector<std::vector<int> >    isExtra; // Chinmay Murthy 20250715

};

#endif
