@pushd "%~dp0"
@call "..\exportTools.bat" || goto end
@if exist "vulkan\bull2.msk" del "vulkan\bull2.msk"
"%MUTALISK_TOOLS%\ImportScene.exe" bull2.fbx >bull2.fbx.out
@if not exist "vulkan\bull2.msk" (echo Export of %~dp0bull2.fbx failed, see bull2.fbx.out& verify bad 2>nul& goto end)
@call "..\convertPspMeshes.bat" || (echo Converting the PSP meshes of %~dp0 failed& goto end)
:end
@popd & exit /b %errorlevel%
