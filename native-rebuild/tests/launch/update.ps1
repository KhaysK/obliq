# The swap an update does, on copies of the program. Called by run.ps1.
$root = Join-Path ([IO.Path]::GetTempPath()) 'Uyut update test'; $old = "$root/My Uyut"; $new = "$old/.uyut-update/new/uyut-desktop"
Remove-Item $root -Recurse -Force -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force $old, "$old/Data", $new | Out-Null
Get-ChildItem $Program -Exclude Data | Copy-Item -Destination $old -Recurse; Get-ChildItem $Program -Exclude Data | Copy-Item -Destination $new -Recurse
Set-Content "$old/Data/mine.txt" 'mine'; Set-Content "$old/README.md" 'old'; Set-Content "$new/README.md" 'new'; Set-Content "$new/ui/added.txt" 'added'
$bogus = Start-Process "$new/LumeShell.exe" -ArgumentList '--apply-update', "`"$root`"" -PassThru -Wait
$swap = Start-Process "$new/LumeShell.exe" -ArgumentList '--apply-update', "`"$old`"" -PassThru -Wait
"Update: codes $($bogus.ExitCode) $($swap.ExitCode)"; Get-Content "$old/.uyut-update/log.txt" -ErrorAction SilentlyContinue
$whole = $swap.ExitCode -eq 0 -and (Get-Content "$old/README.md") -eq 'new' -and (Test-Path "$old/ui/added.txt") -and (Get-Content "$old/Data/mine.txt") -eq 'mine' -and (Test-Path "$old/LumeShell.exe") -and -not (Test-Path "$new/LumeShell.exe")
"$(if ($whole) { 'ok  ' } else { 'FAIL' }) an update swaps the files and keeps the data"; if (-not $whole) { $bad += 'an update swaps the files' }
if ($bogus.ExitCode -ne 2) { $bad += 'an update of a strange folder is refused' }
# One file that cannot be replaced: everything has to go back.
Remove-Item "$old/.uyut-update" -Recurse -Force -ErrorAction SilentlyContinue; New-Item -ItemType Directory -Force $new | Out-Null
Get-ChildItem $Program -Exclude Data | Copy-Item -Destination $new -Recurse; Set-Content "$new/README.md" 'newer'
$held = [IO.File]::Open("$old/ui/index.html", 'Open', 'Read', 'Read'); $fail = Start-Process "$new/LumeShell.exe" -ArgumentList '--apply-update', "`"$old`"" -PassThru -Wait; $held.Dispose()
$back = $fail.ExitCode -eq 1 -and (Get-Content "$old/README.md") -eq 'new' -and (Test-Path "$old/LumeShell.exe") -and (Test-Path "$old/ui/index.html")
"$(if ($back) { 'ok  ' } else { 'FAIL' }) a failed update puts everything back (code $($fail.ExitCode))"; if (-not $back) { $bad += 'a failed update puts everything back' }
Start-Sleep 3; Get-Process LumeShell -ErrorAction SilentlyContinue | Where-Object { $_.Path -like "$root*" -or $_.Path -like '*Uyut update test*' } | Stop-Process -Force
Remove-Item $root -Recurse -Force -ErrorAction SilentlyContinue
