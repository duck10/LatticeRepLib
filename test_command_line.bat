@echo off
rem test_command_line.bat -- checks the programs converted in Dec 2026
rem (self-tests, command-line controls, and the web page's command forms).
rem Put this file in x64\Release (next to the .exe files) and run it there:
rem     cd C:\Users\lca\Source\Repos\duck10\LatticeRepLib\x64\Release
rem     test_command_line.bat
rem Each check prints PASS or FAIL; the total is at the end. The output of
rem each run is kept in the folder test_out, for looking at a failure.

setlocal
pushd "%~dp0x64\Release"
set OUT=test_out
if not exist %OUT% mkdir %OUT%
set /a NPASS=0
set /a NFAIL=0

echo.
echo ===== 1. Self-tests (TEST) =====
for %%P in (CmdSort CmdGen CmdPath CmdPerturb CmdScale CmdToS6L CmdP3Asym MultiMetricDists CmdS6Refl CmdNiggli CmdToU CmdToDC CmdToD13) do (
   (echo test& echo end) | %%P > %OUT%\selftest_%%P.txt 2>&1
   call :expect selftest_%%P "TESTS PASSED" "%%P TEST"
)
RandPL TEST > %OUT%\selftest_RandPL.txt 2>&1
call :expect selftest_RandPL "TESTS PASSED" "RandPL TEST"

echo.
echo ===== 2. Positional command-line controls =====

(echo end) | CmdGen 2 O3 > %OUT%\gen1.txt 2>&1
call :count gen1 "Delone# = O3" 2 "CmdGen 2 O3 gives 2 O3 cells"

(echo end) | CmdGen 1 mP > %OUT%\gen2.txt 2>&1
call :expect gen2 "IT# = 33" "CmdGen 1 mP gives the mP types case kept"

(echo end) | CmdGen COUNT=1 TYPE C3 > %OUT%\gen3.txt 2>&1
call :count gen3 "Delone# = C3" 1 "CmdGen COUNT=1 TYPE C3 keyword form"

(echo P 10 11 12 80 85 95& echo F 10 10 10 90 90 90& echo end) | CmdPath 5 > %OUT%\path1.txt 2>&1
call :expect path1 "point 5" "CmdPath 5 makes 5-point segments"
call :expectnot path1 "point 6" "CmdPath 5 makes no 6th point"

(echo LENGTH 3& echo P 10 11 12 80 85 95& echo F 10 10 10 90 90 90& echo end) | CmdPath 20 > %OUT%\path2.txt 2>&1
call :expectnot path2 "point 4" "LENGTH 3 in the input overrides CmdPath 20"

(echo P 10 11 12 80 85 95& echo end) | CmdPerturb 3 0.5 > %OUT%\pert1.txt 2>&1
call :expect pert1 "number of cells to produce =  3" "CmdPerturb 3 0.5 sets COUNT 3"
call :expect pert1 "orthogonal perturbation of  0.5" "CmdPerturb 3 0.5 sets DELTA 0.5"

(echo P 10 11 12 80 85 95& echo F 12 12 12 90 90 90& echo end) | CmdScale V > %OUT%\scale1.txt 2>&1
call :expect scale1 "scaled by volume" "CmdScale V scales by volume"

(echo P 10 11 12 80 85 95& echo F 12 12 12 90 90 90& echo end) | CmdScale > %OUT%\scale2.txt 2>&1
call :expect scale2 "scaled in S6" "CmdScale no argument scales in S6"

(echo P 10 11 12 80 85 95& echo end) | CmdToS6L RI > %OUT%\s6l1.txt 2>&1
call :expectbegin s6l1 "RI " "CmdToS6L RI writes RI"
call :expectnotbegin s6l1 "SL " "CmdToS6L RI writes no SL"

(echo P 10 11 12 80 85 95& echo end) | CmdToS6L S6L > %OUT%\s6l2.txt 2>&1
call :expectbegin s6l2 "SL " "CmdToS6L S6L writes SL"
call :expectnotbegin s6l2 "RI " "CmdToS6L S6L writes no RI"

(echo P 10 11 12 80 85 95& echo end) | CmdP3Asym 1 0 1 > %OUT%\p3a1.txt 2>&1
call :expect p3a1 "80.000    85.000    95.000" "CmdP3Asym 1 0 1 returns the input cell"

RandPL 3 > %OUT%\randpl1.txt 2>&1
call :countbegin randpl1 "P " 3 "RandPL 3 tries 3 cells"

(echo P 10 11 12 80 85 95& echo end) | MultiMetricDists Y > %OUT%\mmd1.txt 2>&1
call :expect mmd1 "command line: MAXIMA Y" "MultiMetricDists Y sets MAXIMA"

(echo P 10 11 12 80 85 95& echo end) | CmdS6Refl 0.01 > %OUT%\refl1.txt 2>&1
call :expect refl1 "command line: DELTA 0.01" "CmdS6Refl 0.01 sets DELTA"

(echo P 10 11 12 80 85 95& echo end) | CmdSort c3 > %OUT%\sort1.txt 2>&1
call :expect sort1 "sort selected = C3" "CmdSort c3 sets SORT"

echo.
echo ===== 3. A web-page pipeline =====
(echo end) | CmdGen 1 44 C1 T2 C3 H4 C5 | CmdPath 20 | CmdNiggli > %OUT%\pipe1.txt 2>&1
call :count pipe1 "G6 " 100 "CmdGen 1 44 C1 T2 C3 H4 C5 then CmdPath 20 then CmdNiggli gives 5 segments x 20 cells"

echo.
echo ===== 4. Every program takes controls on the command line =====
for %%P in (CheckInput CmdCmplx CmdDelone CmdDists CmdInverse CmdPrim CmdToB4 CmdToC3 CmdToCell CmdToG6 CmdToP3 CmdToRI CmdToS6 CmdToV7 CmdVolume) do (
   (echo P 10 11 12 80 85 95& echo end) | %%P SHOW > %OUT%\show_%%P.txt 2>&1
   call :expect show_%%P "command line: SHOW" "%%P SHOW"
)

echo.
echo ===== %NPASS% passed, %NFAIL% failed =====
popd
endlocal
goto :eof

rem ---------------------------------------------------------------------
rem :expect name "text" "description"   -- the output contains the text
:expect
findstr /c:%2 "%OUT%\%~1.txt" >nul
if errorlevel 1 (call :fail %3) else (call :pass %3)
goto :eof

rem :expectnot name "text" "description"   -- the output does not contain it
:expectnot
findstr /c:%2 "%OUT%\%~1.txt" >nul
if errorlevel 1 (call :pass %3) else (call :fail %3)
goto :eof

rem :expectbegin name "text" "description"   -- some line begins with the text
:expectbegin
findstr /b /c:%2 "%OUT%\%~1.txt" >nul
if errorlevel 1 (call :fail %3) else (call :pass %3)
goto :eof

rem :expectnotbegin name "text" "description"   -- no line begins with it
:expectnotbegin
findstr /b /c:%2 "%OUT%\%~1.txt" >nul
if errorlevel 1 (call :pass %3) else (call :fail %3)
goto :eof

rem :count name "text" n "description"   -- exactly n lines contain the text
:count
set N=0
for /f %%n in ('findstr /c:%2 "%OUT%\%~1.txt" ^| find /c /v ""') do set N=%%n
if "%N%"=="%~3" (call :pass %4) else (call :fail "%~4 -- found %N% lines, expected %~3")
goto :eof

rem :countbegin name "text" n "description"   -- at most n lines begin with the text
:countbegin
set N=0
for /f %%n in ('findstr /b /c:%2 "%OUT%\%~1.txt" ^| find /c /v ""') do set N=%%n
if %N% GTR 0 if %N% LEQ %~3 (call :pass %4 & goto :eof)
call :fail "%~4 -- found %N% lines, expected 1 to %~3"
goto :eof

:pass
echo PASS  %~1
set /a NPASS+=1
goto :eof

:fail
echo FAIL  %~1
set /a NFAIL+=1
goto :eof
