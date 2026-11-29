@pushd "%~dp0"
@call "..\exportTools.bat" || goto end
@if exist "vulkan\weapon3.msk" del "vulkan\weapon3.msk"
"%MUTALISK_TOOLS%\ImportScene.exe" weapon3.fbx >weapon3.fbx.out
@if not exist "vulkan\weapon3.msk" (echo Export of %~dp0weapon3.fbx failed, see weapon3.fbx.out& verify bad 2>nul& goto end)
:end
@popd & exit /b %errorlevel%
