//	Merge Histograms in Good histo files and good fast mc files.
//	-Pierce Weatherly 20200710	//  v1p0 change loop over histogram array to grab the object using GetName in subsequent files, instead of using TKeys, after getting histos from first file.
//	-Pierce Weatherly 20201130	//  v1p1 Update method of checking to see if a file is good/not-a-zombie.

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
#include <chrono> // for clock
#include <ctime>  //for clock
#include <sstream>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <fstream>
#include <TParameter.h>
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
#include <cmath>
#include <math.h>
#include <sys/stat.h>
#define sqrt2 1.41421356237
#define pi 3.14159265358979323846
using namespace std;
using namespace TMath;

#define PRINT_FILE_INFO // Debuging
//#define PRINT_GOOD_CHECK_INFO
//#define check_for_problem

const int nAlcFiles = 6;

struct mc_param_tree{
  string tree_name="MC_Parameters";
  string tree_title="POT/file & jobID used for generating the MC for these histograms; nGoodFiles is ND_Alc1, FD_Alc1, ND_Alc2, FD_Alc2, ..., for the 6 alcove files";
  string filename="na";
  Long64_t totalpot[6]={0};
  int start_index = 0;
  int end_index = 0;
  int n_files = 0;
  int nGood[6] = {0};
  int nAlcoveFiles=6;
  int ihist_per_alcove = 0;
  int ihist_max = -1; // nAlcFiles * ihist_per_alcove   
  int pot_per_file = 0;
};

void set_write_MCParamTree(TTree& ttout, mc_param_tree& s){
  ttout.Branch("start_index", &s.start_index, "start_index/I");
  ttout.Branch("end_index", &s.end_index, "end_index/I");
  ttout.Branch("n_files", &s.n_files, "n_files/I");
  ttout.Branch("nAlcoveFiles",&s.nAlcoveFiles,"num_alcove_files_per_job/I");
  ttout.Branch("nGoodFiles",s.nGood,"nGoodFiles[6]/I");
  ttout.Branch("nHistos",&s.ihist_max,"histos_in_this_file/I");
  ttout.Branch("histos_per_alcove",&s.ihist_per_alcove,"histos_per_alcove/I");
  ttout.Branch("potperfile", &s.pot_per_file, "potperfile/I");
  ttout.Branch("totalpot", s.totalpot, "totalpot[6]/L");
  return;
}

TTree* make_output_ttree(mc_param_tree& s){
  TTree *ttout = new TTree(s.tree_name.c_str(),s.tree_title.c_str() );
  set_write_MCParamTree(*ttout, s);
  return ttout;
}// end make_output_ttree


void read_input_ttree(TTree& t_in, mc_param_tree& s){ // use as read_input_ttree(*t_in, s)
  t_in.SetBranchAddress("start_index", &s.start_index); // "start_index/I");
  t_in.SetBranchAddress("end_index", &s.end_index); // "end_index/I");
  t_in.SetBranchAddress("n_files", &s.n_files); // "n_files/I");
  t_in.SetBranchAddress("nGoodFiles",s.nGood); //,"nGoodFiles[6]/I");
//  t_in.SetBranchAddress("histos_per_alcove",&s.ihist_per_alcove); //,"histos_per_alcove/I");
  t_in.SetBranchAddress("histos_per_file",&s.ihist_per_alcove); //,"histos_per_alcove/I");
  t_in.SetBranchAddress("potperfile", &s.pot_per_file); // "potperfile/I");
  t_in.SetBranchAddress("totalpot", s.totalpot); // "totalpot[6]/L");
  return;
}

void print_MCParam_struct(mc_param_tree& so){
  printf("\n Filename: %s ",so.filename.c_str() );
  printf("\n  Tree Name: %s \n\t Tree Title: %s",so.tree_name.c_str(), so.tree_title.c_str() );
  printf("\n\t Start %d  End %d \n", so.start_index, so.end_index);
  printf("\t n_files: %d ", so.n_files);
  printf("\t pot/file: %d ", so.pot_per_file);
  printf("\t ihist_per_alcove %d, ihist_max %d\n", so.ihist_per_alcove, so.ihist_max);
  printf("\t nGood: ");
  for(int jj=0; jj<nAlcFiles; jj++) printf(" [%d] = %d, ",jj, so.nGood[jj]);
  printf("\n\t totalpot: ");
  for(int jj=0; jj<nAlcFiles; jj++) printf(" [%d] = %ld, ",jj, so.totalpot[jj]);
  printf("\n");  
} 

void equate_mc_param_tree(mc_param_tree& si, mc_param_tree& so){
  so.start_index = si.start_index;
  so.end_index = si.end_index;
  so.n_files  = si.n_files;
  so.ihist_per_alcove = si.ihist_per_alcove;
  so.ihist_max = si.ihist_max;
  so.pot_per_file = si.pot_per_file;
  for(int jj=0; jj<nAlcFiles; jj++){
    so.nGood[jj] = si.nGood[jj];
    so.totalpot[jj] = si.totalpot[jj];
  }
  so.tree_name = si.tree_name;
  so.tree_title = si.tree_title;
  bool print_stuff=false;
  if(print_stuff) print_MCParam_struct(so);
}

void add_to_out_tree(mc_param_tree& si, mc_param_tree& so){
  bool print_junk = false;
  if(si.start_index < so.start_index) so.start_index = si.start_index;
  if(si.end_index > so.end_index) so.end_index = si.end_index;
  so.n_files += si.n_files;
  for(int jj=0; jj<nAlcFiles; jj++){
    so.nGood[jj] += si.nGood[jj];
    so.totalpot[jj] += si.totalpot[jj];
  }  
  bool print_stuff=false;
  if(print_stuff) print_MCParam_struct(so);
  if(so.pot_per_file != si.pot_per_file) printf("\n\t Warning!!! Bad match for PoT/File: Expected: %d, Found %d, \n\t\t in file %s",so.pot_per_file, si.pot_per_file, si.filename.c_str() );
  return;
}

bool fexist(const char* file1){ 
  ifstream infile(file1); 
  return infile.good(); 
}  // 1 is exists, otherwise doesn't exist

int fsize(const char* file1){
  int size=0, exist;
  exist = fexist(file1);
  if(exist!=1) {
    printf("\n File %s doesn't exist\n",file1);
   return -1;
  }
  streampos begin, end;
  ifstream myfile(file1, ios::binary);
  begin = myfile.tellg();
  myfile.seekg (0, ios::end);
  end = myfile.tellg();
  myfile.close();
  size = end - begin;
  return size;
}

//! returns string with "proper" xrootd enabled path if reading from PNFS (dCache)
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


// ------------------------------------------------------------------------------------------------------------------------------------------------
// Custom Functions  ------------------------------------------------------------------------------------------------------------------------------
// ------------------------------------------------------------------------------------------------------------------------------------------------

void dump_readin_blurb(){
    printf("\n\t ./merge_AggregatedAlcoveHistosL --list_file <input_list_file.txt> --output <output_merged_histo_file.root> --potperfile <int potperfile>");
    printf("\n\t ./merge_AggregatedAlcoveHistosL -l <input_list_file.txt> -o <output_merged_histo_file.root> -p <int potperfile>");
    printf("\n\t\t <input_list_file.txt> is the input list file generated by the mewrge_histos.xrootd.py scrpit, and populated by xrootd-adjusted file locations from pnfs and their (non-zero) file sizes");
    printf("\n\t\t <int potperfile> is the number of pot used to generate MC for histogram file");
    printf("\n\t\t Optional Argument: --nfiles or -n <int nfiles>, where nfiles = max number of files to merge\n");
    printf("\n");
    printf("\n");
    return;
}

//#define PRINT_GOOD_CHECK_INFO
bool check_if_good_file(const string& opt){
    std::string strtmp, s_nmf="numu_flux";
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
	if( strtmp.find(s_nmf) == std::string::npos ) continue; // if the string does not contains s_nmf, continue
        //  if( strtmp.compare("numu_flux")!=0 && strtmp.compare("numu_flux_forplots")!=0) continue; // original code
        else if( h1->Integral() > 0. ){
	  tmp->Close();
#ifdef PRINT_GOOD_CHECK_INFO
	  printf("\n %s is GOOD...\n", opt.c_str() );
#endif
	  return true;
	}
    }
    tmp->Close();
#ifdef PRINT_GOOD_CHECK_INFO
    printf("\n %s doesnt have histos...\n", opt.c_str());
#endif
    return false;
}




// ------------------------------------------------------------------------------------------------------------------------------------------------
// Begin Main -------------------------------------------------------------------------------------------------------------------------------------
// ------------------------------------------------------------------------------------------------------------------------------------------------

int main(int argc, char *argv[]){
  char fname[500],txtfile_in[500],outfile[500], hname[100], htitle[300];
  string opt, opt_fsize, strtmp;
  int requirements=0;
  int nfiles=-1, nfilesmax=-1; // nfiles = number of files in file-list, nfilesmax = max number of files to loop over.
  int ifiles=-1; // ifiles = loop number while reading in file. Used as a crosscheck against nfiles
  int potperfile=250000;
  long fTotalPOT = potperfile;
  double integral_check=0.;
  bool is_good_file = false;
  int ihist=0, ihistmax=0;		// define the <const int ihistmax=0;> variable later
  double det_x=0, det_y=0, det_z=0;
  int ifnum_check_start = 0, ifnum_check_end = 0, nemptyfiles = 0, nbadfiles=0, server_no=1096;
  long filesize = -1;
  mc_param_tree s_mcpt_out;

#ifdef check_for_problem
  ifnum_check_start = 1028+3;  // -Pi
  ifnum_check_end = ifnum_check_start+50;
#endif

  TKey *key;
//  vector<TH1*> vth1;    
//  TH1D *vth1[1000];  // define after knowing how many TH1's we have: TH1D *vth1[ihistmax];
  vector<string> vstr;

  // For delta time 
  auto tstart = std::chrono::system_clock::now();
  auto tprev = std::chrono::system_clock::now();
  auto tnow = std::chrono::system_clock::now();
  std::chrono::duration<double> elapsed_seconds;	// = end-start;

  TFile *tfout;	// = new TFile(outfile,"recreate");

  //  int ifirst=1, ilast=1; // first run number to merge. Optional, but not yet implemented

  if(argc<2){
    printf("\n Error: Program requires at least the following input:");
    dump_readin_blurb();
    return -1;
  }
  printf("\n  Begin processing options for make_histos.cc (argsc=%d)\n",argc);
  for(int k=0; k<argc; k++) printf(" %s ",argv[k]);
  printf("\n");
  for(int k=1; k<argc-1; k+=2){
        opt = argv[k];
        printf("    %s ",opt.c_str());
        if(opt.compare("--list_file")==0 || opt.compare("-l")==0 ){
                sprintf(txtfile_in,"%s",argv[k+1]);
                printf("\t Using list file %s \n",txtfile_in);
                requirements++;
        }
        if(opt.compare("--output")==0 || opt.compare("-o")==0 ){
                sprintf(outfile,"%s",argv[k+1]);
                printf("\t Using output file %s \n",outfile);
		s_mcpt_out.filename.assign(outfile);
                requirements++;
        }

        if(opt.compare("--potperfile")==0 || opt.compare("-p")==0 ){
                potperfile = atoi(argv[k+1]);
                printf("\t Using POT per file: %ld\n",potperfile);
                requirements++;
        }
        if(opt.compare("--nfiles")==0 || opt.compare("-n")==0 ){
                nfilesmax = atoi(argv[k+1]);
                printf("\t Using max number of files: %d\n",nfilesmax);
        }
  } // done checking input
  if(requirements<3){
    printf("\n Error: At least input list file and output file must be given:");
    dump_readin_blurb();
    return -2;
  }

  // Read in lines from list text file
  nfiles = 0;
  ifstream ilfile(txtfile_in);
  if(ilfile.good() != 1){
     printf("\n Error: Input list text file doesn't exist. Check %s\n\n",txtfile_in);
     return -3;
  }else if(ilfile.is_open()){ // first loop over file to find number of entries in list
#ifdef PRINT_FILE_INFO
    printf("\n Reading :%s \n",txtfile_in);
#endif
    while( getline(ilfile,opt) ) nfiles++; // count number of files in list 
  }
  if(nfilesmax<0) nfilesmax = nfiles;
  //rewind ilfile
  ilfile.clear(); ilfile.seekg(0, ios::beg);  

#ifdef PRINT_FILE_INFO
    printf("\n %d Files in List, using %d files \n",nfiles, nfilesmax);
#endif

  // Read in the first line to generate the histos that will be used
  nfiles = -1;
  while(!is_good_file){
    getline(ilfile,opt_fsize);
    nfiles++;
    is_good_file = false;    
    sscanf(opt_fsize.c_str(), "%s %ld",opt.c_str(),&filesize);
    if(filesize==-1) filesize = fsize(opt.c_str());	// added to let users have more flexibility in making the file-list (don't need file size) for interactive use.
#ifdef PRINT_FILE_INFO
    printf("\n LINE: %s ",opt_fsize.c_str() );
    printf("\n %ld bytes for file %s \n",filesize ,opt.c_str());
#endif
    if(filesize<1){
	printf("\n Empty File size (%ld b) %s\n",filesize,opt.c_str() );
	is_good_file = false;
	nemptyfiles++; 
    }else
        is_good_file = check_if_good_file(opt);

#ifdef PRINT_FILE_INFO
    printf("  %d files looked at for first good files (%s)\n",nfiles+1, is_good_file ? "true":"false");
#endif    
    if(nemptyfiles==nfilesmax){
	printf("\n Error in search for good files\n\n");
	return -1;
    }
  }// done getting first good file
  printf("\n %d Bad Files Skipped. First Good File: %s\n Getting Histos\n\n",nfiles, opt.c_str() );  
  nbadfiles = nfiles;


  // =====================================================================
  // =====================================================================
  //
  //  Open output file
  //
  // =====================================================================
  // =====================================================================
  printf("\n -->> Creating Output: %s\n\n",outfile);
  tfout = new TFile(outfile,"recreate");
  TTree *ttout = make_output_ttree(s_mcpt_out);	//new TTree(s_mcpt_out.tree_name.c_str(), s_mcpt_out.tree_title.c_str());


  // =====================================================================
  // =====================================================================
  //
  // Now get tree histograms from first good file:
  //
  // =====================================================================
  // =====================================================================
  TFile *tmp = TFile::Open( opt.c_str() ); 
  mc_param_tree s_mcpt_in;
  s_mcpt_in.filename.assign(opt.c_str());  
  TTree* tt_in0 = (TTree*) tmp->Get(s_mcpt_in.tree_name.c_str());
  read_input_ttree(*tt_in0, s_mcpt_in);
  tt_in0->GetEntry(0);
  s_mcpt_in.ihist_max =	s_mcpt_in.ihist_per_alcove*nAlcFiles;
  const int chMax = s_mcpt_in.ihist_max;
  TH1D *vth1[chMax+1];  // define after knowing how many TH1's we have: TH1D *vth1[ihistmax];
  equate_mc_param_tree(s_mcpt_in, s_mcpt_out);
  TIter keyList(tmp->GetListOfKeys());  	
  ihist=0;
  while (( key = (TKey*)keyList() )){
      TClass *cl = gROOT->GetClass(key->GetClassName());
      if( !cl->InheritsFrom("TH1") ) continue;
  //    TH1D *h1 = (TH1D*)(key->ReadObj())->Clone();
  //    vth1.push_back( (TH1*)h1 );
  //    vth1[ihist]->Add( h1 );
  //    strtmp.assign( h1->GetName() ); 

      vth1[ihist] = (TH1D*)(key->ReadObj())->Clone();
      vth1[ihist]->SetDirectory(0);
      strtmp.assign( vth1[ihist]->GetName() ); 
#ifdef PRINT_HISTO_IN_FILE
      printf(" %s \n",vth1[ihist]->GetName());    
#endif
      ihist++;
      vstr.push_back(strtmp);      
  }
  tmp->Close();
  ihistmax = ihist;
  printf("\n ----Files have %d TH1 histograms, Verrified %d histos \n", chMax, ihistmax);
  if(chMax != ihistmax) printf("\n\t^^^^^ WARNING!!! number of histograms not equal to expected!!!! \n\n");

  // =====================================================================
  // =====================================================================
  //
  // Now loop over other files
  //
  // =====================================================================
  // =====================================================================
  tprev = std::chrono::system_clock::now();
  nfiles = 1;
  while( getline(ilfile,opt_fsize) ){ // This is the primary loop	  
      if(nfiles%50==0){
	tnow = std::chrono::system_clock::now();
	elapsed_seconds = tnow-tprev;
	printf("\tReading %d of %d files. Elapsed Time: %f [s]\n",nfiles,nfilesmax, elapsed_seconds);
	tprev = tnow;
      }

#ifdef check_for_problem
      if(nfiles<ifnum_check_start - 2){
	nfiles++;
	continue;
      }
      if(nfiles>=ifnum_check_start && nfiles<=ifnum_check_end) printf("\n\t\tReading %d of %d files. ",nfiles,nfilesmax);
#endif
        

      if(nfiles>=nfilesmax) break;
#ifdef PRINT_GOOD_CHECK_INFO
      printf("\n %d ",nfiles);
#endif
      is_good_file=false;
      filesize=-1;
      sscanf(opt_fsize.c_str(), "%s %ld",opt.c_str(),&filesize);
      if(filesize==-1) filesize = fsize(opt.c_str());	// added to let users have more flexibility in making the file-list (don't need file size) for interactive use.
      if(filesize<1){
	printf("\n\t Empty File size (%ld b) %s\n",filesize,opt.c_str());
	is_good_file = false;
	nemptyfiles++; 
      }else
        is_good_file = check_if_good_file(opt);
      if(!is_good_file){
	nbadfiles++;
	printf("\n\t Bad File %s ",opt.c_str() );
	 continue;
      }
      ihist=0;

      printf("  Opening input: %s \n", opt.c_str() );
      TFile *tmp = TFile::Open( opt.c_str() );
	TTree* tt_tmp = (TTree*) tmp->Get("MC_Parameters");
	//tt_tmp->Show(0);
	read_input_ttree(*tt_tmp, s_mcpt_in);
  	tt_tmp->GetEntry(0);
        s_mcpt_in.filename.assign( opt.c_str() );
  	add_to_out_tree(s_mcpt_in, s_mcpt_out);		
// Use TKey List. Probably fine, but could cause problems.
#ifdef use_tkey_list
      TIter keyList(tmp->GetListOfKeys());
      while (( key = (TKey*)keyList() )){
      	TClass *cl = gROOT->GetClass(key->GetClassName());
      	if( !cl->InheritsFrom("TH1") ) continue;
      	vth1[ihist]->Add( (TH1D*)(key->ReadObj()) );
	ihist++;
      }// keyList
#else
      // use loop over histograms up to ihistmax value, and use Get & GetName
      for(ihist=0; ihist<ihistmax; ihist++){
	sprintf(hname,"%s", vth1[ihist]->GetName() );
    	vth1[ihist]->Add( (TH1D*) tmp->Get(hname) );
      }// loop over histograms
#endif
      tmp->Close();
      delete tmp;
      nfiles++;
  }  // while( getline(ilfile,opt) ){ 
  auto tend = std::chrono::system_clock::now();
  elapsed_seconds = tend - tstart;
  printf("\n Merged %d good files with %d histograms (Total %d, Non-empty-Bad %d, Empty %d Time: %f [s]\n",nfiles, ihistmax,nfilesmax,nbadfiles,nemptyfiles, elapsed_seconds);

  // =====================================================================
  // =====================================================================
  //
  // Now Write Output
  //
  // =====================================================================
  // =====================================================================
  tfout->cd();
  //fTotalPOT = potperfile*nfiles;
  ttout->Fill();
  ttout->Show(0);
  ttout->Write();

  for( int ii = 0; ii<ihistmax; ii++){
    vth1[ii]->Scale(1./nfiles);    // This is fine when going over individual job files. 
    vth1[ii]->Write();
  }
  tfout->Close();
  printf("\n merge_AggregatedAlcoveHistosL.cc complete. Check Output: %s\n\n", outfile);
  return 0;
}// end main
