param(
    [ValidateNotNullOrEmpty()]
    [string]$Port = "COM7",
    [switch]$Full,
    [string]$IdfPath = $env:IDF_PATH,
    [switch]$CheckOnly,
    [ValidateSet("ota_0", "ota_1")]
    [string]$RunningSlot = "ota_0"
)

$ErrorActionPreference = "Stop"
if (($Full -and $CheckOnly) -or (($Full -or $CheckOnly) -and $PSBoundParameters.ContainsKey("RunningSlot"))) {
    throw "Use only one of -Full, -CheckOnly or -RunningSlot."
}
$root = Split-Path -Parent $PSScriptRoot
& (Join-Path $PSScriptRoot "build_idf.ps1") -Full:$Full -IdfPath $IdfPath
Push-Location $root
try {
    if ($Full) {
        & idf.py -p $Port flash
    } else {
        $options = @("--port", $Port)
        if (-not $CheckOnly) { $options += @("--write-slot", $RunningSlot.ToLowerInvariant()) }
        & python (Join-Path $PSScriptRoot "flash_app.py") @options
    }
    if ($LASTEXITCODE) { throw "Flash failed with exit code $LASTEXITCODE" }
} finally {
    Pop-Location
}
