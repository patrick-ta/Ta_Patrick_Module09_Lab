param([Parameter(Mandatory=$true)][string]$EngineRoot,[switch]$Baseline)
$ErrorActionPreference='Stop'
$exe=Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
$project=Join-Path $PSScriptRoot 'CourseGame.uproject'
$report=Join-Path $PSScriptRoot 'Saved/Verification/Module09.csv'
if(Test-Path -LiteralPath $report){Remove-Item -LiteralPath $report}
$argsList=@($project,'/Game/Course/Maps/L_Module09','-game','-nullrhi','-unattended','-nosound','-nosplash','-TripleVerify')
if($Baseline){$argsList+='-LabBaseline'}
& $exe @argsList
if(!(Test-Path -LiteralPath $report)){throw 'No fresh verification report was produced.'}
$content=Get-Content -Raw $report
Write-Host $content
if($content -notmatch 'Overall,PASS' -or $content -match ',FAIL'){throw 'Verification failed. Read the report above.'}
