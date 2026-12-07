; Windows installer: puts Lindonator.vst3 into the standard VST3 folder that FL Studio scans.
#define AppVersion "0.4.0"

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
ShowLanguageDialog=yes
UninstallDisplayName=Lindonator VST3

[Files]
Source: "..\dist\Lindonator.vst3\*"; DestDir: "{commoncf64}\VST3\Lindonator.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "russian"; MessagesFile: "compiler:Languages\Russian.isl"
Name: "ukrainian"; MessagesFile: "compiler:Languages\Ukrainian.isl"
Name: "german"; MessagesFile: "compiler:Languages\German.isl"
Name: "french"; MessagesFile: "compiler:Languages\French.isl"
Name: "spanish"; MessagesFile: "compiler:Languages\Spanish.isl"
Name: "brazilianportuguese"; MessagesFile: "compiler:Languages\BrazilianPortuguese.isl"
Name: "italian"; MessagesFile: "compiler:Languages\Italian.isl"
Name: "polish"; MessagesFile: "compiler:Languages\Polish.isl"
Name: "turkish"; MessagesFile: "compiler:Languages\Turkish.isl"
Name: "dutch"; MessagesFile: "compiler:Languages\Dutch.isl"
Name: "czech"; MessagesFile: "compiler:Languages\Czech.isl"
Name: "japanese"; MessagesFile: "compiler:Languages\Japanese.isl"

[Messages]
english.FinishedLabel=Lindonator is installed in C:\Program Files\Common Files\VST3.%n%nFL Studio: Options > Manage plugins > Find installed plugins. Lindonator appears under Effects.
russian.FinishedLabel=Lindonator установлен в C:\Program Files\Common Files\VST3.%n%nFL Studio: Options > Manage plugins > Find installed plugins. Lindonator появится в разделе Effects.
ukrainian.FinishedLabel=Lindonator встановлено в C:\Program Files\Common Files\VST3.%n%nFL Studio: Options > Manage plugins > Find installed plugins. Lindonator з'явиться в розділі Effects.
german.FinishedLabel=Lindonator wurde in C:\Program Files\Common Files\VST3 installiert.%n%nFL Studio: Options > Manage plugins > Find installed plugins. Lindonator erscheint unter Effects.
french.FinishedLabel=Lindonator est installé dans C:\Program Files\Common Files\VST3.%n%nFL Studio : Options > Manage plugins > Find installed plugins. Lindonator apparaît dans Effects.
spanish.FinishedLabel=Lindonator se instaló en C:\Program Files\Common Files\VST3.%n%nFL Studio: Options > Manage plugins > Find installed plugins. Lindonator aparece en Effects.
brazilianportuguese.FinishedLabel=O Lindonator foi instalado em C:\Program Files\Common Files\VST3.%n%nFL Studio: Options > Manage plugins > Find installed plugins. O Lindonator aparece em Effects.
italian.FinishedLabel=Lindonator è installato in C:\Program Files\Common Files\VST3.%n%nFL Studio: Options > Manage plugins > Find installed plugins. Lindonator compare in Effects.
polish.FinishedLabel=Lindonator został zainstalowany w C:\Program Files\Common Files\VST3.%n%nFL Studio: Options > Manage plugins > Find installed plugins. Lindonator pojawi się w Effects.
turkish.FinishedLabel=Lindonator C:\Program Files\Common Files\VST3 klasörüne kuruldu.%n%nFL Studio: Options > Manage plugins > Find installed plugins. Lindonator Effects bölümünde görünür.
dutch.FinishedLabel=Lindonator is geïnstalleerd in C:\Program Files\Common Files\VST3.%n%nFL Studio: Options > Manage plugins > Find installed plugins. Lindonator staat onder Effects.
czech.FinishedLabel=Lindonator je nainstalován v C:\Program Files\Common Files\VST3.%n%nFL Studio: Options > Manage plugins > Find installed plugins. Lindonator najdete v Effects.
japanese.FinishedLabel=Lindonator を C:\Program Files\Common Files\VST3 にインストールしました。%n%nFL Studio: Options > Manage plugins > Find installed plugins。Lindonator は Effects に表示されます。
