# Validation

The rebuilt DLL passed all 11 bundled tests. The previous compatibility DLL worked in game. The version-labelled build needs an in-game smoke test.

## Previous builds

# Validation

10 regression checks passed, covering swatches/persistence, optional Aquarium routing, RGB/HEX and Tab commits, action visuals, eyedropper input and cancellation. 124 UI method declarations were verified against the local metadata dump.

Final source archives are extracted into a fresh directory, rebuilt and compared by SHA-256 with the player DLLs. Archive members and nested release assets are checked against explicit manifests; all player payload files have hashes. See the pack-set audit report for the recorded results.

The owner has also confirmed completion of the in-game checks in COMPATIBILITY.md. The approved fallbacks were not changed.
