#include <iostream>
#include <glob.h>
#include <algorithm>

#include "beamHist.h"
#include "particleTable.h"

#include "TFile.h"
#include "TChain.h"
#include "TTree.h"
#include "TRandom3.h"
#include "TVector3.h"
#include "TThread.h"

#include "dk2nu/tree/dk2nu.h"
#include "dk2nu/tree/dkmeta.h"
#include "dk2nu/tree/calcLocationWeights.h"

#include <boost/program_options.hpp>

using namespace std;
using namespace boost::program_options;

int main(int ac, char* av[])
{
  config_t cfg;
  cfg.nulist = {"nu_e","nu_e_bar","nu_mu","nu_mu_bar"};
  cfg.nupar  = {"piplus","piminus","kplus","kminus","k0l","muplus","muminus","other"};
  cfg.tgtsec = {"piplus","piminus","kplus","kminus","k0l","muplus","muminus","p","n","other"};
  
  options_description opt("Options");
  opt.add_options()
    ("help,h", "Print help message")
    ("input,i",value<string>(&cfg.searchpath)->required(),"Path pattern for input files. Put it in quotes or escape *.")
    ("output,o",value<string>(&cfg.outputfn)->default_value("hist.root"),"Output file name.")
    ("pot,p",value<double>(&cfg.userPOT),"POT used for normalization (overides counting using info in meta tree and speeds up process). \nTotal POT should be given (number of files X POT per file).")
    ("nredecays,N",value<int>(&cfg.nredecay)->default_value(1.),"Number of redecays.")
    ("nbins,n",value<int>(&cfg.nbins)->default_value(80),"Number of energy bins.")
    ("emax,e",value<double>(&cfg.emax)->default_value(10.),"Energy range for histograms.")
    ("detector-radius,r",value<double>(&cfg.rDet)->default_value(0.),"Detector radius (in cm). If specified flux is calculated through disk.")
    ("detector-dims,d",value<string>(&cfg.strdetdim),"Detector dimensions (x,y,z) (in cm). If specified flux is calculated through the box with detector-dims dimensions centered at given detector-position.")
    ("detector-position,x",value<string>(&cfg.strdetpos)->default_value("0 0 57400"),"Detector position (x,y,z) (in cm). For example -x \"0 0 57400\".")
    ("xsec-graph-file",value<string>(&cfg.xsecfile),"The event rates are calculated when genie file with cross section graphs is provided. Histograms are filled for each cross section given with xsec-list option. (when genie is setup the graph file usually can be found here $GENIEXSECPATH/xsec_graphs.root)")
    ("xsec-list",value<string>(&cfg.strxseclist)->default_value("tot_cc,tot_nc"),"List of cross sections that are loaded from xsec-graph-file and used to calculate event rates.")
    ("thread,t",value<int>(&cfg.nthread)->default_value(1),"Number of threads to run. (max set to 8)");
  variables_map vm;
  
  try {
    store(parse_command_line(ac,av,opt),vm);
    if (vm.count("help")) {
      cerr<<opt<<endl;
      return 0;
    }
    notify(vm);
    cfg.Init();
  } catch (error& e) {
    cerr << e.what()<<endl<<endl;
    return 1;
  }
  cfg.Print();
  
  auto xsecmap=LoadXSec(cfg);
  if (xsecmap.size()==0)
    cfg.xseclist.clear();
  auto filelist=GetFileList(cfg.searchpath);
  
  std::cout<<"Starting "<<cfg.nthread<<" threads"<<std::endl;
  TThread::Initialize();
  std::vector<TThread*> t(cfg.nthread);
  std::vector<histpackage_t*> hp(cfg.nthread);

  //prepare filelists for each thread
  std::vector<std::vector<string>> tfl(cfg.nthread);
  while (filelist.size()>0) {
    for (int i=0;i<cfg.nthread;i++) {
      if (filelist.size()>0) {
	tfl[i].push_back(filelist.back());
	filelist.pop_back();
      }
    }
  }
  
  for (int i=0;i<cfg.nthread;i++) {
    hp[i]=new histpackage_t();
    hp[i]->filelist=tfl[i];
    hp[i]->cfg=cfg;
    hp[i]->rndSeed=i;
    hp[i]->xsecmap=xsecmap;
    
    t[i]=new TThread(Form("Thread_%i",i),FillHist, (void*) hp[i]);
    t[i]->Run();
  }
  TThread::Ps();
  for (int i=0;i<cfg.nthread;i++) 
    t[i]->Join();
  
  //add histograms from other threads to the first thread
  for (int i=1;i<cfg.nthread;i++) {
    for (auto nu : cfg.nulist) {
      hp[0]->hFlux[nu]->Add(hp[i]->hFlux[nu]);
      for ( auto xs : cfg.xseclist ) {
	hp[0]->hEvents[{nu,xs}]->Add(hp[i]->hEvents[{nu,xs}]);
      }
      for (auto par : cfg.nupar) {
	hp[0]->hFluxPar[{nu,par}]->Add(hp[i]->hFluxPar[{nu,par}]);
      }
      for (auto sec : cfg.tgtsec) {
	hp[0]->hFluxSec[{nu,sec}]->Add(hp[i]->hFluxSec[{nu,sec}]);
      } 
    }
    hp[0]->POT+=hp[i]->POT;
    if ( cfg.rDet>0 || std::any_of(cfg.detdim.begin(),cfg.detdim.end(),[](double d) {return d>0;}) ) {
      hp[0]->hXYE->Add(hp[i]->hXYE);
      for (int j=0;j<3;j++) 
	hp[0]->hXY[j]->Add(hp[i]->hXY[j]);
    }
  }
  
  double totPOT=cfg.countPOT ? hp[0]->POT : cfg.userPOT;
  std::cout<<"Total POT: "<<totPOT<<std::endl;

  //scale to reference POT (1.1e21 <- 1 year 1.2MW beam)
  for (auto nu : cfg.nulist) {
    hp[0]->hFlux[nu]->Scale(1.1e21/totPOT,"width");
    for ( auto xs : cfg.xseclist )
      hp[0]->hEvents[{nu,xs}]->Scale(1.1e21/totPOT,"width");
    for (auto par : cfg.nupar) {
      hp[0]->hFluxPar[{nu,par}]->Scale(1.1e21/totPOT,"width");
    }
    for (auto sec : cfg.tgtsec) {
      hp[0]->hFluxSec[{nu,sec}]->Scale(1.1e21/totPOT,"width");
    } 
  }

  //write histograms to file
  TFile fout(cfg.outputfn.c_str(),"RECREATE");
  TTree *meta = new TTree("meta", "Meta Data");
  meta->Branch("inputpath",&cfg.searchpath);
  meta->Branch("detpos",&cfg.detpos);
  meta->Branch("detdim",&cfg.detdim);
  meta->Branch("rdet",&cfg.rDet);
  meta->Branch("nbins",&cfg.nbins);
  meta->Branch("emax",&cfg.emax);
  meta->Branch("detmat",&cfg.xsectgt);
  meta->Branch("xseclist",&cfg.xseclist);
  meta->Branch("POT",&totPOT);

  meta->Fill();
  meta->Write();

  for (auto nu : cfg.nulist) {
    TDirectory* nufluxdir=fout.mkdir((nu+"_flux").c_str());
    nufluxdir->cd();
    hp[0]->hFlux[nu]->Write();
    for (auto par : cfg.nupar) {
      hp[0]->hFluxPar[{nu,par}]->Write();
    }
    for (auto sec : cfg.tgtsec) {
      hp[0]->hFluxSec[{nu,sec}]->Write();
    }
  }
  if ( xsecmap.size()>0 ) {
    for (auto nu : cfg.nulist) {
      TDirectory* nuevtsdir=fout.mkdir((nu+"_evts").c_str());
      nuevtsdir->cd();
      for (auto xs : cfg.xseclist ) {
	hp[0]->hEvents[{nu,xs}]->Write();
      }
    }
    TDirectory* xsecdir=fout.mkdir("xsec");
    xsecdir->cd();
    for (const auto& [key, xsec] : xsecmap ) {
	xsec->Write((key.first+"_"+key.second).c_str());
    }
  }
  if ( cfg.rDet>0 || std::any_of(cfg.detdim.begin(),cfg.detdim.end(),[](double d) {return d>0;}) ) {
    fout.cd();
    hp[0]->hXYE->Write();
    hp[0]->hXY[0]->Write();
    hp[0]->hXY[1]->Write();
    hp[0]->hXY[2]->Write();
  }
    
  fout.Close();

  return 0;
}

void* FillHist(void* hpvoid)
{
  histpackage_t* hp=(histpackage_t*) hpvoid;
  TThread::Lock();
  TChain* dk2nuTree=new TChain("dk2nuTree");
  TChain* dkmetaTree=NULL;
  if (hp->cfg.countPOT)
    dkmetaTree=new TChain("dkmetaTree");
  for (auto ifile : hp->filelist) {
    dk2nuTree->Add(ifile.c_str());
    if (dkmetaTree)
      dkmetaTree->Add(ifile.c_str());
  }

  bsim::Dk2Nu*  dk2nu  = new bsim::Dk2Nu;
  dk2nuTree->SetBranchAddress("dk2nu",&dk2nu);
  bsim::DkMeta* dkmeta  = new bsim::DkMeta;
  if (dkmetaTree)
    dkmetaTree->SetBranchAddress("dkmeta",&dkmeta);

  TThread::UnLock();

  Long64_t ientry=0;
  hp->POT=0;
  if (dkmetaTree) {
    while (dkmetaTree->GetEntry(ientry++)) {
      hp->POT+=dkmeta->pots;
    }
  }
  hp->POT*=hp->cfg.nredecay;
  std::cerr<<"Thread "<<hp->rndSeed<<" POT "<<hp->POT<<std::endl;
  TRandom3 rndmno;
  rndmno.SetSeed(hp->rndSeed);  
  std::string suffix="";
  if (hp->rndSeed>0) 
    suffix=Form("_%i",hp->rndSeed);
  TThread::Lock();

  double hw=hp->cfg.rDet;
  double hh=hp->cfg.rDet;
  double hl=1.;
  if (hp->cfg.detdim.size()==3) {
    hw=hp->cfg.detdim[0]/2.;
    hh=hp->cfg.detdim[1]/2.;
    hl=hp->cfg.detdim[2]/2.;    
  }
  
  hp->hXYE=new TH3D(Form("hXYE%s",suffix.c_str()),Form("Neutrino vertices at r=(%f,%f,%f)cm;x (cm);y (cm);E (GeV)",hp->cfg.detpos[0],hp->cfg.detpos[1],hp->cfg.detpos[2]), 100,-hw,hw, 100,-hh,hh, hp->cfg.nbins,0,hp->cfg.emax);
  hp->hXY[0] = new TH2D(Form("hXYPlane%s",suffix.c_str()),Form("X:Y position at r=(%0.2f,%0.2f,%0.2f)cm;x (cm);y (cm)",hp->cfg.detpos[0],hp->cfg.detpos[1],hp->cfg.detpos[2]),100,-hw,hw,100,-hh,hh);
  hp->hXY[1] = new TH2D(Form("hXZPlane%s",suffix.c_str()),Form("Z:X position at r=(%0.2f,%0.2f,%0.2f)cm;z (cm);x (cm)",hp->cfg.detpos[0],hp->cfg.detpos[1],hp->cfg.detpos[2]),100,-hl,hl,100,-hw,hw);
  hp->hXY[2] = new TH2D(Form("hYZPlane%s",suffix.c_str()),Form("Z:Y position at r=(%0.2f,%0.2f,%0.2f)cm;z (cm);y (cm)",hp->cfg.detpos[0],hp->cfg.detpos[1],hp->cfg.detpos[2]),100,-hl,hl,100,-hh,hh);

  for (auto nu : hp->cfg.nulist) {
    hp->hFlux[nu]=new TH1D(Form("h_%s%s",nu.c_str(),suffix.c_str()),Form("%s (all);Energy %s (GeV);#phi(%s)/GeV/m^{2}/1.1#times10^{21}POT",getParticleNameLtx(nu).c_str(),getParticleNameLtx(nu).c_str(),getParticleNameLtx(nu).c_str()),hp->cfg.nbins,0,hp->cfg.emax);
    hp->hFlux[nu]->Sumw2();
    for (auto xs : hp->cfg.xseclist ) {
      hp->hEvents[{nu,xs}]=new TH1D(Form("h_%s_%s%s",nu.c_str(),xs.c_str(),suffix.c_str()),Form("%s (all);Energy %s (GeV);Events/GeV/1.1#times10^{21}POT/kton",getParticleNameLtx(nu).c_str(),getParticleNameLtx(nu).c_str()),hp->cfg.nbins,0,hp->cfg.emax);
      hp->hEvents[{nu,xs}]->Sumw2();
    }
  }
  for (auto nu : hp->cfg.nulist) {
    for (auto par : hp->cfg.nupar) {
      hp->hFluxPar[{nu,par}]=new TH1D(Form("h_X_%s_%s%s",par.c_str(),nu.c_str(),suffix.c_str()),
				      Form("pC #rightarrow ... #rightarrow %s #rightarrow %s;Energy %s (GeV);#phi(%s)/GeV/m^{2}/1.1#times10^{21}POT",getParticleNameLtx(par).c_str(),getParticleNameLtx(nu).c_str(),getParticleNameLtx(nu).c_str(),getParticleNameLtx(nu).c_str()),hp->cfg.nbins,0,hp->cfg.emax);
      hp->hFluxPar[{nu,par}]->Sumw2();
    }
    for (auto sec : hp->cfg.tgtsec) {
      hp->hFluxSec[{nu,sec}]=new TH1D(Form("h_%s_X_%s%s",sec.c_str(),nu.c_str(),suffix.c_str()),
				      Form("pC #rightarrow %s #rightarrow ... #rightarrow %s;Energy %s (GeV);#phi(%s)/GeV/m^{2}/1.1#times10^{21}POT",getParticleNameLtx(sec).c_str(),getParticleNameLtx(nu).c_str(),getParticleNameLtx(nu).c_str(),getParticleNameLtx(nu).c_str()),hp->cfg.nbins,0,hp->cfg.emax);
      hp->hFluxSec[{nu,sec}]->Sumw2();
    }
  }
  TThread::UnLock();

  ientry=0;
  cout<<"Thread "<<hp->rndSeed<<" starting to process "<<dk2nuTree->GetNtrees()<<" files."<<endl;
  while (dk2nuTree->GetEntry(ientry++)) {
    for (auto nu : hp->cfg.nulist) {
      if (dk2nu->decay.ntype!=getPDGcode(nu)) continue;
      
      for (int iredecay=0;iredecay<hp->cfg.nredecay;iredecay++) {
	double enu,wgt_xy;
	double xx=0, yy=0, zz=0;

	if (hp->cfg.rDet>0) {
	  xx=2*hp->cfg.rDet;
	  while (sqrt(xx*xx+yy*yy)>hp->cfg.rDet) {
	    xx=rndmno.Uniform(-hp->cfg.rDet,hp->cfg.rDet);
	    yy=rndmno.Uniform(-hp->cfg.rDet,hp->cfg.rDet);
	  }
	} else if ( std::any_of(hp->cfg.detdim.begin(),hp->cfg.detdim.end(),[](double d) {return d>0;}) ) {
	  xx=rndmno.Uniform(-hp->cfg.detdim[0]/2.,hp->cfg.detdim[0]/2.);
	  yy=rndmno.Uniform(-hp->cfg.detdim[1]/2.,hp->cfg.detdim[1]/2.);
	  zz=rndmno.Uniform(-hp->cfg.detdim[2]/2.,hp->cfg.detdim[2]/2.);
	}
	
	TVector3 xyz(xx+hp->cfg.detpos[0],yy+hp->cfg.detpos[1],zz+hp->cfg.detpos[2]);
	bsim::calcEnuWgt(dk2nu,xyz,enu,wgt_xy);

	//double totwgh=wgt_xy*dk2nu->decay.nimpwt/3.14159;
  double totwgh=wgt_xy*dk2nu->decay.nimpwt/TMath::Pi();

	hp->hFlux[nu]->Fill(enu,totwgh);
	for (auto xs : hp->cfg.xseclist) {
	  hp->hEvents[{nu,xs}]->Fill(enu,totwgh * hp->xsecmap[{nu,xs}]->Eval(enu) * hp->cfg.xsecfactor);
	}

	bool found_par=false;
	for (auto par : hp->cfg.nupar) {
	  if (par=="other") continue;
	  if (dk2nu->decay.ptype == getPDGcode(par)) {
	    hp->hFluxPar[{nu,par}]->Fill(enu,totwgh);
	    found_par=true;
	    break;
	  }
	}
	if (!found_par)
	  hp->hFluxPar[{nu,"other"}]->Fill(enu,totwgh);
	
	int firstInelastic=1;
	//while (dk2nu->ancestor[firstInelastic].proc.find("HadronInelastic")==string::npos) firstInelastic++;
	bool found_sec=false;
	for (auto sec : hp->cfg.tgtsec) {
	  if (sec=="other") continue;
	  if (dk2nu->ancestor[firstInelastic].pdg == getPDGcode(sec)) {
	    hp->hFluxSec[{nu,sec}]->Fill(enu,totwgh);
	    found_sec=true;
	    break;
	  }
	}
	if (!found_sec) 
	  hp->hFluxSec[{nu,"other"}]->Fill(enu,totwgh);
	
	hp->hXYE->Fill(xx,yy,enu,totwgh);	
	hp->hXY[0]->Fill(xx, yy, totwgh);
	hp->hXY[1]->Fill(zz, xx, totwgh);
	hp->hXY[2]->Fill(zz, yy, totwgh);
      }
    }
  }
 
  cout<<"Thread "<<hp->rndSeed<<" processed "<<ientry<<" entries. POT = "<<hp->POT<<endl;

  return NULL;
}

std::vector<std::string> GetFileList(std::string searchpath)
{
  glob_t glob_result;
  cout<<"Searching "<<searchpath<<endl;
  glob(searchpath.c_str(),GLOB_TILDE,NULL,&glob_result);
  std::vector<std::string> filelist;
  bool streamfiles=false;
  for(unsigned int i=0;i<glob_result.gl_pathc;++i){
    string fname=string(glob_result.gl_pathv[i]);
    if (fname.find("/pnfs")==0) {
      streamfiles=true;
      fname.replace(0,5,"root://fndcadoor.fnal.gov:1094/pnfs/fnal.gov/usr");
    }
    filelist.push_back(fname);
  }
  globfree(&glob_result);
  cout <<"Found "<<filelist.size()<<" files"<<endl;
  if (streamfiles)
    cout<<"Streaming root files (something like "<<filelist[0]<<")"<<endl;

  return filelist;
}

std::map<std::pair<string, string>, TGraph*> LoadXSec(config_t cfg)
{
  std::map<std::pair<string, string>, TGraph*> xsecmap;
  if (cfg.xsecfile!="") {
    std::cout<<"Reading cross sections from "<<cfg.xsecfile<<std::endl;
    TFile* fxsec=new TFile(cfg.xsecfile.c_str(),"READ");
    for (auto nu : cfg.nulist) {
      for (auto xs : cfg.xseclist) {
	TGraph* g=(TGraph*)fxsec->Get(Form("%s_%s/%s",nu.c_str(),cfg.xsectgt.c_str(),xs.c_str()));
	if (g) {
	  xsecmap[{nu,xs}]=g;
	  std::cout<<"\tLoaded "<<xs<<" cross section for "<<nu<<" on "<<cfg.xsectgt<<std::endl;
	} else {
	  std::cout<<"Failed to find "<<xs<<" cross section for "<<nu<<std::endl;
	  std::exit(EXIT_FAILURE);
	}
      }
    }
  }
  return xsecmap;
}
