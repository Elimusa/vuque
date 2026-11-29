[Setup]
AppName=Vuque Player
AppVersion=1.0
DefaultDirName={pf}\VuquePlayer
DefaultGroupName=Vuque Player
OutputDir=releases
OutputBaseFilename=VuquePlayerInstallerX86_64_1.0
Compression=lzma
SolidCompression=yes
SetupIconFile=src\resources\vuque_player.ico
UninstallDisplayIcon={app}\VuquePlayer.exe
WizardSmallImageFile=src\resources\vuque_player.ico

[Files]
Source: "build\Desktop_x86_windows_msys_pe_64bit_Release\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\Vuque Player"; Filename: "{app}\VuquePlayer.exe"; IconFilename: "{app}\VuquePlayer.exe"
Name: "{commondesktop}\Vuque Player"; Filename: "{app}\VuquePlayer.exe"; IconFilename: "{app}\VuquePlayer.exe"
