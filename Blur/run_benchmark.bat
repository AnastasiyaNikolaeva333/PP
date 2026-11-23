@echo off
setlocal enabledelayedexpansion

set IN=test2.bmp
set OUT=out_tmp.bmp
set R=15
set EXE=build\Release\Blur.exe

echo threads,radius,hw,ms > results.csv

for /L %%n in (1,1,16) do (
    echo N=%%n
    
    for /L %%i in (1,1,5) do (
        if exist %OUT% del %OUT%
        
        %EXE% %IN% %OUT% %%n %R% >> results.csv
    )
)

if exist %OUT% del %OUT%

echo Done. Results in results.csv
endlocal