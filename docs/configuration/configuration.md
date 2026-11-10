# Configuration

Many of the configuration parameters can be set using one of these commands:
```
/LBNF/parameters/setDouble FOLDER PARAMETER DBLVALUE [UNIT]
/LBNF/parameters/setInt FOLDER PARAMETER INTVALUE
/LBNF/parameters/setBool FOLDER PARAMETER BOOLVALUE
/LBNF/parameters/setString FOLDER PARAMETER STRVALUE
```
These commands inject the parameter from macro into the parameter registry used in simulation, and will typically override the default setting for the parameter.
To list the parameters that were used in the simulation add:
```
/LBNF/parameters/printAll
```
at the end of your macro file.

All of the parameters are sorted into FOLDERs. For geoemtry components FOLDER is the instance name for that component. Most other parameters, like beam configuration or horn current are in Config folder.

## Set log verbosity level
```
/LBNF/parameters/setString Config LogLevel INFO # DEBUG, INFO, WARN, ERROR
```

## Set horn current
```
/LBNF/parameters/setDouble Config HornCurrent 300000 ampere
```

## Output GDML file
```
/LBNF/parameters/setDouble Config OutputGDMLFile FILENAME.gdml
```

- [Primary Generator](configuration/primary-generator.md)
- [Geometry](configuration/geometry.md)
- [Output](configuration/output.md)
