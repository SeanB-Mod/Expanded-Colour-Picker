# Expanded Colour Picker

Version **0.6.10** · Windows x64 · Two Point Museum

Extends Choose Colour with 35 swatches in seven columns, an optional RGB/HEX panel and a one-shot screen eyedropper. Includes Ctrl activation, native-style tooltips and compatibility with Colourable Aquariums.

<img width="1019" height="800" alt="Screenshot 2026-09-27 134852" src="https://github.com/user-attachments/assets/17354088-d8c6-46b2-9091-4f40bd7a6b11" />

## Video

https://www.youtube.com/watch?v=9UautgWeQzo

## Installation

Install the Two Point Museum Mod Loader separately. Close the game, then extract the release ZIP into the folder containing TPM.exe so the DLL lands in Mods. Add TPM-ColourPicker.dll once to the numbered [Mods] list in Mods/loader.ini if it is not already present. The other colour mod and Mod Engine are not required.

To update, replace only this mod's DLL while the game is closed. Preserve Mods/Saves. To uninstall, remove this mod's INI entry and DLL; keep its saved data if you may reinstall.

## Usage

Open Choose Colour on a supported item. Use up to 35 swatches. Click the arrow to open or close RGB/HEX entry; Tab and Shift+Tab move between fields, and completed edits apply without a separate Apply button.

Click the eyedropper, or hold Ctrl, then click once to copy a visible screen colour. Escape/right-click cancels; releasing Ctrl before sampling cancels. After one sample, release and press Ctrl again to sample another. The picker remains open. Sampling reads the displayed pixel, including lighting and UI, rather than an object's unlit material colour.

Extra swatches persist per save scope under Mods/Saves and are shared across museums within that scope. The native save retains its first ten swatches. Tooltips read Copy Colour, Open RGB / HEX and Close RGB / HEX. Colourable Aquariums 0.7.81.4 supports all these controls through optional runtime APIs.

## Requirements and compatibility

Requires an installed Windows x64 copy of Two Point Museum. This is an unofficial mod, not a macOS/Linux build or a Workshop-only installation. Game updates can change native APIs; validation is against the local retail game installation used on 27 September 2026. Game binaries and SDK dumps are not distributed.

Each colour mod can run without the other. Both require a compatible native DLL loader; the approved predecessor was live-tested with the WinHTTP loader setup. This release has the packaged automated validation results and owner-confirmed in-game checks described in COMPATIBILITY.md.

## Data and troubleshooting

Check Mods/Logs/ColourPicker.log. Additional palette data and backups remain under Mods/Saves. No player saves, personal settings or logs are included in the release. Keep backups of your own saves before changing your mod setup.

Exclusive fullscreen/HDR sampling accuracy has not been established; compare borderless/windowed mode if the sampled colour is incorrect.

## Source and release files

See BUILD.md for reproducible build commands, VALIDATION.md for checks and RELEASE_NOTES.md for the GitHub release description. VERSION records this release number. Source filenames retain historical internal names; DLL basenames are intentionally unchanged for loader compatibility. No new source license has been selected in this packaging. See SOURCE_NOTES.md for asset and dependency provenance.

## Release status

Centralize the Windows x64 IL2CPP array data layout in one documented helper. Retain the approved UI, palettes, tooltips and eyedropper behaviour; no function-key bindings are present.

See COMPATIBILITY.md and GAME_BUILD.json. Licensing remains undecided; source availability is not a grant of an open-source licence.
