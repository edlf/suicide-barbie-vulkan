@pushd "%~dp0"
@call "..\exportTools.bat" || goto end
@if exist "vulkan\window.msk" del "vulkan\window.msk"
"%MUTALISK_TOOLS%\ImportScene.exe" window.fbx >window.fbx.out
@if not exist "vulkan\window.msk" (echo Export of %~dp0window.fbx failed, see window.fbx.out& verify bad 2>nul& goto end)
:end
@popd & exit /b %errorlevel%
