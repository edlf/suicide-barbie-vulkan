@pushd "%~dp0"
@call "..\exportTools.bat" || goto end
@if exist "vulkan\gun.msk" del "vulkan\gun.msk"
"%MUTALISK_TOOLS%\ImportScene.exe" gun.fbx >gun.fbx.out
@if not exist "vulkan\gun.msk" (echo Export of %~dp0gun.fbx failed, see gun.fbx.out& verify bad 2>nul& goto end)
:end
@popd & exit /b %errorlevel%
