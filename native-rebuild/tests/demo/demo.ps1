# Films the program on a clean Full HD desktop. Usage: demo.ps1 <program> <out> <ru|en>
param([string]$Program, [string]$Out, [string]$Lang)
$ErrorActionPreference = 'Continue'
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
New-Item -ItemType Directory -Force $Out | Out-Null; $Out = (Resolve-Path $Out).Path; $Program = (Resolve-Path $Program).Path
$env:WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS = '--remote-debugging-port=9222'
Add-Type -Namespace D -Name H -MemberDefinition @'
public delegate bool P(IntPtr w, IntPtr l);
[DllImport("user32.dll")] public static extern bool EnumWindows(P p, IntPtr l);
[DllImport("user32.dll")] public static extern void keybd_event(byte k, byte s, uint f, UIntPtr e);
[DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
[DllImport("user32.dll")] public static extern bool GetCursorPos(out POINT p);
[DllImport("user32.dll")] public static extern void mouse_event(uint f, int x, int y, int d, UIntPtr e);
[DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern IntPtr FindWindowW(string c, string t);
[DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern int GetClassNameW(IntPtr w, System.Text.StringBuilder s, int n);
[DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr w);
[DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr w, out RECT r);
[DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr w, int how);
[DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr w, IntPtr a, int x, int y, int cx, int cy, uint f);
[DllImport("user32.dll")] public static extern IntPtr SendMessageW(IntPtr w, uint m, IntPtr a, IntPtr b);
public struct POINT { public int X, Y; }
public struct RECT { public int L, T, R, B; }
public static System.Collections.Generic.List<string> All() { var r = new System.Collections.Generic.List<string>();
  EnumWindows((w, l) => { if (IsWindowVisible(w)) { var s = new System.Text.StringBuilder(200); GetClassNameW(w, s, 200); r.Add(w.ToInt64() + " " + s); } return true; }, IntPtr.Zero); return r; }
'@
$h = [D.H]; $z = [UIntPtr]::Zero
function Rect($w) { $r = New-Object D.H+RECT; $null = $h::GetWindowRect($w, [ref]$r); $r }
function Win($class) { $h::FindWindowW($class, [NullString]::Value) }
function Down($c) { $h::keybd_event($c, 0, 0, $z); Start-Sleep -Milliseconds 40 }
function Up($c) { $h::keybd_event($c, 0, 2, $z); Start-Sleep -Milliseconds 40 }
function Press { foreach ($c in $args) { Down $c }; for ($i = $args.Count - 1; $i -ge 0; --$i) { Up $args[$i] } }
# A hand that moves evenly, not in jumps.
function Glide($x, $y, $ms = 600) {
  $p = New-Object D.H+POINT; $null = $h::GetCursorPos([ref]$p); $t = [Diagnostics.Stopwatch]::StartNew()
  do { $q = [Math]::Min(1, $t.ElapsedMilliseconds / $ms); $e = $q * $q * (3 - 2 * $q)
    $null = $h::SetCursorPos($p.X + ($x - $p.X) * $e, $p.Y + ($y - $p.Y) * $e); $h::mouse_event(1, 0, 0, 0, $z); Start-Sleep -Milliseconds 12 } while ($q -lt 1)
}
function Click { $h::mouse_event(2, 0, 0, 0, $z); Start-Sleep -Milliseconds 80; $h::mouse_event(4, 0, 0, 0, $z) }
function Type($text) { foreach ($c in $text.ToCharArray()) { [Windows.Forms.SendKeys]::SendWait($(if ('%+^~(){}[]'.Contains($c)) { "{$c}" } else { "$c" })); Start-Sleep -Milliseconds 90 } }
function Shot($name) {
  $i = [Drawing.Bitmap]::new(1920, 1080); [Drawing.Graphics]::FromImage($i).CopyFromScreen(0, 0, 0, 0, $i.Size); $i.Save("$Out/$name.png"); $i.Dispose()
}
function Do-It { $args | ForEach-Object { ConvertTo-Json $_ -Compress -Depth 6 } | node "$PSScriptRoot/demo.mjs" }
function Hide-All { (New-Object -ComObject Shell.Application).MinimizeAll(); Start-Sleep -Milliseconds 900 }
function Open { Start-Process "$Program/Obliq.exe" -WorkingDirectory $Program; Start-Sleep 5 }
# The settings window stays open, only beyond the edge of the screen: put away, it closes itself.
function Aside { $w = Win 'LumeOriginalPageWindow'; if ($w -eq [IntPtr]::Zero) { $w = Win 'LumeNativeRebuildWindow' }; $null = $h::SetWindowPos($w, [IntPtr]::Zero, 2600, 100, 0, 0, 0x15); Start-Sleep -Milliseconds 500 }
# Windows of the rented computer itself.
function Sweep { Get-Process | Where-Object { $_.Name -match '^(SystemProperties|SystemSettings|ServerManager|rundll32)' } | Stop-Process -Force -ErrorAction SilentlyContinue }
function Away { $null = $h::SetCursorPos(1919, 620); $h::mouse_event(1, 0, 0, 0, $z) }
$script:cam = $null
function Film($name) {
  $i = [Diagnostics.ProcessStartInfo]::new((Get-Command ffmpeg).Source, "-hide_banner -loglevel warning -y -f gdigrab -framerate 30 -draw_mouse 1 -i desktop -c:v libx264 -preset ultrafast -crf 14 -pix_fmt yuv420p `"$Out/$name.mkv`"")
  $i.RedirectStandardInput = $true; $i.UseShellExecute = $false; $i.CreateNoWindow = $true
  $script:cam = [Diagnostics.Process]::Start($i); Start-Sleep -Milliseconds 1500
}
function Cut { $script:cam.StandardInput.Write('q'); if (-not $script:cam.WaitForExit(30000)) { $script:cam.Kill() }; "filmed" }

# A clean desktop: no foreign icons, no console, no taskbar.
"Screen: $([Windows.Forms.SystemInformation]::VirtualScreen)"
$adv = 'HKCU:/Software/Microsoft/Windows/CurrentVersion/Explorer/Advanced'
Set-ItemProperty $adv HideIcons 1; Set-ItemProperty $adv ShowTaskViewButton 0
Set-ItemProperty 'HKCU:/Software/Microsoft/Windows/CurrentVersion/Themes/Personalize' EnableTransparency 1 -ErrorAction SilentlyContinue
Stop-Process -Name explorer -Force; Start-Sleep 6; if (-not (Get-Process explorer -ErrorAction SilentlyContinue)) { Start-Process explorer; Start-Sleep 5 }
Sweep
foreach ($line in $h::All()) { $id, $class = $line -split ' ', 2; if ($class -match 'ConsoleWindowClass|CASCADIA') { $null = $h::ShowWindow([IntPtr][long]$id, 0) } }
$p = Start-Process "$Program/Obliq.exe" -PassThru -WorkingDirectory $Program; Start-Sleep 25
Do-It @('run', "document.querySelector('[data-titlebar-settings]').click();await new Promise(r=>setTimeout(r,1200));const s=document.querySelector('[data-setting=`"language`"]');s.value='$Lang';s.dispatchEvent(new Event('change',{bubbles:true}));return s.value")
Start-Sleep 3
Do-It @('send','taskbar','hideBehavior','fully-hidden') @('send','taskbar','autoHide',$true) @('send','taskbar','enabled',$true) @('wall','included-aurora') @('send','dynamicIsland','enabled',$true) @('send','dock','enabled',$true)
Start-Sleep 5
$tray = Win 'Shell_TrayWnd'; "Taskbar still visible: $($h::IsWindowVisible($tray))"; if ($h::IsWindowVisible($tray)) { $null = $h::ShowWindow($tray, 0) }
# Widgets, each put in its place as it appears: a column on the left, the clock above, a column on the right.
$city = if ($Lang -eq 'ru') { 'geo-524901' } else { 'geo-2643743' }
$left = 90; $right = 90
$script:places = @{}
function Widget($side, $commands) {
  $was = $h::All(); Do-It @commands; Start-Sleep 3
  foreach ($line in $h::All()) {
    if ($was -contains $line) { continue }; $id, $class = $line -split ' ', 2
    if ($class -notmatch 'DesktopWidget|DesktopClock|DesktopCalendar') { continue }
    $w = [IntPtr][long]$id; $r = Rect $w; $wide = $r.R - $r.L; $high = $r.B - $r.T
    "$class $wide x $high -> $side"
    $x = if ($side -eq 'left') { 70 } elseif ($side -eq 'right') { 1920 - 70 - $wide } else { (1920 - $wide) / 2 }
    $y = if ($side -eq 'left') { $script:left } elseif ($side -eq 'right') { $script:right } else { 250 }
    $null = $h::SendMessageW($w, 0x231, [IntPtr]::Zero, [IntPtr]::Zero)
    $null = $h::SetWindowPos($w, [IntPtr]::Zero, $x, $y, 0, 0, 0x15)
    $null = $h::SendMessageW($w, 0x232, [IntPtr]::Zero, [IntPtr]::Zero)
    if ($side -eq 'left') { $script:left += $high + 24 }; if ($side -eq 'right') { $script:right += $high + 24 }
    break
  }
}
$script:left = 90; $script:right = 90
Widget left @(,@('send','weather','enabled',$true)); Do-It @('send','weather','city',$city)
Widget left @(,@('send','calendar','enabled',$true))
Widget middle @(,@('send','clock','enabled',$true))
Widget right @(,@('tools','set',@{key='formulaWidget';value=$true}))
Widget right @(,@('send','pomodoro','enabled',$true))
Widget right @(,@('send','countdown','enabled',$true))
Start-Sleep 8; Sweep; Hide-All; Away; Start-Sleep 4; Shot '01-usual'
"Windows:"; $h::All() | ForEach-Object { $id, $class = $_ -split ' ', 2; $r = Rect ([IntPtr][long]$id); "$class $($r.L) $($r.T) $($r.R) $($r.B)" }

# 1. The desktop, the hand along the Dock. Without a graphics card a live wallpaper takes all the power, so the films have still ones.
Open; Do-It @('wall','included-milkyway'); Start-Sleep 3; Hide-All; Away; Start-Sleep 2; Shot '01-still'
Sweep; $dock = Win 'LumeNativeDesktopDockBar'; $r = Rect $dock; $y = ($r.T + $r.B) / 2; $wideDock = $r.R - $r.L
Film dock; Start-Sleep 2; Glide ($r.L + 30) $y 900; Glide ($r.R - 90) $y 2600; Glide ($r.L + $wideDock / 2) $y 1500; Start-Sleep 1; Shot '02-dock'; Glide 1500 700 700; Start-Sleep 1; Cut

# 2. Themes, one after another, with wallpapers that suit them.
$themes = @(@('material','mountains'),@('caelestia','silk'),@('race','waves-dark'),@('tokyo-night','milkyway'),@('sakura','waves-light'),@('andrea','dunes'),@('jan','silk'),@('synth-wave','sea'),@('decay-green','aurora'),@('gruvbox','forest'),@('mocha','mist'),@('edge-runner','milkyway'),@('graphite','snow'),@('z0mbi3','waves-dark'),@('h4ck3r','aurora'))
Sweep; Open
Do-It @('run', "document.querySelector('[data-titlebar-settings]').click();await new Promise(r=>setTimeout(r,1000));document.querySelector('button[data-settings-section=`"themes`"]').click();return 1")
Start-Sleep 1; Shot '03-themes-page'; Aside; Away
# One conversation for all themes, so that they change evenly.
$dockY = 0
for ($n = 0; $n -lt $themes.Count; $n += 5) {
  foreach ($t in $themes[$n..([Math]::Min($n + 4, $themes.Count - 1))]) {
    Do-It @('wall',"included-$($t[1])") @('wait',900) @('run',"document.querySelector('[data-theme-choice=`"$($t[0])`"]').click();await new Promise(r=>setTimeout(r,800));return document.documentElement.dataset.wholeTheme")
    $r = Rect (Win 'LumeNativeDesktopDockBar'); Start-Sleep -Milliseconds 2500
    if ($t[0] -in 'material','caelestia','race','tokyo-night','sakura','andrea','jan') { $null = $h::SetCursorPos($r.R - 50, ($r.T + $r.B) / 2); Click; Start-Sleep -Milliseconds 2500; Shot "theme-$($t[0])"; $null = $h::SetCursorPos(960, 700); Click; Away; Start-Sleep -Milliseconds 600 }
    else { Start-Sleep 2; Shot "theme-$($t[0])" }
  }
}
Do-It @('wall','included-mountains') @('run', "document.querySelector('[data-theme-choice=`"dark-violet`"]').click();return 1")
Start-Sleep 2; Hide-All; Sweep; Start-Sleep 2

# 3. Search: a sum, then a timer on the island.
$timer = if ($Lang -eq 'ru') { 'таймер 5с чай' } else { 'timer 5s tea' }
Film search; Press 0x5B 0x53; Start-Sleep 2; Type '15% of 8400'; Start-Sleep 2; Shot '04-search'; Press 0x1B; Start-Sleep 1; if (-not $h::IsWindowVisible((Win 'UyutSearch'))) { Press 0x5B 0x53; Start-Sleep 1 }
Type $timer; Start-Sleep 1; Shot '05-timer'; Press 0x0D; Start-Sleep 7; Shot '06-island'; Start-Sleep 2; Cut
if ($h::IsWindowVisible((Win 'UyutSearch'))) { Press 0x1B; Press 0x1B }

# 4. Alt+Tab with real windows.
$note = "$env:TEMP/Ideas.txt"; Set-Content $note $(if ($Lang -eq 'ru') { "Планы на неделю`r`n`r`n- Собрать тему под новые обои`r`n- Позвонить в сервис`r`n- Купить кофе" } else { "Plans for the week`r`n`r`n- A theme for the new wallpaper`r`n- Call the garage`r`n- Buy coffee" }) -Encoding utf8
Start-Process notepad $note; Start-Process mspaint "`"$Program\included-wallpapers\mountains.jpg`""; Start-Process explorer "$Program\included-wallpapers\previews"
Start-Process "$env:ProgramFiles/Google/Chrome/Application/chrome.exe" "--no-first-run --no-default-browser-check --user-data-dir=$env:TEMP/ch --window-size=1200,800 https://en.wikipedia.org/wiki/Aurora"
Start-Sleep 9; Sweep
Film alttab; Down 0x12; Press 0x09; Start-Sleep 2; Press 0x09; Start-Sleep 1; Press 0x09; Start-Sleep 1; Shot '07-alttab'; Press 0x50; Press 0x41; Start-Sleep 2; Shot '08-alttab-search'; Up 0x12; Start-Sleep 2; Cut
Get-Process notepad, mspaint, chrome -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep 1
(New-Object -ComObject Shell.Application).Windows() | ForEach-Object { try { $_.Quit() } catch { } }

# 5. The control center and Claude Code on the island.
Hide-All; Sweep; $dock = Win 'LumeNativeDesktopDockBar'; $r = Rect $dock
Film center; Glide ($r.R - 50) (($r.T + $r.B) / 2) 900; Click; Start-Sleep 3; Shot '09-center'; Glide 700 500 700; Click; Start-Sleep 1; Cut
Open; Do-It @('wall','included-dunes') @('tools','claude',@{value=$true}); Start-Sleep 2; Hide-All; Away
function Hook($json) { $json | cmd /c "`"$Program\Obliq.exe`" --agent-event claude" }
Film claude
Hook '{"session_id":"t1","cwd":"C:\\Work\\my-app","transcript_path":"","hook_event_name":"UserPromptSubmit","prompt":"x"}'; Start-Sleep 2
Hook '{"session_id":"t1","cwd":"C:\\Work\\my-app","hook_event_name":"Notification","notification_type":"permission_prompt","message":"Claude needs your permission to use Bash"}'; Start-Sleep 2; Shot '10-claude'; Start-Sleep 3
Hook '{"session_id":"t1","cwd":"C:\\Work\\my-app","hook_event_name":"Stop","last_assistant_message":"Done: all tests pass."}'; Start-Sleep 2; Shot '11-claude-done'; Start-Sleep 2; Cut

# 6. The program's own window.
Open; Do-It @('run', "document.querySelector('[data-view=`"wallpaperLocal`"]')?.click();return 1"); Start-Sleep 4; Shot '12-wallpapers'
Do-It @('run', "document.querySelector('[data-view=`"desktopBeauty`"]')?.click();return 1"); Start-Sleep 2; Shot '13-styles'
Get-ChildItem $Out | Format-Table Name, Length
Get-ChildItem "$Program/Data/logs", $env:LOCALAPPDATA -Recurse -Filter lume.log -ErrorAction SilentlyContinue | Get-Content -Tail 30
exit 0
