# g4lbnf

[![CI](https://github.com/DUNE/g4lbnf/actions/workflows/ci.yml/badge.svg)](https://github.com/DUNE/g4lbnf/actions/workflows/ci.yml) [![Documentation](https://github.com/DUNE/g4lbnf/actions/workflows/docs.yml/badge.svg)](https://github.com/DUNE/g4lbnf/actions/workflows/docs.yml)

![g4lbnf](docs/images/g4lbnf-logo.svg)

This repository contains a [geant4](https://geant4.web.cern.ch/) based application g4lbnf. This application is used to calculate the neutrino flux from the Long Baseline Neutrino Facility (LBNF) beamline, as well as to calculate the muon flux at the muon monitors (MuMS).

The code was moved here from the Fermilab's Redmine git. This is the official repository, and Redmine has been deprecated.

When predicting the neutrino flux g4lbnf should be used in conjunction with [PPFX](https://github.com/NuFluxSoftware/ppfx) which reweights the geant4 hadron production models to external hadron production data relevant to LBNF. PPFX is also used to predict the systematic uncertainties associated with hadron production.

Instructions on how to install and use g4lbnf can be found here [g4lbnf manual](https://dune.github.io/g4lbnf/) or download [pdf](https://github.com/DUNE/g4lbnf/releases/download/latest-manual/g4lbnf-manual-latest.pdf).
