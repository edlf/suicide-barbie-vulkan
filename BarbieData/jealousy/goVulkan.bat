@pushd "%~dp0"
@call "..\exportTools.bat" || goto end
@if exist "vulkan\jealousy.msk" del "vulkan\jealousy.msk"
"%MUTALISK_TOOLS%\ImportScene.exe" jealousy.fbx >jealousy.fbx.out
@if not exist "vulkan\jealousy.msk" (echo Export of %~dp0jealousy.fbx failed, see jealousy.fbx.out& verify bad 2>nul& goto end)
:end
@popd & exit /b %errorlevel%
