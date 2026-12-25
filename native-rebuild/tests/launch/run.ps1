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
# A pretend Steam with Wallpaper Engine on the test machine, nothing chosen in
# the Workshop yet. Never on a real computer: this replaces Steam's address.
$steam = Join-Path ([IO.Path]::GetTempPath()) 'Uyut Steam'
if ($env:CI) {
  New-Item -ItemType Directory -Force "$steam/steamapps" | Out-Null
  Set-Content "$steam/steamapps/appmanifest_431960.acf" '"AppState" {}'
  New-Item -Force 'HKCU:/Software/Valve/Steam' | Out-Null
  Set-ItemProperty 'HKCU:/Software/Valve/Steam' SteamPath ($steam -replace '\\', '/')
}
function Subscribe($number, $type, $title, $file, $preview) {
  $to = New-Item -ItemType Directory -Force "$steam/steamapps/workshop/content/431960/$number"
  Copy-Item "$Program/included-wallpapers/previews/$preview.jpg" "$to/preview.jpg"
  if ($type -eq 'video') { Copy-Item "$Program/included-wallpapers/$preview.mp4" "$to/$file" }
  @{ type = $type; title = $title; file = $file; preview = 'preview.jpg' } | ConvertTo-Json | Set-Content "$to/project.json"
}
$p = Start-Process "$Program/LumeShell.exe" -PassThru -WorkingDirectory $Program
Start-Sleep 25
Shot zapusk
'library', 'russian', 'pages', 'play' | ForEach-Object { Look $_ }
if ($env:CI) {
  Look steam-empty
  Subscribe 111 video 'Снежный дом' 'Снежный дом 1.mp4' snow
  Subscribe 222 video 'Sea' 'sea.mp4' sea
  Subscribe 333 scene 'Scene' 'scene.json' dunes
  Look steam
}
Look site
(New-Object -ComObject Shell.Application).MinimizeAll()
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
