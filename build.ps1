param(
 [string]$Qt = "$env:TEMP\rocket-qt\6.10.2\msvc2022_64",
 [string]$Torch = "$env:APPDATA\Python\Python312\site-packages\torch",
 [switch]$Package
)
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$vs) {throw 'Install Visual Studio C++ desktop tools first'}
$env:QTDIR=$Qt
$env:TORCHROOT=$Torch
$env:PATH="$Qt\bin;$Torch\lib;$env:PATH"
& "$vs\Common7\Tools\Launch-VsDevShell.ps1" -Arch amd64 -HostArch amd64 -SkipAutomaticLocation
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_PREFIX_PATH=$Qt" "-DTORCH_DIR=$Torch"
if ($LASTEXITCODE) {throw 'Configuration failed'}
cmake --build build --parallel 4
if ($LASTEXITCODE) {throw 'Build failed'}
if ($Package) {
 $out=New-Item -ItemType Directory -Path "dist\Orbit" -Force
 Copy-Item build\Orbit.exe $out
 Copy-Item "$Qt\plugins\platforms\qoffscreen.dll" (New-Item -ItemType Directory -Force "$out\platforms")
 & "$Qt\bin\windeployqt.exe" --release --no-translations --no-compiler-runtime --qmldir ui "$out\Orbit.exe"
 if ($LASTEXITCODE) {throw 'Deployment failed'}
 foreach($dll in 'c10','torch','torch_cpu','libiomp5md','uv') { Copy-Item "$Torch\lib\$dll.dll" $out }
 $crt=Get-ChildItem "$env:VCToolsRedistDir\x64" -Directory -Filter 'Microsoft.VC*.CRT' | Select-Object -First 1
 if (!$crt) {throw 'No Visual C++ redist'}
 Copy-Item "$crt\*.dll" $out
 Copy-Item -Path notices -Destination $out -Recurse -Force
 $metadata = Get-ChildItem -Path (Split-Path $Torch) -Directory -Filter 'torch-*.dist-info' | Select-Object -First 1
 if($metadata){
    foreach ($doc in 'LICENSE','NOTICE') { Copy-Item "$metadata\$doc" "$out\notices\PyTorch-$doc.txt" }
 } else {
    foreach ($doc in 'LICENSE','NOTICE') { if(Test-Path "$Torch\$doc"){Copy-Item "$Torch\$doc" "$out\notices\PyTorch-$doc.txt"} }
 }
 Copy-Item README.md "$out\START-HERE.md"
 $notes=New-Item -ItemType Directory -Force "$out\docs\Orbit"
 Copy-Item -LiteralPath "docs\Orbit\what-do-neural-networks-learn.md" -Destination $notes
 $samples=New-Item -ItemType Directory -Force "$out\examples"
 Copy-Item -LiteralPath "examples\Gravity-Switch-37.orbit","examples\Gravity-Switch-17.orbit","examples\Gravity-Range-7.orbit" -Destination $samples
 Set-Content -Encoding ascii "$out\qt.conf" -Value '[Paths]','Prefix=.', 'Plugins=.', 'QmlImports=qml'

}
