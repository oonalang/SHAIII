# ESP stability

The review starts from `074361da434494c0cb5a45bab34d49846b507fbf` on `main`. The reported symptom was a crash while playing MP or BR, sometimes after two matches. No device crash trace was available during the review, so the defects below are source findings and do not establish the cause of every reported crash.

## Corrected defects

- The old ESP path treated `PlayerInfo + 0x78` as an `AttackableTargetInfo` pointer. In the supplied 1.6.59 dump, this field is the BR state integer. Health belongs to the information object referenced by `Pawn + 0x78`, with current and maximum health at `0x34` and `0x38`. The unused incorrect reads were removed, and health rendering uses a validated snapshot of those floats.
- `Il2CppString::CString()` returned the pointer from a temporary converted string. The temporary was already destroyed when ESP or another caller read the nickname. Both string accessors now retain their result in thread-local storage. Wide conversion also avoids allocating an unowned buffer on every call. A returned pointer remains valid until the next call to that accessor on the same thread.
- Player lists were read repeatedly through their live array pointers without validating count or capacity. ESP and legacy aim selection now take bounded copies, check the array capacity, and reject a capture if the list's pointer, size or version changes during the copy. Each call acquires fresh match data.
- Data reads used by ESP, Triggerbot, Auto Track and kill cosmetic inventory reads now use a checked kernel copy. If `process_vm_readv` is unavailable or denied, a small thread-local pipe performs the copy without dereferencing the source in userspace. Failed or partial copies are rejected. This avoids using a pointer probe followed by an unsafe copy, and does not change page protections.
- ESP rejects destroyed Unity wrappers and invalid positions. Health ratios, drawing sizes, FOV arithmetic and color values are bounded before drawing. Zero or non-finite maximum health no longer reaches health-bar division.
- The count display, FOV outline and aim line were inside the enemy loop. They now render once per frame. A vertex budget leaves room for bounded nickname text when the renderer uses 16-bit indices without vertex offsets.
- Legacy aim hooks shared the unchecked list and transform paths. They use the checked helpers and call their original shot function once when a target is unavailable. Kill cosmetic ticking skips weapon lookups when no override or pending restoration exists.

## Verification

Run:

```sh
tests/run-esp-stability-tests.sh
tests/run-migrated-feature-tests.sh
tests/run-trigger-tests.sh
```

The ESP suite links the real string accessors and the real `DrawESP` implementation. Its game methods are fixtures. It checks valid and malformed Unicode, returned-string lifetime, invalid health, inaccessible pages, denied reads, array bounds, 1,000 simulated object-lifetime cycles, 100-player rendering, a 512-entry scene with long nicknames, 16-bit vertex limits, 100 match transitions and original-shot fallback.

The production ARM64 library is also compiled with NDK r22. These checks do not reproduce a live game session, guarantee safe lifetime across every native engine call, or establish compatibility with a different game build. Other native features still require device testing.

## Device retest

1. Use the rebuilt production library and record the game version, distribution, device and Android version.
2. Test ESP with the other features disabled. Enable lines, boxes, health, names and distance individually, then together.
3. Play consecutive MP and BR matches, including death, respawn, spectating and returning to the lobby.
4. Enable other features individually after ESP is stable. Record the active combination if a crash returns.
5. Capture the native crash trace immediately after a failure. With ADB available, `adb logcat -b crash -d` reads the crash buffer. Keep the signal, fault address, backtrace, module offsets and matching library build ID for diagnosis.

Keep the unstripped `NDK_OUT/local/arm64-v8a/libwhitecrowns.so` from the same build for resolving crash addresses. A trace from a different binary cannot reliably identify the failing line.
