$ErrorActionPreference = 'Stop'

$sourceRoot = Split-Path -Parent $PSScriptRoot
$control = Get-Content -LiteralPath (Join-Path $sourceRoot 'frontend\docks\TempestControlDeck.cpp') -Raw
$composer = Get-Content -LiteralPath (Join-Path $sourceRoot 'frontend\docks\TempestHUDComposer.cpp') -Raw
$vault = Get-Content -LiteralPath (Join-Path $sourceRoot 'frontend\docks\TempestAssetVault.cpp') -Raw

$checks = [ordered]@{
    'full overlays generate a static companion' = 'const QString staticFilename = modeInfo.completeBaseName() + QStringLiteral("-static.html");'
    'vault elements generate a static companion' = 'element.height, false, theme)'
    'starting screen can be added separately' = 'void TempestControlDeck::CreateOrUpdateStartingScreen()'
    'countdown can be added separately' = 'void TempestControlDeck::CreateOrUpdateCountdownTimer()'
    'starting screen excludes the combined countdown' = 'BuildOverlayHtml(QStringLiteral("starting"), reactive, false, theme)'
    'stream profiles persist the selected font' = 'activeProfileDocument.insert(QStringLiteral("fontFamily"), overlayFont->currentFont().family());'
    'stream profiles persist the selected text color' = 'activeProfileDocument.insert(QStringLiteral("textColor"), textColor);'
    'custom HUD elements persist audio reactivity' = 'object.insert(QStringLiteral("audioReactive"), element.audioReactive);'
    'custom HUD elements persist their font' = 'object.insert(QStringLiteral("fontFamily"), element.fontFamily);'
    'custom HUD elements persist their text color' = 'object.insert(QStringLiteral("textColor"), element.textColor);'
    'custom HUD elements generate both variants' = 'if (!renderVariant(true) || !renderVariant(false))'
    'asset library excludes explicitly static HTML from audio reactive bank' = 'name=\"tempest-reactivity\" content=\"static\"'
    'asset library offers a version filter' = 'QStringLiteral("ALL VERSIONS")'
    'asset library has a static non-audio category' = 'QStringLiteral("STATIC / NON-AUDIO")'
    'asset library groups matching assets by behavior' = 'groupedAssets[asset.behavior].push_back(index);'
    'asset rows show audio and static badges' = 'QStringLiteral("[%1]  %2")'
    'asset library offers a per-overlay font picker' = 'assetFontSelector = new QFontComboBox(root);'
    'asset library persists fonts per asset' = 'config_set_string(config, ConfigSection, "AssetFonts", json.constData());'
    'asset library offers a static element color picker' = 'staticColorButton = new QPushButton(root);'
    'asset library enables color only for static overlays' = 'supportsFont && asset->behavior == StaticBehavior'
    'asset library persists static colors per asset' = 'config_set_string(config, ConfigSection, "StaticColors", json.constData());'
    'browser sources receive the selected font' = 'const QByteArray browserCss = BrowserCssForAsset(filePath).toUtf8();'
    'browser sources receive the selected static palette' = '--tempest-static-color:%1;'
}

foreach ($check in $checks.GetEnumerator()) {
    $haystack = if ($check.Key.StartsWith('custom HUD')) { $composer } elseif ($check.Key.StartsWith('asset library') -or $check.Key.StartsWith('asset rows') -or $check.Key.StartsWith('browser sources')) { $vault } else { $control }
    if (-not $haystack.Contains($check.Value)) {
        throw "Overlay variant check failed: $($check.Key)"
    }
}

Write-Host 'Overlay variant and text styling checks passed.'
