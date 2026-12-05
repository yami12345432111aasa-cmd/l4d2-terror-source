@echo off
pushd %1
if exist %2.phzlog goto skipit
studiomdl.exe -onlyphz -physlog %2 > %2.tempphzlog
move %2.tempphzlog %2.phzlog
goto finished
:skipit
echo Skipping %1 %2
:finished
popd
