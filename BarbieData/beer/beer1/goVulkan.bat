@pushd "%~dp0"
@call "..\..\exportTools.bat" || goto end
@if exist "vulkan\beer1.msk" del "vulkan\beer1.msk"
"%MUTALISK_TOOLS%\ImportScene.exe" beer1.fbx >beer1.fbx.out
@if not exist "vulkan\beer1.msk" (echo Export of %~dp0beer1.fbx failed, see beer1.fbx.out& verify bad 2>nul& goto end)
:end
@popd & exit /b %errorlevel%
