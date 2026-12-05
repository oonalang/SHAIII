# Recovery timing and health ESP

This change uses the supplied 1.6.59 dump and the matching `libunity.so` from dataset revision `60f0056cd45d4efdf161f11e40fe03ad6ab943d0`. Native prefixes were read using the ELF program-header mapping: this library's main executable segment has a file offset that is `0x4000` below its virtual address. A dump RVA must be translated before reading bytes from the file.

## Recovery controls

Fast revival, Fast medicine and Fast armor plate are independent settings. Their requested state is published atomically, and invalid authorization clears the published settings. Hooks install only after a recovery feature is requested and the native build and entry-point prefixes validate. Partial installation is retried without installing a successful hook twice. Until installation completes, callbacks preserve the original behavior.

The old revive patch returned an integer from a method whose result is a float. It also targeted the player-info revive timestamp rather than the teammate interaction duration. Both legacy patch assignments and their per-frame application have been removed. The unused medicine getter handler had no installation call and has been removed too.

The replacement methods preserve the original call metadata, target identity and action source:

| Path | RVA | Behavior |
| --- | --- | --- |
| Open-world teammate save | `0x5B7606C` | Caps a local player's nonnegative remaining seconds; a zero default becomes the fast duration |
| MP teammate save | `0xBEF770C` | Same ownership and duration rules |
| Battle-team save | `0xA428254` | Same ownership and duration rules |
| BR medicine use duration | `0x6DA5B1C` | Caps eligible local item durations in milliseconds |
| BR medicine animation duration | `0x6DA5C68` | Caps seconds and updates the local item's duration field |
| MP medicine duration | `0x8468B08` | Caps milliseconds only for the local component and matching player info |
| Armor-plate action duration | `0x6D9B378` | Caps the local plate action phase in seconds |
| Vest action duration | `0x6D9B4F4` | Caps the local vest action phase in seconds |
| Vest total animation duration | `0x6DA5868` | Shortens start, loop and end phases and recomputes the total with the original plate count |

The fast cap is `0.05` seconds, or `50` milliseconds for methods that use milliseconds. An already shorter positive duration is preserved. Invalid and negative values pass through. The tiny adjacent player-info getters are not detoured.

`BRUseItemBase.m_targetPawn` at `0x50` identifies an item's owner. `PawnComponent.m_Pawn` at `0x20` identifies the MP medicine component's owner; `0x28` is a boolean view-target flag. Item classification keeps healing, armor and self-revival separate, and excludes unrelated subclasses such as DMZ search actions. Shared medicine config objects are not modified.

These hooks change local action timing. The original game methods and completion flow still run. Live game behavior and any server-enforced duration must be verified on the supported game build.

## Health ESP

Health now draws vertically on the left side of the target's projected box, filling from bottom to top. MP draws HP only. A matching local BR pawn enables an additional blue armor bar on the side. Mode detection is refreshed each frame, so a BR match does not leave an armor bar enabled when switching to MP.

HP still comes from the validated attackable-info health fields. BR vest data comes from `PlayerInfo.m_VestValue` at `0x608` and `m_VestMaxValue` at `0x60C`. Extra health and kinetic-skill fields are not substituted for vest health. Invalid armor data suppresses the armor bar while leaving valid HP visible. MP does not read these armor fields.

The Auto Track status line beneath its target dropdown has been removed. Internal readiness checks remain active.

## Verification

`tests/run-migrated-feature-tests.sh` includes the recovery callbacks and verifies independent settings, local ownership, metadata, duration units, phase totals, unrelated-item exclusion, disabled and expired access, invalid durations, profile rejection and partial-hook retries. Its game callbacks are fixtures.

`tests/run-esp-stability-tests.sh` exercises the actual ESP renderer, checks the position and orientation of the HP bar, verifies MP armor suppression and BR armor rendering, and tests mode changes and invalid armor data. The earlier lifetime, Unicode, crowded-scene and match-transition checks remain included.

The production ARM64 native library and host UI capture are also built. On-device MP and BR validation remains necessary.
