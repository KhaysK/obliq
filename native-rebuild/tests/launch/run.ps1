# Starts the finished program on a real Windows desktop, uses it through
# look.mjs and saves pictures. Usage: run.ps1 <program folder> <picture folder>
param([Parameter(Mandatory)][string]$Program, [Parameter(Mandatory)][string]$Pictures)
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
New-Item -ItemType Directory -Force $Pictures | Out-Null
$env:WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS = '--remote-debugging-port=9222'
function Shot($name) {
  $b = [Windows.Forms.SystemInformation]::VirtualScreen
  $i = [Drawing.Bitmap]::new($b.Width, $b.Height)
  [Drawing.Graphics]::FromImage($i).CopyFromScreen($b.Location, [Drawing.Point]::Empty, $b.Size)
  $i.Save((Join-Path (Resolve-Path $Pictures) "$name.png"))
}
$bad = @()
function Look($step) {
  node "$PSScriptRoot/look.mjs" $step $Pictures
  if ($LASTEXITCODE -ne 0) { $script:bad += $step }
}
foreach ($dll in 'mpv.exe', 'vulkan-1.dll') {
  $s = Get-AuthenticodeSignature "$Program/wallpaper-runtime/$dll"
  "$dll signature: $($s.Status) $($s.SignerCertificate.Subject)"
}
$p = Start-Process "$Program/LumeShell.exe" -PassThru -WorkingDirectory $Program
Start-Sleep 25
Shot zapusk
'library', 'russian', 'pages', 'play' | ForEach-Object { Look $_ }
(New-Object -ComObject Shell.Application).MinimizeAll()
Start-Sleep 5
Shot stol-oboi
Get-Process mpv -ErrorAction SilentlyContinue | Format-Table Id, CPU, WorkingSet64
# A second start brings the window of the running program back.
Start-Process "$Program/LumeShell.exe" -WorkingDirectory $Program
Start-Sleep 6
Look widgets
(New-Object -ComObject Shell.Application).MinimizeAll()
Start-Sleep 5
Shot stol-vidzhety
Start-Process "$Program/LumeShell.exe" -WorkingDirectory $Program
Start-Sleep 5
Look english
(New-Object -ComObject Shell.Application).MinimizeAll()
Start-Sleep 4
Shot stol-english
$p.Refresh()
if ($p.HasExited) { $bad += "program closed with code $($p.ExitCode)" } else { "Running, window: $($p.MainWindowTitle)" }
Get-ChildItem "$Program/Data/logs" -ErrorAction SilentlyContinue | ForEach-Object { "--- $($_.Name)"; Get-Content $_ -Tail 25 }
Get-Process LumeShell, LumeIconHost, LumeTaskbarCore, mpv -ErrorAction SilentlyContinue | Stop-Process -Force
if ($bad) { throw "Not passed: $($bad -join ', ')" }
