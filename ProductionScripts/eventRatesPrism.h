
//////////////////////////////////////////////////////////
// Created by L. Loiacono
// Modified by L. Fields
// Modified by P. Weatherly for potperfile retention
// Modified to eventRatesPrism by P. Weatherly for DUNEPRISM, SAND, Diagnostics, etc 2022
//////////////////////////////////////////////////////////

#ifndef eventRatesPrism_h
#define eventRatesPrism_h
//#define READ_META   // does this not work ?

//#define check_filesize // Check the file size of each root file to make sure it is non-zero (>10 bytes)

// C++
#include <string>
#include <vector>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <sstream>

//   added for filesize checking
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <fstream> 

//ROOT
#include <TROOT.h>
#include <TChain.h>
#include <TFile.h>
#include <TRandom3.h>

// Dk2nu
//#ifndef __CINT__
#include "dk2nu/tree/dk2nu.h"
//#endif // ifndef __ CINT__

class eventRatesPrism {
public :

   TChain          *fChain;   //!pointer to the analyzed TTree or TChain
   TChain	   *fChainMeta; //!pointer to the dkmetaTree in dk2nu file
   //TTree          *fChain;   //!pointer to the analyzed TTree or TChain
   Int_t           fCurrent; //!current Tree number in a TChain
   
   Double_t        fTotalPOT; //total pot used for all files
   std::string     ffilename; //filename for saving histograms



   std::string detectorname;
   double detx;     // detector location
   double dety;
   double detz;
   double detnd_xyz[3]; // just make near & far plots all at once
   double detfd_xyz[3]; // just make near & far plots all at once 
   // DUNE Near and Far Detector Locations
   double DUNEND_x = 0.; 	// [cm]
   double DUNEND_y = 0.; 	// [cm]
   double DUNEND_z = 57400.0;	// [cm]
   double DUNEFD_x = 0.; 	// [cm]
   double DUNEFD_y = 0.;	// [cm]
   double DUNEFD_z = 129700000.0;	// [cm]
   // DUNE Near and Far Detector Location Uncertainties (2016-2020). These may need to be updated
   double DUNEND_dx = 2.5;	// [cm]
   double DUNEND_dy = 2.5;	// [cm]
   double DUNEND_dz = 2.5;	// [cm]
   double DUNEFD_dx = 2100.0;	// [cm]
   double DUNEFD_dy = 2100.0; 	// [cm]
   double DUNEFD_dz = 2100.0;	// [cm]

   double DUNEPRISM_offXaxis_angle = 0; 		// [deg]
   double DUNEPRISM_offXaxis_distance = 0;  		// [cm]

   // use the Beamline Deff from M. Leitner 20200509. Distances are in m from target z=0, xyz coords are w.r.t. beamline xyz
   // ND-LAr center is 562.1179 m, xyz-dim: 7x5x3 m^3
   // ND-GAr / MPD center is 570.7726 m, diameter & height of gas barrel are 5 m each, barel axis normal to z, parallel to x.
   // SAND center is 582.3622 m, xyz-dim is 2.4x2.4x2 m^3
   // near-side, center, and far-side positions of the DUNE ND complex components (2 sets for DUNEPRISM, 1 for SAND);
   // Index: 0 = ND-LAr, 1 = ND-GAr, 2 = SAND
   double ND_Z_CTR[3] = {56211.79, 57077.26, 58236.22}; // cm from MCZERO of Target  for ND-LAr, ND-GAr, SAND
   double NearDetector_x_HalfWidth[3] = {700./2, 500./2, 240./2};  // [cm]  // the x-value of the ND component.
   double NearDetector_y_HalfWidth[3] = {500./2, 500./2, 240./2};  // [cm]  // the y-value of the ND component.
   double NearDetector_z_HalfWidth[3] = {300./2, 500./2, 200./2};  // [cm]  // the z-value of the ND component.

   std::string which_dprism_plot_type="flux"; 		//	"flux"	"cceventrate"	"nceventrate"
   std::string which_nd_detector="DUNEPRISM_LAr";	//	"DUNEPRISM_LAr"		"DUNEPRISM_GAr"		"SAND"
   std::string which_dprism_plot_varible="flux"; 	//	"flux"	"EvsTheta"	"prod_zloc"	"prod_theta"	"prod_zloc_vs_theta"	"prod_xloc"	"prod_yloc"	"prod_rholoc"
   bool makeDUNEPRISMhistos   = false;
   bool isUnosc = true;
   bool startFresh=true;
   // max number of elements in the respective vectors for making the duneprism 2D histos
   int nflavors=6; 
   int nplots=3;
   int nosc=2;
   int ndets=3;
   int nwindows=3;  
   int nh2var=8;  // number of sets of variables for the 2-D plots, i.e. the "which_dprism_plot_varible" above
   int ih2plt=0;  // 0 is flux spectrum, 1 is cceventrate, 2 is nceventrate
   int ih2var=0;  // 0 = flux vs off-axis x, 1 = flux vs theta_xz @ production (prod_theta), 2  = prod_zloc vs x, 3 = prod_theta vs x, 4 = prod_zloc_vs_theta
   int ih2det=0;  // 0 is "DUNEPRISM_LAr", 1 is "DUNEPRISM_GAr", 2 is "SAND"

   bool aggregateAllHistograms = false;
   bool doDiagnosticsPlots     = false;

   bool do_shift_detector = false;
   double input_detector_location_vectors_cm[3]={0};

   TRandom3 *rand3;

// Declaration of leaf types

 //LBNEDataNtp_t   *data;
   Int_t           run;
   Int_t           evtno;
   Int_t           protonN;
   Float_t         beamHWidth;
   Float_t         beamVWidth;
   Float_t         beamX;
   Float_t         beamY;
   Float_t         protonX;
   Float_t         protonY;
   Float_t         protonZ;
   Float_t         protonPx;
   Float_t         protonPy;
   Float_t         protonPz;
   Float_t         nuTarZ;
   Float_t         hornCurrent;
   Float_t         Ndxdz;
   Float_t         Ndydz;
   Float_t         Npz;
   Float_t         Nenergy;
   Float_t         NdxdzNear[5];
   Float_t         NdydzNear[5];
   Float_t         NenergyN[5];
   Double_t        NWtNear[5];
   Float_t         NdxdzFar[3];
   Float_t         NdydzFar[3];
   Float_t         NenergyF[3];
   Double_t        NWtFar[3];
   Int_t           Norig;
   Int_t           Ndecay;
   Int_t           Ntype;
   Float_t         Vx;
   Float_t         Vy;
   Float_t         Vz;
   Float_t         pdPx;
   Float_t         pdPy;
   Float_t         pdPz;
   Float_t         ppdxdz;
   Float_t         ppdydz;
   Float_t         pppz;
   Float_t         ppenergy;
   Float_t         ppmedium;
   Int_t           ptype;
   Int_t           ptrkid;
   Float_t         ppvx;
   Float_t         ppvy;
   Float_t         ppvz;
   Float_t         muparpx;
   Float_t         muparpy;
   Float_t         muparpz;
   Float_t         mupare;
   Float_t         Necm;
   Double_t        Nimpwt;
   Float_t         xpoint;
   Float_t         ypoint;
   Float_t         zpoint;
   Float_t         tvx;
   Float_t         tvy;
   Float_t         tvz;
   Float_t         tpx;
   Float_t         tpy;
   Float_t         tpz;
   Int_t           tptype;
   Int_t           tgen;
 //map<int,TrackPoint_t> fTrkPtMap;

   bool isDk2nu = false;

   // List of branches
   bsim::Dk2Nu* dk2nu;

   double potinfile=0;  // pots branch in Meta
   double all_pots=0;   // total PoT/file put into program = fTotalPOT
  //Long64_t potperfile=0; // = potinfile //this is passed as function argument
   Long64_t ntotalpot=0; // = all_pots

   int    nfiles=0;	// Number of files in list
#ifdef READ_META
   bsim::DkMeta* dkMeta;
#endif

   TBranch        *b_data_run;   //!
   TBranch        *b_data_evtno;   //!
   TBranch        *b_data_protonN;   //!
   TBranch        *b_data_beamHWidth;   //!
   TBranch        *b_data_beamVWidth;   //!
   TBranch        *b_data_beamX;   //!
   TBranch        *b_data_beamY;   //!
   TBranch        *b_data_protonX;   //!
   TBranch        *b_data_protonY;   //!
   TBranch        *b_data_protonZ;   //!
   TBranch        *b_data_protonPx;   //!
   TBranch        *b_data_protonPy;   //!
   TBranch        *b_data_protonPz;   //!
   TBranch        *b_data_nuTarZ;   //!
   TBranch        *b_data_hornCurrent;   //!
   TBranch        *b_data_Ndxdz;   //!
   TBranch        *b_data_Ndydz;   //!
   TBranch        *b_data_Npz;   //!
   TBranch        *b_data_Nenergy;   //!
   TBranch        *b_data_NdxdzNear;   //!
   TBranch        *b_data_NdydzNear;   //!
   TBranch        *b_data_NenergyN;   //!
   TBranch        *b_data_NWtNear;   //!
   TBranch        *b_data_NdxdzFar;   //!
   TBranch        *b_data_NdydzFar;   //!
   TBranch        *b_data_NenergyF;   //!
   TBranch        *b_data_NWtFar;   //!
   TBranch        *b_data_Norig;   //!
   TBranch        *b_data_Ndecay;   //!
   TBranch        *b_data_Ntype;   //!
   TBranch        *b_data_Vx;   //!
   TBranch        *b_data_Vy;   //!
   TBranch        *b_data_Vz;   //!
   TBranch        *b_data_pdPx;   //!
   TBranch        *b_data_pdPy;   //!
   TBranch        *b_data_pdPz;   //!
   TBranch        *b_data_ppdxdz;   //!
   TBranch        *b_data_ppdydz;   //!
   TBranch        *b_data_pppz;   //!
   TBranch        *b_data_ppenergy;   //!
   TBranch        *b_data_ppmedium;   //!
   TBranch        *b_data_ptype;   //!
   TBranch        *b_data_ptrkid;   //!
   TBranch        *b_data_ppvx;   //!
   TBranch        *b_data_ppvy;   //!
   TBranch        *b_data_ppvz;   //!
   TBranch        *b_data_muparpx;   //!
   TBranch        *b_data_muparpy;   //!
   TBranch        *b_data_muparpz;   //!
   TBranch        *b_data_mupare;   //!
   TBranch        *b_data_Necm;   //!
   TBranch        *b_data_Nimpwt;   //!
   TBranch        *b_data_xpoint;   //!
   TBranch        *b_data_ypoint;   //!
   TBranch        *b_data_zpoint;   //!
   TBranch        *b_data_tvx;   //!
   TBranch        *b_data_tvy;   //!
   TBranch        *b_data_tvz;   //!
   TBranch        *b_data_tpx;   //!
   TBranch        *b_data_tpy;   //!
   TBranch        *b_data_tpz;   //!
   TBranch        *b_data_tptype;   //!
   TBranch        *b_data_tgen;   //!

   // Add for user shifting of detectors -Pierce Weatherly 20201218
//   eventRates_shift_detectors(std::string input_user, std::string version, std::string macro, 

   eventRatesPrism(std::string input_user, std::string version, std::string macro, 
		std::string current, std::string location, std::string disk, std::string physics_list, 
		int n_files,int start_index, double potperfile, bool on_grid,bool is_dk2nu, 
		bool aggregateHistos, bool shift_detectors, double detector_location_vectors_cm[3], 
		int DPrism_Index, int DPrism_PlotType, int DPrism_VarType, bool isUnosc_in, bool inDiagnosticsPlots);



   void eventRatesPrism_original(std::string input_user, std::string version, std::string macro, 
              std::string current, std::string location, std::string disk, std::string physics_list, 
	      int n_files, int start_index, double pot_per_file, bool on_grid, bool is_dk2nu);

   virtual ~eventRatesPrism();

   virtual Int_t    Cut(Long64_t entry);
   virtual Int_t    GetEntry(Long64_t entry);
   virtual Long64_t LoadTree(Long64_t entry);
   virtual void     Init(TTree *tree);
   virtual void     Loop();
   virtual Bool_t   Notify();
   virtual void     Show(Long64_t entry = -1);

   std::string GetPOTAsString(const double dpot);
   void SetTitles(TH1* h, 
		  const std::string &xtitle = "", 
		  const std::string &ytitle = "");
   
   double GetWeight(const std::vector<double> xdet,
			    double& nu_wght, 
			    double& nu_energy);

   double GetWeightNDOffAxis(const std::vector<double> xdet, double& nu_wght, double& nu_energy, double& open_angle_xz_deg, double y_half_height, double x_bin_width);

   int get_ihisto_index(int Ntype, int idet, int iwin, bool is_osc, int iplot); //   int get_ihisto_index(int Ntype, int iz, bool is_osc, int iplot); 
   int get_plot_variable_index(std::string str);
   std::string get_plot_variable_string(int ipvi);
   int h2_fill_var_iswitch(int iplot, int ivariable);
   bool check_duneprism_input(int DPrism_Index, int DPrism_PlotType, int DPrism_VarType);
   int get_finemc_index(int i_unosc, int iplt, int iflav);

   double GetXSec(  int nu_type,  // changed nu_type from type double to int  20220105 -Pierce Weatherly
		    double nu_energy,
		    std::string current);

   void ReadXSecsFromFiles(  );

   double GetOscillatedNeutrinoType(double E);

   int get_flavor_index(int Ntype);    // for duneprism histograms

   bool fexists(const char* file1);
   Long64_t fsize(const char* file1);


 private:

    std::ifstream fdat_file[6];
    int fnbins;
    int fnlines;
    double f_e_arr[1500][6][2]; // energy bins; neutrino type; CC/NC
    double f_xsec_arr[1500][6][2]; // energy bins; neutrino type; CC/NC
   
};

#endif


#ifdef eventRatesPrism_cxx

Long64_t eventRatesPrism::fsize(const char* file1){
 Long64_t size=0;
 std::streampos begin, end;
 std::ifstream myfile(file1, std::ios::binary);
 begin = myfile.tellg();
 myfile.seekg (0, std::ios::end);
 end = myfile.tellg();
 myfile.close();
 size = (Long64_t) end - begin;
 return size;
}

bool eventRatesPrism::fexists(const char* file1){
 bool good_file = false;
 std::ifstream infile(file1);
 if(infile.good()) good_file = true;
#  ifdef check_filesize
 if(good_file){
	if(fsize(file1)<10) good_file = false; // filled files should have some data in them. This sets an unrealistically low limit of 10 bytes. -Pierce Weatherly
 }
#  endif
 return good_file; //1 is exists, 0 is doesn't exist
}


void eventRatesPrism::eventRatesPrism_original(std::string input_user, std::string version, std::string macro, std::string current, std::string location, 
				std::string disk, std::string physics_list, int n_files,int start_index, double potperfile, bool on_grid,bool is_dk2nu)
{
  // simulation = G4PBeam (default) or Fluka
  // macro = Nominal, etc
  // location = DUNEFD (default), DUNEND, etc
  // disk = scratch, persistent 
  // physics_list = QGSP_BERT (default), QGSP, FTFP_BERT, etc
  // n_files = 250 (default)
  // potperfile = 100000 (default)

  bool file_exists = true, is_zombie=false;
  char nsigma=0, plus_or_minus=1;
  double detdx=0, detdy=0, detdz=0;
  isDk2nu = is_dk2nu;

  // Read the cross-sections from files
  printf("Reading cross section files\n");
  ReadXSecsFromFiles();

  // if the user sets input detector coordinates. Right now, the input only uses the first 3 bins (out of 6) in the detector_location_vectors_cm array, and applies it to the ND or FD respectively.
  if(do_shift_detector){
      printf("\nNew %s detector location coordiantes set by user:\n",location.c_str());
      if(location.find("DUNEND") != std::string::npos){
	DUNEND_x = input_detector_location_vectors_cm[0];
	DUNEND_y = input_detector_location_vectors_cm[1];
	DUNEND_z = input_detector_location_vectors_cm[2];
    	printf("\tDUNE ND coordinates: (0,0,57400) cm     -> (%f, %f, %f) cm\n",
    	    input_detector_location_vectors_cm[0], input_detector_location_vectors_cm[1], input_detector_location_vectors_cm[2]);
      }
      if(location.find("DUNEFD") != std::string::npos){
	DUNEFD_x = input_detector_location_vectors_cm[0];
	DUNEFD_y = input_detector_location_vectors_cm[1];
	DUNEFD_z = input_detector_location_vectors_cm[2];
    	printf("\tDUNE FD coordinates: (0,0,129700000) cm -> (%f, %f, %f) cm\n",
        	input_detector_location_vectors_cm[0], input_detector_location_vectors_cm[1], input_detector_location_vectors_cm[2]);
      }
  }// if do_shift_detector


  // Systematic Uncertainty tools. Engeneering uncert is 25 mm for ND, 21 m for FD... 25 mm seems way too accurate/small, but whatever. Units are in CM -Pierce Weatherly
  // DUNEND shifted by 1-sigma in positive x direction: DUNEND_pX_1sig. Other examples DUNEFD_mY_3sig, DUNEND_pZ_5sig.
  if(location.find("sig") != std::string::npos){
    // find shifted direction
    if(location.find("_m") != std::string::npos) plus_or_minus = -1;   // 	DUNE?D_mW_Nsig  for negative shifts W = X,Y,Z, && N = 1,2,3,4,5 
    else plus_or_minus = 1;						//	DUNE?D_pW_Nsig  for negative shifts W = X,Y,Z, && N = 1,2,3,4,5
    // find how many sigma shift will be
    if(location.find("1sig") != std::string::npos) nsigma = 1*plus_or_minus;
    if(location.find("2sig") != std::string::npos) nsigma = 2*plus_or_minus;
    if(location.find("3sig") != std::string::npos) nsigma = 3*plus_or_minus;
    if(location.find("4sig") != std::string::npos) nsigma = 4*plus_or_minus;
    if(location.find("5sig") != std::string::npos) nsigma = 5*plus_or_minus;
    // Load in detector postions
    if(location.find("DUNEND") != std::string::npos){ // see if one can simplify ND, FD shifts via https://stackoverflow.com/questions/2340281/check-if-a-string-contains-a-string-in-c
      detx = DUNEND_x;    dety = DUNEND_y;    detz = DUNEND_z;
      detdx = DUNEND_dx;    detdy = DUNEND_dy;    detdz = DUNEND_dz;
    }
    if(location.find("DUNEFD") != std::string::npos){ // see if one can simplify ND, FD shifts via https://stackoverflow.com/questions/2340281/check-if-a-string-contains-a-string-in-c
      detx = DUNEFD_x;    dety = DUNEFD_y;    detz = DUNEFD_z;    
      detdx = DUNEFD_dx;    detdy = DUNEFD_dy;    detdz = DUNEFD_dz;
    }
    // Now shift the required positon    
    if(location.find("pX") != std::string::npos || location.find("mX") != std::string::npos) detx += detdx*nsigma; 
    if(location.find("pY") != std::string::npos || location.find("mY") != std::string::npos) dety += detdy*nsigma; 
    if(location.find("pZ") != std::string::npos || location.find("mZ") != std::string::npos) detz += detdz*nsigma; 
  }// end if(location.find("sig") != std::string::npos)    
  
  // Otherwise Set detector coordinates based on requested detector location
  if(location=="DUNEND") {	//detx = 0.0;    dety = 0.0;    detz = 57400.0;
    detx = DUNEND_x;
    dety = DUNEND_y;
    detz = DUNEND_z;
  }

  else if(location=="DUNEFD") {    //detx = 0.0;    dety = 0.0;    detz = 129700000.0;
    detx = DUNEFD_x;
    dety = DUNEFD_y;
    detz = DUNEFD_z;
  }

  // Otherwise Set detector coordinates based on requested detector location
  if(location=="DUNEND_X20cm") {
    detx = DUNEND_x + 20.0;
    dety = DUNEND_y;
    detz = DUNEND_z;	//57400.0;
  }

  // Otherwise Set detector coordinates based on requested detector location
  if(location=="DUNEND_X30cm") {
    detx = DUNEND_x + 30.0;
    dety = DUNEND_y;
    detz = DUNEND_z;
  }

  // just make the histograms I want; don't do ratios now, the uncertainties won't combine correctly when merging histos, I think? -Pierce Weatherly
  if(location.find("DUNEND") != std::string::npos){
	detnd_xyz[0] = detx; 	detnd_xyz[1] = dety;	detnd_xyz[2] = detz;
	detfd_xyz[0] = DUNEFD_x;	detfd_xyz[1] = DUNEFD_y;	detfd_xyz[2] = DUNEFD_z;
  } else if(location.find("DUNEFD") != std::string::npos){
	detnd_xyz[0] = DUNEND_x;	detnd_xyz[1] = DUNEND_y;	detnd_xyz[2] = DUNEND_z;
	detfd_xyz[0] = detx; 	detfd_xyz[1] = dety;	detfd_xyz[2] = detz;
  }

  // Systematic Uncertainty tools. Engeneering uncert is 25 mm for ND, 21 m for FD... 25 mm seems way too accurate/small, but whatever. Units are in CM -Pierce Weatherly
  // positive x DUNEND
  /*
  if(location=="DUNEND_pX_1sig") {    detx = 2.5;     dety = 0.0;     detz = 57400.0;  }
  if(location=="DUNEND_pX_2sig") {    detx = 5.0;     dety = 0.0;     detz = 57400.0;  }
  if(location=="DUNEND_pX_3sig") {    detx = 7.5;     dety = 0.0;     detz = 57400.0;  }
  if(location=="DUNEND_pX_4sig") {    detx = 10.0;     dety = 0.0;     detz = 57400.0;  }
  if(location=="DUNEND_pX_5sig") {    detx = 12.5;     dety = 0.0;     detz = 57400.0;  }
  // negative x DUNEND
  if(location=="DUNEND_mX_1sig") {    detx = -2.5;     dety = 0.0;     detz = 57400.0;  }
  if(location=="DUNEND_mX_2sig") {    detx = -5.0;     dety = 0.0;     detz = 57400.0;  }
  if(location=="DUNEND_mX_3sig") {    detx = -7.5;     dety = 0.0;     detz = 57400.0;  }
  if(location=="DUNEND_mX_4sig") {    detx = -10.0;     dety = 0.0;     detz = 57400.0;  }
  if(location=="DUNEND_mX_5sig") {    detx = -12.5;     dety = 0.0;     detz = 57400.0;  }
  // positive y DUNEND
  if(location=="DUNEND_pY_1sig") {    dety = 2.5;     detx = 0.0;     detz = 57400.0;  }
  if(location=="DUNEND_pY_2sig") {    dety = 5.0;     detx = 0.0;     detz = 57400.0;  }
  if(location=="DUNEND_pY_3sig") {    dety = 7.5;     detx = 0.0;     detz = 57400.0;  }
  if(location=="DUNEND_pY_4sig") {    dety = 10.0;     detx = 0.0;     detz = 57400.0;  }
  if(location=="DUNEND_pY_5sig") {    dety = 12.5;     detx = 0.0;     detz = 57400.0;  }
  // negative y DUNEND
  if(location=="DUNEND_mY_1sig") {    dety = -2.5;     detx = 0.0;     detz = 57400.0;  }
  if(location=="DUNEND_mY_2sig") {    dety = -5.0;     detx = 0.0;     detz = 57400.0;  }
  if(location=="DUNEND_mY_3sig") {    dety = -7.5;     detx = 0.0;     detz = 57400.0;  }
  if(location=="DUNEND_mY_4sig") {    dety = -10.0;     detx = 0.0;     detz = 57400.0;  }
  if(location=="DUNEND_mY_5sig") {    dety = -12.5;     detx = 0.0;     detz = 57400.0;  }
  // positive z DUNEND (assume same tolerance as x,y)
  if(location=="DUNEND_pZ_1sig") {    detx = 0.;     dety = 0.0;     detz = 57400.0 + 2.5;  }
  if(location=="DUNEND_pZ_2sig") {    detx = 0.;     dety = 0.0;     detz = 57400.0 + 5.0;  }
  if(location=="DUNEND_pZ_3sig") {    detx = 0.;     dety = 0.0;     detz = 57400.0 + 7.5;  }
  if(location=="DUNEND_pZ_4sig") {    detx = 0.;     dety = 0.0;     detz = 57400.0 + 10.;  }
  if(location=="DUNEND_pZ_5sig") {    detx = 0.;     dety = 0.0;     detz = 57400.0 + 12.5; }
  // negative z DUNEND (assume same tolerance as x,y)
  if(location=="DUNEND_mZ_1sig") {    detx = 0.;     dety = 0.0;     detz = 57400.0 - 2.5;  }
  if(location=="DUNEND_mZ_2sig") {    detx = 0.;     dety = 0.0;     detz = 57400.0 - 5.0;  }
  if(location=="DUNEND_mZ_3sig") {    detx = 0.;     dety = 0.0;     detz = 57400.0 - 7.5;  }
  if(location=="DUNEND_mZ_4sig") {    detx = 0.;     dety = 0.0;     detz = 57400.0 - 10.0;  }
  if(location=="DUNEND_mZ_5sig") {    detx = 0.;     dety = 0.0;     detz = 57400.0 - 12.5;  }

  // positive x DUNEFD
  if(location=="DUNEFD_pX_1sig") {    detx = 2100.0;     dety = 0.0;     detz = 129700000.0;  }
  if(location=="DUNEFD_pX_2sig") {    detx = 4200.0;     dety = 0.0;     detz = 129700000.0;  }
  if(location=="DUNEFD_pX_3sig") {    detx = 6300.0;     dety = 0.0;     detz = 129700000.0;  }
  if(location=="DUNEFD_pX_4sig") {    detx = 8400.0;     dety = 0.0;     detz = 129700000.0;  }
  if(location=="DUNEFD_pX_5sig") {    detx =10500.0;     dety = 0.0;     detz = 129700000.0;  }
  // negative x DUNEFD
  if(location=="DUNEFD_mX_1sig") {    detx = -2100.0;     dety = 0.0;     detz = 129700000.0;  }
  if(location=="DUNEFD_mX_2sig") {    detx = -4200.0;     dety = 0.0;     detz = 129700000.0;  }
  if(location=="DUNEFD_mX_3sig") {    detx = -6300.0;     dety = 0.0;     detz = 129700000.0;  }
  if(location=="DUNEFD_mX_4sig") {    detx = -8400.0;     dety = 0.0;     detz = 129700000.0;  }
  if(location=="DUNEFD_mX_5sig") {    detx =-10500.0;     dety = 0.0;     detz = 129700000.0;  }
  // positive y DUNEFD
  if(location=="DUNEFD_pY_1sig") {    dety = 2100.0;     detx = 0.0;     detz = 129700000.0;  }
  if(location=="DUNEFD_pY_2sig") {    dety = 4200.0;     detx = 0.0;     detz = 129700000.0;  }
  if(location=="DUNEFD_pY_3sig") {    dety = 6300.0;     detx = 0.0;     detz = 129700000.0;  }
  if(location=="DUNEFD_pY_4sig") {    dety = 8400.0;     detx = 0.0;     detz = 129700000.0;  }
  if(location=="DUNEFD_pY_5sig") {    dety =10500.0;     detx = 0.0;     detz = 129700000.0;  }
  // negative y DUNEFD
  if(location=="DUNEFD_mY_1sig") {    dety = -2100.0;     detx = 0.0;     detz = 129700000.0;  }
  if(location=="DUNEFD_mY_2sig") {    dety = -4200.0;     detx = 0.0;     detz = 129700000.0;  }
  if(location=="DUNEFD_mY_3sig") {    dety = -6300.0;     detx = 0.0;     detz = 129700000.0;  }
  if(location=="DUNEFD_mY_4sig") {    dety = -8400.0;     detx = 0.0;     detz = 129700000.0;  }
  if(location=="DUNEFD_mY_5sig") {    dety =-10500.0;     detx = 0.0;     detz = 129700000.0;  }
  // positive z DUNEFD (assume same tolerance as x,y)
  if(location=="DUNEFD_pZ_1sig") {    detx = 0.;     dety = 0.0;     detz = 129700000.0 + 2100.;  }
  if(location=="DUNEFD_pZ_2sig") {    detx = 0.;     dety = 0.0;     detz = 129700000.0 + 4200.;  }
  if(location=="DUNEFD_pZ_3sig") {    detx = 0.;     dety = 0.0;     detz = 129700000.0 + 6300.;  }
  if(location=="DUNEFD_pZ_4sig") {    detx = 0.;     dety = 0.0;     detz = 129700000.0 + 8400.;  }
  if(location=="DUNEFD_pZ_5sig") {    detx = 0.;     dety = 0.0;     detz = 129700000.0 +10500.; }
  // negative z DUNEFD (assume same tolerance as x,y)
  if(location=="DUNEFD_mZ_1sig") {    detx = 0.;     dety = 0.0;     detz = 129700000.0 - 2100.;  }
  if(location=="DUNEFD_mZ_2sig") {    detx = 0.;     dety = 0.0;     detz = 129700000.0 - 4200.;  }
  if(location=="DUNEFD_mZ_3sig") {    detx = 0.;     dety = 0.0;     detz = 129700000.0 - 6300.;  }
  if(location=="DUNEFD_mZ_4sig") {    detx = 0.;     dety = 0.0;     detz = 129700000.0 - 8400.;  }
  if(location=="DUNEFD_mZ_5sig") {    detx = 0.;     dety = 0.0;     detz = 129700000.0 -10500.;  }
  */

  detectorname = location;
  printf("\n\t SET Detector Location: %s\t x = %f \t y = %f \t z = %12.2f\n", location.c_str(), detx, dety, detz);

//  pnfs access via root streaming is now not OK. Must switch to xrootd. June 2020 -Pierce
  std::string input_flux_dir_fe =  "/pnfs/dune/"+disk+"/users/"+input_user+"/fluxfiles/g4lbne/"+version+"/"+physics_list+"/"+macro+"/"+current+"/flux/";
  std::string rootxdstr = "root://fndca1.fnal.gov:1094/pnfs/fnal.gov/usr/dune/";
  std::string input_flux_dir =  rootxdstr+disk+"/users/"+input_user+"/fluxfiles/g4lbne/"+version+"/"+physics_list+"/"+macro+"/"+current+"/flux/";
  std::cout<<"\n\t Using input directory: "<<input_flux_dir<<std::endl;

  //if(on_grid) {
  //  input_flux_dir = getenv("_CONDOR_SCRATCH_DIR");
  //  input_flux_dir += "/";
  if(on_grid) {
    const char* condor_scratch = getenv("_CONDOR_SCRATCH_DIR");
    if(!condor_scratch) {
      std::cout<<"ERROR: on_grid=true but _CONDOR_SCRATCH_DIR is not set."<<std::endl;
      std::cout<<"       For interactive runs: export _CONDOR_SCRATCH_DIR=<dir with staged flux files>"<<std::endl;
      exit(2);
    }
    input_flux_dir = condor_scratch;
    input_flux_dir += "/";
    std::cout<<"Running on grid, so getting flux files from local disk: "<<input_flux_dir<<std::endl;
  }

  std::vector<std::string> fFileVec;
  printf("\n\t start_index %d, n_files %d\n\n",start_index,n_files);

  for(int i = start_index; i< start_index+n_files; i++) {
    // convert index into zero-padded string
    std::ostringstream ss_5;
    std::ostringstream ss_3;
    ss_5 << std::setw( 5 ) << std::setfill( '0' ) << i;
    ss_3 << std::setw( 3 ) << std::setfill( '0' ) << i;
    std::string index_string_5 = ss_5.str();
    std::string index_string_3 = ss_3.str();
    
    std::string flux_file = input_flux_dir + "g4lbne_"+version+"_"+physics_list+"_"+macro+"_"+current+"_"+index_string_3+".root";
    std::string flux_file_fe = input_flux_dir_fe + "g4lbne_"+version+"_"+physics_list+"_"+macro+"_"+current+"_"+index_string_3+".root";

    if(isDk2nu){
      flux_file = input_flux_dir + "g4lbne_"+version+"_"+physics_list+"_"+macro+"_"+current+"_"+index_string_5+".dk2nu.root";
      flux_file_fe = input_flux_dir_fe + "g4lbne_"+version+"_"+physics_list+"_"+macro+"_"+current+"_"+index_string_5+".dk2nu.root";
    }
    if(i==start_index)  std::cout<<"\n\t First File: "<<flux_file<<std::endl<<std::endl;

    //----------------------------------------------------------------------
    //----------------------------------------------------------------------
    // check that the file exists and is a valid root file
    //----------------------------------------------------------------------
    //----------------------------------------------------------------------
    file_exists = true;
    is_zombie = false;
    TFile *f;
    if(on_grid){
      f = new TFile(flux_file.c_str());
      if(f->IsZombie()) {	// WAS:    if(f->IsZombie()) {
      	std::string str = flux_file;
      	std::string str2 = "/flux/";
      	std::string str3 = "/flux/dk2nu/";
      	flux_file.replace(str.find(str2),str2.length(),str3);
      	f->Close();
        f= new TFile(flux_file.c_str());
      }
      if (!f->IsZombie())      fFileVec.push_back(flux_file.c_str());      
    }// done with on grid
    else{
      file_exists = fexists( flux_file_fe.c_str() ); // First, check if the file exists before using xrootd, otherwise, if it doesn't exsit, everything crashes, even if you try to use IsZombie.
      if(!file_exists){
	std::string str = flux_file;
      	std::string str2 = "/flux/";
      	std::string str3 = "/flux/dk2nu/";
      	flux_file.replace(str.find(str2),str2.length(),str3);
      	flux_file_fe.replace(str.find(str2),str2.length(),str3);
	file_exists = fexists( flux_file_fe.c_str() );
      }
      if(!file_exists){
         printf("\n\t\tFile %d opened\t Exists (for off grid)? %s",i, (file_exists)?"YES":"NO");
      }else{
      // Now open the file
	f = TFile::Open(flux_file.c_str());	// Update to use XROOTD protocol    
	is_zombie = f->IsZombie();
        printf("\n\t\tFile %d opened\t Exists (for off grid)? %s",i, (file_exists)?"YES":"NO");
     // done with trying to determine if root file is a good file that exists. Add to fFileVec if it is good
 	if(!is_zombie) fFileVec.push_back(flux_file.c_str());
	else printf("\t File Is Zombie (%s)",is_zombie?"True":"False");
      }
    }// done with not on grid with xrootd
    printf("\t\tFile %d check Complete\n",i);
  }//  for(int i = start_index; i< start_index+n_files; i++)
  printf("\n\t %lu Good Files\n",fFileVec.size() );
  
    //----------------------------------------------------------------------
    //----------------------------------------------------------------------
    //set number of pot per file !!!!!!!!!!!!!!!!!!!!!!!!!!!!
    //----------------------------------------------------------------------
    //----------------------------------------------------------------------
  fTotalPOT  = potperfile*(double)fFileVec.size();
  nfiles     = (int)fFileVec.size();
  potinfile  = potperfile;
  all_pots   = fTotalPOT;

  //!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
  //set the filename prefix for saving histogram plots 
  //
  std::string start_index_string;
  std::string end_index_string;
  
  std::ostringstream start_convert;
  start_convert << start_index;
  start_index_string = start_convert.str();
 
  std::ostringstream end_convert;
  end_convert << start_index + n_files;
  end_index_string = end_convert.str();
  
   // if someone is making files from someone else's flux files
  // he/she probably wants to write to his own directory
  // instead of someone else's
  std::string output_flux_dir = input_flux_dir;
  if(!on_grid) {
    std::string output_user = getenv("USER");
    output_flux_dir = "/exp/dune/data/users/"+output_user+"/fluxfiles/g4lbne/"+version+"/"+physics_list+"/"+macro+"/"+current+"/flux/";
    system(("mkdir -p "+output_flux_dir).c_str());
  }

  ffilename = output_flux_dir + "histos_g4lbne_"+version+"_"+physics_list+"_"+macro+"_"+current;

  if(n_files==1)
    ffilename = output_flux_dir + "histos_g4lbne_"+version+"_"+physics_list+"_"+macro+"_"+current+"_"+start_index_string;

   //
   //????????????????????????????
   //????????????????????????????
  std::string ntuple_name = "nudata";
  if(isDk2nu)
    ntuple_name = "dk2nuTree";

  fChain = new TChain(ntuple_name.c_str());
   for(std::vector<std::string>::const_iterator sit = fFileVec.begin(); sit != fFileVec.end(); ++sit)
   {
     fChain -> Add(sit -> c_str());
   }

   Init(fChain);
#ifdef READ_META
  // Add Meta TTree Read
  if(isDk2nu){
   fChainMeta = new TChain("dkmetaTree");
   for(std::vector<std::string>::const_iterator sit = fFileVec.begin(); sit != fFileVec.end(); ++sit)
   {
     fChainMeta -> Add(sit -> c_str());  // Really, I only want the pots varialbe from the Meta Tree
   }
   InitMeta(fChainMeta);
  }
#endif

   // initialize random numbers used for oscillation calculations
   rand3 = new TRandom3(0); 

}//  end eventRatesPrism::eventRatesPrism(std::string input_user, std::string version, std::string macro, std::string current, std::string location, std::string disk, std::string physics_list, int n_files,int start_index, double potperfile, bool on_grid,bool dk2nu)

// Add in direct option for user to set locations or use pre-prescribed locations for DUNEPRISM -Pierce Weatherly 20201218 
eventRatesPrism::eventRatesPrism(std::string input_user, std::string version, std::string macro, std::string current, std::string location, std::string disk, std::string physics_list, 
			int n_files,int start_index, double potperfile, bool on_grid,bool is_dk2nu, bool aggregateHistos, 
			bool shift_detectors, double detector_location_vectors_cm[3], int DPrism_Index, int DPrism_PlotType, int DPrism_VarType, bool isUnosc_in, bool inDiagnosticsPlots){
   	aggregateAllHistograms = aggregateHistos;
	isUnosc = isUnosc_in; // should come before check_duneprism_input()
   	makeDUNEPRISMhistos   = check_duneprism_input(DPrism_Index, DPrism_PlotType, DPrism_VarType);
   	do_shift_detector = shift_detectors;
	for(int ii=0; ii<3; ii++) input_detector_location_vectors_cm[ii] = detector_location_vectors_cm[ii];
	startFresh=true;
        doDiagnosticsPlots = inDiagnosticsPlots;
   	eventRatesPrism_original(input_user, version, macro, current, location, disk, physics_list, n_files, start_index, potperfile, on_grid, is_dk2nu);      
}


eventRatesPrism::~eventRatesPrism()
{
   //if (!fChain) return;
   //delete fChain->GetCurrentFile();
}

Int_t eventRatesPrism::GetEntry(Long64_t entry)
{
// Read contents of entry.
   if (!fChain) return 0;
   return fChain->GetEntry(entry);
}
Long64_t eventRatesPrism::LoadTree(Long64_t entry)
{
// Set the environment to read one entry
   if (!fChain) return -5;
   Long64_t centry = fChain->LoadTree(entry);
   if (centry < 0) return centry;
   if (!fChain->InheritsFrom(TChain::Class()))  return centry;
   TChain *chain = (TChain*)fChain;
   if (chain->GetTreeNumber() != fCurrent) {
      fCurrent = chain->GetTreeNumber();
      Notify();
   }
   return centry;
} 


void eventRatesPrism::Init(TTree *tree)
{
   // The Init() function is called when the selector needs to initialize
   // a new tree or chain. Typically here the branch addresses and branch
   // pointers of the tree will be set.
   // It is normally not necessary to make changes to the generated
   // code, but the routine can be extended by the user if needed.
   // Init() will be called many times when running on PROOF
   // (once per file to be processed).

   // Set branch addresses and branch pointers

   fCurrent = -1;
   (void)tree; //avoids unused variable compiler warning
   

   if(!isDk2nu) {
     fChain->SetMakeClass(1);
     fChain->SetBranchAddress("run", &run, &b_data_run);
     fChain->SetBranchAddress("evtno", &evtno, &b_data_evtno);
     fChain->SetBranchAddress("protonN", &protonN, &b_data_protonN);
     fChain->SetBranchAddress("beamHWidth", &beamHWidth, &b_data_beamHWidth);
     fChain->SetBranchAddress("beamVWidth", &beamVWidth, &b_data_beamVWidth);
     fChain->SetBranchAddress("beamX", &beamX, &b_data_beamX);
     fChain->SetBranchAddress("beamY", &beamY, &b_data_beamY);
     fChain->SetBranchAddress("protonX", &protonX, &b_data_protonX);
   fChain->SetBranchAddress("protonY", &protonY, &b_data_protonY);
   fChain->SetBranchAddress("protonZ", &protonZ, &b_data_protonZ);
   fChain->SetBranchAddress("protonPx", &protonPx, &b_data_protonPx);
   fChain->SetBranchAddress("protonPy", &protonPy, &b_data_protonPy);
   fChain->SetBranchAddress("protonPz", &protonPz, &b_data_protonPz);
   fChain->SetBranchAddress("nuTarZ", &nuTarZ, &b_data_nuTarZ);
   fChain->SetBranchAddress("hornCurrent", &hornCurrent, &b_data_hornCurrent);
   fChain->SetBranchAddress("Ndxdz", &Ndxdz, &b_data_Ndxdz);
   fChain->SetBranchAddress("Ndydz", &Ndydz, &b_data_Ndydz);
   fChain->SetBranchAddress("Npz", &Npz, &b_data_Npz);
   fChain->SetBranchAddress("Nenergy", &Nenergy, &b_data_Nenergy);
   fChain->SetBranchAddress("NdxdzNear[5]", NdxdzNear, &b_data_NdxdzNear);
   fChain->SetBranchAddress("NdydzNear[5]", NdydzNear, &b_data_NdydzNear);
   fChain->SetBranchAddress("NenergyN[5]", NenergyN, &b_data_NenergyN);
   fChain->SetBranchAddress("NWtNear[5]", NWtNear, &b_data_NWtNear);
   fChain->SetBranchAddress("NdxdzFar[3]", NdxdzFar, &b_data_NdxdzFar);
   fChain->SetBranchAddress("NdydzFar[3]", NdydzFar, &b_data_NdydzFar);
   fChain->SetBranchAddress("NenergyF[3]", NenergyF, &b_data_NenergyF);
   fChain->SetBranchAddress("NWtFar[3]", NWtFar, &b_data_NWtFar);
   fChain->SetBranchAddress("Norig", &Norig, &b_data_Norig);
   fChain->SetBranchAddress("Ndecay", &Ndecay, &b_data_Ndecay);
   fChain->SetBranchAddress("Ntype", &Ntype, &b_data_Ntype);
   fChain->SetBranchAddress("Vx", &Vx, &b_data_Vx);
   fChain->SetBranchAddress("Vy", &Vy, &b_data_Vy);
   fChain->SetBranchAddress("Vz", &Vz, &b_data_Vz);
   fChain->SetBranchAddress("pdPx", &pdPx, &b_data_pdPx);
   fChain->SetBranchAddress("pdPy", &pdPy, &b_data_pdPy);
   fChain->SetBranchAddress("pdPz", &pdPz, &b_data_pdPz);
   fChain->SetBranchAddress("ppdxdz", &ppdxdz, &b_data_ppdxdz);
   fChain->SetBranchAddress("ppdydz", &ppdydz, &b_data_ppdydz);
   fChain->SetBranchAddress("pppz", &pppz, &b_data_pppz);
   fChain->SetBranchAddress("ppenergy", &ppenergy, &b_data_ppenergy);
   fChain->SetBranchAddress("ppmedium", &ppmedium, &b_data_ppmedium);
   fChain->SetBranchAddress("ptype", &ptype, &b_data_ptype);
   fChain->SetBranchAddress("ptrkid", &ptrkid, &b_data_ptrkid);
   fChain->SetBranchAddress("ppvx", &ppvx, &b_data_ppvx);
   fChain->SetBranchAddress("ppvy", &ppvy, &b_data_ppvy);
   fChain->SetBranchAddress("ppvz", &ppvz, &b_data_ppvz);
   fChain->SetBranchAddress("muparpx", &muparpx, &b_data_muparpx);
   fChain->SetBranchAddress("muparpy", &muparpy, &b_data_muparpy);
   fChain->SetBranchAddress("muparpz", &muparpz, &b_data_muparpz);
   fChain->SetBranchAddress("mupare", &mupare, &b_data_mupare);
   fChain->SetBranchAddress("Necm", &Necm, &b_data_Necm);
   fChain->SetBranchAddress("Nimpwt", &Nimpwt, &b_data_Nimpwt);
   fChain->SetBranchAddress("xpoint", &xpoint, &b_data_xpoint);
   fChain->SetBranchAddress("ypoint", &ypoint, &b_data_ypoint);
   fChain->SetBranchAddress("zpoint", &zpoint, &b_data_zpoint);
   fChain->SetBranchAddress("tvx", &tvx, &b_data_tvx);
   fChain->SetBranchAddress("tvy", &tvy, &b_data_tvy);
   fChain->SetBranchAddress("tvz", &tvz, &b_data_tvz);
   fChain->SetBranchAddress("tpx", &tpx, &b_data_tpx);
   fChain->SetBranchAddress("tpy", &tpy, &b_data_tpy);
   fChain->SetBranchAddress("tpz", &tpz, &b_data_tpz);
   fChain->SetBranchAddress("tptype", &tptype, &b_data_tptype);
   fChain->SetBranchAddress("tgen", &tgen, &b_data_tgen);
   }

   else {
     dk2nu = new bsim::Dk2Nu;
     fChain->SetBranchAddress("dk2nu",&dk2nu);
     fChain->GetEntry(0);
   }
   Notify();
}

#ifdef READ_META
void eventRatesPrism::InitMeta(TTree *tree)
{
	fChainMeta->SetBranchAddress("pots",&potinfile);
        fChainMeta->GetEntry(0);
}//end InitMeta
#endif

Bool_t eventRatesPrism::Notify()
{
   // The Notify() function is called when a new file is opened. This
   // can be either for a new TTree in a TChain or when when a new TTree
   // is started when using PROOF. It is normally not necessary to make changes
   // to the generated code, but the routine can be extended by the
   // user if needed. The return value is currently not used.

   return kTRUE;
}

void eventRatesPrism::Show(Long64_t entry)
{
// Print contents of entry.
// If entry is not specified, print current entry
   if (!fChain) return;
   fChain->Show(entry);
}
Int_t eventRatesPrism::Cut(Long64_t entry)
{
     (void)entry; //avoids unused variable compiler warning
// This function may be called from Loop.
// returns  1 if entry is accepted.
// returns -1 otherwise.
   return 1;
}

bool eventRatesPrism::check_duneprism_input(int DPrism_Index, int DPrism_PlotType, int DPrism_VarType){
    printf("\n Checking DUNEPRISM Plot Inputs:  %d  %d  %d \n", DPrism_Index, DPrism_PlotType, DPrism_VarType);
    if(DPrism_Index <0 || DPrism_Index >= ndets) return false;
    if(DPrism_PlotType < 0 || DPrism_PlotType >= nplots) return false;
    if(DPrism_VarType < 0 || DPrism_VarType >= nh2var) return false; 

    ih2det = DPrism_Index;
    if(ih2det==0) 	which_nd_detector="DUNEPRISM_LAr";
    else if(ih2det==1)  which_nd_detector="DUNEPRISM_GAr";
    else 		which_nd_detector="SAND";

    ih2plt = DPrism_PlotType;
    if(ih2plt == 0) 	which_dprism_plot_type="flux";
    else if(ih2plt==1)	which_dprism_plot_type="cceventrate";	// only ihvar < 2
    else 	 	which_dprism_plot_type="nceventrate";	// only for ih2var < 2

    ih2var = DPrism_VarType;
    if(ih2var==0)	which_dprism_plot_varible="VsOffAxisX"; 	//	"flux"	"EvsTheta"	"prod_zloc"	"prod_theta"	"prod_zloc_vs_theta"   flux is energy, ccevrate, or ncevrate.
    else if(ih2var==1)	which_dprism_plot_varible="VsTheta";
    else if(ih2var==2)	which_dprism_plot_varible="Prod_zloc";
    else if(ih2var==3)	which_dprism_plot_varible="Prod_theta";
    else if(ih2var==4)	which_dprism_plot_varible="Prod_zloc_vs_theta";
    else if(ih2var==5)	which_dprism_plot_varible="Prod_xloc";
    else if(ih2var==6)	which_dprism_plot_varible="Prod_yloc";
    else if(ih2var==7)	which_dprism_plot_varible="Prod_rholoc";
    //if(ih2var>0) nwindows=1;	// only center for vars prod_zloc, prod_theta, & prod_zloc_vs_theta? Give user the option to do whatever

    printf("\n\tCreating: %s %s %s %s\n", isUnosc ? "Unosc" : "Osc", which_nd_detector.c_str(), which_dprism_plot_type.c_str(), which_dprism_plot_varible.c_str() );
    return true;
}//check_duneprism_input


#endif // #ifdef eventRatesPrism_cxx
