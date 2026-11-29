@pushd "%~dp0"
@call "..\..\exportTools.bat" || goto end
@if exist "vulkan\beer2.msk" del "vulkan\beer2.msk"
"%MUTALISK_TOOLS%\ImportScene.exe" beer2.fbx >beer2.fbx.out
@if not exist "vulkan\beer2.msk" (echo Export of %~dp0beer2.fbx failed, see beer2.fbx.out& verify bad 2>nul& goto end)
:end
@popd & exit /b %errorlevel%
