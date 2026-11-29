---
id: desktop
title: Background service and data
description: Keep the Hub available and locate its local annotations and Skills.
section: Using CyMCPHub
order: 3
revision: 6
kind: guide
parent: welcome
previous: assistant#skills
next: troubleshooting#inventory
---

## Keep the Hub available {#background}

When the tray icon is available, closing the main window keeps the Hub running. The tray menu reopens the main or assistant window, enables startup at sign-in and quits the app. `--tray` starts with the main window hidden. Ubuntu desktops need an AppIndicator host and `libayatana-appindicator3-1` to show the icon.

In **Settings**, **Start at login** launches the Hub at sign-in; **Start with the app** starts its HTTP service when the Hub launches. Choose both if you want that service available after sign-in. The MCP inventory refreshes every minute by default, including while hidden in the tray; change the refresh interval in **Settings**. These settings do not control a separate stdio process started by another client.

## Find the data folder {#data}

| Platform | Default |
| --- | --- |
| Windows | `%LOCALAPPDATA%\CyMCPHub` |
| Linux | `$XDG_DATA_HOME/cymcphub` or `~/.local/share/cymcphub` |
| macOS | `~/Library/Application Support/CyMCPHub` |
| Managed portable (Windows/Linux) | `UserData` beside the executables |

The desktop window and stdio server share annotations and Skills in this directory. Installed and development builds accept `CYMCP_HUB_DATA` to use another folder. A managed portable always uses its own `UserData`. The journal is kept in memory for the current process.

## Install or update CyMCPHub {#updates}

On Windows x64, close the Hub and back up its data folder before a first migration. Run the offline CyInstaller setup for your account. Use the new suggested `CyMCPHub-CyInstaller` directory or another empty directory. A first setup cannot use a directory occupied by Inno Setup or a portable copy. Settings, annotations and skills stay in the [data folder](doc:desktop#data). Verify the new installation before removing the former one.

1. In a managed installation, use **Updates → Check for updates**. CyInstaller uses the configured channel. Automatic checks follow the engine’s interval.
2. Select **Download update**. CyInstaller checks the configured public GitHub release over HTTPS and verifies SHA-256 integrity. Version 0.3.5 explicitly uses GitHub mode without an Ed25519 publisher signature.
3. Save your changes and select **Quit and update**. CyInstaller waits for the Hub to close, then relaunches it. After an update it tracks successful startup and can offer to restore the previous version.

On Ubuntu 24.04 x64, choose the `.run` setup for a user installation, or install the downloaded `.deb` with `sudo apt install ./CyMCPHub-0.3.5-linux-x64.deb`. Make the `.run` executable before launching it. The system's libcurl remains required. A `.deb` update downloads and verifies the GitHub package, then delegates installation of that local file to APT with administrator rights. No publisher APT repository is added. Both formats use the same in-app update controls. The macOS build target has no CyInstaller updates.

Online updates require a complete release that can be downloaded without signing into GitHub. Install a portable copy or repair a missing engine with the offline setup. **Success:** the Hub relaunches with the expected installed version and your annotations and Skills remain available. If updates are unavailable, see [update troubleshooting](doc:troubleshooting#updates).

The setup no longer enables sign-in startup by default. Set that preference in **Settings** after installing. When migrating from Inno Setup, disable the old copy's startup entry before retiring it, then enable startup in the new copy if desired.

## Use an autonomous portable copy {#portable}

Download the user-facing `*-portable.zip`, extract it completely and open the Hub inside it. Keep `_cyinstall`, `UserData` and all runtime files together. The `*-portable-payload.zip` is an updater asset, not the initial archive to extract for use.

Each copy stores settings, annotations, Skills and service credentials in its own `UserData`. Move the whole folder while the Hub and updater are closed. Its update controls use that copy's `_cyinstall` engine and preserve its data during update or rollback, without registering an installation or changing another copy. Startup at sign-in is unavailable in portable mode. If two copies host HTTP services, choose different ports.

Provider accounts and inventory sources still refer to your external clients. On Windows, the portable HTTP credential is encrypted for the Windows account; on another computer/account, recopy the generated client configuration if the credential changes.

For an older unmanaged portable, extract the new archive into a separate folder. With the old Hub closed, copy the desired settings, annotations and Skills from its previous data folder into the new `UserData`; do not copy updater state. Verify the new copy before removing the old one.

## Migrate a local Ed25519 installation {#trust-migration}

The previously prepared local 0.3.4 installer used Ed25519. An installation that adopted that policy refuses an ordinary downgrade to GitHub mode. This is expected even when the application ID is unchanged. Public releases through 0.3.3 used the older installer.

Back up the [data folder](doc:desktop#data) and close the old copy. For an installed copy, use its existing uninstaller while retaining configuration and data, then install 0.3.5 into a separate empty directory; the old CyInstaller registration must be removed normally before reusing the same application ID. Alternatively, extract the managed portable archive separately. Reuse the existing installed data paths, or explicitly copy portable data into `UserData`, then verify the new version and retained data. Keep the backup and previous trusted installer for recovery; never erase or edit a trust receipt to force an update.

## Application licence {#license}

CyMCPHub is distributed under the GNU General Public License, version 3 only (`GPL-3.0-only`). The `LICENSE` file at the root of each package contains the terms. The package also includes the individual notices for its dependencies.
