# Analysis

The ProductionScripts directory includes several scripts that can produce the histograms from the g4lbnf output ntuples. These scripts can be enabled to run along with the grid production jobs and their output is stored in the flux/histos output directory.

Various neutrino histograms at DUNE Near and Far Detectors are alwasy made, while options to make muon monitor histograms are provided in the [submit_jobs.py](running.md#running-on-grid) script.

The content of any histogram within the histogram files should be self explanatory given the name of the histogram and axis titles. Note that these premade histograms do not average flux over detector volume, they provide flux at the exact location.

Alternatively, to produce neutrino fluxes at any given location and/or smeared over a detector volume, or broken down by parentage one can use [beamHist](utils/beamHist.md) tool. 
