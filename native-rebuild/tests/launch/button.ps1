# The button "Update" from end to end, with the real page of the project: a program
# built with an old number finds the newest version, downloads it, replaces itself and
# opens again. Usage: button.ps1 <program built with a low number> <picture folder>
param([Parameter(Mandatory)][string]$Program, [Parameter(Mandatory)][string]$Pictures)
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
New-Item -ItemType Directory -Force $Pictures | Out-Null
$env:WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS = '--remote-debugging-port=9222'
$Program = (Resolve-Path $Program).Path
$wanted = (Invoke-RestMethod 'https://github.com/KhaysK/obliq/releases/download/sborka-russkaya-versiya/updates.json').version
$before = (Get-FileHash "$Program/Obliq.exe").Hash
New-Item -ItemType Directory -Force "$Program/Data" | Out-Null; Set-Content "$Program/Data/mine.txt" 'mine'
$old = Start-Process "$Program/Obliq.exe" -PassThru -WorkingDirectory $Program; Start-Sleep 25
node "$PSScriptRoot/button.mjs" press $Pictures; if ($LASTEXITCODE -ne 0) { throw 'The update did not start' }
for ($i = 0; $i -lt 90 -and -not $old.HasExited; ++$i) { Start-Sleep 2 }
if (-not $old.HasExited) { throw 'The old program did not close' }
for ($i = 0; $i -lt 60 -and -not (Get-Process Obliq -ErrorAction SilentlyContinue | Where-Object Path -eq "$Program\Obliq.exe"); ++$i) { Start-Sleep 2 }
Start-Sleep 25
if (-not (Get-Process Obliq -ErrorAction SilentlyContinue | Where-Object Path -eq "$Program\Obliq.exe")) { Get-Content "$Program/.uyut-update/log.txt" -ErrorAction SilentlyContinue; throw 'The program did not open again' }
Start-Process "$Program/Obliq.exe" -WorkingDirectory $Program; Start-Sleep 8
node "$PSScriptRoot/button.mjs" version $Pictures $wanted; $right = $LASTEXITCODE -eq 0
"Program changed: $((Get-FileHash "$Program/Obliq.exe").Hash -ne $before), own files kept: $(Test-Path "$Program/Data/mine.txt")"
if (-not $right -or (Get-FileHash "$Program/Obliq.exe").Hash -eq $before -or -not (Test-Path "$Program/Data/mine.txt")) { throw 'The update is not whole' }
Get-Process Obliq, LumeIconHost, LumeTaskbarCore, mpv, frame-tools -ErrorAction SilentlyContinue | Stop-Process -Force
"ok   the button updated the program to $wanted"
