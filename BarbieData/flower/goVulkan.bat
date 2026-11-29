@pushd "%~dp0"
@call "..\exportTools.bat" || goto end
@if exist "vulkan\flower.msk" del "vulkan\flower.msk"
"%MUTALISK_TOOLS%\ImportScene.exe" flower.fbx >flower.fbx.out
@if not exist "vulkan\flower.msk" (echo Export of %~dp0flower.fbx failed, see flower.fbx.out& verify bad 2>nul& goto end)
:end
@popd & exit /b %errorlevel%
