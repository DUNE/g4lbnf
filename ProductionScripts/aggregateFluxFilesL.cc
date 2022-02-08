//check if x not nan or inf: isfininte(x);

//#include "TROOT.h"
#include <TROOT.h>
#include <TKey.h> // Correct header file for TKeys & TKeyList?
#include <TList.h> // GetListOfKeys is a TLikst. Use TIter
#include <TClass.h> // Maybe not necessairy.
#include <TH1.h>
#include <TF1.h>
#include <TH2.h>
#include <TF2.h>
#include <TH3.h>
#include <TF3.h>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <fstream>
#include <TStyle.h>
#include <TCanvas.h>
#include <TGraph.h>
#include <TMultiGraph.h>
#include <TGraphErrors.h>
#include <TGraphAsymmErrors.h>
#include <TProfile.h>
#include <TMath.h>
#include <TFile.h>
#include <TLine.h>
#include <vector>
#include <TFormula.h>
#include <TClass.h>
#include <Riostream.h>
#include <TTree.h>
#include <TRandom3.h>
#include <TDirectory.h>
#include <TLegend.h>
#include <TVirtualFitter.h>
#include <TFitResult.h>
#include <TFitResultPtr.h>
#include <TLatex.h>
#include <cmath>
#include <math.h>
#include <sys/stat.h>

using namespace std;
using namespace TMath;

//#define run_local_user // Enable to run locally and have the program grab the user parameter from the linux env; this doesn't work on the grid...

struct user_input{
  std::string end_merge_string = std::string("DUNE_AllHistos.root");
  std::string input_flux_dir = std::string("./");
  std::string input_flux_histo = std::string("blah");
  std::string output_flux_dir = std::string("./"); 
  std::string output_flux_histo = std::string("blah2");
  std::string user_input_filepath = std::string("./");
  std::string output_histos_filename = std::string("./blah3");
  std::string user = std::string("beam");
  std::string version = std::string("v3r5p9");
  std::string macro = std::string("OptimizedEngineeredNov2017");
  std::string current = std::string("neutrino");
  std::string disk = std::string("scratch");
  std::string physics_list = std::string("QGSP_BERT");
//  TH1D *vth1[1000];
  int ihist = 0;
  int nhist = 0;
  int n_files = 1;
  int start_index = 1;
  int pot_per_file = 100000;
  bool on_grid = false;
  bool force_output_filename = false;
  bool force_user_input_filepath = false;
  bool force_output_dir = false;
  bool merging_aggregated_files = false;
};

//void make_aggregated_file(const string& fin, const string& fout, int pot_per_file, int jobid, bool on_grid);
void make_merge_aggregated_file(user_input& s); // Make aggregated file, and/or merge standard alcove files into an aggregated file
void make_aggregated_file(const std::string& fin, const std::string& fout, int pot_per_file, int start_index, int n_files, bool on_grid);

//---------------------------------------------------
//---------------------------------------------------
//
//	fexist & fsize functions
//
//---------------------------------------------------
//---------------------------------------------------
bool fexist(const char* file1){ 
	ifstream infile(file1); 
	return infile.good();	//1 is exists, 0 is doesn't exist
} 

int fsize(const char* file1){
 	int size=0, exist;
 	exist = fexist(file1);
 	if(exist!=1) {
 		 printf("\n File %s doesn't exist\n",file1);
 		 return 0;
 	}
 	streampos begin, end;
 	ifstream myfile(file1, ios::binary);
 	begin = myfile.tellg();
 	myfile.seekg (0, ios::end);
 	end = myfile.tellg();
 	myfile.close();
 	size = end - begin;
  	return size;
}// end fsize

//---------------------------------------------------
//---------------------------------------------------
//
//	check_if_good_file function
//
//---------------------------------------------------
//---------------------------------------------------
bool check_if_good_file(const string& opt){
    string strtmp;
#define PRINT_GOOD_CHECK_INFO
#ifdef PRINT_GOOD_CHECK_INFO
    printf("\n Checking %s \n", opt.c_str());
#endif
    if(!fexist(opt.c_str())){
	printf("\t^^ does not exist; skipping\n");
	return false;
    }

    TFile *tmp = TFile::Open( opt.c_str() );
    if( tmp->IsZombie() ){
        tmp->Close();
        printf("\n %s is Zombie...\n", opt.c_str() );
        return false;
    }

    TIter keyList(tmp->GetListOfKeys());
    TKey *key;
    while (( key = (TKey*)keyList() )){
        TClass *cl = gROOT->GetClass(key->GetClassName());
        if( !cl->InheritsFrom("TH1") ) continue;
        TH1 *h1 = (TH1*)key->ReadObj();
        strtmp.assign( h1->GetName() );
//        printf("\n \t %s ( =?= %s)",strtmp.c_str(), (strtmp.compare("numu_flux_forplots")==0) ? "true":"false" );
        if( strtmp.compare("numu_flux")!=0 && strtmp.compare("numu_flux_forplots")!=0) continue;
        else if( h1->Integral() > 0. ){	// This may be a bad condition
          tmp->Close();
#ifdef PRINT_GOOD_CHECK_INFO
          printf("\n %s is GOOD...\n", opt.c_str() );
#endif
          return true;
        }// end if, else if
    }// end while
    tmp->Close();
#ifdef PRINT_GOOD_CHECK_INFO
    printf("\n %s doesnt have histos...\n", opt.c_str());
#endif
    return false;
}// end check_if_good_file


//---------------------------------------------------
//---------------------------------------------------
//
//	returns string with "proper" xrootd enabled path if reading from PNFS (dCache)
//
//---------------------------------------------------
//---------------------------------------------------
std::string change_to_xrootd_path(std::string temp){
//  pnfs access via root streaming is now not OK. Must switch to xrootd. Dec 2021 -Pierce Weatherly
//  std::string input_flux_dir_fe =  "/pnfs/dune/"+disk+"/users/"+input_user+"/fluxfiles/g4lbne/"+version+"/"+physics_list+"/"+macro+"/"+current+"/flux/";
//  std::string rootxdstr = "root://fndca1.fnal.gov:1094/pnfs/fnal.gov/usr/dune/";
//  std::string input_flux_dir =  rootxdstr+disk+"/users/"+input_user+"/fluxfiles/g4lbne/"+version+"/"+physics_list+"/"+macro+"/"+current+"/flux/";

  // pnfs - dCache access via XROOTD logic
  bool enable_xrootd = true;
  std::string temp_inputFile = temp;
  std::string rootxdstr = "root://fndca1.fnal.gov:1094/pnfs/fnal.gov/usr/";
  std::size_t index = temp_inputFile.find("/pnfs/");
  if( index == std::string::npos || index != 0) enable_xrootd = false; // cannot find /pnfs/
  else if(index == 0) enable_xrootd = true; // if the path starts with /pnfs/ , then go ahead and use xrootd.
  if(enable_xrootd){
        temp_inputFile.replace(0,6,rootxdstr);
        printf("\n Replacing string for inputFIle %s\n\t with XROOTD path: %s\n", temp.c_str(), temp_inputFile.c_str() );
  }else printf("\n Input File not on /pnfs/ (dCache) or is already an appropriate XROOTD URL; File path: %s\n", temp_inputFile.c_str() );
  return temp_inputFile;
}



//--------------------------
//
//	main
//
//--------------------------
int main(int argc, char* argv[]) {
  printf("\n================\tBegining aggregateFluxFilesL.cc\t================ \n");
  std::string user = std::string("beam");  // use beam
  std::string s_user = std::string("beam");
#ifdef run_local_user
  s_user = getenv("USER") ;   // Pierce Weatherly added so that user is addaptive, but doesn't overide --user= option
  std::cerr << "Env user: "<<s_user<<std::endl;
  if( !s_user.empty() ) user = s_user;            // Pierce Weatherly added so that user is addaptive, but doesn't overide --user= option
  printf("\n >>>>>>>>>>>>>>>>>>>>   aggregateFluxFilesL Begin\n\tEvn User: <%s> \n",s_user.c_str());
#endif
  user_input s_ui;
  bool force_output_filename = false;
  bool force_user_input_filepath = false;
  bool force_output_dir = false;
  std::string user_input_filepath="DUMMY";
  std::string input_flux_histo;
  std::string input_histos_file;
  std::string output_histos_filename="DUMMY";
  std::string output_flux_dir;
  std::string start_index_string;
  std::string end_index_string;
  // std::ostringstream start_convert;
  // std::ostringstream end_convert;

  std::string version = std::string("v3r5p9");
  std::string macro = std::string("OptimizedEngineeredNov2017"); 
  std::string current = std::string("neutrino"); 
  std::string location = std::string("DUNEND"); 
  std::string disk = std::string("scratch"); 
  std::string physics_list = std::string("QGSP_BERT"); 
  int n_files = 250; 
  int start_index = 1; 
  int pot_per_file = 100000;
  bool on_grid = false;
  bool dk2nu=true;
  int alcove=1;
  
  char* myFile, myPath, myOutPath;

   for (int i = 1; i < argc; i++) { 
      std::string tmpStr = std::string(argv[i]);
         if (tmpStr.find("--user=") == 0) {
	                //01234567
	     user = tmpStr.substr(7);
         } else if (tmpStr.find("--version=") == 0) {
	                       //012345678910123456789
	     version = tmpStr.substr(10);
         } else if (tmpStr.find("--macro=") == 0) {
	                       //012345678910123456789
	     macro = tmpStr.substr(8);
         } else if (tmpStr.find("--current=") == 0) {
	                       //01234567890123456789
	     current = tmpStr.substr(10);
         } else if (tmpStr.find("--location=") == 0) { // This is the detector
	                       //01234567890123456789
	     location = tmpStr.substr(11);
	     std::cout<<"location is "<<location<<std::endl;
	     printf("\t--location not used; all locations will be aggregated\n");
	 } else if (tmpStr.find("--disk=") == 0) {
	                       //012345678910123456789
	   disk = tmpStr.substr(7);
	   std::cout<<"disk is "<<disk<<std::endl;
         } else if (tmpStr.find("--physics_list=") == 0) {
	                       //012345678910123456789
	     physics_list = tmpStr.substr(15);
	     std::cout<<"Physics list is "<<physics_list<<std::endl;
         } else if (tmpStr.find("--n_files=") == 0) {
	                       //012345678910123456789
	     n_files = atoi((tmpStr.substr(10)).c_str());
         } else if (tmpStr.find("--start_index=") == 0) {
	                       //012345678910123456789
	     start_index = atoi((tmpStr.substr(14)).c_str());
         } else if (tmpStr.find("--pot_per_file=") == 0) {
	                       //012345678910123456789
	     pot_per_file = atoi((tmpStr.substr(15)).c_str());
	     std::cout<<"pot_per_file "<<pot_per_file<<std::endl;
         } else if (tmpStr.find("--on_grid=") == 0) {
	                       //012345678910123456789
	     std::string log_on_grid = tmpStr.substr(10);
	     if ((log_on_grid == std::string("false")) || (log_on_grid == std::string("False"))) on_grid=false;
	     if ((log_on_grid == std::string("true")) || (log_on_grid == std::string("True"))) on_grid=true;
         } else if (tmpStr.find("--dk2nu=") == 0) {
	                       //012345678910123456789
	     std::string log_dk2nu = tmpStr.substr(8);
	     if ((log_dk2nu == std::string("false")) || (log_dk2nu == std::string("False"))) dk2nu=false;
	     if ((log_dk2nu == std::string("true")) || (log_dk2nu == std::string("True"))) dk2nu=true;
	     printf("\n\t--dk2nu option not used; no dk2nu files are opened/used by this program.\n");
         } else if (tmpStr.find("--alcove=")==0) {
         	alcove = atoi((tmpStr.substr(9)).c_str());
		printf("\n\t--alcove not used; all alcoves will be aggregated\n");
         } else if (tmpStr.find("--force_output=") == 0) {
	                       //01234567890123456789
		output_histos_filename=tmpStr.substr(15);
		force_output_filename = true;
         } else if (tmpStr.find("--fout_location=") == 0) {
	                       //01234567890123456789
		output_flux_dir=tmpStr.substr(16);
		force_output_dir = true;
		printf("\n forcing output location to this directory: %s \n",output_flux_dir.c_str());
         } else if (tmpStr.find("--force_input=") == 0) {
	                       //01234567890123456789
		user_input_filepath=tmpStr.substr(14);
		force_user_input_filepath = true;
         } else {
             std::cout << " Unrecognized argument .\n" << tmpStr << " Fatal, exit here! \n " << std::endl;
	     exit(2);   
         }   
   }// end args
   std::string G4LBNEWORKDIR = getenv("G4LBNEWORKDIR");
   std::string DK2NU = getenv("DK2NU");


   s_ui.user = user;
   s_ui.version = version;
   s_ui.macro = macro;
   s_ui.current = current;
   s_ui.disk = disk;
   s_ui.physics_list = physics_list;
   s_ui.n_files = n_files;
   s_ui.start_index = start_index;
   s_ui.pot_per_file = pot_per_file;
   s_ui.on_grid = on_grid;
   s_ui.force_output_filename = force_output_filename;
   s_ui.force_user_input_filepath = force_user_input_filepath;
   s_ui.user_input_filepath = user_input_filepath;
   s_ui.output_histos_filename = output_histos_filename;
   s_ui.output_flux_dir = output_flux_dir;
   s_ui.force_output_dir = force_output_dir;

//   eventRatesAlcove t(user, version, macro, current, location, disk, physics_list, n_files, start_index, pot_per_file, on_grid, dk2nu);
      			
  std::cout << " Event Rate class loaded.. " << std::endl;
  std::cout << " Arguments are " << std::endl;
  std::cout << " user = " << user << std::endl; 
  std::cout << "  version = " << version << std::endl;
  std::cout << "  macro = " << macro << std::endl;
  std::cout << "  current = " << current << std::endl;
//  std::cout << "  alcove = " << alcove << std::endl; 
//  std::cout << "  location = " << location << std::endl;
  std::cout << "  disk = " << disk << std::endl;
  std::cout << "  physics_list = " << physics_list << std::endl;
  std::cout << "  n_files " << n_files << std::endl; 
  std::cout << "  start_index " <<  start_index << std::endl; 
  std::cout << "  pot_per_file " <<  pot_per_file << std::endl;
  if(force_output_filename) std::cout << "  output_histos_file " <<  output_histos_filename << std::endl;  
  if (on_grid) std::cout << " We are on the grid .. " << std::endl; 
  else  std::cout << " We are NOT on the grid .. " << std::endl;
	//--------------------------
	//
	//	process file names
	//
	//--------------------------

  // Moved to here so debugging info dumps out --Pierce Weatherly 20200218
  printf("\t aggregating Histograms \n");
  //start_convert << start_index;  start_index_string = start_convert.str();  end_convert << start_index + n_files;  end_index_string = end_convert.str();
  
//  pnfs access via normal root streaming is now not OK. Must switch to xrootd. June 2020 -Pierce
//  std::string input_flux_dir =  "/pnfs/dune/"+disk+"/users/"+input_user+"/fluxfiles/g4lbne/"+version+"/"+physics_list+"/"+macro+"/"+current+"/flux/";
  std::string rootxdstr = "root://fndca1.fnal.gov:1094/pnfs/fnal.gov/usr/dune/";
  std::string input_flux_dir =  rootxdstr+disk+"/users/"+user+"/fluxfiles/g4lbne/"+version+"/"+physics_list+"/"+macro+"/"+current+"/flux/histos/";
  if(force_user_input_filepath){ 
	input_flux_dir = change_to_xrootd_path(user_input_filepath);
	printf("\n Forcing input filename template: %s \n", input_flux_dir.c_str());
  }
  if(on_grid) {
    force_user_input_filepath = false;
    input_flux_dir = getenv("_CONDOR_SCRATCH_DIR");
    input_flux_dir += "/";
    std::cout<<"Running on grid, so getting flux files from local disk: "<<input_flux_dir<<std::endl;
  }

  if(!force_output_dir) output_flux_dir = on_grid ? input_flux_dir : "/dune/data/users/"+user+"/fluxfiles/g4lbne/"+version+"/"+physics_list+"/"+macro+"/"+current+"/flux/histos/";
    

  //input histo name
  input_flux_histo   = "histos_g4lbne_"+version+"_"+physics_list+"_"+macro+"_"+current+"_";
  // loop over histo fies to aggregate
  // old make_aggregated_file(input_histos_file, output_histos_file, pot_per_file, start_index, n_files, on_grid);

  s_ui.input_flux_dir = input_flux_dir;
  s_ui.output_flux_dir = output_flux_dir;
  s_ui.input_flux_histo = input_flux_histo;

  make_merge_aggregated_file(s_ui);

  printf("\n Program aggregateFluxFilesL Finished \n\n");
} // end main




//--------------------------------------------------------------------------------------------
//--------------------------------------------------------------------------------------------
//
//   Make aggregated file, and/or merge standard alcove files into a single aggregated file
//
//--------------------------------------------------------------------------------------------
//--------------------------------------------------------------------------------------------
void make_merge_aggregated_file(user_input& s){
  std::string strtmp, strtmp2, strtmp3;
  int ihist1=0, ihist1_max = 1000;
  int ihist2=0, ihist2_max = 30;
  int ihist3=0, ihist3_max = 10;
  const int nFiles = 2; // ND & FD
  std::string tmp_string;
  char dummy_char[800], hname[300];
  int end_index = s.start_index + s.n_files -1; // 
  Long64_t totalpot[nFiles] = {0};
  int nGood[nFiles] = {0};
  std::string output_histos_file="DUMMY";


  if(s.n_files==1) sprintf(dummy_char,"%d_", s.start_index );
  else sprintf(dummy_char,"%d_to_%d_", s.start_index, end_index );
  std::string start_index_string; 
  start_index_string.assign(dummy_char);

  if(!s.force_output_filename)  output_histos_file = s.output_flux_dir + s.input_flux_histo + start_index_string + s.end_merge_string ;
  else	output_histos_file = s.output_flux_dir + s.output_histos_filename +"_"+start_index_string+".root";
  

  printf("\n Creating Output: %s\n\n",output_histos_file.c_str());
  bool file_exists = false;


  TFile *tfout = new TFile(output_histos_file.c_str(),"recreate");	// WHY IS dk2nu loading here!!!!!!!
	//  printf("\n pot/file: %d (%d) \t jobID: %d (%d)\n",potperfile,pot_per_file,jobID, jobid);

  TTree *ttout = new TTree("MC_Parameters","POT/file & jobID used for generating the MC for these histograms; nGoodFiles is ND_Alc1, FD_Alc1, ND_Alc2, FD_Alc2,...");
  ttout->Branch("start_index", &s.start_index, "start_index/I");
  ttout->Branch("end_index", &end_index, "end_index/I");
  ttout->Branch("n_files", &s.n_files, "n_files/I");
  ttout->Branch("nGoodFiles",nGood,"nGoodFiles[2]/I");
  ttout->Branch("histos_per_detector_1D",&ihist1_max,"histos_per_detector_1D/I");
  ttout->Branch("histos_per_detector_2D",&ihist2_max,"histos_per_detector_2D/I");
  ttout->Branch("histos_per_detector_3D",&ihist3_max,"histos_per_detector_3D/I");
  ttout->Branch("potperfile", &s.pot_per_file, "potperfile/I");
  ttout->Branch("totalpot", totalpot, "totalpot[2]/L");

  TFile *tmp;
  TKey *key;

  std::vector<std::string> fEndVec;
  sprintf(dummy_char,"DUNEND");  // "_DUNEND_alcove1.root"
  fEndVec.push_back(tmp_string.assign(dummy_char));
  sprintf(dummy_char,"DUNEFD");  // "_DUNEND_alcove1.root"
  fEndVec.push_back(tmp_string.assign(dummy_char));

  std::string fin = s.input_flux_dir + s.input_flux_histo;	// + start_index_string;	//   input_histos_file  
  printf("\n Geting Input: %s\n\n",fin.c_str());

  std::vector<std::string> h1NameVec;
  std::vector<std::string> h2NameVec;
  std::vector<std::string> h3NameVec;
  
//  std::vector<std::string> fFileVec;
//  for(int ii=0; ii<nFiles; ii++){
//    for(int jj=s.start_index; jj<=end_index; jj++){
//	sprintf(dummy_char,"%s%d_%s.root",fin.c_str(), jj, fEndVec[ii].c_str() ); 
//	fFileVec.push_back(tmp_string.assign(dummy_char));  
//    }// done looping over jobID numbers
//  }
  const int mnth2 = 30;
  const int mnth3 = 10;
  TH1D *vth1[1000];
  TH2F *vth2[mnth2]; // cause I switched the diagnostics over to TH2F
  TH3F *vth3[mnth3];
  for(int ii=0; ii< (int) fEndVec.size(); ii++){ // loop over input files
    ihist1=0; ihist2=0; ihist3=0;
    if(h1NameVec.size()) h1NameVec.clear();
    if(h2NameVec.size()) h2NameVec.clear();
    if(h3NameVec.size()) h3NameVec.clear();
    for(int jj=s.start_index; jj<= end_index; jj++){
      sprintf(dummy_char,"%s%d_%s_AllHistos.root",fin.c_str(), jj, fEndVec[ii].c_str() ); 
#define PRINT_AlcoveFiles
#ifdef PRINT_AlcoveFiles
      printf("\t %s \n",dummy_char);
#endif
      file_exists=false;
      file_exists = check_if_good_file(std::string(dummy_char));
      if(!file_exists){  printf("\n\t Bad File: %s \n", dummy_char);  continue; }
      else{
 	nGood[ii]++;
	printf("\n\t Opening %s \n", dummy_char);
	tmp = TFile::Open(dummy_char);
	if(jj==s.start_index){
	  // Now Get histograms from first file:
  	  TIter keyList(tmp->GetListOfKeys());
  	  while (( key = (TKey*)keyList() )){
		tmp->cd();
      		TClass *cl = gROOT->GetClass(key->GetClassName());
      		if( cl->InheritsFrom("TH1")  ){ 
	  //    TH1D *h1 = (TH1D*)(key->ReadObj())->Clone();	  //    vth1.push_back( (TH1*)h1 );	  //    vth1[ihist]->Add( h1 );	  //    strtmp.assign( h1->GetName() );
      		  vth1[ihist1] = (TH1D*)(key->ReadObj())->Clone();
      		  vth1[ihist1]->SetDirectory(0);
      		  strtmp.assign( vth1[ihist1]->GetName() );
		  h1NameVec.push_back(strtmp);
                }else if( cl->InheritsFrom("TH2")  ){
		  if(ihist2>=mnth2){	printf("\n Too many TH2s; max set to %d currently in aggregateFluxFilesL.cc\n",mnth2); continue;  }
      		  vth2[ihist2] = (TH2F*)(key->ReadObj())->Clone();
      		  vth2[ihist2]->SetDirectory(0);
      		  strtmp.assign( vth2[ihist2]->GetName() );
		  h2NameVec.push_back(strtmp);
		}else if( cl->InheritsFrom("TH3") ){
		  if(ihist3>=mnth3){	printf("\n Too many TH3s; max set to %d currently in aggregateFluxFilesL.cc\n",mnth3); continue;  }
      		  vth3[ihist3] = (TH3F*)(key->ReadObj())->Clone();
      		  vth3[ihist3]->SetDirectory(0);
      		  strtmp.assign( vth3[ihist3]->GetName() );
		  h3NameVec.push_back(strtmp);
		}else continue;
		strtmp2 = strtmp +"_"+ fEndVec[ii];
      		if( cl->InheritsFrom("TH1")  ){ 
			vth1[ihist1]->SetName( strtmp2.c_str() );
			strtmp.assign( vth1[ihist1]->GetTitle() );
			strtmp3 = fEndVec[ii]+" " + strtmp;
			vth1[ihist1]->SetTitle( strtmp3.c_str() );
      		}else if( cl->InheritsFrom("TH2")  ){ 
			vth2[ihist2]->SetName( strtmp2.c_str() );
			strtmp.assign( vth2[ihist2]->GetTitle() );
			strtmp3 = fEndVec[ii]+" " + strtmp;
			vth2[ihist2]->SetTitle( strtmp3.c_str() );
      		}else if( cl->InheritsFrom("TH3")  ){ 
			vth3[ihist3]->SetName( strtmp2.c_str() );
			strtmp.assign( vth3[ihist3]->GetTitle() );
			strtmp3 = fEndVec[ii]+" " + strtmp;
			vth3[ihist3]->SetTitle( strtmp3.c_str() );
		}
#define PRINT_HISTO_IN_FILE
#ifdef PRINT_HISTO_IN_FILE
      		printf("\t\t%s ; %s \n",strtmp2.c_str(), strtmp3.c_str());	//vth1[ihist]->GetName());
#endif
		//tfout->cd();
		//vth1[ihist]->Write();
		//TH1D *tmp_hist = (TH1D*) vth1[ihist]->Clone();
      		if(cl->InheritsFrom("TH1") )ihist1++;
      		if(cl->InheritsFrom("TH3") )ihist2++;
      		if(cl->InheritsFrom("TH2") )ihist3++;

  	  }// done while looping over objects in the file
	  ihist1_max = ihist1;
	  ihist2_max = ihist2;
	  ihist3_max = ihist3;
        }// done with first file
        else{   // use loop over histograms up to ihistmax value, and use Get & GetName
      		for(ihist1=0; ihist1<ihist1_max; ihist1++){
        	  //sprintf(hname,"%s",vth1[ihist1]->GetName() );
        	  vth1[ihist1]->Add( (TH1D*) tmp->Get(h1NameVec[ihist1].c_str()) );
      		}// loop over histograms	
      		for(ihist2=0; ihist2<ihist2_max; ihist2++){
        	  //sprintf(hname,"%s",vth2[ihist2]->GetName() );
        	  vth2[ihist2]->Add( (TH2D*) tmp->Get(h2NameVec[ihist2].c_str()) );
      		}// loop over histograms	
      		for(ihist3=0; ihist3<ihist3_max; ihist3++){
        	  //sprintf(hname,"%s",vth3[ihist3]->GetName() );
        	  vth3[ihist3]->Add( (TH3D*) tmp->Get(h3NameVec[ihist3].c_str()) );
      		}// loop over histograms	
	}//end else

  	if(tmp) tmp->Close();
      }// end if file_exists
    }// done looping over jobIDs for this det location & alcove #
    // Now, for this alcove set, scale the histos
    tfout->cd();
    int ihist=0;
    for(ihist=0; ihist<ihist1_max; ihist++){
	if(nGood[ii]>1) vth1[ihist]->Scale(1./nGood[ii]);
	vth1[ihist]->Write();
    }// done saving histos for this det location & alcove #
    if(ihist2_max > 0){
      for(ihist=0; ihist<ihist2_max; ihist++){
	if(nGood[ii]>1) vth2[ihist]->Scale(1./nGood[ii]);
	vth2[ihist]->Write();
      }// done saving histos for this det location & alcove #
    }
    if(ihist3_max > 0){
      for(ihist=0; ihist<ihist3_max; ihist++){
	if(nGood[ii]>1) vth3[ihist]->Scale(1./nGood[ii]);
	vth3[ihist]->Write();
      }// done saving histos for this det location & alcove #
    }
  }// done looping over alcove files
  printf("\n ihist_max = %d\n", ihist1_max);
  tfout->cd();
  for(int kk=0; kk<nFiles; kk++) totalpot[kk] = s.pot_per_file*nGood[kk];
  ttout->Fill();
  ttout->Show(0);
  ttout->Write();
  if(tfout)tfout->Close();
  printf("\n  Done making %s\n", output_histos_file.c_str() );
}// end make_merge_aggregated_file
