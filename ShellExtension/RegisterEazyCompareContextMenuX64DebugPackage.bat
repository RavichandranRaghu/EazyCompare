cd %~dp0..
powershell -c Add-AppxPackage %~dp0EazyCompareContextMenuPackage.msix -ExternalLocation %CD%\Build\x64\Debug
pause
