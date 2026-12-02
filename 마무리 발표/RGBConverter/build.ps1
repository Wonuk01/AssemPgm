$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
Set-Location -LiteralPath $PSScriptRoot
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path -LiteralPath $vswhere)) { throw 'Visual Studio C++ build tools are required for rebuilding.' }
$vsPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vsPath) { throw 'Install the Visual Studio Desktop development with C++ workload.' }
$version = (Get-Content -LiteralPath (Join-Path $vsPath 'VC\Auxiliary\Build\Microsoft.VCToolsVersion.default.txt')).Trim()
$bin = Join-Path $vsPath "VC\Tools\MSVC\$version\bin\Hostx64\x86"
New-Item -ItemType Directory -Path 'build' -Force | Out-Null
# Import Windows' built-in DLLs. No external image library is distributed.
$groups = [ordered]@{
    kernel32 = @(
        @{ Name='ExitProcess'; Bytes=4 }
        @{ Name='GetStdHandle'; Bytes=4 }
        @{ Name='WriteFile'; Bytes=20 }
        @{ Name='CreateFileA'; Bytes=28 }
        @{ Name='CloseHandle'; Bytes=4 }
        @{ Name='VirtualAlloc'; Bytes=16 }
        @{ Name='VirtualFree'; Bytes=12 }
        @{ Name='GetCommandLineW'; Bytes=0 }
        @{ Name='GetFullPathNameW'; Bytes=16 }
        @{ Name='GetModuleFileNameW'; Bytes=12 }
        @{ Name='SetCurrentDirectoryW'; Bytes=4 }
        @{ Name='LocalFree'; Bytes=4 }
        @{ Name='lstrcmpW'; Bytes=8 }
        @{ Name='lstrcpyA'; Bytes=8 }
        @{ Name='lstrcatA'; Bytes=8 }
        @{ Name='CreateDirectoryA'; Bytes=8 }
        @{ Name='GetTempFileNameA'; Bytes=16 }
        @{ Name='DeleteFileA'; Bytes=4 }
        @{ Name='CopyFileA'; Bytes=12 }
    )
    shell32 = @(
        @{ Name='CommandLineToArgvW'; Bytes=8 }
        @{ Name='ShellExecuteA'; Bytes=24 }
    )
    comdlg32 = @(
        @{ Name='GetOpenFileNameW'; Bytes=4 }
    )
    user32 = @(
        @{ Name='MessageBoxA'; Bytes=16 }
    )
    gdiplus = @(
        @{ Name='GdiplusStartup'; Bytes=12 }
        @{ Name='GdiplusShutdown'; Bytes=4 }
        @{ Name='GdipCreateBitmapFromFile'; Bytes=8 }
        @{ Name='GdipGetImageWidth'; Bytes=8 }
        @{ Name='GdipGetImageHeight'; Bytes=8 }
        @{ Name='GdipCreateBitmapFromScan0'; Bytes=24 }
        @{ Name='GdipGetImageGraphicsContext'; Bytes=8 }
        @{ Name='GdipGraphicsClear'; Bytes=8 }
        @{ Name='GdipDrawImageRectI'; Bytes=24 }
        @{ Name='GdipBitmapLockBits'; Bytes=20 }
        @{ Name='GdipBitmapUnlockBits'; Bytes=8 }
        @{ Name='GdipDeleteGraphics'; Bytes=4 }
        @{ Name='GdipDisposeImage'; Bytes=4 }
        @{ Name='GdipGetPropertyItemSize'; Bytes=12 }
        @{ Name='GdipGetPropertyItem'; Bytes=16 }
        @{ Name='GdipImageRotateFlip'; Bytes=8 }
        @{ Name='GdipImageGetFrameDimensionsCount'; Bytes=8 }
        @{ Name='GdipImageGetFrameDimensionsList'; Bytes=12 }
        @{ Name='GdipImageSelectActiveFrame'; Bytes=12 }
    )
}
$imports = @()
$aliases = @()
foreach ($group in $groups.GetEnumerator()) {
    $moduleName = $group.Key
    $definition = "build\$moduleName.def"
    $library = "build\$moduleName.lib"
    @("LIBRARY $moduleName.dll", 'EXPORTS') + @($group.Value | ForEach-Object { $_.Name }) | Set-Content -LiteralPath $definition -Encoding ascii
    & (Join-Path $bin 'lib.exe') /nologo /machine:x86 "/def:$definition" "/out:$library"
    if ($LASTEXITCODE -ne 0) { throw "Import library failed: $moduleName" }
    $imports += $library
    $aliases += @($group.Value | ForEach-Object { '/alternatename:_{0}@{1}=_{0}' -f $_.Name,$_.Bytes })
}
& (Join-Path $bin 'ml.exe') /nologo /c /coff /Fobuild\ImageConverter.obj ImageConverter.asm
if ($LASTEXITCODE -ne 0) { throw 'MASM assembly failed.' }
& (Join-Path $bin 'link.exe') /nologo /subsystem:console /machine:x86 /safeseh:no @aliases /out:ImageConverter.exe build\ImageConverter.obj @imports
if ($LASTEXITCODE -ne 0) { throw 'Link failed.' }
Write-Host 'Built ImageConverter.exe (32-bit MASM with native Windows image decoding).'

