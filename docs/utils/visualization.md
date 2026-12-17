# Visualization

## Wormplot

Wormplotter allows you to visualize a slice of the geometry. It uses geantino interaction points along the line. To use it one needs to add several /vis/wormPlot commands to the macro file that define the range included in the plot (xMin, xMax, yMin, yMax) and the plane orientation (through xAxis and yAxis vectors). The commands should be placed after /LBNE/det/construct and /run/initialize commands and before /rub/beamOn command.
Following example will produce a plot of target and horn A.

```text
/vis/wormPlot/xAxis 0.0 0.0 1.0
/vis/wormPlot/yAxis 0.0 1.0 0.0
/vis/wormPlot/xName "z(cm)"
/vis/wormPlot/yName "y(cm)"
/vis/wormPlot/xMin -60.0 cm
/vis/wormPlot/xMax 250.0 cm
/vis/wormPlot/yMin -30.0 cm
/vis/wormPlot/yMax 30.0 cm
/vis/wormPlot/createPlot target_and_hornA.png
```

## 3D models of components

The pictures and 3D models of the target and the horns shown in [Geometry](../configuration/geometry.md#cantilevertarget) are made by

```bash
bash ci/geometry-vis.sh
```

It needs g4lbnf built with Geant4 11.2 or newer and writes `<name>.png` and `<name>.wrl` for Target, HornA, HornB and HornC to `docs/images/geometry`. These files are not kept in the repository. The CI workflow makes them and the documentation workflows download them (`utils/docs/fetch_geometry_vis.sh`), so run the script only to see them in a local build of the documentation.

The script runs [component_model.mac](https://github.com/DUNE/g4lbnf/blob/main/macros/vis/component_model.mac) once for each component. The macro uses two commands to select what is drawn:

```text
/LBNF/vis/minDensity 0.1 g/cm3
/LBNF/vis/showComponents HornB HornBStripline
```

`/LBNF/vis/showComponents` takes a list of component instance names (or `all`) and makes only the volumes built by these components visible, colored by material. It selects volumes by the component that built them and not by the mother volume, so the target can be drawn without Horn A even though it is placed in the Horn A volume. Volumes made of a material lighter than `/LBNF/vis/minDensity` stay hidden. With 0.1 g/cm3 these are the gas volumes (air, helium), while water is drawn. Both commands only change the visibility of the volumes. The drawing is done with the usual `/vis/` commands after `/run/initialize`, with any Geant4 driver.

The macro draws each component with the VRML2FILE driver, as it is and with a quarter cut away, and [vrml_model.py](https://github.com/DUNE/g4lbnf/blob/main/utils/VisualizeGeom/vrml_model.py) puts the two drawings in one VRML 2.0 file with a camera that fits the component. The file can be opened with any VRML viewer. Lengths are in mm and the origin is at the center of the component.

## Paraview

This project will involve two steps.

1. Create Geant HepRep files by running simulation.
2. Visualize those HepRep files via Paraview.

Following subsections will describe each step in details.

### Create Geant HepRep files by running simulation

1. Update g4lbne/src/LBNEDetectorConstruction.cc if necessary and make sure visAtt for Vacuum is set to true
    In LBNEDetectorConstruction::GetMaterialVisAttrib(G4String mName)

    ```cpp
    G4VisAttributes* LBNEDetectorConstruction::GetMaterialVisAttrib(G4String mName){
      G4VisAttributes* visAtt;
      if(mName == "Vacuum")  visAtt = new G4VisAttributes(true); //this is originallly false...
    ```

1. In order to run simulation so that it produces HepRep files, we need to add "/vis/" commands to the macro which will be used to create the geometries. Please add the following lines to your macro named for example as "mymacro.mac".

    ```text
    /event/verbose 0
    /tracking/verbose 0

    /vis/open HepRepXML
    #/vis/heprep/addPointAttributes
    /vis/heprep/appendGeometry False
    /vis/scene/create G4Data_trial.heprep
    /vis/scene/add/volume
    #/vis/scene/create
    ##

    #/vis/scene/add/trajectories
    /vis/sceneHandler/attach
    /vis/viewer/flush

    /LBNE/run/SetSelectionByImportanceWeight True
    /LBNE/run/setRunID 11
    /LBNE/rndm/setRndmSeed 11
    #
    # If NOT using an external hadron file then this establishes how
    # many particles(protons) to use during the simulation. To be consistent
    # with past neutrino ntuples each run uses 500000 or 100000 protons
    #
    /LBNE/run/NEvents 2
    ```

    NOTE: An example macro is added to the "/g4lbne/macros" directory.The name of the example macro is: OptimizedEngineeredJan2017.mac.Please look inside this macro for refernce. This macro contains the above "/vis/" commands.

1. To run simulation, type:

    ```bash
    bin/g4lbnf macros/mymacro.mac
    ```

1. You should get a "G4Data_trial.heprep" file as an output.

1. Run the [split_heprep.py](/utils/VisualizeGeom/split_heprep.py) script

    ```bash
    python split_heprep.py G4Data_trial.heprep
    ```

1. After running the python script, you should see a directory named G4Data_trial being created. There should be two files in this location.

    ```bash
    cd G4Data_trial
    ls
    G4Data_trial_Event_1.heprep  G4Data_trial_Geometry_0.heprep
    ```

1. Transfer these two files into your local working area. For example I copied them to the Desktop of my mac by doing:

    ```bash
    sftp <username>@<gpvmhost>
    sftp> cd <remote-path-to-G4Data_trial>
    sftp> get *.heprep <local-directory>
    ```

The G4Data_trial_Geometry_0.heprep file is the one that we want to visualize via Paraview.

### Visualize Geant HepRep files via Paraview
  
1. [Download Paraview](http://www.paraview.org/)
1. [Download the GeantToVTK-1.4.zip file](https://cdcvs.fnal.gov/redmine/projects/geanttovtk/wiki)  
   (---> See the bottom of this page to download the necessary zip file. <---)
1. Unzip the GeantToVTK zip file into some directory ( cd someDirectory ; unzip /path/to/GeantToVTK-1.4.zip ) .
1. You must configure the GeantToVTKPlugin.xml file by cd'ing into the GeantToVTK-1.4 directory and running:

    ```bash
    ./install.sh
    ```

1. Note that this bakes in the current directory into the xml file so that ParaView can find python scripts. This means that you must not move these files to a different directory.
1. Launch ParaView. From the menu select Tools -> Manage Plugins...
1. On the new dialog box press the Load New... button. For the Files of type selector choose Server Manager XML.
1. Now navigate to and choose the GeantToVTKPlugin.xml file.
1. The dialog box should now show GeantToVTKPlugin at the bottom as Loaded. If you want to auto-load this plugin every time you start ParaView (a good idea), then click the expansion triangle and click on the Auto Load checkbox. If you don't do this step, you will have to repeat loading the plugin every time you start ParaView.
1. Close the dialog box.
1. Next step is loading the G4Data_trial_Geometry_0.heprep file that you created by running your simulation.
1. To do that, start ParaView with the GeantToVTKPlugin loaded (see "Installation instructions" above). If you checked the "Auto Load" box, then the plugin is already loaded. You can always check by selecting from the menu Tools -> Manage Plugins... and looking for GeantToVTKPlugin with "Loaded" next to it.
1. If it is not there or is not loaded, then you probably moved the installation directory and ParaView can no longer find the Plugin. Install it again as per instructions above.
1. Now from the menu select File -> Open. Navigate and choose your G4Data_trial_Geometry_0.heprep file.
1. A More than one reader... dialog box will appear, select View geometry in Geant4 HeprepXML file.
1. You must press the Apply button after choosing a reader and setting parameters. Nothing will display unless you press Apply.
1. You can right click on the geometry and make it invisible to see what is inside.  
**[More on Paraview](https://cdcvs.fnal.gov/redmine/projects/geanttovtk/wiki)**
