@pushd "%~dp0"
@call "..\exportTools.bat" || goto end
@if exist "vulkan\reload.msk" del "vulkan\reload.msk"
"%MUTALISK_TOOLS%\ImportScene.exe" reload.fbx >reload.fbx.out
@if not exist "vulkan\reload.msk" (echo Export of %~dp0reload.fbx failed, see reload.fbx.out& verify bad 2>nul& goto end)
:end
@popd & exit /b %errorlevel%
