@ECHO OFF
REM SerenityJediEngine2027 dedicated server. Built into the launcher (code/launcher/texts/Launcher-Server.bat):
REM START SERVER writes it to %TEMP% and runs it with the game folder as the current folder.
REM The server settings are Launcher-Server.cfg in SerenityJediEngine2027-Assets-1.pk3.
REM SET UP A SERVER (2026-12-05): the launcher sets SJE_SERVER_CFG (Launcher-Host.cfg: the game type's preset
REM Launcher-<type>-Server.cfg and the host's choices) and SJE_SERVER_DED (2 internet, 1 LAN). Run by hand: as before.
IF "%SJE_SERVER_CFG%"=="" SET SJE_SERVER_CFG=Launcher-Server.cfg
IF "%SJE_SERVER_DED%"=="" SET SJE_SERVER_DED=2
ECHO This batch file starts an SerenityJediEngine dedicated server.
ECHO It will autorestart the server whenever it crashes.
ECHO To stop the restart cycle, just close this window.

ECHO Genuine SerenityJediEngine Combat System OK.

ECHO Starting Server...

ECHO Now Start SerenityJediEngine and Join the Server.
ECHO.
call SerenityJediEngine2027-DED.x86_64 +set fs_game SerenityJediEngine2027 +set dedicated %SJE_SERVER_DED% +exec %SJE_SERVER_CFG%

ECHO.
ECHO Restarting Server...
ECHO.
ECHO.Please Wait

ECHO SerenityJediEngine server auto-restarted: >> SerenityJediEngine.txt

DATE /t >> SerenityJediEngine.txt
TIME /t >> SerenityJediEngine.txt

call SerenityJediEngine2027-DED.x86_64 +set fs_game SerenityJediEngine2027 +set dedicated %SJE_SERVER_DED% +exec %SJE_SERVER_CFG%
