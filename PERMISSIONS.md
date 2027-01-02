# Windows access and permissions

DisplayProfile MAX is a Windows desktop application. Its tray program can remain active after the editor closes. Both normally run under your signed-in account. Windows may deny access to another account, an elevated program or hardware that lacks driver support.

| Component or feature | Access and purpose |
| --- | --- |
| Installer and removal | Writes or removes application files in the chosen folder. If needed, Windows requests administrator consent for the file operation, such as writing under Program Files. Setup stores the install path under HKCU, creates a Start menu shortcut and starts the editor. Uninstall keeps user data. |
| Sign-in and file association | Optional. Uses the current user's Run registry entry to launch the tray app at sign-in and HKCU Software Classes entries to open .dpmax files. The portable edition skips registration and requires a writable folder. |
| State and recovery | Reads current display, device, window, app and power state to support recovery. Stores profiles, preferences, shortcut bindings, display history and startup snapshots in the data folder. Some window and process state stays in memory. Reset cannot restore unsaved work. |
| Displays and desktop | Reads connected displays and supported modes. Can enable or disable displays, change primary, layout, mode, scaling, HDR and compatible panel brightness. Can change theme registry settings, screen timeouts and power plans. Night light and Do not disturb can open and operate Windows Settings through UI Automation. |
| Installed apps | On explicit selection, the editor reads local user and shared Start menu program shortcuts and App Paths registry entries. No full drive scan, elevation, inventory log or upload. The temporary list is discarded on picker close. Chosen executable paths may include your username in profiles, exports and backups. |
| Programs and windows | Reads process IDs, executable paths, product metadata, ownership, start times, window titles and placement. Can start programs, move or focus windows, send close requests or ask Windows Restart Manager to close verified processes. Force rules can terminate processes and lose unsaved work. Shell protections apply to built-in app closing. |
| Shortcuts and triggers | Registers configured hotkeys with Windows. Optional triggers inspect display changes, running programs, time, controller buttons via XInput or Valve device reports via Raw Input. The app does not save a history of typed keys. |
| Audio and Bluetooth | Enumerates audio endpoints, sessions and paired devices. Can change playback and microphone defaults, adjust volume and request Bluetooth connections. It does not record microphone audio. |
| Steam, streaming and Wallpaper Engine | Uses Steam commands, local installation paths, workshop metadata and preview images. Can open a browser URL and send F11 to the selected browser. External programs may access their own services. |
| Scripts, lighting and shortcuts | Can run configured batch files, PowerShell scripts or third-party utilities under your account. These can access your files and the network independently. Stream Deck shortcuts invoke saved profiles. Only trust scripts and backups you have reviewed. |
| Import, export and backups | Reads and writes selected files. Single-profile import previews changes, strips certain actions including scripts and converts force rules to window-close requests. Full backups may retain scripts, automatic triggers and executable paths. They may also contain identifiers and usernames. |
| Updates and feedback | A manual update check contacts GitHub over HTTPS. Approved installer downloads are compared with the GitHub asset digest before launch. Portable users get a release link. The feedback link opens an external form. These services can see standard request information such as IP addresses. |

## Local storage and diagnostics

Installed copies use `%LOCALAPPDATA%\DisplayProfileMAXData`. Portable copies use the adjacent `Data` directory. The optional beta log defaults to on. It can include timestamps, profile indexes, action categories, process IDs, display modes, positions, shell status, errors, switch duration, Windows build, architecture, logical CPU count, graphics vendor, display count, system DPI, rounded physical RAM and memory load. The tray samples its own and the editor’s working set, peak working set and private bytes at events such as editor launch and profile switches. New entries omit executable names and hardware serials. Previously written entries may still include executable names. Logs stay local. The app retains `diagnostics.log` and one rotated log, up to 1 MiB each. Use **Settings → Help & diagnostics → View local log** to review it and clear **Keep a local diagnostic log** to stop writing. Exit the tray program before deleting logs.

The local previous-displays-v1.dat file stores monitor identifiers, positions, modes and scale for recovery across restarts. It is separate from profile exports and backups. Optional App override responds to Windows display notifications. Experimental shutdown restoration can record a pending retry for the next launch. Both options start off. Show log in Explorer selects the file locally without sending it.

The display interruption marker operates independently of logging. A failed or interrupted display switch can enable stabilization and display a notification. This does not establish the cause of the problem.

DisplayProfile MAX has no account or telemetry service. It does not upload profiles or logs automatically. Check what is inside a backup, screenshot or report before sharing. See [Security policy](SECURITY.md) for reporting concerns.

Taskbar visibility uses existing Windows shell taskbar windows matched to active display paths. It does not terminate Explorer or alter the Windows auto-hide preference. Original visibility is included in the local recovery snapshot.


## Conditions

Enabled rules check the requested Windows states locally. Depending on your choices, these can include running executable paths, foreground process, full-screen window bounds, time since last input, power status, active displays, paired Bluetooth device identifiers, XInput availability and default audio endpoints. The editor also checks conditions for live feedback. Idle detection reads the last input timestamp without reading typed text. Audio conditions do not record sound. Rule names, paths and device IDs can appear in local settings and full backups. Keep backups private.
