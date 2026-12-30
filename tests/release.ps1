param([string]$Folder = "dist\Orbit")
$ErrorActionPreference = 'Stop'
$exe = (Resolve-Path "$Folder\Orbit.exe").Path
$previousPath=$env:PATH
$testRoot=New-Item -ItemType Directory -Force ("build\release tests\" + [guid]::NewGuid().ToString("N"))
Write-Output "Release captures in $($testRoot.FullName)"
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
    function Assert-OrbitFailure([string]$Expected) {
        $output = (& $exe @args 2>&1 | Out-String)
        if (!$LASTEXITCODE -or !$output.Contains($Expected) -or $output -match 'CPU generation|mode=|"done":') {
            throw "Expected failure before running ($Expected) for $args. Received $LASTEXITCODE $output"
        }
    }
    Invoke-OrbitCheck smoke-test
    $package = Split-Path -Parent $exe
    if (!(Test-Path -LiteralPath "$package\docs\Orbit\what-do-neural-networks-learn.md")) {
        throw "Missing Orbit case study"
    }
    foreach ($sample in "Gravity-Switch-37","Gravity-Switch-17","Gravity-Range-7") {
        $file = "$package\examples\$sample.orbit"
        $levels = if ($sample -eq "Gravity-Range-7") { "3,5,6,6.5,8,9,10,11" } else { "3,6.5,12" }
        $scores = Invoke-OrbitCheck gravity-check --load $file --pool $levels | ConvertFrom-Json
        if ($scores.Count -ne $levels.Split(',').Length -or $scores[0].flights -ne 64) {
            throw "Incomplete case study results for $sample"
        }
        Write-Output "$sample landings out of 64 per gravity = $($scores.current -join ', ')"
    }
    Invoke-OrbitCheck headless-train --generations 1 --games 4 --multi false --seconds 0 --interval 0 --save first.orbit
    Invoke-OrbitCheck headless-train --load first.orbit --games 2 --generations 1 --save second.orbit
    $session=Get-Content -Raw second.orbit | ConvertFrom-Json
    if($session.generations -ne 2 -or $session.flights -ne 6){throw "Resume count mismatch"}
    Set-Content invalid.orbit -Value '{"format":"Orbit/1"}'
    Assert-OrbitFailure "Unsupported session" headless-train --load invalid.orbit
    Assert-OrbitFailure "Failed to load" gui --profile 2 --test-pool 8 --load missing.orbit
    Assert-OrbitFailure "Failed to load" gui --profile 2 --test-pool 8 --load invalid.orbit
    Assert-OrbitFailure "Missing value for --load" gui --load --profile 2
    Assert-OrbitFailure "--profile must be" gui --profile typo
    Assert-OrbitFailure "--traces must be" gui --profile 2 --traces 21
    Assert-OrbitFailure "--multi must be" headless-train --generations 1 --multi typo --pool '6,9' --save rejected.orbit
    Assert-OrbitFailure "--seconds must be" headless-train --generations 1 --seconds xyz
    Assert-OrbitFailure "--interval must be" headless-train --generations 1 --interval zz
    Assert-OrbitFailure "--seconds must be" headless-train --generations 1 --seconds -1
    Assert-OrbitFailure "--capture must be" headless-train --generations 1 --capture 21
    Set-Content -LiteralPath invalid-settings.json -Value '{"multi":"typo"}'
    Assert-OrbitFailure "multi must be a boolean" headless-train --generations 1 --config invalid-settings.json
    if (Test-Path rejected.orbit) {throw "Invalid options created a session"}
    & $exe headless-train --generations 1 --multi true --pool '6, -1'
    if(!$LASTEXITCODE){throw "Invalid gravity accepted"}
    Invoke-OrbitCheck headless-train --games 4 --generations 2 --architecture '64:tanh,64:elu' --multi true --pool '6,9' --save custom.orbit
    Invoke-OrbitCheck gui --load custom.orbit --mesh --preview mesh.png
    # A previous image that cannot be replaced must fail the current run.
    Copy-Item -LiteralPath mesh.png -Destination node.png
    $stale = Get-Item node.png
    $stale.IsReadOnly = $true
    try {
        Assert-OrbitFailure "Cannot save node.png" gui --design-test
    } finally {
        $stale.IsReadOnly = $false
    }
    Remove-Item -LiteralPath node.png
    Invoke-OrbitCheck gui --design-test
    $before = Get-FileHash custom.orbit
    $rows = Invoke-OrbitCheck gravity-check --load custom.orbit --pool '6,7.5,9' | ConvertFrom-Json
    if ($rows.Count -ne 3 -or $rows[1].gravity -ne 7.5 -or $rows[1].flights -ne 64 -or
        $null -eq $rows[1].best -or $before.Hash -ne (Get-FileHash custom.orbit).Hash) {throw "Gravity test failed"}
    & $exe gravity-check --load custom.orbit --pool '8,,9'
    if(!$LASTEXITCODE){throw "Invalid test gravity accepted"}
    Invoke-OrbitCheck headless-train --games 4 --generations 1 --architecture 'conv:4:3:relu,max:2,16:tanh' --save cnn.orbit
    Invoke-OrbitCheck gui --load cnn.orbit --design --preview cnn.png
    Invoke-OrbitCheck gui --ui-test
    foreach ($name in 'node','editor','filter','compact','stacked','gravity','continuous','small','training','mesh','cnn') {
        if ((Get-Item -LiteralPath "$name.png").Length -eq 0) {throw "Empty $name.png"}
    }
    Write-Output "Packaged runtime checks passed"
} finally {
    $env:PATH=$previousPath
    Pop-Location
}
