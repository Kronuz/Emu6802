@echo off
del mc6802.exe

rem call ow\setenv.bat
rem wcl386 -l=pmodew -ot mc6802 procesa dpmi

wpp386 -ot mc6802
wpp386 -ot procesa 
wpp386 -ot dpmi
echo --------
wlink @ow\pmode\pmodew.lnk system pmodew file mc6802,procesa,dpmi

rem wcl386 -lpmodew -ot mc6802 procesa dpmi
rem wcl386 mc6802 procesa dpmi

pmwsetup /B0 mc6802.exe
upx mc6802.exe
