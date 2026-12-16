; Windows installer recipe for Bass Prism Pro (made with Inno Setup, free).
; Built automatically by GitHub (see .github/workflows/build.yml) after the plugins are made.
; To build by hand on Windows: run "make" first, then open this file in Inno Setup and press Compile.

#define AppName "Bass Prism Pro"
#define AppVersion "2.7.1"
#define AppPublisher "HLG Audio Labs"
#define AppURL "https://github.com/danimourinho/bass-prism-pro-desktop"

[Setup]
; this ID tells Windows that new versions replace the old one (never change it)
AppId={{8A388B80-EAB3-46BF-AA55-5853C5AA5EF9}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} {#AppVersion}
AppPublisher={#AppPublisher}
AppPublisherURL={#AppURL}
AppSupportURL={#AppURL}
AppUpdatesURL={#AppURL}
; the uninstaller lives here; the plugins themselves go to the standard plugin folders
DefaultDirName={autopf}\{#AppPublisher}\{#AppName}
DisableDirPage=yes
DisableProgramGroupPage=yes
LicenseFile=..\LICENSE
OutputDir=..\dist
OutputBaseFilename=Bass-Prism-Pro-{#AppVersion}-Setup
UninstallDisplayName={#AppName} {#AppVersion}
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0

[Types]
Name: "full"; Description: "VST3 and CLAP"
Name: "custom"; Description: "Choose"; Flags: iscustom

[Components]
Name: "vst3"; Description: "VST3 plugin (for most music programs)"; Types: full custom; Flags: fixed
Name: "clap"; Description: "CLAP plugin (for music programs that use CLAP)"; Types: full

[Files]
; the plugin folders can be chosen on the "Plugin folders" page (the standard ones are the default; see [Code])
Source: "..\bin\bass-prism-pro.vst3\*"; DestDir: "{code:Vst3Dir}\bass-prism-pro.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\bin\bass-prism-pro.clap"; DestDir: "{code:ClapDir}"; Components: clap; Flags: ignoreversion
; Bass Prism Pro Link: brings TONE3000 sign-ins back from the web browser (see [Registry])
Source: "..\bin\bass-prism-pro-link.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\LICENSE"; DestDir: "{app}"; DestName: "LICENSE.txt"; Flags: ignoreversion
Source: "..\THIRD-PARTY.txt"; DestDir: "{app}"; Flags: ignoreversion

[Registry]
; bassprismpro:// addresses (TONE3000 sends the browser back to one after the player picks an IR) open Bass Prism Pro Link
Root: HKLM; Subkey: "Software\Classes\bassprismpro"; ValueType: string; ValueName: ""; ValueData: "URL:Bass Prism Pro Link"; Flags: uninsdeletekey
Root: HKLM; Subkey: "Software\Classes\bassprismpro"; ValueType: string; ValueName: "URL Protocol"; ValueData: ""
Root: HKLM; Subkey: "Software\Classes\bassprismpro\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\bass-prism-pro-link.exe"" ""%1"""

[UninstallDelete]
; remove the plugin folder itself too, if it is empty after uninstalling
Type: dirifempty; Name: "{code:Vst3Dir}\bass-prism-pro.vst3\Contents\x86_64-win"
Type: dirifempty; Name: "{code:Vst3Dir}\bass-prism-pro.vst3\Contents\Resources"
Type: dirifempty; Name: "{code:Vst3Dir}\bass-prism-pro.vst3\Contents"
Type: dirifempty; Name: "{code:Vst3Dir}\bass-prism-pro.vst3"

[Code]
// The "Plugin folders" page: where the VST3 and CLAP plugins go. The standard folders are the default, and an
// update offers the folders chosen last time. Silent installs can name them: /VST3DIR="D:\Plugins\VST3" /CLAPDIR="..."
var
  PluginDirs: TInputDirWizardPage;
  OldVst3Dir, OldClapDir: String;

function Vst3Dir(Param: String): String;
begin
  Result := RemoveBackslashUnlessRoot(PluginDirs.Values[0]);
end;

function ClapDir(Param: String): String;
begin
  Result := RemoveBackslashUnlessRoot(PluginDirs.Values[1]);
end;

procedure InitializeWizard;
begin
  OldVst3Dir := GetPreviousData('Vst3Dir', '');
  OldClapDir := GetPreviousData('ClapDir', '');
  // 2.7 and older always used the standard folders
  if RegKeyExists(HKLM, 'Software\Microsoft\Windows\CurrentVersion\Uninstall\{8A388B80-EAB3-46BF-AA55-5853C5AA5EF9}_is1') then
  begin
    if OldVst3Dir = '' then OldVst3Dir := ExpandConstant('{commoncf64}\VST3');
    if OldClapDir = '' then OldClapDir := ExpandConstant('{commoncf64}\CLAP');
  end;
  PluginDirs := CreateInputDirPage(wpSelectComponents, 'Plugin folders', 'Where should the plugins go?',
    'Most music programs look in the standard folders shown below, so keep them unless your program uses other folders. ' +
    'Click Browse to pick another folder.', False, '');
  PluginDirs.Add('VST3 folder:');
  PluginDirs.Add('CLAP folder:');
  PluginDirs.Values[0] := ExpandConstant('{param:VST3DIR|}');
  if PluginDirs.Values[0] = '' then PluginDirs.Values[0] := OldVst3Dir;
  if PluginDirs.Values[0] = '' then PluginDirs.Values[0] := ExpandConstant('{commoncf64}\VST3');
  PluginDirs.Values[1] := ExpandConstant('{param:CLAPDIR|}');
  if PluginDirs.Values[1] = '' then PluginDirs.Values[1] := OldClapDir;
  if PluginDirs.Values[1] = '' then PluginDirs.Values[1] := ExpandConstant('{commoncf64}\CLAP');
end;

procedure CurPageChanged(CurPageID: Integer);
begin
  // the CLAP folder only matters when the CLAP plugin is ticked
  if CurPageID = PluginDirs.ID then
  begin
    PluginDirs.Edits[1].Enabled := WizardIsComponentSelected('clap');
    PluginDirs.Buttons[1].Enabled := WizardIsComponentSelected('clap');
  end;
end;

procedure RegisterPreviousData(PreviousDataKey: Integer);
begin
  SetPreviousData(PreviousDataKey, 'Vst3Dir', Vst3Dir(''));
  SetPreviousData(PreviousDataKey, 'ClapDir', ClapDir(''));
end;

procedure CurStepChanged(CurStep: TSetupStep);
begin
  // an update to other folders: remove the old copies, so the music program does not find Bass Prism Pro twice
  if CurStep = ssInstall then
  begin
    if (OldVst3Dir <> '') and (CompareText(OldVst3Dir, Vst3Dir('')) <> 0) then
      DelTree(OldVst3Dir + '\bass-prism-pro.vst3', True, True, True);
    if (OldClapDir <> '') and ((CompareText(OldClapDir, ClapDir('')) <> 0) or not WizardIsComponentSelected('clap')) then
      DeleteFile(OldClapDir + '\bass-prism-pro.clap');
  end;
end;

[Messages]
FinishedLabel=Bass Prism Pro is installed. It can be used next to the free Bass Prism.%n%nRestart your music program and let it scan for new plugins. Bass Prism Pro appears under HLG Audio Labs.
