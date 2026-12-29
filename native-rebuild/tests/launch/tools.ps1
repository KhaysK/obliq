# The small tools, used the way a hand would: keys, the mouse, a notification,
# files other programs leave. Called by run.ps1, inside its scope.
$k = Add-Type -PassThru -Name Hand -Namespace Uyut -MemberDefinition @'
[DllImport("user32.dll")] public static extern void keybd_event(byte k, byte s, uint f, UIntPtr e);
[DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
[DllImport("user32.dll")] public static extern void mouse_event(uint f, int x, int y, int d, UIntPtr e);
[DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern IntPtr FindWindowW(string c, string t);
[DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr w);
[DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr w, out RECT r);
[DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
[DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr w, int how);
[DllImport("user32.dll")] public static extern bool ClientToScreen(IntPtr w, ref POINT p);
[DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr w, out RECT r);
public struct POINT { public int X, Y; }
public struct RECT { public int L, T, R, B; }
'@
$hand = $k | Where-Object Name -eq 'Hand'
function Down($c) { $hand::keybd_event($c, 0, 0, [UIntPtr]::Zero); Start-Sleep -Milliseconds 60 }
function Up($c) { $hand::keybd_event($c, 0, 2, [UIntPtr]::Zero); Start-Sleep -Milliseconds 60 }
function Press { foreach ($c in $args) { Down $c }; for ($i = $args.Count - 1; $i -ge 0; --$i) { Up $args[$i] } }
function Shown($class) { $w = $hand::FindWindowW($class, [NullString]::Value); $w -ne [IntPtr]::Zero -and $hand::IsWindowVisible($w) }
function Need($what, $ok) { "$(if ($ok) { 'ok  ' } else { 'FAIL' }) $what"; if (-not $ok) { $script:bad += $what } }
function Click($x, $y) { $null = $hand::SetCursorPos($x, $y); Start-Sleep -Milliseconds 400; $hand::mouse_event(2, 0, 0, 0, [UIntPtr]::Zero); Start-Sleep -Milliseconds 80; $hand::mouse_event(4, 0, 0, 0, [UIntPtr]::Zero) }
function Keys($text) { [Windows.Forms.SendKeys]::SendWait($text); Start-Sleep 1 }

# The green bar of the window with the site: its button opens My wallpapers.
$site = $hand::FindWindowW('UyutWallpaperSite', [NullString]::Value)
if ($site -ne [IntPtr]::Zero) {
  (New-Object -ComObject Shell.Application).MinimizeAll(); Start-Sleep 2; $null = $hand::ShowWindow($site, 9); Start-Sleep 2
  $r = New-Object Uyut.Hand+RECT; $o = New-Object Uyut.Hand+POINT; $null = $hand::GetClientRect($site, [ref]$r); $null = $hand::ClientToScreen($site, [ref]$o)
  Click ($o.X + $r.R - 130) ($o.Y + 38); Start-Sleep 4; Shot sait-knopka; Look my-wallpapers
}

# What Codex and Claude Code would leave behind.
$day = Get-Date -Format 'yyyy/MM/dd'; $soon = [DateTimeOffset]::UtcNow.ToUnixTimeSeconds() + 7000
New-Item -ItemType Directory -Force "$env:USERPROFILE/.codex/sessions/$day", "$env:USERPROFILE/.claude" | Out-Null
"{""payload"":{""type"":""token_count"",""rate_limits"":{""primary"":{""used_percent"":37.0,""window_minutes"":300,""resets_at"":$soon},""secondary"":{""used_percent"":71.0,""window_minutes"":10080,""resets_at"":$($soon + 300000)}}}}" |
  Set-Content "$env:USERPROFILE/.codex/sessions/$day/rollout-test.jsonl"
'{"theme":"dark","statusLine":{"type":"command","command":"echo earlier line"}}' | Set-Content "$env:USERPROFILE/.claude/settings.json"

Look tools-on
$settings = Get-Content "$env:USERPROFILE/.claude/settings.json" -Raw; "Claude settings: $settings"
Need 'claude status line connected' ($settings -match '--claude-statusline' -and $settings -match '"theme"')
$in = "{""model"":{""display_name"":""Opus""},""rate_limits"":{""five_hour"":{""used_percentage"":42,""resets_at"":$soon},""seven_day"":{""used_percentage"":15,""resets_at"":$($soon + 400000)}}}"
$line = $in | cmd /c "`"$((Resolve-Path "$Program/Obliq.exe").Path)`" --claude-statusline"
"Status line: $line"; Need 'the earlier status line still answers' ("$line" -match 'earlier line')
Need 'limits written down' (Test-Path "$Program/Data/Tools/claude-limits.json")
(New-Object -ComObject Shell.Application).MinimizeAll(); Start-Sleep 3

# Search.
Press 0x5B 0x53; Start-Sleep 2; Need 'search opens on Win+S' (Shown 'UyutSearch'); Shot poisk-pusto
Keys '15{%} of 8400'; Shot poisk-raschet
Press 0x1B; Keys 'notepad'; Start-Sleep 2; Shot poisk-programma
Keys '{ENTER}'; Start-Sleep 4; Need 'search starts a program' ([bool](Get-Process notepad -ErrorAction SilentlyContinue)); Need 'search leaves after that' (-not (Shown 'UyutSearch'))
Press 0x5B 0x53; Start-Sleep 1; Keys 'dentist tomorrow 15:00'; Shot poisk-sobytie; Keys '{ENTER}'; Start-Sleep 2; Shot ostrov-sobytie
Press 0x5B 0x53; Start-Sleep 1; Keys 'timer 4s tea'; Keys '{ENTER}'; Start-Sleep 6; Shot ostrov-taimer
Need 'event is in the calendar' ([bool](Get-ChildItem "$Program/Data/todo-data" -Recurse -Filter *.json -ErrorAction SilentlyContinue | Select-String 'dentist' -Quiet))

# Alt+Tab.
Start-Process notepad; Start-Process mspaint -ErrorAction SilentlyContinue; Start-Process "$env:SystemRoot/explorer.exe" "$env:SystemRoot"; Start-Sleep 5
# With the window of the program itself in front as well, and with one window put away.
Start-Process "$Program/Obliq.exe" -WorkingDirectory $Program; Start-Sleep 5
Down 0x12; Press 0x09; Start-Sleep 2; Need 'Alt+Tab is ours over our own window' (Shown 'UyutSwitcher'); Shot alt-tab-svoe; Press 0x1B; Up 0x12; Start-Sleep 1
Click 500 300; $before = $hand::GetForegroundWindow()
Down 0x12; Press 0x09; Start-Sleep 2; Need 'Alt+Tab is ours' (Shown 'UyutSwitcher'); Shot alt-tab; Press 0x09; Start-Sleep 1; Shot alt-tab-2
Press 0x4E; Press 0x4F; Start-Sleep 1; Shot alt-tab-poisk; Up 0x12; Start-Sleep 1
Need 'Alt+Tab closes with Alt' (-not (Shown 'UyutSwitcher')); Need 'Alt+Tab changes the window' ($hand::GetForegroundWindow() -ne $before); Shot alt-tab-posle

# The island: a screenshot, a code, the microphone, limits.
(New-Object -ComObject Shell.Application).MinimizeAll(); Start-Sleep 2
Press 0x2C; Start-Sleep 3; Shot ostrov-snimok; Need 'screenshot saved' ([bool](Get-ChildItem "$Program/Data/Tools/Screenshots/*.png" -ErrorAction SilentlyContinue)); Start-Sleep 11
$mic = 'HKCU:/Software/Microsoft/Windows/CurrentVersion/CapabilityAccessManager/ConsentStore/microphone/NonPackaged/C:#Windows#notepad.exe'
New-Item -Force $mic | Out-Null; Set-ItemProperty $mic LastUsedTimeStart 133000000000000000 -Type QWord; Set-ItemProperty $mic LastUsedTimeStop 0 -Type QWord
Start-Sleep 2; Shot ostrov-mikrofon; Start-Sleep 4; Shot ostrov-tochka
$toast = @'
[Windows.UI.Notifications.ToastNotificationManager, Windows.UI.Notifications, ContentType = WindowsRuntime] | Out-Null
[Windows.Data.Xml.Dom.XmlDocument, Windows.Data.Xml.Dom.XmlDocument, ContentType = WindowsRuntime] | Out-Null
$x = New-Object Windows.Data.Xml.Dom.XmlDocument; $x.LoadXml('<toast><visual><binding template="ToastGeneric"><text>Bank</text><text>Your login code is 482913</text></binding></visual></toast>')
[Windows.UI.Notifications.ToastNotificationManager]::CreateToastNotifier('{1AC14E77-02E7-4E5D-B744-2EB1AE5198B7}\WindowsPowerShell\v1.0\powershell.exe').Show([Windows.UI.Notifications.ToastNotification]::new($x))
'@
powershell.exe -NoProfile -Command $toast; Start-Sleep 7; Shot ostrov-kod
Set-ItemProperty $mic LastUsedTimeStop 133000000000000001 -Type QWord
Start-Process "$Program/Obliq.exe" -WorkingDirectory $Program; Start-Sleep 4
Look tools-island; (New-Object -ComObject Shell.Application).MinimizeAll(); Start-Sleep 3; Shot stol-instrumenty

# The control center, from the right end of the Dock.
$dock = $hand::FindWindowW('LumeNativeDesktopDockBar', [NullString]::Value); $r = New-Object Uyut.Hand+RECT
if ($hand::GetWindowRect($dock, [ref]$r)) {
  "Dock: $($r.L) $($r.T) $($r.R) $($r.B)"
  # A window's picture, dragged off the Dock.
  $seen = $false
  for ($x = $r.L + 24; $x -lt $r.R -and -not $seen; $x += 24) { $null = $hand::SetCursorPos($x, ($r.T + $r.B) / 2); $hand::mouse_event(1, 1, 0, 0, [UIntPtr]::Zero); Start-Sleep -Milliseconds 1300; $seen = (Shown 'LumeNativeDockPreview') }
  Need 'the Dock shows pictures of windows' $seen; Shot dock-kartinki
  $v = New-Object Uyut.Hand+RECT
  if ($seen -and $hand::GetWindowRect($hand::FindWindowW('LumeNativeDockPreview', [NullString]::Value), [ref]$v)) {
    "Picture: $($v.L) $($v.T) $($v.R) $($v.B)"; $x = $v.L + 90; $y = $v.B - 60
    $null = $hand::SetCursorPos($x, $y); Start-Sleep -Milliseconds 300; $hand::mouse_event(2, 0, 0, 0, [UIntPtr]::Zero); Start-Sleep -Milliseconds 150
    foreach ($step in 1..12) { $null = $hand::SetCursorPos($x + (640 - $x) * $step / 12, $y + (300 - $y) * $step / 12); $hand::mouse_event(1, 0, 0, 0, [UIntPtr]::Zero); Start-Sleep -Milliseconds 60 }
    $wait = [Diagnostics.Stopwatch]::StartNew(); while (-not (Shown 'UyutWindowCarrier') -and $wait.ElapsedMilliseconds -lt 5000) { Start-Sleep -Milliseconds 50 }; "Picture in the hand after $($wait.ElapsedMilliseconds) ms"; Start-Sleep 1; Need 'the picture follows the mouse' (Shown 'UyutWindowCarrier'); Shot dock-peretaskivanie
    $hand::mouse_event(4, 0, 0, 0, [UIntPtr]::Zero); Start-Sleep 2; Shot dock-posle
    $front = New-Object Uyut.Hand+RECT; $null = $hand::GetWindowRect($hand::GetForegroundWindow(), [ref]$front); "Window after: $($front.L) $($front.T) $($front.R) $($front.B)"
    Need 'the window went where the picture was let go' ($front.L -lt 640 -and $front.R -gt 640 -and $front.T -ge 0 -and $front.T -lt 300 -and $front.B -gt 300 -and $front.B -lt 740 -and -not (Shown 'UyutWindowCarrier'))
  }
  (New-Object -ComObject Shell.Application).MinimizeAll(); Start-Sleep 2; $null = $hand::GetWindowRect($dock, [ref]$r)
  Click ($r.R - 50) (($r.T + $r.B) / 2); Start-Sleep 4; Need 'control center opens' (Shown 'LumeControlCenter'); Shot centr-upravleniya
  $c = New-Object Uyut.Hand+RECT
  if ((Shown 'LumeControlCenter') -and $hand::GetWindowRect($hand::FindWindowW('LumeControlCenter', [NullString]::Value), [ref]$c)) {
    Click ($c.L + 70) ($c.B - 33); Start-Sleep 3; Shot centr-programmy; Click ($c.L + 32) ($c.T + 32); Start-Sleep 1
    Click ($c.R - 70) ($c.B - 33); Start-Sleep 2; $null = $hand::SetCursorPos(300, 300); Start-Sleep 1; Shot pipetka; Click 300 300; Start-Sleep 2; Shot ostrov-cvet
    "Clipboard: $([Windows.Forms.Clipboard]::GetText())"; Need 'colour copied' ([Windows.Forms.Clipboard]::GetText() -match '^#[0-9A-F]{6}$')
  }
}
. "$PSScriptRoot/more.ps1"
$log = Get-ChildItem "$Program/Data", $env:LOCALAPPDATA -Recurse -Filter lume.log -ErrorAction SilentlyContinue | Get-Content
$log -match 'display-gate|capsule-start' | Select-Object -Last 45
foreach ($type in 'tools-event', 'tools-timer', 'tools-shot', 'tools-privacy', 'tools-color', 'tools-agent-claude', 'tools-agent-codex', 'tools-mic', 'tools-text', 'tools-set') { Need "the island shows $type" ([bool]($log -match "capsule-start type=$type")) }
Get-Process notepad, mspaint -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Process "$Program/Obliq.exe" -WorkingDirectory $Program; Start-Sleep 5
Look tools-off
Need 'claude status line put back' ((Get-Content "$env:USERPROFILE/.claude/settings.json" -Raw) -match 'echo earlier line')
Need 'claude hooks taken away' ((Get-Content "$env:USERPROFILE/.claude/settings.json" -Raw) -notmatch 'agent-event')
