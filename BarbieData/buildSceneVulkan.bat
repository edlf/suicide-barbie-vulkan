@rem Exports one scene folder: buildSceneVulkan.bat <folder>, e.g. buildSceneVulkan.bat beer\beer1
@pushd "%~dp0%~1" || exit /b 1
@call "%~dp0%~1\goVulkan.bat"
@set "result=%errorlevel%"
@popd
@exit /b %result%
