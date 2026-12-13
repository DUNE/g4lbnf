#!/bin/env python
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
## 20250416: Z Pavlovic) Added capability to submit and automatically setup jobs with g4lbnf/ppfx 
##                       compiled either with SL7 or AL9
## 20250222: Z Pavlovic) Complete rewrite of the script. Removed unnecessary parts,
##                       updated to run with current computing setup (works in AL9 
##                       with python3).
##                       Added options to replace commands in macro, and option to 
##                       rewrite the files in pnfs or pull dk2nu file and skip
##                       g4lbnf step.                       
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
def getOS(exefile):
    #return OS used to compile the exe (guessing based on compiler/spack usage)
    elf=subprocess.run(['objcopy','--dump-section','.comment=/dev/stdout', exefile], cwd=args.g4lbnf_dir, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    OS="Undefined"
    if ("GCC: (GNU) 6.4.0" in elf.stdout.decode()):
        OS="SL7"
    elif ("GCC: (Spack GCC) 12.2.0" in elf.stdout.decode()):
        OS="AL9"
    else:
        print("Failed to extract OS info from %s."%exefile)
        sys.exit(1)
    return OS

import argparse
import tarfile
import sys
import os
import subprocess
from datetime import datetime

examples='''Examples:
%(prog)s -m OfficialEngDesignSept2021 -f 1 -l 10
%(prog)s -m macros/OfficialEngDesignSept2021.mac -f 1 -l 10 -M antineutrino
%(prog)s -m OfficialEngDesignSept2021 -f 1 -l 10 -x /LBNF/parameters/setDouble Config BeamSigmaX 1 mm -J OfficialEngDesignSept2021_beam_width_1mm
'''
parser = argparse.ArgumentParser(description='Script to submit g4lbnf jobs.',epilog=examples,formatter_class=argparse.RawDescriptionHelpFormatter)
parser.add_argument("-d","--debug", action="store_true",
                    help="Debug mode. Just create scripts, macros without submitting the job.")
parser.add_argument("-J","--job-name",
                    help="By default is set to macro name.")
parser.add_argument("-o", "--output-dir", dest="output_dir",
                    help="Output directory (default %(default)s).", default="/pnfs/dune/scratch/users/%s/fluxfiles/g4lbne"%os.environ['USER'])
parser.add_argument("--overwrite-all", action="store_true",
                    help="Overwrite all existing files in output directory.")
parser.add_argument("--reuse-dk2nu",action="store_true",
                    help="Reuse any dk2nu files if they exist in output directory. Any downstream products will still be overwritten.")

parser_g4lbnf=parser.add_argument_group("g4lbnf configuration","")
parser_g4lbnf.add_argument("-g", "--g4lbnf-dir",
                           help="Top g4lbne directory (default %(default)s).", default=os.getcwd())          
parser_g4lbnf.add_argument("-V","--set-version",
                           help="Override the version tag (default is set to git describe). Has to be set if top dir is not git repository.")
parser_g4lbnf.add_argument("-p", "--physics-list",
                           default="QGSP_BERT",
                           help="Geant4 Physics List (default %(default)s).") 
parser_g4lbnf.add_argument("-m","--macro",
                            required=True,                    
                           help="Template macro file. Full path to macro or just the name of the macro. Checks in current and macros directories.")
parser_g4lbnf.add_argument("-M", "--mode",
                           default="neutrino",
                           help="Mode can be neutrino or antineutrino (default %(default)s).")
parser_g4lbnf.add_argument("-f","--first-job",type=int,
                           required=True)
parser_g4lbnf.add_argument("-l","--last-job",type=int,
                           required=True)
parser_g4lbnf.add_argument("-n","--n-events",type=int,
                           default=100000,
                           help="Number of events per job (POT) (default %(default)i)")
parser_g4lbnf.add_argument("-e","--extramuons",type=int,default=0,help="Number of additional muons to generate for every hadronic decay with a muon decay product. Default 0. If 2 is selected, then the number of muons is tripled for instance.")
parser_g4lbnf.add_argument("-x","--replace", action='append',nargs='*',default=[],
                           help="Replace a command in a macro with one given here. Note that if replacing horn current you need to make sure the mode is set consistently.")

parser_histo=parser.add_argument_group("Histogram configuration","Optionally make histograms for muon studies.")
parser_histo.add_argument("-c","--alcoves",action="store_true",
                          help="Option for generating nu flux histos restricted to muon alcoves.")
parser_histo.add_argument("-C","--aggregate-alcoves",action="store_true",
		          help="Aggregate the 6 histo files for alcoves into a single file. Implies -c.");

parser_ppfx=parser.add_argument_group("ppfx configuration","Optionally run ppfx.")
parser_ppfx.add_argument("-P", "--ppfx", action="store_true",
                         help="Run ppfx.")
parser_ppfx.add_argument("-X", "--ppfx-dir", dest="ppfx_dir",
                         help="Top ppfx directory (default %(default)s).", default=os.path.abspath("./ppfx"))
parser_ppfx.add_argument("--ppfx-exe", dest="ppfx_exe",
                         help="Name of ppfx exe file (default %(default)s).", default="doReweight_dk2nu_dunepip")

args = parser.parse_args()

###################################################
#
# Various checks and job setup
#
###################################################
#check options
if not args.mode in ["neutrino", "antineutrino"]:
    print("Mode needs to be neutrino or antineutrino")
    sys.exit(1)
if args.first_job>args.last_job:
    print("Last job needs to be bigger than first job.")
    sys.exit(1)

version="unknown"
res=subprocess.run(['git','describe'], cwd=args.g4lbnf_dir, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
if args.set_version:
    version=args.set_version
elif res.returncode==0:
    version=res.stdout.decode('utf-8').strip()
else:
    print("Can't get version from git. Set the g4lbnf version explicitly with -V option.")
    sys.exit(1)
              
job_tstamp=datetime.now().isoformat(timespec='seconds')
job_name={False: args.job_name, True: os.path.splitext(os.path.basename(args.macro))[0]}[args.job_name is None]
job_macro_input=args.macro
#check for all possible ways macro could be specified (current dir, macros dir, with or without extension)
for mac in [args.macro, args.macro+".mac", os.path.join("macros",args.macro), os.path.join("macros",args.macro+".mac")]:
    if os.path.isfile(mac):
        job_macro_input=mac
        break

job_macro=job_name+"_template.%i.mac"%(os.getpid())
job_script=job_name+"_wrapper.%i.sh"%(os.getpid())
job_tar_file="g4lbnf_jobfiles.%i.tar"%(os.getpid())
job_logfile=job_name+"_\$PROCESS.log"
job_output_dir=os.path.join(args.output_dir,version,args.physics_list,job_name,args.mode)

#Check how g4lbnf (and ppfx if used) were compiled
OS=getOS(os.path.join(args.g4lbnf_dir,"bin","g4lbnf"))
if (args.ppfx):
    ppfxOS=getOS(os.path.join(args.ppfx_dir,"bin",args.ppfx_exe))
    if (ppfxOS != OS):
        print("Mismatch in how g4lbnf and ppfx were compiled. Both should be compiled on SL7 or AL9.")
        print("g4lbnf: "+OS)
        print("ppfx: "+ppfxOS)
        sys.exit(1)

print("Using g4lbne version %s"%version)
print("Code compiled on %s. Will setup grid jobs accordingly."%OS)
print("Using macro %s as template"%job_macro_input)
print("Running %i jobs (runs %i to %i)"%(args.last_job-args.first_job+1,args.first_job,args.last_job))
print("Events per job %i"%args.n_events)
print("Number of extra muons %i"%args.extramuons) if args.extramuons>0 else None
print("Using GEANT4 physics list %s"%args.physics_list)
print("Output directory %s"%job_output_dir)
print("Creating alcove histograms") if (args.alcoves or args.aggregate_alcoves) else print("Not creating alcove histograms.")
print("Running ppfx (%s/%s)"%(args.ppfx_dir,args.ppfx_exe)) if (args.ppfx) else print("Not running ppfx")

###################################################
#
# Create directories 
#
###################################################
dir={"flux":    os.path.join(job_output_dir,"flux"),
     "histo":   os.path.join(job_output_dir,"flux/histos"),
     "macro":   os.path.join(job_output_dir,"macros"),
     "log":     os.path.join(job_output_dir,"logfiles",job_tstamp),
     "wrapper": os.path.join(job_output_dir,"wrappers",job_tstamp),
     "ppfx":    os.path.join(job_output_dir,"ppfx"),
     "stage":   os.path.join(args.g4lbnf_dir,"stage")
     }

for outdir in dir.values():
    if not os.path.exists(outdir):
        try:
            os.makedirs(outdir)
        except:
            print("Failed to create output directory %s"%outdir)
            sys.exit(1)

###################################################
#
# Check for existing files
#
###################################################
existing_files=[]
for run in range(args.first_job, args.last_job+1):
    for d in dir.values():
        existing_files.extend([os.path.join(d,f) for f in os.listdir(d) if "_%i_"%run in f or "_%05i."%run in f])

if (len(existing_files)>0 and (not args.overwrite_all ^ args.reuse_dk2nu)):
    print("There are existing files in %s with run numbers within this production range. (You can use debug (-d) to list them.)\n!!! You have to explicitly choose either --overwrite-all or --reuse-dk2nu (can't be none or both)!!!"%job_output_dir)
    if args.debug: print("\n".join(existing_files))
    os.rmdir(dir["wrapper"])
    os.rmdir(dir["log"])
    sys.exit(1)

for f in existing_files:
    if args.overwrite_all or (args.reuse_dk2nu and not (f.endswith(".dk2nu.root") or f.endswith(".mac"))):
        if args.debug: print("Removing %s"%f)
        os.remove(f)

###################################################
#
# Create template macro
#
###################################################
file_prefix = "g4lbne_"+version+"_"+args.physics_list+"_"+job_name+"_"+args.mode
file_prefix = os.path.join("$LOCAL_OUTPUT_DIR",file_prefix)
update_lines=args.replace
update_lines.extend([
                     ["/LBNF/output/OutputRootFileName",file_prefix],
                     ["/run/beamOn",str(args.n_events)]
                    ])
if (args.alcoves or args.aggregate_alcoves):
    update_lines.extend([["/LBNF/output/CreateAlcoveTrackingOutput","True"]])

lines_to_replace=len(update_lines)
override=[el[0] for el in update_lines]
found_lines=0
if args.debug: print("Updating following lines in the macro file:")
with open(job_macro_input,'r') as macro_in:
    with open(os.path.join(dir["stage"],job_macro),'w') as macro_out:
        for l in macro_in:
            outl=l
            if not l.strip() or l.strip()[0]=="#":
                continue
            elif any(el[0] in l for el in update_lines):
                for r in args.replace:
                    conds = [r[0] == l.split()[0] and "/LBNF/parameters" not in r[0],
                             "/LBNF/parameters" in r[0] and r[:3] == l.split()[:3]]
                    if any(conds):
                        if args.debug: print("\t"+" ".join(r))
                        found_lines+=1
                        outl=" ".join(r)+"\n"
            if "/LBNF/parameters/setDouble Config HornCurrent" in outl:
                splitline = outl.split()
                if args.mode=="neutrino":
                    splitline[3]=str(abs(float(splitline[3])))
                    outl=" ".join(splitline)+"\n"
                elif args.mode=="antineutrino":
                    splitline[3]=str(-abs(float(splitline[3])))
                    outl=" ".join(splitline)+"\n"
            macro_out.write(outl)

if found_lines != lines_to_replace:
    print("Failed to replace some of these lines in the macro! Line may be missing in the template macro or there is a typo. (only %i/%i replaced)"%(found_lines,lines_to_replace))
    for x in args.replace: print(" ".join(x))
    sys.exit(1)

###################################################
#
# Create tar file
#
###################################################
g4lbnf_list=["bin",
             "lib",
             "include",
             "gdml/TOP.gdml",
             "locations/etc/LBNElocations.txt",
             "ProductionScripts/data"]
stage_list=[job_macro]
ppfx_list=["setup.sh",
           os.path.join("bin",args.ppfx_exe),
           "lib",
           "scripts",
           "uncertainties",
           "data"]

with tarfile.open(os.path.join(dir["stage"],job_tar_file), mode='w') as outtar:
    for f in g4lbnf_list:
        outtar.add(os.path.join(args.g4lbnf_dir,f),arcname=f)
    for f in stage_list:
        outtar.add(os.path.join(dir["stage"],f),arcname=f)
    if args.ppfx:
        for f in ppfx_list:
            outtar.add(os.path.join(args.ppfx_dir,f),arcname=os.path.join("ppfx",f))

###################################################
#
# Create wrapper shell script
#
###################################################
ofstr='''
#!/bin/bash
date
echo "Running $0 on " ${HOSTNAME}
echo "Cluster: " ${CLUSTER}
echo "Process: " ${PROCESS}

export RUN_NUMBER=$((PROCESS+%(runoffset)s))
export LOCAL_OUTPUT_DIR=${_CONDOR_SCRATCH_DIR:-./}
export WORKDIR=${INPUT_TAR_DIR_LOCAL:-./}

echo "Run number: " $RUN_NUMBER
echo "Output directory: " $LOCAL_OUTPUT_DIR

export G4LBNEWORKDIR=${WORKDIR}
export LD_LIBRARY_PATH=${LD_LIBRARY_PATH}:${WORKDIR}/lib
if [ "%(OS)s" == "AL9" ]; then
  source /cvmfs/dune.opensciencegrid.org/dune-spack/spack-v0.23.0-fermi/BIWG/setup-env.sh
  spack env activate g4lbnf-geant4-10-4-3-gcc-12-2-0-cxx17-prof-almalinux9-x86_64_v2

else
  source /cvmfs/fermilab.opensciencegrid.org/products/common/etc/setups 
  source /cvmfs/dune.opensciencegrid.org/products/dune/setup_dune.sh
  source /cvmfs/larsoft.opensciencegrid.org/products/setup
  setup geant4 v4_10_3_p03b -q e15:prof
  setup fftw v3_3_6_pl2 -q prof
  setup python v2_7_14
  setup dk2nu v01_05_01b -q e15:prof
  setup ifdhc
fi

if [ -v INPUT_TAR_DIR_LOCAL ]; then
  find ${INPUT_TAR_DIR_LOCAL} -mindepth 1 -maxdepth 1 -type d -exec ln -s {} \;
  cp ${WORKDIR}/%(macro_template)s .
fi 

LOCAL_MACRO_FILE=%(macro_template)s
PADDED_RUN_NUMBER=$(printf "%%05d" ${RUN_NUMBER})
LOCAL_MACRO_FILE=${LOCAL_MACRO_FILE//_template./_${PADDED_RUN_NUMBER}.}
cp %(macro_template)s ${LOCAL_OUTPUT_DIR}/${LOCAL_MACRO_FILE}
sed -i "1i /LBNF/parameters/setString Config DetectorLocationsFile ${WORKDIR}/locations/etc/LBNElocations.txt" ${LOCAL_OUTPUT_DIR}/${LOCAL_MACRO_FILE}

sed -i "s/setRunID.*/setRunID ${RUN_NUMBER}/g" ${LOCAL_OUTPUT_DIR}/${LOCAL_MACRO_FILE}
sed -i "s/setRndmSeed.*/setRndmSeed ${RUN_NUMBER}/g" ${LOCAL_OUTPUT_DIR}/${LOCAL_MACRO_FILE}

CHECK=`ifdh ls %(dk2nu_outpath)s/ | grep "_${PADDED_RUN_NUMBER}.dk2nu.root"`
if [ -z "$CHECK" ]; then
  echo "Running g4lbnf"
  $WORKDIR/bin/g4lbnf --physicslist %(physics_list)s --extramuons %(extramuons)s ${LOCAL_OUTPUT_DIR}/${LOCAL_MACRO_FILE}
  COPY_BACK_DK2NU=1
else
  echo Skipping g4lbnf step.
  echo dk2nu file already exists in %(dk2nu_outpath)s
  ifdh cp -D $CHECK ${LOCAL_OUTPUT_DIR}
  COPY_BACK_DK2NU=0
fi

echo "Running makeFluxHistogramsL"
for LOC in "DUNEND" "DUNEFD"
do
  $WORKDIR/bin/makeFluxHistogramsL --user=${USER} --version=%(version)s --macro=%(macro)s --current=%(mode)s --location=${LOC} --physics_list=%(physics_list)s --n_files=1 --start_index=${RUN_NUMBER} --pot_per_file=%(n_events)s --on_grid=True
done

if [ "%(alcoves)s" == "True" -o "%(aggregate_alcoves)s" == "True" ]; then
  echo "Running makeFluxHistogramsAlcoveL"
  for ALC in 1 2 3
  do
    for LOC in "DUNEND" "DUNEFD"
    do
       $WORKDIR/bin/makeFluxHistogramsAlcoveL --user=${USER} --version=%(version)s --macro=%(macro)s --current=%(mode)s --location=${LOC} --physics_list=%(physics_list)s --n_files=1 --start_index=${RUN_NUMBER} --pot_per_file=%(n_events)s --on_grid=True --alcove=${ALC}
    done
  done
  if [ "%(aggregate_alcoves)s" == "True" ]; then
     echo "Running aggregateAlcoveFilesL"
     $WORKDIR/bin/aggregateAlcoveFilesL --user=${USER} --version=%(version)s --macro=%(macro)s --current=%(mode)s --location=${LOC} --physics_list=%(physics_list)s --n_files=1 --start_index=${RUN_NUMBER} --pot_per_file=%(n_events)s --on_grid=True
  fi
fi

if [ "%(ppfx)s" == "True" ]; then
  echo Running ppfx
  #not sure how to get the setup script run properly on grid. it uses hostname to figure out the setup and does not default to dune
  #source ppfx/setup.sh OPT
  #
  #setting up the relevant parts here, but will need an update if ppfx is updated
  export MODE=OPT
  export PPFX_DIR=$WORKDIR/ppfx
  export LD_LIBRARY_PATH=$PPFX_DIR/lib:$LD_LIBRARY_PATH
  if [ "%(OS)s" == "SL7" ]; then
    setup dk2nudata v01_10_00d -q e20:prof
    setup dk2nugenie v01_10_00d -q e20:prof
    setup fftw v3_3_4 -q prof
    setup boost v1_75_0 -q e20:prof
  fi
  for FILE in ${LOCAL_OUTPUT_DIR}/*dk2nu.root 
  do
    OUTPPFX=${FILE//dk2nu.root/ppfx.DUNEND.root}
    $WORKDIR/ppfx/bin/%(ppfx_exe)s $FILE $OUTPPFX $WORKDIR/ppfx/scripts/inputs_default.xml
    OUTPPFX=${FILE//dk2nu.root/ppfx.DUNEFD.root}
    $WORKDIR/ppfx/bin/%(ppfx_exe)s $FILE $OUTPPFX $WORKDIR/ppfx/scripts/inputs_default.xml
  done
fi

#Copy files back to output dir
for FILE in ${LOCAL_OUTPUT_DIR}/*; do
  if [ -f "$FILE" ]; then
    unset OUTDIR
    if [[ $FILE == *"histo"* ]]; then
      OUTDIR=%(histo_outpath)s
    elif [ $COPY_BACK_DK2NU -eq 1 ] && [[ $FILE == *"dk2nu"* ]]; then
      OUTDIR=%(dk2nu_outpath)s
    elif [ $COPY_BACK_DK2NU -eq 1 ] && [[ $FILE == *".mac" ]]; then
      OUTDIR=%(macro_outpath)s
    elif [[ $FILE == *"ppfx"* ]]; then
      OUTDIR=%(ppfx_outpath)s
    fi
    if [ ! -z "$OUTDIR" ]; then
      ifdh cp -D $FILE $OUTDIR
    fi
  fi
done

date
echo Done!
'''%{'runoffset':str(args.first_job),
     'macro_template':job_macro,
     'physics_list':args.physics_list,
     'version':version,
     'macro':job_name,
     'mode':args.mode,
     'n_events':args.n_events,
     'extramuons':args.extramuons,
     'alcoves':args.alcoves,
     'aggregate_alcoves':args.aggregate_alcoves,
     'ppfx':args.ppfx,
     'ppfx_exe':args.ppfx_exe,
     'ppfx_outpath': dir["ppfx"],
     'histo_outpath': dir["histo"],
     'macro_outpath': dir["macro"],
     'dk2nu_outpath': dir["flux"],
     'OS': OS
     }

with open(os.path.join(job_output_dir,"wrappers",job_tstamp,job_script),'w') as wrapper:
    wrapper.write(ofstr)

###################################################
#
# Submit command
#
###################################################
jobsub_command = "jobsub_submit"
if (OS=="SL7"):
    jobsub_command += " --singularity-image /cvmfs/singularity.opensciencegrid.org/fermilab/fnal-wn-sl7:latest"
jobsub_command += " -N %i --resource-provides=usage_model=OPPORTUNISTIC --expected-lifetime 12h --group=dune -L \"%s\" --tar_file_name=dropbox://%s file://%s"%(args.last_job-args.first_job+1,os.path.join(dir["log"],job_logfile), os.path.join(dir["stage"],job_tar_file), os.path.join(dir["wrapper"],job_script))
    
###################################################
#
# Submit and cleanup
#
###################################################

if args.debug:
    print("=====================")
    print("Running in debug mode")
    print("=====================")
    print("Generated template macro: %s"%os.path.join(dir["stage"],job_macro))
    print("Generated wrapper script: %s"%os.path.join(dir["wrapper"],job_script))
    print("Generated tar file: %s"%os.path.join(dir["stage"],job_tar_file))
    print("Submit command (not executed in debug mode):")
    print(jobsub_command)
else:
    print("Submitting jobs")
    print("===============")
    os.system(jobsub_command)
    os.remove(os.path.join(dir["stage"],job_macro))
    os.remove(os.path.join(dir["stage"],job_tar_file))

