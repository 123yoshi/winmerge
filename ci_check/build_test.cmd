@echo off
cd /d "%~dp0.."
set CFG=%1
if "%CFG%" == "" set CFG=Test
call DownloadDeps.cmd > ci_check\deps.log 2>&1
call SetVersion.cmd
cscript /nologo ExpandEnvironmenStrings.js Version.in > Version.h
for /f "usebackq tokens=*" %%i in (`"%programfiles(x86)%\microsoft visual studio\installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "InstallDir=%%i"
call "%InstallDir%\Common7\Tools\vsdevcmd.bat"
msbuild WinMerge.sln /t:Merge /p:Configuration=%CFG% /p:Platform=x64 /m /v:m /clp:ErrorsOnly;Summary
exit /b %errorlevel%
