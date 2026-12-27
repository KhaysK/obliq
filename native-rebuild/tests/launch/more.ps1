# Claude Code and Codex on the island, the microphone key, text from the screen,
# phrases, workspaces, wallpapers by the clock, Formula 1. Called by tools.ps1.
Add-Type -Name Place -Namespace Uyut -MemberDefinition '[DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr w, IntPtr after, int x, int y, int cx, int cy, uint f);'
function Clip { Start-Sleep -Milliseconds 400; [Windows.Forms.Clipboard]::GetText() }
function Note { Get-Process notepad -ErrorAction SilentlyContinue | Where-Object { $_.MainWindowHandle -ne 0 } | Select-Object -First 1 }
function RectOf($w) { $q = New-Object Uyut.Hand+RECT; $null = $hand::GetWindowRect($w, [ref]$q); "$($q.L) $($q.T) $($q.R) $($q.B)" }
$shell = (Resolve-Path "$Program/Obliq.exe").Path
Get-Process notepad, mspaint -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Process $shell -WorkingDirectory $Program; Start-Sleep 4
Look tools-more
$settings = Get-Content "$env:USERPROFILE/.claude/settings.json" -Raw; Need 'claude hooks connected' ($settings -match 'UserPromptSubmit' -and $settings -match '--agent-event claude')
$hooks = Get-Content "$env:USERPROFILE/.codex/hooks.json" -Raw -ErrorAction SilentlyContinue; "Codex hooks: $hooks"; Need 'codex hooks connected' ($hooks -match 'PermissionRequest' -and $hooks -match '--agent-event codex')
(New-Object -ComObject Shell.Application).MinimizeAll(); Start-Sleep 2

# The hooks as those programs would call them: JSON on the input.
function Hook($agent, $json) { $out = $json | cmd /c "`"$shell`" --agent-event $agent"; if ("$out") { Need "the hook of $agent stays silent" $false } }
Hook claude '{"session_id":"t1","cwd":"C:\\Work\\uyut-desktop","transcript_path":"","hook_event_name":"UserPromptSubmit","prompt":"x"}'; Start-Sleep 2
Hook claude '{"session_id":"t1","cwd":"C:\\Work\\uyut-desktop","hook_event_name":"Notification","notification_type":"permission_prompt","message":"Claude needs your permission to use Bash"}'; Start-Sleep 2; Shot nov-claude-vopros; Start-Sleep 2
Start-Process $shell -WorkingDirectory $Program; Start-Sleep 5; Look tools-island; (New-Object -ComObject Shell.Application).MinimizeAll(); Start-Sleep 1; Shot nov-ostrov-zanyat
Hook claude '{"session_id":"t1","cwd":"C:\\Work\\uyut-desktop","hook_event_name":"Stop","last_assistant_message":"Done: all tests pass.\nMore."}'; Start-Sleep 2; Shot nov-claude-gotovo; Start-Sleep 8
# Codex without any hook: only the file it writes.
$file = "$env:USERPROFILE/.codex/sessions/$(Get-Date -Format 'yyyy/MM/dd')/rollout-live.jsonl"; $utf = New-Object Text.UTF8Encoding $false
[IO.File]::WriteAllText($file, '{"type":"session_meta","payload":{"id":"live","cwd":"D:\\site","source":"cli"}}' + "`n" + '{"type":"event_msg","payload":{"type":"task_started"}}' + "`n", $utf); Start-Sleep 5
[IO.File]::AppendAllText($file, '{"type":"event_msg","payload":{"type":"task_complete","last_agent_message":"The page is ready"}}' + "`n", $utf); Start-Sleep 5; Shot nov-codex-gotovo; Start-Sleep 6

# The microphone key. The test machine has no microphone: the island has to say so.
Press 0x11 0x12 0x4D; Start-Sleep 2; Shot nov-mikrofon; Start-Sleep 2

# A phrase, typed into Notepad key by key: SendKeys locks the input (BlockInput) while it
# types, and Windows then drops what anybody else types. No person's keyboard does that.
function Hand($text) { foreach ($c in $text.ToCharArray()) { Press $(if ($c -eq ';') { 0xBA } elseif ($c -eq ' ') { 0x20 } else { [byte][char]::ToUpper($c) }) } }
Start-Process notepad; Start-Sleep 4; $note = Note; $null = [Uyut.Place]::SetWindowPos($note.MainWindowHandle, [IntPtr]::Zero, 120, 90, 700, 420, 0); $null = $hand::SetCursorPos(400, 300); Click 400 300
Hand 'one ;zz'; Hand ' two ;zx'; Start-Sleep 1; Keys '^a'; Keys '^c'; $said = Clip; "Notepad: $($said -replace "`r?`n", '|')"
Need 'a phrase becomes its text' ($said -match "^one Hello $(Get-Date -Format 'dd\.MM\.yyyy')\r?\nsecond line" -and $said -match 'two ;zx$' -and $said -notmatch ';zz'); Shot nov-fraza

# Text from the screen.
Keys '^a'; Keys 'The quick brown fox jumps'; [Windows.Forms.Clipboard]::Clear(); Press 0x11 0x12 0x54; Start-Sleep 2; Need 'the screen stands still for the text' (Shown 'UyutScreenText'); Shot nov-tekst
$null = $hand::SetCursorPos(124, 126); Start-Sleep -Milliseconds 300; $hand::mouse_event(2, 0, 0, 0, [UIntPtr]::Zero)
foreach ($i in 1..8) { $null = $hand::SetCursorPos(124 + 45 * $i, 126 + 7 * $i); $hand::mouse_event(1, 0, 0, 0, [UIntPtr]::Zero); Start-Sleep -Milliseconds 50 }
Start-Sleep -Milliseconds 300; Shot nov-tekst-oblast; $hand::mouse_event(4, 0, 0, 0, [UIntPtr]::Zero); Start-Sleep 4; Shot nov-tekst-gotovo
$read = Clip; "Read from the screen: $read"; Need 'text is read from the screen' ($read -match 'quick brown fox')

# A workspace: remembered, moved away, closed, opened again.
$before = RectOf $note.MainWindowHandle; Start-Process $shell -WorkingDirectory $Program; Start-Sleep 4; Look set-save
$null = [Uyut.Place]::SetWindowPos($note.MainWindowHandle, [IntPtr]::Zero, 300, 250, 400, 300, 0); Start-Sleep 1; Look set-open; Start-Sleep 3
$after = RectOf $note.MainWindowHandle; "Workspace: $before -> $after"; Need 'a workspace puts a window back' ($before -eq $after)
Stop-Process -Id $note.Id -Force; Start-Sleep 1; Look set-open; Start-Sleep 8; $again = Note
$opened = if ($again) { RectOf $again.MainWindowHandle } else { 'nothing' }; "Opened again: $opened"; Need 'a workspace opens what was closed' ($before -eq $opened); Shot nov-nabor
(New-Object -ComObject Shell.Application).MinimizeAll(); Start-Sleep 6; Shot nov-formula

# Whole themes: the desktop in each kind of look, then back to the usual one.
foreach ($theme in 'material', 'caelestia', 'race', 'tokyo-night', 'sakura', 'andrea', 'jan') {
  # The settings window closes itself after a minute out of sight, so it is opened again each time.
  Start-Process $shell -WorkingDirectory $Program; Start-Sleep 5; Look "theme-$theme"; Shot "tema-$theme-okno"
  (New-Object -ComObject Shell.Application).MinimizeAll(); Start-Sleep 3
  $null = $hand::GetWindowRect($dock, [ref]$r); Click ($r.R - 50) (($r.T + $r.B) / 2); Start-Sleep 3
  Need "the control center opens in $theme" (Shown 'LumeControlCenter'); Shot "tema-$theme"; Click 500 400; Start-Sleep 1
}
Start-Process $shell -WorkingDirectory $Program; Start-Sleep 5; Look theme-dark-violet; Shot tema-obychnaya
