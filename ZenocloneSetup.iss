#define Version "1.0.0"
[Setup]
AppName=Zenoclone
AppVersion={#Version}
VersionInfoVersion={#Version}
AppPublisherURL=https://github.com/andreabardi/zenoclone
LicenseFile=LICENSE
ArchitecturesAllowed=x64compatible
AppPublisher=Andrea Bardi
VersionInfoCompany=Andrea Bardi
DefaultDirName={autopf}\Zenoclone
UsePreviousAppDir=no
DisableDirPage=yes
DefaultGroupName=Andrea Bardi
OutputDir=.
OutputBaseFilename=Zenoclone-{#Version}-Win64-Setup
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin

[Files]
Source: "build\Release\Zenoclone_artefacts\Release\VST3\Zenoclone.vst3\*"; \
  DestDir: "{commonpf}\Common Files\VST3\Zenoclone.vst3"; \
  Excludes: "*.lib,*.exp,*.pdb"; Flags: ignoreversion recursesubdirs
Source: "LICENSE"; DestDir: "{app}"
Source: "NOTICE.md"; DestDir: "{app}"
Source: "third_party\JUCE\modules\juce_audio_processors_headless\format_types\VST3_SDK\LICENSE.txt"; DestDir: "{app}"; DestName: "VST3-SDK-MIT.txt"
Source: "build\JUCE-9.0.7.zip"; DestDir: "{app}\Source"; Flags: nocompression
Source: "source\*"; DestDir: "{app}\Source\source"; Flags: recursesubdirs
Source: "tests\*"; DestDir: "{app}\Source\tests"; Flags: recursesubdirs
Source: "scripts\*.ps1"; DestDir: "{app}\Source\scripts"
Source: "CMakeLists.txt"; DestDir: "{app}\Source"
Source: "ZenocloneSetup.iss"; DestDir: "{app}\Source"
Source: "README.md"; DestDir: "{app}\Source"
