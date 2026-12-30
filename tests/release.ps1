param([string]$Folder = "dist\Orbit")
$ErrorActionPreference = 'Stop'
$exe = (Resolve-Path "$Folder\Orbit.exe").Path
$previousPath=$env:PATH
$testRoot=New-Item -ItemType Directory -Force "build\release tests"
Push-Location $testRoot
try {
    # Only Windows and the deployed folder may provide runtime libraries.
    $env:PATH="$env:SystemRoot\System32;$env:SystemRoot"
    $env:QT_QPA_PLATFORM='offscreen'
    $env:QT_QUICK_BACKEND='software'
    $env:QT_QPA_FONTDIR="$env:SystemRoot\Fonts"
    $env:QT_FORCE_STDERR_LOGGING='1'
    function Invoke-OrbitCheck {
        & $exe @args
        if($LASTEXITCODE){throw "Orbit exited with $LASTEXITCODE"}
    }
    Invoke-OrbitCheck smoke-test
    Invoke-OrbitCheck headless-train --generations 1 --games 4 --save first.orbit
    Invoke-OrbitCheck headless-train --load first.orbit --games 2 --generations 1 --save second.orbit
    $session=Get-Content -Raw second.orbit | ConvertFrom-Json
    if($session.generations -ne 2 -or $session.flights -ne 6){throw "Resume count mismatch"}
    Set-Content invalid.orbit -Value '{"format":"Orbit/1"}'
    & $exe headless-train --load invalid.orbit
    if(!$LASTEXITCODE){throw "Invalid session accepted"}
    & $exe headless-train --generations 1 --multi true --pool '6, -1'
    if(!$LASTEXITCODE){throw "Invalid gravity accepted"}
    Invoke-OrbitCheck headless-train --games 4 --generations 2 --architecture '64:tanh,64:elu' --multi true --pool '6,9' --save custom.orbit
    Invoke-OrbitCheck gui --load custom.orbit --mesh --preview mesh.png
    Invoke-OrbitCheck gui --design-test
    if(!(Test-Path continuous.png) -or !(Test-Path small.png)){throw "Missing continuous test views"}
    $before = Get-FileHash custom.orbit
    $rows = Invoke-OrbitCheck gravity-check --load custom.orbit --pool '6,7.5,9' | ConvertFrom-Json
    if ($rows.Count -ne 3 -or $rows[1].gravity -ne 7.5 -or $rows[1].flights -ne 64 -or
        $null -eq $rows[1].best -or $before.Hash -ne (Get-FileHash custom.orbit).Hash) {throw "Gravity test failed"}
    & $exe gravity-check --load custom.orbit --pool '8,,9'
    if(!$LASTEXITCODE){throw "Invalid test gravity accepted"}
    Invoke-OrbitCheck headless-train --games 4 --generations 1 --architecture 'conv:4:3:relu,max:2,16:tanh' --save cnn.orbit
    Invoke-OrbitCheck gui --load cnn.orbit --design --preview cnn.png
    Invoke-OrbitCheck gui --ui-test
    if(!(Test-Path training.png) -or !(Test-Path mesh.png)){throw "Missing UI snapshot"}
    Write-Output "Packaged runtime checks passed"
} finally {
    $env:PATH=$previousPath
    Pop-Location
}
