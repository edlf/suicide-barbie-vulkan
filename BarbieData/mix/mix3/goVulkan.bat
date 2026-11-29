@pushd "%~dp0"
@call "..\..\exportTools.bat" || goto end
@if exist "vulkan\mix3.msk" del "vulkan\mix3.msk"
"%MUTALISK_TOOLS%\ImportScene.exe" mix3.fbx >mix3.fbx.out
@if not exist "vulkan\mix3.msk" (echo Export of %~dp0mix3.fbx failed, see mix3.fbx.out& verify bad 2>nul& goto end)
:end
@popd & exit /b %errorlevel%
