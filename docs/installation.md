# Installation

1.  Clone git repo if you haven't done this before.
    Go to the directory where you want to setup your work (likely within /exp/dune/app/users/$USER if on dune gpvm). 
    ```bash
    git clone git@github.com:zarko1/g4lbnf.git
    cd g4lbnf
    ```

2.  Setup g4lbnf environment
    To setup environmebt on dune gpvm run: 
    ```bash
    source /cvmfs/dune.opensciencegrid.org/dune-spack/spack-v0.23.0-fermi/BIWG/setup-env.sh 
    spacktivate g4lbnf-geant4-10-4-3-gcc-12-2-0-cxx17-prof-almalinux9-x86_64_v2
    export G4LBNE_DIR=`pwd`
    ```

    Otherwise here is a list of packages that are setup with g4lbnf-geant4-10-4-3-gcc-12-2-0-cxx17-prof-almalinux9-x86_64_v2 spack environment
    - gcc@12.2.0
    - root@6.32.06
    - dk2nudata@01.10.01
    - geant4@10.4.3
    - boost@1.86.0
    - ifdhc@2.7.2

3.  Build the simulation
    ```bash
    cmake -B build
    cd build
    make
    ```

   This will create bin and lib subdirectories in your g4lbnf directory. The g4lbnf executable will be placed in bin directory along with other useful utilities.