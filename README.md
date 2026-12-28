# Expanded Colour Picker

[Download v1.0.1](https://github.com/SeanB-Mod/Expanded-Colour-Picker/releases/tag/v1.0.1) · [Release notes](RELEASE_NOTES.md)

Version **1.0.1** · Windows x64 · Two Point Museum

Extends Choose Colour with 35 swatches in seven columns, an optional RGB/HEX panel and a one-shot screen eyedropper. Includes Ctrl activation, native-style tooltips and compatibility with Colourable Aquariums.

<img width="1019" height="800" alt="Screenshot 2026-09-27 134852" src="https://github.com/user-attachments/assets/17354088-d8c6-46b2-9091-4f40bd7a6b11" />

## Video

https://www.youtube.com/watch?v=9UautgWeQzo

## Installation

Install TPM Mod Loader separately. For a local installation, build the DLL using [BUILD.md](BUILD.md), copy TPM-ColourPicker.dll into Mods and add it once to the numbered [Mods] list in Mods/loader.ini. Workshop installations use the DLL Mod folder.

To update, replace only this mod's DLL while the game is closed. Preserve Mods/Saves. To uninstall, remove this mod's INI entry and DLL; keep its saved data if you may reinstall.

## Usage

Open Choose Colour on a supported item. Use up to 35 swatches. Click the arrow to open or close RGB/HEX entry; Tab and Shift+Tab move between fields, and completed edits apply without a separate Apply button.

Click the eyedropper, or hold Ctrl, then click once to copy a visible screen colour. Escape/right-click cancels; releasing Ctrl before sampling cancels. After one sample, release and press Ctrl again to sample another. The picker remains open. Sampling reads the displayed pixel, including lighting and UI, rather than an object's unlit material colour.

Extra swatches persist per save scope under Mods/Saves and are shared across museums within that scope. The native save retains its first ten swatches. Tooltips read Copy Colour, Open RGB / HEX and Close RGB / HEX. Colourable Aquariums 0.7.81.4 supports all these controls through optional runtime APIs.

## Requirements and compatibility

Windows x64 and TPM Mod Loader are required. Colourable Aquariums integration is optional.

Uses the default eyedropper texture filter and reads managed colour values through boxed fields with size checks. The current release logs v1.0.1.

## Data and troubleshooting

Check Mods/Logs/ColourPicker.log. Additional palette data and backups remain under Mods/Saves. No player saves, personal settings or logs are included in the release. Keep backups of your own saves before changing your mod setup.

Exclusive fullscreen/HDR sampling accuracy has not been established; compare borderless/windowed mode if the sampled colour is incorrect.

## Source and release files

See BUILD.md for reproducible build commands, VALIDATION.md for checks and RELEASE_NOTES.md for the GitHub release description. VERSION records this release number. Source filenames retain historical internal names; DLL basenames are intentionally unchanged for loader compatibility. No new source license has been selected in this packaging. See SOURCE_NOTES.md for asset and dependency provenance.

## Release status

The rebuilt DLL passed all 11 bundled tests. The previous compatibility DLL worked in game. The version-labelled build needs an in-game smoke test.
