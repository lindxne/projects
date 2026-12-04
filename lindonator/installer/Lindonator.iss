; Windows installer: puts Lindonator.vst3 into the standard VST3 folder that FL Studio scans.
#define AppVersion "0.2.0"

[Setup]
AppId={{6A1F0C52-3B7E-4C3B-9E0D-5D1A4C7E2B91}
AppName=Lindonator
AppVersion={#AppVersion}
AppPublisher=lindxne
DefaultDirName={autopf}\Lindonator
DisableDirPage=yes
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
OutputDir=..\dist-installer
OutputBaseFilename=Lindonator-Setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
UninstallDisplayName=Lindonator VST3

[Files]
Source: "..\dist\Lindonator.vst3\*"; DestDir: "{commoncf64}\VST3\Lindonator.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\Lindonator.vst3"

[Messages]
FinishedLabel=Lindonator установлен в C:\Program Files\Common Files\VST3.%n%nFL Studio: Options → Manage plugins → Find installed plugins (Rescan). Lindonator появится в разделе Effects.
