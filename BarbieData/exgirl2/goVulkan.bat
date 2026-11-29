@pushd "%~dp0"
@call "..\exportTools.bat" || goto end
@if exist "vulkan\exgirl2.msk" del "vulkan\exgirl2.msk"
"%MUTALISK_TOOLS%\ImportScene.exe" exgirl2.fbx >exgirl2.fbx.out
@if not exist "vulkan\exgirl2.msk" (echo Export of %~dp0exgirl2.fbx failed, see exgirl2.fbx.out& verify bad 2>nul& goto end)
:end
@popd & exit /b %errorlevel%
