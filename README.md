# FH3 Mod Platform v1.4.2.1 Patch

Wheel support hotfix based on [Levilente/FH3_ModPlatform v1.4.2](https://github.com/Levilente/FH3_ModPlatform/tree/v1.4.2), compared with [FH2 Mod Platform v2.9.3](https://github.com/Trinculo54/fh2-mod-platform/tree/v2.9.3). This is an independent patched build, not an official upstream release. Platform version **1.4.2.1**, **API 17**.

## Download and installation

1. Download `FH3-Mod-Platform-v1.4.2.1.zip` from this repository and close Azimuth and the game.
2. Back up your existing platform DLL.
3. Extract **dinput8.next.dll** beside `azimuth.exe`. This package requires your existing DLC loader to chain-load that filename.
4. **Keep the DLC loader's DINPUT8.dll in place. Do not overwrite it.** If prompted to overwrite DINPUT8.dll, stop: that is not the intended filename for this package.
5. Keep existing mods and configuration. Controller translation follows `[input] Enabled=1` in `fh3-mods/platform.ini`; this package does not rewrite your setting.

To roll back, close the game and restore your backed-up platform `dinput8.next.dll`.

## Changes

- Classify raw controllers before translation, exclude recognized racing wheels even with a gamepad identity, and leave unknown peripherals on native input.
- Limit translated XInput to intended platform/mod callers and the explicit Extra Options bridge. Wheel and unrelated launcher DLLs retain native input.
- Add `FH3ModPlatform.InputCapture` v1 for cooperative controller capture without a competing XInput hook.
- Add `FH3ModPlatform.SellCarDispatch` v1 for dispatcher ownership checks that survive platform rebuilds.
- Set four-part version text and Windows metadata to 1.4.2.1 while preserving the legacy numeric version ABI.

## Source and patches

- `FH3-Mod-Platform-v1.4.2.1-Source.zip`: complete patched source, including licenses and regression tests.
- `FH3-Mod-Platform-v1.4.2.1.patch`: combined diff against upstream v1.4.2.
- `FH3-Mod-Platform-v1.4.2.1-Commits.patch`: two-commit patch series for a checkout based on v1.4.2 (`git am`).
- `FH3-Mod-Platform-Functional-Fix.patch`: functional changes for newer upstream main; retains its own version/API rather than downgrading it.
- `FH3-Mod-Platform-v1.4.2.1.bundle`: hotfix branch Git bundle; requires the upstream v1.4.2 base commit.

Base commit: `01eb55526517b1939c207fb8e4eaa135802d3a4d`.

## Verification

Previous offline verification passed the Windows x64 Release build, `input_devices` and `input_capture` regression suites, version metadata/export checks and diff checks. The functional changes also built and passed both suites on the v1.5.0/API 18 source without changing that version/API.

**Physical wheel steering, pedals, button releases, force feedback, in-game navigation, hot-plug behavior and live multiplayer have not been verified.** These changes address input interference; force feedback still depends on the wheel driver and input tooling. No game launch is needed to inspect this package.

## Credits and license

FH3 platform: Levilente. Original FH2 platform: Trinculo54. MIT license retained in the source/package. MinHook uses BSD 2-Clause; its license is included in the download. Unofficial fan modification; not affiliated with the game or launcher developers.
