@echo off
echo Creating Shades of Eternity distribution...

:: Create directories
mkdir "Shades of Eternity\sounds"
mkdir "Shades of Eternity\Sprites"
mkdir "Shades of Eternity\Story Cutscenes"
mkdir "Shades of Eternity\Settings"
mkdir "Shades of Eternity\game sounds"
mkdir "Shades of Eternity\health_bar"
mkdir "Shades of Eternity\pause_menu"
mkdir "Shades of Eternity\tileset"
mkdir "Shades of Eternity\backgrounds"
mkdir "Shades of Eternity\scoring_board"
mkdir "Shades of Eternity\PNG"
mkdir "Shades of Eternity\static"

:: Copy executable
copy "x64\Release\shades_of_eternity.exe" "Shades of Eternity\"

:: Copy DLLs
copy "SDL2.dll" "Shades of Eternity\"
copy "SDL2_mixer.dll" "Shades of Eternity\"
copy "SDL2_ttf.dll" "Shades of Eternity\"
copy "SDL2_image.dll" "Shades of Eternity\"
copy "libgme.dll" "Shades of Eternity\"
copy "libxmp.dll" "Shades of Eternity\"
copy "libwavpack-1.dll" "Shades of Eternity\"
copy "libogg-0.dll" "Shades of Eternity\"
copy "libopus-0.dll" "Shades of Eternity\"
copy "libopusfile-0.dll" "Shades of Eternity\"

:: Copy sounds
xcopy /E /I "sounds\*.*" "Shades of Eternity\sounds\"

:: Copy Sprites
xcopy /E /I "Sprites\*.*" "Shades of Eternity\Sprites\"

:: Copy Story Cutscenes
xcopy /E /I "Story Cutscenes\*.*" "Shades of Eternity\Story Cutscenes\"

:: Copy Settings
xcopy /E /I "Settings\*.*" "Shades of Eternity\Settings\"

:: Copy game sounds
xcopy /E /I "game sounds\*.*" "Shades of Eternity\game sounds\"

:: Copy health bar
xcopy /E /I "health_bar\*.*" "Shades of Eternity\health_bar\"

:: Copy pause menu
xcopy /E /I "pause_menu\*.*" "Shades of Eternity\pause_menu\"

:: Copy tileset
xcopy /E /I "tileset\*.*" "Shades of Eternity\tileset\"

:: Copy backgrounds
xcopy /E /I "backgrounds\*.*" "Shades of Eternity\backgrounds\"

:: Copy scoring board
xcopy /E /I "scoring_board\*.*" "Shades of Eternity\scoring_board\"

:: Copy PNG
xcopy /E /I "PNG\*.*" "Shades of Eternity\PNG\"

:: Copy static
xcopy /E /I "static\*.*" "Shades of Eternity\static\"

echo Distribution created successfully!
pause 