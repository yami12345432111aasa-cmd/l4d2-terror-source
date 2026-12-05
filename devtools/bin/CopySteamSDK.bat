@echo off

::
:: Check usage
::

SET SteamDir=%1
SET DestRoot=..\..\..

if not exist ..\..\tier0\tier0.vpc (
	echo This should be run from the src\devtools\bin directory.
	goto :end
)

if !%SteamDir%!==!! (
	goto :usage
)

::
:: Set source paths
::

if not exist %SteamDir%\redistributable_bin\steamclient.dll goto not_sdk
if not exist %SteamDir%\public\steam\steam_api.h goto not_sdl
	echo %SteamDir% looks like an official SDK distribution
	set SRCDIR_DLL=redistributable_bin
	set SRCDIR_LIB_WIN32=redistributable_bin
	set SRCDIR_LIB_LINUX32=redistributable_bin\linux32
	set SRCDIR_LIB_OSX32=redistributable_bin\osx32
	set SRCDIR_HEADERS=public\steam
	goto have_paths

:not_sdk
if not exist %SteamDir%\client\steamclient.dll goto not_steam_branch
if not exist %SteamDir%\src\public\steam\steam_api.h goto not_steam_branch
	echo %SteamDir% appears to be a Steam branch
	set SRCDIR_DLL=client
	set SRCDIR_LIB_WIN32=src\lib\win32\release
	set SRCDIR_LIB_LINUX32=%SRCDIR_DLL%\linux32
	set SRCDIR_LIB_OSX32=%SRCDIR_DLL%\osx32
	set SRCDIR_HEADERS=src\public\steam
	goto have_paths

:not_steam_branch
	echo The path '%SteamDir%' doesn't look like an official SDK distribution, or a Steam branch
	echo.
	goto :usage

:have_paths

::
:: Copy files
::

:: Client Win32 binaries
call :CopyFileSpec %SRCDIR_DLL% tier0_s.dll game\bin
call :CopyFileSpec %SRCDIR_DLL% vstdlib_s.dll game\bin
call :CopyFileSpec %SRCDIR_DLL% steam.dll game\bin
call :CopyFileSpec %SRCDIR_DLL% steam_api.dll game\bin
call :CopyFileSpec %SRCDIR_DLL% steamclient.dll game\bin
call :CopyFileSpec %SRCDIR_DLL% crashhandler.dll game\bin

:: Client Linux binaries
call :CopyFileSpec %SRCDIR_DLL%\linux32 libtier0_s.so game\bin
call :CopyFileSpec %SRCDIR_DLL%\linux32 libvstdlib_s.so game\bin
call :CopyFileSpec %SRCDIR_DLL%\linux32 libsteam.so game\bin
call :CopyFileSpec %SRCDIR_DLL%\linux32 libsteam_api.so game\bin
call :CopyFileSpec %SRCDIR_DLL%\linux32 steamclient.so game\bin
call :CopyFileSpec %SRCDIR_DLL%\linux32 crashhandler.so game\bin
call :CopyFileSpec %SRCDIR_DLL%\linux32 libstdc++.so.6 game\bin

:: Client Mac binaries.  Note that there's no dedicated server on the Mac,
:: so we can ship a smaller set
::call :CopyFileSpec %SRCDIR_DLL%\osx32 libtier0_s.dylib game\bin
::call :CopyFileSpec %SRCDIR_DLL%\osx32 libvstdlib.dylib game\bin
::call :CopyFileSpec %SRCDIR_DLL%\osx32 steamclient.dylib game\bin
::call :CopyFileSpec %SRCDIR_DLL%\osx32 crashhandler.dylib game\bin
call :CopyFileSpec %SRCDIR_DLL%\osx32 libsteam.dylib game\bin
call :CopyFileSpec %SRCDIR_DLL%\osx32 libsteam_api.dylib game\bin

:: Libraries
call :CopyFileSpec %SRCDIR_LIB_WIN32% steam_api.lib src\lib\public
call :CopyFileSpec %SRCDIR_LIB_LINUX32% libsteam.so src\lib\linux32
call :CopyFileSpec %SRCDIR_LIB_LINUX32% libsteam_api.so src\lib\linux32
call :CopyFileSpec %SRCDIR_LIB_OSX32% libsteam.dylib src\lib\osx32
call :CopyFileSpec %SRCDIR_LIB_OSX32% libsteam_api.dylib src\lib\osx32

:: Headers
call :CopyFileSpec %SRCDIR_HEADERS% *.h src\public\steam

goto :end

::
:: --- Usage help test ------------------------
::
:usage
	echo Usage: %0 SteamDirectory
	echo.
	echo   SteamDirectory should be the source path to copy from.  It is either:
	echo.
	echo     1.) An official SDK distribution (ending in 'sdk')
	echo     2.) A steam branch, for example d:\steam\rel\client
goto :end

::
:: Copy a wildcard pattern
::
:CopyFileSpec
	if not exist %SteamDir%\%1\%2 (
		echo ***********
		echo ***ERROR*** %SteamDir%\%1\%2 doesn't exist
		echo ***********
		echo.
		goto :end
	)
	FOR %%f IN (%SteamDir%\%1\%2) DO (
		CALL :CopyOneFile %SteamDir%\%1\%%~nxf %DestRoot%\%3\%%~nxf
	)
	goto :end

::
:: Copy one file
::
:CopyOneFile
	ECHO ---------------------------------------------
	ECHO Updating %1
	ECHO       to %2
	if not exist %1 (
		echo ***********
		echo ***ERROR*** %1 doesn't exist
		echo ***********
		echo.
		goto :end
	)
	if exist %2 (
		p4 open %2
		copy %1 %2 1> nul
		p4 revert -a %2
	) else (
		copy %1 %2 1> nul
		p4 add %2
	)
	echo.

:end
