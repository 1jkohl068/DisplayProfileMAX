# Steam and profile switching test build

This portable build retains RC2 version metadata. Extract it in a new writable folder, exit the installed tray app and launch DisplayProfileMAX.exe. The Data folder is separate from your installation. Test profiles can still change real Windows settings.

1. Close Steam to its tray icon. Apply a profile with Open app → Steam.exe and the foreground checkbox off. Verify the main window appears. Repeat with the checkbox on and with Steam → Open Steam. Check for a single Steam client. Try a minimized window and a fully closed client too.
2. Enable controller detection, assign different profiles to each event and keep the controller on while exiting and restarting the tray. The initial connection should not switch profiles. After three seconds, turn the controller off and on again. Check for a single switch at each transition. During the first three seconds, changes are only used to establish the starting state.
3. Set up three profiles with distinct, reversible actions. Under Add an action → Apply profile, link the first to the second and the second to the third. Apply the first and verify the third becomes active. Undo once. Try a condition that skips the third, then try introducing a loop and verify that saving is blocked.

## Suggested checks

1. Verify that the reset shortcut shown under Profiles is available. Start with a harmless profile. Test Save, Save and apply, double-click, hotkeys, tray switching, Undo last switch and Reset all functions. Close just the editor and try the hotkeys again.
2. Under Settings → General enable dark mode. Try the import prompt, display countdown, app picker, Profile defaults, warnings and tray menu. Check at 100%, 125% and 150% scaling. Restart both programs and check persistence. Windows controls file dialogs and system notifications.
3. Open Add action → Apps & windows → Taskbar visibility. First hide only a secondary taskbar. Set the other display to Show. Verify both after applying, undoing, resetting, switching primary displays and exiting the tray. Leave unchanged removes only that display's instruction. Windows must already provide each taskbar. Mirrored or unavailable screens may be skipped. Explorer can recreate a taskbar and override visibility. Hiding does not change auto-hide or reclaim desktop work area.
4. Export a profile with punctuation in its name and save a full backup. Check suggested filenames, overwrite warnings and cancellation. Restore an old backup and compare its shortcuts, rules and feature order. Older versions may not read newly saved data.
5. Enable Wallpaper Engine under Settings → Integrations. Try an empty library, missing previews, search, paging, changing displays and cancelling edits. Selecting a thumbnail should never send a command to Wallpaper Engine. Choose Use wallpaper, save, then apply explicitly to test the integration.
6. Under Settings → Help & diagnostics, view the local log before and after a switch. Check the memory readings for the editor and tray. Disable logging, switch profiles and verify that new events stop. Inspect logs before sharing, particularly logs retained from earlier builds. Do not send your Data folder or backups as diagnostic logs.

7. On both creation and editing screens, open a category on the right, select a setting, and change categories. Search for a setting inside a collapsed category. Clear the search and verify the draft survives. Try the arrow keys, Enter and Space.
8. In Settings, change the Steam Controller assignments, then disable and re-enable detection. Browse to a Wallpaper Engine executable and return to automatic detection. Verify the old Options window never opens.
9. Under Profile defaults, change the guided steps and drag them into a different order. Restart and verify Next follows that order. Select an omitted action in the sidebar, save the profile, and check that resetting the guided defaults keeps that profile intact.
