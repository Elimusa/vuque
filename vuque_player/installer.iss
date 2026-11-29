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
; 安装包只收录打包脚本生成的自包含分发目录 dist/，避免把构建中间产物带进安装包。
Source: "dist\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\Vuque Player"; Filename: "{app}\VuquePlayer.exe"; IconFilename: "{app}\VuquePlayer.exe"
Name: "{commondesktop}\Vuque Player"; Filename: "{app}\VuquePlayer.exe"; IconFilename: "{app}\VuquePlayer.exe"
