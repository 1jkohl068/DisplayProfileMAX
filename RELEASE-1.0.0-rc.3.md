# DisplayProfile MAX 1.0.0 Release Candidate 3

## Build a profile your way

New installations start with no optional Guided Steps selected. After entering a profile name, press Next to choose a feature from the right sidebar or use one of four shortcuts for displays, audio output, app volume and screen timeout. Review profile is still available for a blank profile.

Profile Defaults is now **Settings → Guided Steps**. Choose and reorder the steps that Next visits. Existing saved choices and profiles are preserved. Clear guided steps to try the new setup.

## Find desktop apps

Running apps remains the first view. Select Installed apps to search local Start menu shortcuts and registered desktop executables on demand, even when the program is closed. Search by name or path, verify the executable shown and select it. Refresh updates the current view. Browse still accepts a manually chosen .exe.

Discovery runs in the editor and needs no additional administrator rights. Results stay in memory and are discarded on closing the picker. The inventory is never logged or uploaded. Saved actions and exports can include the chosen path and Windows username. Some Store apps, launchers, shortcuts with arguments and redirected folders may be unavailable. Use Running apps or Browse for missing entries.

## Changes from the test build

- Opening Steam from the system tray requests its main window, including when the foreground checkbox is off.
- Controller detection uses the first three seconds after tray startup to learn the initial state. A controller already connected during an update should no longer trigger a switch.
- Add an action → Apply profile runs a second profile after the first. The last profile becomes active. Undo covers the sequence and loops are rejected.

## Downloads

Choose DisplayProfileMAXSetup.exe for installation or extract the portable ZIP into a writable folder and launch DisplayProfileMAX.exe. Back up profiles before updating. See PREVIEW.md for Windows testing steps.
