param(
    [Parameter(Mandatory)]
    [string]$DayZToolsRoot,

    [string]$OutputRoot = (Join-Path $PSScriptRoot "../build")
)

$ErrorActionPreference = 'Stop'
$fileBank = (Resolve-Path -LiteralPath (Join-Path $DayZToolsRoot 'Bin/PboUtils/FileBank.exe')).Path
$source = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../Source/PerimetrInventory')).Path
$modFolder = Join-Path $OutputRoot '@PerimetrInventory'
$addons = (New-Item -ItemType Directory -Force -Path (Join-Path $modFolder 'Addons')).FullName
$pbo = Join-Path $addons 'PerimetrInventory.pbo'

if (Test-Path -LiteralPath $pbo) {
    throw "PBO already exists. Choose a new -OutputRoot."
}

& $fileBank -property prefix=PerimetrInventory -dst $addons $source
if ($LASTEXITCODE -ne 0 -or !(Test-Path -LiteralPath $pbo)) {
    throw "FileBank did not produce the PBO."
}

Copy-Item -LiteralPath (Join-Path $PSScriptRoot '../@PerimetrInventory/mod.cpp') -Destination $modFolder
Write-Output $pbo
