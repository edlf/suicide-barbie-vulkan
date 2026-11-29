@pushd "%~dp0"
@call "..\exportTools.bat" || goto end
@if exist "vulkan\telephone_s1.msk" del "vulkan\telephone_s1.msk"
"%MUTALISK_TOOLS%\ImportScene.exe" telephone_s1.fbx >telephone_s1.fbx.out
@if not exist "vulkan\telephone_s1.msk" (echo Export of %~dp0telephone_s1.fbx failed, see telephone_s1.fbx.out& verify bad 2>nul& goto end)
:end
@popd & exit /b %errorlevel%
