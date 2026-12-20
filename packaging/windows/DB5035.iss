#define Product "DB-5035 Qing Compressor"
#define Version "1.3.2"
#define Bundle Product + ".vst3"
[Setup]
AppId=QingAudio.DB5035.VST3
AppName={#Product}
AppVersion={#Version}
AppPublisher=Qing Audio
AppPublisherURL=https://github.com/Ziqing-Gu/DB-5035-Compressor
VersionInfoVersion={#Version}.0
VersionInfoCompany=Qing Audio
VersionInfoDescription=DB-5035 Qing Compressor VST3 Installer
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
UsePreviousAppDir=no
DisableProgramGroupPage=yes
DisableWelcomePage=no
WizardStyle=modern
PrivilegesRequired=admin
PrivilegesRequiredOverridesAllowed=commandline
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
Uninstallable=StandardDestination
CreateUninstallRegKey=StandardDestination
UninstallDisplayName={#Product} (VST3)
UninstallFilesDir={commonpf64}\Qing Audio\DB-5035\Uninstall
OutputDir={#OutputRoot}
OutputBaseFilename=DB-5035-Qing-Compressor-1.3.2-Windows-x64-Setup
Compression=lzma2
SolidCompression=yes
CloseApplications=no
RestartApplications=no
DirExistsWarning=no
SetupMutex=QingAudio-DB5035-Install
SetupLogging=yes

[Messages]
WelcomeLabel2=Save your work and quit all plug-in hosts first.%n%nThis installs [name/ver] (VST3 x64) in the system VST3 folder and updates the same plug-in in place. Presets and other products are not replaced.%n%nFor non-commercial use only.

[Files]
Source: "{#PayloadRoot}\{#Bundle}\Contents\x86_64-win\{#Bundle}"; DestDir: "{app}\{#Bundle}\Contents\x86_64-win"; Flags: ignoreversion
Source: "{#PayloadRoot}\{#Bundle}\Contents\Resources\moduleinfo.json"; DestDir: "{app}\{#Bundle}\Contents\Resources"; Flags: ignoreversion
Source: "{#PayloadRoot}\{#Bundle}\Contents\Resources\agent-guide.json"; DestDir: "{app}\{#Bundle}\Contents\Resources"; Flags: ignoreversion
Source: "{#PayloadRoot}\{#Bundle}\Contents\Resources\db5035_agent.py"; DestDir: "{app}\{#Bundle}\Contents\Resources"; Flags: ignoreversion

[Code]
function StandardDestination: Boolean;
begin
  Result := CompareText(RemoveBackslashUnlessRoot(ExpandConstant('{app}')),
                        ExpandConstant('{commoncf64}\VST3')) = 0;
end;
