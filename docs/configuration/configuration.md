# Configuration Parameters

Many of the configuration parameters can be set using one of these commands:

```text
/LBNF/parameters/setDouble FOLDER PARAMETER DBLVALUE [UNIT]
/LBNF/parameters/setInt FOLDER PARAMETER INTVALUE
/LBNF/parameters/setBool FOLDER PARAMETER BOOLVALUE
/LBNF/parameters/setString FOLDER PARAMETER STRVALUE
```

These commands inject the parameter from macro into the parameter registry used in simulation, and will typically override the default setting for the parameter.
To list the parameters that were used in the simulation add:

```text
/LBNF/parameters/printAll
```

at the end of your macro file.

All of the parameters are sorted into FOLDERs. For geoemtry components FOLDER is the instance name for that component. Most other parameters, like beam configuration or horn current are in Config folder.

> [!DANGER]
> Check that both FOLDER and PARAMETER are spelled correctly, otherwise the /LBNF/parameters/set... command just creates a new misspelled parameter in registry that never gets used.

## Set log verbosity level

```text
/LBNF/parameters/setString Config LogLevel INFO # DEBUG, INFO, WARN, ERROR
```

## Set horn current

```text
/LBNF/parameters/setDouble Config HornCurrent 300000 ampere
```

## Output GDML file

```text
/LBNF/parameters/setDouble Config OutputGDMLFile FILENAME.gdml
```
