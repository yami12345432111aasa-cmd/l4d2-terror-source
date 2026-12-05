@echo off

:: Use this batch file to integrate steam client binaries directly from
:: //steam/rel/client.  This only really affects the binaries that gameservers
:: use.  (The client should use the binaries from the steam client that is
:: running.)  We do this when we want some feature or bugfix in the steam
:: binaries, but don't want to integarte a whole new SDK.

::
:: Set source paths
::

:: Use this when copying from official distribution.
SET DestRoot=..\..\..
set P4Root=//Steam/rel/client
set SRCDIR_DLL=client

::
:: Copy files
::

:: Client Win32 binaries
call :CopyOneFile %SRCDIR_DLL% steam.dll game\bin
call :CopyOneFile %SRCDIR_DLL% tier0_s.dll game\bin
call :CopyOneFile %SRCDIR_DLL% vstdlib_s.dll game\bin
call :CopyOneFile %SRCDIR_DLL% steamclient.dll game\bin
call :CopyOneFile %SRCDIR_DLL% crashhandler.dll game\bin

:: Client Linux binaries
call :CopyOneFile %SRCDIR_DLL%/linux32 libsteam.so game\bin
call :CopyOneFile %SRCDIR_DLL%/linux32 libsteam.so.dbg game\bin
call :CopyOneFile %SRCDIR_DLL%/linux32 libtier0_s.so game\bin
call :CopyOneFile %SRCDIR_DLL%/linux32 libtier0_s.so.dbg game\bin
call :CopyOneFile %SRCDIR_DLL%/linux32 libvstdlib_s.so game\bin
call :CopyOneFile %SRCDIR_DLL%/linux32 libvstdlib_s.so.dbg game\bin
call :CopyOneFile %SRCDIR_DLL%/linux32 steamclient.so game\bin
call :CopyOneFile %SRCDIR_DLL%/linux32 steamclient.so.dbg game\bin
call :CopyOneFile %SRCDIR_DLL%/linux32 libstdc++.so.6 game\bin
call :CopyOneFile %SRCDIR_DLL%/linux32 crashhandler.so game\bin
call :CopyOneFile %SRCDIR_DLL%/linux32 crashhandler.so.dbg game\bin

:: Client Mac binaries.  Note that there's no dedicated server on the Mac,
:: so we can ship a smaller set
::call :CopyOneFile %SRCDIR_DLL%/osx32 libtier0_s.dylib game\bin
::call :CopyOneFile %SRCDIR_DLL%/osx32 libvstdlib.dylib game\bin
::call :CopyOneFile %SRCDIR_DLL%/osx32 steamclient.dylib game\bin
::call :CopyOneFile %SRCDIR_DLL%/osx32 crashhandler.dylib game\bin
::call :CopyOneFile %SRCDIR_DLL%/osx32 libsteam.dylib game\bin
::call :CopyOneFile %SRCDIR_DLL%/osx32 libsteam_api.dylib game\bin

goto :end

:CopyOneFile
	ECHO ---------------------------------------------
	ECHO Integrating %P4Root%/%1/%2
	ECHO          to %DestRoot%\%3\%2
	P4 integrate -d -i %P4Root%/%1/%2 %DestRoot%\%3\%2
	P4 resolve -at %DestRoot%\%3\%2
	echo.

:end
