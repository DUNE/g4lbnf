#pragma once

#include <stdexcept>

#include <boost/tokenizer.hpp>
#include <boost/lexical_cast.hpp>

struct config_t {
  std::string searchpath;
  std::string outputfn;
  double userPOT=0;
  bool countPOT=true;
  int nredecay=1;
  double rDet=0;
  std::string strdetdim;
  std::vector<double> detdim;
  std::string strdetpos;
  std::vector<double> detpos;
  int nbins=80; //number of bins in histogram
  double emax=10; //histogram max energy (GeV)
  std::string xsectgt="Ar40"; //hardcoded for Argon. Need to change the xsec_factor if using different target.
  //xsecfactor=1kt/m(Ar) * (1e-38cm^2) * (1e-4cm^2/m^)
  //              ^             ^              ^
  //           number of     units of       convert to m^2
  //           targets       pol. function
  double xsecfactor=1000000./(40.*1.66e-27)*(1e-38)*(1e-4); //this depends on xsectgt and is also hardcoded here
  std::string xsecfile;
  std::string strxseclist;
  std::vector<std::string> xseclist;
  int nthread=1;
  std::vector<std::string> nulist; //list of neutrinos for histograms
  std::vector<std::string> nupar; //list of nu parents when breaking down flux (at least has to be {"other"})
  std::vector<std::string> tgtsec; //list of secondaries produced in p+C when breaking down flux
  bool isInit=false;
  
  void Init()
  {
    if (rDet>0 && strdetdim!="")
      throw std::runtime_error("Specify either detector radius or detector dimensions, not both.");
    if (nthread<1 || nthread>8)
      throw std::runtime_error("Number of threads should be between 1 and 8.");

    boost::char_separator<char> sep(", ");
    if (strdetdim!="") {
      detdim.clear();
      boost::tokenizer<boost::char_separator<char>> tokdim(strdetdim, sep);
      for (const auto& token : tokdim) {
	detdim.push_back(boost::lexical_cast<int>(token));
      }
      if (detdim.size()!=3) 
	throw std::runtime_error("If specified 3 dimensions are needed for detector size, found "+std::to_string(detdim.size()));
    }
    if (strdetpos!="") {
      detpos.clear();
      boost::tokenizer<boost::char_separator<char>> tokpos(strdetpos, sep);
      for (const auto& token : tokpos) {
	//detpos.push_back(boost::lexical_cast<int>(token));
  detpos.push_back(boost::lexical_cast<double>(token));
      }
      if (detpos.size()!=3) 
	throw std::runtime_error("Need 3 coordinates for detector position, found "+std::to_string(detpos.size()));
    }
    if (xsecfile!="") {
      boost::tokenizer<boost::char_separator<char>> tokpos(strxseclist, sep);
      for (const auto& token : tokpos) 
	xseclist.push_back(boost::lexical_cast<std::string>(token));
    }
    
    if (userPOT!=0) {
      std::cout<<"Setting countPOT to false since userPOT="<<userPOT<<"!"<<std::endl;
      countPOT=false;
    }
    isInit=true;
  }
  
  void Print()
  {
    if (!isInit) {
      std::cout<<"Not initialized yet. Run Init() before Print()."<<std::endl;
      return;
    }
    std::cout<<std::string(10, '*')<<"  Config  "<<std::string(10, '*') <<std::endl;
    std::cout<<"searchpath: "<<searchpath<<std::endl;
    std::cout <<"detector position (x,y,z cm): "<<detpos[0]<<", "<<detpos[1]<<", "<<detpos[2]<<std::endl;
    if (rDet>0)
      std::cout<<"rDet (cm): "<<rDet<<std::endl;
    else if (strdetdim!="")
      std::cout<<"detector dimension (w,h,d cm): "<<detdim[0]<<", "<<detdim[1]<<", "<<detdim[2]<<std::endl;
    else
      std::cout<<"No smearing over any area/volume applied. Flux calculated exactly at detector location."<<std::endl;

    std::cout<<"nbins: "<<nbins<<std::endl;
    std::cout<<"hist max energy (GeV): "<<emax<<std::endl;
    
    std::cout <<"nredecays: "<<nredecay<<std::endl;
    if (countPOT)
      std::cout <<"POT will be calculated from dkmetatree"<<std::endl;
    else
      std::cout <<"POT: "<<userPOT<<std::endl;

    if (xsecfile!="") {
      std::cout<<"xsecfile: "<<xsecfile<<std::endl;
      std::cout<<"xseclist: "<<strxseclist<<std::endl;
    }
    std::cout<<"output file: "<<outputfn<<std::endl;
    std::cout<<std::string(30, '*') <<std::endl;
  }
};

