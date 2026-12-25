<div align="center">

# BeatBangerAuto Rework

### *The Ultimate Hands-Free Experience for Beat Banger*

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](https://opensource.org/licenses/MIT)
[![Platform](https://img.shields.io/badge/Platform-Windows%20%7C%20Linux%20%7C%20macOS-lightgrey.svg)](#desktop-platforms)

[Download Latest Release](https://github.com/AmphibiDev/BeatBangerAuto-Rework/releases/latest) | [Report a Bug](https://github.com/AmphibiDev/BeatBangerAuto-Rework/issues)

---

![BeatBangerAuto Interface](./resources/images/preview.png)

</div>

## What is BeatBangerAuto?

BeatBangerAuto is a powerful and one-click autoplay utility that lets you enjoy Beat Banger hands-free on any level or mod вЂ” without blocking your after-level rewards.

## Key Features

- **Perfect Accuracy** - Hit every note perfectly
- **Reward Preservation** - Keeps all rewards and progression after each level
- **Universal Compatibility** - Works with any level, including custom mods
- **Multi-Resolution Support** - Works with different screen and game resolutions
- **Difficulty Modes Support** - Compatible with fast notes, disappearing notes, and all in-game modes
- **Update notifications** - Checks for a newer stable GitHub release once at startup
- **Pattern Scanning** - Uses advanced memory scanning, no manual updates needed
- **One-Click Activation** - Simple interface for instant autoplay

## Installation & Usage

### Quick Start

1. **Download** the latest version from [Releases](https://github.com/AmphibiDev/BeatBangerAuto-Rework/releases/latest)
2. **Launch** Beat Banger (if not already running)
3. **Run** BeatBangerAuto for your platform
4. **Click** the large star button on the right
5. **Wait** until you see the text: `Autoplay is active`
6. **Select** your desired level in-game
7. **Enjoy**!

## Desktop platforms

| Platform | Release download | Launch |
| --- | --- | --- |
| Windows x64 | `BeatBangerAuto-Windows-x64.exe` | Double-click the EXE. |
| Windows ARM64 | `BeatBangerAuto-Windows-arm64.exe` | Double-click the EXE. |
| Linux x86-64 | `BeatBangerAuto-Linux-x86_64.AppImage` | Allow execution once, then open the AppImage. |
| Linux ARM64 | `BeatBangerAuto-Linux-arm64.AppImage` | Allow execution once, then open the AppImage. |
| macOS 14+ Intel and Apple silicon | `BeatBangerAuto-macOS-Universal` | Allow execution once, then launch the binary. |

Choose the download for your CPU. The macOS executable covers both Intel and Apple silicon. Windows and Linux ARM64 game compatibility still needs testing on real hardware.

Start Beat Banger separately. The game must have a compatible Godot data pack. Rework checks the executable, an adjacent `.pck` file, or the app's `Contents/Resources` directory.

### Linux

Run `uname -m` to check your CPU. For `aarch64`, replace `x86_64` with `arm64` in both commands.

```sh
chmod +x BeatBangerAuto-Linux-x86_64.AppImage
./BeatBangerAuto-Linux-x86_64.AppImage
```

The AppImage includes Qt and targets native Linux game builds. If FUSE is unavailable, add `--appimage-extract-and-run` to the command. The system must allow access to the running game. [Linux Yama](https://docs.kernel.org/admin-guide/LSM/Yama.html) may restrict access even for applications running as the same user. Rework reports access errors and leaves system settings unchanged.

### macOS

The release is a single Universal Mach-O executable for Intel and Apple silicon. Qt, QML and the application resources are linked into the executable. Start it from Terminal in the download directory.

```sh
chmod +x BeatBangerAuto-macOS-Universal
./BeatBangerAuto-macOS-Universal
```

The executable opens the Qt window. When opened from Finder it may also open Terminal. The workflow uses ad hoc signing. Without Developer ID signing and notarization, macOS may block launch. The [Debugging Tool entitlement](https://developer.apple.com/documentation/bundleresources/entitlements/com.apple.security.cs.debugger) cannot grant access to a protected game that disallows debugging.

### Native builds

Install Qt 6.8 or newer with Quick, Widgets and Network, a C++17 compiler and CMake. On macOS, use CMake 3.21.1 or newer and a static Qt kit. With a shared Qt kit, configure with `-DBEATBANGER_MACOS_STANDALONE=OFF` for a development app bundle.

To reproduce the standalone release on a Mac with Xcode, Ninja, CMake and PowerShell 7 installed, run the following from the repository root.

```sh
pwsh -File packaging/static-qt.ps1 -Version 6.11.2 -Prefix "$HOME/QtStatic"
"$HOME/QtStatic/bin/qt-cmake" -S . -B build-mac -G Ninja -DCMAKE_BUILD_TYPE=Release \
    '-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64' -DCMAKE_OSX_DEPLOYMENT_TARGET=14.0 \
    -DBEATBANGER_MACOS_STANDALONE=ON -DBUILD_TESTING=ON
cmake --build build-mac --parallel 3
ctest --test-dir build-mac --output-on-failure
mkdir -p release
bash packaging/macos/standalone.sh build-mac/BeatBangerAuto-macOS-Universal release/BeatBangerAuto-macOS-Universal
```

For a standard local build, use the Qt kit for your platform.

```sh
qt-cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
cmake --install build --config Release --prefix dist
```

`SessionTests` creates a small child process and checks its PID before testing autoplay and restoration. It skips the test if another copy of Beat Banger is running or if macOS denies access. A skipped test leaves runtime support unverified.

## Supported Versions

BeatBangerAuto Rework supports compatible **Legacy, Demo and Release** builds.

For a complete list of tested versions, check the [supported versions sheet](https://docs.google.com/spreadsheets/d/e/2PACX-1vRdfOn-dYrf2Dup2ROyMIACQeno5k1aMsItb5RdtueNqjJVRv209OaGDlvkP1J2jBoUzf1x4eBTvoB3/pubhtml).

## Updates

No companion configuration files are needed. At startup the app checks the latest published GitHub release in the background. If a newer version is available, you can open the release page. Downloads and installation are manual. Launch with `--offline` to skip the check.

## Publishing a release

Publish a GitHub release from a commit that includes `.github/workflows/desktop.yml`. Use a numeric tag starting at `v0.7.1`, for example `v0.7.2` or `v0.8`. For a GitHub prerelease, a suffix such as `-rc.1` is allowed and only the numeric part is embedded. The workflow embeds the numeric version from the tag, builds and tests all three platforms, then uploads the five downloads listed above. A rerun replaces matching assets. Other attachments are left alone. GitHub also provides its standard source archives.

Use **Actions → Desktop releases → Run workflow** to test packaging without publishing. Manual runs use the version in `CMakeLists.txt`. The Windows and Linux jobs use separate x64 and ARM64 runners and check each executable’s architecture before upload. The first Windows and macOS builds compile static Qt from source. The macOS job checks both architectures, rejects dependencies outside the system libraries and launches the executable in an isolated directory. Running the workflow on the default branch can warm the cache for release builds.

Repositories with [immutable releases](https://docs.github.com/en/code-security/concepts/supply-chain-security/immutable-releases) must attach assets before publishing. In that case, use a manual build and attach its five files to the draft.

## Troubleshooting

<details>
<summary>Common Issues & Solutions</summary>

### "Autoplay is not working"
- Ensure that multiple instances of Beat Banger are not running
- Run both programs under the same user account
- Check the platform-specific requirements above

</details>

---

<div align="center">

в­ђ If you find this useful, please star the repository!

</div>
