# Visualization

## Wormplot

Wormplotter allows you to visualize a slice of the geometry. It uses geantino interaction points along the line. To use it one needs to add several /vis/wormPlot commands to the macro file that define the range included in the plot (xMin, xMax, yMin, yMax) and the plane orientation (through xAxis and yAxis vectors). The commands should be placed after /LBNE/det/construct and /run/initialize commands and before /rub/beamOn command.
Following example will produce a plot of target and horn A.
```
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

## Paraview

**Point of contact: Sudeshna Ganguly (sganguly@fnal.gov) & Amit Bashyal (amit.bashyal@gmail.com)**
**This document will explain the steps to produce visualization of the beamline with g4lbnf**

*************************************************************************************************
This project will involve two steps.
1.  Create Geant HepRep files by running simulation. 
2.  Visualize those HepRep files via Paraview.
*************************************************************************************************

Following section will describe each step in details.

1. Create Geant HepRep files by running simulation
   **************************************************************************************************
    1. Update g4lbne/src/LBNEDetectorConstruction.cc if necessary and make sure visAtt for Vacuum is set to true
       In LBNEDetectorConstruction::GetMaterialVisAttrib(G4String mName)
       ```
       G4VisAttributes* LBNEDetectorConstruction::GetMaterialVisAttrib(G4String mName){
         G4VisAttributes* visAtt;
         if(mName == "Vacuum")  visAtt = new G4VisAttributes(true); //this is originallly false...A. Bashyal
       ```
    1. In order to run simulation so that it produces HepRep files, we need to add "/vis/" commands to the macro which will be used to create the geometries. Please add the following lines to your macro named for example as "mymacro.mac".
       ```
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
    1. Run the split_heprep.py python script which can be found [here](/utils/VisualizeGeom/split_heprep.py)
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
       ```
       sftp sganguly@dunegpvm06.fnal.gov
       sftp> cd /dune/app/users/sganguly/g4lbne/G4Data_trial
       sftp> get *.heprep /Users/sudeshnaganguly/Desktop
       ```   
       The G4Data_trial_Geometry_0.heprep file is the one that we want to visualize via Paraview. 
        
1. Visualize Geant HepRep files via Paraview
   **************************************************************************************************
    1. Download Paraview from here: http://www.paraview.org/
    1. Download the GeantToVTK-1.4.zip file from this link: https://cdcvs.fnal.gov/redmine/projects/geanttovtk/wiki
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
    1. Now close the dialog box.
    1. Next step is loading the G4Data_trial_Geometry_0.heprep file that you created by running your simulation.
    1. To do that, start ParaView with the GeantToVTKPlugin loaded (see "Installation instructions" above). If you checked the "Auto Load" box, then the plugin is already loaded. You can always check by selecting from the menu Tools -> Manage Plugins... and looking for GeantToVTKPlugin with "Loaded" next to it.
    1. If it is not there or is not loaded, then you probably moved the installation directory and ParaView can no longer find the Plugin. Install it again as per instructions above.
    1. Now from the menu select File -> Open. Navigate and choose your G4Data_trial_Geometry_0.heprep file.
    1. A More than one reader... dialog box will appear, select View geometry in Geant4 HeprepXML file.
    1. You must press the Apply button after choosing a reader and setting parameters. Nothing will display unless you press Apply.
    1. You can right click on the geometry and make it invisible to see what is inside.  
       **For details on Paraview please consult this link: https://cdcvs.fnal.gov/redmine/projects/geanttovtk/wiki**

 
