#pragma once

#include <string>
#include <map>

#include "TH1D.h"
#include "TH2D.h"
#include "TH3D.h"
#include "TGraph.h"

#include "config.h"

struct histpackage_t
{
  config_t cfg;
  std::vector<std::string> filelist;
  std::map<std::pair<std::string, std::string>, TGraph* > xsecmap;
  int rndSeed;
  std::map<std::string, TH1D*> hFlux; //{nu}
  std::map<std::pair<std::string, std::string>, TH1D* > hEvents;  //{nu, xsec}
  std::map<std::pair<std::string, std::string>, TH1D* > hFluxPar; //{nu, par}
  std::map<std::pair<std::string, std::string>, TH1D* > hFluxSec; //{nu, sec}
  TH3D* hXYE;
  TH2D* hXY[3];
  double POT;
};

//thread function (has to be void* since root uses this to determine if it is detached or non-detached thread)  
void* FillHist(void* hp);

std::vector<std::string> GetFileList(std::string searchpath);
  
std::map<std::pair<std::string, std::string>, TGraph* > LoadXSec(config_t cfg);


