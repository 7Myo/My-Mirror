$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$installer = Join-Path $root 'dist\MyMirror-Setup-x64.exe'
$appDir = Join-Path $env:LOCALAPPDATA 'Programs\My Mirror'
$link = Join-Path ([Environment]::GetFolderPath('Programs')) 'My Mirror.lnk'
$process = Start-Process $installer -ArgumentList '/VERYSILENT /SUPPRESSMSGBOXES /NORESTART' -Wait -PassThru
if ($process.ExitCode -ne 0) { throw "Installer exit: $($process.ExitCode)" }
if (!(Test-Path "$appDir\MyMirror.exe") -or !(Test-Path $link)) { throw 'Application or Start menu shortcut missing' }
$shell = New-Object -ComObject WScript.Shell
$shortcut = $shell.CreateShortcut($link)
if ($shortcut.TargetPath -ne "$appDir\MyMirror.exe") { throw 'Incorrect Start menu shortcut target' }
# The in-app updater replaces this executable without elevation.
$stream = [IO.File]::Open("$appDir\MyMirror.exe", 'Open', 'ReadWrite', 'None')
$stream.Dispose()
$process = Start-Process "$appDir\unins000.exe" -ArgumentList '/VERYSILENT /SUPPRESSMSGBOXES /NORESTART' -Wait -PassThru
if ($process.ExitCode -ne 0 -or (Test-Path $link) -or (Test-Path "$appDir\MyMirror.exe")) { throw 'Uninstall did not remove the application and shortcut' }
Write-Output 'Installation, Start menu shortcut, update permissions and uninstallation OK'
