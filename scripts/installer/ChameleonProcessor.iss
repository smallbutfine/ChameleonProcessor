; ChameleonProcessor - Inno Setup installer (standalone repo layout)
; Compile via scripts/installer/create-windows-installer.ps1, or directly:
;   ISCC.exe /DPluginVersion=0.1.1 ChameleonProcessor.iss
; Defines (all optional, defaults suit a repo-root invocation):
;   PluginVersion - display version, default 0.1.1
;   ArtefactsDir  - JUCE Release artefacts dir (contains VST3/CLAP/Standalone)
;   RepoRoot      - repository root (LICENSE, README, Assets/presets)
;   OutDir        - installer output directory

#ifndef PluginVersion
  #define PluginVersion "0.1.1"
#endif
#ifndef ArtefactsDir
  #define ArtefactsDir "..\..\build\ChameleonProcessor_artefacts\Release"
#endif
#ifndef RepoRoot
  #define RepoRoot "..\.."
#endif
#ifndef OutDir
  #define OutDir "..\..\dist"
#endif

#define PluginName "ChameleonProcessor"
#define CompanyName "Martin Haverland"

[Setup]
AppId={{B7E31C4A-9F2D-4E6A-A1C5-3D8E5F07B214}
AppName={#PluginName}
AppVersion={#PluginVersion}
AppPublisher={#CompanyName}
DefaultDirName={commoncf}\VST3\{#PluginName}.vst3
DisableDirPage=yes
DefaultGroupName={#PluginName}
DisableProgramGroupPage=auto
OutputDir={#OutDir}
OutputBaseFilename={#PluginName}-{#PluginVersion}-Windows-Setup
Compression=lzma
SolidCompression=yes
WizardStyle=modern
LicenseFile={#RepoRoot}\LICENSE
UninstallDisplayIcon={autopf}\{#PluginName}\{#PluginName}.exe
UninstallDisplayName={#PluginName} {#PluginVersion}
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
PrivilegesRequiredOverridesAllowed=dialog
VersionInfoVersion={#PluginVersion}
VersionInfoCompany={#CompanyName}
VersionInfoDescription={#PluginName} Audio Plugin
VersionInfoProductName={#PluginName}
VersionInfoProductVersion={#PluginVersion}

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Types]
Name: "full"; Description: "Full installation"
Name: "custom"; Description: "Custom installation"; Flags: iscustom

[Components]
Name: "vst3"; Description: "VST3 Plugin"; Types: full custom; Flags: fixed
Name: "clap"; Description: "CLAP Plugin"; Types: full custom
Name: "standalone"; Description: "Standalone Application"; Types: full custom
Name: "presets"; Description: "Factory Presets"; Types: full custom

[Dirs]
Name: "{commonappdata}\{#PluginName}\Presets"; Components: presets

[Files]
; VST3 bundle -> standard VST3 location (DAWs scan this automatically)
Source: "{#ArtefactsDir}\VST3\{#PluginName}.vst3\*"; \
    DestDir: "{commoncf}\VST3\{#PluginName}.vst3"; \
    Components: vst3; \
    Flags: ignoreversion recursesubdirs createallsubdirs

; CLAP -> standard CLAP location
Source: "{#ArtefactsDir}\CLAP\{#PluginName}.clap"; \
    DestDir: "{commoncf}\CLAP"; \
    Components: clap; \
    Flags: ignoreversion

; Standalone -> Program Files\ChameleonProcessor
Source: "{#ArtefactsDir}\Standalone\{#PluginName}.exe"; \
    DestDir: "{autopf}\{#PluginName}"; \
    Components: standalone; \
    Flags: ignoreversion

; Factory presets -> shared app data
Source: "{#RepoRoot}\Assets\presets\Factory\*"; \
    DestDir: "{commonappdata}\{#PluginName}\Presets"; \
    Components: presets; \
    Flags: ignoreversion recursesubdirs createallsubdirs skipifsourcedoesntexist

; Documentation / licenses inside the VST3 app dir
Source: "{#RepoRoot}\LICENSE"; DestDir: "{app}\Documentation"; Components: vst3; Flags: ignoreversion skipifsourcedoesntexist
Source: "{#RepoRoot}\README.md"; DestDir: "{app}\Documentation"; Components: vst3; Flags: ignoreversion skipifsourcedoesntexist

[Icons]
Name: "{group}\{#PluginName}"; Filename: "{autopf}\{#PluginName}\{#PluginName}.exe"; Components: standalone
Name: "{group}\Documentation Folder"; Filename: "{app}\Documentation"; Components: vst3
Name: "{group}\Uninstall {#PluginName}"; Filename: "{uninstallexe}"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Components: standalone

[Run]
Filename: "{autopf}\{#PluginName}\{#PluginName}.exe"; \
    Description: "Launch {#PluginName}"; \
    Flags: postinstall skipifsilent nowait; \
    Components: standalone
