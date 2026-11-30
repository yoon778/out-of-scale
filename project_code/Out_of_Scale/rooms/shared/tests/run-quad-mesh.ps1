param(
    [string]$VisualStudioRoot = 'C:\Program Files\Microsoft Visual Studio\18\Community',
    [string]$OpenGLRoot = "$env:USERPROFILE/source/libs/OpenGL"
)
$ErrorActionPreference='Stop'
$repoRoot=(Resolve-Path "$PSScriptRoot/../../../../..").Path
$outputRoot=Join-Path $repoRoot 'build/quad-mesh'
New-Item -ItemType Directory -Force $outputRoot | Out-Null
$vcvars=Join-Path $VisualStudioRoot 'VC/Auxiliary/Build/vcvars64.bat'
$batch=Join-Path $outputRoot 'check.cmd'
$command=@"
@echo off
call "$vcvars" >nul
cl /nologo /std:c++20 /EHsc /W4 /MD /O2 /utf-8 /DGLFW_INCLUDE_NONE /DNOMINMAX /I "$OpenGLRoot/include" /I "$OpenGLRoot/include/GL" project_code/Out_of_Scale/rooms/shared/tests/QuadMeshTests.cpp /Fo:"$outputRoot/QuadMeshTests.obj" /Fe:"$outputRoot/QuadMeshTests.exe"
if errorlevel 1 exit /b 1
"$outputRoot/QuadMeshTests.exe" "$outputRoot"
if errorlevel 1 exit /b 1
cl /nologo /std:c++20 /EHsc /W4 /MD /O2 /utf-8 /DGLFW_INCLUDE_NONE /DNOMINMAX /I "$OpenGLRoot/include" /I "$OpenGLRoot/include/GL" project_code/Out_of_Scale/rooms/shared/tests/QuadRenderTests.cpp project_code/Out_of_Scale/rooms/school/SchoolRenderer.cpp /Fo:"$outputRoot/" /Fe:"$outputRoot/QuadRenderTests.exe" /link /LIBPATH:"$OpenGLRoot/lib/x64" glfw3.lib glew32.lib opengl32.lib user32.lib gdi32.lib gdiplus.lib shell32.lib
if errorlevel 1 exit /b 1
"$outputRoot/QuadRenderTests.exe" "$outputRoot"
"@
[IO.File]::WriteAllText($batch,$command,[Text.UTF8Encoding]::new($false))
Copy-Item -LiteralPath "$OpenGLRoot/bin/x64/glew32.dll" -Destination $outputRoot
Push-Location $repoRoot
try {
    & cmd.exe /d /c $batch *> "$outputRoot/check.log"
    $result=$LASTEXITCODE
    Get-Content "$outputRoot/check.log"
    if($result -ne 0){throw "Quad checks failed: $outputRoot/check.log"}
} finally {Pop-Location}
