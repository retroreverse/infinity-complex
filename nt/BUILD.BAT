@echo off
rem Native Windows Borland C++ 5.0 (BCC32 + TLINK32) build for PLXINF.DLL (Worldgroup 3.x NT)
if "%BC5%"=="" set BC5=C:\BC5
if "%WGDEV%"=="" set WGDEV=C:\WGDEV
if not exist obj mkdir obj
if not exist out mkdir out
set CFLAGS=-c -3 -Od -k- -a4 -K -w- -DGCWINNT -DIS30 -DBTVFILE=DFAFILE -Dfar= -D_far= -D__far= -Dnear= -Dhuge=
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\. -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\plxiatt.obj ..\.\plxiatt.c
if errorlevel 1 exit /b 1
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\. -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\plxicmb.obj ..\.\plxicmb.c
if errorlevel 1 exit /b 1
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\. -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\plxicmd.obj ..\.\plxicmd.c
if errorlevel 1 exit /b 1
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\. -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\plxicmp.obj ..\.\plxicmp.c
if errorlevel 1 exit /b 1
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\. -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\plxicom.obj ..\.\plxicom.c
if errorlevel 1 exit /b 1
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\. -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\plxidef.obj ..\.\plxidef.c
if errorlevel 1 exit /b 1
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\. -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\plxiico.obj ..\.\plxiico.c
if errorlevel 1 exit /b 1
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\. -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\plxiinq.obj ..\.\plxiinq.c
if errorlevel 1 exit /b 1
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\. -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\plxinf.obj ..\.\plxinf.c
if errorlevel 1 exit /b 1
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\. -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\plxiout.obj ..\.\plxiout.c
if errorlevel 1 exit /b 1
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\. -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\plxirco.obj ..\.\plxirco.c
if errorlevel 1 exit /b 1
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\. -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\plxirou.obj ..\.\plxirou.c
if errorlevel 1 exit /b 1
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\. -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\plxitim.obj ..\.\plxitim.c
if errorlevel 1 exit /b 1
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\. -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\plxiut2.obj ..\.\plxiut2.c
if errorlevel 1 exit /b 1
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\. -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\plxiutl.obj ..\.\plxiutl.c
if errorlevel 1 exit /b 1
%BC5%\BIN\TLINK32 -V3.10 -Tpd -ap -m -s -L%BC5%\LIB %BC5%\LIB\c0d32.obj obj\plxiatt.obj+obj\plxicmb.obj+obj\plxicmd.obj+obj\plxicmp.obj+obj\plxicom.obj+obj\plxidef.obj+obj\plxiico.obj+obj\plxiinq.obj+obj\plxinf.obj+obj\plxiout.obj+obj\plxirco.obj+obj\plxirou.obj+obj\plxitim.obj+obj\plxiut2.obj+obj\plxiutl.obj,out\PLXINF.DLL,out\PLXINF.MAP,%BC5%\LIB\cw32mti.lib+%BC5%\LIB\import32.lib+%WGDEV%\LIB\wgserver.lib+%WGDEV%\LIB\galgsbl.lib,PLXINF.DEF
if errorlevel 1 exit /b 1
if exist *.MSG %WGDEV%\BIN\WGSMSX.EXE *.MSG
echo Built out\PLXINF.DLL
