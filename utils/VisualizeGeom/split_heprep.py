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
