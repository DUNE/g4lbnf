#define eventRatesPrism_cxx
#include "eventRatesPrism.h"
#include "OscLib/OscCalculator.cxx"
#include <TH2.h>
#include <TH1D.h>
#include <TStyle.h>
#include <TCanvas.h>
#include <iomanip>
#include <iostream>
#include <fstream>
#include <sstream>
#include <stdio.h>
#include <math.h>
#include <assert.h>
#include <TGaxis.h>
#include <TParameter.h>
   
 
#ifndef __CINT__ // hide header stuff from CINT, assume load_dk2nu.C run first
#include "dk2nu/tree/dk2nu.h"
#include "dk2nu/tree/dkmeta.h"	
#endif  // ifndef __CINT__

double pi =     3.14159265358979323846;
double root2 =  sqrt(2.);

using namespace std;

#define DUNEPRISM_2D_HISTOS
#define DUNEPRISM_NUTAU_PLOTS 


int iread = 0;

void eventRatesPrism::Loop()
{

  //   In a ROOT session, you can do:
  //      Root > .L eventRatesPrism.C++  // The ++ is important because the code runs MUCH faster when compiled
  //      Root > eventRatesPrism t
  //      Root > t.Loop();       // Loop on all entries
  //

   //
   // Define the Reference pot 
   //

   double refpot          = 1;
   std::string potref_str = eventRatesPrism::GetPOTAsString(refpot);

   //
   // Set Histogram Binning
   //

   // simple binning for some alignment plots
   int nbins   = 40;
   double xmin = 0.0;
   double xmax = 20.0;

   // Set up pot/file readin from MetaData
   // double pot_per_file_read=0; potinfile is defined in the header


   if(startFresh){
	iread = 0; // reset iread if fresh call to eventRatesPrism class, but not if looping over multiple files on a given pass.
	startFresh=false;
   }
  
   char htitle[600], hname[300];
   std::string flavstr, oscornot, dummystr;
   std::vector<int> pdg_pid;
   std::vector<std::string> flavor_str, flavor_tex;
   flavor_str.push_back("numu"); 		flavor_tex.push_back("#nu_{#mu}");		pdg_pid.push_back(14);
   flavor_str.push_back("numubar"); 		flavor_tex.push_back("#bar{#nu}_{#mu}");	pdg_pid.push_back(-14);
   flavor_str.push_back("nue"); 		flavor_tex.push_back("#nu_{e}");		pdg_pid.push_back(12);
   flavor_str.push_back("nuebar"); 		flavor_tex.push_back("#bar{#nu}_{e}");		pdg_pid.push_back(-12);
   flavor_str.push_back("nutau"); 		flavor_tex.push_back("#nu_{#tau}");		pdg_pid.push_back(16);
   flavor_str.push_back("nutaubar"); 		flavor_tex.push_back("#bar{#nu}_{#tau}");	pdg_pid.push_back(-16);
   nflavors = (int) flavor_str.size();
  // finemc    	similar to fastmc, but much finner binning below 8 GeV, and comiserate binning with Globes > 8 GeV
   bool do_hfine = true;
   double dE_hfine = 0.005;
   std::vector< Double_t > finemc_bins;  
   for(int i = 0; i<8/dE_hfine; i++)   		finemc_bins.push_back(i*dE_hfine);	    	// 0.005 GeV bins up to 8 GeV, because it can be used to make 0.01 GeV-wide or replicate the fastmc's 1/8 GeV-wide bins
   for(int i = 0; i<(120-8)/0.25; i++)  	finemc_bins.push_back(8.0+i*0.25);   	// 0.25 GeV bins from 8 GeV to 120 GeV, consistent with globes binning
   //for(int i = 0; i<(20-8)/0.5; i++)  	finemc_bins.push_back(8.0+i*0.5);   	// 0.5 GeV bins up to 20 GeV
   //for(int i = 0; i<(120-20)/2.0; i++) 	finemc_bins.push_back(20.0+i*2.0);  	// 2.0 GeV bins up to 120 GeV

   TH1D *hfinemc_array[6*3*2]; // 6 flavors for (flux, cc, nc), unosc/osc, nd/fd
   if(do_hfine){
     for(int ii=0; ii<2; ii++){
       oscornot = ii==0 ? "Unosc" : "Osc";
       for(int iplt = 0; iplt<3; iplt++){
	 flavstr="flux";
	 if(iplt==1) flavstr="cceventrate";
	 if(iplt==2) flavstr="nceventrate";
   	 dummystr="/ m^{2} / POT";
         if( iplt>0 ) dummystr=" / POT"; // not /m^{2} for cc or nc
	 for(int iflav=0; iflav<6; iflav++){	   
	   if(!makeDUNEPRISMhistos){
	     sprintf(hname,"%s_%s_%s_finemc", oscornot.c_str(), flavstr.c_str(), flavor_str[iflav].c_str() );
	     sprintf(htitle,"%s %s %s fine mc binning; %s Energy [GeV] ; %s %ss %s",  // "#nu_{#mu} Energy (GeV) ", "Unosc #nu_{#mu}s / m^{2} / POT"
		oscornot.c_str(), flavor_tex[iflav].c_str(), flavstr.c_str(), flavor_tex[iflav].c_str(), flavstr.c_str(), flavor_tex[iflav].c_str(), dummystr.c_str() );
	   }else{
	     //sprintf(hname,"%s_%s_%s_finemc_%s_center", oscornot.c_str(), flavstr.c_str(), flavor_str[iflav].c_str(),  which_dprism_plot_type.c_str());
       sprintf(hname,"%s_%s_%s_finemc_%s_%s_center", oscornot.c_str(), flavstr.c_str(), flavor_str[iflav].c_str(), which_nd_detector.c_str(), which_dprism_plot_type.c_str());
	     sprintf(htitle,"%s %s %s fine mc binning for %s central z-window, full xy-area; %s Energy [GeV] ; %s %ss %s",  // "#nu_{#mu} Energy (GeV) ", "Unosc #nu_{#mu}s / m^{2} / POT"
		oscornot.c_str(), flavor_tex[iflav].c_str(), flavstr.c_str(), which_dprism_plot_type.c_str(), flavor_tex[iflav].c_str(), flavstr.c_str(), flavor_tex[iflav].c_str(), dummystr.c_str() );
	   }
	    
	    hfinemc_array[get_finemc_index(ii,iplt,iflav)] = new TH1D(hname,htitle, finemc_bins.size()-1, &finemc_bins[0]);
	    hfinemc_array[get_finemc_index(ii,iplt,iflav)]->Sumw2();
	 }//flavor
       }// plot
     }//unosc or osc
   }   

#ifndef DUNEPRISM_NUTAU_PLOTS // Nu Tau not implemented yet 		20220101 -Pierce Weatherly
   nflavors = (int) flavor_str.size() - 2; 
#endif

   
   vector <Double_t> x_axis_h2_part, y_axis_h2_part;

//#ifdef DUNEPRISM_2D_HISTOS
//   bool makeDUNEPRISMhistos   = false;
   // use the Beamline Deff from M. Leitner 20200509. Distances are in m from target z=0, xyz coords are w.r.t. beamline xyz
   // ND-LAr center is 562.1179 m, xyz-dim: 7x5x3 m^3
   // ND-GAr / MPD center is 570.7726 m, diameter & height of gas barrel are 5 m each, barel axis normal to z, parallel to x.
   // SAND center is 582.3622 m, xyz-dim is 2.4x2.4x2 m^3
   // near-side, center, and far-side positions of the DUNE ND complex components (2 sets for DUNEPRISM, 1 for SAND); 
   // Index: 0 = ND-LAr, 1 = ND-GAr, 2 = SAND
   // below are defined & initalized in the eventRatesPrism.h file
   // double ND_Z_CTR[3] = {56211.79, 57077.26, 58236.22}; // cm from MCZERO of Target
   // double NearDetector_x_HalfWidth[3] = {700./2, 500./2, 240./2};  // [cm]  // the x-value of the ND component.
   // double NearDetector_y_HalfWidth[3] = {500./2, 500./2, 240./2};  // [cm]  // the y-value of the ND component.
   // double NearDetector_z_HalfWidth[3] = {300./2, 500./2, 200./2};  // [cm]  // the z-value of the ND component.

   if(makeDUNEPRISMhistos){ // if FD, turn off DUNEPRISM calcs
	if( detectorname.find("FD") != std::string::npos ) makeDUNEPRISMhistos = false;
   }

   double nuenergyatsomedet_dprism     	= -999.0;
   double detectorwghtatsomedet_dprism 	= -999.0;
   double fluxwghtatsomedet_dprism 	= -999.0;
   double NuProductionOpeningAngle_zx 	= -999.0; // want in deg
   double NuProductionZLocation  	= -999.0; // in m
   double detectorArea			= -999.0; // in m^2
   double y_window_half_width;
   double NearDetector_z_WindowLocations[3*3]; 	// The location of the fore (closest to MCZERO), center, and aft flux windows for the DUNEPRISM/SAND detectors; 0-2 = ND-LAr, 3-5 = ND-GAr, 6-8 = SAND
   double x_bin_width_cm = 5.0; // cm

   double det_subArea_m2[3]; // sub-area in meters^2 to divide by for flux normalization
   //for(int iii=0; iii<3; iii++) det_subArea_m2[iii] =  x_bin_width_cm*NearDetector_y_HalfWidth[iii]/500; // 1/500 = 2/100/100 to get from cm^2 to m^2 and adjust for y half-height
   for(int iii=0; iii<3; iii++) det_subArea_m2[iii] =  x_bin_width_cm*NearDetector_y_HalfWidth[iii]/5000;
   for(int iii=-1; iii<=1; iii++){
	   NearDetector_z_WindowLocations[iii+1] = ND_Z_CTR[0] + NearDetector_z_HalfWidth[0]*iii;
	   NearDetector_z_WindowLocations[iii+4] = ND_Z_CTR[1] + NearDetector_z_HalfWidth[1]*iii;
	   NearDetector_z_WindowLocations[iii+7] = ND_Z_CTR[2] + NearDetector_z_HalfWidth[2]*iii;
   }
   std::vector<double> detvec_dprism;
      detvec_dprism.push_back(detx);
      detvec_dprism.push_back(dety);
      detvec_dprism.push_back(detz);

  // x-bins
   std::vector< Double_t > duneprism_Xaxis_bins; // [m]  DUNEPRISM is ~7 m wide and cneter goes to 32.5 m out, so go from +4 to -36.5 in 5 cm-wide bins.
   std::vector< Double_t > duneprism_Xaxis_bin_center; // [cm]  DUNEPRISM is ~7 m wide and cneter goes to 32.5 m out, so go from +4 to -36.5 in 5 cm-wide bins.
   double xmin_nd = -4.00; //[m]
   double xmax_nd = 37.00; //[m]
   // for sand, detector is -2.4 to 2.4, so go from -3 to +3
   if(ih2det==2){ 
	xmin_nd = -3.00;
	xmax_nd = -xmin_nd;
   }
   if(makeDUNEPRISMhistos) printf("\n    DUNEPRISM off-axis Windows: %f to %f [m], with window sizes of %f [cm]\n", xmin_nd, xmax_nd, x_bin_width_cm);
   for(double xx = xmin_nd; xx <= xmax_nd;  xx += x_bin_width_cm/100.)	duneprism_Xaxis_bins.push_back(xx);
   for(int ii = 0; ii < (int) duneprism_Xaxis_bins.size() -1; ii++) 	duneprism_Xaxis_bin_center.push_back( -100*duneprism_Xaxis_bins[ii] - x_bin_width_cm/2 ) ; // convert to proper negative x values
   int duneprism_Nbins_Xaxis = (int) duneprism_Xaxis_bin_center.size();
   bool dumpDPrismDebug = false;
   if(makeDUNEPRISMhistos && dumpDPrismDebug){
     std::cout<<std::endl<<"  "<<duneprism_Xaxis_bins.size() <<" partitions in x-axis [m] makes sense with: ";   printf(" %d ?\n",(int) ceil(4100. / x_bin_width_cm) +1 );
     for(int kk=0; kk< (int)duneprism_Xaxis_bins.size(); kk++) printf(" %5.4f ",duneprism_Xaxis_bins[kk]);
     printf("\n  %d bins in DPrism x-axis [cm] \n", duneprism_Nbins_Xaxis);
     for(int ii=0; ii< duneprism_Nbins_Xaxis; ii++) printf(" %5.3f ", duneprism_Xaxis_bin_center[ii]);
     printf("\n");
   }
   int Ntype_atND = 0;
   //int iflav = 0;

 // Need z-bins	(23400,25000) [cm] is alcove region
   std::vector< Double_t > neutrino_production_location_z; // for duneprism 
   //for(double zz = -10.; zz <= 250.; zz += 0.5) neutrino_production_location_z.push_back(zz); // [m]  1-m bins works ok, try 0.5 m
   for(double zz = -10.; zz <  -1.; zz += 0.25)  neutrino_production_location_z.push_back(zz); // [m]  1-m bins works ok, try 0.5 m
   for(double zz =  -1.; zz <  10.; zz += 0.1)  neutrino_production_location_z.push_back(zz); // [m]  1-m bins works ok, try 0.5 m
   for(double zz =  10.; zz <=250.; zz += 0.5) neutrino_production_location_z.push_back(zz); // [m]  1-m bins works ok, try 0.5 m

 // y-bins from (-30, 30) [m] in target hall region, but when compared to ND, (-4,4) is good for x & y
   std::vector< Double_t > neutrino_production_location_y; // for duneprism 
 // x-bins from (-15, 15) [m] in target hall region
   std::vector< Double_t > neutrino_production_location_x; // for duneprism 
 //rho-bins from (0, 34) [m] in target hall region
   std::vector< Double_t > neutrino_production_location_rho; // for duneprism 

   //  for(double yy = -30.; yy <-10.; yy += 0.5) neutrino_production_location_y.push_back(yy); // [m]  1-m bins works ok, try 0.5 m
   for(double yy = -12.; yy < -4.; yy += 0.1) { neutrino_production_location_y.push_back(yy); neutrino_production_location_x.push_back(yy); } 
   for(double yy =  -4.; yy <  4.; yy += 0.01){ neutrino_production_location_y.push_back(yy); neutrino_production_location_x.push_back(yy); }
   for(double yy =   4.; yy <=12.; yy += 0.1) { neutrino_production_location_y.push_back(yy); neutrino_production_location_x.push_back(yy); }
  // for(double yy =  10.; yy <=30.; yy += 0.5) neutrino_production_location_y.push_back(yy);

   //for(double rr =   0;  	rr <  1.0; 	rr += 0.001) neutrino_production_location_rho.push_back(rr); // [m]        0    to ~ 3*root2 , upper limit is to make bin spacing "reasonable"
   for(double rr = 0.0; 	rr <  4.0; 	rr += 0.01) neutrino_production_location_rho.push_back(rr); // [m]   ~3*root2  to 10*root2
   for(double rr = 4.0; 	rr < 15.0; 	rr += 0.1) neutrino_production_location_rho.push_back(rr); // [m]   ~3*root2  to 10*root2
//   for(double rr = 14.5; 	rr <= 34.; 	rr += 0.5) neutrino_production_location_rho.push_back(rr); // [m]    ~10*root2 to 34 m


 // theta bins
   std::vector< Double_t > neutrino_theta_zx; // angle between +z and x-direcion in zx-plane theta = atan2( [z_det - z0], [x_det - x0]) in 0.05 degree bins
   for(double tt = -3. ; tt <= 8. ; tt+= 0.05) neutrino_theta_zx.push_back(tt); // 2400 bins for -60 to 60 in 0.05 degree bins for now. I don't know what the etreema actually are...
   std::vector<int> plot_pid;
   std::vector<std::string> plot_type, detector_window, detector_name;
   
   plot_type.push_back(which_dprism_plot_type);	//	plot_type.push_back("flux");		   	plot_type.push_back("cceventrate");	        plot_type.push_back("nceventrate");		
   detector_name.push_back(which_nd_detector);	// detector_name.push_back("DUNEPRISM_LAr");	detector_name.push_back("DUNEPRISM_GAr");	detector_name.push_back("SAND");	 
   detector_window.push_back("fore");	detector_window.push_back("center");	detector_window.push_back("aft");	 

   // flavor * (flux, cc, nc) * (noosc, osc) * (ND component)*(z-location of x window)
   nplots   = (int) plot_type.size();
   ndets    = (int) detector_name.size();
   // nwindows = (int) detector_window.size(); // already set in header file
   nosc	    = 1;
   nh2var   = 1;

   int ihist = 0;
   // Way too much memory ussage makeing all the plots; just make 1 kind of plot-variable pair at a time.
   // changed to user input >> which_dprism_plot_varible = get_plot_variable_string(ih2var);	// ih2var = get_plot_variable_index(which_dprism_plot_varible);

#ifdef DUNEPRISM_2D_HISTOS
   x_axis_h2_part.clear();
   y_axis_h2_part.clear();   
   switch(ih2var){ // just get it from the user

      case 1 : // if(str == "EvsTheta") return 1; // E vs off-axis theta in the zx-plane from the neutrino production point
	for(int ii = 0; ii < (int) finemc_bins.size(); ii++) 			x_axis_h2_part.push_back(finemc_bins[ii]);
	for(int ii = 0; ii < (int) neutrino_theta_zx.size(); ii++) 		y_axis_h2_part.push_back(neutrino_theta_zx[ii]);
	break;

      case 2 : // if(str == "prod_zloc") return 2; // production z-location vs off-axis X
	for(int ii = 0; ii < (int) neutrino_production_location_z.size(); ii++) 	x_axis_h2_part.push_back(neutrino_production_location_z[ii]);
	for(int ii = 0; ii < (int) duneprism_Xaxis_bins.size(); ii++) 			y_axis_h2_part.push_back(duneprism_Xaxis_bins[ii]); // off-axis distance is on y-axis
	break;

      case 3 : // if(str == "prod_theta") return 3; // production theta vs off-axis X
	for(int ii = 0; ii < (int) neutrino_theta_zx.size(); ii++) 		x_axis_h2_part.push_back(neutrino_theta_zx[ii]);
	for(int ii = 0; ii < (int) duneprism_Xaxis_bins.size(); ii++) 		y_axis_h2_part.push_back(duneprism_Xaxis_bins[ii]); // off-axis distance is on y-axis
	break;

      case 4 : // if(str == "prod_zloc_vs_theta") return 4; // production z-location vs production theta     
	for(int ii = 0; ii < (int) neutrino_production_location_z.size(); ii++) 	x_axis_h2_part.push_back(neutrino_production_location_z[ii]);
	for(int ii = 0; ii < (int) neutrino_theta_zx.size(); ii++) 			y_axis_h2_part.push_back(neutrino_theta_zx[ii]);
	break;

      case 5 : // production x-location vs off-axis X
	for(int ii = 0; ii < (int) neutrino_production_location_x.size(); ii++) 	x_axis_h2_part.push_back(neutrino_production_location_x[ii]);
	for(int ii = 0; ii < (int) duneprism_Xaxis_bins.size(); ii++) 			y_axis_h2_part.push_back(duneprism_Xaxis_bins[ii]);
	break;

      case 6 : // production y-location vs off-axis X
	for(int ii = 0; ii < (int) neutrino_production_location_y.size(); ii++) 	x_axis_h2_part.push_back(neutrino_production_location_y[ii]);
	for(int ii = 0; ii < (int) duneprism_Xaxis_bins.size(); ii++) 			y_axis_h2_part.push_back(duneprism_Xaxis_bins[ii]);
	break;

      case 7 : // production rho-location vs off-axis X
	for(int ii = 0; ii < (int) neutrino_production_location_rho.size(); ii++) 	x_axis_h2_part.push_back(neutrino_production_location_rho[ii]);
	for(int ii = 0; ii < (int) duneprism_Xaxis_bins.size(); ii++) 			y_axis_h2_part.push_back(duneprism_Xaxis_bins[ii]);
	break;


      default :	// or ih2var == 0, the if(str == "flux") return 0;  // E vs off-axis X
	for(int ii = 0; ii < (int) finemc_bins.size(); ii++) 			x_axis_h2_part.push_back(finemc_bins[ii]);
	for(int ii = 0; ii < (int) duneprism_Xaxis_bins.size(); ii++) 		y_axis_h2_part.push_back(duneprism_Xaxis_bins[ii]); // off-axis distance is on y-axis
	break;
   }
   

   double h2_fill_variable_x = 0, h2_fill_variable_y = 0, detector_to_flux_scalefactor = 1, plot_weight_dprism = 1;
   const int nplotsets = nflavors * nplots * nosc * ndets * nwindows;	//  (int) flavor_str.size() * plot_type.size() *2* detector_name.size() * detector_window.size();  //6*3*2*9; 
   
#  ifndef DO_ALL_DUNEPRISM_HISTS
   std::vector<TH2D *> h2_DUNEPRISM_Flux;
   if(makeDUNEPRISMhistos){
    printf("\n Making DUNEPRISM_2D_HISTOS...\n");
    printf("\n    %d 2-D plot sets to be generated.",nplotsets);
    dummystr="/ m^{2} / POT";
    if(	which_dprism_plot_type.find("eventrate") != std::string::npos ) dummystr=" / POT"; // not /m^{2} for cc or nc

    for(int iplot = 0; iplot < nplots; iplot++){
     for(int idet = 0; idet< ndets; idet++){
      for(int iosc = 0; iosc<nosc; iosc++){
       oscornot = isUnosc ? "Unosc" : "Osc";
       for(int iwindow = 0; iwindow< nwindows; iwindow++){
        std::string window_name = nwindows > 1 ? detector_window[iwindow] : "center";
        double detzloc = nwindows > 1 ? NearDetector_z_WindowLocations[ih2det*3 + iwindow] : NearDetector_z_WindowLocations[ih2det*3 + 1];
	// Alreday did this in .h: 	if(ih2var > 0 && iwindow != 1) continue; // only do center for cases 1-4
     	for(int iflav = 0; iflav < nflavors; iflav++){
		plot_pid.push_back(pdg_pid[iflav]);
		flavstr = flavor_str[iflav];
		printf("\t\t  %d    %s %s %s %s %s %s \n",ihist, oscornot.c_str(), flavstr.c_str(), detector_name[idet].c_str(), window_name.c_str(), which_dprism_plot_type.c_str(), which_dprism_plot_varible.c_str() );
		// now, generate the correct name/title for the histogram
   		switch(ih2var){ // just get it from the user
		  case 1 :
		      sprintf(hname,"%s_%s_%s_%s_%s_%s", oscornot.c_str(),flavstr.c_str(), plot_type[iplot].c_str(), "vsTheta", detector_name[idet].c_str(), window_name.c_str() );
		      sprintf(htitle,"%s %s %s %s in %s %s window (z=%8.2f cm); %s Energy [GeV]; off-axis angle #theta_{zx} [deg]; %s %s %s", 
			oscornot.c_str(), flavor_tex[iflav].c_str(), plot_type[iplot].c_str(), "vs. off-axis angle #theta_{zx}", 
			detector_name[idet].c_str(), window_name.c_str(), detzloc,
			flavor_tex[iflav].c_str(), oscornot.c_str(), flavor_tex[iflav].c_str(), dummystr.c_str());
		      break;
		  case 2 :
		      sprintf(hname,"%s_%s_%s_%s_%s",oscornot.c_str(),flavstr.c_str(), "prod_zloc", detector_name[idet].c_str(), window_name.c_str() );
		      sprintf(htitle,"%s %s %s vs DUNEPRISM-X in %s %s window (z=%8.2f cm); %s creation z-location [m]; off-axis DUNEPRISM X-position [m]; %s %s %s", 
			oscornot.c_str(), flavor_tex[iflav].c_str(), "creation z-location", detector_name[idet].c_str(), window_name.c_str(), detzloc,
			flavor_tex[iflav].c_str(), oscornot.c_str(), flavor_tex[iflav].c_str(), dummystr.c_str());
		      break;
		  case 3 :
		      sprintf(hname,"%s_%s_%s_%s_%s",oscornot.c_str(),flavstr.c_str(), "prod_theta", detector_name[idet].c_str(), window_name.c_str() );
		      sprintf(htitle,"%s %s %s vs DUNEPRISM-X in %s %s window (z=%8.2f cm); %s creation z-location [m]; off-axis DUNEPRISM X-position [m]; %s %s %s", 
			oscornot.c_str(), flavor_tex[iflav].c_str(), "off-axis angle #theta_{zx}", detector_name[idet].c_str(), window_name.c_str(), detzloc,
			flavor_tex[iflav].c_str(), oscornot.c_str(), flavor_tex[iflav].c_str(), dummystr.c_str());
		      break;
		  case 4 :
		  	sprintf(hname,"%s_%s_%s_%s_%s",oscornot.c_str(),flavstr.c_str(), "prod_zloc_vs_theta", detector_name[idet].c_str(), window_name.c_str() );
		  	sprintf(htitle,"%s %s %s in %s %s window (z=%8.2f cm); %s creation z-location [m]; off-axis angle #theta_{zx} [deg]; %s %s %s", 
				oscornot.c_str(), flavor_tex[iflav].c_str(), "creation z-location vs #theta_{zx}", detector_name[idet].c_str(), window_name.c_str(), detzloc,
				flavor_tex[iflav].c_str(), oscornot.c_str(), flavor_tex[iflav].c_str(), dummystr.c_str());
		      break;
		  case 5 :
		      sprintf(hname,"%s_%s_%s_%s_%s",oscornot.c_str(),flavstr.c_str(), "prod_xloc", detector_name[idet].c_str(), window_name.c_str() );
		      sprintf(htitle,"%s %s %s vs DUNEPRISM-X in %s %s window (z=%8.2f cm); %s creation x-location [m]; off-axis DUNEPRISM X-position [m]; %s %s %s", 
			oscornot.c_str(), flavor_tex[iflav].c_str(), "creation x-location", detector_name[idet].c_str(), window_name.c_str(), detzloc,
			flavor_tex[iflav].c_str(), oscornot.c_str(), flavor_tex[iflav].c_str(), dummystr.c_str());
		      break;
		  case 6 :
		      sprintf(hname,"%s_%s_%s_%s_%s",oscornot.c_str(),flavstr.c_str(), "prod_yloc", detector_name[idet].c_str(), window_name.c_str() );
		      sprintf(htitle,"%s %s %s vs DUNEPRISM-X in %s %s window (z=%8.2f cm); %s creation y-location [m]; off-axis DUNEPRISM X-position [m]; %s %s %s", 
			oscornot.c_str(), flavor_tex[iflav].c_str(), "creation y-location", detector_name[idet].c_str(), window_name.c_str(), detzloc,
			flavor_tex[iflav].c_str(), oscornot.c_str(), flavor_tex[iflav].c_str(), dummystr.c_str());
		      break;
		  case 7 :
		      sprintf(hname,"%s_%s_%s_%s_%s",oscornot.c_str(),flavstr.c_str(), "prod_rholoc", detector_name[idet].c_str(), window_name.c_str() );
		      sprintf(htitle,"%s %s %s vs DUNEPRISM-X in %s %s window (z=%8.2f cm); %s creation #rho-location [m]; off-axis DUNEPRISM X-position [m]; %s %s %s", 
			oscornot.c_str(), flavor_tex[iflav].c_str(), "creation #rho-location", detector_name[idet].c_str(), window_name.c_str(), detzloc, 
			flavor_tex[iflav].c_str(), oscornot.c_str(), flavor_tex[iflav].c_str(), dummystr.c_str());
		      break;

		  default :
		      sprintf(hname,"%s_%s_%s_%s_%s", oscornot.c_str(), flavstr.c_str(), plot_type[iplot].c_str(), detector_name[idet].c_str(), window_name.c_str() );
		      sprintf(htitle,"%s %s %s vs DUNEPRISM-X in %s %s window (z=%8.2f cm); %s Energy [GeV]; off-axis DUNEPRISM X-position [m]; %s %s %s", 
			oscornot.c_str(), flavor_tex[iflav].c_str(), plot_type[iplot].c_str(), detector_name[idet].c_str(), window_name.c_str(), detzloc,
			flavor_tex[iflav].c_str(),  oscornot.c_str(), flavor_tex[iflav].c_str(), dummystr.c_str());
		      break;
		
		}//end switch

		h2_DUNEPRISM_Flux.push_back( new TH2D(hname, htitle, x_axis_h2_part.size()-1, &x_axis_h2_part[0], y_axis_h2_part.size()-1, &y_axis_h2_part[0]));
		h2_DUNEPRISM_Flux[ihist]->Sumw2();
		ihist++;
           } // iflav
         } // iwindow
       } // iosc
     } // idet
    } // iplot
   } // if(makeDUNEPRISMhistos)    printf(" Making DUNEPRISM_2D_HISTOS... Complete\n");

#  else //	ifndef DO_ALL_DUNEPRISM_HISTS
/*
   TH2F *h2_DUNEPRISM_NuProductionLocation[nplotsets]; // only do the center
   TH2F *h2_DUNEPRISM_NuProductionLocVsTheta[nplotsets]; // only do the center
   TH2F *h2_DUNEPRISM_NuProductionTheta[nplotsets]; // only do the center
   TH2F *h2_DUNEPRISM_FluxVsNuProdTheta[nplotsets]; // only do the center, also is flux vs theta instead of flux vs off-axis x

   printf("\t Creating 2-D histos now... \n");
   for(int iplot = 0; iplot < (int) plot_type.size(); iplot++){
     for(int idet = 0; idet< (int) detector_name.size(); idet++){
      for(int iosc = 0; iosc<2; iosc++){
       for(int iwindow = 0; iwindow< (int) detector_window.size(); iwindow++){
     	for(int iflav = 0; iflav < (int) flavor_str.size(); iflav++){
		plot_pid.push_back(pdg_pid[iflav]);
		printf("\n  %d    %s %s %s %s \n",ihist, isUnosc ? "Unosc" : "Osc", flavor_str[iflav].c_str(), detector_name[idet].c_str(), detector_window[iwindow].c_str() );

		sprintf(hname,"%s_%s_%s_%s_%s", iosc==0 ? "Unosc" : "Osc", flavor_str[iflav].c_str(), plot_type[iplot].c_str(), detector_name[idet].c_str(), detector_window[iwindow].c_str() );
		printf("\t    %s ",plot_type[iplot].c_str());
		sprintf(htitle,"%s %s %s vs DUNEPRISM-X in %s %s window; %s Energy [GeV]; off-axis DUNEPRISM X-position [m]; %s %s / m^{2} / POT", 
			iosc==0 ? "Unosc" : "Osc", flavor_tex[iflav].c_str(), plot_type[iplot].c_str(), detector_name[idet].c_str(), detector_window[iwindow].c_str(), flavor_tex[iflav].c_str(), iosc==0 ? "Unosc" : "Osc", flavor_tex[iflav].c_str());
		h2_DUNEPRISM_Flux[ihist] = new TH2F(hname, htitle, finemc_bins.size()-1, &finemc_bins[0], duneprism_Xaxis_bins.size()-1, &duneprism_Xaxis_bins[0]);
		h2_DUNEPRISM_Flux[ihist]->Sumw2();

		sprintf(hname,"%s_%s_%s_%s_%s", iosc==0 ? "Unosc" : "Osc",flavor_str[iflav].c_str(), "EvsTheta", detector_name[idet].c_str(), detector_window[iwindow].c_str() );
		printf(" EvsTheta ");
		sprintf(htitle,"%s %s %s %s in %s %s window; %s Energy [GeV]; off-axis angle #theta_{zx} [deg]; %s %s / m^{2} / POT", 
			iosc==0 ? "Unosc" : "Osc", flavor_tex[iflav].c_str(), plot_type[iplot].c_str(), "vs. off-axis angle #theta_{zx}", 
			detector_name[idet].c_str(), detector_window[iwindow].c_str(), flavor_tex[iflav].c_str(), iosc==0 ? "Unosc" : "Osc", flavor_tex[iflav].c_str());
		h2_DUNEPRISM_FluxVsNuProdTheta[ihist] = new TH2F(hname, htitle, finemc_bins.size()-1, &finemc_bins[0], neutrino_theta_zx.size()-1, &neutrino_theta_zx[0]);
		h2_DUNEPRISM_FluxVsNuProdTheta[ihist]->Sumw2();

		if(iplot==0){ // only need "1" corresponding to flux. Don't need cc or nc equivalent
		  sprintf(hname,"%s_%s_%s_%s_%s",iosc==0 ? "Unosc" : "Osc",flavor_str[iflav].c_str(), "prod_zloc", detector_name[idet].c_str(), detector_window[iwindow].c_str() );
		  printf(" nz ");
		  sprintf(htitle,"%s %s %s vs DUNEPRISM-X in %s %s window ; %s creation z-location [m]; off-axis DUNEPRISM X-position [m]; %s %s / m^{2} / POT", 
			iosc==0 ? "Unosc" : "Osc", flavor_tex[iflav].c_str(), "creation z-location", detector_name[idet].c_str(), detector_window[iwindow].c_str(), flavor_tex[iflav].c_str(), iosc==0 ? "Unosc" : "Osc", flavor_tex[iflav].c_str());
		  h2_DUNEPRISM_NuProductionLocation[ihist] = new TH2F(hname, htitle, neutrino_production_location_z.size()-1, &neutrino_production_location_z[0], duneprism_Xaxis_bins.size()-1, &duneprism_Xaxis_bins[0]);
		  h2_DUNEPRISM_NuProductionLocation[ihist]->Sumw2();

		  sprintf(hname,"%s_%s_%s_%s_%s",iosc==0 ? "Unosc" : "Osc",flavor_str[iflav].c_str(), "prod_theta", detector_name[idet].c_str(), detector_window[iwindow].c_str() );
		  printf(" nth ");		  
		  sprintf(htitle,"%s %s %s vs DUNEPRISM-X in %s %s window; %s creation z-location [m]; off-axis DUNEPRISM X-position [m]; %s %s / m^{2} / POT", 
			iosc==0 ? "Unosc" : "Osc", flavor_tex[iflav].c_str(), "off-axis angle #theta_{zx}", detector_name[idet].c_str(), detector_window[iwindow].c_str(), flavor_tex[iflav].c_str(), iosc==0 ? "Unosc" : "Osc", flavor_tex[iflav].c_str());
		  h2_DUNEPRISM_NuProductionTheta[ihist] = new TH2F(hname, htitle, neutrino_theta_zx.size()-1, &neutrino_theta_zx[0], duneprism_Xaxis_bins.size()-1, &duneprism_Xaxis_bins[0]);
		  h2_DUNEPRISM_NuProductionTheta[ihist]->Sumw2();

		  sprintf(hname,"%s_%s_%s_%s_%s",iosc==0 ? "Unosc" : "Osc",flavor_str[iflav].c_str(), "prod_zloc_vs_theta", detector_name[idet].c_str(), detector_window[iwindow].c_str() );
		  printf(" zvt ");
		  sprintf(htitle,"%s %s %s in %s %s window; %s creation z-location [m]; off-axis angle #theta_{zx} [deg]; %s %s / m^{2} / POT", 
			iosc==0 ? "Unosc" : "Osc", flavor_tex[iflav].c_str(), "creation z-location vs #theta_{zx}", detector_name[idet].c_str(), detector_window[iwindow].c_str(), flavor_tex[iflav].c_str(), iosc==0 ? "Unosc" : "Osc", flavor_tex[iflav].c_str());
		  h2_DUNEPRISM_NuProductionLocVsTheta[ihist] = new TH2F(hname, htitle, neutrino_production_location_z.size()-1, &neutrino_production_location_z[0], neutrino_theta_zx.size()-1, &neutrino_theta_zx[0]);
		  h2_DUNEPRISM_NuProductionLocVsTheta[ihist]->Sumw2();
		}// if iplot==0
		printf("\n");
		ihist++;
     	}// flavor
       }// window
      }// iosc is non-osc or osc
     }// detector
   }// plot type
    printf(" Making DUNEPRISM_2D_HISTOS... Complete\n");
*/
#  endif // DO_ALL_DUNEPRISM_HISTS
   if(makeDUNEPRISMhistos)    printf(" Making DUNEPRISM_2D_HISTOS... Complete\n");
#endif


   // more complex binning for passing to fastMC
   std::vector< Double_t > fastmc_bins;
   // 0.125 GeV bins up to 8 GeV
   for(int i = 0; i<8/0.125; i++)
     fastmc_bins.push_back(i*.125);
   // 0.5 GeV bins up to 20 GeV
   for(int i = 0; i<(20-8)/0.5; i++)
     fastmc_bins.push_back(8.0+i*.5);
  // 2.0 GeV bins up to 120 GeV
   for(int i = 0; i<(120-20)/2.0; i++)
     fastmc_bins.push_back(20.0+i*2.0);

   //
   // Declare all the histograms
   //

   TH1D *fhNuMuFlux    = new TH1D("numu_flux_forplots", 
				  "numu_flux_forplots", nbins,xmin,xmax);
   TH1D *fhNuMuBarFlux = new TH1D("numubar_flux_forplots", 
				  "numubar_flux_forplots", nbins/2,xmin,xmax);
   TH1D *fhNuEFlux     = new TH1D("nue_flux_forplots",
				  "nue_flux_forplots", nbins/2,xmin,xmax);
   TH1D *fhNuEBarFlux  = new TH1D("nuebar_flux_forplots",
				  "nuebar_flux_forplots", nbins/2,xmin,xmax);
 
   TH1D *fhNuTauFlux     = new TH1D("nutau_flux_forplots",
				    "nutau_flux_forplots", nbins/2,xmin,xmax);
   TH1D *fhNuTauBarFlux  = new TH1D("nutaubar_flux_forplots",
				    "nutaubar_flux_forplots", nbins/2,xmin,xmax);
   
   TH1D *fhNuMuCCEventRate    = new TH1D("numu_cceventrate_forplots",  
				  "numu_cceventrate_forplots", nbins,xmin,xmax);
   TH1D *fhNuMuBarCCEventRate = new TH1D("numubar_cceventrate_forplots", 
				  "numubar_cceventrate_forplots", nbins/2,xmin,xmax);
   TH1D *fhNuECCEventRate     = new TH1D("nue_cceventrate_forplots",
				  "nue_cceventrate_forplots", nbins/2,xmin,xmax);
   TH1D *fhNuEBarCCEventRate  = new TH1D("nuebar_cceventrate_forplots",
				  "nuebar_cceventrate_forplots", nbins/2,xmin,xmax);
 
   TH1D *fhNuTauCCEventRate     = new TH1D("nutau_cceventrate_forplots",
				    "nutau_cceventrate_forplots", nbins/2,xmin,xmax);
   TH1D *fhNuTauBarCCEventRate  = new TH1D("nutaubar_cceventrate_forplots",
				    "nutaubar_cceventrate_forplots", nbins/2,xmin,xmax);

   TH1D *fhNuMuNCEventRate    = new TH1D("numu_nceventrate_forplots",  
				  "numu_nceventrate_forplots", nbins,xmin,xmax);
   TH1D *fhNuMuBarNCEventRate = new TH1D("numubar_nceventrate_forplots", 
				  "numubar_nceventrate_forplots", nbins/2,xmin,xmax);
   TH1D *fhNuENCEventRate     = new TH1D("nue_nceventrate_forplots",
				  "nue_nceventrate_forplots", nbins/2,xmin,xmax);
   TH1D *fhNuEBarNCEventRate  = new TH1D("nuebar_nceventrate_forplots",
				  "nuebar_nceventrate_forplots", nbins/2,xmin,xmax);
 
   TH1D *fhNuTauNCEventRate     = new TH1D("nutau_nceventrate_forplots",
				    "nutau_nceventrate_forplots", nbins/2,xmin,xmax);
   TH1D *fhNuTauBarNCEventRate  = new TH1D("nutaubar_nceventrate_forplots",
				    "nutaubar_nceventrate_forplots", nbins/2,xmin,xmax);


   TH1D *fhNuMuFlux_FastMC    = new TH1D("numu_flux",  
					 "numu_flux",fastmc_bins.size()-1,&fastmc_bins[0]);
   TH1D *fhNuMuBarFlux_FastMC = new TH1D("numubar_flux", 
					 "numubar_flux", fastmc_bins.size()-1,&fastmc_bins[0]);
   TH1D *fhNuEFlux_FastMC     = new TH1D("nue_flux",
					 "nue_flux", fastmc_bins.size()-1,&fastmc_bins[0]);
   TH1D *fhNuEBarFlux_FastMC  = new TH1D("nuebar_flux",
					 "nuebar_flux", fastmc_bins.size()-1,&fastmc_bins[0]);
   TH1D *fhNuTauFlux_FastMC     = new TH1D("nutau_flux",
					   "nutau_flux", fastmc_bins.size()-1,&fastmc_bins[0]);
   TH1D *fhNuTauBarFlux_FastMC  = new TH1D("nutaubar_flux",
					   "nutaubar_flux", fastmc_bins.size()-1,&fastmc_bins[0]);

   TH1D *fhNuMuCCEventRate_FastMC    = new TH1D("numu_cceventrate",  
					 "numu_cceventrate",fastmc_bins.size()-1,&fastmc_bins[0]);
   TH1D *fhNuMuBarCCEventRate_FastMC = new TH1D("numubar_cceventrate", 
					 "numubar_cceventrate", fastmc_bins.size()-1,&fastmc_bins[0]);
   TH1D *fhNuECCEventRate_FastMC     = new TH1D("nue_cceventrate",
					 "nue_cceventrate", fastmc_bins.size()-1,&fastmc_bins[0]);
   TH1D *fhNuEBarCCEventRate_FastMC  = new TH1D("nuebar_cceventrate",
					 "nuebar_cceventrate", fastmc_bins.size()-1,&fastmc_bins[0]);
   TH1D *fhNuTauCCEventRate_FastMC     = new TH1D("nutau_cceventrate",
					   "nutau_cceventrate", fastmc_bins.size()-1,&fastmc_bins[0]);
   TH1D *fhNuTauBarCCEventRate_FastMC  = new TH1D("nutaubar_cceventrate",
					   "nutaubar_cceventrate", fastmc_bins.size()-1,&fastmc_bins[0]);

   TH1D *fhNuMuNCEventRate_FastMC    = new TH1D("numu_nceventrate",  
					 "numu_nceventrate",fastmc_bins.size()-1,&fastmc_bins[0]);
   TH1D *fhNuMuBarNCEventRate_FastMC = new TH1D("numubar_nceventrate", 
					 "numubar_nceventrate", fastmc_bins.size()-1,&fastmc_bins[0]);
   TH1D *fhNuENCEventRate_FastMC     = new TH1D("nue_nceventrate",
					 "nue_nceventrate", fastmc_bins.size()-1,&fastmc_bins[0]);
   TH1D *fhNuEBarNCEventRate_FastMC  = new TH1D("nuebar_nceventrate",
					 "nuebar_nceventrate", fastmc_bins.size()-1,&fastmc_bins[0]);
   TH1D *fhNuTauNCEventRate_FastMC     = new TH1D("nutau_nceventrate",
					   "nutau_nceventrate", fastmc_bins.size()-1,&fastmc_bins[0]);
   TH1D *fhNuTauBarNCEventRate_FastMC  = new TH1D("nutaubar_nceventrate",
					   "nutaubar_nceventrate", fastmc_bins.size()-1,&fastmc_bins[0]);

   double globes_low = 0;
   double globes_high = 125.25;
   double globes_binwidth = 0.25;
   int globes_nbins = ( globes_high - globes_low ) / globes_binwidth;

   TH1D *fhNuMuFlux_Globes    = new TH1D("numu_flux_globes",  
					 "numu_flux_globes", globes_nbins,globes_low,globes_high);
   TH1D *fhNuMuBarFlux_Globes = new TH1D("numubar_flux_globes", 
				  "numubar_flux_globes", globes_nbins, globes_low, globes_high);
   TH1D *fhNuEFlux_Globes     = new TH1D("nue_flux_globes",
				  "nue_flux_globes", globes_nbins, globes_low, globes_high);
   TH1D *fhNuEBarFlux_Globes  = new TH1D("nuebar_flux_globes",
				  "nuebar_flux_globes", globes_nbins, globes_low, globes_high);
 
   TH1D *fhNuTauFlux_Globes     = new TH1D("nutau_flux_globes",
				    "nutau_flux_globes", globes_nbins, globes_low, globes_high);
   TH1D *fhNuTauBarFlux_Globes  = new TH1D("nutaubar_flux_globes",
					   "nutau_flux_globes", globes_nbins, globes_low, globes_high);

   TH1D *fhNuMuFluxOsc    = new TH1D("numu_fluxosc_forplots",  
				  "numu_fluxosc_forplots", nbins,xmin,xmax);
   TH1D *fhNuMuBarFluxOsc = new TH1D("numubar_fluxosc_forplots", 
				  "numubar_fluxosc_forplots", nbins/2,xmin,xmax);
   TH1D *fhNuEFluxOsc     = new TH1D("nue_fluxosc_forplots",
				  "nue_fluxosc_forplots", nbins/2,xmin,xmax);
   TH1D *fhNuEBarFluxOsc  = new TH1D("nuebar_fluxosc_forplots",
				  "nuebar_fluxosc_forplots", nbins/2,xmin,xmax);
 
   TH1D *fhNuTauFluxOsc     = new TH1D("nutau_fluxosc_forplots",
				    "nutau_fluxosc_forplots", nbins/2,xmin,xmax);
   TH1D *fhNuTauBarFluxOsc  = new TH1D("nutaubar_fluxosc_forplots",
				    "nutaubar_fluxosc_forplots", nbins/2,xmin,xmax);   

   TH1D *fhNuMuCCEventRateOsc    = new TH1D("numu_cceventrateosc_forplots",  
				  "numu_cceventrateosc_forplots", nbins,xmin,xmax);
   TH1D *fhNuMuBarCCEventRateOsc = new TH1D("numubar_cceventrateosc_forplots", 
				  "numubar_cceventrateosc_forplots", nbins/2,xmin,xmax);
   TH1D *fhNuECCEventRateOsc     = new TH1D("nue_cceventrateosc_forplots",
				  "nue_cceventrateosc_forplots", nbins/2,xmin,xmax);
   TH1D *fhNuEBarCCEventRateOsc  = new TH1D("nuebar_cceventrateosc_forplots",
				  "nuebar_cceventrateosc_forplots", nbins/2,xmin,xmax);
 
   TH1D *fhNuTauCCEventRateOsc     = new TH1D("nutau_cceventrateosc_forplots",
				    "nutau_cceventrateosc_forplots", nbins/2,xmin,xmax);
   TH1D *fhNuTauBarCCEventRateOsc  = new TH1D("nutaubar_cceventrateosc_forplots",
				    "nutaubar_cceventrateosc_forplots", nbins/2,xmin,xmax);

   TH1D *fhNuMuNCEventRateOsc    = new TH1D("numu_nceventrateosc_forplots",  
				  "numu_nceventrateosc_forplots", nbins,xmin,xmax);
   TH1D *fhNuMuBarNCEventRateOsc = new TH1D("numubar_nceventrateosc_forplots", 
				  "numubar_nceventrateosc_forplots", nbins/2,xmin,xmax);
   TH1D *fhNuENCEventRateOsc     = new TH1D("nue_nceventrateosc_forplots",
				  "nue_nceventrateosc_forplots", nbins/2,xmin,xmax);
   TH1D *fhNuEBarNCEventRateOsc  = new TH1D("nuebar_nceventrateosc_forplots",
				  "nuebar_nceventrateosc_forplots", nbins/2,xmin,xmax);
 
   TH1D *fhNuTauNCEventRateOsc     = new TH1D("nutau_nceventrateosc_forplots",
				    "nutau_nceventrateosc_forplots", nbins/2,xmin,xmax);
   TH1D *fhNuTauBarNCEventRateOsc  = new TH1D("nutaubar_nceventrateosc_forplots",
				    "nutaubar_nceventrateosc_forplots", nbins/2,xmin,xmax);

   TH1D *fhNuMuFluxOsc_FastMC    = new TH1D("numu_fluxosc",  
					 "numu_fluxosc",fastmc_bins.size()-1,&fastmc_bins[0]);
   TH1D *fhNuMuBarFluxOsc_FastMC = new TH1D("numubar_fluxosc", 
					 "numubar_fluxosc", fastmc_bins.size()-1,&fastmc_bins[0]);
   TH1D *fhNuEFluxOsc_FastMC     = new TH1D("nue_fluxosc",
					 "nue_fluxosc", fastmc_bins.size()-1,&fastmc_bins[0]);
   TH1D *fhNuEBarFluxOsc_FastMC  = new TH1D("nuebar_fluxosc",
					 "nuebar_fluxosc", fastmc_bins.size()-1,&fastmc_bins[0]);
   TH1D *fhNuTauFluxOsc_FastMC     = new TH1D("nutau_fluxosc",
					   "nutau_fluxosc", fastmc_bins.size()-1,&fastmc_bins[0]);
   TH1D *fhNuTauBarFluxOsc_FastMC  = new TH1D("nutaubar_fluxosc",
					   "nutaubar_fluxosc", fastmc_bins.size()-1,&fastmc_bins[0]);

   TH1D *fhNuMuCCEventRateOsc_FastMC    = new TH1D("numu_cceventrateosc",  
					 "numu_cceventrateosc",fastmc_bins.size()-1,&fastmc_bins[0]);
   TH1D *fhNuMuBarCCEventRateOsc_FastMC = new TH1D("numubar_cceventrateosc", 
					 "numubar_cceventrateosc", fastmc_bins.size()-1,&fastmc_bins[0]);
   TH1D *fhNuECCEventRateOsc_FastMC     = new TH1D("nue_cceventrateosc",
					 "nue_cceventrateosc", fastmc_bins.size()-1,&fastmc_bins[0]);
   TH1D *fhNuEBarCCEventRateOsc_FastMC  = new TH1D("nuebar_cceventrateosc",
					 "nuebar_cceventrateosc", fastmc_bins.size()-1,&fastmc_bins[0]);
   TH1D *fhNuTauCCEventRateOsc_FastMC     = new TH1D("nutau_cceventrateosc",
					   "nutau_cceventrateosc", fastmc_bins.size()-1,&fastmc_bins[0]);
   TH1D *fhNuTauBarCCEventRateOsc_FastMC  = new TH1D("nutaubar_cceventrateosc",
					   "nutaubar_cceventrateosc", fastmc_bins.size()-1,&fastmc_bins[0]);

   TH1D *fhNuMuNCEventRateOsc_FastMC    = new TH1D("numu_nceventrateosc",  
					 "numu_nceventrateosc",fastmc_bins.size()-1,&fastmc_bins[0]);
   TH1D *fhNuMuBarNCEventRateOsc_FastMC = new TH1D("numubar_nceventrateosc", 
					 "numubar_nceventrateosc", fastmc_bins.size()-1,&fastmc_bins[0]);
   TH1D *fhNuENCEventRateOsc_FastMC     = new TH1D("nue_nceventrateosc",
					 "nue_nceventrateosc", fastmc_bins.size()-1,&fastmc_bins[0]);
   TH1D *fhNuEBarNCEventRateOsc_FastMC  = new TH1D("nuebar_nceventrateosc",
					 "nuebar_nceventrateosc", fastmc_bins.size()-1,&fastmc_bins[0]);
   TH1D *fhNuTauNCEventRateOsc_FastMC     = new TH1D("nutau_nceventrateosc",
					   "nutau_nceventrateosc", fastmc_bins.size()-1,&fastmc_bins[0]);
   TH1D *fhNuTauBarNCEventRateOsc_FastMC  = new TH1D("nutaubar_nceventrateosc",
					   "nutaubar_nceventrateosc", fastmc_bins.size()-1,&fastmc_bins[0]);

   //
   // Call Sumw2 to make sure histogram errors are propagated correctly
   //
 
   fhNuMuFlux->Sumw2();   
   fhNuMuBarFlux->Sumw2();   
   fhNuEFlux->Sumw2();   
   fhNuEBarFlux->Sumw2();   
   fhNuTauFlux->Sumw2();   
   fhNuTauBarFlux->Sumw2();   

   fhNuMuFlux_FastMC->Sumw2();   
   fhNuMuBarFlux_FastMC->Sumw2();   
   fhNuEFlux_FastMC->Sumw2();   
   fhNuEBarFlux_FastMC->Sumw2();   
   fhNuTauFlux_FastMC->Sumw2();   
   fhNuTauBarFlux_FastMC->Sumw2();   

   fhNuMuFlux_Globes->Sumw2();   
   fhNuMuBarFlux_Globes->Sumw2();   
   fhNuEFlux_Globes->Sumw2();   
   fhNuEBarFlux_Globes->Sumw2();   
   fhNuTauFlux_Globes->Sumw2();   
   fhNuTauBarFlux_Globes->Sumw2();   

   fhNuMuFluxOsc->Sumw2();   
   fhNuMuBarFluxOsc->Sumw2();   
   fhNuEFluxOsc->Sumw2();   
   fhNuEBarFluxOsc->Sumw2();   
   fhNuTauFluxOsc->Sumw2();   
   fhNuTauBarFluxOsc->Sumw2();   

   fhNuMuFluxOsc_FastMC->Sumw2();   
   fhNuMuBarFluxOsc_FastMC->Sumw2();   
   fhNuEFluxOsc_FastMC->Sumw2();   
   fhNuEBarFluxOsc_FastMC->Sumw2();   
   fhNuTauFluxOsc_FastMC->Sumw2();   
   fhNuTauBarFluxOsc_FastMC->Sumw2();   

   fhNuMuCCEventRate->Sumw2();   
   fhNuMuBarCCEventRate->Sumw2();   
   fhNuECCEventRate->Sumw2();   
   fhNuEBarCCEventRate->Sumw2();   
   fhNuTauCCEventRate->Sumw2();   
   fhNuTauBarCCEventRate->Sumw2();   
   fhNuMuNCEventRate->Sumw2();   
   fhNuMuBarNCEventRate->Sumw2();   
   fhNuENCEventRate->Sumw2();   
   fhNuEBarNCEventRate->Sumw2();   
   fhNuTauNCEventRate->Sumw2();   
   fhNuTauBarNCEventRate->Sumw2();   

   fhNuMuCCEventRate_FastMC->Sumw2();   
   fhNuMuBarCCEventRate_FastMC->Sumw2();   
   fhNuECCEventRate_FastMC->Sumw2();   
   fhNuEBarCCEventRate_FastMC->Sumw2();   
   fhNuTauCCEventRate_FastMC->Sumw2();   
   fhNuTauBarCCEventRate_FastMC->Sumw2();   
   fhNuMuNCEventRate_FastMC->Sumw2();   
   fhNuMuBarNCEventRate_FastMC->Sumw2();   
   fhNuENCEventRate_FastMC->Sumw2();   
   fhNuEBarNCEventRate_FastMC->Sumw2();   
   fhNuTauNCEventRate_FastMC->Sumw2();   
   fhNuTauBarNCEventRate_FastMC->Sumw2();   

   fhNuMuCCEventRateOsc->Sumw2();   
   fhNuMuBarCCEventRateOsc->Sumw2();   
   fhNuECCEventRateOsc->Sumw2();   
   fhNuEBarCCEventRateOsc->Sumw2();   
   fhNuTauCCEventRateOsc->Sumw2();   
   fhNuTauBarCCEventRateOsc->Sumw2();   
   fhNuMuNCEventRateOsc->Sumw2();   
   fhNuMuBarNCEventRateOsc->Sumw2();   
   fhNuENCEventRateOsc->Sumw2();   
   fhNuEBarNCEventRateOsc->Sumw2();   
   fhNuTauNCEventRateOsc->Sumw2();   
   fhNuTauBarNCEventRateOsc->Sumw2();   

   fhNuMuCCEventRateOsc_FastMC->Sumw2();   
   fhNuMuBarCCEventRateOsc_FastMC->Sumw2();   
   fhNuECCEventRateOsc_FastMC->Sumw2();   
   fhNuEBarCCEventRateOsc_FastMC->Sumw2();   
   fhNuTauCCEventRateOsc_FastMC->Sumw2();   
   fhNuTauBarCCEventRateOsc_FastMC->Sumw2();   
   fhNuMuNCEventRateOsc_FastMC->Sumw2();   
   fhNuMuBarNCEventRateOsc_FastMC->Sumw2();   
   fhNuENCEventRateOsc_FastMC->Sumw2();   
   fhNuEBarNCEventRateOsc_FastMC->Sumw2();   
   fhNuTauNCEventRateOsc_FastMC->Sumw2();   
   fhNuTauBarNCEventRateOsc_FastMC->Sumw2();   


   //
   // Set histogram titles
   //

   std::string fluxtitle      = "Neutrinos / GeV / m^{2} / POT";
   std::string oscfluxtitle      = "Oscillated Neutrinos / GeV / m^{2} / POT";
   std::string cceventratetitle      = "CC Events / POT";
   std::string nceventratetitle      = "NC Events / POT";

   SetTitles(fhNuMuFlux,         "#nu_{#mu} Energy (GeV) ", "Unosc #nu_{#mu}s / GeV / m^{2} / POT");
   SetTitles(fhNuMuBarFlux,      "#bar{#nu}_{#mu} Energy (GeV)", "Unosc #bar{#nu}_{#mu}s / GeV / m^{2} / POT");
   SetTitles(fhNuEFlux,          "#nu_{e} Energy (GeV)", "Unosc #nu_{e}s / GeV / m^{2} / POT");
   SetTitles(fhNuEBarFlux,       "#bar{#nu}_{e} Energy (GeV)", "Unosc #bar{#nu}_{e}s / GeV / m^{2} / POT");
   SetTitles(fhNuTauFlux,          "#nu_{#tau} Energy (GeV)", "Unosc #nu_{#tau}s / GeV / m^{2} / POT");
   SetTitles(fhNuTauBarFlux,       "#bar{#nu}_{#tau} Energy (GeV)", "Unosc #bar{#nu}_{#tau}s / GeV / m^{2} / POT");

   SetTitles(fhNuMuFlux_FastMC,         "#nu_{#mu} Energy (GeV) ", "Unosc #nu_{#mu}s / m^{2} / POT");
   SetTitles(fhNuMuBarFlux_FastMC,      "#bar{#nu}_{#mu} Energy (GeV)", "Unosc #bar{#nu}_{#mu}s / m^{2} / POT");
   SetTitles(fhNuEFlux_FastMC,          "#nu_{e} Energy (GeV)", "Unosc #nu_{e}s / m^{2} / POT");
   SetTitles(fhNuEBarFlux_FastMC,       "#bar{#nu}_{e} Energy (GeV)", "Unosc #bar{#nu}_{e}s / m^{2} / POT");
   SetTitles(fhNuTauFlux_FastMC,          "#nu_{#tau} Energy (GeV)", "Unosc #nu_{#tau}s / m^{2} / POT");
   SetTitles(fhNuTauBarFlux_FastMC,       "#bar{#nu}_{#tau} Energy (GeV)", "Unosc #bar{#nu}_{#tau}s / m^{2} / POT");

   SetTitles(fhNuMuFlux_Globes,         "#nu_{#mu} Energy (GeV)", "Unosc #nu_{#mu}s / GeV / m^{2} / POT");
   SetTitles(fhNuMuBarFlux_Globes,      "#bar{#nu}_{#mu} Energy (GeV)", "Unosc #bar{#nu}_{#mu}s / GeV / m^{2} / POT");
   SetTitles(fhNuEFlux_Globes,          "#nu_{e} Energy (GeV)", "Unosc #nu_{e}s / GeV / m^{2} / POT");
   SetTitles(fhNuEBarFlux_Globes,       "#bar{#nu}_{e} Energy (GeV)", "Unosc #bar{#nu}_{e}s / GeV / m^{2} / POT");
   SetTitles(fhNuTauFlux_Globes,          "#nu_{#tau} Energy (GeV)", "Unosc #nu_{#tau}s / GeV / m^{2} / POT");
   SetTitles(fhNuTauBarFlux_Globes,       "#bar{#nu}_{#tau} Energy (GeV)", "Unosc #bar{#nu}_{#tau}s / GeV / m^{2} / POT");

   SetTitles(fhNuMuFluxOsc,         "Energy (GeV)", "Oscillated #nu_{#mu}s / GeV / m^{2} / POT");
   SetTitles(fhNuMuBarFluxOsc,      "Energy (GeV)", "Oscillated #bar{#nu}_{#mu}s / GeV / m^{2} / POT");
   SetTitles(fhNuEFluxOsc,          "Energy (GeV)", "Oscillated #nu_{e}s / GeV / m^{2} / POT");
   SetTitles(fhNuEBarFluxOsc,       "Energy (GeV)", "Oscillated #bar{#nu}_{e}s / GeV / m^{2} / POT");
   SetTitles(fhNuTauFluxOsc,          "Energy (GeV)", "Oscillated #nu_{#tau}s / GeV / m^{2} / POT");
   SetTitles(fhNuTauBarFluxOsc,       "Energy (GeV)", "Oscillated #bar{#nu}_{#tau}s / GeV / m^{2} / POT");

   SetTitles(fhNuMuFluxOsc_FastMC,         "Energy (GeV)", "Oscillated #nu_{#mu}s / m^{2} / POT");
   SetTitles(fhNuMuBarFluxOsc_FastMC,      "Energy (GeV)", "Oscillated #bar{#nu}_{#mu}s / m^{2} / POT");
   SetTitles(fhNuEFluxOsc_FastMC,          "Energy (GeV)", "Oscillated #nu_{e}s / m^{2} / POT");
   SetTitles(fhNuEBarFluxOsc_FastMC,       "Energy (GeV)", "Oscillated #bar{#nu}_{e}s / m^{2} / POT");
   SetTitles(fhNuTauFluxOsc_FastMC,          "Energy (GeV)", "Oscillated #nu_{#tau}s / GeV / m^{2} / POT");
   SetTitles(fhNuTauBarFluxOsc_FastMC,       "Energy (GeV)", "Oscillated #bar{#nu}_{#tau}s / GeV / m^{2} / POT");


   SetTitles(fhNuMuCCEventRate,         "Energy (GeV)", "#nu_{#mu} CC Events / GeV / kTon / POT");
   SetTitles(fhNuMuBarCCEventRate,      "Energy (GeV)", "#bar{#nu}_{#mu} CC Events / kTon / POT");
   SetTitles(fhNuECCEventRate,          "Energy (GeV)", "#nu_{e} CC Events / GeV / kTon / POT");
   SetTitles(fhNuEBarCCEventRate,       "Energy (GeV)", "#bar{#nu}_{e} CC Events / kTon / POT");
   SetTitles(fhNuTauCCEventRate,          "Energy (GeV)", "#nu_{#tau} CC Events / kTon / POT");
   SetTitles(fhNuTauBarCCEventRate,       "Energy (GeV)", "#bar{#nu}_{#tau} CC Events / kTon /  POT");

   SetTitles(fhNuMuCCEventRate_FastMC,         "Energy (GeV)", "#nu_{#mu} CC Events / kTon / POT");
   SetTitles(fhNuMuBarCCEventRate_FastMC,      "Energy (GeV)", "#bar{#nu}_{#mu} CC Events / kTon / POT");
   SetTitles(fhNuECCEventRate_FastMC,          "Energy (GeV)", "#nu_{e} CC Events / kTon / POT");
   SetTitles(fhNuEBarCCEventRate_FastMC,       "Energy (GeV)", "#bar{#nu}_{e} CC Events / kTon / POT");
   SetTitles(fhNuTauCCEventRate_FastMC,          "Energy (GeV)", "#nu_{#tau} CC Events / kTon / POT");
   SetTitles(fhNuTauBarCCEventRate_FastMC,       "Energy (GeV)", "#bar{#nu}_{#tau} CC Events / kTon /  POT");

   SetTitles(fhNuMuCCEventRateOsc,         "Energy (GeV)", "Oscillated #nu_{#mu} CC Events / GeV / kTon / POT");
   SetTitles(fhNuMuBarCCEventRateOsc,      "Energy (GeV)", "Oscillated #bar{#nu}_{#mu} CC Events / GeV / kTon / POT");
   SetTitles(fhNuECCEventRateOsc,          "Energy (GeV)", "Oscillated #nu_{e} CC Events / GeV / kTon / POT");
   SetTitles(fhNuEBarCCEventRateOsc,       "Energy (GeV)", "Oscillated #bar{#nu}_{e} CC Events / GeV / kTon / POT");
   SetTitles(fhNuTauCCEventRateOsc,          "Energy (GeV)", "Oscillated #nu_{#tau} CC Events / GeV / kTon / POT");
   SetTitles(fhNuTauBarCCEventRateOsc,       "Energy (GeV)", "Oscillated #bar{#nu}_{#tau} CC Events / GeV / kTon /  POT");

   SetTitles(fhNuMuCCEventRateOsc_FastMC,         "Energy (GeV)", "Oscillated #nu_{#mu} CC Events / kTon / POT");
   SetTitles(fhNuMuBarCCEventRateOsc_FastMC,      "Energy (GeV)", "Oscillated #bar{#nu}_{#mu} CC Events / kTon / POT");
   SetTitles(fhNuECCEventRateOsc_FastMC,          "Energy (GeV)", "Oscillated #nu_{e} CC Events / kTon / POT");
   SetTitles(fhNuEBarCCEventRateOsc_FastMC,       "Energy (GeV)", "Oscillated #bar{#nu}_{e} CC Events / kTon / POT");
   SetTitles(fhNuTauCCEventRateOsc_FastMC,          "Energy (GeV)", "Oscillated #nu_{#tau} CC Events / kTon / POT");
   SetTitles(fhNuTauBarCCEventRateOsc_FastMC,       "Energy (GeV)", "Oscillated #bar{#nu}_{#tau} CC Events / kTon /  POT");


   SetTitles(fhNuMuNCEventRate,         "Energy (GeV)", "#nu_{#mu} NC Events / GeV / kTon / POT");
   SetTitles(fhNuMuBarNCEventRate,      "Energy (GeV)","#bar{#nu}_{#mu} NC Events / GeV / kTon / POT");
   SetTitles(fhNuENCEventRate,          "Energy (GeV)", "#nu_{e} NC Events / GeV / kTon / POT");
   SetTitles(fhNuEBarNCEventRate,       "Energy (GeV)", "#bar{#nu}_{e} NC Events / GeV / kTon / POT");
   SetTitles(fhNuTauNCEventRate,          "Energy (GeV)", "#nu_{#tau} NC Events / GeV / kTon / POT");
   SetTitles(fhNuTauBarNCEventRate,       "Energy (GeV)", "#bar{#nu}_{#tau} NC Events / GeV / kTon / POT");

   SetTitles(fhNuMuNCEventRate_FastMC,         "Energy (GeV)", "#nu_{#mu} NC Events / kTon / POT");
   SetTitles(fhNuMuBarNCEventRate_FastMC,      "#bar{#nu}_{#mu} Energy (GeV)","#bar{#nu}_{#mu} NC Events / kTon / POT");
   SetTitles(fhNuENCEventRate_FastMC,          "#nu_{e} Energy (GeV)", "#nu_{e} NC Events / kTon / POT");
   SetTitles(fhNuEBarNCEventRate_FastMC,       "#bar{#nu}_{e} Energy (GeV)", "#bar{#nu}_{e} NC Events / kTon / POT");
   SetTitles(fhNuTauNCEventRate_FastMC,          "#nu_{#tau} Energy (GeV)", "#nu_{#tau} NC Events / kTon / POT");
   SetTitles(fhNuTauBarNCEventRate_FastMC,       "#bar{#nu}_{#tau} Energy (GeV)", "#bar{#nu}_{#tau} NC Events / kTon / POT");

   SetTitles(fhNuMuNCEventRateOsc,         "#nu_{#mu} Energy (GeV)", "Oscillated #nu_{#mu} NC Events / GeV / kTon / POT");
   SetTitles(fhNuMuBarNCEventRateOsc,      "#bar{#nu}_{#mu} Energy (GeV)","Oscillated #bar{#nu}_{#mu} NC Events / GeV / kTon / POT");
   SetTitles(fhNuENCEventRateOsc,          "#nu_{e} Energy (GeV)", "Oscillated #nu_{e} NC Events / GeV / kTon / POT");
   SetTitles(fhNuEBarNCEventRateOsc,       "#bar{#nu}_{e} Energy (GeV)", "Oscillated #bar{#nu}_{e} NC Events / GeV / kTon / POT");
   SetTitles(fhNuTauNCEventRateOsc,          "#nu_{#tau} Energy (GeV)", "Oscillated #nu_{#tau} NC Events / GeV / kTon / POT");
   SetTitles(fhNuTauBarNCEventRateOsc,       "#bar{#nu}_{#tau} Energy (GeV)", "Oscillated #bar{#nu}_{#tau} NC Events / GeV / kTon / POT");

   SetTitles(fhNuMuNCEventRateOsc_FastMC,         "#nu_{#mu} Energy (GeV)", "Oscillated #nu_{#mu} NC Events / kTon / POT");
   SetTitles(fhNuMuBarNCEventRateOsc_FastMC,      "#bar{#nu}_{#mu} Energy (GeV)","Oscillated #bar{#nu}_{#mu} NC Events / kTon / POT");
   SetTitles(fhNuENCEventRateOsc_FastMC,          "#nu_{e} Energy (GeV)", "Oscillated #nu_{e} NC Events / kTon / POT");
   SetTitles(fhNuEBarNCEventRateOsc_FastMC,       "#bar{#nu}_{e} Energy (GeV)", "Oscillated #bar{#nu}_{e} NC Events / kTon / POT");
   SetTitles(fhNuTauNCEventRateOsc_FastMC,          "#nu_{#tau} Energy (GeV)", "Oscillated #nu_{#tau} NC Events / kTon / POT");
   SetTitles(fhNuTauBarNCEventRateOsc_FastMC,       "#bar{#nu}_{#tau} Energy (GeV)", "Oscillated #bar{#nu}_{#tau} NC Events / kTon / POT");



  // Diagnostics Plot: Isotope/Nuclide Plot
   int anc_Z = 0, anc_A=0;
   char nuc_char[10];
   TH2F *h2_element_vs_isotope=0;  	// 90,1,90,150,1,150); // rediculously high 
   TH2F *h2_production_location[4];     // xy, xz, yz, z_rho 
   TH2F *h2_E_vs_xyzrho[4];
   if(doDiagnosticsPlots){
	x_axis_h2_part.clear(); y_axis_h2_part.clear();
	for(int ii = 0; ii <= 150; ii++){  
		if(ii<91) x_axis_h2_part.push_back( 0.5 + ii );
		y_axis_h2_part.push_back(0.5 + ii);
	}
   	h2_element_vs_isotope = new TH2F("h2_element_vs_isotope","G4LBNF Interaction on isotope (nuclide): Z vs A; Proton Nubmer Z; Atomic Number A; counts/POT",
						x_axis_h2_part.size()-1, &x_axis_h2_part[0], y_axis_h2_part.size()-1, &y_axis_h2_part[0]);
   	h2_element_vs_isotope->Sumw2();

	h2_production_location[0] = new TH2F("h2_ProdVertex_xy", "#nu production (x,y) location; x_{Prod} [m] ; y_{Prod} [m] ; counts / POT / m^{2}", 
					neutrino_production_location_x.size()-1, &neutrino_production_location_x[0],  neutrino_production_location_y.size()-1, &neutrino_production_location_y[0]);
	h2_production_location[1] = new TH2F("h2_ProdVertex_xz", "#nu production (x,z) location; x_{Prod} [m] ; z_{Prod} [m] ; counts / POT / m^{2}", 
					neutrino_production_location_x.size()-1, &neutrino_production_location_x[0],  neutrino_production_location_z.size()-1, &neutrino_production_location_z[0]);
	h2_production_location[2] = new TH2F("h2_ProdVertex_yz", "#nu production (y,z) location; y_{Prod} [m] ; z_{Prod} [m] ; counts / POT / m^{2}", 
					neutrino_production_location_y.size()-1, &neutrino_production_location_y[0],  neutrino_production_location_z.size()-1, &neutrino_production_location_z[0]);
	h2_production_location[3] = new TH2F("h2_ProdVertex_zrho", "#nu production (z,#rho) location; z_{Prod} [m] ; #rho_{Prod} [m] ; counts / POT / m^{2}", 
					neutrino_production_location_z.size()-1, &neutrino_production_location_z[0],  neutrino_production_location_rho.size()-1, &neutrino_production_location_rho[0]);

	h2_E_vs_xyzrho[0] = new TH2F("h2_finemc_E_vs_prodx", "Spectra vs #nu x_{Prod} location; E_{#nu} [GeV]; x_{Prod} [m]; counts/POT",
					finemc_bins.size()-1, &finemc_bins[0], neutrino_production_location_x.size()-1, &neutrino_production_location_x[0]);
	h2_E_vs_xyzrho[1] = new TH2F("h2_finemc_E_vs_prody", "Spectra vs #nu y_{Prod} location; E_{#nu} [GeV]; y_{Prod} [m]; counts/POT",
					finemc_bins.size()-1, &finemc_bins[0], neutrino_production_location_y.size()-1, &neutrino_production_location_y[0]);
	h2_E_vs_xyzrho[2] = new TH2F("h2_finemc_E_vs_prodz", "Spectra vs #nu z_{Prod} location; E_{#nu} [GeV]; z_{Prod} [m]; counts/POT",
					finemc_bins.size()-1, &finemc_bins[0], neutrino_production_location_z.size()-1, &neutrino_production_location_z[0]);
	h2_E_vs_xyzrho[3] = new TH2F("h2_finemc_E_vs_prodrho", "Spectra vs #nu #rho_{Prod} location; E_{#nu} [GeV]; #rho_{Prod} [m]; counts/POT",
					finemc_bins.size()-1, &finemc_bins[0], neutrino_production_location_rho.size()-1, &neutrino_production_location_rho[0]);

	for(int ii=0; ii<4; ii++){
		h2_production_location[ii]->Sumw2();
		h2_E_vs_xyzrho[ii]->Sumw2();
	}
   }// Diagnostics Plots




   //
   //start loop over entries in ntuple
   //

   std::cout<< "  Loading Dk2Nu in eventRatesPrismL.cc"<<std::endl;

   dk2nu = new bsim::Dk2Nu;
   if(isDk2nu) fChain->SetBranchAddress("dk2nu",&dk2nu);

   Long64_t nentries = fChain->GetEntries();
   std::cout << "  Total number of Entries = " << nentries << std::endl;   

   for (Long64_t jentry=0; jentry<nentries;jentry++){
     if(isDk2nu) {
     //Long64_t ientry = LoadTree(jentry);
      fChain->GetEntry(jentry);  
      //if (ientry < 0) break;
     }
     else {
      Long64_t ientry = LoadTree(jentry);
      fChain->GetEntry(jentry);  
      if (ientry < 0) break;
     }
     ++iread;

     // GetWeight has a mass for pions, kaons and muons only. Leave any other parent out (a neutron, for example):
     // its weight and energy used to stay at -999, or at the values of the decay before.
     if(isDk2nu) {
       const int parent = abs(dk2nu->decay.ptype);
       if(parent != 211 && parent != 321 && parent != 13 && parent != 130 && parent != 310 && parent != 311) continue;
     }
      
     if(iread % 10000 == 0)
     {
	 std::cout << "Reading Entry " << iread << " (" << 100.*iread/nentries <<"%% complete)" << std::endl;
     }

      //
      // Compute the detector location weight
      // This calculation needs to know the coordinates
      // of the detector where you want to plot the flux
      // which is set by the eventRatesPrism constructor 
      //

      double nuenergyatsomedet     = -999.0;
      double detectorwghtatsomedet = -999.0;

      // Why do this every time?
      std::vector<double> detvec;
      detvec.push_back(detx);
      detvec.push_back(dety);
      detvec.push_back(detz);

      //this function computes the location weight and neutrino energy at detx,y,z
      eventRatesPrism::GetWeight(detvec, detectorwghtatsomedet, nuenergyatsomedet);

      // Calculate the total weight, including location weight, importance weight
      // and POT scale factor

      if(isDk2nu)	Nimpwt = dk2nu->decay.nimpwt;
      double fluxwghtsomedet = (detectorwghtatsomedet*Nimpwt/pi)*(refpot/fTotalPOT); // 3.1415 -> pi; the division by pi is the conversion to m^-2 (pi r^2), since r = 1 m
      // Multiply flux weights by cross sections to get event rate weights

    
    // For making diagnostic plots
      if(doDiagnosticsPlots && isDk2nu){
      	for(int as = 0; as < (int) dk2nu->ancestor.size(); as++){
		if(dk2nu->ancestor[as].nucleus == 0) continue; // ignore creation & final decay
        	sprintf(nuc_char,"%d",dk2nu->ancestor[as].nucleus);
		sscanf(nuc_char,"100%03d%03d0",&anc_Z, &anc_A);   // for looking at the interaction nuclei for ppfx: ancestor.nucleus = 0, 1000240520, 0	
        	//printf("  %d_%d %e",anc_Z, anc_A, Nimpwt);
     		h2_element_vs_isotope->Fill(1.*anc_Z, 1.*anc_A, Nimpwt*(refpot/fTotalPOT) ); // probably should be Nimpwt*(refpot/fTotalPOT). 
      	}
	
	h2_production_location[0]->Fill(0.01*dk2nu->decay.vx, 0.01*dk2nu->decay.vy, detectorwghtatsomedet*Nimpwt*(refpot/fTotalPOT) ); // don't divide by detector area = pi(1 m)^2
	h2_production_location[1]->Fill(0.01*dk2nu->decay.vx, 0.01*dk2nu->decay.vz, detectorwghtatsomedet*Nimpwt*(refpot/fTotalPOT) ); 
	h2_production_location[2]->Fill(0.01*dk2nu->decay.vy, 0.01*dk2nu->decay.vz, detectorwghtatsomedet*Nimpwt*(refpot/fTotalPOT) ); 
	h2_production_location[3]->Fill(0.01*dk2nu->decay.vz, sqrt(pow(0.01*dk2nu->decay.vx,2) + pow(0.01*dk2nu->decay.vy,2) ), detectorwghtatsomedet*Nimpwt*(refpot/fTotalPOT) ); 
	h2_E_vs_xyzrho[0]->Fill(nuenergyatsomedet, 0.01*dk2nu->decay.vx, detectorwghtatsomedet*Nimpwt*(refpot/fTotalPOT) );
	h2_E_vs_xyzrho[1]->Fill(nuenergyatsomedet, 0.01*dk2nu->decay.vy, detectorwghtatsomedet*Nimpwt*(refpot/fTotalPOT) );
	h2_E_vs_xyzrho[2]->Fill(nuenergyatsomedet, 0.01*dk2nu->decay.vz, detectorwghtatsomedet*Nimpwt*(refpot/fTotalPOT) );
	h2_E_vs_xyzrho[3]->Fill(nuenergyatsomedet, sqrt(pow(0.01*dk2nu->decay.vx,2) + pow(0.01*dk2nu->decay.vy,2) ), detectorwghtatsomedet*Nimpwt*(refpot/fTotalPOT) );
      }// done with diagnostics plots
   //-----------------------------------------------------------------------------------

      if(isDk2nu) 	Ntype = dk2nu->decay.ntype; // Shouldn't this get called much earlier, before cross-sections????

      std::string current_string = "CC";	// L. Fields Fixed 20201105
      double cceventratewghtsomedet       = fluxwghtsomedet * GetXSec(Ntype,nuenergyatsomedet,current_string);

      current_string = "NC";
      double nceventratewghtsomedet       = fluxwghtsomedet * GetXSec(Ntype,nuenergyatsomedet,current_string);

      // Get Oscillated Flavor 
      int Ntype_osc = GetOscillatedNeutrinoType(nuenergyatsomedet);

      current_string = "CC";
      double cceventratewghtsomedet_osc       = fluxwghtsomedet * GetXSec(Ntype_osc,nuenergyatsomedet,current_string);
      current_string = "NC";
      double nceventratewghtsomedet_osc       = fluxwghtsomedet * GetXSec(Ntype_osc,nuenergyatsomedet,current_string);
      ///


#ifdef DUNEPRISM_2D_HISTOS
      if(makeDUNEPRISMhistos){
      	NuProductionZLocation = isDk2nu ? dk2nu->decay.vz : Vz;
        // detvec_dprism
        detvec_dprism[1] = dety; // for any variation in y
	y_window_half_width = NearDetector_y_HalfWidth[ih2det];

#  ifndef DO_ALL_DUNEPRISM_HISTS
        Ntype_atND = h2_fill_var_iswitch(ih2plt, ih2var); // steal Ntype_atND for a second
        if( Ntype_atND == 0 || Ntype_atND == 5 || Ntype_atND == 7 ){ // only do "standard" flux 1-D histo for central window, for comparison to integral
	    //detvec_dprism[1] = detx;
      detvec_dprism[0] = detx;
            detvec_dprism[2] = NearDetector_z_WindowLocations[ih2det*3 + 1]; // just do the center for cc, nc
	    detectorArea = NearDetector_x_HalfWidth[ih2det]*y_window_half_width/2500; // scale from half to full (2*2), convert from cm^2 to m^2 => 4/10000 = 1/2500
	    detector_to_flux_scalefactor = (Nimpwt/detectorArea)*(refpot/fTotalPOT);
	    eventRatesPrism::GetWeightNDOffAxis(detvec_dprism, detectorwghtatsomedet_dprism, nuenergyatsomedet_dprism,  NuProductionOpeningAngle_zx, y_window_half_width, 2* NearDetector_x_HalfWidth[ih2det]);
	    Ntype_atND = isUnosc ? Ntype : GetOscillatedNeutrinoType(nuenergyatsomedet_dprism);	    
	    fluxwghtatsomedet_dprism = detectorwghtatsomedet_dprism * detector_to_flux_scalefactor;
	    if(ih2plt == 1) fluxwghtatsomedet_dprism *= GetXSec(Ntype_atND, nuenergyatsomedet_dprism, std::string("CC") );
	    if(ih2plt == 2) fluxwghtatsomedet_dprism *= GetXSec(Ntype_atND, nuenergyatsomedet_dprism, std::string("NC") );
	    ihist =  get_finemc_index(isUnosc ? 0:1 , ih2plt, get_flavor_index(Ntype_atND)  );
	    hfinemc_array[ihist]->Fill(nuenergyatsomedet_dprism, fluxwghtatsomedet_dprism);
        }

       	for(int iwindow = 0; iwindow < nwindows; iwindow++){
		if(Nimpwt == 0 || Nimpwt == 0.) continue; // don't go through all this for 0-weighted events

		detvec_dprism[2] = nwindows > 1 ? NearDetector_z_WindowLocations[ih2det*3 + iwindow] : NearDetector_z_WindowLocations[ih2det*3 + 1] ; 
			//^^^ in second case, nwindows = iwindow = 0, but we need iwindow == 1 for the array
	   	detectorArea = det_subArea_m2[ih2det];
      		detector_to_flux_scalefactor = (Nimpwt/detectorArea)*(refpot/fTotalPOT);

      	   	for(int ix = 0; ix < duneprism_Nbins_Xaxis; ix++){
      			// first fix detvec_prism to current x-window
      		    detvec_dprism[0] = duneprism_Xaxis_bin_center[ix]; // bin_center units is cm. detx is fixed here, x is negative for increasing values off-axis
		    eventRatesPrism::GetWeightNDOffAxis(detvec_dprism, detectorwghtatsomedet_dprism, nuenergyatsomedet_dprism,  NuProductionOpeningAngle_zx, y_window_half_width, x_bin_width_cm);
		    if(detectorwghtatsomedet_dprism == 0 || detectorwghtatsomedet_dprism == 0.) continue; // don't go through all this for 0-weighted events

		    //Ntype_osc_atND = GetOscillatedNeutrinoType(nuenergyatsomedet_dprism);
			// the energy, detector weight, and opening angle (from momentum re-calc due to energy change) change each new detector position
			// just save in the actual histo instead of loading up the vectors
			//iflav = get_flavor_index(Ntype);
				// vvv this is now the flux weight. The bin-width to put in /GeV is done later for "standard" flux plots, but not fastmc or these
		    fluxwghtatsomedet_dprism = detectorwghtatsomedet_dprism * detector_to_flux_scalefactor; // (Nimpwt/detectorArea)*(refpot/fTotalPOT); 
			//logic to get the correct fill variables
		    Ntype_atND = isUnosc ? Ntype : GetOscillatedNeutrinoType(nuenergyatsomedet_dprism);
    	            ihist  =  get_ihisto_index(Ntype_atND, 0, iwindow, false, 0); // second arg is iz, ignore the bool = !isUnosc here 
				// get_ihisto_index(int Ntype, int iz, bool is_osc, int iplot) = iplot*(3*2*6*3)+ idet*(2*6*3) + iosc*(6*3) + iwin*6 + iflav = iflav + 6*(iwin + 3*(iosc + 2*(idet + 3*iplot) ) ); 
		    switch( h2_fill_var_iswitch(ih2plt, ih2var) ){ 				// the H2 plot has x > 0 (pos) for increasing off-axis values bc that's what DUNEPRISM does...
			case 0 : // unosc flux vs x (off-axis x)
	   			h2_fill_variable_x = nuenergyatsomedet_dprism; 	
				h2_fill_variable_y = -detvec_dprism[0]/100; 	// flip sign & convert from cm to m. Yes, this is dumb
				plot_weight_dprism = fluxwghtatsomedet_dprism;	    
				//printf("\n %6.3f %5.3f %e ", h2_fill_variable_x, h2_fill_variable_y, plot_weight_dprism);
				break;
			case 1 : // unosc flux vs theta_zx
	   			h2_fill_variable_x = nuenergyatsomedet_dprism; 		
				h2_fill_variable_y = -NuProductionOpeningAngle_zx; 	
				plot_weight_dprism = fluxwghtatsomedet_dprism;
			    	break;
			case 2 : // production z-location vs x
	   			h2_fill_variable_x = NuProductionZLocation/100;  // convert to m 	
				h2_fill_variable_y = -detvec_dprism[0]/100; 	// flip sign & convert from cm to m
				plot_weight_dprism = fluxwghtatsomedet_dprism;	    
				break;
			case 3 : // production theta_zx vs x
	   			h2_fill_variable_x = -NuProductionOpeningAngle_zx; 	
				h2_fill_variable_y = -detvec_dprism[0]/100; 	// flip sign & convert from cm to m
				plot_weight_dprism = fluxwghtatsomedet_dprism;	    
				break;
			case 4 : // production z-location vs theta_zx << this should not be in this loop, since it's independent of x-bin
	   			h2_fill_variable_x = NuProductionZLocation/100; 	// convert to m
				h2_fill_variable_y = -NuProductionOpeningAngle_zx;; 	
				plot_weight_dprism = fluxwghtatsomedet_dprism;	    
				break;
		    // CC Unosc
			case 5 : // unosc cceventrate vs x (off-axis x)
	   			h2_fill_variable_x = nuenergyatsomedet_dprism; 	
				h2_fill_variable_y = -detvec_dprism[0]/100; 	// flip sign & convert from cm to m
				plot_weight_dprism = fluxwghtatsomedet_dprism  * GetXSec(Ntype_atND, nuenergyatsomedet_dprism, std::string("CC"));	    
				break;
			case 6 : // unosc cceventrate vs theta_zx
	   			h2_fill_variable_x = nuenergyatsomedet_dprism; 		
				h2_fill_variable_y = -NuProductionOpeningAngle_zx; 	
				plot_weight_dprism = fluxwghtatsomedet_dprism  * GetXSec(Ntype_atND, nuenergyatsomedet_dprism, std::string("CC"));
			    	break;
		    // NC Unosc
			case 7 : // unosc nceventrate vs x (off-axis x)
	   			h2_fill_variable_x = nuenergyatsomedet_dprism; 	
				h2_fill_variable_y = -detvec_dprism[0]/100; 	// flip sign & convert from cm to m
				plot_weight_dprism = fluxwghtatsomedet_dprism  * GetXSec(Ntype_atND, nuenergyatsomedet_dprism, std::string("NC"));	    
				break;
			case 8 : // unosc nceventrate vs theta_zx
	   			h2_fill_variable_x = nuenergyatsomedet_dprism; 		
				h2_fill_variable_y = -NuProductionOpeningAngle_zx; 	
				plot_weight_dprism = fluxwghtatsomedet_dprism  * GetXSec(Ntype_atND, nuenergyatsomedet_dprism, std::string("NC"));
			    	break;


			case 9 : // production x-location vs x
	   			h2_fill_variable_x = (isDk2nu ? dk2nu->decay.vx : Vx)/100;  // convert to m 	
				h2_fill_variable_y = -detvec_dprism[0]/100; 	// flip sign & convert from cm to m
				plot_weight_dprism = fluxwghtatsomedet_dprism;	    
				break;

			case 10 : // production y-location vs x
	   			h2_fill_variable_x = (isDk2nu ? dk2nu->decay.vy : Vy)/100;  // convert to m 	
				h2_fill_variable_y = -detvec_dprism[0]/100; 	// flip sign & convert from cm to m
				plot_weight_dprism = fluxwghtatsomedet_dprism;	    
				break;

			case 11 : // production rho-location vs x
	   			h2_fill_variable_x = sqrt( pow(isDk2nu ? dk2nu->decay.vx : Vx,2) + pow(isDk2nu ? dk2nu->decay.vy : Vy,2)  )  /100;  // convert to m 	
				h2_fill_variable_y = -detvec_dprism[0]/100; 	// flip sign & convert from cm to m
				plot_weight_dprism = fluxwghtatsomedet_dprism;	    
				break;

			default : // case 0 is flux vs x, with standard weight
	   			h2_fill_variable_x = nuenergyatsomedet_dprism; 	
				h2_fill_variable_y = -detvec_dprism[0]/100; // // flip sign & convert from cm to m. the plot has x > 0 (pos) for increasing off-axis values
				plot_weight_dprism = fluxwghtatsomedet_dprism;
		    }// end switch
		    h2_DUNEPRISM_Flux[ihist]->Fill(h2_fill_variable_x, h2_fill_variable_y, plot_weight_dprism); // use h2_fill_variable_x, _y , plot_weight_dprism
		}// for ix <= duneprism_Nbins_Xaxis	
	}// done looping over windows

#  else
	int Ntype_osc_atND = 0;
         for(int iz = 0; iz < 9; iz++){
       	   detvec_dprism[2] = NearDetector_z_WindowLocations[iz]; // detz is fixed here, since it is somewhat complicated to do the fluctuations in z at the moment.
	   if(iz < 3) y_window_half_width = NearDetector_y_HalfWidth[0];
	   else{
		if(iz < 6) y_window_half_width = NearDetector_y_HalfWidth[1];
		else y_window_half_width = NearDetector_y_HalfWidth[2];
	   }// end logic for window y-width
	   detectorArea = det_subArea_m2[ (int) floor(iz/3) ];
      	   for(int ix = 0; ix < duneprism_Nbins_Xaxis; ix++){
      		// first fix detvec_prism to current x-window
      		detvec_dprism[0] = duneprism_Xaxis_bin_center[ix]/100; // detx is fixed here
		eventRatesPrism::GetWeightNDOffAxis(detvec_dprism, detectorwghtatsomedet_dprism, nuenergyatsomedet_dprism,  NuProductionOpeningAngle_zx, y_window_half_width, x_bin_width_cm);
		Ntype_osc_atND = GetOscillatedNeutrinoType(nuenergyatsomedet_dprism);
		// the energy, detector weight, and opening angle (from momentum re-calc due to energy change) change each new detector position
		// just save in the actual histo instead of loading up the vectors
		//iflav = get_flavor_index(Ntype);
		fluxwghtatsomedet_dprism = detectorwghtatsomedet_dprism * (Nimpwt/detectorArea)*(refpot/fTotalPOT);	// this is now the flux weight. The bin-width to put in /GeV is done later for "standard" flux plots, but not fastmc or these

		  //unoscilated plots
		    ihist =	get_ihisto_index(Ntype, iz, false, 0); // get_ihisto_index(int Ntype, int iz, bool is_osc, int iplot) = iplot*(3*2*6*3)+ idet*(2*6*3) + iosc*(6*3) + iwin*6 + iflav = iflav + 6*(iwin + 3*(iosc + 2*(idet + 3*iplot) ) ); 
		    h2_DUNEPRISM_Flux[ihist]->Fill(nuenergyatsomedet_dprism, detvec_dprism[0], fluxwghtatsomedet_dprism);
		    h2_DUNEPRISM_FluxVsNuProdTheta[ihist]->Fill(nuenergyatsomedet_dprism, NuProductionOpeningAngle_zx, fluxwghtatsomedet_dprism);		   
		    h2_DUNEPRISM_NuProductionLocation[ihist]->Fill(NuProductionZLocation, detvec_dprism[0], fluxwghtatsomedet_dprism);
		    h2_DUNEPRISM_NuProductionTheta[ihist]->Fill(NuProductionOpeningAngle_zx, detvec_dprism[0], fluxwghtatsomedet_dprism); 
		    h2_DUNEPRISM_NuProductionLocVsTheta[ihist]->Fill(NuProductionZLocation, NuProductionOpeningAngle_zx, fluxwghtatsomedet_dprism); 
		    // CC
		    ihist =	get_ihisto_index(Ntype, iz, false, 1); // get_ihisto_index(int Ntype, int iz, bool is_osc, int iplot) = iplot*(3*2*6*3)+ idet*(2*6*3) + iosc*(6*3) + iwin*6 + iflav = iflav + 6*(iwin + 3*(iosc + 2*(idet + 3*iplot) ) ); 
		    h2_DUNEPRISM_Flux[ihist]->Fill(nuenergyatsomedet_dprism, detvec_dprism[0], fluxwghtatsomedet_dprism * GetXSec(Ntype, nuenergyatsomedet_dprism, std::string("CC")));
		    h2_DUNEPRISM_FluxVsNuProdTheta[ihist]->Fill(nuenergyatsomedet_dprism, NuProductionOpeningAngle_zx, fluxwghtatsomedet_dprism * GetXSec(Ntype, nuenergyatsomedet_dprism, std::string("CC")));		   		   
		    // NC
		    ihist =	get_ihisto_index(Ntype, iz, false, 2); // get_ihisto_index(int Ntype, int iz, bool is_osc, int iplot) = iplot*(3*2*6*3)+ idet*(2*6*3) + iosc*(6*3) + iwin*6 + iflav = iflav + 6*(iwin + 3*(iosc + 2*(idet + 3*iplot) ) ); 
		    h2_DUNEPRISM_Flux[ihist]->Fill(nuenergyatsomedet_dprism, detvec_dprism[0], fluxwghtatsomedet_dprism * GetXSec(Ntype, nuenergyatsomedet_dprism, std::string("NC")));
		    h2_DUNEPRISM_FluxVsNuProdTheta[ihist]->Fill(nuenergyatsomedet_dprism, NuProductionOpeningAngle_zx, fluxwghtatsomedet_dprism * GetXSec(Ntype, nuenergyatsomedet_dprism, std::string("NC")));		   

		  //oscilated plots
		    ihist =	get_ihisto_index(Ntype_osc_atND, iz, true, 0); // get_ihisto_index(int Ntype, int iz, bool is_osc, int iplot) = iplot*(3*2*6*3)+ idet*(2*6*3) + iosc*(6*3) + iwin*6 + iflav = iflav + 6*(iwin + 3*(iosc + 2*(idet + 3*iplot) ) ); 
		    h2_DUNEPRISM_Flux[ihist]->Fill(nuenergyatsomedet_dprism, detvec_dprism[0], fluxwghtatsomedet_dprism);
		    h2_DUNEPRISM_FluxVsNuProdTheta[ihist]->Fill(nuenergyatsomedet_dprism, NuProductionOpeningAngle_zx, fluxwghtatsomedet_dprism);		   
		    h2_DUNEPRISM_NuProductionLocation[ihist]->Fill(NuProductionZLocation, detvec_dprism[0], fluxwghtatsomedet_dprism);
		    h2_DUNEPRISM_NuProductionTheta[ihist]->Fill(NuProductionOpeningAngle_zx, detvec_dprism[0], fluxwghtatsomedet_dprism); 
		    h2_DUNEPRISM_NuProductionLocVsTheta[ihist]->Fill(NuProductionZLocation, NuProductionOpeningAngle_zx, fluxwghtatsomedet_dprism); 
		    // CC
		    ihist =	get_ihisto_index(Ntype_osc_atND, iz, true, 1); // get_ihisto_index(int Ntype, int iz, bool is_osc, int iplot) = iplot*(3*2*6*3)+ idet*(2*6*3) + iosc*(6*3) + iwin*6 + iflav = iflav + 6*(iwin + 3*(iosc + 2*(idet + 3*iplot) ) ); 
		    h2_DUNEPRISM_Flux[ihist]->Fill(nuenergyatsomedet_dprism, detvec_dprism[0], fluxwghtatsomedet_dprism * GetXSec(Ntype, nuenergyatsomedet_dprism, std::string("CC")));
		    h2_DUNEPRISM_FluxVsNuProdTheta[ihist]->Fill(nuenergyatsomedet_dprism, NuProductionOpeningAngle_zx, fluxwghtatsomedet_dprism * GetXSec(Ntype_osc_atND, nuenergyatsomedet_dprism, std::string("CC")));		   		   
		    // NC
		    ihist =	get_ihisto_index(Ntype_osc_atND, iz, true, 2); // get_ihisto_index(int Ntype, int iz, bool is_osc, int iplot) = iplot*(3*2*6*3)+ idet*(2*6*3) + iosc*(6*3) + iwin*6 + iflav = iflav + 6*(iwin + 3*(iosc + 2*(idet + 3*iplot) ) ); 
		    h2_DUNEPRISM_Flux[ihist]->Fill(nuenergyatsomedet_dprism, detvec_dprism[0], fluxwghtatsomedet_dprism * GetXSec(Ntype, nuenergyatsomedet_dprism, std::string("NC")));
		    h2_DUNEPRISM_FluxVsNuProdTheta[ihist]->Fill(nuenergyatsomedet_dprism, NuProductionOpeningAngle_zx, fluxwghtatsomedet_dprism * GetXSec(Ntype_osc_atND, nuenergyatsomedet_dprism, std::string("NC")));		   
      	   }// done looping over x-bins
         }// done looping over the fore, center, and aft windows of each detector
#  endif //  DO_ALL_DUNEPRISM_HISTS
       } // end if(makeDUNEPRISMhistos)
#endif

      //Now fill the histograms
      //by neutrino type
      //
      if(isDk2nu) Ntype = dk2nu->decay.ntype; // Shouldn't this get called much earlier, before cross-sections????

      if(!makeDUNEPRISMhistos){ 	 
	//Unosc   
	 hfinemc_array[get_finemc_index(0, 0, get_flavor_index(Ntype))]->Fill(nuenergyatsomedet, fluxwghtsomedet);
	 hfinemc_array[get_finemc_index(0, 1, get_flavor_index(Ntype))]->Fill(nuenergyatsomedet, cceventratewghtsomedet);
	 hfinemc_array[get_finemc_index(0, 2, get_flavor_index(Ntype))]->Fill(nuenergyatsomedet, nceventratewghtsomedet);
	//Osc
	 hfinemc_array[get_finemc_index(1, 0, get_flavor_index(Ntype_osc))]->Fill(nuenergyatsomedet, fluxwghtsomedet);
	 hfinemc_array[get_finemc_index(1, 1, get_flavor_index(Ntype_osc))]->Fill(nuenergyatsomedet, cceventratewghtsomedet_osc);
	 hfinemc_array[get_finemc_index(1, 2, get_flavor_index(Ntype_osc))]->Fill(nuenergyatsomedet, nceventratewghtsomedet_osc);
      }

      if(Ntype == 56 || Ntype == 14)
      {
	 fhNuMuFlux -> Fill(nuenergyatsomedet, fluxwghtsomedet);
	 fhNuMuCCEventRate -> Fill(nuenergyatsomedet, cceventratewghtsomedet);
	 fhNuMuNCEventRate -> Fill(nuenergyatsomedet, nceventratewghtsomedet);

	 fhNuMuFlux_FastMC -> Fill(nuenergyatsomedet, fluxwghtsomedet);
	 fhNuMuCCEventRate_FastMC -> Fill(nuenergyatsomedet, cceventratewghtsomedet);
	 fhNuMuNCEventRate_FastMC -> Fill(nuenergyatsomedet, nceventratewghtsomedet);
	 fhNuMuFlux_Globes-> Fill(nuenergyatsomedet, fluxwghtsomedet);      
      }
      if(Ntype == 55 || Ntype==-14)
      {
	 fhNuMuBarFlux -> Fill(nuenergyatsomedet, fluxwghtsomedet);
	 fhNuMuBarCCEventRate -> Fill(nuenergyatsomedet, cceventratewghtsomedet);
	 fhNuMuBarNCEventRate -> Fill(nuenergyatsomedet, nceventratewghtsomedet);

	 fhNuMuBarFlux_FastMC -> Fill(nuenergyatsomedet, fluxwghtsomedet);
	 fhNuMuBarCCEventRate_FastMC -> Fill(nuenergyatsomedet, cceventratewghtsomedet);
	 fhNuMuBarNCEventRate_FastMC -> Fill(nuenergyatsomedet, nceventratewghtsomedet);
	 fhNuMuBarFlux_Globes-> Fill(nuenergyatsomedet, fluxwghtsomedet);
      }
      if(Ntype == 53 || Ntype==12)
      {
	 fhNuEFlux -> Fill(nuenergyatsomedet, fluxwghtsomedet);
	 fhNuECCEventRate -> Fill(nuenergyatsomedet, cceventratewghtsomedet);
	 fhNuENCEventRate -> Fill(nuenergyatsomedet, nceventratewghtsomedet);

	 fhNuEFlux_FastMC -> Fill(nuenergyatsomedet, fluxwghtsomedet);
	 fhNuECCEventRate_FastMC -> Fill(nuenergyatsomedet, cceventratewghtsomedet);
	 fhNuENCEventRate_FastMC -> Fill(nuenergyatsomedet, nceventratewghtsomedet);
	 fhNuEFlux_Globes-> Fill(nuenergyatsomedet, fluxwghtsomedet);
      }
      if(Ntype == 52 || Ntype==-12)
      {
	 fhNuEBarFlux -> Fill(nuenergyatsomedet, fluxwghtsomedet);
	 fhNuEBarCCEventRate -> Fill(nuenergyatsomedet, cceventratewghtsomedet);
	 fhNuEBarNCEventRate -> Fill(nuenergyatsomedet, nceventratewghtsomedet);

	 fhNuEBarFlux_FastMC -> Fill(nuenergyatsomedet, fluxwghtsomedet);
	 fhNuEBarCCEventRate_FastMC -> Fill(nuenergyatsomedet, cceventratewghtsomedet);
	 fhNuEBarNCEventRate_FastMC -> Fill(nuenergyatsomedet, nceventratewghtsomedet);
	 fhNuEBarFlux_Globes-> Fill(nuenergyatsomedet, fluxwghtsomedet);
      }
      
      if(Ntype == 59 || Ntype==16)
      {
	 fhNuTauFlux -> Fill(nuenergyatsomedet, fluxwghtsomedet);
	 fhNuTauCCEventRate -> Fill(nuenergyatsomedet, cceventratewghtsomedet);
	 fhNuTauNCEventRate -> Fill(nuenergyatsomedet, nceventratewghtsomedet);

	 fhNuTauFlux_FastMC -> Fill(nuenergyatsomedet, fluxwghtsomedet);
	 fhNuTauCCEventRate_FastMC -> Fill(nuenergyatsomedet, cceventratewghtsomedet);
	 fhNuTauNCEventRate_FastMC -> Fill(nuenergyatsomedet, nceventratewghtsomedet);
	 fhNuTauFlux_Globes-> Fill(nuenergyatsomedet, fluxwghtsomedet);
      }
      if(Ntype == 58 || Ntype==-16)	// was 59, fixed to 58 20220107 -Pierce Weatherly
      {
	 fhNuTauBarFlux -> Fill(nuenergyatsomedet, fluxwghtsomedet);
	 fhNuTauBarCCEventRate -> Fill(nuenergyatsomedet, cceventratewghtsomedet);
	 fhNuTauBarNCEventRate -> Fill(nuenergyatsomedet, nceventratewghtsomedet);

	 fhNuTauBarFlux_FastMC -> Fill(nuenergyatsomedet, fluxwghtsomedet);
	 fhNuTauBarCCEventRate_FastMC -> Fill(nuenergyatsomedet, cceventratewghtsomedet);
	 fhNuTauBarNCEventRate_FastMC -> Fill(nuenergyatsomedet, nceventratewghtsomedet);
	 fhNuTauBarFlux_Globes-> Fill(nuenergyatsomedet, fluxwghtsomedet);
      }

      if(Ntype_osc == 56 || Ntype_osc==14)
      {
	 fhNuMuFluxOsc -> Fill(nuenergyatsomedet, fluxwghtsomedet);
	 fhNuMuCCEventRateOsc -> Fill(nuenergyatsomedet, cceventratewghtsomedet_osc);
	 fhNuMuNCEventRateOsc -> Fill(nuenergyatsomedet, nceventratewghtsomedet_osc);
	 fhNuMuFluxOsc_FastMC -> Fill(nuenergyatsomedet, fluxwghtsomedet);
	 fhNuMuCCEventRateOsc_FastMC -> Fill(nuenergyatsomedet, cceventratewghtsomedet_osc);
	 fhNuMuNCEventRateOsc_FastMC -> Fill(nuenergyatsomedet, nceventratewghtsomedet_osc);
      }
      if(Ntype_osc == 55 || Ntype_osc==-14)
      {
	 fhNuMuBarFluxOsc -> Fill(nuenergyatsomedet, fluxwghtsomedet);
	 fhNuMuBarCCEventRateOsc -> Fill(nuenergyatsomedet, cceventratewghtsomedet_osc);
	 fhNuMuBarNCEventRateOsc -> Fill(nuenergyatsomedet, nceventratewghtsomedet_osc);
	 fhNuMuBarFluxOsc_FastMC -> Fill(nuenergyatsomedet, fluxwghtsomedet);
	 fhNuMuBarCCEventRateOsc_FastMC -> Fill(nuenergyatsomedet, cceventratewghtsomedet_osc);
	 fhNuMuBarNCEventRateOsc_FastMC -> Fill(nuenergyatsomedet, nceventratewghtsomedet_osc);

      }
      if(Ntype_osc == 53 || Ntype_osc==12)
      {
	 fhNuEFluxOsc -> Fill(nuenergyatsomedet, fluxwghtsomedet);
	 fhNuECCEventRateOsc -> Fill(nuenergyatsomedet, cceventratewghtsomedet_osc);
	 fhNuENCEventRateOsc -> Fill(nuenergyatsomedet, nceventratewghtsomedet_osc);
	 fhNuEFluxOsc_FastMC -> Fill(nuenergyatsomedet, fluxwghtsomedet);
	 fhNuECCEventRateOsc_FastMC -> Fill(nuenergyatsomedet, cceventratewghtsomedet_osc);
	 fhNuENCEventRateOsc_FastMC -> Fill(nuenergyatsomedet, nceventratewghtsomedet_osc);
      }
      if(Ntype_osc == 52 || Ntype_osc==-12)
      {
	 fhNuEBarFluxOsc -> Fill(nuenergyatsomedet, fluxwghtsomedet);
	 fhNuEBarCCEventRateOsc -> Fill(nuenergyatsomedet, cceventratewghtsomedet_osc);
	 fhNuEBarNCEventRateOsc -> Fill(nuenergyatsomedet, nceventratewghtsomedet_osc);
	 fhNuEBarFluxOsc_FastMC -> Fill(nuenergyatsomedet, fluxwghtsomedet);
	 fhNuEBarCCEventRateOsc_FastMC -> Fill(nuenergyatsomedet, cceventratewghtsomedet_osc);
	 fhNuEBarNCEventRateOsc_FastMC -> Fill(nuenergyatsomedet, nceventratewghtsomedet_osc);

      }
      
      if(Ntype_osc == 59  || Ntype_osc==16)
      {
	 fhNuTauFluxOsc -> Fill(nuenergyatsomedet, fluxwghtsomedet);
	 fhNuTauCCEventRateOsc -> Fill(nuenergyatsomedet, cceventratewghtsomedet_osc);
	 fhNuTauNCEventRateOsc -> Fill(nuenergyatsomedet, nceventratewghtsomedet_osc);
	 fhNuTauFluxOsc_FastMC -> Fill(nuenergyatsomedet, fluxwghtsomedet);
	 fhNuTauCCEventRateOsc_FastMC -> Fill(nuenergyatsomedet, cceventratewghtsomedet_osc);
	 fhNuTauNCEventRateOsc_FastMC -> Fill(nuenergyatsomedet, nceventratewghtsomedet_osc);

      }
      if(Ntype_osc == 58 || Ntype_osc==-16)
      {
	 fhNuTauBarFluxOsc -> Fill(nuenergyatsomedet, fluxwghtsomedet);
	 fhNuTauBarCCEventRateOsc -> Fill(nuenergyatsomedet, cceventratewghtsomedet_osc);
	 fhNuTauBarNCEventRateOsc -> Fill(nuenergyatsomedet, nceventratewghtsomedet_osc);
	 fhNuTauBarFluxOsc_FastMC -> Fill(nuenergyatsomedet, fluxwghtsomedet);
	 fhNuTauBarCCEventRateOsc_FastMC -> Fill(nuenergyatsomedet, cceventratewghtsomedet_osc);
	 fhNuTauBarNCEventRateOsc_FastMC -> Fill(nuenergyatsomedet, nceventratewghtsomedet_osc);
      }
   }//end loop over entries

   // normalize by bin width for plots but not for fastmc
   fhNuMuFlux->Scale(1.0,"width");
   fhNuMuCCEventRate->Scale(1.0,"width");
   fhNuMuNCEventRate->Scale(1.0,"width");

   fhNuMuBarFlux->Scale(1.0,"width");
   fhNuMuBarCCEventRate->Scale(1.0,"width");
   fhNuMuBarNCEventRate->Scale(1.0,"width");

   fhNuEFlux->Scale(1.0,"width");
   fhNuECCEventRate->Scale(1.0,"width");
   fhNuENCEventRate->Scale(1.0,"width");

   fhNuEBarFlux->Scale(1.0,"width");
   fhNuEBarCCEventRate->Scale(1.0,"width");
   fhNuEBarNCEventRate->Scale(1.0,"width");

   fhNuTauFlux->Scale(1.0,"width");
   fhNuTauCCEventRate->Scale(1.0,"width");
   fhNuTauNCEventRate->Scale(1.0,"width");

   fhNuTauBarFlux->Scale(1.0,"width");
   fhNuTauBarCCEventRate->Scale(1.0,"width");
   fhNuTauBarNCEventRate->Scale(1.0,"width");

   fhNuMuFluxOsc->Scale(1.0,"width");
   fhNuMuCCEventRateOsc->Scale(1.0,"width");
   fhNuMuNCEventRateOsc->Scale(1.0,"width");

   fhNuMuBarFluxOsc->Scale(1.0,"width");
   fhNuMuBarCCEventRateOsc->Scale(1.0,"width");
   fhNuMuBarNCEventRateOsc->Scale(1.0,"width");

   fhNuEFluxOsc->Scale(1.0,"width");
   fhNuECCEventRateOsc->Scale(1.0,"width");
   fhNuENCEventRateOsc->Scale(1.0,"width");

   fhNuEBarFluxOsc->Scale(1.0,"width");
   fhNuEBarCCEventRateOsc->Scale(1.0,"width");
   fhNuEBarNCEventRateOsc->Scale(1.0,"width");

   fhNuTauFluxOsc->Scale(1.0,"width");
   fhNuTauCCEventRateOsc->Scale(1.0,"width");
   fhNuTauNCEventRateOsc->Scale(1.0,"width");

   fhNuTauBarFluxOsc->Scale(1.0,"width");
   fhNuTauBarCCEventRateOsc->Scale(1.0,"width");
   fhNuTauBarNCEventRateOsc->Scale(1.0,"width");

   fhNuMuFlux_Globes->Scale(1.0,"width");
   fhNuMuBarFlux_Globes->Scale(1.0,"width");
   fhNuEFlux_Globes->Scale(1.0,"width");
   fhNuEBarFlux_Globes->Scale(1.0,"width");
   fhNuTauFlux_Globes->Scale(1.0,"width");
   fhNuTauBarFlux_Globes->Scale(1.0,"width");

   if(doDiagnosticsPlots){
	for(int ii=0; ii<4; ii++){
		h2_production_location[ii]->Scale(1.,"width");
		h2_E_vs_xyzrho[ii]->Scale(1.,"width"); 
	}
   }

   // Don't scale the duneprism spectra; they are supposed to be like fastmc files, not normalized to /GeV in the counts

   //
   // Style histograms
   //

   TGaxis::SetMaxDigits(2);
   fhNuMuFlux_FastMC->GetYaxis()->SetTitleOffset(1.4);
   fhNuMuBarFlux_FastMC->GetYaxis()->SetTitleOffset(1.4);
   fhNuEFlux_FastMC->GetYaxis()->SetTitleOffset(1.4);
   fhNuEBarFlux_FastMC->GetYaxis()->SetTitleOffset(1.4);
   fhNuTauFlux_FastMC->GetYaxis()->SetTitleOffset(1.4);
   fhNuTauBarFlux_FastMC->GetYaxis()->SetTitleOffset(1.4);

   fhNuMuCCEventRate_FastMC->GetYaxis()->SetTitleOffset(1.4);
   fhNuMuBarCCEventRate_FastMC->GetYaxis()->SetTitleOffset(1.4);
   fhNuECCEventRate_FastMC->GetYaxis()->SetTitleOffset(1.4);
   fhNuEBarCCEventRate_FastMC->GetYaxis()->SetTitleOffset(1.4);
   fhNuTauCCEventRate_FastMC->GetYaxis()->SetTitleOffset(1.4);
   fhNuTauBarCCEventRate_FastMC->GetYaxis()->SetTitleOffset(1.4);
 
   fhNuMuNCEventRate_FastMC->GetYaxis()->SetTitleOffset(1.4);
   fhNuMuBarNCEventRate_FastMC->GetYaxis()->SetTitleOffset(1.4);
   fhNuENCEventRate_FastMC->GetYaxis()->SetTitleOffset(1.4);
   fhNuEBarNCEventRate_FastMC->GetYaxis()->SetTitleOffset(1.4);
   fhNuTauNCEventRate_FastMC->GetYaxis()->SetTitleOffset(1.4);
   fhNuTauBarNCEventRate_FastMC->GetYaxis()->SetTitleOffset(1.4);

   // save histograms to file
   ffilename = ffilename + "_" + detectorname;
     

   // put the location of the detector in the file
   TParameter<double> det_x("det_x",detx);
   TParameter<double> det_y("det_y",dety);
   TParameter<double> det_z("det_z",detz);
#ifdef DUNEPRISM_2D_HISTOS
   TParameter<double> det_height("det_height", 2*NearDetector_y_HalfWidth[ih2det]); // cm
#endif

   TParameter<double> potperfile("potperfile",potinfile);  // Added 20200706; This is the pot/file given by the user
   TParameter<double> total_pots("total_pots",all_pots);   // = fTotalPOT
   TParameter<int> n_files("nfiles",nfiles);   // number of files in list

   TTree *metaTree = new TTree("MetaTree","Detector Location, and PoT/file, # file info");
   metaTree->SetDirectory(0);
   metaTree->Branch("detx",&detx,"detx/D");
   metaTree->Branch("dety",&dety,"dety/D");
   metaTree->Branch("detz",&detz,"detz/D");
   Long64_t potperfile_l = (long) potinfile; 
   Long64_t totalpot = (long) all_pots;
   metaTree->Branch("potperfile",&potperfile_l,"potperfile/L");
   metaTree->Branch("totalpot",&totalpot,"totalpot/L");
   metaTree->Branch("nfiles",&nfiles,"nfiles/I");
   char detector_label[64]; snprintf(detector_label, sizeof(detector_label), "%s", makeDUNEPRISMhistos ? (which_nd_detector+"_center").c_str() : detectorname.c_str());
   double det_y_height = makeDUNEPRISMhistos ? 2*NearDetector_y_HalfWidth[ih2det] : -1.;   // cm, full height of the off-axis strips
   double det_x_width  = makeDUNEPRISMhistos ? x_bin_width_cm : -1.;                        // cm, strip width
   double det_area_m2  = makeDUNEPRISMhistos ? det_subArea_m2[ih2det] : pi;                 // m^2 used for the flux normalisation (pi = 1 m radius point detector)
   metaTree->Branch("detector_label", detector_label, "detector_label/C");
   metaTree->Branch("det_y_height", &det_y_height, "det_y_height/D");
   metaTree->Branch("det_x_width",  &det_x_width,  "det_x_width/D");
   metaTree->Branch("det_area_m2",  &det_area_m2,  "det_area_m2/D");
   metaTree->Fill();   

   // Save histograms to a root file
   //aggregateAllHistograms = false; fnameout = ffilename+"_allHistos.root";
   //makeDUNEPRISMhistos   = false; 
   std::string fnameout = ffilename+".root";
   if(!aggregateAllHistograms && !makeDUNEPRISMhistos){ 
   	std::cout<<std::endl<<"Writing "+fnameout<<std::endl;
   	TFile f(fnameout.c_str(),"recreate"); //   TFile f((ffilename+"_allHistos.root").c_str(),"recreate");
   	det_x.Write();
   	det_y.Write();
   	det_z.Write();
   	potperfile.Write();
   	n_files.Write();
   	total_pots.Write();
   	metaTree->Write();

	   fhNuMuFlux->Write();
	   fhNuMuBarFlux->Write();
	   fhNuEFlux->Write();
	   fhNuEBarFlux->Write();
	   fhNuTauFlux->Write();
	   fhNuTauBarFlux->Write();
	   fhNuMuCCEventRate->Write();
	   fhNuMuBarCCEventRate->Write();
	   fhNuECCEventRate->Write();
	   fhNuEBarCCEventRate->Write();
	   fhNuTauCCEventRate->Write();
	   fhNuTauBarCCEventRate->Write();
	   fhNuMuNCEventRate->Write();	
	   fhNuMuBarNCEventRate->Write();
	   fhNuENCEventRate->Write();
	   fhNuEBarNCEventRate->Write();
	   fhNuTauNCEventRate->Write();
	   fhNuTauBarNCEventRate->Write();
	   fhNuMuFluxOsc->Write();
	   fhNuMuBarFluxOsc->Write();
	   fhNuEFluxOsc->Write();
	   fhNuEBarFluxOsc->Write();
	   fhNuTauFluxOsc->Write();
	   fhNuTauBarFluxOsc->Write();
	   fhNuMuCCEventRateOsc->Write();
	   fhNuMuBarCCEventRateOsc->Write();
	   fhNuECCEventRateOsc->Write();
	   fhNuEBarCCEventRateOsc->Write();
	   fhNuTauCCEventRateOsc->Write();
	   fhNuTauBarCCEventRateOsc->Write();
	   fhNuMuNCEventRateOsc->Write();
	   fhNuMuBarNCEventRateOsc->Write();
	   fhNuENCEventRateOsc->Write();
	   fhNuEBarNCEventRateOsc->Write();
	   fhNuTauNCEventRateOsc->Write();
	   fhNuTauBarNCEventRateOsc->Write();  
     	f.Close();

     	TFile g((ffilename+"_fastmc.root").c_str(),"recreate");
     	det_x.Write();
     	det_y.Write();
     	det_z.Write();
     	potperfile.Write();
     	n_files.Write();
     	total_pots.Write();
    	metaTree->Write();
	   fhNuMuFlux_FastMC->Write();
	   fhNuMuBarFlux_FastMC->Write();
	   fhNuEFlux_FastMC->Write();
	   fhNuEBarFlux_FastMC->Write();
	   fhNuTauFlux_FastMC->Write();
	   fhNuTauBarFlux_FastMC->Write();
	   fhNuMuCCEventRate_FastMC->Write();
	   fhNuMuBarCCEventRate_FastMC->Write();
	   fhNuECCEventRate_FastMC->Write();
	   fhNuEBarCCEventRate_FastMC->Write();
	   fhNuTauCCEventRate_FastMC->Write();
	   fhNuTauBarCCEventRate_FastMC->Write();
	   fhNuMuNCEventRate_FastMC->Write();
	   fhNuMuBarNCEventRate_FastMC->Write();
	   fhNuENCEventRate_FastMC->Write();
	   fhNuEBarNCEventRate_FastMC->Write();
	   fhNuTauNCEventRate_FastMC->Write();
	   fhNuTauBarNCEventRate_FastMC->Write();

	   fhNuMuFluxOsc_FastMC->Write();
	   fhNuMuBarFluxOsc_FastMC->Write();
	   fhNuEFluxOsc_FastMC->Write();
	   fhNuEBarFluxOsc_FastMC->Write();
	   fhNuTauFluxOsc_FastMC->Write();
	   fhNuTauBarFluxOsc_FastMC->Write();
	   fhNuMuCCEventRateOsc_FastMC->Write();
	   fhNuMuBarCCEventRateOsc_FastMC->Write();
	   fhNuECCEventRateOsc_FastMC->Write();
	   fhNuEBarCCEventRateOsc_FastMC->Write();
	   fhNuTauCCEventRateOsc_FastMC->Write();
	   fhNuTauBarCCEventRateOsc_FastMC->Write();
	   fhNuMuNCEventRateOsc_FastMC->Write();
	   fhNuMuBarNCEventRateOsc_FastMC->Write();
	   fhNuENCEventRateOsc_FastMC->Write();
	   fhNuEBarNCEventRateOsc_FastMC->Write();
	   fhNuTauNCEventRateOsc_FastMC->Write();
	   fhNuTauBarNCEventRateOsc_FastMC->Write();

	   // Added globes histograms to fastmc file for safe keeping. When aggregating, the globes text file will be written out at merging stage.  20220108 -Pierce Weatherly
	   fhNuMuFlux_Globes->Write();   
	   fhNuMuBarFlux_Globes->Write();   
	   fhNuEFlux_Globes->Write();   
	   fhNuEBarFlux_Globes->Write();   
	   fhNuTauFlux_Globes->Write();   
	   fhNuTauBarFlux_Globes->Write();   

	   for(int ii=0; ii < 6*3*2; ii++) hfinemc_array[ii]->Write();
	   

	   if(doDiagnosticsPlots){
		h2_element_vs_isotope->Write();
		for(int ii=0; ii<4; ii++){
		  h2_production_location[ii]->Write();
		  h2_E_vs_xyzrho[ii]->Write();
		}

	   }
	g.Close();

       	// Write Globes files
     	ofstream myfile;
     	myfile.open((ffilename+"_globes_flux.txt").c_str());
     	for(int i = 0; i<globes_nbins; i++) {
     	  myfile<<fhNuMuFlux_Globes->GetBinCenter(i+1)<<" "<<
     	  fhNuEFlux_Globes->GetBinContent(i+1)<<" "<<
     	  fhNuMuFlux_Globes->GetBinContent(i+1)<<" "<<
     	  fhNuTauFlux_Globes->GetBinContent(i+1)<<" "<<
     	  fhNuEBarFlux_Globes->GetBinContent(i+1)<<" "<<
     	  fhNuMuBarFlux_Globes->GetBinContent(i+1)<<" "<<
     	  fhNuTauBarFlux_Globes->GetBinContent(i+1)<<" "<<std::endl;
	}// done dumping into globes file
	myfile.close();
   }// if(!makeDUNEPRISMhistos && !aggregateHistos)

#ifdef DUNEPRISM_2D_HISTOS
   if(makeDUNEPRISMhistos && !aggregateAllHistograms){	// nplotsets
     	  TFile *fPrism;
	  std::string fname_prism;
#  ifndef DO_ALL_DUNEPRISM_HISTS
	  if(ih2var<2) fname_prism = ffilename+"_"+which_nd_detector+"_"+which_dprism_plot_type+"_"+which_dprism_plot_varible+"_"+(isUnosc ? "Unosc" : "Osc")+".root";
	  else fname_prism =  ffilename+"_"+which_nd_detector+"_"+which_dprism_plot_varible+"_"+(isUnosc ? "Unosc" : "Osc")+".root";
#  else
	  fname_prism = ffilename+"_AllPrism.root";
#  endif

	  printf("\n Writing: %s\n",fname_prism.c_str());
	  fPrism = new TFile(fname_prism.c_str(), "recreate");

     	  det_x.Write();
     	  det_y.Write();
     	  det_z.Write();
   	  det_height.Write();
     	  potperfile.Write();
     	  n_files.Write();
     	  total_pots.Write();
    	  metaTree->Write();


#  ifndef DO_ALL_DUNEPRISM_HISTS // too much memory to do all, so if not defined...

	  for(int ip = 0; ip<nplotsets; ip++)  h2_DUNEPRISM_Flux[ip]->Write();  
	  for(int ii = 0; ii < nflavors; ii++) hfinemc_array[get_finemc_index(isUnosc ? 0:1 , ih2plt, ii)]->Write();

#  else // else do all the duneprism histos
      	  for(int iz = 0; iz < 9; iz++){
  	    for(int iflav = 0; iflav < 6; iflav++){
   		Ntype = pdg_pid[iflav];
   	    // unoscilated plots
    		ihist =     get_ihisto_index(Ntype, iz, false, 0);
    		h2_DUNEPRISM_Flux[ihist]->Write();
    		h2_DUNEPRISM_FluxVsNuProdTheta[ihist]->Write();
    		h2_DUNEPRISM_NuProductionLocation[ihist]->Write();
    		h2_DUNEPRISM_NuProductionTheta[ihist]->Write();
    		h2_DUNEPRISM_NuProductionLocVsTheta[ihist]->Write();
    		// CC
    		ihist =     get_ihisto_index(Ntype, iz, false, 1);
    		h2_DUNEPRISM_Flux[ihist]->Write();
    		h2_DUNEPRISM_FluxVsNuProdTheta[ihist]->Write();
    		// NC
    		ihist =     get_ihisto_index(Ntype, iz, false, 2);
    		h2_DUNEPRISM_Flux[ihist]->Write();
    		h2_DUNEPRISM_FluxVsNuProdTheta[ihist]->Write();    
   	    // oscilated plots
    		ihist =     get_ihisto_index(Ntype, iz, true, 0);
    		h2_DUNEPRISM_Flux[ihist]->Write();
    		h2_DUNEPRISM_FluxVsNuProdTheta[ihist]->Write();
    		h2_DUNEPRISM_NuProductionLocation[ihist]->Write();
    		h2_DUNEPRISM_NuProductionTheta[ihist]->Write();
    		h2_DUNEPRISM_NuProductionLocVsTheta[ihist]->Write();
    		// CC
    		ihist =     get_ihisto_index(Ntype, iz, true, 1);
    		h2_DUNEPRISM_Flux[ihist]->Write();
    		h2_DUNEPRISM_FluxVsNuProdTheta[ihist]->Write();
    		// NC
    		ihist =     get_ihisto_index(Ntype, iz, true, 2);
    		h2_DUNEPRISM_Flux[ihist]->Write();
    		h2_DUNEPRISM_FluxVsNuProdTheta[ihist]->Write();    
  	    } // flavor
      	  }// iz    	 
#  endif
	  fPrism->Close();
   }// if makeDUNEPRISMhistos and don't aggregate
#endif
   if(aggregateAllHistograms){
       	fnameout = ffilename+"_AllHistos.root";
       	std::cout<<"writing "+fnameout<<std::endl;
       	TFile fPrism(fnameout.c_str(),"recreate"); //   TFile f((ffilename+"_allHistos.root").c_str(),"recreate");
     	det_x.Write();
     	det_y.Write();
     	det_z.Write();
     	potperfile.Write();
     	n_files.Write();
     	total_pots.Write();
    	metaTree->Write();

	   fhNuMuFlux->Write();
	   fhNuMuBarFlux->Write();
	   fhNuEFlux->Write();
	   fhNuEBarFlux->Write();
	   fhNuTauFlux->Write();
	   fhNuTauBarFlux->Write();
	   fhNuMuCCEventRate->Write();
	   fhNuMuBarCCEventRate->Write();
	   fhNuECCEventRate->Write();
	   fhNuEBarCCEventRate->Write();
	   fhNuTauCCEventRate->Write();
	   fhNuTauBarCCEventRate->Write();
	   fhNuMuNCEventRate->Write();	
	   fhNuMuBarNCEventRate->Write();
	   fhNuENCEventRate->Write();
	   fhNuEBarNCEventRate->Write();
	   fhNuTauNCEventRate->Write();
	   fhNuTauBarNCEventRate->Write();
	   fhNuMuFluxOsc->Write();
	   fhNuMuBarFluxOsc->Write();
	   fhNuEFluxOsc->Write();
	   fhNuEBarFluxOsc->Write();
	   fhNuTauFluxOsc->Write();
	   fhNuTauBarFluxOsc->Write();
	   fhNuMuCCEventRateOsc->Write();
	   fhNuMuBarCCEventRateOsc->Write();
	   fhNuECCEventRateOsc->Write();
	   fhNuEBarCCEventRateOsc->Write();
	   fhNuTauCCEventRateOsc->Write();
	   fhNuTauBarCCEventRateOsc->Write();
	   fhNuMuNCEventRateOsc->Write();
	   fhNuMuBarNCEventRateOsc->Write();
	   fhNuENCEventRateOsc->Write();
	   fhNuEBarNCEventRateOsc->Write();
	   fhNuTauNCEventRateOsc->Write();
	   fhNuTauBarNCEventRateOsc->Write();  

	   fhNuMuFlux_FastMC->Write();
	   fhNuMuBarFlux_FastMC->Write();
	   fhNuEFlux_FastMC->Write();
	   fhNuEBarFlux_FastMC->Write();
	   fhNuTauFlux_FastMC->Write();
	   fhNuTauBarFlux_FastMC->Write();
	   fhNuMuCCEventRate_FastMC->Write();
	   fhNuMuBarCCEventRate_FastMC->Write();
	   fhNuECCEventRate_FastMC->Write();
	   fhNuEBarCCEventRate_FastMC->Write();
	   fhNuTauCCEventRate_FastMC->Write();
	   fhNuTauBarCCEventRate_FastMC->Write();
	   fhNuMuNCEventRate_FastMC->Write();
	   fhNuMuBarNCEventRate_FastMC->Write();
	   fhNuENCEventRate_FastMC->Write();
	   fhNuEBarNCEventRate_FastMC->Write();
	   fhNuTauNCEventRate_FastMC->Write();
	   fhNuTauBarNCEventRate_FastMC->Write();

	   fhNuMuFluxOsc_FastMC->Write();
	   fhNuMuBarFluxOsc_FastMC->Write();
	   fhNuEFluxOsc_FastMC->Write();
	   fhNuEBarFluxOsc_FastMC->Write();
	   fhNuTauFluxOsc_FastMC->Write();
	   fhNuTauBarFluxOsc_FastMC->Write();
	   fhNuMuCCEventRateOsc_FastMC->Write();
	   fhNuMuBarCCEventRateOsc_FastMC->Write();
	   fhNuECCEventRateOsc_FastMC->Write();
	   fhNuEBarCCEventRateOsc_FastMC->Write();
	   fhNuTauCCEventRateOsc_FastMC->Write();
	   fhNuTauBarCCEventRateOsc_FastMC->Write();
	   fhNuMuNCEventRateOsc_FastMC->Write();
	   fhNuMuBarNCEventRateOsc_FastMC->Write();
	   fhNuENCEventRateOsc_FastMC->Write();
	   fhNuEBarNCEventRateOsc_FastMC->Write();
	   fhNuTauNCEventRateOsc_FastMC->Write();
	   fhNuTauBarNCEventRateOsc_FastMC->Write();

	   // Added globes histograms to fastmc file for safe keeping. When aggregating, the globes text file will be written out at merging stage.  20220108 -Pierce Weatherly
	   fhNuMuFlux_Globes->Write();   
	   fhNuMuBarFlux_Globes->Write();   
	   fhNuEFlux_Globes->Write();   
	   fhNuEBarFlux_Globes->Write();   
	   fhNuTauFlux_Globes->Write();   
	   fhNuTauBarFlux_Globes->Write();   

           if(!makeDUNEPRISMhistos){
		for(int ii=0; ii < 6*3*2; ii++) hfinemc_array[ii]->Write();
	   }
	   if(doDiagnosticsPlots){
	   	h2_element_vs_isotope->Write();
		for(int ii=0; ii<4; ii++){
		  h2_production_location[ii]->Write();
		  h2_E_vs_xyzrho[ii]->Write();
		}
	   }
#ifdef DUNEPRISM_2D_HISTOS
     	   if(makeDUNEPRISMhistos){   

   	     det_height.Write();
#  ifndef DO_ALL_DUNEPRISM_HISTS

	     for(int ip = 0; ip<nplotsets; ip++)  h2_DUNEPRISM_Flux[ip]->Write();  

#  else
     	     for(int iz = 0; iz < 9; iz++){
  	       for(int iflav = 0; iflav < 6; iflav++){
   			Ntype = pdg_pid[iflav];
   	          // unoscilated plots
    			ihist =     get_ihisto_index(Ntype, iz, false, 0);
    			h2_DUNEPRISM_Flux[ihist]->Write();
    			h2_DUNEPRISM_FluxVsNuProdTheta[ihist]->Write();
    			h2_DUNEPRISM_NuProductionLocation[ihist]->Write();
    			h2_DUNEPRISM_NuProductionTheta[ihist]->Write();
    			h2_DUNEPRISM_NuProductionLocVsTheta[ihist]->Write();
    			// CC
    			ihist =     get_ihisto_index(Ntype, iz, false, 1);
    			h2_DUNEPRISM_Flux[ihist]->Write();
    			h2_DUNEPRISM_FluxVsNuProdTheta[ihist]->Write();
    			// NC
    			ihist =     get_ihisto_index(Ntype, iz, false, 2);
    			h2_DUNEPRISM_Flux[ihist]->Write();
    			h2_DUNEPRISM_FluxVsNuProdTheta[ihist]->Write();    
   	          // oscilated plots
    			ihist =     get_ihisto_index(Ntype, iz, true, 0);
    			h2_DUNEPRISM_Flux[ihist]->Write();
    			h2_DUNEPRISM_FluxVsNuProdTheta[ihist]->Write();
    			h2_DUNEPRISM_NuProductionLocation[ihist]->Write();
    			h2_DUNEPRISM_NuProductionTheta[ihist]->Write();
    			h2_DUNEPRISM_NuProductionLocVsTheta[ihist]->Write();
    			// CC
    			ihist =     get_ihisto_index(Ntype, iz, true, 1);
    			h2_DUNEPRISM_Flux[ihist]->Write();
    			h2_DUNEPRISM_FluxVsNuProdTheta[ihist]->Write();
    			// NC
    			ihist =     get_ihisto_index(Ntype, iz, true, 2);
    			h2_DUNEPRISM_Flux[ihist]->Write();
    			h2_DUNEPRISM_FluxVsNuProdTheta[ihist]->Write();    
  	       } // flavor
             }// iz    	 
#  endif //  DO_ALL_DUNEPRISM_HISTS
           }// end PRISM
#endif
	fPrism.Close();
   } // if agreagteAllHistograms

}// end loop code

//-------------------------------------------------------------------------------------
std::string eventRatesPrism::GetPOTAsString(const double dpot)
{

   std::stringstream potstrm;
   potstrm << scientific << dpot;

   string potstr = potstrm.str();

   //
   //get base
   //
   size_t baselength;
   if(potstr.find("e",0) != string::npos)
   {
      baselength = potstr.find("e",0);
   }
   else if(potstr.find("E",0) != string::npos)
   {
      baselength = potstr.find("E",0);
   }
   else
   {
      cout << "eventRatesPrism::GetPOTAsString - PROBLEM: pot is not in scientific notation" << endl;
      return "Problem";
   }
   
   string base = potstr.substr(0, baselength);

   //
   //get exp
   //
   size_t exppos;
   if(potstr.find("+",baselength) != string::npos)
   {
      exppos = potstr.find("+",baselength);
   }
   else if(potstr.find("-",baselength) != string::npos)
   {
      exppos = potstr.find("-",baselength);
   }
   else
   {
      cout << "eventRatesPrism::GetPOTAsString - PROBLEM: pot is not in scientific notation" << endl;
      return "Problem";
   }
   
   string exp = potstr.substr(exppos);


   //
   //modify base string if needed
   //
   string baseNumber = base;   

   size_t baseDecimalpos = base.find(".",0);
   if(baseDecimalpos != string::npos)
   {
      size_t baseNotZeropos = base.find_last_not_of("0", string::npos);
      if(baseNotZeropos != string::npos)
      {
         if(baseNotZeropos > baseDecimalpos)
         {
            baseNumber = base.substr(0,baseNotZeropos+1);
         }
         else
         {
            baseNumber = base.substr(0,baseDecimalpos+2);
         }

      }      
   }
   else
   {
      baseNumber = baseNumber + ".0";
   }

   //
   //modify exp string if needed
   //

   string expSign   = exp.substr(0, 1);
   string expNumber = exp.substr(1, string::npos);

   size_t expNotZeropos = expNumber.find_first_not_of("0",0);
   if(expNotZeropos != string::npos)
   {
      expNumber = expNumber.substr(expNotZeropos, string::npos);
   }



   string potfinalstr;

   //
   //put base and exp together
   //

   if(baseNumber.empty() && expNumber.empty())
   {
      cout << "eventRatesPrism::GetPOTAsString - PROBLEM: base number and exp number are both empty" << endl;
      return "Problem";
   }
   
   if(baseNumber == "1.0")
   {
      if(expSign == "-")
         potfinalstr = "10^{" + expSign + expNumber + "}";
      else
         potfinalstr = "10^{" + expNumber + "}";
   }
   else
   {
      if(expSign == "-")
         potfinalstr = baseNumber + "#times10^{" + expSign + expNumber + "}";
      else
         potfinalstr = baseNumber + "#times10^{" + expNumber + "}";
   }

   
   /*
   cout << "pot str = " << potstr << endl
        << " base = " << base << endl
        << " baseNumber = " << baseNumber << endl
        << " expSign = " << expSign << endl
        << " expNumber = " << expNumber << endl
        << " potfinalstr = " << potfinalstr << endl;
   */
   
   
  return potfinalstr;
}


//---------------------------------------------------------------------------------------------
void eventRatesPrism::SetTitles(TH1* h, const std::string &xtitle, const std::string &ytitle)
{
   if(!ytitle.empty())
   {
      h -> GetYaxis() -> SetTitle(ytitle.c_str());
      h -> GetYaxis() -> CenterTitle();
   }
   if(!xtitle.empty())
   {
      h -> GetXaxis() -> SetTitle(xtitle.c_str());
      h -> GetXaxis() -> CenterTitle();
   }
}

//---------------------------------------------------------------------------------------------
double eventRatesPrism::GetWeight(const std::vector<double> xdet,
			 double& nu_wght, 
			 double& nu_energy)
{

//   if(iread > 60000)
//      std::cout << "start iread = " << iread;

   //assumes units are GeV and cm
   // PDG 2024
   const double rdet    =    100.0; //in cm
   const double pimass  =    0.13957039; //0.13957; //in GeV
   const double kmass   =    0.493677; //0.49368;
   const double k0mass  =    0.497611; //0.49767;
   const double mumass  =    0.1056583755; //0.105658389;
   const double taumass =    1.77693; //1.77682;

   //these are geant codes not PDG
   int    nue     =  53;
   int    nuebar  =  52;
   int    numu    =  56;
   int    numubar =  55;
   int    nutau    =  59; // is this right?
   int    nutaubar =  58; // is this right?
   int    muplus  =  5;
   int    muminus =  6;
   if(isDk2nu) {
     nue = 12;
     nuebar = -12;
     numu = 14;
     numubar = -14;
     nutau = 16;
     nutaubar = -16;
     muplus  =  -13;
     muminus =  13;
   }

   // variables needed from the ntuple
   int m_ptype = -9999;
   double m_pdPx = -9999;
   double m_pdPy = -9999;
   double m_pdPz = -9999;
   double m_Vx = -9999;
   double m_Vy = -9999;
   double m_Vz = -9999;
   double m_ppdxdz = -9999;
   double m_ppdydz = -9999;
   double m_ppenergy = -9999;;
   double m_pppz = -9999;
   double m_muparpx = -9999;
   double m_muparpy = -9999;
   double m_muparpz = -9999;
   double m_mupare = -9999;
   int m_Ntype = -9999;
   double m_Necm = -9999;

   double m_parent_mass = -9999;
   if(isDk2nu) {
     m_ptype = dk2nu->decay.ptype;
     m_pdPx = dk2nu->decay.pdpx;
     m_pdPy = dk2nu->decay.pdpy;
     m_pdPz = dk2nu->decay.pdpz;
     m_Vx = dk2nu->decay.vx;
     m_Vy = dk2nu->decay.vy;
     m_Vz = dk2nu->decay.vz;
     m_ppdxdz = dk2nu->decay.ppdxdz;
     m_ppdydz = dk2nu->decay.ppdydz;
     m_ppenergy = dk2nu->decay.ppenergy;
     m_pppz = dk2nu->decay.pppz;
     m_muparpx = dk2nu->decay.muparpx;
     m_muparpy = dk2nu->decay.muparpy;
     m_muparpz = dk2nu->decay.muparpz;
     m_mupare = dk2nu->decay.mupare;
     m_Ntype = dk2nu->decay.ntype;
     m_Necm = dk2nu->decay.necm;

     if      (m_ptype == 211  || m_ptype == -211)  m_parent_mass = pimass;
     else if (m_ptype == 321 || m_ptype == -321) m_parent_mass = kmass;
     else if (m_ptype == 311 || m_ptype == 130 || m_ptype==310)  m_parent_mass = k0mass;
     else if (m_ptype == 13  || m_ptype == -13)  m_parent_mass = mumass;
     else {
       cout <<"eventRatesPrism::GetWeight - Wrong parent type!! "<< m_ptype << " = "
	    << m_ptype << " Decay code = " << Ndecay <<endl;
       
       return -999;
     }
   }
   else{
     m_ptype = ptype;
     if      (m_ptype == 8  || m_ptype == 9)  {
	 m_parent_mass = pimass;
       }
     else if (m_ptype == 11 || m_ptype == 12) m_parent_mass = kmass;
     else if (m_ptype == 10)                m_parent_mass = k0mass;
     else if (m_ptype == 5  || m_ptype == 6)  m_parent_mass = mumass;
     else {
       cout <<"eventRatesPrism::GetWeight - Wrong parent type!! "<< m_ptype << " = "
	    << m_ptype << " Decay code = " << Ndecay <<endl; 
       return -999;
     }
     m_pdPx = pdPx;
     m_pdPy = pdPy;
     m_pdPz = pdPz;
     m_Vx = Vx;
     m_Vy = Vy;
     m_Vz = Vz;
     m_ppdxdz = ppdxdz;
     m_ppdydz = ppdydz;
     m_ppenergy = ppenergy;
     m_pppz = pppz;
     m_muparpx = muparpx;
     m_muparpy = muparpy;
     m_muparpz = muparpz;
     m_mupare = mupare;
     m_Ntype = Ntype;
     m_Necm = Necm;

   }
   
   /*
   std::cout<<"ptype "<<m_ptype<<std::endl;
   std::cout<<"pdPx "<<m_pdPx<<std::endl;
   std::cout<<"pdPy "<<m_pdPy<<std::endl;
   std::cout<<"pdPz "<<m_pdPz<<std::endl;
   std::cout<<"Vx "<<m_Vx<<std::endl;
   std::cout<<"Vy "<<m_Vy<<std::endl;
   std::cout<<"Vz "<<m_Vz<<std::endl;
   std::cout<<"m_ppdxdz "<<m_ppdxdz<<std::endl;
   std::cout<<"m_ppdydz "<<m_ppdydz<<std::endl;
   std::cout<<"m_ppenergy "<<m_ppenergy<<std::endl;
   std::cout<<"m_pppz "<<m_pppz<<std::endl;
   std::cout<<"m_muparpx "<<m_muparpx<<std::endl;
   std::cout<<"m_muparpy "<<m_muparpy<<std::endl;
   std::cout<<"m_muparpz "<<m_muparpz<<std::endl;
   std::cout<<"m_mupare "<<m_mupare<<std::endl;
   std::cout<<"m_Ntype "<<m_Ntype<<std::endl;
   std::cout<<"parent mass "<<m_parent_mass<<std::endl;
   */
   
  // parent momentum
  double parentp_squared = (m_pdPx*m_pdPx) + (m_pdPy*m_pdPy) + (m_pdPz*m_pdPz);
  double parentp = sqrt(parentp_squared);	//	sqrt((m_pdPx*m_pdPx) + (m_pdPy*m_pdPy)+ (m_pdPz*m_pdPz));
  double parent_energy = sqrt(parentp_squared + m_parent_mass*m_parent_mass);   //	= sqrt(m_pdPx*m_pdPx + m_pdPy*m_pdPy + m_pdPz*m_pdPz + m_parent_mass*m_parent_mass);
  double gamma = parent_energy / m_parent_mass;
  double gamma_sqr = gamma*gamma;
  double beta_mag = sqrt((gamma_sqr-1.)/gamma_sqr);
  
  double enuzr = m_Necm;
  double disp_vect[3] = {xdet[0]-m_Vx, xdet[1]-m_Vy, xdet[2]-m_Vz}; 
  double rad;	// is the distance = mag of displacement vector for (detector_centroid -  decay_vertex)	
  rad = sqrt( pow(disp_vect[0],2) + pow(disp_vect[1],2) + pow(disp_vect[2],2) ); // = sqrt((xdet[0]-m_Vx)*(xdet[0]-m_Vx) +  (xdet[1]-m_Vy)*(xdet[1]-m_Vy) + (xdet[2]-m_Vz)*(xdet[2]-m_Vz));

  // dot product for displacement vector and the parent momentum.
  double costh_pardet = (m_pdPx*disp_vect[0] + m_pdPy*disp_vect[1] + m_pdPz*disp_vect[2])/(parentp*rad);	//(m_pdPx*(xdet[0]-m_Vx) + m_pdPy*(xdet[1]-m_Vy) + m_pdPz*(xdet[2]-m_Vz)) / (parentp*rad);
  // adjust for floating point errors.
  if (costh_pardet>1.) costh_pardet = 1.;
  else if (costh_pardet<-1.) costh_pardet = -1.;
  double theta_pardet = acos(costh_pardet);
  // energy momentum ratio? It's something Special Relativity
  double emrat = 1./(gamma*(1. - beta_mag * cos(theta_pardet)));
  
  nu_energy = emrat*enuzr;
  // solid angle for a detector of radius r at the surface of the sphere with radius dist: pi*r^2 / 4*pi*dist^2 
  double sangdet = (rdet*rdet /(rad*rad)/ 4.); // pi devides out here.

  nu_wght = sangdet * emrat * emrat;

  //done for all except polarized muon
  // in which case need to modify weight
  if (m_ptype==muplus || m_ptype==muminus)
  {
     //boost new neutrino to mu decay cm
     double beta[3];
     double p_nu[3]; //nu momentum
     beta[0]=m_pdPx / parent_energy;
     beta[1]=m_pdPy / parent_energy;
     beta[2]=m_pdPz / parent_energy;
     
     p_nu[0] = (xdet[0]- m_Vx) * nu_energy / rad;
     p_nu[1] = (xdet[1]- m_Vy) * nu_energy / rad;
     p_nu[2] = (xdet[2]- m_Vz) * nu_energy / rad;

     double partial = gamma*(beta[0]*p_nu[0]+
			     beta[1]*p_nu[1]+
			     beta[2]*p_nu[2]);
     partial = nu_energy-partial / (gamma+1.);
     double p_dcm_nu[4];
     for (int i=0;i<3;i++) p_dcm_nu[i]=p_nu[i]-beta[i]*gamma*partial;
     p_dcm_nu[3]=0.;
     for (int i=0;i<3;i++) p_dcm_nu[3]+=p_dcm_nu[i]*p_dcm_nu[i];
     p_dcm_nu[3]=sqrt(p_dcm_nu[3]);
     
     //boost parent of mu to mu production cm
     gamma=m_ppenergy / m_parent_mass;
     beta[0] = m_ppdxdz * m_pppz / m_ppenergy;
     beta[1] = m_ppdydz * m_pppz / m_ppenergy;
     beta[2] =                  m_pppz / m_ppenergy;
     partial = gamma*(beta[0]*m_muparpx+
		      beta[1]*m_muparpy+
		      beta[2]*m_muparpz);
     partial = m_mupare - partial / (gamma+1.);
     double p_pcm_mp[4];
     p_pcm_mp[0]=m_muparpx-beta[0]*gamma*partial;
     p_pcm_mp[1]=m_muparpy-beta[1]*gamma*partial;
     p_pcm_mp[2]=m_muparpz-beta[2]*gamma*partial;
     p_pcm_mp[3]=0.;
     for (int i=0;i<3;i++) p_pcm_mp[3]+=p_pcm_mp[i]*p_pcm_mp[i];
     p_pcm_mp[3]=sqrt(p_pcm_mp[3]);
     
     double wt_ratio = 1.;
     //have to check p_pcm_mp
     //it can be 0 if mupar..=0. (I guess muons created in target??)
     if (p_pcm_mp[3] != 0. ) {
	//calc new decay angle w.r.t. (anti)spin direction
	double costh = (p_dcm_nu[0]*p_pcm_mp[0]+ 
			p_dcm_nu[1]*p_pcm_mp[1]+ 
			p_dcm_nu[2]*p_pcm_mp[2])/(p_dcm_nu[3]*p_pcm_mp[3]);
	
	if (costh>1.) costh = 1.;
	else if (costh<-1.) costh = -1.;
	
	//calc relative weight due to angle difference
	if (m_Ntype == nue || m_Ntype == nuebar)
	{
	   wt_ratio = 1.-costh;
	}
	else if (m_Ntype == numu || m_Ntype == numubar) 
	{
	   double xnu = 2.* enuzr / mumass;
	   wt_ratio = ( (3.-2.*xnu) - (1.-2.*xnu)*costh ) / (3.-2.*xnu);
	}
	else if (m_Ntype == nutau || m_Ntype == nutaubar) 
	{
	   double xnu = 2.* enuzr / taumass;
	   wt_ratio = ( (3.-2.*xnu) - (1.-2.*xnu)*costh ) / (3.-2.*xnu);
	   std::cout << "calculating weight for tau neutrino; this may not be correct" << std::endl;
	}
	else 
	{
	   std::cout << "eventRatesPrism:: Bad neutrino type = " << m_Ntype << std::endl;
	}
     }
     nu_wght *= wt_ratio;
  }
  
//   if(iread > 60000)
//      std::cout << " end iread = " << iread << std::endl;

  return nu_wght;
}


///-------------------------------------------------------------------------------------------------
///-------------------------------------------------------------------------------------------------
///-------------------------------------------------------------------------------------------------
//	GetWeightNDOffAxis
//	  --  Event Rates for DUNEPRISM, SAND components of the ND complex for off-axis x-bins.
//		Changes the calculation of the solid angle from the solid angle of a detector (radius 1-m circle) 
//		centered at xyz to the solid angle of a rectangular-pyrimad w/base centered relative to each of 
//		the off-axis x-bins. 
//		  
//
///-------------------------------------------------------------------------------------------------
///-------------------------------------------------------------------------------------------------
///-------------------------------------------------------------------------------------------------
double eventRatesPrism::GetWeightNDOffAxis(const std::vector<double> xdet, double& nu_wght, double& nu_energy, double& open_angle_xz_deg, double y_half_height, double x_bin_width){
//   if(iread > 60000)
//      std::cout << "start iread = " << iread;

   //assumes units are GeV and cm
   // PDG 2024
   //const double rdet    =    100.0; //in cm //not used here for solid angle calculation
   const double pimass  =    0.13957039; //0.13957; //in GeV
   const double kmass   =    0.493677; //0.49368;
   const double k0mass  =    0.497611; //0.49767;
   const double mumass  =    0.1056583755; //0.105658389;
   const double taumass =    1.77693; //1.77682;

   double y_window =    y_half_height*2; // in cm

   //these are geant codes not PDG
   int    nue     =  53;
   int    nuebar  =  52;
   int    numu    =  56;
   int    numubar =  55;
   int    nutau    =  59; // is this right?
   int    nutaubar =  58; // is this right?
   int    muplus  =  5;
   int    muminus =  6;
   if(isDk2nu) {
     nue = 12;
     nuebar = -12;
     numu = 14;
     numubar = -14;
     nutau = 16;
     nutaubar = -16;
     muplus  =  -13;
     muminus =  13;
   }

   // variables needed from the ntuple
   int m_ptype = -9999;
   double m_pdPx = -9999;
   double m_pdPy = -9999;
   double m_pdPz = -9999;
   double m_Vx = -9999;
   double m_Vy = -9999;
   double m_Vz = -9999;
   double m_ppdxdz = -9999;
   double m_ppdydz = -9999;
   double m_ppenergy = -9999;;
   double m_pppz = -9999;
   double m_muparpx = -9999;
   double m_muparpy = -9999;
   double m_muparpz = -9999;
   double m_mupare = -9999;
   int m_Ntype = -9999;
   double m_Necm = -9999;


   double m_parent_mass = -9999;
   if(isDk2nu) {
     m_ptype = dk2nu->decay.ptype;
     m_pdPx = dk2nu->decay.pdpx;
     m_pdPy = dk2nu->decay.pdpy;
     m_pdPz = dk2nu->decay.pdpz;
     m_Vx = dk2nu->decay.vx;
     m_Vy = dk2nu->decay.vy;
     m_Vz = dk2nu->decay.vz;
     m_ppdxdz = dk2nu->decay.ppdxdz;
     m_ppdydz = dk2nu->decay.ppdydz;
     m_ppenergy = dk2nu->decay.ppenergy;
     m_pppz = dk2nu->decay.pppz;
     m_muparpx = dk2nu->decay.muparpx;
     m_muparpy = dk2nu->decay.muparpy;
     m_muparpz = dk2nu->decay.muparpz;
     m_mupare = dk2nu->decay.mupare;
     m_Ntype = dk2nu->decay.ntype;
     m_Necm = dk2nu->decay.necm;

     if      (m_ptype == 211  || m_ptype == -211)  m_parent_mass = pimass;
     else if (m_ptype == 321 || m_ptype == -321) m_parent_mass = kmass;
     else if (m_ptype == 311 || m_ptype == 130 || m_ptype==310)  m_parent_mass = k0mass;
     else if (m_ptype == 13  || m_ptype == -13)  m_parent_mass = mumass;
     else {
       cout <<"eventRatesPrism::GetWeight - Wrong parent type!! "<< m_ptype << " = "
	    << m_ptype << " Decay code = " << Ndecay <<endl;
       
       return -999;
     }
   }
   else{
     m_ptype = ptype;
     if      (m_ptype == 8  || m_ptype == 9)  {
	 m_parent_mass = pimass;
       }
     else if (m_ptype == 11 || m_ptype == 12) m_parent_mass = kmass;
     else if (m_ptype == 10)                m_parent_mass = k0mass;
     else if (m_ptype == 5  || m_ptype == 6)  m_parent_mass = mumass;
     else {
       cout <<"eventRatesPrism::GetWeight - Wrong parent type!! "<< m_ptype << " = "
	    << m_ptype << " Decay code = " << Ndecay <<endl; 
       return -999;
     }
     m_pdPx = pdPx;
     m_pdPy = pdPy;
     m_pdPz = pdPz;
     m_Vx = Vx;
     m_Vy = Vy;
     m_Vz = Vz;
     m_ppdxdz = ppdxdz;
     m_ppdydz = ppdydz;
     m_ppenergy = ppenergy;
     m_pppz = pppz;
     m_muparpx = muparpx;
     m_muparpy = muparpy;
     m_muparpz = muparpz;
     m_mupare = mupare;
     m_Ntype = Ntype;
     m_Necm = Necm;

   }

   
   /*
   std::cout<<"ptype "<<m_ptype<<std::endl;
   std::cout<<"pdPx "<<m_pdPx<<std::endl;
   std::cout<<"pdPy "<<m_pdPy<<std::endl;
   std::cout<<"pdPz "<<m_pdPz<<std::endl;
   std::cout<<"Vx "<<m_Vx<<std::endl;
   std::cout<<"Vy "<<m_Vy<<std::endl;
   std::cout<<"Vz "<<m_Vz<<std::endl;
   std::cout<<"m_ppdxdz "<<m_ppdxdz<<std::endl;
   std::cout<<"m_ppdydz "<<m_ppdydz<<std::endl;
   std::cout<<"m_ppenergy "<<m_ppenergy<<std::endl;
   std::cout<<"m_pppz "<<m_pppz<<std::endl;
   std::cout<<"m_muparpx "<<m_muparpx<<std::endl;
   std::cout<<"m_muparpy "<<m_muparpy<<std::endl;
   std::cout<<"m_muparpz "<<m_muparpz<<std::endl;
   std::cout<<"m_mupare "<<m_mupare<<std::endl;
   std::cout<<"m_Ntype "<<m_Ntype<<std::endl;
   std::cout<<"parent mass "<<m_parent_mass<<std::endl;
   */
   
  // parent momentum
  double parentp_squared = (m_pdPx*m_pdPx) + (m_pdPy*m_pdPy) + (m_pdPz*m_pdPz);
  double parentp = sqrt(parentp_squared);	//	sqrt((m_pdPx*m_pdPx) + (m_pdPy*m_pdPy)+ (m_pdPz*m_pdPz));
  double parent_energy = sqrt(parentp_squared + m_parent_mass*m_parent_mass);   //	= sqrt(m_pdPx*m_pdPx + m_pdPy*m_pdPy + m_pdPz*m_pdPz + m_parent_mass*m_parent_mass);
  double gamma = parent_energy / m_parent_mass;
  double gamma_sqr = gamma*gamma;
  double beta_mag = sqrt((gamma_sqr-1.)/gamma_sqr);
  double enuzr = m_Necm;
  double disp_vect[3] = {xdet[0]-m_Vx, xdet[1]-m_Vy, xdet[2]-m_Vz}; 
  double rad;	// is the distance = mag of displacement vector for (detector_centroid -  decay_vertex)	
  rad = sqrt( pow(disp_vect[0],2) + pow(disp_vect[1],2) + pow(disp_vect[2],2) ); // = sqrt((xdet[0]-m_Vx)*(xdet[0]-m_Vx) +  (xdet[1]-m_Vy)*(xdet[1]-m_Vy) + (xdet[2]-m_Vz)*(xdet[2]-m_Vz));

  // dot product for displacement vector and the parent momentum.
  double costh_pardet = (m_pdPx*disp_vect[0] + m_pdPy*disp_vect[1] + m_pdPz*disp_vect[2])/(parentp*rad);	//(m_pdPx*(xdet[0]-m_Vx) + m_pdPy*(xdet[1]-m_Vy) + m_pdPz*(xdet[2]-m_Vz)) / (parentp*rad);
  // adjust for floating point errors.
  if (costh_pardet>1.) costh_pardet = 1.;
  else if (costh_pardet<-1.) costh_pardet = -1.;
  // double theta_pardet = acos(costh_pardet); // Why do this? It's never used again...
  // energy momentum ratio? It's something Special Relativity
  double emrat = 1./(gamma*(1. - beta_mag * costh_pardet));	//  double emrat = 1./(gamma*(1. - beta_mag * cos(theta_pardet)));
  
  nu_energy = emrat*enuzr;

  // The weight and momentum vector saved in nuray is the weight here at a given detector location. The 3-momentum vector is just: p3 = nu_energy*(xyzDet - xyzDk).Unit() in the src/LBNEAnalysis.cc code
  

  // https://en.wikipedia.org/wiki/Solid_angle#Pyramid  
  // This is an approximation, as this assumes the peak is at the center of the sphere, the normal of the face & sphere line up
  //   Need to rotate the surface eventually to be co-planer with x-y, which will make solid angle smaller at larger off-axis bins 
  //double omega_atan_arg = (y_window * x_bin_width) / sqrt(4*rad*rad + x_bin_width*x_bin_width + y_window*y_window) / (4*rad); //   double omega = 4.*atan(omega_atan_arg);
  //	OLD:  solid angle for a detector of radius r at the surface of the sphere with radius dist: pi*r^2 / 4*pi*dist^2 
  //double sangdet = 4.*atan(omega_atan_arg);	//	(rdet*rdet /(rad*rad)/ 4.); // pi divides out here.
  double omega_atan_arg = (y_window * x_bin_width) / sqrt(4*rad*rad + x_bin_width*x_bin_width + y_window*y_window) / (2*rad);
  double sangdet = 4.*atan(omega_atan_arg) / (4.*pi);

  nu_wght = sangdet * emrat * emrat;

  // The weight and momentum vector saved in nuray is the weight here at a given detector location. The 3-momentum vector is just: p3 = nu_energy*(xyzDet - xyzDk).Unit() in the src/LBNEAnalysis.cc code
  double p_nu[3]; //nu momentum    // nuray variables: neutrino 3-vector momentum: nu_energy*(xyzDet - xyzDk).Unit()
  for(int kk=0; kk<3; kk++) p_nu[kk] = disp_vect[kk] * nu_energy / rad;     // same as nuray,	p_nu[0] = (xdet[0]- m_Vx) * nu_energy / rad;     p_nu[1] = (xdet[1]- m_Vy) * nu_energy / rad;     p_nu[2] = (xdet[2]- m_Vz) * nu_energy / rad;
  open_angle_xz_deg = atan2(p_nu[0],p_nu[2])*180/pi; // atan2(opposite, adjacent) e [-pi, pi] in rad

  //done for all except polarized muon
  // in which case need to modify weight
  if (m_ptype==muplus || m_ptype==muminus)
  {
     //boost new neutrino to mu decay cm
     double beta[3];
     beta[0] = m_pdPx / parent_energy;
     beta[1] = m_pdPy / parent_energy;
     beta[2] = m_pdPz / parent_energy;
    
     //double p_nu[3]; //nu momentum    // nuray variables: neutrino 3-vector momentum: nu_energy*(xyzDet - xyzDk).Unit()
     //for(int kk=0; kk<3; kk++) p_nu[kk] = disp_vect[kk] * nu_energy / rad;     // same as nuray,	p_nu[0] = (xdet[0]- m_Vx) * nu_energy / rad;     p_nu[1] = (xdet[1]- m_Vy) * nu_energy / rad;     p_nu[2] = (xdet[2]- m_Vz) * nu_energy / rad;   

     double partial = gamma*(beta[0]*p_nu[0]+ beta[1]*p_nu[1]+ beta[2]*p_nu[2]);
     partial = nu_energy-partial / (gamma+1.);
     double p_dcm_nu[4];  // momentum of daughter CoM for nu? 4th element is the magnitude of the vector
     for (int i=0;i<3;i++) p_dcm_nu[i]=p_nu[i]-beta[i]*gamma*partial;
     p_dcm_nu[3]=0.;
     for (int i=0;i<3;i++) p_dcm_nu[3]+=p_dcm_nu[i]*p_dcm_nu[i];
     p_dcm_nu[3]=sqrt(p_dcm_nu[3]);
     
     //boost parent of mu to mu production cm
     gamma=m_ppenergy / m_parent_mass;
     beta[0] = m_ppdxdz * m_pppz / m_ppenergy;
     beta[1] = m_ppdydz * m_pppz / m_ppenergy;
     beta[2] =                  m_pppz / m_ppenergy;
     partial = gamma*(beta[0]*m_muparpx+
		      beta[1]*m_muparpy+
		      beta[2]*m_muparpz);
     partial = m_mupare - partial / (gamma+1.);
     double p_pcm_mp[4];
     p_pcm_mp[0]=m_muparpx-beta[0]*gamma*partial;
     p_pcm_mp[1]=m_muparpy-beta[1]*gamma*partial;
     p_pcm_mp[2]=m_muparpz-beta[2]*gamma*partial;
     p_pcm_mp[3]=0.;
     for (int i=0;i<3;i++) p_pcm_mp[3]+=p_pcm_mp[i]*p_pcm_mp[i];
     p_pcm_mp[3]=sqrt(p_pcm_mp[3]);
     
     double wt_ratio = 1.;
     //have to check p_pcm_mp
     //it can be 0 if mupar..=0. (I guess muons created in target??)
     if (p_pcm_mp[3] != 0. ) {
	//calc new decay angle w.r.t. (anti)spin direction
	double costh = (p_dcm_nu[0]*p_pcm_mp[0]+ 
			p_dcm_nu[1]*p_pcm_mp[1]+ 
			p_dcm_nu[2]*p_pcm_mp[2])/(p_dcm_nu[3]*p_pcm_mp[3]);
	
	if (costh>1.) costh = 1.;
	else if (costh<-1.) costh = -1.;
	
	//calc relative weight due to angle difference
	if (m_Ntype == nue || m_Ntype == nuebar)
	{
	   wt_ratio = 1.-costh;
	}
	else if (m_Ntype == numu || m_Ntype == numubar) 
	{
	   double xnu = 2.* enuzr / mumass;
	   wt_ratio = ( (3.-2.*xnu) - (1.-2.*xnu)*costh ) / (3.-2.*xnu);
	}
	else if (m_Ntype == nutau || m_Ntype == nutaubar) 
	{
	   double xnu = 2.* enuzr / taumass;
	   wt_ratio = ( (3.-2.*xnu) - (1.-2.*xnu)*costh ) / (3.-2.*xnu);
	   std::cout << "calculating weight for tau neutrino; this may not be correct" << std::endl;
	}
	else 
	{
	   std::cout << "eventRatesPrism:: Bad neutrino type = " << m_Ntype << std::endl;
	}
     }
     nu_wght *= wt_ratio;
  }
  
//   if(iread > 60000)
//      std::cout << " end iread = " << iread << std::endl;

  return nu_wght;
} // end GetWeightNDOffAxis
///-------------------------------------------------------------------------------------------------
///-------------------------------------------------------------------------------------------------
///-------------------------------------------------------------------------------------------------


double eventRatesPrism::GetXSec( int nu_type, // changed nu_type from double to int 20220105 -Pierce Weatherly
			    double nu_energy, 
			    std::string current)

{

  if( current != "NC" && current != "CC") {
    cout <<" eventRatesPrism::GetXSec: Current other than NC or CC specified... I don't know what to do." << endl;
    return -999;
  }

  int file_index=0;  // Update in case of using pdg pid  -Pierce Weatherly 20220104
  if (nu_type == 52 || nu_type == -12) file_index = 0; // nuebar
  if (nu_type == 53 || nu_type ==  12) file_index = 1; // nue
  if (nu_type == 55 || nu_type == -14) file_index = 2; // numubar
  if (nu_type == 56 || nu_type ==  14) file_index = 3; // numu
  if (nu_type == 58 || nu_type == -16) file_index = 4; // nutaubar
  if (nu_type == 59 || nu_type ==  16) file_index = 5; // nutau

  int current_index = 0;
  if( current == "NC")
    current_index = 1;

  // calculate cross section
  double thexsec = 0.;

  // scale factor
  double scale_factor = 6.0221e-10; //6.026e-10;
  //      xseccc = xseccc * 4.09e9
  //     10**-38 cm2 * 10**6 kg/kton * 3.8e20 POT/year *1iron/56/1.66e-27kg
  //     * 10**-4 m2/cm2 = 4.09e9 conversion factor
  //     since table was 26*sigma(nu-proton) + 30*sigma(nu-neutron)
  //     
  //     10**-38 cm2 * 10**6 kg/kton *1iron/56/1.66e-27kg
  //     * 10**-4 m2/cm2 = 1.076e-11 conversion factor
  //	
  //     10**-38 cm2 * 10**6 kg/kton * 1 nucleon / 1.66e-27 kg
  //     * 10**-4 m2/cm2 = 6.026e-10

  // if energy is higher than any available xsection point
  // return xsection of highest available energy point
  if ( nu_energy > f_e_arr[fnlines-1][file_index][current_index] ) {
    thexsec = f_xsec_arr[fnlines-1][file_index][current_index]*f_e_arr[fnlines-1][file_index][current_index]*scale_factor;
  }
  // if energy is lower than any available xsection point
  // return xsection of lowest available energy poitn  
  else if ( nu_energy < f_e_arr[0][file_index][current_index] ) {
    thexsec = f_xsec_arr[0][file_index][current_index]*f_e_arr[0][file_index][current_index]*scale_factor;
  }
  else {
    // if not, find the xsections for energy values immendiately above and 
    // below the requested energy
    int energy_index = 0;
    //for(int i = 0; i< fnlines-1; i++) {
      //if( nu_energy > f_e_arr[i][file_index][current_index] && 
        //nu_energy < f_e_arr[i+1][file_index][current_index]) {
          //energy_index = i;
          //break;
        //}
      //}
    { // binary search for the table interval e[lo] <= nu_energy < e[lo+1]  (the table is sorted; replaces the 1000-step linear scan)
      int lo = 0, hi = fnlines-1;
      while(hi - lo > 1){ int mid = (lo + hi)/2; if( nu_energy >= f_e_arr[mid][file_index][current_index] ) lo = mid; else hi = mid; }
      energy_index = lo;
    }

    double sig1 = f_xsec_arr[energy_index][file_index][current_index];
    double sig2 = f_xsec_arr[energy_index+1][file_index][current_index];


    thexsec = sig1 + ((sig2 - sig1)/(f_e_arr[energy_index+1][file_index][current_index]-f_e_arr[energy_index][file_index][current_index]))*(nu_energy - f_e_arr[energy_index][file_index][current_index]);
    thexsec = thexsec * nu_energy;

    thexsec = thexsec * scale_factor;
  }

  return thexsec;
}  


void eventRatesPrism::ReadXSecsFromFiles() {

  fnbins = 1500;
  
  std::string base = getenv("G4LBNEWORKDIR");
  base = base + "/ProductionScripts/data/argon_genie2.8.4/";
   
  for(int current = 1; current <= 2; current++) {

  string charge = "cc";

  if ( current == 2 ) {
      charge = "nc";
    }

    const int narr=6;
    string suffix[narr];
    if (current == 1) {
      suffix[0] = "_nuebar.dat";
      suffix[1] = "_nue.dat";
      suffix[2] = "_numubar.dat";
      suffix[3] = "_numu.dat";
      suffix[4] = "_nutaubar.dat";
      suffix[5] = "_nutau.dat";
    } else if (current==2) {
      suffix[0] = "_nuebar.dat";
      suffix[1] = "_nue.dat";
      suffix[2] = "_numubar.dat";
      suffix[3] = "_numu.dat";
      suffix[4] = "_nutaubar.dat";
      suffix[5] = "_nutau.dat";
    }
  
    string filename[narr];
    for (int flavor=0; flavor<narr; flavor++) {
      filename[flavor] = "xsec_"+charge+suffix[flavor];
      string tmpfilename = base + filename[flavor];
      
      fdat_file[flavor].open(tmpfilename.c_str());
      if (fdat_file[flavor].fail()) {
	cout << " File not found: " << filename[flavor] << endl;
	//assert(0);
      }
      else {
	cout << " Opened "<<filename[flavor] << "."<<endl;
      }
      double row[2];
      fnlines = 0;
      
      while ( fdat_file[flavor] >> row[0] >> row[1] ) {
	
	if (fnlines >= fnbins) {
	  cout << " length of data file exceed array size. Fix me. " << filename << endl;
	  assert(0);
	}

	f_e_arr[fnlines][flavor][current-1] = row[0];
	f_xsec_arr[fnlines][flavor][current-1] = row[1];
	fnlines++;
      }
      fdat_file[flavor].close();
    }
  }
  std::cout<<"finished reading cross section files"<<std::endl;
}
 
double eventRatesPrism::GetOscillatedNeutrinoType(double E) {

  
  int flavbefore = 0;  
  const int    nue     =  53;
  const int    nuebar  =  52;
  const int    numu    =  56;
  const int    numubar =  55;
  const int    nutau    =  59; 
  const int    nutaubar =  58;
  //if(isDk2nu)
  //  Ntype = dk2nu->decay.ntype;
  //else if (Ntype == nuebar) flavbefore = -12;
  if(isDk2nu) {
    Ntype = dk2nu->decay.ntype;
    flavbefore = Ntype;
    if(abs(flavbefore) != 12 && abs(flavbefore) != 14 && abs(flavbefore) != 16) {
      std::cout<<"WARNING: unrecognized neutrino type: "<<Ntype<<std::endl;
      flavbefore = 0;
    }
  }
  else if (Ntype == nuebar) flavbefore = -12;
  else if (Ntype == numubar) flavbefore = -14;
  else if (Ntype == nutaubar) flavbefore = -16;
  else if (Ntype == nue) flavbefore = 12;
  else if (Ntype == numu) flavbefore = 14;
  else if (Ntype == nutau) flavbefore = 16;
  else {
    std::cout<<"WARNING: unrecognized neutrino type: "<<Ntype<<std::endl;
  }

  osc::OscCalculator calculator;
  calculator.SetRho(2.8); // from LBNE Snowmass Document
  calculator.SetL(sqrt(detx*detx+dety*dety+detz*detz)/100/1000); // cm to km
  calculator.SetDmsq21(7.50e-5); // PDG 2013
  calculator.SetDmsq32(0.00232); // PDG 2013 
  calculator.SetTh12(0.591); // PDG 2013
  calculator.SetTh13(.16); // PDG 2013
  calculator.SetTh23(0.785); // Maximal
  calculator.SetdCP(0);

  double P_e = 0;
  double P_t = 0;
  //  double P_m = 0; //no need to calculates since assuming probability is 1-(P_e+P_t)
  
  if(flavbefore<0) {
    P_e = calculator.P(flavbefore, -12, E);
    //P_m = calculator.P(flavbefore, -14, E);
    P_t = calculator.P(flavbefore, -16, E);
  }
  else {
    P_e = calculator.P(flavbefore, 12, E);
    //P_m = calculator.P(flavbefore, 14, E);
    P_t = calculator.P(flavbefore, 16, E);
  }
  
  // throw a random number to determine which neutrino is produced     
  double random_number = rand3->Rndm();
  
  int ntype_oscillated;
  if(flavbefore <0) {
    if(random_number < P_e)
      ntype_oscillated = nuebar;
    else if(random_number < P_e + P_t)
      ntype_oscillated = nutaubar;
    else
      ntype_oscillated = numubar;
  }
  else {
    if(random_number < P_e)
      ntype_oscillated = nue;
    else if(random_number < P_e + P_t)
      ntype_oscillated = nutau;
    else
      ntype_oscillated = numu;
  }
  
  return ntype_oscillated;

}


int eventRatesPrism::get_flavor_index(int nutype) {
	if(nutype == 56 || nutype ==  14) return 0;	// numu
	if(nutype == 55 || nutype == -14) return 1;	// numubar
	if(nutype == 53 || nutype ==  12)	return 2;	// nue
	if(nutype == 52 || nutype == -12)	return 3;	// nuebar
	if(nutype == 59 || nutype ==  16)	return 4;	// nutau
	if(nutype == 58 || nutype == -16) return 5;	// nutaubar
	return -1;
}

int eventRatesPrism::get_finemc_index(int i_unosc, int iplt, int iflav){
  	return iflav + 6*(iplt + 3*i_unosc);
}

int eventRatesPrism::get_ihisto_index(int nutype, int idet, int iwin, bool is_osc, int iplot){
//int eventRatesPrism::get_ihisto_index(int Ntype, int iz, bool is_osc, int iplot){
	//ihist =	get_ihisto_index(Ntype, iz, is_osc, iplot); // iplot*(3*2*6*3)+ idet*(2*6*3) + iosc*(6*3) + iwin*6 + iflav = iflav + 6*(iwin + 3*(iosc + 2*(idet + 3*iplot) ) );
	int iflav_max 	= 4; // numu, numubar, nue, nuebar, nutau, nutaubar
#ifdef DUNEPRISM_NUTAU_PLOTS
	iflav_max = 6;
#endif
	iflav_max = nflavors;
	int idet_max 	= 3; // LAr, GAr, SAND
	idet_max = ndets;
	int iosc_max 	= 2; // oscillation or non-oscillation plot
	iosc_max = nosc;
	//int iplot_max 	= 3; // flux (or other), CCeventRate, NCeventRate
	//iplot_max = nplots;
	int iwin_max 	= 3; // fore, center, aft (from upstream to downstream)
	iwin_max = nwindows;

	int iflav = get_flavor_index(nutype);
        int iosc = is_osc ? 1 : 0;
	if(nosc==1) iosc = 0;

	//int idet, iwin; //iz is 0-8 for the 9 flux window z-locations, so fore, center, aft of LAr, GAr, SAND
	//idet = (int) floor(iz/iwin_max);
	//iwin = iz % iwin_max;
	return iflav + iflav_max*(iwin + iwin_max*(iosc + iosc_max*(idet + idet_max*iplot) ) );
}


int eventRatesPrism::get_plot_variable_index(std::string str){
	if(str == "vsOffAxisX") return 0;  // E vs off-axis X
	if(str == "vsTheta") return 1; // E vs off-axis theta in the zx-plane from the neutrino production point
	if(str == "prod_zloc") return 2; // production z-location vs off-axis X
	if(str == "prod_theta") return 3; // production theta vs off-axis x
	if(str == "prod_zloc_vs_theta") return 4; // production z-location vs production theta
	return 0; // default to just the spectra
}
	
std::string eventRatesPrism::get_plot_variable_string(int ipvi){
	if(ipvi == 0) return "vsOffAxisX";
	if(ipvi == 1) return "vsTheta";
	if(ipvi == 2) return "prod_zloc";
	if(ipvi == 3) return "prod_theta";
	if(ipvi == 4) return "prod_zloc_vs_theta";
	return "vsOffAxisX";
}

int eventRatesPrism::h2_fill_var_iswitch(int iplot, int ivariable){
        if(iplot == 0 && ivariable == 0) return 0;      // flux vs x
        if(iplot == 0 && ivariable == 1) return 1;      // flux vs theta_xz
        if(iplot == 0 && ivariable == 2) return 2;      // prod_zloc
        if(iplot == 0 && ivariable == 3) return 3;      // prod_theta
        if(iplot == 0 && ivariable == 4) return 4;      // prod_zloc_vs_theta

        if(iplot == 0 && ivariable == 5) return 9;      // prod_xloc
        if(iplot == 0 && ivariable == 6) return 10;     // prod_yloc
        if(iplot == 0 && ivariable == 7) return 11;     // prod_rholoc

        if(iplot == 1 && ivariable == 0) return 5;      // cceventrate vs x
        if(iplot == 1 && ivariable == 1) return 6;      // cceventrate vs theta_zx

        if(iplot == 2 && ivariable == 0) return 7;      // cceventrate vs x
        if(iplot == 2 && ivariable == 1) return 8;      // cceventrate vs theta_zx

    return 0;
}// h2_fill_var_iswitch