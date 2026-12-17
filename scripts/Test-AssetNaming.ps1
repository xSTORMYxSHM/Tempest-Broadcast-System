$ErrorActionPreference = 'Stop'

$sourcePath = Join-Path $PSScriptRoot '..\frontend\docks\TempestAssetVault.cpp'
$source = Get-Content -LiteralPath $sourcePath -Raw

$checks = [ordered]@{
    'chat HUD has a stable product name' = 'return QStringLiteral("Chat HUD");'
    'now playing has a stable product name' = 'return QStringLiteral("Now Playing HUD");'
    'stream frame has a stable product name' = 'return QStringLiteral("Stream Frame");'
    'info plate has a stable product name' = 'return QStringLiteral("Info Plate");'
    'radio player has a stable product name' = 'return QStringLiteral("Radio Player");'
    'generated countdown has a functional name' = 'return qualified(QStringLiteral("Countdown Timer"));'
    'generated lower third has a functional name' = 'return qualified(QStringLiteral("Creator Lower Third"));'
    'generated assets expose orientation' = 'const QString orientationLabel = portrait ? QStringLiteral("Portrait") : QStringLiteral("Landscape");'
    'static behavior is not duplicated in the display name' = 'if (staticSuffix)'
    'custom UUID HUDs may use their authored heading' = 'const bool anonymousHud = hudAsset'
    'custom HUDs prefer their saved asset name' = 'value(QStringLiteral("assetName"))'
    'search splits input into independent words' = 'const QStringList searchTerms = search.split'
    'search includes original filename' = '.arg(asset.name, asset.displayName, asset.path, kindName, asset.bank);'
    'every search word must match' = 'std::all_of(searchTerms.cbegin(), searchTerms.cend()'
}

foreach ($check in $checks.GetEnumerator()) {
    if (-not $source.Contains($check.Value)) {
        throw "Asset naming check failed: $($check.Key)"
    }
}

Write-Host 'Asset naming and search checks passed.'
