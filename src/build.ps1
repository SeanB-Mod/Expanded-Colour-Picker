param([Parameter(Mandatory=$true)][string]$Toolchain,[Parameter(Mandatory=$true)][string]$Destination)
$ErrorActionPreference='Stop'
$compiler=Join-Path $Toolchain 'bin\clang++.exe'
New-Item -ItemType Directory -Force -Path $Destination | Out-Null
$flags=@('-std=c++17','-O2','-Wall','-Wextra','-Werror','-static','-Wl,--no-insert-timestamp')
& $compiler @flags '-shared' (Join-Path $PSScriptRoot 'probe.cpp') '-luser32' '-lgdi32' '-o' (Join-Path $Destination 'TPM-ColourPicker.dll')
if($LASTEXITCODE -ne 0){throw 'Colour Picker build failed'}
foreach($name in @('picker_cache','eyedropper_input','eyedropper','palette_client','action_visuals','palette','palette_adapter','palette_store','colour','tab_commit','aquarium_client')){
    $exe=Join-Path $Destination "test_$name.exe"
    & $compiler @flags (Join-Path $PSScriptRoot "test_$name.cpp") '-o' $exe
    if($LASTEXITCODE -ne 0){throw "$name test build failed"}
    if($name -eq 'palette_store'){& $exe $Destination}else{& $exe}
    if($LASTEXITCODE -ne 0){throw "$name test failed"}
}
