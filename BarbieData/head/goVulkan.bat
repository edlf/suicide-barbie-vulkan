@pushd "%~dp0"
@call "..\exportTools.bat" || goto end
@if exist "vulkan\head.msk" del "vulkan\head.msk"
"%MUTALISK_TOOLS%\ImportScene.exe" head.fbx >head.fbx.out
@if not exist "vulkan\head.msk" (echo Export of %~dp0head.fbx failed, see head.fbx.out& verify bad 2>nul& goto end)
:end
@popd & exit /b %errorlevel%
