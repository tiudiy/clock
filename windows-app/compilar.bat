@echo off
rem Gera pronto\RelogioAvisos.exe com o compilador que ja vem no Windows 10 e 11 (.NET Framework 4.8).
setlocal
cd /d "%~dp0"
set FW=%WINDIR%\Microsoft.NET\Framework64\v4.0.30319
if not exist "%FW%\csc.exe" set FW=%WINDIR%\Microsoft.NET\Framework\v4.0.30319
if not exist "%FW%\csc.exe" (
  echo Nao achei o .NET Framework 4.8. Instale pelo site da Microsoft e tente de novo.
  pause
  exit /b 1
)
set WM=%WINDIR%\System32\WinMetadata
set REFS=
for %%D in (System.Runtime System.Runtime.InteropServices.WindowsRuntime System.Runtime.WindowsRuntime System.ObjectModel) do if exist "%FW%\%%D.dll" call set REFS=%%REFS%% /r:"%FW%\%%D.dll"
if not exist pronto mkdir pronto
"%FW%\csc.exe" /nologo /codepage:65001 /optimize+ /target:winexe /out:pronto\RelogioAvisos.exe /win32icon:icone.ico /win32manifest:app.manifest ^
 /r:System.dll /r:System.Core.dll /r:System.Drawing.dll /r:System.Windows.Forms.dll /r:System.Web.Extensions.dll /r:System.Xml.dll ^
 %REFS% ^
 /r:"%WM%\Windows.Foundation.winmd" /r:"%WM%\Windows.UI.winmd" /r:"%WM%\Windows.ApplicationModel.winmd" ^
 RelogioAvisos.cs
if errorlevel 1 (
  echo.
  echo A compilacao falhou. Copie a mensagem acima e abra uma issue no GitHub.
  pause
  exit /b 1
)
echo.
echo Pronto: %CD%\pronto\RelogioAvisos.exe
pause
