#!/usr/bin/env python

import argparse
import copy
from array import array

from ROOT import std, TChain, TFile, TTree

parser = argparse.ArgumentParser()
# Accepts one or more integers separated by spaces
parser.add_argument("-i","--input-files", required=True, nargs='+', type=str, help='Provide list of input files.')
parser.add_argument("-o","--output-file", required=True, type=str, help='Output root file.')

args = parser.parse_args()

def getall(d, basepath="/"):
    if d.ClassName()=="TTree":
        return
    for key in d.GetListOfKeys():
        kname = key.GetName()

        if key.IsFolder():
            yield from getall(d.Get(kname), basepath + kname + "/")
        else:
            yield basepath + kname, d.Get(kname)
            
meta=TChain("meta")
for f in args.input_files:
    meta.Add(f)

#get variables in meta tree that need to be the same (POT and inputpath can differ file to file)
varlist=[b.GetName() for b in meta.GetListOfBranches() if b.GetName() not in ["inputpath", "POT"]]
vars={}
comparevars={}
wghPOT=[]

#Check that all files were made with same options
for i,m in enumerate(meta):
    wghPOT.append(m.POT)
    if i==0:
        vars={v:copy.copy(getattr(m,v)) for v in varlist}
    else:
        comparevars={v:copy.copy(getattr(m,v)) for v in varlist}
    
        if comparevars != vars:
            print(f"File {args.input_files[i]} is incompatible with {args.input_files[0]}")
            for v in varlist:
                if vars[v] != comparevars[v]:
                    print(f"{v} : {vars[v]} != {comparevars[v]}")

totPOT=sum(wghPOT)

newmeta=meta.CloneTree(0)

vars["inputpath"]=std.string()
vars["inputpath"].assign("merged file")
vars["rdet"]=array("d", [vars["rdet"]])
vars["emax"]=array("d", [vars["emax"]])
vars["nbins"]=array("i", [vars["nbins"]])
vars["POT"]=array("d", [totPOT])

for k,v in vars.items():
    newmeta.SetBranchAddress(k,v)

newmeta.Fill()

allhist={}
graphs={} # xsec graphs should be the same in all files
for i, fn in enumerate(args.input_files):
    finp=TFile(fn)
    print(f"Adding file {fn} with weight {wghPOT[i]/totPOT}")
    if i==0:
        for path, obj in getall(finp):
            if "TGraph" in obj.ClassName():
                graphs[path]=copy.copy(obj)
            else:
                if "TH1" in obj.ClassName():
                    obj.Scale(wghPOT[i]/totPOT)
                allhist[path]=copy.copy(obj)
    else:
        for k,v in allhist.items():
            h=finp.Get(k.lstrip("/")) #doesn't work for root obj when / is there
            if "TH1" in h.ClassName():
                h.Scale(wghPOT[i]/totPOT)
            v.Add(h)
    
outfile=TFile(args.output_file,"RECREATE")
newmeta.Write()
for k,v in allhist.items():
    outfile.cd()
    path=[d for d in k.split("/") if d]
    for d in path[0:-1]:
        currdir=outfile.Get(d)
        if not currdir:
            currdir=outfile.mkdir(d)
        currdir.cd()
    v.Write(path[-1])
for k,v in graphs.items():
    outfile.cd()
    path=[d for d in k.split("/") if d]
    for d in path[0:-1]:
        currdir=outfile.Get(d)
        if not currdir:
            currdir=outfile.mkdir(d)
        currdir.cd()
    v.Write(path[-1])
outfile.Close()
