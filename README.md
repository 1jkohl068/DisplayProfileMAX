# What is DisplayProfile MAX?

DisplayProfile MAX is a lightweight Windows utility that lets you switch between custom desktop configurations with a single keyboard shortcut. Whether you're gaming at your desk, playing from the couch, working, or watching movies, DisplayProfile MAX can automatically configure your monitors, audio output, Bluetooth devices, and running applications to suit your needs. Create, customize, and share profiles while keeping resource usage minimal.

**Windows 11 x64** · [Downloads](https://github.com/1jkohl068/DisplayProfileMAX/releases) · [Source license](LICENSE)

> [!IMPORTANT]
> **Beta 0.11.0 adds Conditions.** Automatically switch profiles based on apps, controllers, time, displays, audio and power. This beta supersedes RC1–RC4.
>
> **[Download Beta 0.11.0 for Windows 11 x64](https://github.com/1jkohl068/DisplayProfileMAX/releases/tag/v0.11.0-beta)**

[Full changelog](RELEASE-0.11.0.md) · [Testing checklist](PREVIEW.md) · [Report bugs/request features](https://forms.gle/aQJszEdCQRHU16uD6)

**Upgrading from RC1–RC3?** Back up settings first. Download the beta directly or use **Settings → Check for updates** to install RC4, then check again from RC4 for the beta. RC4 only bridges the numbering change. Old builds may be unable to read newer profile and backup formats.

**[Download the portable ZIP](https://github.com/1jkohl068/DisplayProfileMAX/releases/download/v0.11.0-beta/DisplayProfileMAX-Beta-0.11.0-portable-win64.zip)** · Extract everything into a writable folder and open **DisplayProfileMAX.exe**. Keep both programs and **Portable.txt** together. No setup or administrator rights are needed to run the app. Profiles and settings stay in the adjacent **Data** folder. To move profiles from an installation, use Settings → Backups & imports → Back up settings, exit the installed tray app and use Settings → Backups & imports → Restore backup in the portable copy. Portable mode ignores sign-in registration and does not register file associations. Keep a private copy of your Data folder before moving or updating.

[Verify downloads and rebuild](BUILDING.md) · [Windows permissions](PERMISSIONS.md) · [Report a security issue](SECURITY.md)

## Features

- **Conditions** — drag any of 23 conditions from the searchable sidebar into a named configuration. Combine them with AND or OR, test the result and toggle saved configurations independently. The tray monitors enabled rules while the editor is closed. [Examples and advanced options](RELEASE-0.11.0.md).

- **Quick editing** — select a profile, then click a listed action or choose Edit profile. Expand a category on the right or search by action, description or category. Checkmarks show which actions are configured. Save or save and apply from any editing page.
- **Appearance** — Dark mode is the initial theme. Settings → General changes the editor, prompts and tray menus between light and dark. Windows controls its own file pickers and notifications.
- **Taskbar visibility** — Add action → Apps & windows lets you choose Hide, Show or Leave unchanged for each existing Windows taskbar. Undo, reset and normal tray exit attempt to restore affected bars. Windows can recreate them after display changes.

- **Switching** — right-click the tray icon to switch. Repeat the active profile’s keyboard shortcut to apply Default. Both options start enabled. Assign Undo last switch in Shortcuts to recover the previous state once per switch.
- **Profile management** — duplicate an existing profile or back up and restore all settings under Settings → Backups & imports. Only restore your own trusted `.dpbackup` files. They can include executable paths, URLs and automatic script actions.
- **Steam Controller** — enable detection in Settings and select profiles for connection and disconnection through the 2026 Puck. Each selection starts at None. For the first three seconds after starting the app or enabling detection, the tray learns the current controller state without applying a connection or disconnection profile.

- **Profile builder** — use Settings → Guided Steps to choose your steps. Choose Guided step order and drag a step or use Alt + Up / Down. Review every change before saving. Apply immediately is optional.
- **Displays** — select connected screens, turn others off and choose the primary monitor. DisplayProfile MAX uses local positions and display modes. Changed layouts have a 15-second confirmation timer by default. Re-enable it in Settings after choosing Don’t show this again.
- **Bluetooth and sound** — reconnect a paired device and switch playback and communications output.
- **Explorer protection** — built-in close actions check the Windows desktop and taskbar process IDs. DisplayProfile MAX never automatically relaunches Explorer.
- **Restore previous displays** — Default uses this when no screens were selected. The first display-changing profile away from Default saves the local layout before switching. Later switches preserve that restoration point across restarts. Other profiles start on Leave unchanged. You can always save a fixed selection in Default.
- **App override** — off by default under Settings → General. Turn it on to reapply the active profile’s verified display layout after Windows reports a change. Turn it off to allow manual changes. Undo, Reset and Extend all displays suspend enforcement.
- **Restore default displays on shutdown (Experimental)** — off by default. Windows can end the session before the request finishes. Run at sign-in for automatic recovery. This option applies only display layout, never scripts, apps or other profile actions.
- **Display stabilization** — optionally wait for five matching display readings before continuing a switch. Off by default. A failed or interrupted display change or a detected shell interruption can enable it with a notification. See [how detection works](RELEASE-0.9.6.md).
- **Applications** — choose running programs or browse for an executable. Open an app once, close its windows or quit the whole app. Inspect grouped processes and optionally enable force termination.
- **Steam** — open or close Steam, enter or exit Big Picture and return to the previous profile with a shortcut.
- **Shortcuts and recovery** — check conflicts in Shortcuts and restore supported pre-switch settings from the tray menu or keyboard.
- **Sharing** — export individual profiles, preview imports and optionally open `.dpmax` files from Explorer.
- **Tray and setup** — close the editor while shortcuts keep working. Choose the installation folder, run at sign-in, edit the default profile, check for updates or reset all profiles.

### Optional steps

**Settings → Guided Steps** lets you toggle guided steps by category. New installations start with all optional steps off. After naming a profile, press Next to see four suggestions or choose any feature from the right sidebar. Saved step choices carry over on upgrade. Conditions and delays appear just before Review. Changing the guided steps leaves your profiles intact.

Expand any category on the right while creating or editing a profile to choose another action. **Settings → Integrations** controls whether Wallpaper Engine appears. **Settings → Steam & controllers** contains the connection and disconnection profile assignments.

| Step | What you can do |
| --- | --- |
| Automatic app switching | Switch when a specific program starts or exits. The tray checks every two seconds. |
| Window positioning | Remember the size and position of the first matching visible window and restore it when the profile runs. |
| HDR | Request HDR on or off for a supported monitor. |
| Display modes and scaling | Set resolution, refresh rate, orientation and scale in Windows, then save the current mode for a monitor. |
| Microphone | Choose the default recording and communications input. |
| Per-app volume | Set the volume of an application's active playback sessions. |
| Controller shortcuts | Assign a supported XInput button combination. Games still receive the buttons. |
| Power plan | Select an installed Windows power plan. |
| Custom scripts | Run a trusted PowerShell or batch file under your Windows account. |
| RGB lighting | Load an OpenRGB lighting profile using a separate OpenRGB installation. |
| Daily schedule | Apply a profile at a local time while the tray app is running. |
| Monitor brightness | Set brightness on an external monitor with DDC/CI enabled. |
| Stream Deck | Save the profile, choose **Edit → Create Stream Deck shortcut** and assign the resulting shortcut to **System → Open** in Stream Deck. |
| Profile cycling | Press **Ctrl + Shift + F9** to advance through included profiles in list order. |
| Do not disturb | Toggle notifications through the English Windows 11 Settings interface. This opens Settings. |
| Streaming mode | Open a URL in the default or chosen browser, optionally requesting fullscreen with F11. |
| Screen timeout | Set the active plan’s AC and battery display timeout in minutes. Zero means Never. |
| Action delays | Wait up to one hour before individual actions. |
| Temporary profiles | Automatically undo after 1 to 1,440 minutes unless another profile runs. |
| Light and dark mode | Set Windows and app colors. |
| Night light | Toggle the filter through English Windows 11 Settings. |
| Wallpaper Engine | Enable in Settings first. Pick a named screen and choose an installed wallpaper by thumbnail or remove its wallpaper. Pause, resume, mute, unmute and hiding icons are global controls. |
| Display detection profile switching | Run a profile when a specific screen connects or disconnects. |
| Apply profile | Run another saved profile after the current one. The last profile reached becomes active. Missing profiles and cycles are blocked. |
| Conditional actions | Gate individual actions on an app, display or AC/battery state. |

Saving a trigger starts monitoring it. Hiding a step changes the builder only. To stop a saved automation, edit the profile and remove its rule.

## Resource usage

| State | Memory | CPU | VRAM |
| --- | ---: | ---: | ---: |
| UI open | 5 MB | 0% | 0 MB |
| UI closed, tray app running | 2 MB | 0% | 0 MB |

These are earlier idle observations supplied by the project owner, not benchmarks for Beta 0.9.6. Memory varies with devices, loaded components, active triggers and recent actions. The wallpaper thumbnail browser runs only in the editor.

## Privacy and permissions

- **Local storage.** The wallpaper picker reads local Steam library locations, project metadata and preview images.  Profiles, shortcuts, builder preferences, display settings and the startup snapshot live under `%LOCALAPPDATA%\DisplayProfileMAXData`. Exports are readable files that may include your Windows username in paths, device identifiers, app names and script locations. Review them before sharing.
- **Installed apps.** The picker reads local Start menu shortcuts and App Paths registrations only when requested. The inventory stays in memory, is never logged or sent anywhere, and is discarded when the picker closes. Selected paths in profiles and backups can reveal your Windows username.
- **Windows access.** DisplayProfile MAX queries displays, paired devices, audio endpoints, running apps, window information and power plans for the features you use. It can change settings, launch or close programs and move windows. Do not disturb uses Windows UI Automation to find the Settings toggle.
- **Input.** Windows registers global shortcuts. DisplayProfile MAX does not record what you type, capture screen contents, record audio or video, or read browser history. XInput button checks require a saved controller rule. Optional Steam Controller detection listens for Valve HID connection and state reports without storing button history.
- **Local diagnostic log.** Enabled by default. Open **Settings → Help & diagnostics → Show log in Explorer** to select diagnostics.log. Review it before sharing. The log includes timestamps, profile indexes, actions, display configuration requests, process IDs, results, switch duration, Windows build, architecture, logical CPU count, graphics vendor, display count, system DPI, RAM load and tray/editor memory usage. No full app paths, script contents or streaming URLs are logged. The current and previous logs are each limited to 1 MiB in the data folder. Disable logging in Settings and exit the tray app before deleting `diagnostics.log` and `diagnostics.log.old`. A separate display interruption marker supports stabilization even with logging off. Review logs before sharing.
- **Network.** There is no account, analytics, telemetry or cloud profile sync. **Settings → Check for updates** contacts GitHub, which receives standard connection information including your IP address. Downloads require your approval. DisplayProfile MAX does not upload profiles or process lists. Apps, scripts and external tools you run have their own access and network behavior.
- **Trust.** Only import profiles you trust. Review executable paths before applying one. Imports strip scripts, custom browser executables, Wallpaper Engine commands, chains, RGB commands, automatic triggers, controller shortcuts, cycling and Stream Deck activation. Force rules become window-only close requests. Locally configured scripts can access anything your account can access.

## Before installing

Exit the old tray app and back up your data folder before testing this unsigned beta. Older versions cannot read profiles saved with the new optional actions. The installer and both programs are built from this repository.

Use **Profiles** for switching and editing, **Shortcuts** for key assignments and **Settings** for Guided Steps, integrations, backups and diagnostics. Select **…** beside a profile to duplicate, export or delete it. Profile exports use a filename based on the profile name. Full backups include the local date and time.

## Get started

1. Run **DisplayProfileMAXSetup.exe**. Choose an installation folder or keep the default `C:\Program Files\DisplayProfile MAX`. Browse appends a DisplayProfile MAX subfolder. You can edit the final path. Approve the Windows elevation prompt if the folder requires it.
   - Select **Start DisplayProfile MAX when I sign in** for automatic startup.
   - Select **Open .dpmax files with DisplayProfile MAX** to open profiles from File Explorer. If Windows already has a different default, use **Open with** and select DisplayProfileMAX.UI.exe in the installation folder.
   - Setup adds a Start menu shortcut. Run setup again to update or remove the program.
2. Click the tray icon and choose **Create new profile**. Name it and optionally assign Ctrl + Alt with a letter or number.
3. Choose any display, Bluetooth, sound, app or Steam actions you want. On the review screen, check **Apply immediately after saving** to switch as soon as the save succeeds. This is unchecked on each visit. Otherwise click **Apply** or double-click the profile when ready. You can close an unchanged draft without a discard prompt.
4. Close the editor. DisplayProfileMAX.UI.exe exits and DisplayProfileMAX.exe continues listening for shortcuts. Right-click the tray icon and choose **Exit DisplayProfile MAX** to stop both.

The first profile is always the default. With no saved restoration point it initially leaves the desktop alone. Editing it changes what will run at sign-in when startup is enabled. Launching from Start opens the editor. The selected profile identifies the last selection, not a live reading of Windows settings. If Default has no saved layout, returning to it restores the screens and primary display in use before the tray session’s first profile layout change. Choose a specific layout in Default to override that behavior. Other empty profiles leave settings as they are unless automatic Big Picture exit is enabled.

## Reset all functions

Press **Ctrl + Alt + F11** or right-click the tray icon and choose **Reset all functions** to restore supported settings from immediately before the last profile switch. The main window shows your current shortcut. Change it in **Shortcuts**. A pending display confirmation or action delay can be cancelled with the same command.

Reset and Undo last switch use the same one-step snapshot. It lasts until another switch, recovery, backup restore or tray exit. Opening and closing the editor leaves it intact. With no switch to undo, Reset makes no changes. It never deletes profiles or shortcuts. **File → Delete all profiles** is the separate command for clearing saved profiles.

- DisplayProfile MAX keeps its startup diagnostics in `startup-displays.bin` and `startup-functions.dat`. The one-step undo snapshot stays in memory. A separate local display restoration point persists across restarts. Recovery covers display arrangements, Windows audio defaults, power settings, compatible displays, Bluetooth devices, Steam and supported application state.
- Recovery can request a normal close for apps it launched and reopen programs it closed. It cannot recover documents, arguments or lost work. Reset never force-quits an app. Automatic app triggers ignore changes during recovery and for five seconds afterward.
- Steam state detection and connection recovery depend on the client and hardware. Classic Bluetooth disconnections can require manual action. Scripts have no general undo operation. Restore OpenRGB and Wallpaper Engine manually. Close browser tabs yourself. Screen timeouts and Windows color settings are tracked in memory. Night light is sampled on first use. Open **Last switch warnings** in the tray for problems.
- Windows controls scaling. DisplayProfile MAX checks the restored settings and attempts to return to the preceding layout if verification fails. If monitors were unplugged, reconnect them. **Extend all displays** in the tray and Windows' **Win + P** are fallback options.
- If startup capture fails, DisplayProfile MAX reports the problem and skips the sign-in profile. Restart the tray after checking your displays.

## Shortcuts

Open **Shortcuts**. Every profile is listed below the system actions, including those marked **Unassigned**. Select an action or profile, choose modifiers and a key, and click **Save shortcut**. For recovery, **Default** selects Ctrl + Alt + F11. Extend and Undo last switch start unassigned. Return from Big Picture defaults to Ctrl + Alt + F10 and is active when a profile opens Big Picture.

DisplayProfile MAX rejects duplicate combinations, reserved keys and plain typing keys. It asks Windows to register a replacement before releasing your existing shortcut. Shortcuts already taken at startup are marked unavailable. Other apps can still use private or game-specific input handlers that Windows cannot report. Profile keys travel with exports. Recovery and other system shortcuts stay on this PC in `%LOCALAPPDATA%\DisplayProfileMAXData\shortcuts.dat`.

## What profiles can do

- **Displays** lists connected screens reported by Windows, including available disabled targets. Select **Use selected displays**, check the monitors you want enabled, then use the **Primary display** dropdown. You can also select a row and click **Make primary** to enable that display and set it as primary. **Windows now** shows the current desktop. **This profile** previews the result. All unchecked screens will be disabled. Select **Leave unchanged** to preserve the current desktop. Use **Refresh** after plugging in or waking a monitor. A sleeping display that stops reporting its connection may be missing.
- **Placement and modes** use the current Windows arrangement and the last observed positions of disabled monitors. Changing the primary translates the origin while keeping relative offsets. Enable each monitor once in Windows while DisplayProfile MAX is running. If a monitor is missing, positions overlap or Windows rejects a gap, the switch can fail. DisplayProfile MAX checks the result and requests rollback if it differs. Scale changes use an undocumented Windows interface and may be unavailable on some systems.
- **Bluetooth** tries to reconnect a paired device before switching sound. Prefer the audio entry for headphones. The classic entry requests supported installed services, which may have no effect if already enabled. Controllers may need waking or manual connection. LE-only devices may be absent. Check the tray menu for warnings.
- **Sound** changes playback and communications defaults through Windows' undocumented PolicyConfig interface. Connect the device before configuring its output and use Refresh devices.
- **Apps** opens a searchable list of running programs for Open app and Close app. Programs with visible windows appear first, followed by background apps. Use **Show processes** to inspect process IDs and paths. Close app groups matching instances and qualifying helpers under the main app. Check the path below the list, then double-click a row or choose **Select app**. Choose **Installed apps** to find desktop programs that are closed. Some launchers, Store apps and shortcuts with arguments may be missing. Use **Refresh** to rescan or **Browse for .exe...** to choose a file manually.
- **Open app** lets you select a command and check **Bring this app to the foreground if already running**. Windows may deny focus or an app may have no visible window. Eligible hidden and minimized windows are restored. For Steam, Open app also requests the main window when the client is in the tray, even without the foreground checkbox. It can request the Library if the main window stays hidden. DisplayProfile MAX checks the current Windows session before each launch, including tray apps. It compares full paths and, when available, file identities. A different program with the same filename in another directory can still open. If Windows blocks a matching process lookup, DisplayProfile MAX skips the launch and reports a warning. Repeated launches are suppressed for five seconds while an app starts. If an app uses a separate launcher that exits, choose the actual running program from the list.
- **Close app** defaults to **Fully close application**. Select the rule to change its close method. **Close window** lets the app stay in the tray. **Fully close application** requests a normal exit, then checks for surviving or restarted processes. Turn on the optional force fallback only if you accept losing unsaved work. **Force terminate application** skips the normal exit attempt.
- Grouping uses full executable paths in the current user session. Different executables must also have a matching parent chain, installation folder and matching product and company metadata. Windows components, known shared hosts and unverifiable processes are skipped. If Discord changes its folder, a saved app rule can follow a single active classic or Phoenix version in the same local Discord installation. If multiple candidates are found or you use a different installation, select the running app again. Legacy force actions remain path-specific. See the [release notes](RELEASE-0.9.6.md) for limits and compatibility.
- **Steam and Big Picture** lets a profile open or close Steam, enter or exit Big Picture, or leave Steam unchanged. Closing Steam requests a normal client exit and can interrupt games. With an Open Big Picture profile configured, Ctrl + Alt + F10 reapplies the previous profile.
- **Settings → Steam & controllers** starts off. Turn it on to exit Big Picture when switching directly from an Open Big Picture profile to one set to Leave unchanged. Explicit Steam actions take priority.
- **Steam Input** users can assign a DisplayProfile MAX keyboard shortcut to a controller button in Steam's layout editor. DisplayProfile MAX does not modify Steam layouts or read account credentials.

## Apply another profile

Select the starting profile, choose **Add an action → Apply profile**, select another saved profile and click **Add profile**. You can also use **Advanced → Apply profile** in the editor. Add multiple profiles in the order you want them to run. Review the sequence and save.

For example, a TV profile can switch displays and audio first, then apply a Movie profile that opens your browser. The last profile reached is shown as active. Conditions can skip a destination and Action delays can pause before the handoff. Undo last switch restores supported settings from before the sequence. A chain cannot loop or run more than 64 profiles.

## Updates

Choose **Settings → Check for updates**. Beta 0.11.0 ignores the superseded RC1–RC4 builds and checks for newer betas, future candidates and stable releases. Stable versions check only stable releases. This contacts GitHub for [1jkohl068/DisplayProfileMAX](https://github.com/1jkohl068/DisplayProfileMAX/releases). No scheduled checks run in the tray. Portable copies offer to open the release page for a new ZIP. Exit the tray app and update both executables together, preserving Portable.txt and Data. For installed copies, if you approve a newer build, DisplayProfile MAX downloads the installer over HTTPS, checks the SHA-256 digest provided by GitHub, opens setup and requests that the tray app exit. Choose **Update** in setup. If the tray is busy, finish the switch and exit from its menu first. A cancelled setup leaves the installed version in place. Reopen it from Start.

After a successful update, the installer opens the editor in front and starts the tray core. It does not leave the editor permanently on top.

For maintainers, publish beta releases as GitHub prereleases with tags such as `v0.9.6-beta` and stable releases with tags such as `v1.0.0`. Attach the standalone `DisplayProfileMAXSetup.exe` asset. The updater rejects missing or mismatched installer digests. The build is unsigned.

## Moving existing profiles

Before changing installations, export each profile and disable sign-in startup in your previous app. Exit its tray process. In DisplayProfile MAX, use **Edit → Import** and choose **Older exports (all files)** in the file picker. Select one exported profile, review the actions and save. Recreate trusted automation and script actions locally. Re-export as `.dpmax` for Explorer support.

This installation uses a separate settings directory. It leaves previous installations and their data untouched.

## Save and restore

Select a profile and choose **Export** to save one .dpmax file. Click **Import** or double-click a registered file in Explorer. Both show **Do you really want to import this profile?** with a scrollable summary of the requested shortcut, screens, devices, Steam actions and app paths. Cancel leaves your current draft alone. Import opens the reviewed copy in the builder. You still choose whether to save or apply it. Check paths and hardware on the destination PC. Reconnect devices and select your local displays if necessary. Only open profiles from trusted sources. They include device identifiers and executable paths. Imported force rules become Close window.

**File → Delete all profiles** clears saved profiles and recreates a blank Default. It leaves exported files, the startup preference and current Windows settings alone. Setup removal preserves profile data in %LOCALAPPDATA%\DisplayProfileMAXData. This fresh format does not load the earlier prototype's settings.

## Build and test

For release builds, use the [rebuild and verification guide](BUILDING.md). The shared workflow checks repeatability and publishes SHA-256 checksums and GitHub build attestations. Beta 0.9.6 has [separately verified hashes](checksums/v0.9.6-beta.sha256) and predates automated attestations.

On Debian with g++-mingw-w64-x86-64-posix, binutils-mingw-w64-x86-64 and g++ installed, run

```sh
g++ -std=c++17 -Wall tests.cpp -o tests && ./tests
sh build.sh
```

The setup executable embeds both programs. No .NET runtime is needed. The portable tests cover duplicate launch checks, profile serialization, invalid files, monitor placement, source assignment, release metadata and version comparisons. Verify installation, restart, hotkey conflicts, actual device switching and timed display rollback on Windows before relying on automation.

When adding a profile feature, extend the help table and the recovery policy in `startup_state.h`. Capture its baseline before sign-in actions, track changes, implement restoration and test the failure case. The build checks that both tables cover all steps.

## Website

The static website lives in `website/`. Its Manrope font is distributed under the [SIL Open Font License](website/OFL.txt).

## License and credit

DisplayProfile MAX by [1jkohl068](https://github.com/1jkohl068/DisplayProfileMAX). All DisplayProfile MAX project files, including the installer, icon, tests and documentation, are available under [GNU GPL version 3 only](LICENSE). Keep the attribution in [NOTICE](NOTICE) and provide corresponding source under the same license when distributing modified builds.
