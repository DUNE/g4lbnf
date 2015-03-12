##################################################
##
## merge_histograms.py
##
## Laura Fields
## Jul 2014
##
## Merges many flux histogram files into one
##
###################################################

from optparse import OptionParser
import sys, os, subprocess, shutil, ROOT

def merge_histos(filevec,outfile):

    if len(filevec)==0:
        print "merge_hitsograms.py, mergehistos(): No files to merge."
        return;

    # find first good file
    first_file_index = -1
    
    for i in range(0,len(filevec)):
        file = filevec[i]
        in_tfile = ROOT.TFile(file);
        if not in_tfile.IsZombie():
            first_file_index = i
            break

    n_files = 1
    print "First file: "+str(first_file_index)
    output_histos = []
    for key in in_tfile.GetListOfKeys():
        if key.ReadObj().IsA().InheritsFrom("TH1"):
            output_histos.append(in_tfile.Get(key.GetName()).Clone())
            
    for i in range(first_file_index+1,len(filevec)):
        next_tfile = ROOT.TFile(filevec[i])
        if not next_tfile.IsZombie():
            n_files = n_files + 1
            for hist in output_histos:
                temphist = next_tfile.Get(hist.GetName())
                
                hist.Add(temphist)

    out_tfile = ROOT.TFile(outfile,"RECREATE");
    print "writign to "+outfile
    scale_factor = 1.0/n_files;
    for hist in output_histos:
        hist.Scale(scale_factor)
        hist.Write()
        
    return


def merge_globes(filevec,outfile):

    if len(filevec)==0:
        print "merge_histograms.py, merge_globes(): No files to merge."
        return;

    n_files = 0
            
    total_flux = []
    for i in range(501):
        total_flux.append([0,0,0,0,0,0,0])


    for i in range(0,len(filevec)):
        next_file = open(filevec[i])
        lines = next_file.readlines()
        next_file.close()

        flux = []
        problem_found = (len(lines)!=501)
        for line in lines:
            if len(line.split())!=7: 
                problem_found = True
            else:
                flux.append([float(line.split()[0]),float(line.split()[1]),float(line.split()[2]),float(line.split()[3]),float(line.split()[4]),float(line.split()[5]),float(line.split()[6])])
                               
        if not problem_found:
                n_files = n_files+1       
                for i in range(501):
                    total_flux[i][0] = flux[i][0]
                    for j in range(1,7):
                        total_flux[i][j] += flux[i][j]
            
    for i in range(501):
        for j in range(1,7):
            total_flux[i][j] = total_flux[i][j]/n_files

    out_file = open(outfile,"w");
    print "writign to "+outfile
    for i in range(501):
        for j in range(7):
            out_file.write(str(total_flux[i][j])+" ")
        out_file.write("\n")

    return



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
parser.add_option("-i", "--input_dir", dest="input_dir",
                  help="Input directory", default="/lbne/data/users/$USER/fluxfiles/g4lbne")
parser.add_option("-l","--location",dest="location",help="detector location",default="LBNEFD")
parser.add_option("-v","--version",dest="version",help="g4lbne version number",default="v3r3p5")

(options, args) = parser.parse_args()


if options.g4lbne_dir.find("$USER")>=0:
    options.g4lbne_dir = options.g4lbne_dir.replace("$USER",os.getenv("USER"));
if options.input_dir.find("$USER")>=0:
    options.input_dir = options.input_dir.replace("$USER",os.getenv("USER"));

physics_list = options.physics_list
print "Using GEANT4 physics list",physics_list

###################################################
#
# Determine G4LBNE Version
#
###################################################
#f = open(options.g4lbne_dir+"/CVS/Tag")
#lines = f.readlines();
#f.close()

#version = lines[0].strip()[1:]
version=options.version

###################################################
#
# Print options
#
###################################################
print "Using the g4lbne installed at",options.g4lbne_dir
print "Assuming each file corresponds to ",options.n_events,"protons on target."
print "Using macro "+options.macro
print "Using input:",options.input_dir
print "Using location:",options.location

###################################################
#
# Find files
#
###################################################
file_prefix = "histos_g4lbne_"+version+"_"+physics_list+"_"+options.macro+"_"+str(options.horn_current)+"kA";
flux_dir = options.input_dir+"/"+version+"/"+physics_list+"/"+options.macro+"/"+str(options.horn_current)+"kA/flux/"

plot_files = []
fastmc_files = []
globes_files = []
# to do: sort out how to merge globes files

for file in os.listdir(flux_dir+"/histos/"):

    if file.endswith("_"+options.location+".root"):
        plot_files.append(os.path.join(flux_dir+"/histos/",file));
    elif file.endswith("_"+options.location+"_fastmc.root"):
        fastmc_files.append(os.path.join(flux_dir+"/histos/",file));
    elif file.endswith("_"+options.location+"_globes_flux.txt"):
        globes_files.append(os.path.join(flux_dir+"/histos/",file));
    else:
        continue
    
print "Found "+str(len(plot_files))+" histograms to merge."
print "Found "+str(len(fastmc_files))+" fastmc files to merge."
print "Found "+str(len(globes_files))+" globes files to merge."

merge_histos(plot_files,flux_dir+"/"+file_prefix+"_"+options.location+".root");
merge_histos(fastmc_files,flux_dir+"/"+file_prefix+"_"+options.location+"_fastmc.root");
merge_globes(globes_files,flux_dir+"/"+file_prefix+"_"+options.location+"_globes_flux.txt");


"""
    //ntuple_output = file_prefix+"_"+str(i).zfill(3)+".root";
    //ndhisto_output = "histos_"+file_prefix+"_"+str(i)+"_LBNEND.root";
    //fdhisto_output = "histos_"+file_prefix+"_"+str(i)+"_LBNEFD.root";
    //ndfmchisto_output = "histos_"+file_prefix+"_"+str(i)+"_LBNEND_fastmc.root";
    //fdfmchisto_output = "histos_"+file_prefix+"_"+str(i)+"_LBNEFD_fastmc.root";
    //ndglobeshisto_output = "histos_"+file_prefix+"_"+str(i)+"_LBNEND_globes_flux.txt";
    //fdglobeshisto_output = "histos_"+file_prefix+"_"+str(i)+"_LBNEFD_globes_flux.txt";

    else:
        wrapper.write("ifdh cp "+flux_dir+ntuple_output+" "+ temp_dir+ntuple_output+"\n")
    # make histograms
    wrapper.write('root -q -b '+histomaker_macro+'\\(\\\"'+os.getenv("USER")+'\\\",\\\"'+version+'\\\",\\\"'+options.macro+'\\\",\\\"'+str(options.horn_current)+'kA\\\",\\\"LBNEND\\\",\\\"'+physics_list+'\\\",\\\"1\\\",\\\"'+str(i)+'\\\",\\\"'+str(options.n_events)+'\\\",\\\"'+on_grid+'\\\"\\)\n\n');
    wrapper.write('root -q -b '+histomaker_macro+'\\(\\\"'+os.getenv("USER")+'\\\",\\\"'+version+'\\\",\\\"'+options.macro+'\\\",\\\"'+str(options.horn_current)+'kA\\\",\\\"LBNEFD\\\",\\\"'+physics_list+'\\\",\\\"1\\\",\\\"'+str(i)+'\\\",\\\"'+str(options.n_events)+'\\\",\\\"'+on_grid+'\\\"\\)\n\n');

    wrapper.write("echo BLAH\n");
    wrapper.write("ls -lrt $_CONDOR_SCRATCH_DIR\n")

    wrapper.write("ifdh cp "+ temp_dir+ndhisto_output+" "+flux_dir+"/histos/"+ndhisto_output+"\n");
    wrapper.write("ifdh cp "+ temp_dir+fdhisto_output+" "+flux_dir+"/histos/"+fdhisto_output+"\n");
    wrapper.write("ifdh cp "+ temp_dir+ndfmchisto_output+" "+flux_dir+"/histos/"+ndfmchisto_output+"\n");
    wrapper.write("ifdh cp "+ temp_dir+fdfmchisto_output+" "+flux_dir+"/histos/"+fdfmchisto_output+"\n");
    wrapper.write("ifdh cp "+ temp_dir+ndglobeshisto_output+" "+flux_dir+"/histos/"+ndglobeshisto_output+"\n");
    wrapper.write("ifdh cp "+ temp_dir+fdglobeshisto_output+" "+flux_dir+"/histos/"+fdglobeshisto_output+"\n");

    wrapper.close();
    
    os.chmod(script_filename,0777);
    
    # remove old files to prevent permissions conflicts
    logfile = log_dir + os.path.basename(ntuple_output).replace(".root",".log");
    if os.path.exists(logfile):
        os.remove(logfile)
    if os.path.exists(ntuple_output):
        os.remove(ntuple_output);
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
        
    # Submit the job
    
    if options.interactive:
        print "type "+script_filename+" to execute"
    else:
        os.system("jobsub --opportunistic --OS SL6 -g -L "+logfile+" "+script_filename);

    print "DONE"
    
"""
