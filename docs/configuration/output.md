# Output

## dk2nu ntuple

Write the Dk2Nu file and specify basename:
```
/LBNE/output/CreateDk2NuOutput True
/LBNE/output/OutputDk2NuFileName AA_Dk2nu
```

If not all of the variables are needed in the dk2nu tree there are options to remove certain variables and save disk space.
The method by which the reduction in filesize has been performed is by setting the undesired Dk2Nu variables to dummy values (usually -9999 or the like), 
and reducing the number of vector elements to a single entry filled with dummy value(s). 
This method was chosen in order to minimize risk of downstream code looking for these structs/vectors (though they may not use them), not finding any corresponding object(s), and crashing. 
The dummy values are filled right before calling the Root TTree->Fill() command in src/LBNEAnalysis.cc, so not to disrupt any calculations in the simulation.

    - /LBNE/output/MinimizeDk2NuOutputKeepingFlux True/False
	True: Only produce Dk2Nu files with information used to perform Flux calculations (the Decay info). Keeps the Decay info, and removes everything else (via dummy values).
	False: This command is ignored. 
	Notes: This command is redundant when simultaneously used with the G4 command /LBNE/output/MinimizeDk2NuOutputKeepingNu2Mu 
		(which includes info necessary for Nu2Mu calculations). The Nu2Mu calculations require the Decay information as well. 

    - /LBNE/output/MinimizeDk2NuOutputKeepingNu2Mu True/False
	True: Only produce Dk2Nu files with information used to perform Nu2Mu (and Flux) calculations. 
		Keeps the Decay, PPVxyz, NuRay and TgtExit info, and removes everything else (via dummy values). 
	False: This command is ignored. 
	Notes: This command overrides /LBNE/output/MinimizeDk2NuOutputKeepingFlux. 
		Using this G4 command, the filesize is approximately 30% to 1/3 of the files with full output of Dk2Nu information. 
		This does not yet include Tyler.s muon alcove Ttrees/information.

    - /LBNE/output/MinimizeDk2NuOutputKeepingPPFX True/False
	True: Keep the information needed for PPFX & Flux calculations. 
		Can use /LBNE/output/MinimizeDk2NuOutputKeepingNu2Mu simultaneously, otherwise the several variables needed by Nu2Mu & not PPFX will be lost.
		Keeps: 
			NuRay (wgt, E)
			All of Decay (nimpwt, ntype, and vz are the actual variables required for PPFX)
			Ancestor: startz, pdg, pprodpx/y/z, startpx/y/z, stoppx/y/z, startx/y/z, proc and ivol
			TgtExit: tpx/y/z, tvx/y/z, and tptype.
	False: This command is ignored
	Notes: This command overrides /LBNE/output/MinimizeDk2NuOutputKeepingFlux
		The filesize reduction from standard size is unknown right now (20211223)


The more powerful base-level G4 commands are couched in terms of wanting to remove info from the Dk2Nu output. 
True means to absolutely remove info (via dummy values), while False means to absolutely retain info for the output, 
regardless of the meta-level commands (thus overriding them). By default all these base-level commands are set to False. 
The base-level commands are as follows:

    - /LBNE/output/RemoveFromDk2NuOutputDecay True/False
	True: Remove Decay struct from output by setting to only dummy values (-9999).
	False: Retain Decay struct values in output file.
	Notes: Independent of & overrides /LBNE/output/MinimizeDk2NuOutputKeepingFlux and/or /LBNE/output/MinimizeDk2NuOutputKeepingNu2Mu meta-level commands/options.
    - /LBNE/output/RemoveFromDk2NuOutputNuRay True/False
	Notes: Removes (True) or Retains (False) the NuRay information in the Dk2Nu output Ttree.
    - /LBNE/output/RemoveFromDk2NuOutputAncestor True/False
	Notes: Removes (True) or Retains (False) the Ancestor information in the Dk2Nu output Ttree.
    - /LBNE/output/RemoveFromDk2NuOutputPPVxyz True/False
	Notes: Removes (True) or Retains (False) the PPVxyz information in the Dk2Nu output Ttree.
    - /LBNE/output/RemoveFromDk2NuOutputTgtExit True/False
	Notes: Removes (True) or Retains (False) the TgtExit information in the Dk2Nu output Ttree.
    - /LBNE/output/RemoveFromDk2NuOutputTraj True/False
	Notes: Removes (True) or Retains (False) the Traj information in the Dk2Nu output Ttree.
    - /LBNE/output/RemoveFromDk2NuOutputFlagbits True/False
	Notes: Removes (True) or Retains (False) the Flagbits information in the Dk2Nu output Ttree.
    - /LBNE/output/RemoveFromDk2NuOutputVint True/False
	Notes: Removes (True) or Retains (False) the Vint information in the Dk2Nu output Ttree.
    - /LBNE/output/RemoveFromDk2NuOutputVdbl True/False

## Muon alcoves

To generates AlcoveTracks tree in dk2nu.root file add the following option:
```
/LBNE/output/CreateAlcoveTrackingOutput true
```

## Tracking planes
The commands below enable the creation of the tracking plane and corresponding output TTree in the dk2nu file.
By default they are all set to false

```
/LBNE/det/UsePreTargetTrackingPlane true
/LBNE/det/IncludeProtonBeamInPreTargetTracking false  # defalut: false = only backscattered particles, true is incident beam protons & backscattered protons
/LBNE/det/UseHorn1TrackingPlane true
/LBNE/det/UseHorn2TrackingPlane true
/LBNE/det/UseHorn3TrackingPlane true
/LBNE/det/UseDecayPipeTrackingPlane true
/LBNE/det/UseHaDeSTrackingPlane true # Hadron Monitor
```

Controls output into dk2nu file. If the /det/ level tracking plane creation is turned on, it automatically turns the corresponding one of these on.
```
/LBNE/output/CreateTrkPlanePreTargetOutput true
/LBNE/output/IncludeProtonBeamInPreTargetTracking false # defalut: false = only backscattered particles, true is incident beam protons & backscattered protons
/LBNE/output/CreateTrkPlaneH1Output true
/LBNE/output/CreateTrkPlaneH2Output true
/LBNE/output/CreateTrkPlaneH3Output true
/LBNE/output/CreateTrkPlaneDPOutput true
/LBNE/output/CreateTrkPlaneHaDeSOutput true
```

 It is possible to modify distance Horn, PreTarget tracking planes are from Horn Volumes using these commands (default values are given in the commands below; can use cm or mm):
```
/LBNE/det/DistanceTrkPlanePreTarget 0.0 cm # positive values push plane upstream
/LBNE/det/DistanceTrkPlane1 2.0 cm # positive values push downstream
/LBNE/det/DistanceTrkPlane2 2.0 cm # positive values push downstream
/LBNE/det/DistanceTrkPlane3 2.0 cm # positive values push downstream
/LBNE/det/DistanceTrkPlaneDecayPipe 0.0 cm # positive values push plane upstream
```