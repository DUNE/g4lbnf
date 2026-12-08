# beamHist

This tool can be used to produce neutrino histograms and plots from dk2nu files.

## Setup

To install follow the instructions for g4lbnf setup. After compiling g4lbnf, the beamHist and associated scripts will be installed in the bin subdirectory alongside with g4lbnf executable.

If setting up independently from g4lbnf, the code links against root, boost and dk2nu. These need to be setup first. Then to build the code as usual:

```bash
cmake -B build -G Ninja
cmake --build build
```

## Running

There are several options that one can provide to beamHist:

```text
Options:
  -h [ --help ]                         Print help message
  -i [ --input ] arg                    Path pattern for input files. Put it in
                                        quotes or escape *.
  -o [ --output ] arg (=hist.root)      Output file name.
  -p [ --pot ] arg                      POT used for normalization (overides 
                                        counting using info in meta tree and 
                                        speeds up process). 
                                        Total POT should be given (number of 
                                        files X POT per file).
  -N [ --nredecays ] arg (=1)           Number of redecays.
  -n [ --nbins ] arg (=80)              Number of energy bins.
  -e [ --emax ] arg (=10)               Energy range for histograms.
  -r [ --detector-radius ] arg (=0)     Detector radius (in cm). If specified 
                                        flux is calculated through disk.
  -d [ --detector-dims ] arg            Detector dimensions (x,y,z) (in cm). If
                                        specified flux is calculated through 
                                        the box with detector-dims dimensions 
                                        centered at given detector-position.
  -x [ --detector-position ] arg (=0 0 57400)
                                        Detector position (x,y,z) (in cm). For 
                                        example -x "0 0 57400".
  --xsec-graph-file arg                 The event rates are calculated when 
                                        genie file with cross section graphs is
                                        provided. Histograms are filled for 
                                        each cross section given with xsec-list
                                        option. (when genie is setup the graph 
                                        file usually can be found here 
                                        $GENIEXSECPATH/xsec_graphs.root)
  --xsec-list arg (=tot_cc,tot_nc)      List of cross sections that are loaded 
                                        from xsec-graph-file and used to 
                                        calculate event rates.
  -t [ --thread ] arg (=1)              Number of threads to run. (max set to 
                                        8)
```

The only mandatory option is the path to input files. These are provided with a pattern that root TChain can find. For example:

```bash
bin/beamHist -i "/pnfs/dune/persistent/physicsgroups/dunebeam/ikotler/DUNE_PRISM/OnAxis/neutrino/dk2nu/*_0000*.dk2nu.root"
```

will create a histogram file (hist.root) from the given selection of dk2nu files at the (0, 0, 57400)cm location, the default location (DUNE ND) if no other location is provided with -x option.

> [!TIP]
> Use --thread (-t) option to run in multiple threads when running over many ntuples.

When detector dimensions are provided flux is calculated through the detector volume. In this case one can also provide redecay option which can smooth out the histograms somewhat. Note that using redecay without smearing over detector does nothing, just makes the code run longer since each redecay ends up with exactly the same energy and weight. Example to average flux through WxHxL=700x300x500cm$^3$ detector with center point at (x, y, z)=(0, 0, 57400)cm:

```bash
bin/beamHist -i "/pnfs/dune/persistent/physicsgroups/dunebeam/ikotler/DUNE_PRISM/OnAxis/neutrino/dk2nu/*.dk2nu.root" -x "0 0 57400" -d "700 300 500" -o hist_dune_nd_neutrino.root -t 4 -N 10
```

Example to calculate flux at far detector:

```bash
bin/beamHist -i "/pnfs/dune/persistent/physicsgroups/dunebeam/ikotler/DUNE_PRISM/OnAxis/neutrino/dk2nu/*.dk2nu.root" -x "0 0 129700000" -o hist_dune_fd_neutrino.root -t 4
```

The options used when creating the histogram file are stored within the meta tree in the root output file.

> [!TIP]
> beamHist can be run interactively, however if running on a large number of files it is better to split it into multiple jobs (and/or run it on grid).
One can merge files with provided mergeBeamHist.py script:
>
> ```text
> usage: mergeBeamHist.py [-h] -i INPUT_FILES [INPUT_FILES ...] -o OUTPUT_FILE
> 
> optional arguments:
>   -h, --help            show this help message and exit
>   -i INPUT_FILES [INPUT_FILES ...], --input-files INPUT_FILES [INPUT_FILES ...]
>                         Provide list of input files.
>   -o OUTPUT_FILE, --output-file OUTPUT_FILE
>                         Output root file.
> ```

## Calculating Event Rates

One can optionally calculate the event rates for a given cross section if genie xsec_graphs.root file is provided with --xsec-graph-file. By default the cross sections for Ar40 tot_cc and tot_nc are used, but any Ar40 cross section within the file can be used when listed with --xsec-list option.
When genie is setup the graph file usually can be found here $GENIEXSECPATH/xsec_graphs.root
Example to also produce event rates:

```bash
bin/beamHist -i "/pnfs/dune/persistent/physicsgroups/dunebeam/ikotler/DUNE_PRISM/OnAxis/neutrino/dk2nu/*.dk2nu.root" -x "0 0 57400" -d "700 300 500" -o hist_dune_nd_neutrino.root -t 4 --xsec-graph-file $GENIEXSECPATH/xsec_graphs.root
```

## Plots

Provided plotBeamHist.py python script makes the plots out of the beamHist output root file.

```text
usage: plotBeamHist.py [-h] -i INPUT [-o OUTPUT] [-P] [-S] [-X] [-E] [-A] [-l]

Plot beamHist histograms.

optional arguments:
  -h, --help            show this help message and exit
  -i INPUT, --input INPUT
                        Input histogram file.
  -o OUTPUT, --output OUTPUT
                        Output file name. Should have {} within the name. Curly braces will be replaced with appropriate label for each plot. If {} is not within the
                        name and it is a pdf file then multipage document will be created.
  -P, --plot-parent     Plot flux broken by neutrino parent.
  -S, --plot-secondary  Plot flux broken by secondary produced in p+C interaction.
  -X, --plot-xyz        Plot XY{Z} distributions if available.
  -E, --plot-events     Plot events and cross sections if available.
  -A, --plot-all        Make all available plots.
  -l, --logy            Log y axis.
```

For example running:

```bash
bin/plotBeamHist.py -i hist_dune_nd_neutrino.root -o plots_dune_nd_neutrino.pdf
```

will produce a standard set of plots and store them all into a single pdf file. While

```bash
bin/plotBeamHist.py -i hist_dune_nd_neutrino.root -o plots_dune_nd_neutrino_{}.png
```

would create a png file for each plot.

Another script that is available is compareBeamHist.py which can be used to compare fluxes from multiple histogram files.

```text
usage: compareBeamHist.py [-h] -i INPUT [INPUT ...] [-o OUTPUT] [-L LABELS [LABELS ...]] [-P] [-S] [-A] [-l]

Compare beamHist histograms.

optional arguments:
  -h, --help            show this help message and exit
  -i INPUT [INPUT ...], --input INPUT [INPUT ...]
                        List of input histogram files.
  -o OUTPUT, --output OUTPUT
                        Output file name. Should have {} within the name. Curly braces will be replaced with appropriate label for each plot. If {} is not within the name and it is a pdf file then multipage document will be created.
  -L LABELS [LABELS ...], --labels LABELS [LABELS ...]
                        Labels used for histograms in the legend. File names used if not provided
  -P, --plot-parent     Compare histograms when broken by neutrino parent.
  -S, --plot-secondary  Compare histograms when broken by secondary produced in p+C interaction.
  -A, --plot-all        Make all available plots.
  -l, --logy            Log y axis.
```

First file in the input files list is used as a baseline to which all other files are compared to.
