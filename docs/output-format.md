# Output

The output consists of a root file that contains a neutrino tree and optional trees at various tracking planes.

## Neutrino ntuple

The output neutrino ntuple is in the dk2nu format. Dk2nu is a flux ntuple format and associated library with methods for analyzing flux ntuples (e.g. for calculating location weights).  Some documentation of Dk2nu is available [here](https://cdcvs.fnal.gov/redmine/projects/dk2nu/wiki).  It is used by several Fermilab experiments (DUNE, NOvA, MINERvA,....).  

The Dk2nu ntuple is essentially a list of neutrinos that are created by a beam simulation.  Each neutrino is associated with a dk2nu object which contails detailed information about the neutrino kinematics and the kinematics of its hadron ancestors.  See below for further details on the information contained in the dk2nu object and for examples on how to produce spectra of interest from a dk2nu ntuple.   

The beam simulation uses centimeters as its default unit of distance.  The origin of the right-handed coordinate system is at MCZERO, which is the center of the upstream face of Horn A.  The z axis is is parallel to the beam, with the beam pointing in the positive z direction.  The y axis points upward away from the earth. 

Dk2nu output files generally contain two ntuples -- a metadata ntuple and the neutrino ntuple.

1.  dkmetaTree

    | *dkmeta*   |     |
    | ---------- | --- |
    | job        | Simulation job number | 
    | pots       | Number of protons on target simulated |
    | beamsim    | Text string describing the simulation that generated the file |
    | physics    | Text string describing the version of geant and the physics list that generated the file |
    | physcuts   | Text string describing geant4 tracking cuts |
    | tgtcfg     | Text string describing target configuration; in g4lbnf, it holds the name of the macro that was used to generate the file |
    | horncfg    | Text string describing horn configuration; meant to hold information about the horn current; was not set correctly as of g4lbnf v3r5 |
    | dkvolcfg   | Text string describing configuration of decay pipe (e.g. Helium) |
    | beam0X     | Initial X position of the primary protons in cm |
    | beam0Y     | Initial Y position of the primary protons in cm |
    | beam0Z     | Initial Z position of the primary protons in cm |
    | beamhwidth | Beam horizontal radius (rms) in cm |
    | beamvwidth | Beam vertical radius (rms) in cm |
    | beamdxdz   | Initial proton dx/dz |
    | beamdydz   | Initial proton dy/dz |
    | [location](#location)  | Vectors with information about locations for which location weights were calculated; the first entry corresponds to random locations (ie no location weighting). |
    | vintnames  | Names associated with vector of additional ints that can be added to ntuple |
    | vdblnames  | Names associated with vector of additional doubles that can be added to ntuple |

    - <a name="location"></a>Information contained in the location object

        | *location*    |     |
    	| ------------  | --- |
    	| x    | x position of locations (in cm)  |
    	| y    | y position of locations (in cm)  |
    	| z    | z position of locations (in cm)  |
    	| name | text strings with location names |

2.  dk2nutree

    | *dk2nu*           |     |
    | ----------------- | --- |
    | job               | Identifying job number | 
    | potnum            | Proton number processed by simulation |
    | jobindex          | Unique number within the job |
    | [decay](#decay)       | Basic decay information |
    | [nuray](#nuray)       | Rays through detector fixed points |
    | [ancestor](#ancestor) | Chain from proton to neutrino |
    | ppvx              | Production vertex x of nu parent |
    | ppvy              | Production vertex y of nu parent |
    | ppvz              | Production vertex z of nu parent |
    | [tgtexit](#tgtexit) | Info about particle leaving the target |
    | [traj](#traj)     | Optional trajectory points |
    | flagbits          | Container for holding extra information desired by the user; not currently filled |
    | vint              | Container for holding extra information desired by the user. Currently filled for g4lbnf PPFX with index being the latest ancestor index passing through the target. |
    | vdbl              | Container for holding extra information desired by the user. Currently filled for g4lbnf PPFX with pathlengths for parent, grandparent, great-grandparent particle: Horn1/A Inner Conductor (IC), Horn2/B IC, Decay Pipe Wall, Decay Pipe Volume. Horn3/C currently commented out.

    - <a name="decay"></a>Information contained in decay object

        | *decay*    |     |
    	| ---------- | --- |
    	| norig      | Neutrino origin; 1 = particle produced in target or baffle, 3 = muon decay, 3 = all others |
    	| [ndecay](#decaycodes)     | Decay code of decay that produced neutrino |
    	| ntype      | GEANT particle code of neutrino |
    	| vx         | x component of neutrino vertex position in cm |
    	| vy         | y component of neutrino vertex position in cm |
    	| vz         | z component of neutrino vertex position in cm |
    	| pdpx       | x component of final momentum of neutrino parent in GeV |
    	| pdpy       | y component of final momentum of neutrino parent in GeV |
    	| pdpz       | z component of final momentum of neutrino parent in GeV |
    	| ppdxdz     | px/pz of parent at parent production point |
    	| ppdydz     | px/pz of parent at parent production point |
    	| pppz       | pz of parent at parent production point in GeV |
    	| ppenergy   | energy of parent at parent production point in GeV |
    	| ppmedium   | empty branch |
    	| ptype      | PDG particle code of neutrino parent (https://pdg.lbl.gov/2007/reviews/montecarlorpp.pdf) |
    	| muparpx    | x component of neutrino grandparent momentum in GeV, if parent want a muon; -99999 if parent was not a muon |
    	| muparpy    | y component of neutrino grandparent momentum in GeV, if parent want a muon; -99999 if parent was not a muon |
    	| muparpz    | z component of neutrino grandparent momentum in GeV, if parent want a muon; -99999 if parent was not a muon |
    	| mupare     | energy of neutrino grandparent momentum in GeV, if parent want a muon; -99999 if parent was not a muon |
    	| necm       | neutrino energy in parent rest frame in GeV |
    	| nimpwt     | Importance weight; SHOULD BE APPLIED ANY DISTRIBUTION YOU MAKE WITH THIS NTUPLE |
    	| sumnimpwt2 | Cummulative sum of squares of weights necessary for proper error of importance weighting process. (not sure if filled in g4lbnf) |

    - <a name="nuray"></a>Information contained in nuray object

        | *nuray* |     |
    	| ------- | --- |
    	| px  | A vector of x components of neutrino momentum corresponding to each of the locations specified in the metadata ntuple
    	| py  | A vector of y components of neutrino momentum corresponding to each of the locations specified in the metadata ntuple
    	| pz  | A vector of y components of neutrino momentum corresponding to each of the locations specified in the metadata ntuple
    	| e   | A vector of neutrino energies in GeV, corresponding to each of the locations specified in the metadata ntuple
    	| wgt | A vector of weights that should be applied to produce spectra at the specific detector locations; information on the locations is in the metadata tuple (size: length of each of the above vector (= number of locations in metadata ntuple) |

    - <a name="ancestor"></a>Information contained in ancestor object

        | *ancestor* |     |
    	| ---------- | --- |
    	| pdg      | pdg code of ancestor |
    	| startx   | x component of start position of ancestor in cm |
    	| starty   | y component of start position of ancestor in cm |
    	| startz   | z component of start position of ancestor in cm |
    	| startt   | Start time of particle in [ns?] |
    	| startpx  | x component of start momentum of ancestor in GeV |
    	| startpy  | y component of start momentum of ancestor in GeV |
    	| startpz  | z component of start momentum of ancestor in GeV |
    	| stoppx   | x component of end momentum of ancestor in GeV |
    	| stoppy   | y component of end momentum of ancestor in GeV |
    	| stoppz   | z component of end momentum of ancestor in GeV |
    	| polx     | not filled |
    	| poly     | not filled |
    	| polz     | not filled |
    	| pprodpx  | For Numi, parent particle x-momentum prior to secondaries production [GeV] (different than startpx) |
    	| pprodpy  | For Numi, parent particle y-momentum prior to secondaries production [GeV] (different than startpx) |
    	| pprodpz  | For Numi, parent particle z-momentum prior to secondaries production [GeV] (different than startpx) |
    	| nucleus  | pdg(?) code of nucleus on which the interaction happened (For LBNF: Use PDG nuclear code for nuclide/isotope of interaction: 10LZZZAAAI, where L = #Lambda in nucleus, and I is the isomer (excited) level. Both L = I = 0 is assumed. |
    	| parIndex | index of parent in list of ancestors |
    	| proc     | string describing processes that created each ancestor |
    	| ivol     | string describing the volume in which the ancestor was created |
    	| imat     | string describing material where particle was created |

    - <a name="tgtexit"></a>Information contained in tgtexit object

        | *tgtexit* |     |
    	| --------- | --- |
    	| tvx | x position at which ancestor exited target in cm |
    	| tvy | y position at which ancestor exited target in cm |
    	| tvz | z position at which ancestor exited target in cm |
    	| tpx | x component of ancestor momentum in GeV at target exit |
    	| tpy | y component of ancestor momentum in GeV at target exit |
    	| tpz | z component of ancestor momentum in GeV at target exit |
    	| tptype | GEANT particle code of ancestor that exited target |
    	| tpgen | the generation number of the neutrino; beam protons have tgen=1; particle produced by p-C interactions have tgen=2 and so on |

    - <a name="traj"></a>Information contained in traj object

        | *traj* |     |
    	| -------| --- |
    	| trkx   | |
    	| trky   | |
    	| trkz   | |
    	| trkpx  | |
    	| trkpy  | |
    	| trkpz  | |

    - Particle codes used in variables

        | Particle | PDG code |
    	| -------- | -------- |
    	| $\pi^+$  | 211      |
    	| $\pi^-$  | -211     |
    	| $K^+$    | 321      |
    	| $K^-$    | -321     |
    	| $K^0_L$  | 130      |
    	| $\mu^+$  | -13      |
    	| $\mu^-$  | 13       |

    - <a name="decaycodes"></a>Decay codes

        | Code     | Process  |
    	| -------- | -------- |
    	| 0        | Unknown  |
		| 1        | $`K^0_L \rightarrow \nu_e + \pi^- + e^+`$           |
		| 2        | $`K^0_L \rightarrow \bar{\nu}_e + \pi^+ + e^-`$     |
		| 3        | $`K^0_L \rightarrow \nu_\mu + \pi^- + \mu^+`$       |
		| 4        | $`K^0_L \rightarrow \bar{\nu}_\mu + \pi^+ + \mu^-`$ |
		| 5        | $`K^+   \rightarrow \nu_\mu + \mu^+`$               |
		| 6        | $`K^+   \rightarrow \nu_e + \pi^0 + e^+`$           |
		| 7        | $`K^+   \rightarrow \nu_\mu + \pi^0 + \mu^+`$       |
		| 8        | $`K^-   \rightarrow \bar{\nu}_\mu + \mu^-`$         |
		| 9        | $`K^-   \rightarrow \bar{\nu}_e + \pi^0 + e^-`$     |
		| 10       | $`K^-   \rightarrow \bar{\nu}_\mu + \pi^0 + \mu^-`$ |
		| 11       | $`\mu^+ \rightarrow \bar{\nu}_\mu + \nu_e + e^+`$   |
		| 12       | $`\mu^- \rightarrow \nu_\mu + \bar{\nu}_e + e^-`$   |
		| 13       | $`\pi^+ \rightarrow \nu_\mu + \mu^+`$               |
		| 14       | $`\pi^- \rightarrow \bar{\nu}_\mu + \mu^-`$         |
		| 15       | $`\mu^- + (A,Z) \rightarrow \nu`$                   |

## Tracking planes

Tracking planes can be added at PreTarget, past Horn A/B/C, upstream of Decay pipe, and at HADeS.
If any of the tracking planes are enabled an ntuple with the following structure is added to the output file:

| Variable | Description |
| -------- | ----------- |
| run                                         | Run (job) number, which is the same as the seed number; this is the same as the job number in the dk2nu tree.
| potnum                                      | the unique ID number of the simulated proton from the beam, same as in the dk2nu tree.
| trackID                                     | geant4 track id of the particle passing through
| nP                                          | order in which the particle in question was added to the ntuple
| pdgCode                                     | pdg ID of the particle in question
| ImpWeight                                   | importance weight of event (all distributions must be weighted with this value)
| positionX, positionY, positionZ             | position where particle entered tracking plane, in centimeters. MCZero is origin and z axis runs along beamline
| momentumdirX, momentumdirY, momentumdirZ    | direction of particle's momentum when it entered the tracking plane
| mass                                        | mass of particle in MeV
| energy                                      | energy of particle in GeV
| momentumX, momentumY, momentumZ             | momentum in GeV
| PXPZ                                        | x momentum / z momentum
| PYPZ                                        | y momentum / z momentum
| PProductionX, PProductionY, PProductionZ    | parent production location in cm.
| PmomentumdirX, PmomentumdirY, PmomentumdirZ | parent momentum direction at production
| CProcessIDNum                               | ID number of creation process, defined in LBNEAnalysis.cc (see below)
| CProcessName                                | Creation process name. Only available for PreTarget tracking plane. 
| IsIncidentBeamProton                        | True if incident beam proton. Only available for PreTarget tracking plane.


The parent particle name & the creation process for the daughter particle are retained as a string ("parent"+"CreationProcessName") in G4LBNF via track->GetCreatorProcess()->GetProcessName(). 
The CProcessIDNum and corresponding "CreationProcessName" from src/LBNEAnalsyis.cc are given below:

| CProcessIDNum | Creation Process Name |
| ------------- | --------------------- |
| 0  | NA (or Beam Protons) |
| 1  | alphaInelastic |
| 2  | AntiLambdaInelastic |
| 3  | AntiNeutronInelastic |
| 4  | AntiProtonInelastic |
| 5  | AntiSigmaMinusInelastic |
| 6  | AntiSigmaPlusInelastic |
| 7  | AntiXiMinusInelastic |
| 8  | Decay |
| 9  | hadElastic |
| 10 | KaonMinusInelastic |
| 11 | KaonZeroLInelastic |
| 12 | KaonZeroSInelastic |
| 13 | LambdaInelastic |
| 14 | NeutronInelastic |
| 15 | PionMinusInelastic |
| 16 | PionPlusInelastic |
| 17 | ProtonInelastic |
| 18 | SigmaMinusInelastic |
| 19 | SigmaPlusInelastic |
| 20 | XiMinusInelastic |
| 21 | XiZeroInelastic |
| 22 | tInelastic |

## Muon monitors

When Muon Monitor tracking plane is enabled it adds AlcoveTracks tree to the output file.

| Variable | Description |
| -------- | ----------- |
| run                      | Run (job) number, which is the same as the seed number; this is the same as the job number in the dk2nu tree. |
| event                    | The unique ID number of the simulated proton from the beam, same as potnum |
| np                       | Number of particles in an event |
| ID[np][3]                | Particle ID at each alcove |
| alcoveBool[np][3]        | True if particle is at given alcove |
| ParID[np][3]             | Parent ID |
| PDG[np][3]               | Particle PDG code |
| impwt[np][3]             | Importance weight |
| x,y,z[np][3]             | x,y,z coordinates of particle(s) at each alcove |
| px,py,pz[np][3]          | x,y,z momentum components of particle(s) at each alcove |
| m[np][3]                 | Mass |
| E[np][3]                 | Energy |
| dEdx[np][3]              | |
| dEdx_ion[np][3]          | |
| cosTheta[np][3]          | |
| edep[np][3]              | |
| edep_ion[np][3]          | |
| nsteps[np][3]            | |
| parPDG[np][3]            | Parent PDG code |
| parE[np][3]              | Parent energy |
| parX,parY,parZ[np][3]    | Parent x, y, z coordinates at decay point |
| parPX,parPY,parPZ[np][3] | Parent x, y, z momentum components at decay point |
