# DisplayProfile MAX preview for Windows 11 x64

This is a portable test build based on Beta 0.9.6. The version shown in the app remains 0.9.6. The public downloads in the README refer to the older release.

Exit the installed tray app first. Extract the preview to a separate writable folder, leave Portable.txt next to both programs and launch DisplayProfileMAX.exe. The preview uses its own Data folder. Switching a profile still changes real system settings. Back up the installed version before testing. Use a copy of a trusted backup for migration tests. Keep the original for reverting to the released app.

## Suggested checks

1. Verify that the reset shortcut shown under Profiles is available. Start with a harmless profile. Test Save, Save and apply, double-click, hotkeys, tray switching, Undo last switch and Reset all functions. Close just the editor and try the hotkeys again.
2. Under Settings → General enable dark mode. Try the import prompt, display countdown, app picker, feature chooser, warnings and tray menu. Check at 100%, 125% and 150% scaling. Restart both programs and check persistence. Windows controls file dialogs and system notifications.
3. Open Add action → Apps & windows → Taskbar visibility. First hide only a secondary taskbar. Set the other display to Show. Verify both after applying, undoing, resetting, switching primary displays and exiting the tray. Leave unchanged removes only that display's instruction. Windows must already provide each taskbar. Mirrored or unavailable screens may be skipped. Explorer can recreate a taskbar and override visibility. Hiding does not change auto-hide or reclaim desktop work area.
4. Export a profile with punctuation in its name and save a full backup. Check suggested filenames, overwrite warnings and cancellation. Restore an old backup and compare its shortcuts, rules and feature order. Older versions may not read newly saved data.
5. Enable Wallpaper Engine under Settings → Integrations. Try an empty library, missing previews, search, paging, changing displays and cancelling edits. Selecting a thumbnail should never send a command to Wallpaper Engine. Choose Use wallpaper, save, then apply explicitly to test the integration.
6. Under Settings → Help & diagnostics, view the local log before and after a switch. Check the memory readings for the editor and tray. Disable logging, switch profiles and verify that new events stop. Inspect logs before sharing, particularly logs retained from earlier builds. Do not send your Data folder or backups as diagnostic logs.
