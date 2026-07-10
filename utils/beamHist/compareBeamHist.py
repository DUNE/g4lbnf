#!/usr/bin/env python

import argparse
import sys
from pathlib import Path
from ROOT import TFile, TH1D, TCanvas, TPad, TColor, TLegend, gStyle, TLine, gROOT

def toLtx(name):
    ltx={"nu_mu":     "#nu_{#mu}",
         "nu_mu_bar": "#bar{#nu}_{#mu}",
         "nu_e":      "#nu_{e}",
         "nu_e_bar":  "#bar{#nu}_{e}",
         "piplus":    "#pi^{+}",
         "piminus":   "#pi^{-}",
         "muplus":    "#mu^{+}",
         "muminus":   "#mu^{-}",
         "kplus":     "K^{+}",
         "kminus":    "K^{-}",
         "k0l":       "K^{0}_{L}"}
 
    return ltx[name] if name in ltx else name

def plot(canvas : TCanvas, histos : list[str], names : list[str], output_fn : str, logy=False):
    canvas.cd()
    pad1 = TPad("pad1", "Upper Pad", 0.0, 0.4, 1.0, 1.0)
    if (logy):
        pad1.SetLogy()
    pad1.SetBottomMargin(0)
    pad1.SetLeftMargin(0.125)
    pad2 = TPad("pad2", "Lower Pad", 0.0, 0.0, 1.0, 0.4)
    pad2.SetTopMargin(0)
    pad2.SetLeftMargin(0.125)
    pad2.SetBottomMargin(0.175)
    pad1.Draw()
    pad2.Draw()
    pad1.cd()
    leg=TLegend(0.4,0.88-len(names)*0.075,0.88,0.88)
    #leg=TLegend(0.25,0.075*len(names)) 
    leg.SetBorderSize(0)
    leg.SetFillStyle(0)
    leg.SetTextFont(43)
    leg.SetTextSize(20)
    for i,h in enumerate(histos):
        h.GetXaxis().SetTitleFont(43)
        h.GetXaxis().SetTitleSize(24)
        h.GetXaxis().SetLabelFont(43)
        h.GetXaxis().SetLabelSize(24)
        h.GetYaxis().SetTitleFont(43)
        h.GetYaxis().SetTitleSize(24)
        h.GetYaxis().SetLabelFont(43)
        h.GetYaxis().SetLabelSize(24)
        h.SetStats(0)            
        if i==0:
            h.SetMarkerStyle(20)
            h.Draw("P")
            leg.AddEntry(h,names[i],"P")
        else:
            h.SetLineColor(cols[i])
            h.Draw("SAME HIST")
            chi2=h.Chi2Test(histos[0],"CHI2/NDF")
            leg.AddEntry(h,f"{names[i]} (#chi2/NDF={chi2:.2f})","L")
    leg.Draw()
    pad2.cd()
    rat=[h.Clone() for h in histos[1:]]
    for i,h in enumerate(rat):
        h.Divide(histos[0])
        h.SetTitle("")
        h.SetStats(0)
        h.GetYaxis().SetTitle("Ratio")
        if i==0:
            h.GetYaxis().SetRangeUser(0.5,1.499)
            h.Draw("HIST")
        else:
            h.Draw("SAME HIST")
    lin=TLine(0,1,rat[0].GetXaxis().GetXmax(),1)
    lin.Draw()
    pad1.Update()
    pad2.Update()
    canvas.Print(output_fn)

oi_colors = {
    "Black": "#000000",
    "Sky Blue": "#56B4E9",
    "Orange": "#E69F00",
    "Bluish Green": "#009E73",
    "Yellow": "#F0E442",
    "Blue": "#0072B2",
    "Vermilion": "#D55E00",
    "Purple": "#CC79A7"
}

cols=[TColor.GetColor(hex_code) for name, hex_code in oi_colors.items()]

parser = argparse.ArgumentParser(description='Compare beamHist histograms.')
parser.add_argument("-i", "--input",
                    required=True, nargs="+", type=str,
                    help="List of input histogram files.")
parser.add_argument("-o", "--output",
                    default="plots.pdf", type=str,
                    help="Output file name. Should have {} within the name. Curly braces will be replaced with appropriate label for each plot. If {} is not within the name and it is a pdf file then multipage document will be created.")
parser.add_argument("-L", "--labels",
                    nargs="+", type=str,
                    help="Labels used for histograms in the legend. File names used if not provided")
parser.add_argument("-P", "--plot-parent",
                    action="store_true",
                    help="Compare histograms when broken by neutrino parent.")
parser.add_argument("-S", "--plot-secondary",
                    action="store_true",
                    help="Compare histograms when broken by secondary produced in p+C interaction.")
parser.add_argument("-A", "--plot-all",
                    action="store_true",
                    help="Make all available plots.")
parser.add_argument("-l", "--logy",
                    action="store_true",
                    help="Log y axis.")

args = parser.parse_args()

missing_files = [f for f in args.input if not Path(f).is_file()]
if missing_files:
    print(f"Can't find {missing_files}")
    sys.exit(1)
if args.labels is not None and len(args.labels) != len(args.input):
    print(f"Mismatch in number of files ({len(args.input)}) and labels provided ({len(args.labels)})")
    sys.exit(1)
if not args.output.endswith(".pdf") and "{}" not in args.output:
    print(f"Output file name {args.output} does not contain {{}} in its name and is not a pdf file. Name should be something like hist_{{}}.png or it needs to be a pdf file to create multi page document")
    sys.exit(1)

nulist=["nu_mu", "nu_mu_bar", "nu_e", "nu_e_bar"]
seclist=["piplus","piminus","kplus","kminus","k0l","muplus","muminus","p","n","other"]
parlist=["piplus","piminus","kplus","kminus","k0l","muplus","muminus","other"]

finp={f:TFile(f) for f in args.input}
fnout=args.output

gROOT.SetBatch(True)

legend=[Path(hn).stem for hn in args.input] if args.labels is None else args.labels
c = TCanvas("c1","c1",700,800)

if "{}" not in fnout:
    c.Print(f"{fnout}(")
for nu in nulist:
    fnouttmp=fnout
    histlisttot=[]
    for fn,ff in finp.items():
        histlisttot.append(ff.Get(f"{nu}_flux/h_{nu}"))
    if "{}" in fnout:
        fnouttmp=fnout.replace("{}",f"{nu}")
    plot(canvas=c, histos=histlisttot, names=legend, output_fn=fnouttmp, logy=args.logy)
    if args.plot_parent or args.plot_all:
        for par in parlist:
            histlistpar=[]
            for fn,ff in finp.items():
                histlistpar.append(ff.Get(f"{nu}_flux/h_X_{par}_{nu}"))
            if histlistpar[0].GetSumOfWeights()/histlisttot[0].GetSumOfWeights()>0.01:
                #plot only components that contribute significantly
                if "{}" in fnout:
                    fnouttmp=fnout.replace("{}",f"X_{par}_{nu}")
                plot(canvas=c, histos=histlistpar, names=legend, output_fn=fnouttmp, logy=args.logy)
    if args.plot_secondary or args.plot_all:
        for sec in seclist:
            histlistsec=[]
            for fn,ff in finp.items():
                histlistsec.append(ff.Get(f"{nu}_flux/h_{sec}_X_{nu}"))
            if histlistsec[0].GetSumOfWeights()/histlisttot[0].GetSumOfWeights()>0.01:
                #plot only components that contribute significantly
                if "{}" in fnout:
                    fnouttmp=fout.replace("{}",f"{sec}_X_{nu}")
                plot(canvas=c, histos=histlistsec, names=legend, output_fn=fnouttmp, logy=args.logy)

if "{}" not in fnout:
    c.Clear()
    c.Print(f"{fnout})")
