# DisplayProfile MAX 1.0.0 Release Candidate 1

This prerelease is for testing on Windows 11 x64. Please [report issues](https://forms.gle/aQJszEdCQRHU16uD6) before the stable release.

## Installing or upgrading

- Download **DisplayProfileMAXSetup.exe** for the installed version or **DisplayProfileMAX-1.0.0-RC1-portable-win64.zip** for the portable version. Exit any running copy from the tray first.
- **Beta users need to download RC1 manually.** Earlier updaters cannot recognize the new release candidate tag. RC1 checks for newer 1.0.0 candidates and stable releases. Stable 1.0.0 will only receive stable releases.
- Make a backup before upgrading. Older backups and profiles can be opened in RC1. Keep the originals if you plan to roll back. New settings, taskbar actions and backups may be incompatible with older versions.

## What's new since Beta 0.9.6

- **Profiles.** See the primary display, enabled screens and configured actions together. Click an action to edit it directly. The active badge distinguishes the applied profile from the one you are inspecting.
- **Editing.** Search the sidebar or use Add action to browse eight categories. Save without leaving the current setting or save and apply in one step. New profiles still use the guided builder.
- **Appearance.** Rounded controls, original line icons, gray selections, plain numbered displays and Segoe UI. Turn on dark mode in Settings → General. Windows controls system file dialogs and notifications.
- **Shortcuts and recovery.** Edit shortcuts from their own tab. Undo the last switch or reset supported changes directly from Profiles. Reset keeps your saved profiles.
- **Taskbars.** Open Add action → Apps & windows → Taskbar visibility. Choose Hide, Show or Leave unchanged per display. Undo, reset and normal tray exit attempt to restore affected taskbars. Explorer must already provide a separate bar on that display. Windows may recreate it after a display change. Hiding a taskbar does not change the reserved work area or Windows auto-hide setting.
- **Wallpaper Engine.** Search the inline gallery, choose a thumbnail and confirm it with Use wallpaper. The picker skips oversized previews and provides a placeholder for missing images. Please retest large libraries and report any crashes.
- **Export and backup.** Export suggests the profile name. Full backups include the date and time. Find these under Settings → Backups & imports.
- **Diagnostics.** Local logs include tray and editor memory use, Windows build, CPU architecture and thread count, RAM, graphics vendor, display count, DPI and switch duration. New entries omit executable names. Nothing is uploaded automatically. Review the log before sharing, especially if it contains entries from older versions. Disable logging under Settings → Help & diagnostics.

The editor and tray remain separate processes. Closing the editor keeps your global shortcuts running.
