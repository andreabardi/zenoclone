; ZenocloneSetup.iss
[Setup]
AppName=Zenoclone
AppVersion=0.0.2
AppPublisher=Andrea Bardi
VersionInfoCompany=Andrea Bardi
DefaultDirName={commonpf}\Common Files\VST3
DefaultGroupName=Andrea Bardi
OutputDir=.
OutputBaseFilename=Zenoclone-0.0.2-Win64-Setup
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin

[Files]
Source: "build\Release\Zenoclone_artefacts\Release\VST3\Zenoclone.vst3\*"; \
  DestDir: "{commonpf}\Common Files\VST3\Zenoclone.vst3"; \
  Flags: ignoreversion recursesubdirs createallsubdirs

[UninstallDelete]
Type: filesandordirs; Name: "{commonpf}\Common Files\VST3\Zenoclone.vst3"
