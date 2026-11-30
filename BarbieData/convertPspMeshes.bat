@rem Replaces the exported meshes of the current scene folder by the more complete ones of the PSP release in its psp
@rem folder: the FBX files of some scenes are older than the models the release was made from.
@rem Called by the goVulkan.bat of those scenes after ImportScene.
@setlocal
@set failed=0
@for %%m in (psp\*.msh) do @"%MUTALISK_TOOLS%\ConvertPspMesh.exe" "%%m" "vulkan\%%~nxm" || set failed=1
@exit /b %failed%
