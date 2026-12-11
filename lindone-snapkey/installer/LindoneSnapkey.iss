; Windows installer for Lindone Snapkey (VST3 + Standalone)
#define AppVersion "1.0.0"

[Setup]
AppId={{A84E2C19-7F31-4B28-9C5E-31D8F6A04B72}
AppName=Lindone Snapkey
AppVersion={#AppVersion}
AppPublisher=Lindone
DefaultDirName={autopf}\Lindone Snapkey
DisableDirPage=yes
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
OutputDir=..\..\dist-installer\Windows
OutputBaseFilename=Lindone-Snapkey-Setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
ShowLanguageDialog=yes
UninstallDisplayName=Lindone Snapkey

[Types]
Name: "full"; Description: "Full installation (VST3 + Standalone)"
Name: "vst3only"; Description: "VST3 plugin only"
Name: "custom"; Description: "Custom installation"; Flags: iscustom

[Components]
Name: "vst3"; Description: "VST3 Plugin (C:\Program Files\Common Files\VST3)"; Types: full vst3only custom; Flags: fixed
Name: "standalone"; Description: "Standalone Application (Lindone Snapkey.exe)"; Types: full custom

[Files]
Source: "..\..\dist\Windows\Lindone Snapkey.vst3\*"; DestDir: "{commoncf64}\VST3\Lindone Snapkey.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\..\dist\Windows\Lindone Snapkey.exe"; DestDir: "{app}"; Components: standalone; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\Lindone Snapkey"; Filename: "{app}\Lindone Snapkey.exe"; Components: standalone
Name: "{autodesktop}\Lindone Snapkey"; Filename: "{app}\Lindone Snapkey.exe"; Components: standalone; Tasks: desktopicon

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Components: standalone; Flags: unchecked

[Languages]
Name: "russian"; MessagesFile: "compiler:Languages\Russian.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "ukrainian"; MessagesFile: "compiler:Languages\Ukrainian.isl"
Name: "german"; MessagesFile: "compiler:Languages\German.isl"
Name: "french"; MessagesFile: "compiler:Languages\French.isl"
Name: "spanish"; MessagesFile: "compiler:Languages\Spanish.isl"

[Messages]
english.FinishedLabel=Lindone Snapkey VST3 is installed in C:\Program Files\Common Files\VST3.%n%nRescan plugins in your DAW (FL Studio: Options > Manage plugins > Find installed plugins). Lindone Snapkey appears under Effects.
russian.FinishedLabel=Lindone Snapkey VST3 установлен в C:\Program Files\Common Files\VST3.%n%nПересканируй плагины в DAW (FL Studio: Options > Manage plugins > Find installed plugins). Lindone Snapkey появится в разделе Effects.
ukrainian.FinishedLabel=Lindone Snapkey VST3 встановлено в C:\Program Files\Common Files\VST3.%n%nПерескануй плагіни в DAW (FL Studio: Options > Manage plugins > Find installed plugins). Lindone Snapkey з'явиться в розділі Effects.
german.FinishedLabel=Lindone Snapkey VST3 wurde in C:\Program Files\Common Files\VST3 installiert.%n%nScanne Plugins in deiner DAW neu. Lindone Snapkey erscheint unter Effects.
french.FinishedLabel=Lindone Snapkey VST3 est installé dans C:\Program Files\Common Files\VST3.%n%nRescannez les plugins dans votre DAW. Lindone Snapkey apparaît dans Effects.
spanish.FinishedLabel=Lindone Snapkey VST3 se instaló en C:\Program Files\Common Files\VST3.%n%nVuelve a escanear los plugins en tu DAW. Lindone Snapkey aparece en Effects.
