@pushd "%~dp0"
@call "..\..\exportTools.bat" || goto end
@if exist "vulkan\garlic1.msk" del "vulkan\garlic1.msk"
"%MUTALISK_TOOLS%\ImportScene.exe" garlic1.fbx >garlic1.fbx.out
@if not exist "vulkan\garlic1.msk" (echo Export of %~dp0garlic1.fbx failed, see garlic1.fbx.out& verify bad 2>nul& goto end)
:end
@popd & exit /b %errorlevel%
