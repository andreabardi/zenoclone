# Zenoclone

Zenoclone is a Windows VST3 audio plugin by Andrea Bardi, written in C++20 with JUCE. The
project is inspired by the JAM Pedals Zenotron analog multi-effect unit. Zenoclone is
independent software: see [NOTICE.md](NOTICE.md).

## Status

Zenoclone 1.0.0 for Windows x64: TubeDreamer → Waterfall →
Delay Llama chain, 56 APVTS v2 parameters, state management, tap/sync, MIDI expression
and 32 factory preset proposals. Native editor inspired by outboard hardware: DL/WF/TD
panels, cream knobs, wooden side cheeks, five footswitches, factory selector, Load/Save
and Rear & Trimmers. Selectable scaling 75/100/125/150%; base size 1200×720.
The models are not calibrated against the hardware: limits and assumptions are
described in [docs/DSP_MODELS.md](docs/DSP_MODELS.md).

## Reference documents

- [Project specification](references/Zenotron_specifica_unificata_v2_1.md)
- [Preliminary chip references](references/JAM_ZENOTRON_Chip_DSP.md)
- [DSP models, sources and deliberate differences](docs/DSP_MODELS.md)
- [Product context](PRODUCT.md) and [visual system](DESIGN.md)

Reference material that ABSoft does not have permission to redistribute is not part of
this repository.

## Build target

Visual Studio 2026 Community, CMake and JUCE. The only target format is VST3 for Windows.

## Compilation and testing

Verified toolchain: Visual Studio 2026 Community, MSVC 19.52.37029, CMake 4.3.1-msvc1
and Ninja 1.13.2. From PowerShell 7, in the repository root:

```powershell
pwsh -NoLogo -NoProfile -NonInteractive -File scripts/build.ps1 -Configuration Debug -Test
pwsh -NoLogo -NoProfile -NonInteractive -File scripts/build.ps1 -Configuration Release -Test
```

The script locates Visual Studio Community with `vswhere` and imports the MSVC
environment from `vcvars64.bat`. In the verified environment the path is
`C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat`,
with the C++20 standard. The CMake commands run for Debug are:

```bat
cmake -S . -B build/Debug -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_COMPILER=cl -DCMAKE_CXX_COMPILER=cl
cmake --build build/Debug --parallel 4
ctest --test-dir build/Debug --output-on-failure
```

Produced bundle:

```text
build\Debug\Zenoclone_artefacts\Debug\VST3\Zenoclone.vst3
build\Release\Zenoclone_artefacts\Release\VST3\Zenoclone.vst3
```

The `.vst3` folder is the complete bundle: do not copy only the inner DLL.
The build does not install the plugin into system folders.
Any old `ABSoft Zenoclone.vst3` bundle in the `build/` directory belongs to earlier
scaffolding and is not an up-to-date product.

Release metadata: name `Zenoclone`, manufacturer `Andrea Bardi`, version `1.0.0`.
The bundle contains the x64 DLL and `Contents\Resources\moduleinfo.json`.
Incremental linking is disabled on the VST3 target only for Debug to avoid an `.ilk`
file inside the bundle.
Internal tests at 44.1/48/88.2/96/192 kHz: DSP, routing, tap, Trails, state, MIDI and
variable block sizes. In Debug the CRT check detected no allocations in the callbacks
covered by the tests. This is not a universal proof of real-time safety.

pluginval **1.0.4**, strictness **10**: **SUCCESS** in Debug and Release with the new
UI, including when it is open during processing and automation. To repeat:

```powershell
pwsh -NoLogo -NoProfile -NonInteractive -File scripts/validate.ps1 -Configuration Debug -Pluginval 'C:\path\pluginval.exe'
```

The path to pluginval must be provided; the script does not download it.
Logs are in `build/Debug/pluginval/stdout.txt` and `stderr.txt` (the same in Release).
The separate Steinberg validator was skipped because it is not configured.
The user confirmed loading and passthrough of the DSP prototype as well, before the new
UI; this is not an A/B sonic verification of the individual effects.
Still to be verified: manual use of the new UI in a DAW, A/B listening against the
hardware, CPU performance in a DAW, aliasing and the float64 audio path (not implemented).

## Using the UI

The three effects start in bypass: press DL, WF and TD to enable them, or choose a
factory preset. ON/OFF states are visible above the footswitches.
Knobs accept dragging, numeric text and double click to reset to the default.

TAP: three presses set the time; holding increases feedback until release. HG/F: a short
click toggles High Gain; a press of at least 500 ms toggles Filter Mod. Rear & Trimmers
exposes routing, expression, MIDI Learn, oversampling and calibrations. With expression
active, the assigned controls are disabled as on the hardware. Load/Save reads and writes
the `.zenoclone` state file.
Original vector artwork only: no JAM logo and no cropped photograph are distributed.

UI tests verify 52 attachments, footswitch actions and scale selection; they do not
replace manual testing of mouse, keyboard, file dialogs or a screen reader. The native
front/rear captures at 900/1200/1800 px, plus active/expression state and error, are
regenerated after the build:

```powershell
& '.\build\Release\ZenocloneTests_artefacts\Release\ZenocloneTests.exe' --ui-snapshots "$PWD\.impeccable\review"
```

Release always updates the bundle listed above. If the DAW uses a copy installed in
`C:\Program Files\Common Files\VST3`, close it and replace the whole installed bundle
with the new one, then reload/rescan the plugin.

## License and third-party notices

Zenoclone is licensed under the GNU Affero General Public License version 3 only (`AGPL-3.0-only`, see
[LICENSE](LICENSE)); the source code of the plugin is in this repository.

JUCE **9.0.7** is included in `third_party/JUCE`; CMake checks the version.
Original archive:
<https://github.com/juce-framework/JUCE/releases/download/9.0.7/juce-9.0.7-windows.zip>

Verified SHA-256:
`b3c26d6d036608d91e8bfd369ee462c88ff20896baef1350fec3d98ec36c8c1d`.

JUCE is available under AGPLv3 or a commercial JUCE licence. Zenoclone is distributed
under AGPLv3, which is compatible with using JUCE under AGPLv3; see
`third_party/JUCE/LICENSE.md`. Trademark and product-name usage is covered by
[NOTICE.md](NOTICE.md).

The Windows installer includes the build sources in `Program Files\Zenoclone\Source`.
Copy that directory to a writable location, extract `JUCE-9.0.7.zip` there
to restore `third_party/JUCE`, and run the Release build above.
To package a clean Git checkout after building, run:

```powershell
git archive --format=zip -o build/JUCE-9.0.7.zip HEAD third_party/JUCE
iscc ZenocloneSetup.iss
```
