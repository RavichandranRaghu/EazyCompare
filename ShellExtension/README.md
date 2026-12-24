# File Explorer menu

The right-click menu of Eazy Compare for File Explorer. [BUILDING.md](../Docs/BUILDING.md) tells how to build it.

## Test another build

Eazy Compare stores the path of the program that the menu starts each time the options are closed. To always use one build, create the text value `PriExecutable` with the full path of its `EazyCompare.exe` in this registry key:

```
HKEY_CURRENT_USER\Software\EazyCompare
```
