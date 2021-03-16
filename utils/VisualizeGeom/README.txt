**Visualization in g4lbnf v3r5p7 using Paraview

**Point of contact: Sudeshna Ganguly (sganguly@fnal.gov) & Amit Bashyal (amit.bashyal@gmail.com)

**This document will explain the steps to produce visualization of the beamline with g4lbnf


*************************************************************************************************
This project will involve two steps.
Step1. Create Geant HepRep files by running simulation. 
Step2. Visualize those HepRep files via Paraview.
*************************************************************************************************
Following section will describe each step in details.


**************************************************************************************************
Step1. Create Geant HepRep files by running simulation
**************************************************************************************************

0.In g4lbne/src/LBNEDetectorConstruction.cc file check if in the following section "if(mName == "Vacuum")  visAtt = new G4VisAttributes(true);" G4VisAttributes is set to "true", NOT to "false".

***************************************************************************************************
In LBNEDetectorConstruction::GetMaterialVisAttrib(G4String mName)
G4VisAttributes* LBNEDetectorConstruction::GetMaterialVisAttrib(G4String mName){
  G4VisAttributes* visAtt;
  if(mName == "Vacuum")  visAtt = new G4VisAttributes(true); //this is originallly false...A. Bashyal
****************************************************************************************************

1. In order to run simulation so that it produces HepRep files, we need to add "/vis/" commands to the macro which will be used to create the geometries. Please add the following lines to your macro named for example as "mymacro.mac".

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


**NOTE: An example macro is added to the "/g4lbne/macros" directory.The name of the example macro is: OptimizedEngineeredJan2017.mac.Please look inside this macro for refernce. This macro contains the above "/vis/"commands. 

2. To run simulation, type:

./g4lbnf macros/mymacro.mac



3. You should get a "G4Data_trial.heprep" file as an output.


 
4. Run the following python script on the output heprep file by typing:
python split_heprep.py G4Data_trial.heprep

The python script can be copied from below:


************************************************************************

import os,sys
#By Laura J. Fields
# Check input
if len(sys.argv)<2:
    print "Usage:",sys.argv[0],"<file_to_split>"
    sys.exit()
if not os.path.exists(sys.argv[1]):
    print "error:",sys.argv[1],"is not a valid filepath"
if not sys.argv[1].endswith(".heprep"):
    print "error:",sys.argv[1],"does not appear to be a heprep file"
# Define input and output paths
input_path = os.path.dirname(sys.argv[1])
input_file = os.path.basename(sys.argv[1])
input_file_prefix = input_file.replace(".heprep","")
output_dir = os.path.join(input_path,input_file_prefix)
if not os.path.exists(output_dir):
    print "Making directory",output_dir
    os.makedirs(output_dir)
f = open(os.path.join(input_path,input_file))
lines = f.readlines()
f.close()
#for i in range(0,15):
#    print lines[i]
#sys.exit()
splitlines = []
geom_types = []
i = -1
for line_iter in range(0,len(lines)):
    stripline = lines[line_iter].strip()
    #print stripline
    if stripline.startswith("<?xml version"):
        splitlines.append([])
        i = i+1
        geom_types.append(lines[line_iter+6].split('"')[1])
        print lines[line_iter+6]
        #if any("Geometry" in s for s in lines):
        #    print lines
    splitlines[i].append(stripline)
    #print geom_types[i]
n_geometries = 0
n_events = 0
print geom_types
for i in range(0,len(splitlines)):
    if geom_types[i] == "Event":
        n_events = n_events+1
        output_file = input_file_prefix+"_Event_"+str(i)+".heprep"
    elif geom_types[i] == "Geometry":
        n_geometries = n_geometries+1
        print n_geometries
        output_file = input_file_prefix+"_Geometry_"+str(i)+".heprep"
    else:
        print "error: unrecognized file type:",geom_type
        sys.exit()
    f = open(os.path.join(output_dir,output_file),"w")
    for line in splitlines[i]:
        f.write(line+"\n")
    f.close()
 *****************************************************************************


**NOTE" The above python script can be found here:g4lbne/BeamSimStudies/VisualizeGeom


5. After running the pythn script, you should see a directory named G4Data_trial being created.There should be two files in this location. 
cd G4Data_trial
ls
G4Data_trial_Event_1.heprep  G4Data_trial_Geometry_0.heprep

6. Transfer these two files into your local working area. For example I copied them to the Desktop of my mac by doing:
sftp sganguly@dunegpvm06.fnal.gov
sftp> cd /dune/app/users/sganguly/g4lbne/G4Data_trial
sftp> get *.heprep /Users/sudeshnaganguly/Desktop

The G4Data_trial_Geometry_0.heprep file is the one that we want to visualize via Paraview. 



**************************************************************************************************
Step2. Visualize Geant HepRep files via Paraview
**************************************************************************************************
 
1. Download Paraview from here: http://www.paraview.org/

2. Download the GeantToVTK-1.4.zip file from this link: https://cdcvs.fnal.gov/redmine/projects/geanttovtk/wiki
(---> See the bottom of this page to download the necessary zip file. <---)

3.Unzip the GeantToVTK zip file into some directory ( cd someDirectory ; unzip /path/to/GeantToVTK-1.4.zip ) .

4. You must configure the GeantToVTKPlugin.xml file by cd'ing into the GeantToVTK-1.4 directory and running:
./install.sh

5. Note that this bakes in the current directory into the xml file so that ParaView can find python scripts. This means that you must not move these files to a different directory.

6.Launch ParaView. From the menu select Tools -> Manage Plugins...

7.On the new dialog box press the Load New... button. For the Files of type selector choose Server Manager XML.

8.Now navigate to and choose the GeantToVTKPlugin.xml file.

9.The dialog box should now show GeantToVTKPlugin at the bottom as Loaded. If you want to auto-load this plugin every time you start ParaView (a good idea), then click the expansion triangle and click on the Auto Load checkbox. If you don't do this step, you will have to repeat loading the plugin every time you start ParaView.

10.Now close the dialog box.

11. Next step is loading the G4Data_trial_Geometry_0.heprep file that you created by running your simulation.

12. To do that, start ParaView with the GeantToVTKPlugin loaded (see "Installation instructions" above). If you checked the "Auto Load" box, then the plugin is already loaded. You can always check by selecting from the menu Tools -> Manage Plugins... and looking for GeantToVTKPlugin with "Loaded" next to it.

13.If it is not there or is not loaded, then you probably moved the installation directory and ParaView can no longer find the Plugin. Install it again as per instructions above.

14. Now from the menu select File -> Open. Navigate and choose your G4Data_trial_Geometry_0.heprep file.

15. A More than one reader... dialog box will appear, select View geometry in Geant4 HeprepXML file.

16. You must press the Apply button after choosing a reader and setting parameters. Nothing will display unless you press Apply.

17. You can right click on the geometry and make it invisible to see what is inside.


*** For details on Paraview please consult this link: https://cdcvs.fnal.gov/redmine/projects/geanttovtk/wiki

 
