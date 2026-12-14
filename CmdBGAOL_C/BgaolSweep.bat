@echo off
rem ========================================================================
rem BgaolSweep.bat -- run CmdBGAOL_C on one cell for every combination of
rem the search constants listed below, and collect the results.
rem
rem How to use:
rem   1. Put this file in the folder with CmdBGAOL_C.exe (for example
rem      x64\Release), or set PROGRAM below to its full path.
rem   2. Edit the lists below. Each list is values separated by spaces.
rem      A list with one value holds that constant fixed.
rem   3. Double-click this file, or run BgaolSweep from a command window.
rem
rem Output (written in this folder, replaced on each run):
rem   sweep_summary.txt  for each combination: the constants, the time,
rem                      the number of candidates (NV IN MKREFL), and
rem                      the final list
rem   sweep_full.txt     the complete program output of every combination
rem
rem The number of runs is the product of the list lengths, so keep most
rem lists to one value. A run with the Fortran values (DMINCAP 0.05,
rem NVMAX 20000) of a cell like 3BNJ takes 10 to 20 seconds.
rem ========================================================================

rem ---- the program, the cell, and its errors -----------------------------
set "PROGRAM=CmdBGAOL_C.exe"
set "CELL=I 119.353 119.47 184.789 89.76 89.9 90.22"
set "SIGMAS=0.2 0.2 0.2 0.3 0.3 0.3"

rem ---- the search constants (Fortran values in parentheses) --------------
set "DMINCAP_LIST=0.05 0.5 5 50"
rem (0.05)
set "DMINFRACTION_LIST=0.1"
rem (0.1)
set "NVMAX_LIST=20000"
rem (20000)
set "RADIUSGROWTH_LIST=1.85"
rem (1.85)
set "ERRORSHRINK_LIST=1.414"
rem (1.414)
set "GENERATIONS_LIST=10"
rem (10)
set "SEEDLIMIT_LIST=10"
rem (10)
set "KEEPGENERATION_LIST=off"
rem (off) -- on: a re-reduced image keeps its generation in the walk

rem ---- output files -------------------------------------------------------
set "SUMMARY=sweep_summary.txt"
set "FULL=sweep_full.txt"
set "INPUT=sweep_input.tmp"
set "RUNOUT=sweep_run.tmp"

if not exist "%PROGRAM%" (
   echo Cannot find %PROGRAM% -- put this file next to it or set PROGRAM.
   pause
   exit /b 1
)

rem The redirection comes first: a digit just before ">" (as in "0.3>")
rem would be read as a handle number.
> "%SUMMARY%" echo BGAOL search-constant sweep
>> "%SUMMARY%" echo cell   %CELL%
>> "%SUMMARY%" echo errors %SIGMAS%
>> "%SUMMARY%" echo.
> "%FULL%" echo BGAOL search-constant sweep

set /a RUNCOUNT=0
for %%a in (%DMINCAP_LIST%) do (
 for %%b in (%DMINFRACTION_LIST%) do (
  for %%c in (%NVMAX_LIST%) do (
   for %%d in (%RADIUSGROWTH_LIST%) do (
    for %%e in (%ERRORSHRINK_LIST%) do (
     for %%f in (%GENERATIONS_LIST%) do (
      for %%g in (%SEEDLIMIT_LIST%) do (
       for %%p in (%KEEPGENERATION_LIST%) do (
        call :RunOne %%a %%b %%c %%d %%e %%f %%g %%p
       )
      )
     )
    )
   )
  )
 )
)

del "%INPUT%" "%RUNOUT%" 2>nul
echo.
echo Done: %RUNCOUNT% runs. Results are in %SUMMARY% and %FULL%.
pause
exit /b 0


rem ------------------------------------------------------------------------
rem RunOne dmincap dminfraction nvmax radiusgrowth errorshrink generations seedlimit keepgeneration
rem ------------------------------------------------------------------------
:RunOne
set /a RUNCOUNT+=1
set "CONSTANTS=DMINCAP %1  DMINFRACTION %2  NVMAX %3  RADIUSGROWTH %4  ERRORSHRINK %5  GENERATIONS %6  SEEDLIMIT %7  KEEPGENERATION %8"
echo Run %RUNCOUNT%: %CONSTANTS%

(
   echo COMPACT
   echo SIGMAS %SIGMAS%
   echo DMINCAP %1
   echo DMINFRACTION %2
   echo NVMAX %3
   echo RADIUSGROWTH %4
   echo ERRORSHRINK %5
   echo GENERATIONS %6
   echo SEEDLIMIT %7
   echo KEEPGENERATION %8
   echo %CELL%
   echo END
) > "%INPUT%"

set "T0=%TIME%"
"%PROGRAM%" < "%INPUT%" > "%RUNOUT%" 2>&1
set "T1=%TIME%"
call :Centiseconds "%T0%" CS0
call :Centiseconds "%T1%" CS1
set /a ELAPSED=CS1-CS0
if %ELAPSED% lss 0 set /a ELAPSED+=8640000
set /a SECONDS=ELAPSED/100
set /a HUNDREDTHS=ELAPSED%%100
if %HUNDREDTHS% lss 10 set "HUNDREDTHS=0%HUNDREDTHS%"

>> "%SUMMARY%" echo ------------------------------------------------------------------------
>> "%SUMMARY%" echo Run %RUNCOUNT%: %CONSTANTS%
>> "%SUMMARY%" echo time %SECONDS%.%HUNDREDTHS% s
rem Any warning (an unrecognized or rejected control), the constants the
rem program says it used, and the DMIN it used, show whether the controls
rem were really applied
findstr /C:"Warning" /C:"<-- changed" /C:"DMIN IN MKGOAL" /C:"NV IN MKREFL" "%RUNOUT%" >> "%SUMMARY%"
findstr /C:"Dist =" "%RUNOUT%" >> "%SUMMARY%"

>> "%FULL%" echo ========================================================================
>> "%FULL%" echo Run %RUNCOUNT%: %CONSTANTS%   time %SECONDS%.%HUNDREDTHS% s
type "%RUNOUT%" >> "%FULL%"
exit /b 0


rem ------------------------------------------------------------------------
rem Centiseconds "hh:mm:ss.cc" variable -- the time of day in hundredths of
rem a second. A leading blank in the hour is made a 0; "." or "," may
rem separate the hundredths. "100" is put before each field and the
rem remainder by 100 taken, so that "08" and "9" both read correctly.
rem ------------------------------------------------------------------------
:Centiseconds
set "TT=%~1"
set "TT=%TT: =0%"
for /f "tokens=1-4 delims=:.," %%h in ("%TT%") do (
   set /a "%2=((100%%h %% 100)*3600 + (100%%i %% 100)*60 + (100%%j %% 100))*100 + (100%%k %% 100)"
)
exit /b 0
