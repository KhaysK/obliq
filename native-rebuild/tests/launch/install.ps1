# The installer on a real Windows: its pages, a silent installation, one more over
# it and the removal. Usage: install.ps1 <Obliq-Setup.exe> <picture folder>
# Never on a real computer: it starts as a new user and clears this user's settings.
param([Parameter(Mandatory)][string]$Setup, [Parameter(Mandatory)][string]$Pictures)
if (-not $env:GITHUB_ACTIONS) { throw 'Only for the test machine of GitHub' }
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
New-Item -ItemType Directory -Force $Pictures | Out-Null
$Setup = (Resolve-Path $Setup).Path; $bad = @()
function Shot($name) {
  $b = [Windows.Forms.SystemInformation]::VirtualScreen; $i = [Drawing.Bitmap]::new($b.Width, $b.Height)
  [Drawing.Graphics]::FromImage($i).CopyFromScreen($b.Location, [Drawing.Point]::Empty, $b.Size)
  $i.Save((Join-Path (Resolve-Path $Pictures) "$name.png"))
}
function Need($what, $ok) { "$(if ($ok) { 'ok  ' } else { 'FAIL' }) $what"; if (-not $ok) { $script:bad += $what } }
function Run($file, $list) {
  $r = Start-Process $file -ArgumentList $list -PassThru; $null = $r.Handle
  if (-not $r.WaitForExit(240000)) { $r | Stop-Process -Force; return -1 }
  $r.ExitCode
}
function Reg($path, $name) { (Get-ItemProperty $path -ErrorAction SilentlyContinue).$name }
$log = Join-Path ([IO.Path]::GetTempPath()) 'obliq-setup.log'
$run = 'HKCU:/Software/Microsoft/Windows/CurrentVersion/Run'
$app = "$env:LOCALAPPDATA\Programs\Obliq"
$desktop = [Environment]::GetFolderPath('Desktop'); $menu = [Environment]::GetFolderPath('Programs')

# The trial before this one left its settings: here a new user begins.
Get-Process Obliq, LumeIconHost, LumeTaskbarCore, mpv, frame-tools -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep 2
Remove-Item 'HKCU:/Software/Lume' -Recurse -Force -ErrorAction SilentlyContinue
Remove-ItemProperty $run Lume -ErrorAction SilentlyContinue
Remove-Item "$env:LOCALAPPDATA/Lume" -Recurse -Force -ErrorAction SilentlyContinue

# What a person sees: the folder, the switches, the summary. Then away without installing.
(New-Object -ComObject Shell.Application).MinimizeAll(); Start-Sleep 2
$null = Start-Process $Setup -ArgumentList '/LANG=ru' -PassThru
# Windows checks a large new file before it lets it start.
$page = $null
for ($i = 0; $i -lt 90 -and -not $page; ++$i) { Start-Sleep 1; $page = Get-Process | Where-Object { $_.Name -like 'Obliq-Setup*' -and $_.MainWindowHandle -ne 0 -and $_.MainWindowTitle } | Select-Object -First 1 }
"The installer after $i s: $($page.MainWindowTitle)"; Need 'the installer shows its window' ([bool]$page); Start-Sleep 2
$see = Add-Type -PassThru -Name See -Namespace Uyut -MemberDefinition @'
[DllImport("user32.dll")] public static extern bool IsIconic(IntPtr w);
[DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr w, IntPtr after, int x, int y, int cx, int cy, uint f);
[DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
[DllImport("user32.dll")] public static extern void mouse_event(uint f, int x, int y, int d, UIntPtr e);
[DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr w);
[DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr w, int how);
[DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
[DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern int GetWindowTextW(IntPtr w, System.Text.StringBuilder s, int n);
[DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern int GetClassNameW(IntPtr w, System.Text.StringBuilder s, int n);
[DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr w, out uint p);
[DllImport("user32.dll")] public static extern int GetWindowRect(IntPtr w, int[] r);
public delegate bool Each(IntPtr w, IntPtr l);
[DllImport("user32.dll")] public static extern bool EnumWindows(Each e, IntPtr l);
public static string All(int[] ids) { var o = new System.Text.StringBuilder(); EnumWindows((w, l) => { uint p; GetWindowThreadProcessId(w, out p); if (System.Array.IndexOf(ids, (int)p) >= 0) {
  var t = new System.Text.StringBuilder(200); var c = new System.Text.StringBuilder(200); GetWindowTextW(w, t, 200); GetClassNameW(w, c, 200); var r = new int[4]; GetWindowRect(w, r);
  o.AppendLine(p + " " + c + " '" + t + "' visible=" + IsWindowVisible(w) + " minimized=" + IsIconic(w) + " " + string.Join(",", r) + (w == GetForegroundWindow() ? " front" : "")); } return true; }, IntPtr.Zero); return o.ToString(); }
'@
$ids = [int[]](Get-Process | Where-Object { $_.Name -like 'Obliq-Setup*' } | ForEach-Object Id)
$see = $see | Where-Object Name -eq 'See'; $see::All($ids)
# Started by a script the window stays behind; a person clicks it to the front.
if ($page) { $null = $see::SetWindowPos($page.MainWindowHandle, [IntPtr](-1), 0, 0, 0, 0, 0x43); Start-Sleep 1; $b = [int[]]::new(4); $null = $see::GetWindowRect($page.MainWindowHandle, $b)
  $null = $see::SetCursorPos($b[0] + 200, $b[1] + 15); $see::mouse_event(2, 0, 0, 0, [UIntPtr]::Zero); $see::mouse_event(4, 0, 0, 0, [UIntPtr]::Zero); Start-Sleep 1 }
Shot ustanovka-1
[Windows.Forms.SendKeys]::SendWait('{ENTER}'); Start-Sleep 2; Shot ustanovka-2
[Windows.Forms.SendKeys]::SendWait('{ENTER}'); Start-Sleep 2; Shot ustanovka-3
Get-Process | Where-Object { $_.Name -like 'Obliq-Setup*' } | Stop-Process -Force; Start-Sleep 2
Need 'looking at the pages installs nothing' (-not (Test-Path "$app/Obliq.exe"))

$code = Run $Setup @('/VERYSILENT', '/SUPPRESSMSGBOXES', '/LANG=ru', '/TASKS=desktopicon,autostart', "/LOG=`"$log`"")
"Installation: code $code"; if ($code -ne 0) { Get-Content $log -Tail 40 -ErrorAction SilentlyContinue }
Need 'the installation succeeds' ($code -eq 0)
foreach ($part in 'Obliq.exe', 'ui/index.html', 'wallpaper-runtime/mpv.exe', 'included-wallpapers', 'LICENSE', 'THIRD-PARTY.md') { Need "installed: $part" (Test-Path "$app/$part") }
Need 'shortcuts on the desktop and in the menu' ((Test-Path "$desktop/Облик.lnk") -and (Test-Path "$menu/Облик.lnk"))
Need 'it starts with Windows' ((Reg $run Lume) -eq "`"$app\Obliq.exe`" --tray-only")
$p = Start-Process "$app/Obliq.exe" -WorkingDirectory $app -PassThru; Start-Sleep 25; Shot ustanovka-zapusk
Need 'the installed program runs' (-not $p.HasExited)
Need 'the language chosen in the installer is used' ((Get-Content "$app/Data/application-settings.json" -Raw -ErrorAction SilentlyContinue) -match '"language":\s*"ru"')
Need 'it still starts with Windows' ([bool](Reg $run Lume))
Set-Content "$app/Data/mine.txt" 'mine'; Set-Content "$app/README.md" 'old'; Set-Content "$app/LumeShell.exe" 'the former name'

# Once more, over the running program.
$code = Run $Setup @('/VERYSILENT', '/SUPPRESSMSGBOXES', '/LANG=ru', "/LOG=`"$log`"")
"Over it: code $code"; if ($code -ne 0) { Get-Content $log -Tail 40 -ErrorAction SilentlyContinue }
Need 'installing over succeeds' ($code -eq 0)
Need 'it closes the running program' $p.HasExited
Need 'it renews the files' ((Get-Content "$app/README.md" -TotalCount 1) -ne 'old')
Need 'the data stay' ((Get-Content "$app/Data/mine.txt" -ErrorAction SilentlyContinue) -eq 'mine')
Need 'the program under its former name goes' (-not (Test-Path "$app/LumeShell.exe"))

# Removal while the program runs. The data stay unless a person asks to remove them.
$p = Start-Process "$app/Obliq.exe" -WorkingDirectory $app -PassThru; Start-Sleep 15
$code = Run "$app/unins000.exe" @('/VERYSILENT', '/SUPPRESSMSGBOXES'); Start-Sleep 8; "Removal: code $code"
Need 'the removal succeeds' ($code -eq 0)
Need 'it closes the program' (-not (Get-Process Obliq -ErrorAction SilentlyContinue))
Need 'it takes the files' (-not (Test-Path "$app/Obliq.exe") -and -not (Test-Path "$app/ui"))
Need 'no start with Windows after it' (-not (Reg $run Lume) -and -not (Get-ScheduledTask -TaskName 'Lume Startup*' -ErrorAction SilentlyContinue))
Need 'the shortcuts are gone' (-not (Test-Path "$desktop/Облик.lnk") -and -not (Test-Path "$menu/Облик.lnk"))
Need 'the data stay after it' ((Get-Content "$app/Data/mine.txt" -ErrorAction SilentlyContinue) -eq 'mine')
"Left: $((Get-ChildItem $app -ErrorAction SilentlyContinue | ForEach-Object Name) -join ', ')"
Shot ustanovka-posle
if ($bad) { throw "Not passed: $($bad -join ', ')" }
