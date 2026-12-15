; Windows installer recipe for Bass Prism Pro (made with Inno Setup, free).
; Built automatically by GitHub (see .github/workflows/build.yml) after the plugins are made.
; To build by hand on Windows: run "make" first, then open this file in Inno Setup and press Compile.

#define AppName "Bass Prism Pro"
#define AppVersion "2.6"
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
Source: "..\bin\bass-prism-pro.vst3\*"; DestDir: "{commoncf64}\VST3\bass-prism-pro.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\bin\bass-prism-pro.clap"; DestDir: "{commoncf64}\CLAP"; Components: clap; Flags: ignoreversion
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
Type: dirifempty; Name: "{commoncf64}\VST3\bass-prism-pro.vst3\Contents\x86_64-win"
Type: dirifempty; Name: "{commoncf64}\VST3\bass-prism-pro.vst3\Contents"
Type: dirifempty; Name: "{commoncf64}\VST3\bass-prism-pro.vst3"

[Messages]
FinishedLabel=Bass Prism Pro is installed. It can be used next to the free Bass Prism.%n%nRestart your music program and let it scan for new plugins. Bass Prism Pro appears under HLG Audio Labs.
