# Output Format

The output consists of a root file that contains a neutrino tree and optional trees at various tracking planes.

## Neutrino Ntuple

The output neutrino ntuple is in the dk2nu format. Dk2nu is a flux ntuple format and associated library with methods for analyzing flux ntuples, for example for calculating location weights. See the [Dk2nu documentation](https://cdcvs.fnal.gov/redmine/projects/dk2nu/wiki). It is used by several Fermilab experiments, including DUNE, NOvA, and MINERvA.

The Dk2nu ntuple is essentially a list of neutrinos created by a beam simulation. Each neutrino is associated with a dk2nu object that contains detailed information about the neutrino kinematics and the kinematics of its hadron ancestors. See below for further details about the information contained in the dk2nu object and examples of how to produce spectra of interest from a dk2nu ntuple.

The beam simulation uses centimeters as its default unit of distance. The origin of the right-handed coordinate system is at MCZERO, the center of the upstream face of Horn A. The z axis is parallel to the beam, with the beam pointing in the positive z direction. The y axis points upward away from the earth.

Dk2nu output files generally contain two ntuples: a metadata ntuple and the neutrino ntuple.

### dkmetaTree

| *dkmeta* | Description |
| --- | --- |
| job | Simulation job number |
| pots | Number of protons on target simulated |
| beamsim | Text string describing the simulation that generated the file |
| physics | Text string describing the version of Geant and the physics list that generated the file |
| physcuts | Text string describing Geant4 tracking cuts |
| tgtcfg | Text string describing target configuration; in g4lbnf, it holds the name of the macro that was used to generate the file |
| horncfg | Text string describing horn configuration; meant to hold information about the horn current; was not set correctly as of g4lbnf v3r5 |
| dkvolcfg | Text string describing decay pipe configuration, such as helium |
| beam0X | Initial X position of the primary protons in cm |
| beam0Y | Initial Y position of the primary protons in cm |
| beam0Z | Initial Z position of the primary protons in cm |
| beamhwidth | Beam horizontal radius (RMS) in cm |
| beamvwidth | Beam vertical radius (RMS) in cm |
| beamdxdz | Initial proton dx/dz |
| beamdydz | Initial proton dy/dz |
| [location](#location-class) | Vectors with information about locations for which location weights were calculated; the first entry corresponds to random locations, with no location weighting |
| vintnames | Names associated with a vector of additional integers that can be added to the ntuple |
| vdblnames | Names associated with a vector of additional doubles that can be added to the ntuple |

#### Location class

| *location* | Description |
| --- | --- |
| x | X position of locations in cm |
| y | Y position of locations in cm |
| z | Z position of locations in cm |
| name | Text strings with location names |

### dk2nutree

| *dk2nu* | Description |
| --- | --- |
| job | Identifying job number |
| potnum | Proton number processed by simulation |
| jobindex | Unique number within the job |
| [decay](#decay-class) | Basic decay information |
| [nuray](#nuray-class) | Rays through detector fixed points |
| [ancestor](#ancestor-class) | Chain from proton to neutrino |
| ppvx | Production vertex x of nu parent |
| ppvy | Production vertex y of nu parent |
| ppvz | Production vertex z of nu parent |
| [tgtexit](#tgtexit-class) | Information about particles leaving the target |
| [traj](#traj-class) | Optional trajectory points |
| flagbits | Container for extra information desired by the user; not currently filled |
| vint | Container for extra information desired by the user. Currently filled for g4lbnf PPFX with the index being the latest ancestor index passing through the target |
| vdbl | Container for extra information desired by the user. Currently filled for g4lbnf PPFX with the amount of material crossed, in mol/cm² (path length × density / molar mass), by the parent, grandparent, and great-grandparent of the neutrino. There are 15 values, three (parent, grandparent, great-grandparent) for each of: Horn A inner conductor [0-2], Horn B inner conductor [3-5], decay pipe steel [6-8], decay pipe gas [9-11], and Horn C inner conductor [12-14]. The order matches vdblnames in dkmeta. |

#### Decay class

| *decay* | Description |
| --- | --- |
| norig | Neutrino origin: 1 = particle produced in the target or baffle, 3 = muon decay, 3 = all others |
| [ndecay](#decay-codes) | Decay code of the decay that produced the neutrino |
| ntype | Geant particle code of neutrino |
| vx | X component of neutrino vertex position in cm |
| vy | Y component of neutrino vertex position in cm |
| vz | Z component of neutrino vertex position in cm |
| pdpx | X component of final momentum of neutrino parent in GeV |
| pdpy | Y component of final momentum of neutrino parent in GeV |
| pdpz | Z component of final momentum of neutrino parent in GeV |
| ppdxdz | px/pz of parent at the parent production point |
| ppdydz | py/pz of parent at the parent production point |
| pppz | pz of parent at the parent production point in GeV |
| ppenergy | Energy of parent at the parent production point in GeV |
| ppmedium | Empty branch |
| ptype | PDG particle code of neutrino parent ([PDG Monte Carlo particle codes](https://pdg.lbl.gov/2007/reviews/montecarlorpp.pdf)) |
| muparpx | X component of neutrino grandparent momentum in GeV if the parent was a muon; -99999 if the parent was not a muon |
| muparpy | Y component of neutrino grandparent momentum in GeV if the parent was a muon; -99999 if the parent was not a muon |
| muparpz | Z component of neutrino grandparent momentum in GeV if the parent was a muon; -99999 if the parent was not a muon |
| mupare | Energy of neutrino grandparent in GeV if the parent was a muon; -99999 if the parent was not a muon |
| necm | Neutrino energy in the parent rest frame in GeV |
| nimpwt | Importance weight; should be applied to every distribution made with this ntuple |
| sumnimpwt2 | Cumulative sum of squared weights required for proper importance-weighting errors; it is not known whether this is filled in g4lbnf |

#### Nuray class

| *nuray* | Description |
| --- | --- |
| px | Vector of x components of neutrino momentum corresponding to each location specified in the metadata ntuple |
| py | Vector of y components of neutrino momentum corresponding to each location specified in the metadata ntuple |
| pz | Vector of z components of neutrino momentum corresponding to each location specified in the metadata ntuple |
| e | Vector of neutrino energies in GeV corresponding to each location specified in the metadata ntuple |
| wgt | Vector of weights that should be applied to produce spectra at the specified detector locations; the locations are described in the metadata ntuple |

#### Ancestor class

| *ancestor* | Description |
| --- | --- |
| pdg | PDG code of ancestor |
| startx | X component of start position of ancestor in cm |
| starty | Y component of start position of ancestor in cm |
| startz | Z component of start position of ancestor in cm |
| startt | Start time of particle in ns |
| startpx | X component of start momentum of ancestor in GeV |
| startpy | Y component of start momentum of ancestor in GeV |
| startpz | Z component of start momentum of ancestor in GeV |
| stoppx | X component of end momentum of ancestor in GeV |
| stoppy | Y component of end momentum of ancestor in GeV |
| stoppz | Z component of end momentum of ancestor in GeV |
| polx | Not filled |
| poly | Not filled |
| polz | Not filled |
| pprodpx | For NuMI, parent particle x momentum before secondary production in GeV; differs from startpx |
| pprodpy | For NuMI, parent particle y momentum before secondary production in GeV; differs from startpy |
| pprodpz | For NuMI, parent particle z momentum before secondary production in GeV; differs from startpz |
| nucleus | PDG code of nucleus on which the interaction occurred. For LBNF, use the PDG nuclear code 10LZZZAAAI, where L is the number of lambdas, Z is the atomic number, A is the mass number, I is the isomer level, and L = I = 0 by default |
| parIndex | Index of parent in the list of ancestors |
| proc | String describing processes that created each ancestor |
| ivol | String describing the volume in which the ancestor was created |
| imat | String describing the material where the particle was created |

#### tgtexit class

| *tgtexit* | Description |
| --- | --- |
| tvx | X position at which ancestor exited target in cm |
| tvy | Y position at which ancestor exited target in cm |
| tvz | Z position at which ancestor exited target in cm |
| tpx | X component of ancestor momentum in GeV at target exit |
| tpy | Y component of ancestor momentum in GeV at target exit |
| tpz | Z component of ancestor momentum in GeV at target exit |
| tptype | Geant particle code of ancestor that exited the target |
| tpgen | Generation number of the neutrino; beam protons have tgen=1, particles produced by p-C interactions have tgen=2, and so on |

#### traj class

| *traj* | Description |
| --- | --- |
| trkx | X coordinate of trajectory point |
| trky | Y coordinate of trajectory point |
| trkz | Z coordinate of trajectory point |
| trkpx | X component of trajectory momentum |
| trkpy | Y component of trajectory momentum |
| trkpz | Z component of trajectory momentum |

#### Particle codes used in variables

| Particle | PDG code |
| --- | --- |
| $\pi^+$ | 211 |
| $\pi^-$ | -211 |
| $K^+$ | 321 |
| $K^-$ | -321 |
| $K^0_L$ | 130 |
| $\mu^+$ | -13 |
| $\mu^-$ | 13 |

#### Decay codes

| Code | Process |
| --- | --- |
| 0 | Unknown |
| 1 | $K^0_L \rightarrow \nu_e + \pi^- + e^+$ |
| 2 | $K^0_L \rightarrow \bar{\nu}_e + \pi^+ + e^-$ |
| 3 | $K^0_L \rightarrow \nu_\mu + \pi^- + \mu^+$ |
| 4 | $K^0_L \rightarrow \bar{\nu}_\mu + \pi^+ + \mu^-$ |
| 5 | $K^+ \rightarrow \nu_\mu + \mu^+$ |
| 6 | $K^+ \rightarrow \nu_e + \pi^0 + e^+$ |
| 7 | $K^+ \rightarrow \nu_\mu + \pi^0 + \mu^+$ |
| 8 | $K^- \rightarrow \bar{\nu}_\mu + \mu^-$ |
| 9 | $K^- \rightarrow \bar{\nu}_e + \pi^0 + e^-$ |
| 10 | $K^- \rightarrow \bar{\nu}_\mu + \pi^0 + \mu^-$ |
| 11 | $\mu^+ \rightarrow \bar{\nu}_\mu + \nu_e + e^+$ |
| 12 | $\mu^- \rightarrow \nu_\mu + \bar{\nu}_e + e^-$ |
| 13 | $\pi^+ \rightarrow \nu_\mu + \mu^+$ |
| 14 | $\pi^- \rightarrow \bar{\nu}_\mu + \mu^-$ |
| 15 | $\mu^- + (A,Z) \rightarrow \nu$ |

## Tracking Planes

If any tracking planes or volumes were created, the tree with the following structure is added to the output file:

| Variable | Description |
| --- | --- |
| runID | Run (job) number, the same as the seed number and the dk2nu job number |
| eventID | Unique ID number of the simulated proton from the beam, the same as in the dk2nu tree |
| trackID | Geant4 track ID of the particle passing through |
| x, y, z | Position where the particle entered the tracking plane in centimeters; MCZero is the origin and the z axis runs along the beamline |
| px, py, pz | Momentum in GeV |
| dx, dy, dz | Direction of the particle momentum when it entered the tracking plane |
| pxpz | x momentum divided by z momentum |
| pypz | y momentum divided by z momentum |
| E | Energy of the particle in GeV |
| mass | Mass of the particle in MeV |
| prodX, prodY, prodZ | Production location in cm |
| prodPX, prodPY, prodPZ | Production momentum in GeV |
| prodDX, prodDY, prodDZ | Momentum direction at production |
| pdg | PDG ID of the particle |
| impWeight | Importance weight of the event; all distributions must be weighted with this value |
| edep | Energy deposited in the tracking volume |
| dL | Path length within the tracking volume |
| dedx | edep/dL |
| processID | ID number of creation process, defined in LBNEAnalysis.cc |
| processName | Creation process name; only available for the PreTarget tracking plane |

### Process ID

The parent particle name and the creation process for the daughter particle are retained as a string, `parent + CreationProcessName`, in G4LBNF through `track->GetCreatorProcess()->GetProcessName()`.

The `CProcessIDNum` values and corresponding `CreationProcessName` values from `src/LBNEAnalsyis.cc` are given below:

| CProcessIDNum | Creation Process Name |
| --- | --- |
| 0 | NA (or Beam Protons) |
| 1 | alphaInelastic |
| 2 | AntiLambdaInelastic |
| 3 | AntiNeutronInelastic |
| 4 | AntiProtonInelastic |
| 5 | AntiSigmaMinusInelastic |
| 6 | AntiSigmaPlusInelastic |
| 7 | AntiXiMinusInelastic |
| 8 | Decay |
| 9 | hadElastic |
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

## Muon Monitors

When the Muon Monitor tracking plane is enabled, it adds an `AlcoveTracks` tree to the output file.

| Variable | Description |
| --- | --- |
| run | Run (job) number, the same as the seed number and the dk2nu job number |
| event | Unique ID number of the simulated proton from the beam, the same as potnum |
| np | Number of particles in an event |
| `ID[np][3]` | Particle ID at each alcove |
| `alcoveBool[np][3]` | True if the particle is at a given alcove |
| `ParID[np][3]` | Parent ID |
| `PDG[np][3]` | Particle PDG code |
| `impwt[np][3]` | Importance weight |
| `x,y,z[np][3]` | x, y, z coordinates of particles at each alcove |
| `px,py,pz[np][3]` | x, y, z momentum components of particles at each alcove |
| `m[np][3]` | Mass |
| `E[np][3]` | Energy |
| `dEdx[np][3]` | dE/dx |
| `dEdx_ion[np][3]` | Ionization dE/dx |
| `cosTheta[np][3]` | Cosine of the polar angle |
| `edep[np][3]` | Energy deposited |
| `edep_ion[np][3]` | Ionization energy deposited |
| `nsteps[np][3]` | Number of steps |
| `parPDG[np][3]` | Parent PDG code |
| `parE[np][3]` | Parent energy |
| `parX,parY,parZ[np][3]` | Parent x, y, z coordinates at the decay point |
| `parPX,parPY,parPZ[np][3]` | Parent x, y, z momentum components at the decay point |
