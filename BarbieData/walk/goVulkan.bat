@pushd "%~dp0"
@call "..\exportTools.bat" || goto end
@if exist "vulkan\walk.msk" del "vulkan\walk.msk"
"%MUTALISK_TOOLS%\ImportScene.exe" walk.fbx >walk.fbx.out
@if not exist "vulkan\walk.msk" (echo Export of %~dp0walk.fbx failed, see walk.fbx.out& verify bad 2>nul& goto end)
@if exist "vulkan\back.msk" del "vulkan\back.msk"
"%MUTALISK_TOOLS%\ImportScene.exe" back.fbx >back.fbx.out
@if not exist "vulkan\back.msk" (echo Export of %~dp0back.fbx failed, see back.fbx.out& verify bad 2>nul& goto end)
:end
@popd & exit /b %errorlevel%
