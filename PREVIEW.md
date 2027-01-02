# Beta 0.11.0 Windows test checklist



Open Conditions between Profiles and Shortcuts. Name your configuration and choose the
profile to apply. Click or drag conditions from the upper sidebar into the main area.
Drag the two-line handle beside a condition to move it. AND and OR stay in their slots.
Click + OR group before adding a condition to start an alternative group, or change a row's
connector. Scroll the rule with the mouse wheel or Up and Down. Up to five rows are shown
at once and each configuration supports 32 conditions.

Test rule checks the current expression without applying the profile. Save configuration
enables a new configuration. Click its name in the lower list to edit. Click its switch
to pause or resume immediately. Multiple configurations can target the same profile.
New configuration starts a blank draft. Delete removes the selected configuration only.
Up to 64 configurations can be stored. Full backups include configurations. Previous
preview rules are named after their target profiles on import.

Frequently used starts open. The category choices and divider position are stored locally.
Search filters all groups. Clear search to restore your previous list position. Use the
divider to resize the two lists. Both scroll independently. Keyboard controls include
Enter on conditions or saved names, Space on saved switches, and arrow keys on the
divider and row handles.

For example, choose Xbox / XInput connected AND Time is between 7 PM and 11 PM,
OR App is running with Steam.exe. Steam by itself will match. To require the time window
for either trigger, repeat the time condition in both groups.

## Behavior

- A switch happens when the entire rule changes from false to true.
  It must become false before firing again. Automatic return is optional.
  New or edited rules learn their initial state without switching. Startup matching is opt-in.
- Monitoring runs approximately every 1.5 seconds. Brief processes can escape detection.
  At time covers one local minute. Ranges include the start, exclude the end and can cross
  midnight. App matching uses the executable path, including background processes.
  Display active means enabled in the Windows layout.
- Higher priority wins simultaneous matches. Ties favor the first profile in the list.
  Events during a rule’s cooldown are skipped. Avoid overlapping legacy triggers and rules that undo
  each other's actions. Existing single triggers run separately.
- Specific Bluetooth uses Windows paired device identifiers and connection reports.
  Xbox / XInput uses any compatible controller, including virtual controllers. It cannot
  identify a specific controller. Bluetooth reports can lag. A removed pairing can count as
  disconnected. Re-select a device after pairing again if its identifier changes.
- Rules live in local settings and full backups, not individual profile exports. Backups
  can contain local executable paths, device names and identifiers. Share carefully.

## Live indicators

Hover over a condition in the sidebar for help. A row shows Met, Unmet, Unknown or Set up.
These indicate the raw condition even for a disabled rule. Saved rules continue to run
in the tray during editing.

The 23 choices include foreground app, full-screen window, idle minutes, low battery,
charging, number of active displays and default audio output or microphone. Foreground
and full-screen checks reflect the current window, so clicking the editor can change the
result. The audio checks read device IDs only. They never capture audio.

## Advanced options

- Return to previous setup uses the existing Undo snapshot when the expression becomes false.
  A later successful switch or reloading rules cancels the pending return. Undo cannot
  reverse every action, such as scripts or lost application state.
- Evaluate on startup allows an already-matched rule to fire on tray launch. Off by default.
- Only switch from Default ignores matches while another non-default profile is applied.
- Match for requires continuous matching for 0–3600 seconds. Choose a time range instead
  of At time for durations approaching one minute or longer.
- Cooldown suppresses repeat activations of this rule for 0–86400 seconds (default 4).
- Priority is 1–10 (default 5). It resolves simultaneous new matches only.

## Windows checks still needed

1. Pair an Xbox controller in Windows. With it off, select Bluetooth connected and its
   device name. Test rule before and after turning it on. Allow Windows to finish connecting.
2. Save with the controller connected. Restart the preview and check for no switch.
   Turn it off, wait five seconds, then reconnect. Expect one application.
3. Repeat with Xbox / XInput connected and no other physical or virtual pads attached.
4. Try the example above with Steam closed. Test inside and outside the time window.
   Start Steam outside the window and verify the alternative group matches.
5. Disable the rule and repeat. Verify no automatic switch. Rename the profile, reopen the
   dialog and verify the disabled rule is preserved. Test backup and restore in the test copy.
6. Try searching for headphones and idle. Verify the appropriate fields appear.
7. Try a 5-second duration and 15-second cooldown on an app rule using a harmless profile.
   Close the target app after 3 seconds, then reopen for 8 seconds. Only the latter should fire.
8. Enable automatic return. Check the previous setup returns after the app closes. Repeat
   with a manual profile switch before closing the app. The manual selection should stay.
9. Collapse Frequently used, resize the divider, scroll down and drag a condition.
   Check that the sidebar stays in place after adding, searching and clearing the search.
   Switch tabs and restart the app. Verify the collapsed group and divider are remembered.
10. Save two configurations with different names targeting the same profile. Toggle one
    off and verify the other stays enabled after restart. Drag a row across an OR boundary
    and check that the connector positions stay unchanged.
11. Exit the test copy from its tray menu before returning to your regular copy.


## Display and upgrade checks

1. Back up your settings. With three displays active, switch to one, exit the tray, restart and apply Default. Check the same primary, positions, rotation, scaling and refresh rates. Repeat after reboot, after an intermediate profile and with startup enabled. Try Leave unchanged and a fixed Default selection separately.
2. Disconnect a saved screen, try restoring and inspect the retry count and warning. Reconnect it and try again. Check a missing restore point, undo, a cancelled preview and Extend all displays.
3. Change Windows display settings manually with App override off, then repeat with it on. Test the emergency shortcut and Extend all displays while enabled. Ensure the other profile actions never repeat.
4. On a test machine, enable experimental shutdown restoration and restart. Check that no applications launch at shutdown. Test sign-in recovery with a temporarily disconnected screen.
5. Verify the first launch is dark and a saved light theme survives restart. Change all three display behaviors and check monitor names and contrast. Scroll down the feature sidebar, select several entries and verify search and scroll position. Show log in Explorer should select diagnostics.log without opening it.
6. Test an RC3 installation through RC4 to the beta. Check again from the beta and confirm RC4 is never offered again.


Exit the tray app and extract the portable ZIP in a fresh writable directory. Launch DisplayProfileMAX.exe. Test profiles can change real Windows settings.

- Start a new profile and press Next. Test all four suggestions, sidebar search, Back and Review. Save a blank profile. Enable two Guided Steps, change their order and check the next new profile after restarting. Clear the steps and verify existing profiles remain intact.
- Open the app picker. Confirm it starts on Running apps. Select Installed apps, type during loading, refresh, switch sources repeatedly and cancel during loading. Reopen and test Browse. Try a local app that is closed, check the path, save and apply. Verify an unselected app path never appears in the exported profile or new diagnostic entries.
- Test an upgrade with a saved step order, then restore a backup from RC2.

1. Close Steam to its tray icon. Apply a profile with Open app → Steam.exe and the foreground checkbox off. Verify the main window appears. Repeat with the checkbox on and with Steam → Open Steam. Check for a single Steam client. Try a minimized window and a fully closed client too.
2. Enable controller detection, assign different profiles to each event and keep the controller on while exiting and restarting the tray. The initial connection should not switch profiles. After three seconds, turn the controller off and on again. Check for a single switch at each transition. During the first three seconds, changes are only used to establish the starting state.
3. Set up three profiles with distinct, reversible actions. Under Add an action → Apply profile, link the first to the second and the second to the third. Apply the first and verify the third becomes active. Undo once. Try a condition that skips the third, then try introducing a loop and verify that saving is blocked.

## Suggested checks

1. Verify that the reset shortcut shown under Profiles is available. Start with a harmless profile. Test Save, Save and apply, double-click, hotkeys, tray switching, Undo last switch and Reset all functions. Close just the editor and try the hotkeys again.
2. Under Settings → General enable dark mode. Try the import prompt, display countdown, app picker, Guided Steps, warnings and tray menu. Check at 100%, 125% and 150% scaling. Restart both programs and check persistence. Windows controls file dialogs and system notifications.
3. Open Add action → Apps & windows → Taskbar visibility. First hide only a secondary taskbar. Set the other display to Show. Verify both after applying, undoing, resetting, switching primary displays and exiting the tray. Leave unchanged removes only that display's instruction. Windows must already provide each taskbar. Mirrored or unavailable screens may be skipped. Explorer can recreate a taskbar and override visibility. Hiding does not change auto-hide or reclaim desktop work area.
4. Export a profile with punctuation in its name and save a full backup. Check suggested filenames, overwrite warnings and cancellation. Restore an old backup and compare its shortcuts, rules and feature order. Older versions may not read newly saved data.
5. Enable Wallpaper Engine under Settings → Integrations. Try an empty library, missing previews, search, paging, changing displays and cancelling edits. Selecting a thumbnail should never send a command to Wallpaper Engine. Choose Use wallpaper, save, then apply explicitly to test the integration.
6. Under Settings → Help & diagnostics, choose Show log in Explorer and inspect the selected file before and after a switch. Check the memory readings for the editor and tray. Disable logging, switch profiles and verify that new events stop. Inspect logs before sharing, particularly logs retained from earlier builds. Do not send your Data folder or backups as diagnostic logs.

7. On both creation and editing screens, open a category on the right, select a setting, and change categories. Search for a setting inside a collapsed category. Clear the search and verify the draft survives. Try the arrow keys, Enter and Space.
8. In Settings, change the Steam Controller assignments, then disable and re-enable detection. Browse to a Wallpaper Engine executable and return to automatic detection. Verify the old Options window never opens.
9. Under Guided Steps, change the guided steps and drag them into a different order. Restart and verify Next follows that order. Select an omitted action in the sidebar, save the profile, and check that resetting the guided defaults keeps that profile intact.
