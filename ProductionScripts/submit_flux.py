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
###################################################

from optparse import OptionParser
import sys, os, subprocess, shutil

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
parser.add_option("-c", "--horn_current", dest="horn_current",
                  help="Horn Current in kA", default=200)
parser.add_option("-n", "--n_events", dest="n_events",
                  help="Number of events per job", default=100000)
parser.add_option("-f", "--first_job", dest="first_job",
                  help="First job number", default="1")
parser.add_option("-l", "--last_job", dest="last_job",
                  help="Last job number", default="1")
parser.add_option("-o", "--output_dir", dest="output_dir",
                  help="Output directory", default="/lbne/data/users/$USER/fluxfiles/g4lbne")
parser.add_option("-v", "--interactive", dest="interactive",action="store_true",
                  help="Run interactively", default=False)
parser.add_option("-s", "--histsonly", dest="histsonly",action="store_true",help="Generate histograms from previously generate flux",default=False)
parser.add_option("-t", "--notuples", dest="notuples",action="store_true",help="Don't write ntuple output",default=False)
parser.add_option("-k", "--keepcurrent", dest="keepcurrent",action="store_true",help="Keep the horn current magnitude in the original template macro; polarity will still be changed",default=False)
parser.add_option("-x","--detx",dest="detx",action="append",help="X position in cm from MCZero of position where you want flux calculated (optional -- ND and FD fluxes are always calculated) Can be used multiple times",type="float")
parser.add_option("-y","--dety",dest="dety",action="append",help="See detx usage",type="float")
parser.add_option("-z","--detz",dest="detz",action="append",help="see detz usage",type="float")

(options, args) = parser.parse_args()


if options.g4lbne_dir.find("$USER")>=0:
    options.g4lbne_dir = options.g4lbne_dir.replace("$USER",os.getenv("USER"));
if options.output_dir.find("$USER")>=0:
    options.output_dir = options.output_dir.replace("$USER",os.getenv("USER"));

###################################################
#
# Check validity of specified options
#
###################################################
g4lbne_executable=options.g4lbne_dir+"/g4lbne";
if not os.path.exists(g4lbne_executable):
    print "ERROR: I can't find a g4lbne executable at "+g4lbne_executable
    sys.exit()

g4lbne_setup=options.g4lbne_dir+"/setups/setup_g4lbne_fnal.sh"
if not os.path.exists(g4lbne_setup):
    print "ERROR: I can't find a g4lbne setup script at "+g4lbne_setup
    sys.exit()
    
macro_template = options.g4lbne_dir+"/macros/"+options.macro+".mac"
if options.macro.startswith("Optimizations"):
    splitmacro = options.macro.split("-")
    print splitmacro
    macro_template = options.g4lbne_dir+"/macros/Optimizations/"+splitmacro[1]+"/"+splitmacro[1]+"_"+splitmacro[2]+".mac"
if not os.path.exists(macro_template):
    print "ERROR: I can't find a macro at "+macro_template
    sys.exit()

histomaker_macro=options.g4lbne_dir+"/ProductionScripts/makeFluxHistograms.C";
if not os.path.exists(histomaker_macro):
    print "ERROR: I can't find a histogram macro at "+histomaker_macro
    sys.exit()

#input_card = options.g4lbne_dir+"/inputs/"+options.input+".input"
#if not os.path.exists(macro_template):
#    print "I can't find an input card at at "+input_card
#    sys.exit()

physics_list = options.physics_list
print "Using GEANT4 physics list",physics_list

if options.detx == None: options.detx = []
if options.dety == None: options.dety = []
if options.detz == None: options.detz = []

if len(options.detx) != len(options.dety) or len(options.detx) != len(options.detz) or len(options.dety) != len(options.detz):
    print "ERROR: You must specify an equal number of x,y & z detector positions"
    sys.exit()

for pos in range(len(options.detx)):
    print "Flux will be calculated at position: (",options.detx[pos],",",options.dety[pos],",",options.detz[pos],")"

###################################################
#
# Determine G4LBNE Version
#
###################################################
#f = open(options.g4lbne_dir+"/CVS/Tag")
#lines = f.readlines();
#f.close()

#version = lines[0].strip()[1:]
version="v3r3p7"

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
#print "Using input card:",input_card
print "Output will be written to:",options.output_dir
if options.histsonly:
    print "Generating histograms only, from previously generated flux"
if options.notuples:
    print "Will only write histogram output -- no nutples"


###################################################
#
# Create Directories
#
###################################################
macro_dir = options.output_dir+"/"+version+"/"+physics_list+"/"+options.macro+"/"+str(options.horn_current)+"kA/macros/"
flux_dir = options.output_dir+"/"+version+"/"+physics_list+"/"+options.macro+"/"+str(options.horn_current)+"kA/flux/"
log_dir = options.output_dir+"/"+version+"/"+physics_list+"/"+options.macro+"/"+str(options.horn_current)+"kA/logfiles/"

# executables have to go on /app
macro_dir = macro_dir.replace("lbne/data2","lbne/app")
macro_dir = macro_dir.replace("lbne/data","lbne/app")

print "Creating",macro_dir
if not os.path.exists(macro_dir):
    os.makedirs(macro_dir)
print "Creating",flux_dir
if not os.path.exists(flux_dir):
    os.makedirs(flux_dir)
if not os.path.exists(flux_dir+"/histos/"):
    os.makedirs(flux_dir+"/histos/")
print "Creating",log_dir
if not os.path.exists(log_dir):
    os.makedirs(log_dir)

if not os.path.exists(macro_dir):
    print "ERROR: could not create macro directory: "+macro_dir
    sys.exit()

if not os.path.exists(flux_dir):
    print "ERROR: could not create flux directory: "+flux_dir
    sys.exit()

if not os.path.exists(log_dir):
    print "ERROR: could not create log directory: "+log_dir
    sys.exit()

os.chmod(macro_dir,0777)
os.chmod(flux_dir,0777)
os.chmod(flux_dir+"/histos/",0777)
os.chmod(log_dir,0777)
    
temp_dir = " "
if not options.interactive:
    temp_dir = "$_CONDOR_SCRATCH_DIR/"

###################################################
#
# Loop over requested jobs
#
###################################################
file_prefix = "g4lbne_"+version+"_"+physics_list+"_"+options.macro+"_"+str(options.horn_current)+"kA"
for i in range(int(options.first_job),int(options.last_job)+1):

    if not options.histsonly:
        # Write macro file
        oldmac = open(macro_template)    
        new_macro_filename = macro_dir+os.path.basename(macro_template).replace(".mac","_"+str(i).zfill(3)+".mac")
        newmac = open(new_macro_filename, 'w')
        horn_current_set = False
        for s in oldmac.xreadlines():
            if s.find("/LBNE/output/OutputNtpFileName")>=0:
                newmac.write("/LBNE/output/OutputNtpFileName "+temp_dir+file_prefix+"\n")
            elif s.find("/LBNE/output/OutputDk2NuFileName")>=0:
                newmac.write("/LBNE/output/OutputDk2NuFileName "+temp_dir+file_prefix+"_Dk2Nu\n")
            elif s.find("/LBNE/rndm/setRndmSeed")>=0:
                newmac.write("/LBNE/rndm/setRndmSeed "+str(i)+"\n")
            elif s.find("/LBNE/run/setRunID")>=0:
                newmac.write("/LBNE/run/setRunID "+str(i)+"\n")
            elif s.find("/LBNE/run/NEvents")>=0:
                newmac.write("/LBNE/run/NEvents "+str(options.n_events)+"\n")
            elif s.find("/LBNE/det/seHornCurrent")>=0:
                if options.keepcurrent:
                    splitline = s.split()
                    print "HORNCURRENT",options.horn_current,"SPLITLINE1",splitline[1]
                    print "HC<0",float(options.horn_current) < 0
                    if float(options.horn_current) < 0 and not splitline[1].strip().startswith("-"):
                        newmac.write("/LBNE/det/seHornCurrent "+"-"+splitline[1]+" \n")
                        print "BLLLLL"
                    elif float(options.horn_current) > 0 and splitline[1].startswith("-"):
                        newmac.write("/LBNE/det/seHornCurrent "+splitline[1][1:]+" \n")
                    else:
                        newmac.write(s)
                else:
                    newmac.write("/LBNE/det/seHornCurrent "+str(options.horn_current)+" kA \n")             
                horn_current_set = True
            else:
                newmac.write(s);

        if not horn_current_set:
            print "ERROR: The macro "+macro_template+" does set the horn current; please add a line such as /LBNE/det/seHornCurrent 200 kA to your macro template"
            sys.exit()

    # Write the script that will run on the grid
    script_filename = macro_dir+os.path.basename(macro_template).replace(".mac","_"+str(i).zfill(3)+".sh")
    wrapper = open(script_filename, 'w')

    wrapper.write("source "+g4lbne_setup+" \n\n")

    on_grid = "true";
    if(options.interactive):
        on_grid = "false";

    if not options.histsonly:
        wrapper.write(g4lbne_executable+" --physicslist "+physics_list+" "+new_macro_filename+'\n\n')

    # copy the output
    ntuple_output = file_prefix+"_"+str(i).zfill(3)+".root";
    dk2nu_output = file_prefix+"_Dk2Nu_"+str(i).zfill(3)+".root";
    ndhisto_output = "histos_"+file_prefix+"_"+str(i)+"_LBNEND.root";
    fdhisto_output = "histos_"+file_prefix+"_"+str(i)+"_LBNEFD.root";
    ndfmchisto_output = "histos_"+file_prefix+"_"+str(i)+"_LBNEND_fastmc.root";
    fdfmchisto_output = "histos_"+file_prefix+"_"+str(i)+"_LBNEFD_fastmc.root";
    ndglobeshisto_output = "histos_"+file_prefix+"_"+str(i)+"_LBNEND_globes_flux.txt";
    fdglobeshisto_output = "histos_"+file_prefix+"_"+str(i)+"_LBNEFD_globes_flux.txt";
    userhisto_output = []
    userfmchisto_output = []
    userglobeshisto_output = []
    for pos in range(len(options.detx)):
        userhisto_output.append("histos_"+file_prefix+"_"+str(i)+"_USER"+str(pos)+".root")
        userfmchisto_output.append("histos_"+file_prefix+"_"+str(i)+"_USER"+str(pos)+"_fastmc.root")
        userglobeshisto_output.append("histos_"+file_prefix+"_"+str(i)+"_USER"+str(pos)+"_globes_flux.root")
    
    print "NOTUPLES:", options.notuples
    print "HISTSONLY:",options.histsonly

    if not options.histsonly and not options.notuples:
        wrapper.write("ifdh cp --force=expgridftp "+ temp_dir+ntuple_output+" "+flux_dir+ntuple_output+"\n")
        wrapper.write("ifdh cp "+ temp_dir+dk2nu_output+" "+flux_dir+dk2nu_output+"\n")

    # make histograms
    wrapper.write('root -q -b '+histomaker_macro+'\\(\\\"'+os.getenv("USER")+'\\\",\\\"'+version+'\\\",\\\"'+options.macro+'\\\",\\\"'+str(options.horn_current)+'kA\\\",\\\"LBNEND\\\",\\\"'+physics_list+'\\\",\\\"1\\\",\\\"'+str(i)+'\\\",\\\"'+str(options.n_events)+'\\\",\\\"'+on_grid+'\\\"\\)\n\n');
    wrapper.write('root -q -b '+histomaker_macro+'\\(\\\"'+os.getenv("USER")+'\\\",\\\"'+version+'\\\",\\\"'+options.macro+'\\\",\\\"'+str(options.horn_current)+'kA\\\",\\\"LBNEFD\\\",\\\"'+physics_list+'\\\",\\\"1\\\",\\\"'+str(i)+'\\\",\\\"'+str(options.n_events)+'\\\",\\\"'+on_grid+'\\\"\\)\n\n');
    for pos in range(len(options.detx)):
        wrapper.write('root -q -b '+histomaker_macro+'\\(\\\"'+os.getenv("USER")+'\\\",\\\"'+version+'\\\",\\\"'+options.macro+'\\\",\\\"'+str(options.horn_current)+'kA\\\",\\\"USER'+str(pos)+'\\\",\\\"'+physics_list+'\\\",\\\"1\\\",\\\"'+str(i)+'\\\",\\\"'+str(options.n_events)+'\\\",\\\"'+on_grid+'\\\",\\\"'+str(options.detx[pos])+'\\\",\\\"'+str(options.dety[pos])+'\\\",\\\"'+str(options.detz[pos])+'\\\"\\)\n\n');

    wrapper.write("ls -lrt $_CONDOR_SCRATCH_DIR\n")

    wrapper.write("ifdh cp --force=expgridftp "+ temp_dir+ndhisto_output+" "+flux_dir+"/histos/"+ndhisto_output+"\n");
    wrapper.write("ifdh cp --force=expgridftp "+ temp_dir+fdhisto_output+" "+flux_dir+"/histos/"+fdhisto_output+"\n");
    wrapper.write("ifdh cp --force=expgridftp "+ temp_dir+ndfmchisto_output+" "+flux_dir+"/histos/"+ndfmchisto_output+"\n");
    wrapper.write("ifdh cp --force=expgridftp "+ temp_dir+fdfmchisto_output+" "+flux_dir+"/histos/"+fdfmchisto_output+"\n");
    wrapper.write("ifdh cp --force=expgridftp "+ temp_dir+ndglobeshisto_output+" "+flux_dir+"/histos/"+ndglobeshisto_output+"\n");
    wrapper.write("ifdh cp --force=expgridftp "+ temp_dir+fdglobeshisto_output+" "+flux_dir+"/histos/"+fdglobeshisto_output+"\n");
    for pos in range(len(options.detx)):
        wrapper.write("ifdh cp --force=expgridftp "+ temp_dir+userhisto_output[pos]+" "+flux_dir+"/histos/"+userhisto_output[pos]+"\n");
        wrapper.write("ifdh cp --force=expgridftp "+ temp_dir+userfmchisto_output[pos]+" "+flux_dir+"/histos/"+userfmchisto_output[pos]+"\n");
        wrapper.write("ifdh cp --force=expgridftp "+ temp_dir+userglobeshisto_output[pos]+" "+flux_dir+"/histos/"+userglobeshisto_output[pos]+"\n");


    wrapper.close();
    
    os.chmod(script_filename,0777);
    
    # remove old files to prevent permissions conflicts
    logfile = log_dir + os.path.basename(ntuple_output).replace(".root",".log");
    if os.path.exists(logfile):
        os.remove(logfile)
    if os.path.exists(ntuple_output):
        os.remove(ntuple_output);
    if os.path.exists(dk2nu_output):
        os.remove(dk2nu_output);
    if os.path.exists(ndhisto_output):
        os.remove(ndhisto_output);
    if os.path.exists(fdhisto_output):
        os.remove(fdhisto_output);
    if os.path.exists(ndfmchisto_output):
        os.remove(ndfmchisto_output);
    if os.path.exists(fdfmchisto_output):
        os.remove(fdfmchisto_output);
    if os.path.exists(ndglobeshisto_output):
        os.remove(ndglobeshisto_output);
    if os.path.exists(fdglobeshisto_output):
        os.remove(fdglobeshisto_output);
    for pos in range(len(options.detx)):
        if os.path.exists(userhisto_output[pos]):
            os.remove(userhisto_output[pos])
        if os.path.exists(userfmchisto_output[pos]):
            os.remove(userfmchisto_output[pos])
        if os.path.exists(userglobeshisto_output[pos]):
            os.remove(userglobeshisto_output[pos])
        
    # Submit the job
    
    if options.interactive:
        print "type "+script_filename+" to execute"
    else:
#        stat_code = os.system("jobsub_submit.py  -M --resource-provides=usage_model=OPPORTUNISTIC --OS=SL6 --group=lbne file:///`pwd`/monitoring_test.sh --opportunistic --OS=SL6 -g -L "+logfile+" "+script_filename);
        os.system("jobsub_submit.py --use_gftp --resource-provides=usage_model=OPPORTUNISTIC --OS=SL6 --group=lbne -L "+logfile+" file:///"+script_filename);

    print "DONE"
    
