@pushd "%~dp0"
@call "..\exportTools.bat" || goto end
@if exist "vulkan\telephone_trans.msk" del "vulkan\telephone_trans.msk"
"%MUTALISK_TOOLS%\ImportScene.exe" telephone_trans.fbx >telephone_trans.fbx.out
@if not exist "vulkan\telephone_trans.msk" (echo Export of %~dp0telephone_trans.fbx failed, see telephone_trans.fbx.out& verify bad 2>nul& goto end)
:end
@popd & exit /b %errorlevel%
