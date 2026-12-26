# Draws every view of the panel in Russian, then uses the panel on a real
# desktop. Usage: panel.ps1 <uyut-panel.exe> <picture folder>
param([Parameter(Mandatory)][string]$Panel, [Parameter(Mandatory)][string]$Pictures)
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
Add-Type @'
using System; using System.Runtime.InteropServices;
public static class Keys {
  [DllImport("user32.dll")] static extern void keybd_event(byte k, byte s, uint f, UIntPtr e);
  [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
  [DllImport("user32.dll")] static extern void mouse_event(uint f, uint x, uint y, uint d, UIntPtr e);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern IntPtr FindWindow(string c, string t);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
  public static void Down(byte k) { keybd_event(k, 0, 0, UIntPtr.Zero); }
  public static void Up(byte k) { keybd_event(k, 0, 2, UIntPtr.Zero); }
  public static void Click(int x, int y) { SetCursorPos(x, y); System.Threading.Thread.Sleep(400); mouse_event(2, 0, 0, 0, UIntPtr.Zero); mouse_event(4, 0, 0, 0, UIntPtr.Zero); }
}
'@
$Panel = (Resolve-Path $Panel).Path
$Pictures = (New-Item -ItemType Directory -Force $Pictures).FullName
function Shot($name) {
  $b = [Windows.Forms.SystemInformation]::VirtualScreen
  $i = [Drawing.Bitmap]::new($b.Width, $b.Height)
  [Drawing.Graphics]::FromImage($i).CopyFromScreen($b.Location, [Drawing.Point]::Empty, $b.Size)
  $i.Save("$Pictures/$name.png")
}
function Press([byte[]]$keys) { $keys | ForEach-Object { [Keys]::Down($_); Start-Sleep -Milliseconds 60 }; [array]::Reverse($keys); $keys | ForEach-Object { [Keys]::Up($_); Start-Sleep -Milliseconds 60 } }
$views = 'bar','home','month','notes','start','search','code','clips','shot','pill-shot','switcher','windows','quick','mixer','sound','power','wifi','bluetooth','weather','menu','menu-uninstall','welcome0','welcome1','welcome2','widget-memory','widget-cpu','widget-screentime','widget-github','widget-ai','settings-general','settings-look','settings-bar','settings-home','settings-search','settings-alerts','settings-keys','settings-ai','settings-feeds','settings-privacy','settings-about'
foreach ($v in $views) {
  $p = Start-Process $Panel -ArgumentList '--render', $v, "$Pictures/$v.png", 'ru' -PassThru -Wait
  if ($p.ExitCode -ne 0) { "render ${v}: $($p.ExitCode)" }
}
$env:SMOOTH_HOME = Join-Path ([IO.Path]::GetTempPath()) 'uyut-panel-test'; $env:UYUT_LANGUAGE = 'ru'
$bad = @()
$p = Start-Process $Panel -PassThru
Start-Sleep 12; Shot 'zivaya-1-pervyi-zapusk'
$tray = [Keys]::FindWindow('Shell_TrayWnd', $null)
Press 27; Start-Sleep 2; Shot 'zivaya-2-panel'
Press 0x5B, 0x53; Start-Sleep 2; Shot 'zivaya-3-win-s'
[Windows.Forms.SendKeys]::SendWait('not'); Start-Sleep 3; Shot 'zivaya-4-poisk'
Press 27; Start-Sleep 1; Press 27
Start-Process notepad; Start-Process mspaint; Start-Sleep 5
[Keys]::Down(0x12); Press 9; Start-Sleep 2; Shot 'zivaya-5-alt-tab'; [Keys]::Up(0x12); Start-Sleep 1
Press 0x2C; Start-Sleep 3; Shot 'zivaya-6-snimok'
Set-Clipboard 'Проверка буфера'; Start-Sleep 1
Press 0x5B, 0x56; Start-Sleep 2; Shot 'zivaya-7-win-v'; Press 27; Start-Sleep 1
Start-Process $Panel; Start-Sleep 3; Shot 'zivaya-8-nastroiki'
Get-Process uyut-panel -ErrorAction SilentlyContinue | Format-Table Id, CPU, @{n='MB';e={[int]($_.PrivateMemorySize64/1MB)}}, @{n='RAM';e={[int]($_.WorkingSet64/1MB)}}
if ($p.HasExited) { $bad += "panel closed by itself with $($p.ExitCode)" }
Start-Process $Panel -ArgumentList '--quit' -Wait; Start-Sleep 5
if (-not $p.HasExited) { $bad += 'panel did not close' } else { "Exit code: $($p.ExitCode)" }
Shot 'zivaya-9-posle-vyhoda'
Get-Content "$env:SMOOTH_HOME/crash.txt" -ErrorAction SilentlyContinue
if (Test-Path "$env:SMOOTH_HOME/taskbar.txt") { $bad += 'the taskbar was not given back' }
# Killed: the guard gives the taskbar back.
$p = Start-Process $Panel -PassThru; Start-Sleep 8; Stop-Process -Id $p.Id -Force; Start-Sleep 5
if (Test-Path "$env:SMOOTH_HOME/taskbar.txt") { $bad += 'the guard did not give the taskbar back' }
Shot 'zivaya-10-posle-sboya'
if ($bad) { throw "Not passed: $($bad -join ', ')" }
