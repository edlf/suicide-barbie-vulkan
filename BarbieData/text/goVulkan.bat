@pushd "%~dp0"
@call "..\exportTools.bat" || goto end
@if exist "vulkan\text.msk" del "vulkan\text.msk"
"%MUTALISK_TOOLS%\ImportScene.exe" text.fbx >text.fbx.out
@if not exist "vulkan\text.msk" (echo Export of %~dp0text.fbx failed, see text.fbx.out& verify bad 2>nul& goto end)
@if exist "vulkan\undertext.msk" del "vulkan\undertext.msk"
"%MUTALISK_TOOLS%\ImportScene.exe" undertext.fbx >undertext.fbx.out
@if not exist "vulkan\undertext.msk" (echo Export of %~dp0undertext.fbx failed, see undertext.fbx.out& verify bad 2>nul& goto end)
@if exist "vulkan\back.msk" del "vulkan\back.msk"
"%MUTALISK_TOOLS%\ImportScene.exe" back.fbx >back.fbx.out
@if not exist "vulkan\back.msk" (echo Export of %~dp0back.fbx failed, see back.fbx.out& verify bad 2>nul& goto end)
:end
@popd & exit /b %errorlevel%
