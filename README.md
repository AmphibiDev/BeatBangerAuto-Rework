<div align="center">

# BeatBangerAuto Rework

One-click autoplay for **Beat Banger** on Windows, Linux and macOS.

[![Latest release](https://img.shields.io/github/v/release/AmphibiDev/BeatBangerAuto-Rework?label=release&color=f5b942)](https://github.com/AmphibiDev/BeatBangerAuto-Rework/releases/latest)
[![Desktop builds](https://github.com/AmphibiDev/BeatBangerAuto-Rework/actions/workflows/desktop.yml/badge.svg?branch=main)](https://github.com/AmphibiDev/BeatBangerAuto-Rework/actions/workflows/desktop.yml)
[![MIT license](https://img.shields.io/badge/license-MIT-64748b)](LICENSE)

<img src="resources/images/preview.png" width="380" alt="BeatBangerAuto window with the star button on the right">

Works with compatible **Legacy**, **Demo** and **Release** builds. [See tested versions][versions]

</div>

## Download

Choose one file for your system. No installer or configuration file is needed.

| Platform | Latest download | First launch |
| :--- | :--- | :--- |
| **Windows** | [x64 EXE][win-x64] &middot; [ARM64 EXE][win-arm] | Double-click the EXE. |
| **Linux** | [x86_64 AppImage][linux-x64] &middot; [ARM64 AppImage][linux-arm] | Allow execution, then open the AppImage. |
| **macOS 14+** | [Universal DMG][mac] | Open the DMG and drag BeatBangerAuto to Applications. |

For Intel or AMD, choose **x64** or **x86_64**. For Snapdragon or AArch64, choose **ARM64**.

## Quick start

1. Open Beat Banger and BeatBangerAuto in either order.
2. Click the **star** to enable autoplay.
3. When you see **Autoplay is active**, select a level in the game.

Click the star again to play manually. Autoplay turns off when the game closes.

## Guides and support

<details>
<summary><strong>Linux and macOS launch instructions</strong></summary>

**Linux** downloads show the platform in GitHub Assets. The saved filename contains just the app name, architecture and extension. The app requires glibc 2.35 or newer. Open a terminal in the download folder and run `uname -m` to check your architecture. If it reports `aarch64`, replace `x86_64` with `aarch64` in both commands.

```sh
chmod +x BeatBangerAuto-x86_64.AppImage
./BeatBangerAuto-x86_64.AppImage
```

If FUSE is unavailable, add `--appimage-extract-and-run` to the second command.

**macOS** uses one DMG for Intel and Apple silicon. Open it, drag BeatBangerAuto to Applications, eject the disk image and open the app from Applications.

The app is ad hoc signed. macOS may block it because it lacks Developer ID signing and notarization.

</details>

<details>
<summary><strong>Troubleshooting</strong></summary>

**Stuck on `Waiting for a game` or `Game Version: Not Detected`?**

- Run one copy of Beat Banger and open the main menu.
- Check the [tested versions][versions]. If your game uses a separate `.pck` file, keep it in its original location.
- On Linux, use the native game build. In-game support on macOS and ARM64 is experimental.

**Access denied?**

Run both programs under the same user account. Linux process restrictions and macOS app protections can prevent access to the game.

[Report an issue][issues] with your OS, CPU architecture, game version and the exact message you see.

</details>

<details>
<summary><strong>Updates and offline use</strong></summary>

BeatBangerAuto checks [GitHub Releases][releases] at startup and lets you know when an update is available. Replace your executable with the latest download to update. Use `--offline` to skip the check.

</details>

<details>
<summary><strong>Build from source</strong></summary>

Use a C++17 compiler, CMake 3.18+ (3.21.1+ on macOS) and Qt 6.8+ with Quick, Widgets and Network. On macOS, use a static Qt kit. For a development app bundle with shared Qt, add `-DBEATBANGER_MACOS_STANDALONE=OFF` to the first command.

```sh
qt-cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

The [desktop workflow](.github/workflows/desktop.yml) contains the packaging steps for all five downloads.

</details>

[win-x64]: https://github.com/AmphibiDev/BeatBangerAuto-Rework/releases/latest/download/BeatBangerAuto-Windows-x64.exe
[win-arm]: https://github.com/AmphibiDev/BeatBangerAuto-Rework/releases/latest/download/BeatBangerAuto-Windows-arm64.exe
[linux-x64]: https://github.com/AmphibiDev/BeatBangerAuto-Rework/releases/latest/download/BeatBangerAuto-x86_64.AppImage
[linux-arm]: https://github.com/AmphibiDev/BeatBangerAuto-Rework/releases/latest/download/BeatBangerAuto-aarch64.AppImage
[mac]: https://github.com/AmphibiDev/BeatBangerAuto-Rework/releases/latest/download/BeatBangerAuto-macOS-Universal.dmg
[versions]: https://docs.google.com/spreadsheets/d/e/2PACX-1vRdfOn-dYrf2Dup2ROyMIACQeno5k1aMsItb5RdtueNqjJVRv209OaGDlvkP1J2jBoUzf1x4eBTvoB3/pubhtml
[releases]: https://github.com/AmphibiDev/BeatBangerAuto-Rework/releases/latest
[issues]: https://github.com/AmphibiDev/BeatBangerAuto-Rework/issues/new
