@pushd "%~dp0"
@call "..\..\exportTools.bat" || goto end
@if exist "vulkan\garlic2.msk" del "vulkan\garlic2.msk"
"%MUTALISK_TOOLS%\ImportScene.exe" garlic2.fbx >garlic2.fbx.out
@if not exist "vulkan\garlic2.msk" (echo Export of %~dp0garlic2.fbx failed, see garlic2.fbx.out& verify bad 2>nul& goto end)
:end
@popd & exit /b %errorlevel%
