# Tempest Broadcast System 1.5.1

Tempest Broadcast System 1.5.1 expands the built-in overlay library into a customizable visual system and makes
generated assets easier to understand, find, and reuse.

## Audio-reactive and static assets

- Provides audio-reactive and non-reactive versions of generated overlay elements.
- Separates the Starting screen and Countdown Timer so either can be deployed independently.
- Adds selectable fonts and text colors to generated elements that contain text.
- Adds an overall color control for static elements while retaining the established Tempest defaults.
- Stores asset behavior explicitly and groups Audio Reactive and Static assets clearly in the Asset Library.

## Asset Library naming and navigation

- Replaces implementation-oriented filenames with concise production names such as Chat HUD, Now Playing HUD,
  Stream Frame, Info Plate, Radio Player, Countdown Timer, Creator Lower Third, and Stream Ticker.
- Preserves landscape and portrait distinctions with readable suffixes instead of exposing generated filenames.
- Keeps the behavior badge and grouping responsible for identifying static assets, avoiding redundant name suffixes.
- Improves generated metadata and search matching without renaming source files or breaking existing scene references.

## Visual profiles

- Adds a shared visual-profile system used by Stream Overlay, Overlay Designer, Audio Reactor output, remote chat,
  generated scenes, portrait layouts, and modular Asset Library exports.
- Includes Tempest Broadcast plus Halloween, Winter, Spring, and Summer visual profiles.
- Supports portable user-authored JSON profiles in `control-deck\visual-profiles`; adding or editing a profile does
  not require rebuilding Broadcast.
- Preserves locally customized profile files and keeps seasonal outputs separate from the standard Tempest set.

## Compatibility and quality

- Keeps existing generated asset paths and OBS source references compatible while improving their displayed names.
- Preserves Studio Bridge protocol `1.0` and Viewer Interaction render contract `1.0`.
- Corrects a strict MSVC boolean-conversion build failure in the OBS property-list compatibility layer.
- The upstream OBS engine base remains 32.2.1.

## Release provenance and known limitations

- Source commit: the exact commit referenced by tag `tempest-v1.5.1` and recorded in the packaged
  `SOURCE_COMMIT.txt` file.
- Official Windows executables, DLLs, Python extension modules, installer, and generated uninstaller are signed and
  timestamped through Microsoft Trusted Signing. ZIP archives are authenticated by `SHA256SUMS.txt` and the GitHub
  release provenance.
- Tempest Studio remains optional, but Studio-routed Twitch events and Sound Alerts require a compatible Studio
  installation.
- Twitch OAuth and the authenticated Stream Information dock require Tempest-owned Twitch application credentials
  at build time; a manually supplied stream key remains supported.
- AJA and DeckLink modules can report harmless initialization failures on systems without their vendor runtimes or
  hardware.
