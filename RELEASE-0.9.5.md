## DisplayProfile MAX Beta 0.9.5

This update adds protection for the Windows desktop and local tools for investigating display switches. It does not automatically restart Explorer.

### Explorer protection

Before closing an application, DisplayProfile MAX checks the current Windows desktop and taskbar process IDs in addition to the existing executable, owner and process lifetime checks. This covers window-close requests, grouped shutdown, forced termination and the app-close step during Undo or Reset all functions. The protection applies to built-in close operations. It cannot control what a separate program or user script does.

Existing profiles keep their saved behavior. An older **Close window** rule still asks the app to close its windows. To quit a tray app, choose **Fully close application** in the profile editor. Force termination remains optional and can lose unsaved work.

### Display stabilization

Open **Options → Display safety and diagnostics** to enable **Display stabilization**. It starts off. When enabled, a changed layout must pass five consecutive checks 250 ms apart before the switch continues. The app checks the layout and display modes over roughly one to four seconds. If the checks fail, it attempts to restore the previous layout. Unchanged layouts skip this extra wait.

After a failed display application, failed verification, failed rollback or detected shell loss or restart near a display change, the app turns stabilization on and shows a message. If a display operation was interrupted, the next launch checks a small local marker and can enable the option then. Cancelling or letting a layout prompt expire with a successful rollback does not by itself turn it on.

These signals cannot prove what caused the issue. An unrelated Explorer restart or forcibly ending the tray app during a display change can also trigger the precaution. You can turn it off again in Options.

### Local diagnostics

**Keep a local diagnostic log** is on by default for beta testing. Choose **Options → View log...** to inspect it. Entries include local timestamps, profile indexes (0 is Default), actions, monitor layout and mode requests, Windows display return codes, shell and taskbar process IDs, app executable names, close requests and warnings. Logs omit full application paths, script contents and streaming URLs. Nothing is uploaded.

Installed copies write to `%LOCALAPPDATA%\DisplayProfileMAXData\diagnostics.log`. Portable copies use `Data\diagnostics.log`. One previous file is retained as `diagnostics.log.old`, with a limit of 1 MiB per file. Turning logging off stops new entries. You can delete existing logs after exiting the tray app. The display interruption marker works separately from logging.

If the taskbar disappears, note the time and save the log before more testing. Review executable names before sharing an excerpt. If Explorer is missing, use Ctrl + Shift + Esc, select Run new task and enter `explorer.exe`.

### Downloads

Exit the old tray process before upgrading. Use **DisplayProfileMAXSetup.exe** for installation or extract **DisplayProfileMAX-Beta-0.9.5-portable-win64.zip** into a writable folder and run **DisplayProfileMAX.exe**. Keep both executables and Portable.txt together. Windows 11 x64, unsigned beta.
