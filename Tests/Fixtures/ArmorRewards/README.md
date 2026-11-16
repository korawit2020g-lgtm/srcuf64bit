# Armor reward native regression fixture

Test data only; do not install this reduced table into a game.

These small records were extracted unchanged from the user-provided, reviewed
2026-11-16 armor reward snapshot. They retain the original native encryption and
serialization. Item/Crow tables contain only test-required definitions; their
headers have reduced counts. ItemMix retains all 324 recipes byte-for-byte.

Both loose and RCC readers are exercised. The 17 bound generation files retain
their original bytes. Quest.rcc contains two native production quest definitions
(9011/9012), sufficient for six success/failure quest-proof adapter cases.

The fixture includes no NPCs, textures, models, executable, live connection or SQL.
The main PowerShell harness consumes these committed files without Python or a
game installation. Python is needed only to regenerate/check this fixture via
Tools/Harness/Prepare-ArmorRewardsFixtures.py with explicit source arguments.

Source data are user-supplied project data retained for internal regression
testing; their original ownership and licensing remain unchanged.
