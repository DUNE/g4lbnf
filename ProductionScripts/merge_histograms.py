##################################################
##
## merge_histograms.py
##
## Laura Fields
## Jul 2014
##
## Merges many flux histogram files into one
##
##
## Pierce Weatherly 20200710) Update to use xrootd and ifdh
##		    20220218) ifdh ls update
##
###################################################

from optparse import OptionParser
import sys, os, subprocess, shutil, ROOT, datetime, ifdh
#, XRootDPyFS

def remove_prefix(text, prefix):
    if text.startswith(prefix): # only modify the text if it starts with the prefix
         text = text.replace(prefix, "", 1) # remove one instance of prefix
    return text

def is_good_histo_file(myfile):
    # Check that file is not a zombie
    if myfile.IsZombie():
        return False
    # Check that numu flux is not empty
    keys = myfile.GetListOfKeys()
    if "numu_flux" in keys:
        if myfile.Get("numu_flux").Integral()>0:
            return True
    if "numu_flux_forplots" in keys:
        if myfile.Get("numu_flux_forplots").Integral()>0:
            return True
    return False

def dump_list(filevec,list_outfile):
    buff=sys.stdout
    print_statements = False
    if print_statements:
        print("  "+list_outfile)
        print(filevec)
        print("   ")

    ifdh_b = ifdh.ifdh()
    if len(filevec)==0:
        print("merge_hitsograms.py, dump_list(): No files to dump.")
        return;
    if os.path.isfile(list_outfile):	#Get Rid of file if it exists currently
      os.remove(list_outfile)

    use_system = True
    if use_system:
        os.system("touch "+list_outfile);
        for fname in filevec:
          input_xrootd_file = fname
          if print_statements:
            #print fname
            os.system("ifdh lss "+fname);
            print("   ")
          os.system("ifdh lss "+fname+" >> "+list_outfile); # use intermediate file, then use sed
        #done with for loop over files
        if options.use_xrootd:        # now temp file list is made, use sed:
            xrootd_substr = "root://fndca1.fnal.gov:1096/pnfs/fnal.gov/usr/"
            in_substr_pnfs = "/pnfs/"
            if input_flux_dir.startswith(in_substr_pnfs):
                input_xrootd_file = fname.replace(in_substr_pnfs,xrootd_substr);
                os.system("sed -i 's+"+in_substr_scratch+"+"+xrootd_substr+"+' "+list_outfile) # sed doesn't care what symbol you use after s: 's/a/b' is the same as 's+a+b'

    else:      # Old way, but I cannot get it to work --Pierce Weatherly 20220225
	    #    ifdh.lss(fname,0) no longer returns the file-size as the second argument. That currently isn't happening.
      filesize = -1 # Not used any more
      """with open(list_outfile,"w") as ff:
      for fname in filevec:
        input_xrootd_file = fname
        if options.use_xrootd:
            xrootd_substr = "root://fndca1.fnal.gov:1096/pnfs/fnal.gov/usr/"
            in_substr_scratch = "/pnfs/"
    	    # 20220218 -Pierce Weatherly
    	    # The below functionality apparently is not working in python, so it needs to be fixed.
            ifdhlss = ifdh_b.lss(fname,0);
            for junk in ifdhlss:
                filesize = junk[1]
            input_xrootd_file = fname.replace(in_substr_scratch,xrootd_substr);
        #print "          fsize: <", filesize,">"
        ff.write('%s %ld\n'% (input_xrootd_file,filesize) )"""
    # done with else not use_system
   
    print("Check ", list_outfile)
    return;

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



def merge_histosL_xrootd(listfile,outfile,nevents):
    scriptdir = os.path.abspath(sys.argv[0]+"/../.." )
    exec_mhxrd = scriptdir+"/ProductionScripts/merge_histosL"
    print("Using MERGE executable: "+exec_mhxrd)
    args0 = exec_mhxrd+" -o "+outfile+" -l "+listfile+" -p "+nevents
#    args = args0.split()
    args = args0
#    args = ("merge_histosL", "-o",outfile,"-l",listfile,"-p",nevents)
    #Try os.system(args)

    os.system(args) #use this
    return

def merge_histos(filevec,outfile):

    if len(filevec)==0:
        print("merge_hitsograms.py, mergehistos(): No files to merge.")
        return;

    # Temporary staging area
    #temppath = "/dune/data2/users/"+os.getenv("USER")+"/scratch/"
    #if not os.path.exists(temppath):
    #    os.makedirs(temppath)

    #for i in range (0,len(filevec)):
    #    tempfile = temppath + "/" +os.path.basename(filevec[i])
    #    shutil.copyfile(filevec[i],tempfile)

    # find first good file
    first_file_index = -1
    
    for i in range(0,len(filevec)):
        #tempfile = temppath + "/" +os.path.basename(filevec[i])

        input_xrootd_file = filevec[i]
        if options.use_xrootd:
            xrootd_substr = "root://fndca1.fnal.gov:1096/pnfs/fnal.gov/usr/"
            in_substr_scratch = "/pnfs/"
            input_xrootd_file = filevec[i].replace(in_substr_scratch,xrootd_substr);
            print("mh_test: ",input_xrootd_file)
#        in_tfile = ROOT.TFile(filevec[i]);
        in_tfile = ROOT.TFile(input_xrootd_file);
        if is_good_histo_file(in_tfile):
            first_file_index = i
            break

    n_files = 1

    print("First good file: "+str(first_file_index))

    last_time = datetime.datetime.now() 
    # Look through first file to find list of histograms that we should merge
    output_histos = []
    for key in in_tfile.GetListOfKeys():
        if key.ReadObj().IsA().InheritsFrom("TH1"):
            output_histos.append(in_tfile.Get(key.GetName()).Clone())
        # May want to Add the ND, FD positions stored in the TParameters, along with whatever is written in the files that are not histos.

    for i in range(first_file_index+1,len(filevec)):
        if i%50 == 0: 
            now = datetime.datetime.now()
            print("Merging file number",i,"; time to merge last 50 files:",now-last_time)
            last_time = now
        #tempfile = temppath + "/" +os.path.basename(filevec[i])

        input_xrootd_file = filevec[i]
        if options.use_xrootd:
            xrootd_substr = "root://fndca1.fnal.gov:1096/pnfs/fnal.gov/usr/"
            in_substr_scratch = "/pnfs/"
            input_xrootd_file = filevec[i].replace(in_substr_scratch,xrootd_substr);

#        next_tfile = ROOT.TFile(filevec[i])
        next_tfile = ROOT.TFile(input_xrootd_file)
        if is_good_histo_file(next_tfile):
            n_files = n_files + 1
            for hist in output_histos:
                temphist = next_tfile.Get(hist.GetName())
                hist.Add(temphist)
        next_tfile.Close()
        #os.remove(tempfile)
    out_tfile = ROOT.TFile(outfile,"RECREATE");
    print("writing to "+outfile)
    scale_factor = 1.0/n_files;
    for hist in output_histos:
        hist.Scale(scale_factor)
        hist.Write()
        
    return


def merge_globes(filevec,outfile):

    if len(filevec)==0:
        print("merge_histograms.py, merge_globes(): No files to merge.")
        return;

    n_files = 0
            
    total_flux = []
    for i in range(501):
        total_flux.append([0,0,0,0,0,0,0])

    #temppath = "/scratch/dune/"+os.getenv("USER")
    #if not os.path.exists(temppath):
    #    os.makedirs(temppath)

    print("merging",len(filevec),"globes files")
    last_time = datetime.datetime.now() 
    for i in range(0,len(filevec)):
        if i%50==0: 
            now = datetime.datetime.now()
            print("Merging file number",i,"; time since last print:",now-last_time)
            last_time = now

        #tempfile = temppath+"/"+os.path.basename(filevec[i])
        #shutil.copyfile(filevec[i],tempfile)
        next_file = open(filevec[i])
        lines = next_file.readlines()
        next_file.close()
        #os.remove(tempfile)

        flux = []
        problem_found = (len(lines)!=501)
        for line in lines:

            if len(line.split())!=7: 
                problem_found = True
            elif float(line.split()[0])>1 and float(line.split()[0])<5 and (float(line.split()[1])+float(line.split()[2])+float(line.split()[3])+float(line.split()[4])+float(line.split()[5])+float(line.split()[6]))==0.0:
                # make sure fluxes aren't all zero (by looking in peak)
                    problem_found = True
            else:
                flux.append([float(line.split()[0]),float(line.split()[1]),float(line.split()[2]),float(line.split()[3]),float(line.split()[4]),float(line.split()[5]),float(line.split()[6])])

        if not problem_found:
            n_files = n_files+1       
            for j in range(501):
                total_flux[j][0] = flux[j][0]
                for k in range(1,7):
                    total_flux[j][k] += flux[j][k]
            
    print("Number of good globes files found:",n_files)
    for i in range(501):
        for j in range(1,7):
            total_flux[i][j] = total_flux[i][j]/n_files

    out_file = open(outfile,"w");
    print("writing to "+outfile)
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
print("default g4lbne directory:",scriptdir)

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
                  help="neutrino or antineutrino mode", default="neutrino")
parser.add_option("-n", "--n_events", dest="n_events",
                  help="Number of events per job", default=100000)
# Have to go to using xrrotd
parser.add_option("-i", "--input_dir", dest="input_dir",
                  help="Input directory (ex. /pnfs/dune/scratch/users/$USER/fluxfiles/g4lbne", default="/pnfs/dune/scratch/users/$USER/fluxfiles/g4lbne")
parser.add_option("-x", "--use_xrootd", dest="use_xrootd",
		  help="Use XRootD for filestreaming", default=False)
#                  help="Input directory", default="root://fndca1.fnal.gov:1096/pnfs/fnal.gov/usr/dune/persistent/users/$USER/fluxfiles/g4lbne")

parser.add_option("-o", "--output_dir", dest="output_dir",
                  help="Output directory", default="/exp/dune/data/users/$USER/fluxfiles/g4lbne")
#parser.add_option("-l","--location",dest="location",help="detector location",default="LBNEFD")
parser.add_option("-l","--location",dest="location",help="detector location",default="DUNEFD")
parser.add_option("-v","--version",dest="version",help="g4lbne version number",default="v3r5p10")
# Added options to test input, force I/O directories directly. 
parser.add_option("-t","--test",dest="test",help="test script input only (True)",default=False)

parser.add_option("-q","--force_input_flux_dir",dest="force_input_flux_dir",
                  help="Force the input flux directory directly, ignoring version, physlist, user, macro, etc.",default="dummy")
parser.add_option("-w","--force_output_histo_dir",dest="force_output_flux_dir",
                  help="Force the output flux directory directly, ignoring version, physlist, user, macro, etc.",default="dummy")
parser.add_option("-c","--count_good_files",dest="count_good_files",
                  help="Count the nubmer of good files without mergering.",default=False)

parser.add_option("-a","--do_merge_histos",dest="do_merge_histos",help="Toggle to turn off merging regular histograms. Default is True.",default="True")
parser.add_option("-f","--do_merge_fastmc",dest="do_merge_fastmc",help="Toggle to turn off merging fastmc histograms. Default is True.",default="True")
parser.add_option("-b","--do_merge_globes",dest="do_merge_globes",help="Toggle to turn off merging globes files. Default is True.",default="True")

(options, args) = parser.parse_args()

if options.g4lbne_dir.find("$USER")>=0:
    options.g4lbne_dir = options.g4lbne_dir.replace("$USER",os.getenv("USER"));
if options.input_dir.find("$USER")>=0:
    options.input_dir = options.input_dir.replace("$USER",os.getenv("USER"));
if options.output_dir.find("$USER")>=0:
    options.output_dir = options.output_dir.replace("$USER",os.getenv("USER"));


physics_list = options.physics_list
print("Using GEANT4 physics list",physics_list)



###################################################
#
# Determine G4LBNE Version
#
###################################################
version=options.version

###################################################
#
# Print options
#
###################################################
print("Using the g4lbne installed at",options.g4lbne_dir)
print("Assuming each file corresponds to ",options.n_events,"protons on target.")
print("Using macro "+options.macro)
print("Using input location:",options.input_dir)
print("Using output location:",options.output_dir)
print("Using location:",options.location)
print("Regular Histogram Files will be merged: ",options.do_merge_histos)
print("Fastmc  Histogram Files will be merged: ",options.do_merge_fastmc)
print("Globes  Text Files will be merged:      ",options.do_merge_globes)

###################################################
#
# Find files
#
###################################################
file_prefix = "histos_g4lbne_"+version+"_"+physics_list+"_"+options.macro+"_"+options.mode;
input_flux_dir = options.input_dir+"/"+version+"/"+physics_list+"/"+options.macro+"/"+options.mode+"/flux/"
output_flux_dir = options.output_dir+"/"+version+"/"+physics_list+"/"+options.macro+"/"+options.mode+"/flux/"

#add in forced input and output directories
if (options.force_input_flux_dir != "dummy"):
    input_flux_dir = options.force_input_flux_dir
    print("Forced Input Location: ", input_flux_dir)

if (options.force_output_flux_dir != "dummy"):
    output_flux_dir = options.force_output_flux_dir
    print("Forced Output Location: ", output_flux_dir)

input_xrootd_dir = input_flux_dir
if options.use_xrootd:
    xrootd_substr = "root://fndca1.fnal.gov:1096/pnfs/fnal.gov/usr/"
    in_substr_scratch = "/pnfs/"
    if input_flux_dir.startswith(in_substr_scratch):
      input_xrootd_dir = input_flux_dir.replace(in_substr_scratch,xrootd_substr);
    else:
      options.use_xrootd = False
    print("Input XROOTD Directory: ",input_xrootd_dir)
    print("Re-Check input_flux_dir: ",input_flux_dir)

##	Proccess do_merge_... bools
do_merge_histos = True
do_merge_fastmc = True
do_merge_globes = True
if (options.do_merge_histos == "True"  or options.do_merge_histos == "true"  or options.do_merge_histos == "T" or options.do_merge_histos == "t"):
  do_merge_histos = True
if (options.do_merge_histos == "False" or options.do_merge_histos == "false" or options.do_merge_histos == "F" or options.do_merge_histos == "f"):
  do_merge_histos = False
if (options.do_merge_fastmc == "True"  or options.do_merge_fastmc == "true"  or options.do_merge_fastmc == "T" or options.do_merge_fastmc == "t"):
  do_merge_fastmc = True
if (options.do_merge_fastmc == "False" or options.do_merge_fastmc == "false" or options.do_merge_fastmc == "F" or options.do_merge_fastmc == "f"):
  do_merge_fastmc = False
if (options.do_merge_globes == "True"  or options.do_merge_globes == "true"  or options.do_merge_globes == "T" or options.do_merge_globes == "t"):
  do_merge_globes = True
if (options.do_merge_globes == "False" or options.do_merge_globes == "false" or options.do_merge_globes == "F" or options.do_merge_globes == "f"):
  do_merge_globes = False

###################################################
#
# test input options
#
###################################################
if options.test:
   print(" ") 
   print(" ") 
   print("	Test complete for merge_histograms.py")
   print(" ") 
   print(" ") 
   sys.exit()  # 

ifdh_s = ifdh.ifdh()

if not os.path.exists(output_flux_dir):
    os.makedirs(output_flux_dir)

plot_files = []
fastmc_files = []
globes_files = []

#for file in os.listdir(input_flux_dir+"/histos/"):
#for file in ifdh_s.ifdh_ls(self,input_flux_dir+"/histos/"):
for file in ifdh_s.ls(input_flux_dir+"/histos/",1):
    if file.endswith("_"+options.location+".root"):
        plot_files.append(os.path.join(input_flux_dir+"/histos/",file));
    elif file.endswith("_"+options.location+"_fastmc.root"):
        fastmc_files.append(os.path.join(input_flux_dir+"/histos/",file));
    elif file.endswith("_"+options.location+"_globes_flux.txt"):
        globes_files.append(os.path.join(input_flux_dir+"/histos/",file));
    else:
        continue    
    
print("Found "+str(len(plot_files))+" histograms to merge.")
if not do_merge_histos:
  print("    However, regular histogram files will not be merged.")
print("Found "+str(len(fastmc_files))+" fastmc files to merge.")
if not do_merge_fastmc:
  print("    However, fastmc histogram files will not be merged.")
print("Found "+str(len(globes_files))+" globes files to merge.")
if not do_merge_globes:
  print("    However, globes files will not be merged.")

if options.count_good_files:
   sys.exit()  #

print("blah")
# plot_files is vector, output is output...
if do_merge_histos:
  print("Begining Histogram Merger")
  tmp_dump_list = output_flux_dir+file_prefix+"_"+options.location+".filelist.txt"
  tmp_outfile = output_flux_dir+file_prefix+"_"+options.location+".root"
  dump_list(plot_files,tmp_dump_list);
  merge_histosL_xrootd(tmp_dump_list,tmp_outfile,options.n_events);

# Fast MC Files
if do_merge_fastmc:
  print("Begining fastmc Merger")
  tmp_dump_list_fmc = output_flux_dir+file_prefix+"_"+options.location+"_fastmc.filelist.txt"
  tmp_outfile_fmc = output_flux_dir+file_prefix+"_"+options.location+"_fastmc.root"
  dump_list(fastmc_files,tmp_dump_list_fmc);
  merge_histosL_xrootd(tmp_dump_list_fmc,tmp_outfile_fmc,options.n_events);

#Merge Globes Files
if do_merge_globes:
  print("Begining globes Merger")
  merge_globes(globes_files,output_flux_dir+file_prefix+"_"+options.location+"_globes_flux.txt");

#merge_histos(plot_files,output_flux_dir+file_prefix+"_"+options.location+".root");
#merge_histos(fastmc_files,output_flux_dir+file_prefix+"_"+options.location+"_fastmc.root");
