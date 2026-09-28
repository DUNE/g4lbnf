#include <string>
#include <iostream>
#include "TROOT.h"
#include "eventRatesPrism.h"
//#include "eventRates_shift_detloc.h"
#include "math.h"
#define PI 3.141592653589793238462643383279502884197169399375105820974944592307816406286208998628034825342
//#define run_local_user // Enable to run locally and have the program grab the user parameter from the linux env
#ifdef run_local_user
 #include <stdlib.h> // Added for getenv("USER") -Pierce Weatherly
 #include <stdio.h>  // Added for getenv("USER") -Pierce Weatherly
#endif

double degrees_to_radians(double degrees){ return degrees * PI / 180.0; }
double radians_to_degrees(double radians){ return radians * 180.0 / PI; }
double degrees_off_axis_to_cm(double degrees, double zdist){  // convert from degrees to cm for x-displacement
  return zdist * tan(degrees_to_radians(degrees));
}
double cm_off_axis_to_degrees(double xcm, double zdist){  // convert from degrees to cm for x-displacement
  if(zdist <= 0.) return copysign(90.,xcm);
  return radians_to_degrees(atan(xcm/zdist));
}
 
int main(int argc, char* argv[]) {

  std::string user = std::string("beam");  // use beam
  std::string s_user = std::string("beam");
#ifdef run_local_user
  s_user = getenv("USER") ;   // Pierce Weatherly added so that user is addaptive, but doesn't overide --user= option
  if( !s_user.empty() ) user = s_user;            // Pierce Weatherly added so that user is addaptive, but doesn't overide --user= option
  printf("\n makeFluxHistogramsL Begin\n\tEvn User: <%s> \n",s_user.c_str());
#endif

  std::string version = std::string("v3r5p9");
  std::string macro = std::string("OptimizedEngineeredNov2017_gdml"); 
  std::string current = std::string("neutrino"); 
  std::string location = std::string("DUNEND"); 
  std::string disk = std::string("scratch"); 
  std::string physics_list = std::string("QGSP_BERT"); 
  int n_files = 250; 
  int start_index = 1; 
  double pot_per_file = 100000.;
  bool on_grid = false;
  bool dk2nu=true;
  std::string which_duneprism ="ND_MainCavernCenter";
  int DPrism_Index = -2, DPrism_PlotType = 0, DPrism_VarType = 0;
  bool DPrism_isUnosc = true;

  // Location input added 20201217
  // Input for z-coordinate positions from page 2  https://docs.dunescience.org/cgi-bin/sso/RetrieveFile?docid=15706&filename=DUNETDRFluxUncerts.v02.pdf&version=2  dated 20200509
  bool is_duneprism=false, override_x=false,  override_z = false, shift_detectors=false, shift_det=false, shift_dpnd_cm = false, h2_DUNEPRISM_histos=false;
  double nd_horizontal_off_zaxis_deg = 0, nd_horizontal_off_zaxis_cm = 0;  // DUNEPRISM off-axis location
  double nd_z_location_cm = 57400.0, nd_z_tmp_loc_cm = 0., fd_z_location_cm = 129700000.0; // 57400.0 cm in standard eventRates.h, 56000.0 cm in g4lbnf master coordinates according to Luke Pickering
  double detector_location_vector_cm[3]={0}; //  = (nd_x, nd_y, nd_z, fd_x, fd_y, fd_z)
  detector_location_vector_cm[2] = nd_z_location_cm;
  bool aggregateHistosToOneFile = false;

  //bool doDiagnosticsPlots = true; // for nuclide/isotope plot, "prod_xy", "prod_xz", "prod_yz", "prod_zrho" or E vs x, y, z, roh
  bool doDiagnosticsPlots = false;
  bool doOnlyFvsX = true;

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
         } else if (tmpStr.find("--location=") == 0) {
	                       //01234567890123456789
	     location = tmpStr.substr(11);
	     std::cout<<"location is "<<location<<std::endl;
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
	     pot_per_file = atof((tmpStr.substr(15)).c_str());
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
	 } else if(tmpStr.find("--aggregateHistosToOneFile")==0){
		aggregateHistosToOneFile = true;
	 } else if(tmpStr.find("--doDiagnostics")==0){
		doDiagnosticsPlots = true;
	 } else if(tmpStr.find("--DUNEPRISM")==0) {	// DUNEPRISM input
	                      //01234567890123456789
	     printf("\n Using DUNEPRISM Location. Horizontal off-axis usage enabled.");
//	     printf("\n\tCoordinate system directions looking downstream along beam axis: (+x,+y,+z)_hat = (left, up, downstream).");
//	     printf("\n\tUsing positive values for --nd_off_zaxis_mx_cm= or --nd_off_zaxis_mx_deg= \n\t  from user assumes displacements along -x direction (i.e. to the right)");
	     nd_z_tmp_loc_cm = 56959.0; // Near Detector Main Cavern Center
	     h2_DUNEPRISM_histos = true; // If user at least uses --DUNEPRISM, make the 2-D histos, otherwise use the specific sub-ND for plots
	     DPrism_Index = -1;
	     if(tmpStr.find("--DUNEPRISM=")==0) {
	                   //01234567890123456789
	     	is_duneprism=true;
		which_duneprism = tmpStr.substr(12);
 		// LArCTR works here
		if( which_duneprism.find("LAr") == 0 || which_duneprism.find("LAR") == 0 || which_duneprism.find("lar") == 0 || which_duneprism.find("ArgonCube") == 0 || which_duneprism.find("0")==0){
			DPrism_Index = 0;
			nd_z_tmp_loc_cm = 56211.79; // distance from MCZERO
		}
 		// MPDCTR works here
		if( which_duneprism.find("MPD") == 0 || which_duneprism.find("mpd") == 0 || which_duneprism.find("gar") == 0 || which_duneprism.find("GAr")==0 || which_duneprism.find("GAR")==0 || which_duneprism.find("1")==0){
			DPrism_Index = 1;
		 	nd_z_tmp_loc_cm = 57077.26; // distance from MCZERO
		}
		// SAND CTR 3DST & Solenoid
		if( which_duneprism.find("SAND") == 0 || which_duneprism.find("sand") == 0 || which_duneprism.find("3DST")==0 || which_duneprism.find("2")==0){
			DPrism_Index = 2;
			nd_z_tmp_loc_cm = 58282.53; // 3DST location
			// Solenoid location	58236.32; // distance from MCZERO  if(which_duneprism.find("SOL")==0 || which_duneprism.find("sol")==0 ) nd_z_tmp_loc_cm = 58236.32; // distance from MCZERO
		}// SAND

		printf("\n\t\t Selecting ND %d: %s \n", DPrism_Index, which_duneprism.c_str());


	       // Off axis input handles
	        if(tmpStr.find("--nd_off_zaxis_mx_cm=")==0) {
	                      //012345678901234567890
	     		std::string ndoff_cm = tmpStr.substr(21);  
			nd_horizontal_off_zaxis_cm = atof(ndoff_cm.c_str());     
			printf("nd_horizontal_off_zaxis_cm %f in -x dir\n",nd_horizontal_off_zaxis_cm);	
			shift_dpnd_cm=true;
	        }// if(tmpStr.find("--nd_off_zaxis_mx_cm=")==0)
             	if(tmpStr.find("--nd_off_zaxis_mx_deg=")==0) {
	                      //0123456789012345678901
	     		std::string ndoff_deg = tmpStr.substr(22);    	
			nd_horizontal_off_zaxis_deg = atof(ndoff_deg.c_str());   
			printf("nd_horizontal_off_zaxis_deg %f in -x dir\n",nd_horizontal_off_zaxis_deg);
	 	}// if(tmpStr.find("--nd_off_zaxis_mx_deg=")==0)
	     }//DUNEPRISM specified locations
  	// Direct ND & FD location settings [cm], z=0 is the MCzero
	 } else if(tmpStr.find("--det_x_location_cm=")==0) {
	                      //012345678901234567890
	     	std::string ndxloc = tmpStr.substr(20);	     
		detector_location_vector_cm[0] = atof(ndxloc.c_str());  
		printf("det_x_location_cm %f\n",detector_location_vector_cm[0]); 
		shift_det=true;	     override_x=true;
	 } else if(tmpStr.find("--det_y_location_cm=")==0) {
	                      //012345678901234567890
	     	std::string ndyloc = tmpStr.substr(20);
	     	detector_location_vector_cm[1] = atof(ndyloc.c_str());  
		printf("det_y_location_cm %f\n",detector_location_vector_cm[1]); 
		shift_det=true;
	 } else if(tmpStr.find("--det_z_location_cm=")==0) {
	                      //012345678901234567890
	     	std::string ndzloc = tmpStr.substr(20);	     
		detector_location_vector_cm[2] = atof(ndzloc.c_str());  
		printf("det_z_location_cm %f\n",detector_location_vector_cm[2]); 
		shift_det=true;	     override_z=true;
     	 } else {
             std::cout << " Unrecognized argument .\n" << tmpStr << " Fatal, exit here! \n " << std::endl;
	     exit(2);   
         }// done with if-else
   }// end for loop
   std::string G4LBNEWORKDIR = getenv("G4LBNEWORKDIR");
//   eventRates t(user, version, macro, current, location, disk, physics_list, n_files, start_index, pot_per_file, on_grid, dk2nu);
      			
  // Add PrintOut-logging for DUNEPRISM location info
  if(location.find("DUNEFD")==0) detector_location_vector_cm[2] = fd_z_location_cm;

  // --DUNEPRISM with an FD location would overwrite the FD position with ND
  // geometry below (z -> ~562 m) and silently produce garbage; refuse it.
  if(h2_DUNEPRISM_histos && location.find("DUNEFD")==0){
    std::cout << " ERROR: --DUNEPRISM is not valid with --location=DUNEFD"
              << " (it would place the FD at the ND hall z). Fatal, exit here!" << std::endl;
    exit(2);
  }
  
  if(is_duneprism){
    shift_detectors=true;
    printf("  DUNEPRISM %s ND is being used.\n",which_duneprism.c_str());
    if(!override_z){
	printf("\t z-axis coordinates changed for DUNEPRISM from %f -> %f\n",detector_location_vector_cm[2], nd_z_tmp_loc_cm);
	detector_location_vector_cm[2] = nd_z_tmp_loc_cm;
    }// if(!override_z)
    if(!override_x){ // get postitional deviation in x
	if(shift_dpnd_cm) nd_horizontal_off_zaxis_deg = cm_off_axis_to_degrees(nd_horizontal_off_zaxis_cm,detector_location_vector_cm[2]);
	else nd_horizontal_off_zaxis_cm = degrees_off_axis_to_cm(nd_horizontal_off_zaxis_deg,detector_location_vector_cm[2]);
	printf("\t Moving DUNEPRISM off-axis in -x direction: %f [cm] (%f degrees)\n", nd_horizontal_off_zaxis_cm, nd_horizontal_off_zaxis_deg);
	detector_location_vector_cm[0] = -nd_horizontal_off_zaxis_cm;
    }// if(!override_x)    
    printf("\tNew ND coordinates: (0,0,57400) cm -> (%f,%f,%f) cm\n",
	detector_location_vector_cm[0], detector_location_vector_cm[1], detector_location_vector_cm[2]);
    // DUNEPRISM z = 56000
  }else if(shift_det){
    shift_detectors=true;
    printf("\t%s coordinates: (0,0,%f) cm -> (%f, %f, %f) cm\n",location.c_str(), location=="DUNEND" ? nd_z_location_cm : fd_z_location_cm,
        detector_location_vector_cm[0], detector_location_vector_cm[1], detector_location_vector_cm[2]);
  }// if(is_duneprism) else if(shift_det)

  if(h2_DUNEPRISM_histos && doDiagnosticsPlots) doOnlyFvsX=false;

  std::cout << " Event Rate class loaded.. " << std::endl;
  std::cout << " Arguments are " << std::endl;
  std::cout << " user = " << user << std::endl; 
  std::cout << "  version = " << version << std::endl;
  std::cout << "  macro = " << macro << std::endl;
  std::cout << "  current = " << current << std::endl;
  std::cout << "  location = " << location << std::endl;
  std::cout << "  disk = " << disk << std::endl;
  std::cout << "  physics_list = " << physics_list << std::endl;
  std::cout << "  n_files " << n_files << std::endl; 
  std::cout << "  start_index " <<  start_index << std::endl; 
  std::cout << "  pot_per_file " <<  pot_per_file << std::endl;
  if (on_grid) std::cout << " We are on the grid .. " << std::endl; 
  else  std::cout << " We are NOT on the grid .. " << std::endl;
  if (dk2nu) std::cout << " We are using Dk2nu .. " << std::endl; 
  else  std::cout << " We are using the old NuMI style Ntuple .. " << std::endl;
  if (aggregateHistosToOneFile) std::cout << " Aggregating Histos into a single file .. " << std::endl;
  if (h2_DUNEPRISM_histos){ 
	std::cout << " Creating DUNEPRISM, SAND off-axis 2-D Histograms for:  " << std::endl;
  	if (DPrism_Index == -1) std::cout <<   "    ... DUNEPRISM LAr, GAr, and for SAND" << std::endl;
  	else std::cout <<   "    ... only " << which_duneprism <<" ("<<DPrism_Index<<")"<< std::endl;
  }
  if (shift_detectors) std::cout << " User has shifted the " << location  <<" detector to location: " << std::endl;
  else std::cout << " The " << location  <<" detector is at location: " << std::endl;
  std::cout << "    ("<< detector_location_vector_cm[0]<<", "<< detector_location_vector_cm[1] << ", "<< detector_location_vector_cm[2] <<") [cm]"<<std::endl;

  // Moved to here so debugging info dumps out --Pierce Weatherly 20200218

  printf("  Calling eventRatesPrism t() from makeFluxHistogramsPrismL.cc\n");
//  eventRates t(user, version, macro, current, location, disk, physics_list, n_files, start_index, pot_per_file, on_grid, dk2nu); 
//  eventRates_shift_detloc t(user, version, macro, current, location, disk, physics_list, n_files, start_index, pot_per_file, on_grid, dk2nu, shift_detectors, detector_location_vector_cm); 
//  eventRates t(user, version, macro, current, location, disk, physics_list, n_files, start_index, pot_per_file, on_grid, dk2nu, shift_detectors, detector_location_vector_cm); 
//  eventRates t(user, version, macro, current, location, disk, physics_list, n_files, start_index, pot_per_file, on_grid, dk2nu, aggregateHistosToOneFile, h2_DUNEPRISM_histos); 
//  eventRates t(user, version, macro, current, location, disk, physics_list, n_files, start_index, pot_per_file, on_grid, dk2nu, aggregateHistosToOneFile, h2_DUNEPRISM_histos, shift_detectors, detector_location_vector_cm); 
  if(!h2_DUNEPRISM_histos){
    // basic plots for given location
    eventRatesPrism t(user, version, macro, current, location, disk, physics_list, n_files, start_index, pot_per_file, on_grid, dk2nu, 
		aggregateHistosToOneFile, shift_detectors, detector_location_vector_cm, -1, DPrism_PlotType, DPrism_VarType, DPrism_isUnosc, doDiagnosticsPlots);
    printf("  Calling t.Loop \n");
    t.Loop();  
  }else{
    int maxVars = 8; // 4 or 12
    if(DPrism_Index > -1){ // Only do 1 detector at a time
      //for(int oscornot=0; oscornot<2; oscornot++){
      for(int oscornot=0; oscornot<1; oscornot++){   // Unosc only at the ND
         DPrism_isUnosc = oscornot == 0 ? true : false;
         for(DPrism_PlotType = 0;  DPrism_PlotType < 3; DPrism_PlotType++){  /// (flux, cceventrate, nceventrate)
         //for(DPrism_PlotType = 0;  DPrism_PlotType < 1; DPrism_PlotType++){	/// (flux, cceventrate, nceventrate)
             //for(DPrism_VarType = 0; DPrism_VarType < 5; DPrism_VarType++){ /// ("vsOffAxisX", "vsTheta", "prod_zloc", "prod_theta", "prod_zloc_vs_theta", "prod_xloc", "prod_yloc", "prod_rho") 
            for(DPrism_VarType = 0; DPrism_VarType < maxVars; DPrism_VarType++){
		if(DPrism_PlotType > 0 && DPrism_VarType > 0) continue;  // "vsTheta", prod_zloc, prod_theta, prod_zloc_vs_theta don't plot for cc, nc event rates; if anyone wants these, change here
	        if(doOnlyFvsX && DPrism_VarType > 0) continue; 
		//if(DPrism_VarType==4) continue; // skip "prod_zloc_vs_theta" since it seems to be bugged
    		eventRatesPrism t0(user, version, macro, current, location, disk, physics_list, n_files, start_index, pot_per_file, on_grid, dk2nu, 
				false, shift_detectors, detector_location_vector_cm, DPrism_Index, DPrism_PlotType, DPrism_VarType, DPrism_isUnosc, false);
    		t0.Loop();
            } // varible type  ("vsOffAxisX", "vsTheta", "prod_zloc", "prod_theta", "prod_zloc_vs_theta")
         } // plot type  (flux, cceventrate, nceventrate)
      } // ocornot
    }else if (DPrism_Index == -1){ // make all files for DUNEPRISM
     for(DPrism_Index=0; DPrism_Index<3; DPrism_Index++){
      for(int oscornot=0; oscornot<2; oscornot++){
         DPrism_isUnosc = oscornot == 0 ? true : false;
         for(DPrism_VarType = 0; DPrism_VarType < 4; DPrism_VarType++){
            for(DPrism_PlotType = 0;  DPrism_PlotType < 1; DPrism_PlotType++){
		if(DPrism_PlotType > 0 && DPrism_VarType > 0) continue; // prod_zloc, prod_theta, prod_zloc_vs_theta  independent of flux,rate
	        if(doOnlyFvsX && DPrism_VarType > 0) continue; 
    		eventRatesPrism t0(user, version, macro, current, location, disk, physics_list, n_files, start_index, pot_per_file, on_grid, dk2nu, 
				false, shift_detectors, detector_location_vector_cm, DPrism_Index, DPrism_PlotType, DPrism_VarType, DPrism_isUnosc, false);
    		t0.Loop();
            } // plot type  (flux, cceventrate, nceventrate)
         } // varible type  ("vsOffAxisX", "vsTheta", "prod_zloc", "prod_theta", "prod_zloc_vs_theta")
      } // ocornot
     }// detector loop    	
   }// do one DUNEPRISM/SAND Detector 2-D histos or all ND 2-D histos
  }// do any duneprism/sand

  printf("\n Program makeFluxHistogramsL Finished \n\n");
}// end main