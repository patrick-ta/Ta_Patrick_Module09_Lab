param([Parameter(Mandatory=$true)][string]$EngineRoot)
& (Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor.exe') (Join-Path $PSScriptRoot 'CourseGame.uproject') '/Game/Course/Maps/L_Module09' -game -windowed -ResX=1280 -ResY=720
