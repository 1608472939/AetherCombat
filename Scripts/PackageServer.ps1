param([Parameter(Mandatory)][string]$EngineDir)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot/..").Path
& "$EngineDir/Build/BatchFiles/RunUAT.bat" BuildCookRun "-project=$root/AetherCombat.uproject" -noP4 -server -noclient -serverplatform=Win64 -serverconfig=Development -build -cook -map=/Engine/Maps/Entry -stage -pak -archive "-archivedirectory=$root/Saved/ServerPackage" -unattended
if ($LASTEXITCODE) { throw 'Server packaging failed. Check that the engine supports Server targets.' }
