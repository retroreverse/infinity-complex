@echo off
rem BUILD.BAT  build ELWIC.DLL (iNfInItY CoMpLeX 6.04) from the recovered source.
rem Needs Borland C++ 3.0 (BCC.EXE, TLINK.EXE 5.0 and IMPLIB.EXE 1.0 of BORLANDC\BIN on the PATH, with
rem TURBOC.CFG naming its include and library directories), the Phar Lap 286
rem DOS-Extender SDK (RUN286: C0PHDLL.OBJ, PHAPI.LIB, the headers) and the SDK headers of
rem WGSERV (GCOMM.H, MAJORBBS.H), as the Developer's Guide Rev 6.2 sets them up.  Run it in
rem this folder.  Output: ELWIC.DLL and ELWIC.MAP here, objects and import libraries in OBJ\.
if "%MBBS%"=="" set MBBS=C:\WGSERV
if "%PHARLAP%"=="" set PHARLAP=C:\RUN286
if not exist OBJ\NUL md OBJ
rem each file is compiled with the module's own options (MAKDLL.CFG here); -n puts the objects in OBJ
bcc @MAKDLL.CFG -I.;%PHARLAP%\INC;%MBBS%\SRC;%MBBS% -nOBJ INF.C
if errorlevel 1 goto failed
bcc @MAKDLL.CFG -I.;%PHARLAP%\INC;%MBBS%\SRC;%MBBS% -nOBJ INFTIME.C
if errorlevel 1 goto failed
bcc @MAKDLL.CFG -I.;%PHARLAP%\INC;%MBBS%\SRC;%MBBS% -nOBJ INFINQ.C
if errorlevel 1 goto failed
bcc @MAKDLL.CFG -I.;%PHARLAP%\INC;%MBBS%\SRC;%MBBS% -nOBJ INFRCO.C
if errorlevel 1 goto failed
bcc @MAKDLL.CFG -I.;%PHARLAP%\INC;%MBBS%\SRC;%MBBS% -nOBJ INFITEM.C
if errorlevel 1 goto failed
bcc @MAKDLL.CFG -I.;%PHARLAP%\INC;%MBBS%\SRC;%MBBS% -nOBJ INFUTL.C
if errorlevel 1 goto failed
bcc @MAKDLL.CFG -I.;%PHARLAP%\INC;%MBBS%\SRC;%MBBS% -nOBJ INFCMDS.C
if errorlevel 1 goto failed
bcc @MAKDLL.CFG -I.;%PHARLAP%\INC;%MBBS%\SRC;%MBBS% -nOBJ INFATTR.C
if errorlevel 1 goto failed
bcc @MAKDLL.CFG -I.;%PHARLAP%\INC;%MBBS%\SRC;%MBBS% -nOBJ INFOUT.C
if errorlevel 1 goto failed
bcc @MAKDLL.CFG -I.;%PHARLAP%\INC;%MBBS%\SRC;%MBBS% -nOBJ INFPLACE.C
if errorlevel 1 goto failed
bcc @MAKDLL.CFG -I.;%PHARLAP%\INC;%MBBS%\SRC;%MBBS% -nOBJ INFCOMP.C
if errorlevel 1 goto failed
bcc @MAKDLL.CFG -I.;%PHARLAP%\INC;%MBBS%\SRC;%MBBS% -nOBJ INFCOMB.C
if errorlevel 1 goto failed
bcc @MAKDLL.CFG -I.;%PHARLAP%\INC;%MBBS%\SRC;%MBBS% -nOBJ INFROUS.C
if errorlevel 1 goto failed
bcc @MAKDLL.CFG -I.;%PHARLAP%\INC;%MBBS%\SRC;%MBBS% -nOBJ INFDATA.C
if errorlevel 1 goto failed
bcc @MAKDLL.CFG -I.;%PHARLAP%\INC;%MBBS%\SRC;%MBBS% -nOBJ INFUT2.C
if errorlevel 1 goto failed
rem the import library of a kernel DLL, made from its DEF (the guide made GALIMP.LIB so, p. 22)
implib OBJ\GALIMP.LIB MAJORBBS.DEF
if errorlevel 1 goto failed
rem the import library of a kernel DLL, made from its DEF (the guide made GALIMP.LIB so, p. 22)
implib OBJ\MSGIMP.LIB GALMSG.DEF
if errorlevel 1 goto failed
rem the import library of a kernel DLL, made from its DEF (the guide made GALIMP.LIB so, p. 22)
implib OBJ\GSBLIMP.LIB GALGSBL.DEF
if errorlevel 1 goto failed
rem the link file names the objects in the original DLL's segment order
%MBBS%\SRC\XLTENV BUILD.LNK OBJ\TMPFIL.LNK
if errorlevel 1 goto failed
cd OBJ
tlink @TMPFIL.LNK
if errorlevel 1 goto failedlink
cd ..
echo ELWIC.DLL built.
goto end
:failedlink
cd ..
:failed
echo BUILD FAILED.
:end
