@pushd "%~dp0"
@call "..\exportTools.bat" || goto end
@if exist "vulkan\logo.msk" del "vulkan\logo.msk"
"%MUTALISK_TOOLS%\ImportScene.exe" logo.fbx >logo.fbx.out
@if not exist "vulkan\logo.msk" (echo Export of %~dp0logo.fbx failed, see logo.fbx.out& verify bad 2>nul& goto end)
:end
@popd & exit /b %errorlevel%
