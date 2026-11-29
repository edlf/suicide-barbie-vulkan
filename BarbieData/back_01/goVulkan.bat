@pushd "%~dp0"
@call "..\exportTools.bat" || goto end
@if exist "vulkan\back_01.msk" del "vulkan\back_01.msk"
"%MUTALISK_TOOLS%\ImportScene.exe" back_01.fbx >back_01.fbx.out
@if not exist "vulkan\back_01.msk" (echo Export of %~dp0back_01.fbx failed, see back_01.fbx.out& verify bad 2>nul& goto end)
:end
@popd & exit /b %errorlevel%
