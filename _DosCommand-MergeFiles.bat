@echo off
del all.txt 2>nul
for /f "delims=" %%f in ('dir /b ^| findstr /v /b /i "Bk 00 Note _Dos"') do (
    type "%%f" >> all.txt
)
echo All files (except those starting with "Bk" or "Note") have been concatenated into all.txt.