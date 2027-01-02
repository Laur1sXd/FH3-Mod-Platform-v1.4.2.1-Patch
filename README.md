# FH3 Mod Platform Hotfix

Wheel support hotfix based on [Levilente/FH3_ModPlatform v1.4.2](https://github.com/Levilente/FH3_ModPlatform/tree/v1.4.2), compared with [FH2 Mod Platform v2.9.3](https://github.com/Trinculo54/fh2-mod-platform/tree/v2.9.3). This is an independent patched build, not an official upstream release. Platform version **1.4.2.1**, **API 17**.

## Changes

- Classify raw controllers before translation, exclude recognized racing wheels even with a gamepad identity, and leave unknown peripherals on native input.
- Limit translated XInput to intended platform/mod callers and the explicit Extra Options bridge. Wheel and unrelated launcher DLLs retain native input.
- Add `FH3ModPlatform.InputCapture` v1 for cooperative controller capture without a competing XInput hook.
- Add `FH3ModPlatform.SellCarDispatch` v1 for dispatcher ownership checks that survive platform rebuilds.

## Verification

Previous offline verification passed the Windows x64 Release build, `input_devices` and `input_capture` regression suites, version metadata/export checks and diff checks. The functional changes also built and passed both suites on the v1.5.0/API 18 source without changing that version/API.

**Physical wheel steering, pedals, button releases, force feedback, in-game navigation, hot-plug behavior and live multiplayer have not been verified.** These changes address input interference; force feedback still depends on the wheel driver and input tooling. No game launch is needed to inspect this package.

## Credits and license

FH3 platform: Levilente. Original FH2 platform: Trinculo54. MIT license retained in the source/package. MinHook uses BSD 2-Clause; its license is included in the download. Unofficial fan modification; not affiliated with the game or launcher developers.
