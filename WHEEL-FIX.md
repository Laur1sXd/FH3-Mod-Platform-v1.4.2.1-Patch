# FH3 Mod Platform v1.4.2.1 — native wheel input protection

This independent patched build is based on Levilente/FH3_ModPlatform v1.4.2
(01eb55526517b1939c207fb8e4eaa135802d3a4d), compared with Trinculo54/fh2-mod-platform
v2.9.3. It remains version 1.4.2.1/API 17. It is not an official upstream release.

## Installation

Close Azimuth and the game. Back up the existing platform dinput8.next.dll.
Extract this package's dinput8.next.dll beside azimuth.exe. Your existing DLC
loader must chain-load this filename. KEEP the DLC loader's DINPUT8.dll unchanged.
Do not install the build output DINPUT8.dll over the DLC loader. Existing mods
and platform.ini are retained. Restore the backed-up platform DLL to roll back.

## Wheel handling

The platform does not implement a wheel driver or force feedback. It leaves the
native wheel/input-tool path in charge, as in the reviewed FH2 source paths.
FH3 retains additional gamepad translation, with these boundaries:

- A successful RacingWheel exclusion is required before accepting a raw gamepad.
  Missing/failed classification never becomes a negative wheel result.
- Wheels and unclassified peripherals request native input priority. Classification
  happens before Xbox-vendor and Ignore shortcuts. Failed/incomplete inventories
  also request priority. Startup waits for a successful scan.
- Native priority bypasses synthetic XInput, keyboard/mouse gamepad input and
  menu capture, neutralizes an already-added virtual pad and requests its removal.
  A loaded fh2wheel.dll also requests priority. Inventory is refreshed once per
  second, and virtual-pad transitions are checked about every 100 ms.
- Native launcher/wheel callers are never masked by the shared capture callback.
  Only intended platform/mod callers and the platform virtual pad can be captured,
  and only while native priority is off. Capture owner reads remain unconsumed.
- Failed virtual-pad add/remove callbacks retain the actual previous state and
  retry at a bounded interval. A failure is not recorded as success.

The conservative tradeoff is deliberate: connecting an unclassified peripheral,
or using a system without reliable wheel classification, suspends synthetic
controller support. Native Xbox/gamepad and wheel input are left untouched.
Disconnecting a native peripheral permits translation again after a successful
inventory. A wheel driver that falsely reports only a gamepad identity cannot
be certified as a wheel by this classification alone.

## Compatibility interfaces

FH3ModPlatform.InputCapture v1 and FH3ModPlatform.SellCarDispatch v1 remain.
This archive contains the platform, not Offline Toolkit or Horizon 3 Extended.
Those consumers must use their corresponding compatibility updates.

## Offline verification

Full Windows x64 Release build passed using llvm-mingw. Both expanded CTest
suites passed, covering COM identity/failure handling, native priority inventories,
Xbox-vendor wheels, unknown peripherals, keyboard suppression, native caller
capture isolation, virtual state neutralization, callback ownership/concurrent
unregister, and add/remove retry policy. No test calls platform startup or installs
a live input hook. Windows resource version is checked without executing the DLL.

No game or Azimuth was launched. No physical input was injected. Physical steering,
pedals, releases, force feedback, live hot-plug behavior and multiplayer remain
unverified. This fixes identified software interference; it is not hardware-certified
equivalence with FH2. Existing upstream unused-code warnings remain.

## Rebuild and license

Use the project's llvm-mingw/CMake workflow, then run CTest. Rename the built
platform DLL to dinput8.next.dll for this DLC-chain distribution. Regression source
is included. MIT license retained (Trinculo54; FH3 port by Levilente). MinHook is
BSD 2-Clause; both license notices are included. No game files are redistributed.
