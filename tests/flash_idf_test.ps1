# Exercise the real wrapper with no SDK, serial connection or firmware writes.
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$fixture = Join-Path $root "build/flash wrapper test"
$wrapper = Join-Path $fixture "flash_idf.ps1"
New-Item -ItemType Directory -Path $fixture -Force | Out-Null
Copy-Item -LiteralPath (Join-Path $root "tools/flash_idf.ps1") -Destination $wrapper
Set-Content -LiteralPath (Join-Path $fixture "build_idf.ps1") -Value @'
param([switch]$Full, [string]$IdfPath)
$calls.Add("build $Full")
if ($failBuild) { throw "Build stopped" }
'@

function Invoke-TestPython {
    $calls.Add("python $(Split-Path -Leaf $args[0]) $($args[1..($args.Count - 1)] -join ' ')")
    Set-Variable -Scope 1 -Name LASTEXITCODE -Value $pythonResult
}
function Invoke-TestIdf {
    $calls.Add("idf $args")
    Set-Variable -Scope 1 -Name LASTEXITCODE -Value 0
}
Set-Alias -Scope Script -Name python -Value Invoke-TestPython
Set-Alias -Scope Script -Name idf.py -Value Invoke-TestIdf

function Test-FlashWrapper {
    param([hashtable]$Options, [string]$Expected, [string]$Failure, [int]$PythonResult, [switch]$FailBuild)
    $calls = [System.Collections.Generic.List[string]]::new()
    $before = $PWD.Path
    $message = ""
    try {
        & $wrapper -Port TEST @Options
    } catch {
        $message = $_.Exception.Message
    }
    if (($calls -join ", ") -cne $Expected -or $PWD.Path -ne $before -or
        ($Failure -and $message -notlike "*$Failure*") -or (-not $Failure -and $message)) {
        throw "Expected '$Expected' and '$Failure'. Received '$($calls -join ", ")' and '$message'."
    }
}

$app = "build False, python flash_app.py --port TEST"
Test-FlashWrapper @{} "$app --write-slot ota_0"
Test-FlashWrapper @{RunningSlot = "ota_1"} "$app --write-slot ota_1"
Test-FlashWrapper @{CheckOnly = $true} $app
Test-FlashWrapper @{Full = $true} "build True, idf -p TEST flash"
Test-FlashWrapper @{Full = $true; CheckOnly = $true} "" "Use only one"
Test-FlashWrapper @{Full = $true; RunningSlot = "ota_0"} "" "Use only one"
Test-FlashWrapper @{CheckOnly = $true; RunningSlot = "ota_1"} "" "Use only one"
Test-FlashWrapper @{} "build False" "Build stopped" -FailBuild
Test-FlashWrapper @{} "$app --write-slot ota_0" "exit code 7" -PythonResult 7
Write-Host "USB wrapper tests passed."
