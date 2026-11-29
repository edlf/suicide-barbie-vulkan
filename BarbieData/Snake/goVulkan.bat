@pushd "%~dp0"
@call "..\exportTools.bat" || goto end
@if exist "vulkan\snake.msk" del "vulkan\snake.msk"
"%MUTALISK_TOOLS%\ImportScene.exe" snake.fbx >snake.fbx.out
@if not exist "vulkan\snake.msk" (echo Export of %~dp0snake.fbx failed, see snake.fbx.out& verify bad 2>nul& goto end)
:end
@popd & exit /b %errorlevel%
