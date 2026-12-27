; Установщик «Облика». Собирается на GitHub: ISCC /DSource=<папка с программой> /DHelper=<LumeSetupShutdown.exe> /DVersion=1.1.7.N obliq.iss
; Ставит программу только для текущего пользователя, поэтому права администратора не нужны:
; программа обновляет себя сама и должна иметь право писать в свою папку.
#ifndef Source
  #error Source: the folder with the program
#endif
#ifndef Helper
  #error Helper: LumeSetupShutdown.exe
#endif
#ifndef Version
  #define Version "1.1.7.0"
#endif

[Setup]
AppId=Obliq
AppName={cm:Program}
AppVersion={#Version}
AppVerName={cm:Program}
AppPublisher=KhaysK
AppPublisherURL=https://github.com/KhaysK/uyut-desktop
AppSupportURL=https://github.com/KhaysK/uyut-desktop/issues
VersionInfoVersion={#Version}
VersionInfoDescription=Obliq Setup
VersionInfoProductName=Obliq
DefaultDirName={code:ProgramFolder}
DirExistsWarning=no
DisableDirPage=no
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
MinVersion=10.0
#if Ver >= 0x06030000
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
#else
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
#endif
WizardStyle=modern
WizardImageFile=side.bmp
WizardSmallImageFile=small-55.bmp,small-110.bmp
SetupIconFile=..\lume.ico
UninstallDisplayIcon={app}\Obliq.exe
UninstallDisplayName={cm:Program}
Compression=lzma2/max
SolidCompression=yes
OutputBaseFilename=Obliq-Setup
; The program is closed by its own helper: it puts the Windows taskbar and icons back.
CloseApplications=no
SetupLogging=yes

[Languages]
Name: "ru"; MessagesFile: "compiler:Languages\Russian.isl"
Name: "en"; MessagesFile: "compiler:Default.isl"

[CustomMessages]
ru.Program=Облик
en.Program=Obliq
ru.Autostart=Запускать вместе с Windows
en.Autostart=Start with Windows
ru.NotWritable=В эту папку нельзя записывать файлы без прав администратора. Программа обновляет себя сама и хранит рядом настройки, поэтому выберите другую папку, например предложенную сначала.
en.NotWritable=This folder cannot be written to without administrator rights. The program updates itself and keeps its settings beside it, so please choose another folder, for example the one offered first.
ru.StillRuns=Не получилось закрыть программу. Закройте «Облик» через значок у часов и нажмите «Повторить».
en.StillRuns=The program could not be closed. Quit Obliq from its icon near the clock and try again.
ru.RemoveData=Удалить также ваши настройки, задачи и скачанные обои?%n%nЕсли нажать «Нет», они останутся в папке программы и пригодятся, когда вы поставите «Облик» снова.
en.RemoveData=Remove your settings, tasks and downloaded wallpapers too?%n%nIf you choose No, they stay in the program folder and will be used when you install Obliq again.

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"
; Only for a new user: later this is a switch in the settings of the program.
Name: "autostart"; Description: "{cm:Autostart}"; Check: NewUser

[InstallDelete]
; The program under its former name, when it is installed over the unpacked archive.
Type: files; Name: "{app}\LumeShell.exe"
Type: filesandordirs; Name: "{app}\ui"
Type: filesandordirs; Name: "{app}\ui-recovery"

[Files]
Source: "{#Helper}"; DestName: "ObliqClose.exe"; Flags: dontcopy
Source: "{#Helper}"; DestDir: "{app}"; DestName: "ObliqClose.exe"; Flags: ignoreversion
Source: "{#Source}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{autoprograms}\{cm:Program}"; Filename: "{app}\Obliq.exe"; WorkingDir: "{app}"
Name: "{autodesktop}\{cm:Program}"; Filename: "{app}\Obliq.exe"; WorkingDir: "{app}"; Tasks: desktopicon

[Run]
Filename: "{app}\Obliq.exe"; WorkingDir: "{app}"; Description: "{cm:LaunchProgram,{cm:Program}}"; Flags: nowait postinstall skipifsilent

[UninstallRun]
Filename: "{app}\ObliqClose.exe"; Parameters: "--directory ""{app}"""; Flags: runhidden waituntilterminated; RunOnceId: "Close"
Filename: "{app}\Obliq.exe"; Parameters: "--before-uninstall"; Flags: runhidden waituntilterminated; RunOnceId: "Leave"

[UninstallDelete]
; Files that came later with an update.
Type: filesandordirs; Name: "{app}\ui"
Type: filesandordirs; Name: "{app}\ui-recovery"
Type: filesandordirs; Name: "{app}\taskbar-runtime"
Type: filesandordirs; Name: "{app}\wallpaper-runtime"
Type: filesandordirs; Name: "{app}\included-wallpapers"
Type: filesandordirs; Name: "{app}\.uyut-update"

[Code]
const
  // The names under which the program has always kept these.
  DataKey = 'Software\Lume';
  RunKey = 'Software\Microsoft\Windows\CurrentVersion\Run';
  RunName = 'Lume';

function HasProgram(const Folder: String): Boolean;
begin
  Result := FileExists(AddBackslash(Folder) + 'Obliq.exe') or FileExists(AddBackslash(Folder) + 'LumeShell.exe');
end;

// The folder of the program that starts with Windows now.
function StartedFolder(): String;
var
  Line: String;
  Last: Integer;
begin
  Result := '';
  if not RegQueryStringValue(HKCU, RunKey, RunName, Line) then exit;
  if Copy(Line, 1, 1) <> '"' then exit;
  Delete(Line, 1, 1);
  Last := Pos('"', Line);
  if Last > 0 then Result := ExtractFileDir(Copy(Line, 1, Last - 1));
end;

// Where it already is, with the settings and the wallpapers beside it.
function ProgramFolder(Param: String): String;
var
  Data: String;
begin
  if RegQueryStringValue(HKCU, DataKey, 'DataDirectory', Data) and (CompareText(ExtractFileName(RemoveBackslash(Data)), 'Data') = 0) then
    if HasProgram(ExtractFileDir(RemoveBackslash(Data))) then begin
      Result := ExtractFileDir(RemoveBackslash(Data));
      exit;
    end;
  Result := StartedFolder();
  if (Result = '') or not HasProgram(Result) then
    Result := ExpandConstant('{localappdata}\Programs\Obliq');
end;

function NewUser(): Boolean;
begin
  Result := not RegValueExists(HKCU, DataKey, 'DataDirectory') and
    not FileExists(ExpandConstant('{localappdata}\Lume\application-settings.json'));
end;

function EmptyFolder(const Folder: String): Boolean;
var
  Found: TFindRec;
begin
  Result := True;
  if FindFirst(AddBackslash(Folder) + '*', Found) then
  try
    repeat
      if (Found.Name <> '.') and (Found.Name <> '..') then Result := False;
    until not Result or not FindNext(Found);
  finally
    FindClose(Found);
  end;
end;

function CanWrite(const Folder: String): Boolean;
var
  Made: Boolean;
  Probe: String;
begin
  Made := not DirExists(Folder);
  Result := ForceDirectories(Folder);
  if not Result then exit;
  Probe := AddBackslash(Folder) + 'obliq-write-test.tmp';
  Result := SaveStringToFile(Probe, 'x', False);
  DeleteFile(Probe);
  if Made then RemoveDir(Folder);
end;

function NextButtonClick(CurPageID: Integer): Boolean;
var
  Folder: String;
begin
  Result := True;
  if CurPageID <> wpSelectDir then exit;
  Folder := RemoveBackslashUnlessRoot(WizardDirValue());
  // Never mix with the files of somebody else.
  if DirExists(Folder) and not HasProgram(Folder) and not DirExists(AddBackslash(Folder) + 'Data') and not EmptyFolder(Folder) then begin
    Folder := AddBackslash(Folder) + 'Obliq';
    WizardForm.DirEdit.Text := Folder;
  end;
  if not CanWrite(Folder) then begin
    SuppressibleMsgBox(CustomMessage('NotWritable'), mbError, MB_OK, IDOK);
    Result := False;
  end;
end;

function CloseIn(const Folder: String): Boolean;
var
  Code: Integer;
begin
  Result := True;
  if (Folder = '') or not HasProgram(Folder) then exit;
  Result := Exec(ExpandConstant('{tmp}\ObliqClose.exe'), '--directory "' + RemoveBackslashUnlessRoot(Folder) + '"', '', SW_HIDE, ewWaitUntilTerminated, Code)
    and ((Code = 0) or (Code = 10));
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
begin
  Result := '';
  ExtractTemporaryFile('ObliqClose.exe');
  // Two copies cannot run together: the one that starts with Windows may be elsewhere.
  if not CloseIn(ExpandConstant('{app}')) or not CloseIn(StartedFolder()) then
    Result := CustomMessage('StillRuns');
end;

procedure CurStepChanged(CurStep: TSetupStep);
var
  Data, Language, Start, Line: String;
begin
  if CurStep <> ssPostInstall then exit;
  Line := '"' + ExpandConstant('{app}\Obliq.exe') + '" --tray-only';
  if NewUser() then begin
    // What was chosen here is what the program starts with.
    Data := ExpandConstant('{app}\Data');
    Language := 'english';
    if ActiveLanguage() = 'ru' then Language := 'ru';
    Start := 'false';
    if WizardIsTaskSelected('autostart') then Start := 'true';
    if ForceDirectories(Data) and SaveStringToFile(Data + '\application-settings.json',
      '{"version":1,"language":"' + Language + '","balancedMode":true,"autostart":' + Start + '}', False) then
      RegWriteStringValue(HKCU, DataKey, 'DataDirectory', Data);
    if Start = 'true' then RegWriteStringValue(HKCU, RunKey, RunName, Line);
  end else if RegValueExists(HKCU, RunKey, RunName) then
    // It keeps starting with Windows, from here.
    RegWriteStringValue(HKCU, RunKey, RunName, Line);
end;

procedure CurUninstallStepChanged(Step: TUninstallStep);
var
  App, Command: String;
begin
  if Step <> usPostUninstall then exit;
  App := ExpandConstant('{app}');
  if CompareText(StartedFolder(), App) = 0 then RegDeleteValue(HKCU, RunKey, RunName);
  if RegQueryStringValue(HKCU, 'Software\Classes\lume\shell\open\command', '', Command) and (Pos(Lowercase(App), Lowercase(Command)) > 0) then
    RegDeleteKeyIncludingSubkeys(HKCU, 'Software\Classes\lume');
  if SuppressibleMsgBox(CustomMessage('RemoveData'), mbConfirmation, MB_YESNO or MB_DEFBUTTON2, IDNO) = IDYES then begin
    DelTree(App + '\Data', True, True, True);
    DelTree(App + '\Wallpapers', True, True, True);
    DelTree(ExpandConstant('{localappdata}\Lume'), True, True, True);
    RegDeleteKeyIncludingSubkeys(HKCU, DataKey);
    RemoveDir(App);
  end;
end;
