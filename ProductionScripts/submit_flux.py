##################################################
##
## submit_flux.py
##
## Laura Fields
## Aug 2012
##
## Submits g4lbne flux jobs using macro, input, number of
## protons, number of jobs and output directory
## specified by user
##
### Need to put in cross check for ppfx, make sure all structs are written to Dk2Nu Ttree  -Pierce Weatherly
##
## 20200513: T Rehak) Add in mu alcove histogramming makeFluxHistogramsAlcoveL, eventRatesAlcoveL
## 20200707: P Weatherly) Update to using ifdh & xrootd when possible.
##			  Single macro file copied to dcache (pnfs) now,
##			  and the run & seed are assigned in the macro file
##		  	  via sed after copying the macro file during runtime on the grid.
##			  Alcove histogram files are automatically turned on.
##
## 20201130: P Weatherly) Update to make xrootd work on grid.
##				Search: 'Make enviornment script for grid so xrootd voms doesn't break on grid running'
##
###################################################

from optparse import OptionParser
import sys, os, subprocess, datetime, ifdh
import platform

###################################################
##
## Helper Functions
##
###################################################
def remove_file(myfile):
        print "REMOVING",myfile
#    if myfile.startswith("/pnfs/"):
        os.system("ifdh rm "+myfile)

def ifdh_exists(object):
        # after the 20220119 dCache update, "if not ifdh_s.ls(mydir,0)" no longer works; it used to returns true if the file exits and false if not.
        # Now it returns a tuple... given the dCache path is /pnfs/dune/scratch/users/...,
        #       if the object does not exist, it returns ('/pnfs/dune/scratch/users/...',)  if '/pnfs/' in tmp_str: return false
        #       if the object exists,         it returns ('/dune/scratch/users/...',)
        # So, check if the returned string contains the '/pnfs' substring
        # As of 20220207, this has changed yet again. If it cannot find it, it returns () instead, and if it does, it doesn't delete the pnfs part
        tmp_str = str(ifdh_s.ls(object,0))

#       If they change what the stupid 'ifdh ls' returns again, uncomment the print statements, and see if you can determine how to fix the logic in this function.
#        print  " object: "+object
#        print  " ifdhls: "+tmp_str
        if tmp_str == "()":
#          print " False, ifdh_ls has (), so it does not exist: "
          return False
        else:
#          print "  True, ifdh_ls shows object exists: "
          return True

#       if '/pnfs/' in tmp_str:  print " False, ifdh_ls has /pnfs/, so it does not exist: "; return False

def make_dir(mydir):
        tmp_str = "mkdir -p -m 777 "+mydir
        print "    Creating Directory: "+tmp_str
        if not ifdh_exists(mydir):
          os.system(tmp_str)        #os.system("mkdir -p -m 0777 "+mydir)
        if not ifdh_exists(mydir):      #  ifdh_s.ls(mydir,0):
          print "    ^^^^ Issue creating directory!!!"


###################################################
#
# Determine default g4lbne directory
# (the directory this script is in)
#
###################################################
scriptdir = os.path.abspath(sys.argv[0]+"/../..")
print "default g4lbne directory:",scriptdir

###################################################
#
# Setup ifdh for directory creation and file copy
#
###################################################
ifdh_s = ifdh.ifdh()


###################################################
#
# Setup parser that reads in options
#
###################################################

usage = "usage: %prog [options]"
parser = OptionParser(usage=usage)

parser.add_option("-g", "--g4lbne_dir", dest="g4lbne_dir",
                  help="g4lbne directory", default=scriptdir)
parser.add_option("-p", "--physics_list", dest="physics_list",
                  help="Geant4 Physics List", default="QGSP_BERT");
parser.add_option("-m", "--macro", dest="macro",
                  help="Template Macro", default="Nominal")
parser.add_option("-d", "--mode", dest="mode",
                  help="neutrino or antineutrino", default="neutrino")
parser.add_option("-n", "--n_events", dest="n_events",
                  help="Number of events per job", default=100000)
parser.add_option("-f", "--first_job", dest="first_job",
                  help="First job number", default="1")
parser.add_option("-l", "--last_job", dest="last_job",
                  help="Last job number", default="1")
parser.add_option("-o", "--output_dir", dest="output_dir",
                  help="Output directory", default="/pnfs/dune/scratch/users/$USER/fluxfiles/g4lbne")
#                  help="Output directory", default="/pnfs/dune/persistent/users/$USER/fluxfiles/g4lbne")
parser.add_option("-a", "--macro_dir", dest="macro_dir",
                  help="Macro directory", default="macros")
parser.add_option("-v", "--interactive", dest="interactive",action="store_true",
                  help="Run interactively", default=False)
parser.add_option("-s","--osg",dest="osg",action="store_true",help="Option to run on OSG.  Does not work yet", default=False)
parser.add_option("-t", "--notuples", dest="notuples",action="store_true",help="Don't write ntuple output",default=False)
parser.add_option("-e","--test",dest="xtest",action="store_true",help="Option for running a test job.  Runs a little quicker",default=False)
parser.add_option("-E","--test_script",dest="test_script",action="store_true",help="Option for testing python script w/out sending to jobs grid.",default=False)
parser.add_option("-P","--ppfx_options",dest="ppfx_options",action="store_true",
		  help="Create ppfx ntuples parallely with g4lbnf",default=False)
parser.add_option("-M","--MODE",dest="MODE",help="specify the setup mode for ppfx (REF or OPT)",default="NA")
parser.add_option("-c","--alcoves",dest="alcoves",action="store_true",help="Option for generating nu flux histos restricted to muon alcoves.",default=False)
parser.add_option("-C","--aggregate_alcoves",dest="aggregate_alcoves",action="store_true",
		  help="Aggregate the 6 histo files for alcoves into a single file.", default=True);
parser.add_option("-A","--aggregate_histos",dest="aggregate_histos",action="store_true", 
		  help="Aggregate the 4 histo files for ND,FD normal,fastmc into a single file.", default=False);
parser.add_option("--no_absorber_gdml",dest="no_inc_absorber_gdml",action="store_true",
                  help="Don't include muon alcove gdml file. Set to false. Program will include MuAlcove GDML arguments in output macro unless --no_muon_alcove_gdml True is explicitly used",
                  default=False)

(options, args) = parser.parse_args()

this_user = os.getenv("USER")

# Expand environment variables if necessary
if options.g4lbne_dir.find("$USER")>=0:
    options.g4lbne_dir = options.g4lbne_dir.replace("$USER",os.getenv("USER"));
if options.output_dir.find("$USER")>=0:
    options.output_dir = options.output_dir.replace("$USER",os.getenv("USER"));

###################################################
#
# Determine G4LBNE Version
#
###################################################
version="v3r5p10"

###################################################
#
# Check validity of specified options
#
###################################################
g4lbne_executable=options.g4lbne_dir+"/g4lbnf";
ppfx_dir = options.g4lbne_dir+"/ppfx/";
ppfx_executable = ppfx_dir+"bin/doReweight_dk2nu_dune"
if not os.path.exists(g4lbne_executable):
    print "ERROR: I can't find a g4lbne executable at "+g4lbne_executable
    sys.exit()
    
ppfx_setup = options.g4lbne_dir+"/ppfx/setup_for_dune_cvmfs.sh "+options.MODE
ppfx_xml = options.g4lbne_dir+"/ppfx/scripts/inputs_default.xml"
if options.ppfx_options:
        if not os.path.exists(ppfx_xml):
	        print "ERROR: I cannot find the ppfx option file at "+ppfx_xml
	        sys.exit()
                if not os.path.exists(ppfx_setup):
	                print "ERROR: I cannot find ppfx setup script at "+ppfx_setup
	                sys.exit()

if options.ppfx_options:
        if not os.path.exists(options.g4lbne_dir+"/ppfx/setup_for_dune_cvmfs.sh"):
                print "I can't find a ppfx setup at "+ppfx_setup
                sys.exit()
        mode=str(options.MODE)
        print mode
        if mode=="REF":
                print "Reference mode for ppfx"
        elif mode=="OPT":
                print "Optimized mode for ppfx"
        else:
                print "Specify REF or OPT mode to execute ppfx setup script (option -M)"
                sys.exit()


g4lbne_setup=options.g4lbne_dir+"/setups/setup_g4lbne_cvmfs.sh"
g4lbne_setup_on_grid=options.g4lbne_dir+"/setups/setup_g4lbne_cvmfs_on_grid_for_"+options.mode+"_"+options.macro+".sh"
if not os.path.exists(g4lbne_setup):
    print "ERROR: I can't find a g4lbne setup script at "+g4lbne_setup
    sys.exit()



macro_template = options.macro_dir+"/"+options.macro+".mac"
if options.macro.startswith("Optimizations"):
    splitmacro = options.macro.split("-")
    print splitmacro
    macro_template = options.macro_dir+"/Optimizations/"+splitmacro[1]+"/"+splitmacro[1]+"_"+splitmacro[2]+".mac"
if not os.path.exists(macro_template):
    print "ERROR: I can't find a macro at "+macro_template
    sys.exit()

histomaker_macro=options.g4lbne_dir+"/ProductionScripts/makeFluxHistogramsL";
if not os.path.exists(histomaker_macro):
    print "ERROR: I can't find a histogram macro at "+histomaker_macro
    sys.exit()

physics_list = options.physics_list
print "Using GEANT4 physics list",physics_list

###################################################
#
# Print options
#
###################################################
if options.interactive: 
    print "Running",str(int(options.last_job)-int(options.first_job)+1),"jobs starting with JobID",options.first_job,"."
    print "Submitting",str(int(options.last_job)-int(options.first_job)+1),"jobs starting with JobID",options.first_job,"."
print "Using the g4lbne installed at",options.g4lbne_dir
print "Each job will have",options.n_events,"protons on target."
print "Using macro template:",macro_template
print "Output will be written to:",options.output_dir
if options.test_script:
  print "<<<Testing python script w/out sending to jobs grid.>>>"
if options.notuples:
    print "Will only write histogram output -- no ntuples"
if options.alcoves:
    print "Will also generate flux histos restricted to muon alcoves"
    if options.aggregate_alcoves:
      print " Muon Alcove histogram files will be aggregated into a single file per job as well (_DUNE_MuAlcoves.root)."


###################################################
#
# Create Directories
#       Updated 20201710 to use ifdh commands
#	Updated 20220120	This SHOULD BE "IF NOT ifdh_s.ls(dir,0):" and if it does not exist, it reurns false. 
#				For some reason, the returned value is alwasy true regardless, 
#				      so it doesn't work like it used to!!! 20220120 -Pierce
#
###################################################

#First check if top level directories exist:
is_on_persistent=False
if "/pnfs/dune/persistent/" in options.output_dir:
    is_on_persistent=True


output_dir_scratch = "/pnfs/dune/scratch/users/"+os.getenv("USER")+"/fluxfiles/g4lbne/"+version+"/"+physics_list+"/"+options.macro+"/"+str(options.mode)+"/"

print "  Making top directories: "+output_dir_scratch
make_dir(output_dir_scratch)
if is_on_persistent:
  make_dir(output_dir_scratch.replace("scratch","persistent",1) )

if not ifdh_exists(output_dir_scratch):
      print "  Top Directory not created?! "+output_dir_scratch
      sys.exit()



output_macro_dir = "/pnfs/dune/scratch/users/"+os.getenv("USER")+"/fluxfiles/g4lbne/"+version+"/"+physics_list+"/"+options.macro+"/"+str(options.mode)+"/macros/"
# Change directory where macro is written to in my app_dir. Grid submissison hangs up too easily when writting to PNFS
#output_macro_dir_local = "/dune/app/users/"+os.getenv("USER")+"/macro_dump/"+options.macro+"/"+str(options.mode)+"/macros/"

output_wrapper_dir = "/pnfs/dune/scratch/users/"+os.getenv("USER")+"/fluxfiles/g4lbne/"+version+"/"+physics_list+"/"+options.macro+"/"+str(options.mode)+"/wrappers/"
output_executable_dir = "/pnfs/dune/scratch/users/"+os.getenv("USER")+"/fluxfiles/g4lbne/"+version+"/"+physics_list+"/"+options.macro+"/"+str(options.mode)+"/executables/"
flux_dir = options.output_dir+"/"+version+"/"+physics_list+"/"+options.macro+"/"+str(options.mode)+"/flux/"
log_dir = options.output_dir+"/"+version+"/"+physics_list+"/"+options.macro+"/"+str(options.mode)+"/logfiles/"
ppfx_flux_dir = options.output_dir+"/"+version+"/"+physics_list+"/"+options.macro+"/"+str(options.mode)+"/ppfx/"
ppfx_hadron_dir = ppfx_flux_dir+"hadron/flux/"
ppfx_hadron_log = ppfx_flux_dir+"hadron/logfiles/"
ppfx_imap_dir = ppfx_flux_dir+"imap/flux/"
ppfx_imap_log = ppfx_flux_dir+"imap/logfiles/"

# the make directory command should be ifdh as well, but I cannot get it to work correctly. -Pierce 2020
# Make the directories via a function. If they exist, code won't do anything else. Trying to check with ifdh_s.ls isn't working right now like it used to. 20220120 -Pierce Weatherly
make_dir(output_macro_dir)
make_dir(output_wrapper_dir)
make_dir(log_dir)
make_dir(output_executable_dir)
#make_dir(flux_dir) #make this in flux_dir+"histos/"
make_dir(flux_dir+"histos/")

if options.ppfx_options:
    make_dir(ppfx_hadron_dir)
    make_dir(ppfx_hadron_log)
############################################
#Uncomment the following lines if you want interaction map from ppfx
############################################
    #make_dir(ppfx_imap_dir)
    #make_dir(ppfx_imap_log)

"""print "Creating",output_macro_dir
if not ifdh_s.ls(output_macro_dir,0):
    os.makedirs(output_macro_dir)
print "Creating",output_wrapper_dir
if not ifdh_s.ls(output_wrapper_dir,0):
    os.makedirs(output_wrapper_dir)
print "Creating",output_executable_dir
if not ifdh_s.ls(output_executable_dir,0):
    os.makedirs(output_executable_dir)
print "Creating",flux_dir
if not ifdh_s.ls(flux_dir,0):
    os.makedirs(flux_dir)
if not ifdh_s.ls(flux_dir+"/histos/",0):
    os.makedirs(flux_dir+"/histos/")
print "Creating",log_dir
if not ifdh_s.ls(log_dir,0):
    os.makedirs(log_dir)
if options.ppfx_options:
	print "Creating",ppfx_hadron_dir
	if not ifdh_s.ls(ppfx_hadron_dir,0):
    	    os.makedirs(ppfx_hadron_dir)
  	print "Creating",ppfx_hadron_log
	if not ifdh_s.ls(ppfx_hadron_log,0):
    	    os.makedirs(ppfx_hadron_log)
"""


"""print "Creating",output_macro_dir
if not os.path.exists(output_macro_dir):
    os.makedirs(output_macro_dir)
print "Creating",output_wrapper_dir
if not os.path.exists(output_wrapper_dir):
    os.makedirs(output_wrapper_dir)
print "Creating",output_executable_dir
if not os.path.exists(output_executable_dir):
    os.makedirs(output_executable_dir)
print "Creating",flux_dir
if not os.path.exists(flux_dir):
    os.makedirs(flux_dir)
if not os.path.exists(flux_dir+"/histos/"):
    os.makedirs(flux_dir+"/histos/")
print "Creating",log_dir
if not os.path.exists(log_dir):
    os.makedirs(log_dir)
if options.ppfx_options:
	print "Creating",ppfx_hadron_dir
	if not os.path.exists(ppfx_hadron_dir):
    	    os.makedirs(ppfx_hadron_dir)
  	print "Creating",ppfx_hadron_log
	if not os.path.exists(ppfx_hadron_log):
    	    os.makedirs(ppfx_hadron_log)

###########################################
#
#Uncomment the following lines if you want interaction map from ppfx
#
############################################
        #print "Creating",ppfx_imap_dir
        #if not ifdh_s.ls(ppfx_imap_dir,0):      #               if not os.path.exists(ppfx_imap_dir):
        #    os.makedirs(ppfx_imap_dir)         #           os.makedirs(ppfx_imap_dir)
        #print "Creating",ppfx_imap_log
        #if not ifdh_s.ls(ppfx_imap_log,0):      #       if not os.path.exists(ppfx_imap_log):
        #    os.makedirs(ppfx_imap_log)         #           os.makedirs(ppfx_imap_log)
"""

print "Confirming existance of output directories on dCache. Please wait..."

failed_to_create_directories = False
if not ifdh_exists(output_macro_dir):
    print "ERROR: could not create macro directory: "+output_macro_dir
    failed_to_create_directories = True #sys.exit()

if not ifdh_exists(output_wrapper_dir):
    print "ERROR: could not create wrapper directory: "+output_wrapper_dir
    failed_to_create_directories = True #sys.exit()

if not ifdh_exists(output_executable_dir):
    print "ERROR: could not create executable directory: "+output_executable_dir
    failed_to_create_directories = True #sys.exit()

if not ifdh_exists(log_dir):
    print "ERROR: could not create log directory: "+log_dir
    failed_to_create_directories = True #sys.exit()

if not ifdh_exists(flux_dir):
    print "ERROR: could not create flux directory: "+flux_dir
    failed_to_create_directories = True #sys.exit()

if options.ppfx_options:
    if not ifdh_exists(ppfx_hadron_dir):
        print "ERROR: could not create ppfx file directory: "+ppfx_hadron_dir
        failed_to_create_directories = True #sys.exit()
    if not ifdh_exists(ppfx_hadron_log):
        print "ERROR: could not create ppfx log directory: "+ppfx_hadron_log
        failed_to_create_directories = True #sys.exit()

###########################################
#
#Uncomment the following lines if you want interaction map from ppfx
#
############################################
"""     if not ifdh_exists(ppfx_imap_flux):             #       if not os.path.exists(ppfx_imap_flux):
                print "ERROR: could not create flux directory: "+ppfx_imap_flux
        sys.exit()

        if not ifdh_exists(ppfx_imap_log):              #       if not os.path.exists(ppfx_imap_log):
            print "ERROR: could not create log directory: "+ppfx_imap_log
                sys.exit()"""

if failed_to_create_directories:
    sys.exit()

"""#using make_dir(dir) already sets the mode to 777
os.chmod(output_macro_dir,0777)             #os.chmod(output_macro_dir,0777)
os.chmod(output_executable_dir,0777)        #os.chmod(output_executable_dir,0777)
os.chmod(output_wrapper_dir,0777)   #os.chmod(output_wrapper_dir,0777)
os.chmod(flux_dir,0777)                     #os.chmod(flux_dir,0777)
os.chmod(flux_dir+"/histos/",0777)  #os.chmod(flux_dir+"/histos/",0777)
os.chmod(log_dir,0777)                      #os.chmod(log_dir,0777)
if options.ppfx_options:
    os.chmod(ppfx_hadron_dir,0777)
    os.chmod(ppfx_hadron_log,0777)

"""
print "Existance of output directories on dCache confirmed."

temp_dir = " "
if not options.interactive:
    temp_dir = "$_CONDOR_SCRATCH_DIR/" # this is mass-storage on grid. Not the same as the local directory on-grid where the code executes


###################################################
#
# Make enviornment script for grid so xrootd voms doesn't break on grid running
#
###################################################
if not options.interactive:
	old_envf = open(g4lbne_setup)
	if os.path.exists(g4lbne_setup_on_grid):
	  os.remove(g4lbne_setup_on_grid)
	new_envf = open(g4lbne_setup_on_grid,'w')
	for s in old_envf.xreadlines():
		if s.find("kx509")>=0:
		  new_envf.write("# "+s);
		elif s.find("voms-proxy-init -rfc")>=0:			#if s.find("voms-proxy-init -rfc -valid 196:00 -noregen -voms dune:/dune/Role=Analysis")
		  new_envf.write("# "+s);
		elif s.find("setup_fnal_security")>=0:			# make sure not to do voms-proxy-init this way either
		  new_envf.write("# "+s);
		else:
		  new_envf.write(s);
	new_envf.close();
        os.chmod(g4lbne_setup_on_grid,0777);

###################################################
#
# Make a tar file of the user's executable, setup area
#
###################################################
cwd = os.getcwd()
os.chdir(options.g4lbne_dir)
if not options.ppfx_options:
        os.system("tar -czf local_install.tar.gz ProductionScripts CMakeFiles shared_libraries g4lbnf build setups g4lbnfCint_rdict.pcm include locations")
else:
        #and we assume that we also need ppfx..assumes that ppfx is installed in ppfx directory 
        os.system("tar -czf local_install.tar.gz ProductionScripts CMakeFiles shared_libraries g4lbnf build setups g4lbnfCint_rdict.pcm include locations ppfx" )

executable_file = output_executable_dir+"g4lbne_"+version+"_"+physics_list+"_"+options.macro+"_"+str(options.mode)+".tar.gz"
print "\nCreating Executable Tarball "+executable_file
if ifdh_exists(executable_file):	#if ifdh_s.ls(executable_file,0):                        #if os.path.exists(executable_file):
        ifdh_s.rm(executable_file)                      #       os.remove(executable_file)
os.system("ifdh cp local_install.tar.gz "+executable_file)      #os.system("cp local_install.tar.gz "+executable_file)
os.remove("local_install.tar.gz")                       # local, non-pnfs file, fine to use os.remove
os.remove(g4lbne_setup_on_grid)	# Can I remove the file? -Pi
if ifdh_exists(executable_file):
  print "  Confirmed tarball executable is on dCache."
else:
  print "  WARNING!!! Failure to copy tarball executable to dCache."


###################################################
#
# Loop over requested jobs
#
###################################################
file_prefix = "g4lbne_"+version+"_"+physics_list+"_"+options.macro+"_"+str(options.mode)
detector_histo = "DUNE" # "LBNE"  # For the histos
print "\nMaking macro template file: "
if 1>0:	# With ifdh, this just hangs up badly bc if one times out, the program crashes/exits
#for i in range(int(options.first_job),int(options.last_job)+1):
#    if 1>0:	# With ifdh, this just hangs up badly bc if one times out, the program crashes/exits
      i = -1
      ###################################################
      #
      # Write macro file
      #
      ###################################################
      # Write macro file
      oldmac = open(macro_template)
      #new_macro_filename = output_macro_dir+os.path.basename(macro_template).replace(".mac","_"+str(i).zfill(3)+".mac")
      new_macro_filename = macro_template.replace(".mac","_template.mac")  #replace(".mac","_"+str(i).zfill(3)+".mac")
      copy_macro_filename = output_macro_dir+os.path.basename(macro_template).replace(".mac","_template.mac")
        #if file exists, zero (success) is returned, otherwise, one (failure) is returned:
      #if os.system("(ifdh ls "+new_macro_filename+" 0)>/dev/null 2>&1"):  #Dont use the python ifdh for this, bc too much output: if ifdh_s.ls(new_macro_filename,0):
      print '  Create '+new_macro_filename
      if os.path.exists(new_macro_filename):
        os.remove(new_macro_filename)
      if not os.path.exists(new_macro_filename):
        newmac = open(new_macro_filename, 'w')
        horn_current_set = False
        gdml_abs_file_set = False
        alcoves_trackgin_set = False    # options.alcoves set by user to generate output. If set, include in macro if not found.
        output_dk2nu_set = 0            # alcove info written into dk2nu files. If dk2nu isn't set or the file name isn't set, don't write out
        for s in oldmac.xreadlines():
            if s.find("/LBNE/output/OutputNtpFileName")>=0:
                newmac.write("/LBNE/output/OutputNtpFileName "+temp_dir+file_prefix+"\n")
            elif s.find("/LBNE/output/OutputDk2NuFileName")>=0:
                newmac.write("/LBNE/output/OutputDk2NuFileName "+temp_dir+file_prefix+"\n")
            elif s.find("/LBNE/rndm/setRndmSeed")>=0:
                newmac.write("/LBNE/rndm/setRndmSeed "+str(i)+"\n")
            elif s.find("/LBNE/run/setRunID")>=0:
		newmac.write("/LBNE/run/setRunID "+str(i)+"\n")
            elif s.find("/LBNE/run/NEvents")>=0:
                newmac.write("/LBNE/run/NEvents "+str(options.n_events)+"\n")
### Need to put in cross check for ppfx, make sure all structs are written to Dk2Nu Ttree  -Pierce Weatherly
            elif s.find("/LBNE/det/seHornCurrent")>=0:
                    splitline = s.split()
                    if options.mode=="antineutrino" and not splitline[1].strip().startswith("-"):
                        newmac.write("/LBNE/det/seHornCurrent "+"-"+splitline[1]+" \n")
                    elif options.mode=="neutrino" and splitline[1].startswith("-"):
                        newmac.write("/LBNE/det/seHornCurrent "+splitline[1][1:]+" \n")
                    else:
                        newmac.write(s)
		    horn_current_set = True
            #If the gdml for the hadron absorber + Mu alcove files isn't set prior to /LBNE/det/construct, it needs to be written unless --no_muon_alcove_gdml False is used,
            #   i.e. options.no_inc_mu_alcove_gdml = False
            elif s.find("/LBNE/det/GDMLAbsorberFilename")>=0:
                newmac.write(s);
                gdml_abs_file_set = True
            elif s.find("/LBNE/det/construct")>=0:
                #protect user if they don't write the horn current -Pierce Weatherly
                if not horn_current_set:
                    if options.mode=="antineutrino":
                      newmac.write("/LBNE/det/seHornCurrent -300 kA\n")
                    else:
                      newmac.write("/LBNE/det/seHornCurrent 300 kA\n")
                    horn_current_set = True
                #protect the user if they don't include the absorber gdml file
                if not gdml_abs_file_set:
                  if not options.no_inc_absorber_gdml:
                    newmac.write("#use gmdl file for absorber\n")
                    newmac.write("/LBNE/det/GDMLAbsorberFilename ./ProductionScripts/TOP.gdml\n\n")
                    gdml_abs_file_set = True
                newmac.write(s);
            elif s.find("/LBNE/output/CreateAlcoveTrackingOutput True"):
                alcoves_trackgin_set = True
                newmac.write(s);
            elif s.find("/LBNE/output/CreateAlcoveTrackingOutput False"):
                alcoves_trackgin_set = True
                output_dk2nu_set = -1
                newmac.write(s);
            elif s.find("/run/beamOn")>=0:
                if output_dk2nu_set == 2 and options.alcoves and not alcoves_trackgin_set:
                    newmac.write("# muon alcove output controls\n#generates alcovetracks tree in dk2nu.root file\n/LBNE/output/CreateAlcoveTrackingOutput True\n")
                newmac.write(s);
            else:
                newmac.write(s);

        if not horn_current_set:
            print "ERROR: The macro "+macro_template+" does set the horn current; please add a line such as /LBNE/det/seHornCurrent 300 kA to your macro template" #200 -> 300 kA 20200227 -Pierce Weatherly
            sys.exit()
        #output_str = ' '+str(i)
	#print output_str
	newmac.close()

      if ifdh_exists(copy_macro_filename):	#	if ifdh_s.ls(copy_macro_filename,0):                        #if os.path.exists(copy_macro_filename):
        ifdh_s.rm(copy_macro_filename)
      os.system("ifdh cp "+new_macro_filename+" "+copy_macro_filename)
      os.remove(new_macro_filename)
      if ifdh_exists(copy_macro_filename):
        print "  Confirmed macro is on dCache."
      else:
        print "  WARNING!!! Failure to copy macro to dCache."

# Done making macro files
print 'Done with macro files'

# ssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssss
# 		Write the script that will run on the grid
# ssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssss

if 1>0:
    # switch to making local script, then copy to dcache with ifdh
    dcache_script_filename = output_wrapper_dir+os.path.basename(macro_template).replace(".mac",".sh")
    script_filename = os.path.basename(macro_template).replace(".mac",".sh") # output_wrapper_dir+os.path.basename(macro_template).replace(".mac",".sh")

    """if ifdh_exists(script_filename):	#if ifdh_s.ls(script_filename,0):    #    if os.path.exists(script_filename):
            ifdh_s.rm(script_filename)  #           os.remove(script_filename)
    """
    print "\nCreating Script: "+script_filename+"\n"
    # Remove script on dcache if it exits
    if ifdh_exists(dcache_script_filename):	#if ifdh_s.ls(script_filename,0):    #    if os.path.exists(script_filename):
            ifdh_s.rm(dcache_script_filename)  #           os.remove(script_filename)
    # Remove local version of script if it exists
    if os.path.exists(script_filename):
            os.remove(script_filename)

    wrapper = open(script_filename, 'w')
    wrapper.write("date\n"); #Added -Pierce Weatherly
    wrapper.write("echo User "+this_user+"\n");
    wrapper.write("\n\necho =============  process $PROCESS,  offset: "+options.first_job +" padded run number will be "+options.first_job+"+ $PROCESS \n\n");
    on_grid = "true";
    if(options.interactive):
        on_grid = "false";
	wrapper.write("source "+g4lbne_setup+" \n\n")
    else:
	    local_g4lbne_setup = "setups/"+os.path.basename(g4lbne_setup_on_grid)		# was:   local_g4lbne_setup = "setups/"+os.path.basename(g4lbne_setup)  #Changed because xrootd enviornment breaks on grid if included in setup script.

            local_ppfx_setup = "ppfx/"+os.path.basename(ppfx_setup)
	    local_tar_path = "$_CONDOR_SCRATCH_DIR/"+os.path.basename(executable_file)
	    wrapper.write("echo Source Setups:\n")
	    wrapper.write("source /cvmfs/fermilab.opensciencegrid.org/products/common/etc/setups \n\n")
	    wrapper.write("echo ^^^Setup Complete\n")

	    wrapper.write("echo Setup ifdh:\n")
	    wrapper.write("setup ifdhc \n\n")
	    wrapper.write("echo ^^^ifdh setup Complete\n")
            # move test to here
	    if options.xtest:
		    #wrapper.write('os.environ["IFDH_GRIDFTP_EXTRA"]="-st 10" \n\n')   # waits only 10 seconds 
		    #wrapper.write('os.environ["IFDH_CP_MAXRETRIES"]="2" \n\n')
		    wrapper.write('os.environ["IFDH_GRIDFTP_EXTRA"]="-st 10" \n\n')   # waits only 10 seconds 
		    wrapper.write('os.environ["IFDH_CP_MAXRETRIES"]="1" \n\n')

	    wrapper.write("echo Look for Executable Tarball and Copy \n")
            wrapper.write("date\n") #Added -Pierce Weatherly
            wrapper.write("if ifdh ls "+executable_file+"; then\n")
	    wrapper.write("  ifdh cp "+ executable_file+" "+local_tar_path+" \n")
	    wrapper.write("  echo Executable Tarball Copy Complete \n")
	    wrapper.write("else\n")
	    wrapper.write("  echo Executable Tarball not found on dCache\n")
	    wrapper.write("  exit 2\n")
	    wrapper.write("fi\n")

	#vDebuging
            wrapper.write("echo Condor Dir Contents:\nls -lrt $_CONDOR_SCRATCH_DIR\necho Local Dir Contents:\nls -ltr\n")
#            wrapper.write("exit 1\n") # return or exit?
	#^Debuging

            wrapper.write("date\n") #Added -Pierce Weatherly
            wrapper.write("if [ -f "+ local_tar_path +" ];\n")
            wrapper.write("then\n")
	    wrapper.write("  tar -xvzf "+ local_tar_path+" \n")
            wrapper.write("else \n")
            wrapper.write("  echo Executable Tarball did not copy \n")
            wrapper.write("  exit 3 \n")
            wrapper.write("fi \n\n")
            wrapper.write("date\n") #Added -Pierce Weatherly

	    wrapper.write("source "+local_g4lbne_setup+" \n\n")



    offset = options.first_job
    wrapper.write("export run_number=$(($PROCESS+"+offset+")) \n")
    wrapper.write("export padded_run_number=`printf \"%03g\" $(($PROCESS+"+offset+"))` \n")
    wrapper.write("export padded_run_number5=`printf \"%05g\" $(($PROCESS+"+offset+"))` \n")
    wrapper.write("\n\necho =============  process $PROCESS,  padded run number $padded_run_number \n\n");
    wrapper.write("\nenv\n\n")
    # MACROS Stuff
    new_macro_online_filename = output_macro_dir+os.path.basename(macro_template).replace(".mac","_${padded_run_number}.mac")
    new_macro_filename = output_macro_dir+os.path.basename(macro_template).replace(".mac","_template.mac")
    print "  Output Macro Dir: "+ output_macro_dir
    #sys.exit()
    local_macro_path  = os.path.basename(new_macro_online_filename)	#    local_macro_path2 = os.path.basename(new_macro_filename)
    print "  Local Macro Path: "+local_macro_path
    print "  Macro Online Filename: "+new_macro_online_filename

    local_g4lbne_executable = "g4lbnf"
    local_ppfx_executable = "ppfx/bin/doReweight_dk2nu_dune"
    local_ppfx_xml = "ppfx/scripts/inputs_default.xml"

    local_histomaker_macro = "ProductionScripts/makeFluxHistogramsL";
    local_histomaker_alcove_macro = "ProductionScripts/makeFluxHistogramsAlcoveL";
    local_histoaggregator_alcove = "ProductionScripts/aggregateAlcoveFilesL";

    if options.interactive:
	    wrapper.write(g4lbne_executable+" --physicslist "+physics_list+" "+new_macro_filename+'\n\n')
            if options.ppfx_options:
                    dk2nu_output = file_prefix+"_${padded_run_number5}.dk2nu.root";
#                    ppfx_ndhisto_output = "histos_"+file_prefix+"_LBNFND_ppfx_${padded_run_number5}.root";
                    ppfx_ndhisto_output = "histos_"+file_prefix+"_"+detector_histo+"ND_ppfx_${padded_run_number5}.root";
                    wrapper.write("source "+ppfx_setup+"\n\n")
#                    wrapper.write("echo $PWD\n") #need to figure out where i am usually
                    wrapper.write(ppfx_executable+" "+flux_dir+dk2nu_output+" "+ppfx_hadron_dir+ppfx_ndhisto_output+" "+ppfx_xml+"\n\n")
    else:
	    wrapper.write("\n\necho ====================================================================\n\n")
	    wrapper.write("echo src macro: "+new_macro_filename+"\n")
	    wrapper.write("echo local macro path: "+local_macro_path+"\n")
            wrapper.write("date\n") #Added -Pierce Weatherly
	    wrapper.write("ifdh ls "+new_macro_filename+"\n")
	    wrapper.write("if ifdh ls "+new_macro_filename+"; then\n")
 	    wrapper.write("  ifdh cp "+ new_macro_filename+" "+local_macro_path+" \n\n")
 	    wrapper.write("else\n")
 	    wrapper.write("  echo Cannot Get "+new_macro_filename+"\n")
	    wrapper.write("  exit 4 \n")
 	    wrapper.write("fi\n")
            wrapper.write("echo Condor Dir Contents:\nls -lrt $_CONDOR_SCRATCH_DIR\necho Local Dir Contents:\nls -ltr\n")


	    #wrapper.write("ifdh cp "+ new_macro_filename+" "+local_macro_path+" \n\n")
	    wrapper.write("if [ -f "+local_macro_path+" ];\n")
	    wrapper.write("then\n")
	    # Now update the macro to use the current run number
	    wrapper.write("#  Now update the macro to use the current run number\n")
	    wrapper.write("   sed -i \'s/setRunID -1/setRunID \'$run_number\'/\' "+local_macro_path+"\n")
	    wrapper.write("   sed -i \'s/setRndmSeed -1/setRndmSeed \'$run_number\'/\' "+local_macro_path+"\n")
	    wrapper.write("   echo ===== \n")
	    wrapper.write("   echo ===== \n")
	    wrapper.write("   cat "+local_macro_path+"\n\n")
	    wrapper.write("   echo ===== \n")
	    wrapper.write("   echo ===== \n")
            wrapper.write("   date\n") #Added -Pierce Weatherly
	    wrapper.write("   "+local_g4lbne_executable+" --physicslist "+physics_list+" "+local_macro_path+'\n')
	    wrapper.write("else\n")
	    wrapper.write('   echo "'+local_macro_path+' does not exit.  Exiting."\n')
	    wrapper.write("   exit 5 \n") #was exit 1
	    wrapper.write("fi \n\n")
            wrapper.write("date\n") #Added -Pierce Weatherly


    # copy the output
    ntuple_output = file_prefix+"_${padded_run_number}.root";
    dk2nu_output = file_prefix+"_${padded_run_number5}.dk2nu.root";

    ndhisto_output = "histos_"+file_prefix+"_${run_number}_"+detector_histo+"ND.root";  #The below was changed from _LBNEND/FD to using variable detector_histo
    fdhisto_output = "histos_"+file_prefix+"_${run_number}_"+detector_histo+"FD.root";
    ndfmchisto_output = "histos_"+file_prefix+"_${run_number}_"+detector_histo+"ND_fastmc.root";
    fdfmchisto_output = "histos_"+file_prefix+"_${run_number}_"+detector_histo+"FD_fastmc.root";

    ndhisto_output1 = "histos_"+file_prefix+"_${run_number}_"+detector_histo+"ND_alcove1.root";
    fdhisto_output1 = "histos_"+file_prefix+"_${run_number}_"+detector_histo+"FD_alcove1.root";
    ndhisto_output2 = "histos_"+file_prefix+"_${run_number}_"+detector_histo+"ND_alcove2.root";
    fdhisto_output2 = "histos_"+file_prefix+"_${run_number}_"+detector_histo+"FD_alcove2.root";
    ndhisto_output3 = "histos_"+file_prefix+"_${run_number}_"+detector_histo+"ND_alcove3.root";
    fdhisto_output3 = "histos_"+file_prefix+"_${run_number}_"+detector_histo+"FD_alcove3.root";
    aggregate_alc_output = "histos_"+file_prefix+"_${run_number}_"+detector_histo+"_MuAlcoves.root";

    ndglobeshisto_output = "histos_"+file_prefix+"_${run_number}_"+detector_histo+"ND_globes_flux.txt";
    fdglobeshisto_output = "histos_"+file_prefix+"_${run_number}_"+detector_histo+"FD_globes_flux.txt";

    ppfx_ndhisto_output = "histos_"+file_prefix+"_"+detector_histo+"ND_ppfx_${padded_run_number5}.root";
    ppfx_fdhisto_output = "histos_"+file_prefix+"_"+detector_histo+"FD_ppfx_${padded_run_number5}.root";


    wrapper.write("ls -lrt $_CONDOR_SCRATCH_DIR\n")
    wrapper.write("date\n") #Added -Pierce Weatherly
    if not options.notuples:
	    wrapper.write("if [ -f "+temp_dir+ntuple_output+" ];\n")
	    wrapper.write("then\n")
	    wrapper.write("   ifdh cp  "+ temp_dir+ntuple_output+" "+flux_dir+ntuple_output+"\n")
	    wrapper.write("fi \n")

	    wrapper.write("if [ -f "+temp_dir+dk2nu_output+" ];\n")
	    wrapper.write("then\n")
	    wrapper.write("   ifdh cp "+ temp_dir+dk2nu_output+" "+flux_dir+dk2nu_output+"\n")
	    wrapper.write("fi \n")
            wrapper.write("date\n") #Added -Pierce Weatherly
    # make histograms
#OLD    wrapper.write(local_histomaker_macro+' --user='+os.getenv("USER")+' --version='+version+' --macro='+options.macro+' --current='+str(options.mode)+' --location=LBNEND --physics_list='+physics_list+' --n_files=1 --start_index=${run_number} --pot_per_file='+str(options.n_events)+' --on_grid='+on_grid+'\n')
#OLD    wrapper.write(local_histomaker_macro+' --user='+os.getenv("USER")+' --version='+version+' --macro='+options.macro+' --current='+str(options.mode)+' --location=LBNEFD --physics_list='+physics_list+' --n_files=1 --start_index=${run_number} --pot_per_file='+str(options.n_events)+' --on_grid='+on_grid+'\n')
#NEWGOOD
    wrapper.write(local_histomaker_macro+' --user='+os.getenv("USER")+' --version='+version+' --macro='+options.macro+' --current='+str(options.mode)+' --location='+detector_histo+'ND --physics_list='+physics_list+' --n_files=1 --start_index=${run_number} --pot_per_file='+str(options.n_events)+' --on_grid='+on_grid+'\n')
#NEWGOOD
    wrapper.write(local_histomaker_macro+' --user='+os.getenv("USER")+' --version='+version+' --macro='+options.macro+' --current='+str(options.mode)+' --location='+detector_histo+'FD --physics_list='+physics_list+' --n_files=1 --start_index=${run_number} --pot_per_file='+str(options.n_events)+' --on_grid='+on_grid+'\n')

    wrapper.write("date\n") #Added -Pierce Weatherly
    if options.alcoves:
        wrapper.write("\n# MuMonitor Alcove Histo Maker\n")
        wrapper.write(local_histomaker_alcove_macro+' --user='+os.getenv("USER")+' --version='+version+' --macro='+options.macro+' --current='+str(options.mode)+' --location='+detector_histo+'ND --physics_list='+physics_list+' --n_files=1 --start_index=${run_number} --pot_per_file='+str(options.n_events)+' --on_grid='+on_grid+' --alcove=1'+'\n')
        wrapper.write(local_histomaker_alcove_macro+' --user='+os.getenv("USER")+' --version='+version+' --macro='+options.macro+' --current='+str(options.mode)+' --location='+detector_histo+'FD --physics_list='+physics_list+' --n_files=1 --start_index=${run_number} --pot_per_file='+str(options.n_events)+' --on_grid='+on_grid+' --alcove=1'+'\n')
        wrapper.write(local_histomaker_alcove_macro+' --user='+os.getenv("USER")+' --version='+version+' --macro='+options.macro+' --current='+str(options.mode)+' --location='+detector_histo+'ND --physics_list='+physics_list+' --n_files=1 --start_index=${run_number} --pot_per_file='+str(options.n_events)+' --on_grid='+on_grid+' --alcove=2'+'\n')
        wrapper.write(local_histomaker_alcove_macro+' --user='+os.getenv("USER")+' --version='+version+' --macro='+options.macro+' --current='+str(options.mode)+' --location='+detector_histo+'FD --physics_list='+physics_list+' --n_files=1 --start_index=${run_number} --pot_per_file='+str(options.n_events)+' --on_grid='+on_grid+' --alcove=2'+'\n')
        wrapper.write(local_histomaker_alcove_macro+' --user='+os.getenv("USER")+' --version='+version+' --macro='+options.macro+' --current='+str(options.mode)+' --location='+detector_histo+'ND --physics_list='+physics_list+' --n_files=1 --start_index=${run_number} --pot_per_file='+str(options.n_events)+' --on_grid='+on_grid+' --alcove=3'+'\n')
        wrapper.write(local_histomaker_alcove_macro+' --user='+os.getenv("USER")+' --version='+version+' --macro='+options.macro+' --current='+str(options.mode)+' --location='+detector_histo+'FD --physics_list='+physics_list+' --n_files=1 --start_index=${run_number} --pot_per_file='+str(options.n_events)+' --on_grid='+on_grid+' --alcove=3'+'\n')
        if options.aggregate_alcoves: # aggregate_alc_output
          wrapper.write("\ndate\n# Aggregate MuMonitor Alcove Histograms \n")
          wrapper.write(local_histoaggregator_alcove+' --user='+os.getenv("USER")+' --version='+version+' --macro='+options.macro+' --current='+str(options.mode)+' --physics_list='+physics_list+' --n_files=1 --start_index=${run_number} --pot_per_file='+str(options.n_events)+' --on_grid='+on_grid+' \n')

    if options.ppfx_options:
            wrapper.write("\ndate\n#PPFX\n")
            wrapper.write("source "+local_ppfx_setup+"\n")
            wrapper.write(local_ppfx_executable+" "+temp_dir+dk2nu_output+" "+temp_dir+ppfx_ndhisto_output+" "+local_ppfx_xml+"\n")	# Updated 20210812  -Pierce Weatherly
            wrapper.write(local_ppfx_executable+" "+temp_dir+dk2nu_output+" "+temp_dir+ppfx_fdhisto_output+" "+local_ppfx_xml+"\n")	#Origionally had (" "+local...) for some reason, deleted bc Ian Kotler had problems w/ running ppfx...

    wrapper.write("\ndate\n")
    wrapper.write("echo Condor Dir Contents:\nls -lrt $_CONDOR_SCRATCH_DIR\necho Local Dir Contents:\nls -ltr\n")
    wrapper.write("echo Condor Dir Contents human readable:\nls -lrth $_CONDOR_SCRATCH_DIR\n")
    wrapper.write("\ndate\n")

    wrapper.write("\n# Copy Histogram Files: \n")

    wrapper.write("\ndate\n")
    wrapper.write("if [ -f "+temp_dir+ndhisto_output+" ];\n")
    wrapper.write("then\n")
    wrapper.write("   ifdh cp -D "+ temp_dir+ndhisto_output+" "+flux_dir+"/histos/"+"\n")
    wrapper.write("fi \n")

    wrapper.write("\ndate\n")
    wrapper.write("if [ -f "+temp_dir+fdhisto_output+" ];\n")
    wrapper.write("then\n")
    wrapper.write("   ifdh cp -D "+ temp_dir+fdhisto_output+" "+flux_dir+"/histos/"+"\n")
    wrapper.write("fi \n")

    wrapper.write("\ndate\n")
    wrapper.write("if [ -f "+temp_dir+ndfmchisto_output+" ];\n")
    wrapper.write("then\n")
    wrapper.write("   ifdh cp -D "+ temp_dir+ndfmchisto_output+" "+flux_dir+"/histos/"+"\n")
    wrapper.write("fi \n")

    wrapper.write("\ndate\n")
    wrapper.write("if [ -f "+temp_dir+fdfmchisto_output+" ];\n")
    wrapper.write("then\n")
    wrapper.write("   ifdh cp -D "+ temp_dir+fdfmchisto_output+" "+flux_dir+"/histos/"+"\n")
    wrapper.write("fi \n")

    wrapper.write("\ndate\n")
    wrapper.write("if [ -f "+temp_dir+ndglobeshisto_output+" ];\n")
    wrapper.write("then\n")
    wrapper.write("   ifdh cp -D "+ temp_dir+ndglobeshisto_output+" "+flux_dir+"/histos/"+"\n")
    wrapper.write("fi \n")

    wrapper.write("\ndate\n")
    wrapper.write("if [ -f "+temp_dir+fdglobeshisto_output+" ];\n")
    wrapper.write("then\n")
    wrapper.write("   ifdh cp -D "+ temp_dir+fdglobeshisto_output+" "+flux_dir+"/histos/"+"\n")
    wrapper.write("fi \n")

    if options.ppfx_options:
            wrapper.write("\ndate\n")
            wrapper.write("if [ -f "+temp_dir+ppfx_ndhisto_output+" ];\n")
            wrapper.write("then\n")
            wrapper.write("  ifdh cp -D "+ temp_dir+ppfx_ndhisto_output+" "+ppfx_hadron_dir+"\n")
            wrapper.write("fi \n")
            wrapper.write("\ndate\n")
            wrapper.write("if [ -f "+temp_dir+ppfx_fdhisto_output+" ];\n")
            wrapper.write("then\n")
            wrapper.write("  ifdh cp -D "+temp_dir+ppfx_fdhisto_output+" "+ppfx_hadron_dir+"\n")
            wrapper.write("fi\n")

    if options.alcoves:
      if options.aggregate_alcoves:
        wrapper.write("\ndate\n")
        wrapper.write("if [ -f "+temp_dir+aggregate_alc_output+" ];\n")
        wrapper.write("then\n")
        wrapper.write("   ifdh cp -D "+ temp_dir+aggregate_alc_output+" "+flux_dir+"/histos/"+"\n")
        wrapper.write("fi \n")
      else:
        wrapper.write("\ndate\n")
        wrapper.write("if [ -f "+temp_dir+ndhisto_output1+" ];\n")
        wrapper.write("then\n")
        wrapper.write("   ifdh cp -D "+ temp_dir+ndhisto_output1+" "+flux_dir+"/histos/"+"\n")
        wrapper.write("fi \n")

        wrapper.write("\ndate\n")
        wrapper.write("if [ -f "+temp_dir+fdhisto_output1+" ];\n")
        wrapper.write("then\n")
        wrapper.write("   ifdh cp -D "+ temp_dir+fdhisto_output1+" "+flux_dir+"/histos/"+"\n")
        wrapper.write("fi \n")

        wrapper.write("\ndate\n")
        wrapper.write("if [ -f "+temp_dir+ndhisto_output2+" ];\n")
        wrapper.write("then\n")
        wrapper.write("   ifdh cp -D "+ temp_dir+ndhisto_output2+" "+flux_dir+"/histos/"+"\n")
        wrapper.write("fi \n")

        wrapper.write("\ndate\n")
        wrapper.write("if [ -f "+temp_dir+fdhisto_output2+" ];\n")
        wrapper.write("then\n")
        wrapper.write("   ifdh cp -D "+ temp_dir+fdhisto_output2+" "+flux_dir+"/histos/"+"\n")
        wrapper.write("fi \n")

        wrapper.write("\ndate\n")
        wrapper.write("if [ -f "+temp_dir+ndhisto_output3+" ];\n")
        wrapper.write("then\n")
        wrapper.write("   ifdh cp -D "+ temp_dir+ndhisto_output3+" "+flux_dir+"/histos/"+"\n")
        wrapper.write("fi \n")

        wrapper.write("\ndate\n")
        wrapper.write("if [ -f "+temp_dir+fdhisto_output3+" ];\n")
        wrapper.write("then\n")
        wrapper.write("   ifdh cp -D "+ temp_dir+fdhisto_output3+" "+flux_dir+"/histos/"+"\n")
        wrapper.write("fi \n")



    wrapper.write("date\n") #Added -Pierce Weatherly
#    wrapper.write("echo 'ALL DONE'\n")
    wrapper.write("echo 'ALL DONE'\n") # for some reason, scripts are hanging now... exit? return?
    wrapper.close();
    os.chmod(script_filename,0777); #    os.chmod(script_filename,0777);
    os.system("ifdh cp "+script_filename+" "+dcache_script_filename)
    os.chmod(dcache_script_filename,0777); #    os.chmod(script_filename,0777);
    if ifdh_exists(dcache_script_filename):
      print "  Confirmed script is on dCache."
    else:
      print "  WARNING!!! Failure to copy script to dCache."

    if os.path.exists(script_filename):
            os.remove(script_filename)
    script_filename = dcache_script_filename
    print "\nScript Complete\n"
    #####################################################################################################################################
    #####################################################################################################################################
    #####################################################################################################################################

    # remove old files to prevent permissions conflicts
    logfile = log_dir + ntuple_output.split("/")[-1].replace(".root",".log").replace("_${padded_run_number}","_\$PROCESS");
#    logfile = log_dir + ntuple_output.split("/")[-1].replace(".root",".log").replace("_${padded_run_number}","_\${padded_run_number}");  #doesn't work....

    #these statements don't really do anything useful... may need to be moved up to when looping over macro
    """if ifdh_s.ls(logfile,0):                    #    if os.path.exists(logfile):
        ifdh_s.rm(logfile)                      #        os.remove(logfile)
    if ifdh_s.ls(ntuple_output,0):              #    if os.path.exists(ntuple_output):
        ifdh_s.rm(ntuple_output);               #        os.remove(ntuple_output);
    if ifdh_s.ls(dk2nu_output,0):               #    if os.path.exists(dk2nu_output):
        ifdh_s.rm(dk2nu_output);                #        os.remove(dk2nu_output);
    if ifdh_s.ls(ndhisto_output,0):             #    if os.path.exists(ndhisto_output):
        ifdh_s.rm(ndhisto_output);              #        os.remove(ndhisto_output);
    if ifdh_s.ls(fdhisto_output,0):             #    if os.path.exists(fdhisto_output):
        ifdh_s.rm(fdhisto_output);              #        os.remove(fdhisto_output);
    if ifdh_s.ls(ndfmchisto_output,0):          #    if os.path.exists(ndfmchisto_output):
        ifdh_s.rm(ndfmchisto_output);           #        os.remove(ndfmchisto_output);

    if(options.alcoves == True):
        if ifdh_s.ls(ndhisto_output1,0):        #        if os.path.exists(ndhisto_output1):
            ifdh_s.rm(ndhisto_output1);         #            os.remove(ndhisto_output1);
        if ifdh_s.ls(fdhisto_output1,0):        #        if os.path.exists(fdhisto_output1):
            ifdh_s.rm(fdhisto_output1);         #            os.remove(fdhisto_output1);
        if ifdh_s.ls(ndhisto_output2,0):        #        if os.path.exists(ndhisto_output2):
            ifdh_s.rm(ndhisto_output2);         #            os.remove(ndhisto_output2);
        if ifdh_s.ls(fdhisto_output2,0):        #        if os.path.exists(fdhisto_output2):
            ifdh_s.rm(fdhisto_output2);         #            os.remove(fdhisto_output2);
        if ifdh_s.ls(ndhisto_output3,0):        #        if os.path.exists(ndhisto_output3):
            ifdh_s.rm(ndhisto_output3);         #            os.remove(ndhisto_output3);
        if ifdh_s.ls(fdhisto_output3,0):        #        if os.path.exists(fdhisto_output3):
            ifdh_s.rm(fdhisto_output3);         #            os.remove(fdhisto_output3);
    if ifdh_s.ls(fdfmchisto_output,0):  	#    if os.path.exists(fdfmchisto_output):
        ifdh_s.rm(fdfmchisto_output);           #        os.remove(fdfmchisto_output);
    if ifdh_s.ls(ndglobeshisto_output,0):       #    if os.path.exists(ndglobeshisto_output):
        ifdh_s.rm(ndglobeshisto_output);        #        os.remove(ndglobeshisto_output);
    if ifdh_s.ls(fdglobeshisto_output,0):       #    if os.path.exists(fdglobeshisto_output):
        ifdh_s.rm(fdglobeshisto_output);        #        os.remove(fdglobeshisto_output);
    """

    print "Logfile: ",logfile
    # check if it is SL6 or SL7
    osver="SL%i"%int(float(platform.linux_distribution()[1]))
    print "OS",os
    # Submit the job
    if options.interactive:
	    print "type "+script_filename+" to execute"
    elif options.osg:
#	    os.system("jobsub_submit.py -N "+str(int(options.last_job)-int(options.first_job)+1)+" --resource-provides=usage_model=OFFSITE --OS="+osver+" --disk=9000MB --site=SU-OG --group=dune -L "+logfile+" file:///"+script_filename);
	    os.system("jobsub_submit.py -N "+str(int(options.last_job)-int(options.first_job)+1)+" --resource-provides=usage_model=OFFSITE --OS="+osver+" --disk=9000MB --site=Nebraska,Wisconsin,FNAL,MWT2,Clemson,Cornell --expected-lifetime 4h --group=dune -L "+logfile+" file:///"+script_filename);
#	    os.system("jobsub_submit.py --resource-provides=usage_model=OFFSITE --OS="+osver+" --disk=9000MB --site=Nebraska,Caltech,Wisconsin,MWT2 --group=dune -L "+logfile+" file:///"+script_filename);
#	    os.system("jobsub_submit.py --resource-provides=usage_model=OFFSITE --OS="+osver+" --disk=9000MB --site=FNAL --group=dune -L "+logfile+" file:///"+script_filename);
    else:
#	    jobsub_command = "jobsub_submit.py -N "+str(int(options.last_job)-int(options.first_job)+1)+" --resource-provides=usage_model=OPPORTUNISTIC --expected-lifetime 4h --OS="+osver+" --group=dune -L "+logfile+" file://"+script_filename;
# 100k potpf probably ok
	    jobsub_command = "jobsub_submit.py -N "+str(int(options.last_job)-int(options.first_job)+1)+" --resource-provides=usage_model=OPPORTUNISTIC --expected-lifetime 5h --memory 512MB --OS="+osver+" --group=dune -L "+logfile+" file://"+script_filename;
# 100k potpf Good
#	    jobsub_command = "jobsub_submit.py -N "+str(int(options.last_job)-int(options.first_job)+1)+" --resource-provides=usage_model=OPPORTUNISTIC --expected-lifetime 7h --memory 1000MB --OS="+osver+" --group=dune -L "+logfile+" file://"+script_filename;
# 250k potpf Good
#           jobsub_command = "jobsub_submit.py -N "+str(int(options.last_job)-int(options.first_job)+1)+" --resource-provides=usage_model=OPPORTUNISTIC --expected-lifetime 10h --memory 1200MB --OS="+osver+" --group=dune -L "+logfile+" file://"+script_filename;
# 500k pofpf OK
#	    jobsub_command = "jobsub_submit.py -N "+str(int(options.last_job)-int(options.first_job)+1)+" --resource-provides=usage_model=OPPORTUNISTIC --expected-lifetime 12h --memory 1200MB --OS="+osver+" --group=dune -L "+logfile+" file://"+script_filename;
# 1M   pofpf Ok.
#	    jobsub_command = "jobsub_submit.py -N "+str(int(options.last_job)-int(options.first_job)+1)+" --resource-provides=usage_model=OPPORTUNISTIC --expected-lifetime 60h --memory 1500MB --OS="+osver+" --group=dune -L "+logfile+" file://"+script_filename;

	    if options.xtest:
		    jobsub_command = "jobsub_submit.py -N "+str(int(options.last_job)-int(options.first_job)+1)+" --resource-provides=usage_model=OPPORTUNISTIC --expected-lifetime 1h --memory 500MB --OS="+osver+" --group=dune -L "+logfile+" file://"+script_filename;

            print "\n\n"+jobsub_command+"\n\n"

            if not options.test_script:
              os.system(jobsub_command)
    print "DONE"
