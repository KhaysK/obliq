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
# Private memory of the program and everything it has started, in megabytes.
function Memory($when) {
  $all = Get-CimInstance Win32_Process
  $mine = @($p.Id); do { $n = $mine.Count; $mine = @($p.Id) + @($all | Where-Object { $mine -contains $_.ParentProcessId } | ForEach-Object ProcessId) | Select-Object -Unique } while ($mine.Count -gt $n)
  $groups = Get-Process -Id $mine -ErrorAction SilentlyContinue | Group-Object Name | ForEach-Object {
    $m = ($_.Group | Measure-Object PrivateMemorySize64, WorkingSet64 -Sum)
    "$($_.Name) x$($_.Count): $([int]($m[0].Sum / 1MB)) private, $([int]($m[1].Sum / 1MB)) in RAM"
  }
  "Memory, ${when}: " + ($groups -join '; ')
}
function Desktop($name) {
  (New-Object -ComObject Shell.Application).MinimizeAll(); Start-Sleep 5
  Shot $name; Memory $name
  Start-Process "$Program/LumeShell.exe" -WorkingDirectory $Program; Start-Sleep 5
}
$p = Start-Process "$Program/LumeShell.exe" -PassThru -WorkingDirectory $Program
Start-Sleep 25
Shot zapusk
'library', 'russian', 'pages', 'play' | ForEach-Object { Look $_ }
if ($env:CI) {
  Look steam-empty
  Subscribe 111 video 'Снежный дом' 'Снежный дом 1.mp4' snow
  Subscribe 222 video 'Sea' 'sea.mp4' sea
  Subscribe 333 application 'Program' 'a.exe' dunes
  Subscribe 701 scene 'Scene' 'scene.json' waves-dark
  '{"camera":{"center":"0 0 0","eye":"0 0 1","up":"0 1 0"},"general":{"ambientcolor":"0.3 0.3 0.3","skylightcolor":"0.3 0.3 0.3","clearcolor":"0.1 0.6 0.3","orthogonalprojection":{"width":1920,"height":1080}},"objects":[],"version":1}' |
    Set-Content "$steam/steamapps/workshop/content/431960/701/scene.json"
  Subscribe 702 web 'Страница' 'index.html' waves-light
  '<body style="margin:0;background:#7a1fa2;color:#fff;font:90px sans-serif;display:grid;place-items:center;height:100vh"><p id="a"></p><script>setInterval(()=>a.textContent="Web "+Math.round(performance.now()/1000),500)</script>' |
    Set-Content "$steam/steamapps/workshop/content/431960/702/index.html"
  Look steam
  Desktop stol-video
  Look steam-702; Desktop stol-web
  Look steam-701; Desktop stol-scena
  Look now-playing; Desktop stol-muzyka
  Look scene-pause
  Get-Process frame-tools -ErrorAction SilentlyContinue | Format-Table Id, CPU, PrivateMemorySize64, WorkingSet64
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
# The panel: on, seen, off again. The Dock and the island leave and come back with it.
Look panel-on
if (-not (Get-Process uyut-panel -ErrorAction SilentlyContinue)) { $bad += 'panel is not running' }
Desktop stol-panel
# Win+D has to work without the taskbar of Windows too.
$d = Add-Type -PassThru -Name D -Namespace K -MemberDefinition '[DllImport("user32.dll")] public static extern void keybd_event(byte k, byte s, uint f, UIntPtr e);'
foreach ($k in @(0x1B,0), @(0x1B,2), @(0x5B,0), @(0x44,0), @(0x44,2), @(0x5B,2)) { $d::keybd_event($k[0], 0, $k[1], [UIntPtr]::Zero); Start-Sleep -Milliseconds 150 }
Start-Sleep 4; Shot stol-panel-win-d
Start-Process "$Program/LumeShell.exe" -WorkingDirectory $Program; Start-Sleep 5
Look panel-off
Start-Sleep 3
if (Get-Process uyut-panel -ErrorAction SilentlyContinue | Where-Object { $_.WorkingSet64 -gt 20MB }) { $bad += 'panel is still running' }
if (Test-Path "$Program/Data/Panel/taskbar.txt") { $bad += 'the taskbar was not given back' }
Desktop stol-bez-paneli
# A minute minimized: the settings window closes and frees its memory, the program stays.
(New-Object -ComObject Shell.Application).MinimizeAll(); Start-Sleep 75
Memory 'a minute minimized'
$pages = (Invoke-RestMethod http://127.0.0.1:9222/json -ErrorAction SilentlyContinue) | ForEach-Object url
"Open pages: $($pages -join ' ')"
if ($pages -match 'index\.html') { $bad += 'the settings window is still open after a minute' }
if ($p.HasExited) { $bad += 'program closed with its window' }
Start-Process "$Program/LumeShell.exe" -WorkingDirectory $Program
Start-Sleep 12
Look english
(New-Object -ComObject Shell.Application).MinimizeAll()
Start-Sleep 4
Shot stol-english
$p.Refresh()
if ($p.HasExited) { $bad += "program closed with code $($p.ExitCode)" } else { "Running, window: $($p.MainWindowTitle)" }
Get-ChildItem "$Program/Data/logs" -ErrorAction SilentlyContinue | ForEach-Object { "--- $($_.Name)"; Get-Content $_ -Tail 25 }
Get-Process LumeShell, LumeIconHost, LumeTaskbarCore, mpv, frame-tools, uyut-panel -ErrorAction SilentlyContinue | Stop-Process -Force
if ($bad) { throw "Not passed: $($bad -join ', ')" }
