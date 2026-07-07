#!/usr/bin/env python

import argparse
import os.path
import sys

from ROOT import TFile, TH1D, TCanvas, TLatex, TLine, TLegend, gStyle, gROOT, THStack, TColor, kRed, kBlue, kMagenta, kBlack, kGreen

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

parser = argparse.ArgumentParser(description='Plot beamHist histograms.')
parser.add_argument("-d", "--data",
                    required=True,
                    help="Histogram file to compare to (plotted with dots). When plotting ratios this histogram is used as denominator")
parser.add_argument("-o", "--output",
                    default="plots.pdf",
                    help="Output pdf file with all the plots.")
parser.add_argument("-l", "--logy",
                    action="store_true",
                    help="Log y axis.")

args = parser.parse_args()

if (not os.path.isfile(args.data)):
    print("%s does not exist."%args.data)
    sys.exit(1)

fdata=TFile(args.data)

gROOT.SetBatch(True)
gStyle.SetTitleOffset(1.0,"x")
gStyle.SetTitleOffset(0.6,"y")

nulist=["nu_mu", "nu_mu_bar", "nu_e", "nu_e_bar"]
seclist=["piplus","piminus","kplus","kminus","k0l","muplus","muminus","p","n","other"]
parlist=["piplus","piminus","kplus","kminus","k0l","muplus","muminus","other"]

c=TCanvas("c1","",800,600)
meta = fdata.Get("meta")
totPOT=0
ientry=0
while meta.GetEntry(ientry):
    totPOT+=meta.POT
    ientry+=1
txt = TLatex()
txt.SetNDC()

ity=iter([0.1*x for x in range(8,3,-1)])
txt.DrawLatex(0.1, next(ity), f"Detector at (%.1f, %.1f, %.1f) m \n"%(meta.detpos[0]/100.,meta.detpos[1]/100.,meta.detpos[2]/100.))
doXY=False
if meta.rdet>0:
    txt.DrawLatex(0.1, next(ity), f"Detector size rDet = %.1f cm \n"%meta.rdet)
    doXY=True
elif any(x!=0 for x in meta.detdim):
    txt.DrawLatex(0.1, next(ity), f"Detector size (%.1f, %.1f, %.1f) cm \n"%tuple(meta.detdim))
    doXY=True
if meta.xseclist.size()>0:
    xsl=[str(x) for x in meta.xseclist] 
    txt.DrawLatex(0.1,next(ity), "Events calculated for "+", ".join(xsl))
txt.DrawLatex(0.1, next(ity), f"Based on {totPOT:.1e} POT")
c.Print("%s("%args.output)


if args.logy:
    c.SetLogy()

htot={}
# All neutrinos plot
isFirst=True
leg=TLegend(0.6,0.65,0.88,0.88)
leg.SetBorderSize(0)
leg.SetFillStyle(0)
leg.SetTextFont(43)
leg.SetTextSize(24)
signu={}
for nu in nulist:
    htot[nu]=fdata.Get("%s_flux/h_%s"%(nu,nu))
    signu[nu]=htot[nu].GetSumOfWeights()
sortednu = dict(sorted(signu.items(), key=lambda item: item[1], reverse=True))

for i, nu in enumerate(signu):
    htot[nu]=fdata.Get("%s_flux/h_%s"%(nu,nu))
    htot[nu].SetStats(0)
    htot[nu].SetLineWidth(2)
    htot[nu].SetLineColor(cols[i])
    htot[nu].SetTitle("")
    if args.logy:
        htot[nu].SetMinimum(htot[nu].GetMaximum()/10000)
    leg.AddEntry(htot[nu],toLtx(nu),"L")
    if isFirst:
        htot[nu].DrawCopy("HIST")
        isFirst=False
    else:
        htot[nu].DrawCopy("SAME HIST")
leg.Draw()
c.Print(args.output)

for nu in nulist:
    hsec={}
    hpar={}
    sigsec={}
    sigpar={}
    for sec in seclist:
        hsec[sec]=fdata.Get("%s_flux/h_%s_X_%s"%(nu,sec,nu))
       
    for par in parlist:
        hpar[par]=fdata.Get("%s_flux/h_X_%s_%s"%(nu,par,nu))
       
    for sec in seclist:
        sigsec[sec]=hsec[sec].GetSumOfWeights()/htot[nu].GetSumOfWeights()
    sortedsec = dict(sorted(sigsec.items(), key=lambda item: item[1], reverse=True))
    for par in parlist:
        sigpar[par]=hpar[par].GetSumOfWeights()/htot[nu].GetSumOfWeights()
    sortedpar = dict(sorted(sigpar.items(), key=lambda item: item[1], reverse=True))

    # Broken by secondary produced in target
    legsec=TLegend(0.6,0.55,0.88,0.88)
    legsec.SetBorderSize(0)
    legsec.SetFillStyle(0)
    legsec.SetTextFont(43)
    legsec.SetTextSize(24)
    legsec.AddEntry(htot[nu],"Total","L")
    hss=THStack("hss","")
    icol=1
    for k,v in sortedsec.items():
        if v>0.01: #draw only components that are bigger than 1%
            hsec[k].SetFillColor(cols[icol%len(cols)])
            hss.Add(hsec[k])
            legsec.AddEntry(hsec[k],f"{toLtx(k)} ({v*100:.1f}%)","f")
            icol+=1
    hss.SetTitle(f"p+C->X-> ... ->{toLtx(nu)};{htot[nu].GetXaxis().GetTitle()};{htot[nu].GetYaxis().GetTitle()};")
    hss.Draw("HIST")
    hss.GetXaxis().SetTitleOffset(htot[nu].GetXaxis().GetTitleOffset())
    hss.GetYaxis().SetTitleOffset(htot[nu].GetYaxis().GetTitleOffset())
    htot[nu].SetLineColor(cols[0])
    htot[nu].DrawCopy("SAME HIST")
    legsec.Draw()
    c.Print(args.output)

    # Broken by neutrino parent
    legpar=TLegend(0.6,0.55,0.88,0.88)
    legpar.SetBorderSize(0)
    legpar.SetFillStyle(0)
    legpar.SetTextFont(43)
    legpar.SetTextSize(24)
    legpar.AddEntry(htot[nu],"Total","L")
    hsp=THStack("hsp","")
    icol=1
    for k,v in sortedpar.items():
        if v>0.01: #draw only components that are bigger than 1%
            hpar[k].SetFillColor(cols[icol%len(cols)])
            hsp.Add(hpar[k])
            legpar.AddEntry(hpar[k],f"{toLtx(k)} ({v*100:.1f}%)","f")
            icol+=1
    hsp.SetTitle(f"p+C->...->X->{toLtx(nu)};{htot[nu].GetXaxis().GetTitle()};{htot[nu].GetYaxis().GetTitle()};")            
    hsp.Draw("HIST")
    hsp.GetXaxis().SetTitleOffset(htot[nu].GetXaxis().GetTitleOffset())
    hsp.GetYaxis().SetTitleOffset(htot[nu].GetYaxis().GetTitleOffset())
    htot[nu].SetLineColor(cols[0])
    htot[nu].DrawCopy("SAME HIST")
    legpar.Draw()
    c.Print(args.output)

# Make xyz distribution plots (if events were smeared over detector)
hXYZ={}
if doXY:
    histlist=["XY"] if (meta.rdet>0) else ["XY", "XZ", "YZ"]
    for xy in histlist:
        hXYZ[xy]=fdata.Get(f"h{xy}Plane")
        hXYZ[xy].SetStats(0)
        hXYZ[xy].Draw("colz")
        c.Print(args.output)
        
for xs in [str(x) for x in meta.xseclist]:
    # Make events plots (if cross sections were included)
    isFirst=True
    leg=TLegend(0.55,0.6,0.88,0.88)
    leg.SetBorderSize(0)
    leg.SetFillStyle(0)
    leg.SetTextFont(43)
    leg.SetTextSize(24)
    for i,nu in enumerate(sortednu):
        hevts=fdata.Get(f"{nu}_evts/h_{nu}_{xs}")
        hevts.SetStats(0)
        hevts.SetLineWidth(2)
        hevts.SetTitle(xs)
        hevts.SetLineColor(cols[i])
        if isFirst:
            hevts.Draw("HIST")
            isFirst=False
        else:
            hevts.Draw("SAME HIST")
        leg.AddEntry(hevts,f"{toLtx(nu)} ({hevts.GetSumOfWeights():.2g})","L")    
    leg.Draw()
    c.Print(args.output)

for xs in [str(x) for x in meta.xseclist]:
    # Make xsec plots (if cross sections were included)
    isFirst=True
    leg=TLegend(0.75,0.15,0.88,0.35)
    leg.SetBorderSize(0)
    leg.SetFillStyle(0)
    leg.SetTextFont(43)
    leg.SetTextSize(24)
    for i,nu in enumerate(sortednu):
        gxsec=fdata.Get(f"xsec/{nu}_{xs}")
        gxsec.SetTitle(xs)
        gxsec.GetXaxis().SetLimits(0,meta.emax)
        gxsec.GetHistogram().SetMaximum(1.1*gxsec.Eval(meta.emax))
        gxsec.SetMarkerStyle(20)
        gxsec.SetMarkerColor(cols[i])
        gxsec.SetLineColor(cols[i])
        gxsec.SetLineWidth(2)
        pl="P"
        if i>1:
            pl="L"
        leg.AddEntry(gxsec,toLtx(nu),pl)    
        if isFirst:
            gxsec.Draw(f"A{pl}")
            isFirst=False
        else:
            gxsec.Draw(pl)
    leg.Draw()
    c.Print(args.output)

#This repeats the last page, but otherwise one needs logic to figure out when writing out last plot
c.Print("%s)"%args.output)






