[CmdletBinding()]
param(
    [string]$SourceRoot = (Split-Path -Parent $PSScriptRoot)
)

$ErrorActionPreference = 'Stop'

function Assert-Contains {
    param(
        [string]$Text,
        [string]$Needle,
        [string]$Message
    )

    if (-not $Text.Contains($Needle)) {
        throw $Message
    }
}

$controlPath = Join-Path $SourceRoot 'frontend/docks/TempestControlDeck.cpp'
$hudPath = Join-Path $SourceRoot 'frontend/docks/TempestHUDComposer.cpp'
$profilesPath = Join-Path $SourceRoot 'frontend/docks/TempestVisualProfile.hpp'
$control = Get-Content -LiteralPath $controlPath -Raw
$hud = Get-Content -LiteralPath $hudPath -Raw
$profiles = Get-Content -LiteralPath $profilesPath -Raw

Assert-Contains $profiles 'HALLOWEEN // HAUNTED SIGNAL' 'The Halloween seasonal profile is missing.'
Assert-Contains $profiles 'WINTER // FROZEN RELAY' 'The winter seasonal profile is missing.'
Assert-Contains $profiles 'SPRING // BLOOM CIRCUIT' 'The spring seasonal profile is missing.'
Assert-Contains $profiles 'SUMMER // SOLAR FLARE' 'The summer seasonal profile is missing.'
Assert-Contains $profiles 'visual-profiles' 'Custom visual profiles do not have a portable directory.'
Assert-Contains $profiles 'entryList({QStringLiteral("*.json")}' 'Custom JSON visual profiles are not loaded dynamically.'
Assert-Contains $control 'visualProfile' 'Stream content profiles do not persist the selected visual profile.'
Assert-Contains $control 'profile.header' 'Full-scene labels are not driven by the visual profile.'
Assert-Contains $control 'state.hueBase??190' 'Audio Reactor colors are not driven by the visual profile.'
Assert-Contains $control 'profileFilename.insert' 'Separate seasonal Asset Library element files are not generated.'

Assert-Contains $hud 'constexpr int HudSchemaVersion = 8;' 'Overlay Designer schema was not advanced for visual sets.'
Assert-Contains $hud 'element.theme' 'Overlay Designer does not persist an element visual set.'
Assert-Contains $hud 'profile.chatFooter' 'Remote chat labels are not driven by the visual profile.'
Assert-Contains $hud '[data-a-target="chat-line-message"]' 'The Twitch message cleanup selectors are missing.'
Assert-Contains $hud '.chat-author__display-name' 'The Twitch username styling is missing.'
Assert-Contains $hud '.simplebar-scrollbar:before' 'The Twitch scrollbar styling is missing.'

Write-Host 'Dynamic seasonal visual-profile checks passed.' -ForegroundColor Green
