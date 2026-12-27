param($Program, $Pictures)
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
New-Item -ItemType Directory -Force $Pictures | Out-Null
$env:WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS = '--remote-debugging-port=9222'
Add-Type -TypeDefinition @'
using System; using System.Runtime.InteropServices; using System.Threading; using System.Text;
public static class Spy {
  [StructLayout(LayoutKind.Sequential)] public struct KB { public uint vk, scan, flags, time; public UIntPtr extra; }
  [StructLayout(LayoutKind.Sequential)] struct MSG { public IntPtr h; public uint m; public IntPtr w, l; public uint t; public int x, y; }
  delegate IntPtr Proc(int c, IntPtr w, IntPtr l);
  [DllImport("user32.dll", SetLastError=true)] static extern IntPtr SetWindowsHookExW(int id, Proc p, IntPtr m, uint t);
  [DllImport("user32.dll")] static extern IntPtr CallNextHookEx(IntPtr h, int c, IntPtr w, IntPtr l);
  [DllImport("user32.dll")] static extern int GetMessageW(out MSG m, IntPtr h, uint a, uint b);
  [DllImport("user32.dll")] public static extern bool BlockInput(bool b);
  [DllImport("user32.dll")] public static extern void keybd_event(byte k, byte s, uint f, UIntPtr e);
  [DllImport("kernel32.dll")] static extern IntPtr GetModuleHandleW(IntPtr n);
  [StructLayout(LayoutKind.Explicit, Size=40)] public struct INPUT { [FieldOffset(0)] public uint type; [FieldOffset(8)] public ushort vk; [FieldOffset(10)] public ushort scan; [FieldOffset(12)] public uint flags; [FieldOffset(16)] public uint time; [FieldOffset(24)] public UIntPtr extra; }
  [DllImport("user32.dll", SetLastError=true)] static extern uint SendInput(uint n, INPUT[] i, int size);
  public static StringBuilder Log = new StringBuilder(); static Proc keep;
  public static void Start() { var t = new Thread(() => { keep = (c, w, l) => { var k = Marshal.PtrToStructure<KB>(l); lock (Log) Log.AppendLine($"{Environment.TickCount64 % 1000000} msg={(int)w:x} vk={k.vk:x} scan={k.scan:x} flags={k.flags:x} extra={(ulong)k.extra:x}"); return CallNextHookEx(IntPtr.Zero, c, w, l); };
    var h = SetWindowsHookExW(13, keep, GetModuleHandleW(IntPtr.Zero), 0); lock (Log) Log.AppendLine("hook " + h); MSG m; while (GetMessageW(out m, IntPtr.Zero, 0, 0) > 0) { } }); t.IsBackground = true; t.Start(); }
  public static string Take() { lock (Log) { var s = Log.ToString(); Log.Clear(); return s; } }
  public static string Try() { var i = new INPUT[2]; i[0].type = i[1].type = 1; i[0].vk = i[1].vk = 0x51; i[1].flags = 2; var n = SendInput(2, i, 40); return n + " err=" + Marshal.GetLastWin32Error(); }
  public static string Blocked() { bool ok = false; var a = new Thread(() => { ok = BlockInput(true); Thread.Sleep(600); BlockInput(false); }); a.Start(); Thread.Sleep(200); var r = Try(); a.Join(); return "block=" + ok + " while blocked: " + r + "; after: " + Try(); }
}
'@
function Hand($text) { foreach ($c in $text.ToCharArray()) { $v = if ($c -eq ';') { 0xBA } elseif ($c -eq ' ') { 0x20 } else { [byte][char]::ToUpper($c) }; [Spy]::keybd_event($v, 0, 0, [UIntPtr]::Zero); Start-Sleep -Milliseconds 50; [Spy]::keybd_event($v, 0, 2, [UIntPtr]::Zero); Start-Sleep -Milliseconds 60 } }
function Said($what) { Start-Sleep 1; "== $what"; [Spy]::Take(); [Windows.Forms.SendKeys]::SendWait('^a'); Start-Sleep 1; [Windows.Forms.SendKeys]::SendWait('^c'); Start-Sleep 1; "TEXT[$what]: " + ([Windows.Forms.Clipboard]::GetText() -replace "`r?`n", '|'); [Windows.Forms.SendKeys]::SendWait('{DEL}'); Start-Sleep 1; $null = [Spy]::Take() }
New-Item -ItemType Directory -Force "$env:USERPROFILE/.codex", "$env:USERPROFILE/.claude" | Out-Null; "{}" | Set-Content "$env:USERPROFILE/.claude/settings.json"
$p = Start-Process "$Program/Obliq.exe" -PassThru -WorkingDirectory $Program; Start-Sleep 25
node "$PSScriptRoot/look.mjs" tools-more $Pictures
(New-Object -ComObject Shell.Application).MinimizeAll(); Start-Sleep 2
Start-Process notepad; Start-Sleep 4; [Spy]::Start(); Start-Sleep 1
1..3 | ForEach-Object { Hand 'one ;zz'; Said "by hand $_" }
Hand 'one ;zz'; Hand ' two'; Said 'by hand and on'
[Windows.Forms.SendKeys]::SendWait('one ;zz'); Said 'SendKeys'
[Windows.Forms.SendKeys]::SendWait('one ;zz'); Said 'SendKeys again'
[Spy]::Blocked(); Said 'blocked'
Get-ChildItem "$Program/Data/logs" -ErrorAction SilentlyContinue | ForEach-Object { "--- $($_.Name)"; Get-Content $_ -Tail 30 }
Get-Process Obliq, LumeIconHost, LumeTaskbarCore, mpv -ErrorAction SilentlyContinue | Stop-Process -Force
