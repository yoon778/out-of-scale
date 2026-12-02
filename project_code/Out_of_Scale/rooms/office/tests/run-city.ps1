param(
    [string]$VisualStudioRoot = 'C:\Program Files\Microsoft Visual Studio\18\Community',
    [string]$OpenGLRoot = "$env:USERPROFILE/source/libs/OpenGL"
)
$ErrorActionPreference='Stop'
$repoRoot=(Resolve-Path "$PSScriptRoot/../../../../..").Path
$outputRoot=Join-Path $repoRoot 'build/office-city'
New-Item -ItemType Directory -Force "$outputRoot/assets" | Out-Null
$vcvars=Join-Path $VisualStudioRoot 'VC/Auxiliary/Build/vcvars64.bat'
$batch=Join-Path $outputRoot 'compile-run.cmd'
$command=@"
@echo off
call "$vcvars" >nul
cl /nologo /std:c++20 /EHsc /W4 /MD /O2 /utf-8 /DGLFW_INCLUDE_NONE /DNOMINMAX /I "$OpenGLRoot/include" /I "$OpenGLRoot/include/GL" project_code\Out_of_Scale\rooms\office\tests\OfficeTrafficTests.cpp project_code\Out_of_Scale\rooms\shared\BoxRenderer.cpp project_code\Out_of_Scale\rooms\school\SchoolRenderer.cpp /Fo:"$outputRoot/" /Fe:"$outputRoot/OfficeTrafficTests.exe" /link /LIBPATH:"$OpenGLRoot/lib/x64" glfw3.lib glew32.lib opengl32.lib user32.lib gdi32.lib gdiplus.lib shell32.lib
if errorlevel 1 exit /b 1
"$outputRoot/OfficeTrafficTests.exe" "$outputRoot"
"@
[IO.File]::WriteAllText($batch,$command,[Text.UTF8Encoding]::new($false))
Copy-Item -LiteralPath "$OpenGLRoot/bin/x64/glew32.dll" -Destination $outputRoot
Copy-Item -LiteralPath "$repoRoot/project_code/Out_of_Scale/rooms/school/assets/art-class-still-life-v2.png" -Destination "$outputRoot/assets"
Copy-Item -LiteralPath "$repoRoot/project_code/Out_of_Scale/rooms/office/assets/sunset-coast.png","$repoRoot/project_code/Out_of_Scale/rooms/office/assets/mill-district-mural.png" -Destination "$outputRoot/assets"
Push-Location $repoRoot
try {
    & cmd.exe /d /c $batch *> "$outputRoot/tests.log"
    $result=$LASTEXITCODE
    Get-Content "$outputRoot/tests.log"
    if($result -ne 0){throw "City puzzle checks failed: $outputRoot/tests.log"}
} finally {Pop-Location}
