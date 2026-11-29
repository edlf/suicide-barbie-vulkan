@pushd "%~dp0"
@call "..\exportTools.bat" || goto end
@if exist "vulkan\telephone_s2.msk" del "vulkan\telephone_s2.msk"
"%MUTALISK_TOOLS%\ImportScene.exe" telephone_s2.fbx >telephone_s2.fbx.out
@if not exist "vulkan\telephone_s2.msk" (echo Export of %~dp0telephone_s2.fbx failed, see telephone_s2.fbx.out& verify bad 2>nul& goto end)
:end
@popd & exit /b %errorlevel%
