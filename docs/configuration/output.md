# Output

## dk2nu ntuple

Write the Dk2Nu file and specify basename:

```text
/LBNF/output/CreateDk2NuOutput True
/LBNF/output/OutputDk2NuFileName AA_Dk2nu
```

If not all of the variables are needed in the dk2nu tree there are options to remove certain variables and save disk space.
The method by which the reduction in filesize has been performed is by setting the undesired Dk2Nu variables to dummy values (usually -9999 or the like),
and reducing the number of vector elements to a single entry filled with dummy value(s).
This method was chosen in order to minimize risk of downstream code looking for these structs/vectors (though they may not use them), not finding any corresponding object(s), and crashing.
The dummy values are filled right before calling the Root TTree->Fill() command in src/LBNEAnalysis.cc, so not to disrupt any calculations in the simulation.
To list explicitly which parts to save use the following command:

```text
/LBNF/parameters/setString Config KeepDk2Nu decay nuray ancestor ancnutime ppvxyz tgtexit trajbits vint vdbl
```

Any combination can be provided, except ancnutime and ancestor. Either one or the other can be chosen. Decay is the minimum needed to produce the flux prediction. Running with just decay reduces the file size to about 20% or less. When ancestor is not selected the ancestor vector is cleared, and only one element with dummy values is stored. If ancnutime is selected then instead of the dummy value, the single object in ancestor tree has neutrino time stored in ancestor.startt variable.
There are also couple of special keywords: all and ppfx. Where all is default and keeps all the data.
ppfx keeps as much as is needed to calculate flux and do ppfx reweighting.

```text
/LBNF/parameters/setString Config KeepDk2Nu ppfx
```

## Muon alcoves

To generates AlcoveTracks tree in dk2nu.root file add the following option:

```text
/LBNF/output/CreateAlcoveTrackingOutput true
```

## Tracking planes

The tracking plane output is automatically created when TrackingVolume is added to geometry (see [Geometry](geometry.md#tracking-planes)).
It is also possible to make a tracking plane out of any existing volume. For example to track all the particles leaving the target one can make a logical TrackingVolume called Target that consists of tCore0Log tCore1Log tCore2Log tCore3Log tCore4Log logical volumes:

```text
/LBNF/parameters/setString TrackingVolume Target tCore0Log tCore1Log tCore2Log tCore3Log tCore4Log
```

The muon alcoves have their own dedicated ntuple, here is just an example to make them each a tracking plane:

```text
/LBNF/parameters/setString TrackingVolume MM1 smc0_alc
/LBNF/parameters/setString TrackingVolume MM2 smc1_alc
/LBNF/parameters/setString TrackingVolume MM3 smc2_alc
```

Note that tracking planes are filled per track, while muon alcoves are filled per event and can have multiple tracks per entry.
