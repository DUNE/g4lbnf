#!/bin/env python

import argparse
import yaml
import os
import sys
import subprocess

script_dir = os.path.dirname(os.path.realpath(__file__))

def is_number(s):
    try:
        float(s)
        return True
    except ValueError:
        return False

examples='''Examples:
\tList available systematics yaml file
\t\t%(prog)s -L
\tSubmit 10 jobs for Beam Offset X systematic based on OfficialEngDesignSept2021_sysvar.mac macro
\t\t%(prog)s -f 1 -l 10 -m macros/OfficialEngDesignSept2021_sysvar.mac -S "Beam Offset X"
\tSubmit 10 jobs for Beam Offset X systematic based on OfficialEngDesignSept2021_sysvar.mac macro with -2 sigma deviation
\t\t%(prog)s -f 1 -l 10 -m macros/OfficialEngDesignSept2021_sysvar.mac -S "Beam Offset X" -s 2
\tSubmit 100 jobs for all systematics defined in yaml file, based on OfficialEngDesignSept2021_sysvar.mac
\t\t%(prog)s -f 1 -l 100 -m macros/OfficialEngDesignSept2021_sysvar.mac
'''
parser = argparse.ArgumentParser(description='Script to submit g4lbnf systematic runs.',epilog=examples,formatter_class=argparse.RawDescriptionHelpFormatter)
parser.add_argument("-d","--debug", action="store_true",
                    help="Debug mode. Just print out the commands without submitting the job.")
parser.add_argument("-D","--pass-debug", action="store_true",
                    help="Debug mode. Run the submit_flux.py commands with --debug flag.")
parser.add_argument("-L","--list-sys", action="store_true",
                    help="List all systematics contained in the yaml file.")
parser.add_argument("-y","--yaml-file", default=os.path.join(script_dir, "systematic_variations.yaml"),
                    help="Yaml file with systematics definitions (default %(default)s).")
parser.add_argument("-S","--systematic", action="append",
                    help="Run jobs for specified systematic. Otherwise submits jobs for all systematics defined in the yaml file. Option can be given multiple times to run multiple systematics.")
parser.add_argument("-s","--sigma", default=1, type=float,
                    help="How many sigmas to offset each systematic. (default %(default)1.1f)")

parser_sf=parser.add_argument_group("Options passed to submit_flux.py script")
parser_sf.add_argument("-o", "--output-dir", dest="output_dir",
                    help="Output directory.")
parser_sf.add_argument("--overwrite-all", action="store_true",
                    help="Overwrite all existing files in output directory.")
parser_sf.add_argument("--reuse-dk2nu",action="store_true",
                    help="Reuse any dk2nu files if they exist in output directory. Any downstream products will still be overwritten.")
parser_sf.add_argument("-V","--set-version",
                    help="Override the version tag (default is set to git describe). Has to be set if top dir is not git repository.")
parser_sf.add_argument("-p", "--physics-list",
                    default="QGSP_BERT",
                    help="Geant4 Physics List (default %(default)s).") 
parser_sf.add_argument("-m","--macro-file", required="-L" not in sys.argv and "--list-sys" not in sys.argv,
                    help="Template macro file.")
parser_sf.add_argument("-M", "--mode",
                    default="neutrino",
                    help="Mode can be neutrino or antineutrino (default %(default)s).")
parser_sf.add_argument("-f","--first-job",type=int,
                    required="-L" not in sys.argv and "--list-sys" not in sys.argv)
parser_sf.add_argument("-l","--last-job",type=int,
                    required="-L" not in sys.argv and "--list-sys" not in sys.argv)
parser_sf.add_argument("-n","--n-events",type=int,
                    default=100000,
                    help="Number of events per job (POT) (default %(default)i)")
parser_sf.add_argument("-e","--extramuons",type=int,default=0,help="Number of additional muons to generate for every hadronic decay with a muon decay product. Default 0. If 2 is selected, then the number of muons is tripled for instance.")
parser_sf.add_argument("-c","--alcoves", action="store_true",
                       help="Option for generating nu flux histos restricted to muon alcoves.")
parser_sf.add_argument("-C","--aggregate-alcoves", action="store_true",
		       help="Aggregate the 6 histo files for alcoves into a single file. Implies -c.");

args = parser.parse_args()
basecmd="python "+os.path.join(script_dir, "submit_flux.py")+" "
#pass all submit_flux.py arguments
for action in parser_sf._group_actions:
    if getattr(args,action.dest):
        basecmd+=f"{action.option_strings[0]} "
        if action.nargs!=0:
            basecmd+=f"{getattr(args,action.dest)} "

allsubmitcmds={}
allbeamsys=[]

yamlfile = args.yaml_file

if args.list_sys:
    try:
        with open(yamlfile, 'r') as file:
            data = yaml.safe_load(file)
            print("Systematic uncertainty                Enabled")
            print("-"*48)
            for beamsys, bsconf in data.items():
                enabled=False if "enabled" in bsconf and bsconf["enabled"]==False else True
                print(f"{beamsys:40s}{enabled}")
            print("-"*48)
            print(f"{len(data)} systematics defined in {yamlfile}")
    except:
        print(f"Failed to read {yamlfile}")
        sys.exit(1)

    sys.exit()

#parse the template macro file 
templatecmds={}
with open(args.macro_file) as file:
    for i,l in enumerate(file):
        rcl=l.split("#")[0].strip().split() #remove comments
        if len(rcl)==0:
            continue
        cmd=rcl[0]
        arg=rcl[1:]
        if "parameters" in cmd or "addComponent" in cmd: #for commands that look like /LBNF/parameters/setXXX FOLDER VAR VALUE [UNIT]
            cmd=" ".join(rcl[:3])
            arg=rcl[3:]
        if cmd in templatecmds:
            print(f"Line {i+1}: {cmd} already present in {args.macro_file}. Each command should be present only once.")
            sys.exit(1)
        templatecmds[cmd]=[] if len(rcl)==1 else arg

if args.debug:
    print("Parsed template macro:")
    for key,value in templatecmds.items():
        print(key,"\t",value)

#generate submit_flux commands from yaml file
with open(yamlfile, 'r') as file:
    data = yaml.safe_load(file)
    for beamsys, bsconf in data.items():
        if "enabled" in bsconf and bsconf["enabled"]==False: #skip systematics that are not enabled (assumed enabled if not specified)
            continue
        if "min_sigma" in bsconf and args.sigma<bsconf["min_sigma"]: #skip if there is limit on sigma
            continue
        if "max_sigma" in bsconf and args.sigma>bsconf["max_sigma"]: #skip if there is limit on sigma
            continue
        
        allbeamsys.append(beamsys)
        configcmd=""
        sigmacmd=""
        if "config" in bsconf:
            for cmd in bsconf["config"]:
                cond1 = "parameters" in cmd or "addComponent" in cmd
                cond2 = " ".join(cmd.split()[:3]) in templatecmds
                cond3 = cmd.split()[0] in templatecmds
                if (cond1 and cond2) or (not cond1 and cond3):
                    configcmd+=f"-x {cmd} "
                else:
                    print(f"Command {cmd} is missing in template macro {args.macro_file}, can't generate macro for {beamsys} systematic")
                    sys.exit(1)
        if "command" in bsconf:
            for cmd in bsconf["command"]:
                cond1 = "parameters" in cmd or "addComponent" in cmd
                cmd=cmd.split()
                syscmd=cmd[0]
                syscmdargs=cmd[1:]
                if cond1:
                    syscmd=" ".join(cmd[:3])
                    syscmdargs=cmd[3:]
                if syscmd not in templatecmds:
                    print(f"Command {syscmd} is missing in template macro {args.macro_file}, can't generate macro for {beamsys} systematic")
                    sys.exit(1)
                if len(syscmdargs)!=len(templatecmds[syscmd]):
                    print(f"Mismatch in format between commands {syscmd} for {beamsys} systematic.")
                    print(f"Template file command: {templatecmds[syscmd]}")
                    print(f"Systematic variation: {syscmdargs}")
                    sys.exit(1)
                if not is_number(syscmdargs[-1]) and syscmdargs[-1]!=templatecmds[syscmd][-1]: #last one is unit, not number
                    print(f"Mismatch in units between commands {syscmd} for {beamsys} systematic.")
                    print(f"Template file: {templatecmds[syscmd][-1]}")
                    print(f"Systematic variation: {syscmdargs[-1]}")
                    sys.exit(1)                
                nomv=[x for x in templatecmds[syscmd]]
                shiftv=[float(x)-float(y) for (x,y) in zip(syscmdargs,nomv) if is_number(x)]
                unit=""
                if not is_number(syscmdargs[-1]):
                    nomv.pop()
                    unit=cmd[-1]
                sysv=[float(x)+args.sigma*float(y) for (x,y) in zip(nomv, shiftv)]
                sysv=" ".join(str(x) for x in sysv)
                sigmacmd+=f"-x {syscmd} {sysv} {unit} "
        if args.systematic is None or beamsys in args.systematic:
            jobname=beamsys
            if "command" in bsconf: # if no command scales with sigma (like baffle scraping), then skip in jobname
                jobname+=f" sigma {args.sigma:1.1f}"
            jobname=jobname.title().replace(" ","_")
            allsubmitcmds[beamsys]=f"{basecmd} -J {jobname} {configcmd}{sigmacmd}"

if args.debug:
    print("Submit commands:\n")
    for bsys, cmd in allsubmitcmds.items():
        print(cmd)
    print(f"\nThis would submit in total {len(allsubmitcmds)*(args.last_job-args.first_job+1)} jobs.")
else:
    for bsys, cmd in allsubmitcmds.items():
        print("*"*20)
        print(f"* {bsys}")
        print("*"*20)
        if args.pass_debug:
            cmd+=" --debug"
        print(cmd)
        result = subprocess.run(cmd.split(), capture_output=True, text=True)
        if result.returncode:
            print(result.stdout)
        else:
            for l in result.stdout.split("\n"):
                if "Output directory" in l:
                    print(l)
        print()
