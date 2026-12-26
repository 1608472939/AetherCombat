param([Parameter(Mandatory)][string]$TemplateProject)
$ErrorActionPreference = 'Stop'
$source = Join-Path $TemplateProject 'Content/Characters/Mannequins'
$target = Join-Path $PSScriptRoot '../Content/Characters'
if (!(Test-Path -LiteralPath "$source/Anims/Unarmed/Attack/MM_Attack_03.uasset")) {
    throw 'Select a UE 5.8 Third Person project containing the unarmed animations.'
}
if (Test-Path -LiteralPath "$target/Mannequins") { throw 'Local assets already exist. Import cancelled.' }
New-Item -ItemType Directory -Path $target -Force | Out-Null
Copy-Item -LiteralPath $source -Destination $target -Recurse
Write-Output 'Local mannequin set imported. Restart the editor.'
