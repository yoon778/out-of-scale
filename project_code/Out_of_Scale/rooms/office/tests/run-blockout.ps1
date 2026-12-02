param(
    [switch]$Puzzles,
    [ValidateSet('Debug','Release')][string]$Configuration = 'Release',
    [string]$VisualStudioRoot = 'C:\Program Files\Microsoft Visual Studio\18\Community',
    [string]$OpenGLRoot = "$env:USERPROFILE/source/libs/OpenGL"
)
$ErrorActionPreference = 'Stop'
$repoRoot = (Resolve-Path "$PSScriptRoot/../../../../..").Path
$suite = if ($Puzzles) { "OfficePuzzleTests" } else { "OfficeBlockoutTests" }
$folder = if ($Puzzles) { "office-puzzles" } else { "office-blockout" }
$outputRoot = Join-Path $repoRoot "build/$folder/$Configuration"
$msbuild = Join-Path $VisualStudioRoot 'MSBuild/Current/Bin/MSBuild.exe'
$vcvars = Join-Path $VisualStudioRoot 'VC/Auxiliary/Build/vcvars64.bat'
New-Item -ItemType Directory -Force $outputRoot | Out-Null
Push-Location $repoRoot
try {
    $project = 'project_code/Out_of_Scale/Out_of_Scale.vcxproj'
    $properties = @("/p:Configuration=$Configuration", '/p:Platform=x64', '/p:PreferredToolArchitecture=x64',
                    "/p:OpenGLRoot=$OpenGLRoot", '/p:WholeProgramOptimization=false', '/nologo')
    & $msbuild $project /t:Build @properties /v:minimal *> "$outputRoot/build.log"
    if ($LASTEXITCODE -ne 0) { throw "Team build failed: $outputRoot/build.log" }
    $objectsRoot = (& $msbuild $project @properties -getProperty:IntDir | Select-Object -Last 1).Trim()
    if ($LASTEXITCODE -ne 0) { throw 'Could not locate team object files' }
    [xml]$projectXml=Get-Content -LiteralPath $project
    $sources=$projectXml.Project.ItemGroup.ClCompile | Where-Object { $_.Include -and $_.ExcludedFromBuild -ne 'true' }
    $objects = $sources | ForEach-Object { [IO.Path]::GetFileNameWithoutExtension($_.Include) } | Where-Object { $_ -notin @('main','Player','SchoolPreview') } | ForEach-Object {
        $object = Join-Path $objectsRoot "$_.obj"
        if (!(Test-Path -LiteralPath $object)) { throw "Missing object: $object" }
        '"' + $object + '"'
    }
    $source = Join-Path $PSScriptRoot "$suite.cpp"
    $executable = Join-Path $outputRoot "$suite.exe"
    $batch = Join-Path $outputRoot 'compile-run.cmd'
    $optimization = if ($Configuration -eq 'Debug') { '/Od /Zi' } else { '/O2 /DNDEBUG' }
    $command = @"
@echo off
call "$vcvars" >nul
cl /nologo /std:c++20 /EHsc /W4 /MD $optimization /utf-8 /DGLFW_INCLUDE_NONE /DNOMINMAX /I "$OpenGLRoot/include" /I "$OpenGLRoot/include/GL" "$source" /Fo:"$outputRoot/$suite.obj" /Fd:"$outputRoot/$suite.pdb" /Fe:"$executable" $($objects -join ' ') /link /LIBPATH:"$OpenGLRoot/lib/x64" glfw3.lib glew32.lib opengl32.lib user32.lib gdi32.lib gdiplus.lib shell32.lib
if errorlevel 1 exit /b 1
"$executable" "$outputRoot"
"@
    [IO.File]::WriteAllText($batch,$command,[Text.UTF8Encoding]::new($false))
    Copy-Item -LiteralPath "$OpenGLRoot/bin/x64/glew32.dll" -Destination $outputRoot
    New-Item -ItemType Directory -Force "$outputRoot/assets" | Out-Null
    Copy-Item -LiteralPath "$repoRoot/project_code/Out_of_Scale/rooms/school/assets/art-class-still-life-v2.png" -Destination "$outputRoot/assets"
    Copy-Item -LiteralPath "$repoRoot/project_code/Out_of_Scale/rooms/office/assets/sunset-coast.png","$repoRoot/project_code/Out_of_Scale/rooms/office/assets/mill-district-mural.png" -Destination "$outputRoot/assets"
    & cmd.exe /d /c $batch *> "$outputRoot/tests.log"
    $result=$LASTEXITCODE
    Get-Content "$outputRoot/tests.log"
    if ($result -ne 0) { throw "Office checks failed: $outputRoot/tests.log" }
} finally { Pop-Location }
