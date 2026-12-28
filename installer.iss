[Setup]
AppName=Dragon Ice Orchestral
AppVersion=1.0.0
AppPublisher=Dragon Audio
DefaultDirName={commonappdata}\Dragon Audio\Ice Orchestral
DisableDirPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
OutputDir=instalador
OutputBaseFilename=DragonIceOrchestral_Setup
[Files]
Source: "build\DIO_artefacts\Release\VST3\Dragon Ice Orchestral.vst3\*"; DestDir: "{commoncf64}\VST3\Dragon Ice Orchestral.vst3"; Flags: recursesubdirs ignoreversion
Source: "Samples\*"; DestDir: "{app}\Samples"; Flags: recursesubdirs ignoreversion
