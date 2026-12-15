@echo off
rem Runs post_build_steps.py with the engine's bundled Python interpreter (Windows hosts).
rem Takes the same arguments as post_build_steps.py and passes them through unchanged:
rem
rem Usage: post_build_steps.bat <TargetPlatform> <TargetName> <TargetType> <TargetConfiguration> <ProjectFile> <PluginDir> <EngineDir>

setlocal

set "ENGINE_DIR=%~7"
set "PYTHON="
set "PYTHON_EXE="

rem UE 5.9+ keeps Python in a versioned folder and ships a helper that resolves it
set "PYTHON_VERSIONS_SCRIPT=%ENGINE_DIR%\Source\ThirdParty\Python3\PythonVersions.bat"
if exist "%PYTHON_VERSIONS_SCRIPT%" call "%PYTHON_VERSIONS_SCRIPT%" Win64
if defined PYTHON_EXE if exist "%PYTHON_EXE%" set "PYTHON=%PYTHON_EXE%"

rem Older engines keep Python in an unversioned folder
if not defined PYTHON set "PYTHON=%ENGINE_DIR%\Binaries\ThirdParty\Python3\Win64\python.exe"

if not exist "%PYTHON%" (
	echo Sentry: Couldn't find the engine's bundled Python interpreter ^(tried %PYTHON%^) 1>&2
	exit /B 1
)

"%PYTHON%" "%~dp0post_build_steps.py" %*
exit /B %ERRORLEVEL%
