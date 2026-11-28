# UAssPainMerger manual tests

A checklist for checking the plugin by hand: the merge tool, the editor and the hook. The automated tests cover reading merge text,
the rows, the statuses and applying rows, but not the subsystem, the Asset Merges tab, the status bar entry, the reader or the
scripts. For how things work and why, see [Internals.md](Internals.md).

Each test has steps and the expected result.

- [0. Automated tests](#0-automated-tests)
- [1. Setup](#1-setup)
- [2. The merge tool](#2-the-merge-tool)
- [3. Finding merges in the editor](#3-finding-merges-in-the-editor)
- [4. Applying](#4-applying)
- [5. Statuses](#5-statuses)
- [6. Deleting a merge](#6-deleting-a-merge)
- [7. Console commands](#7-console-commands)
- [8. The pre-push hook](#8-the-pre-push-hook)
- [9. Cleanup](#9-cleanup)

## 0. Automated tests

Close the editor, or run them from a second shell while it is open (it is slower). From the project folder, in PowerShell:

```powershell
& "<Engine>\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$PWD\<Project>.uproject" `
  -ExecCmds="Automation RunTests UAssPainMerger;Quit" -unattended -nullrhi -nosplash
```

Expected: 8 tests, each logging `Result={Success}`, and no `Result={Fail}`. The full log is in `Saved/Logs/<Project>.log`.

## 1. Setup

### Useful places

| What | Where |
|---|---|
| Merge files | `<Project>/Saved/UAssPainMerger/Merge/<package path>/merged.txt` |
| Log | Output Log, filtered by the category `LogUAssPainMerger` |
| Tab | **Window > Asset Merges**, or the merge entry in the status bar |
| Rerun the check | **Refresh** in the tab, or the console command `UAssPainMerger.Merges` |
| Reader | `git config uassreader.path` |
| Textconv | `git config diff.unreal.textconv` |

### Test assets

Pick assets that cover each kind of value, for example:

- a data asset with a struct, a map, a set and an instanced struct;
- a parent Blueprint with a component and a variable, and a child Blueprint of it that overrides one member of a struct;
- a Widget Blueprint with a widget in a canvas panel.

### Making a conflict

On a scratch branch: commit the asset, create branch `ours` and `theirs` from that commit, change different values of the asset on
each (and one value on both, for a conflict), save and commit. Check out `ours` and merge `theirs`. Git reports the asset as
conflicted.

## 2. The merge tool

### 2.1 Edit conflicts

1. In TortoiseGit's Resolve dialog, **Edit conflicts** on the asset.

Expected: TortoiseGitMerge opens with three texts named after base, ours and theirs, each starting with `# UAssReader merge text`
and `# Asset: <package>`. Values changed on one side are merged; the value changed on both sides is a conflict. No console window
appears.

2. Resolve the conflict and save. Close TortoiseGitMerge.

Expected: `Saved/UAssPainMerger/Merge/<package path>/merged.txt` holds the merged text. The temporary folder
(`%TEMP%\uasset-merge-*`) is gone. The `.uasset` in the working tree is unchanged (ours).

### 2.2 Close without saving

1. Delete `merged.txt` (or use another conflicted asset), Edit conflicts, close TortoiseGitMerge without saving.

Expected: no merge folder is left for the asset.

### 2.3 Start over

1. With a `merged.txt` there, Edit conflicts again.

Expected: a message asks whether to start over. **No** closes and leaves `merged.txt` as it was. **Yes** deletes it and opens
the merge again.

### 2.4 Setup errors

1. Unset `diff.unreal.textconv` for a moment (note its value first) and Edit conflicts.

Expected: a message says the textconv isn't set and points to the UAssReader README. Restore the setting.

2. Set the textconv to a command that fails, Edit conflicts.

Expected: a message names the file and shows the error. Restore the setting.

### 2.5 An added or deleted asset

1. Merge a branch that deleted the asset while ours changed it, and Edit conflicts.

Expected: the deleted side is an empty text; the merge opens.

### 2.6 A plugin's asset

1. Make a conflict on an asset in a plugin's `Content` folder and Edit conflicts.

Expected: the merge folder is `Saved/UAssPainMerger/Merge/<Plugin>/...` and the `# Asset:` line starts with `/<Plugin>/`.

## 3. Finding merges in the editor

### 3.1 At start-up

1. With a `merged.txt` from 2.1, mark the asset resolved and open the editor.

Expected: once the editor has loaded, a notification "Asset Merges: 1 merge(s) to apply" with **Open** and **Later**. The status
bar, in the source control area, shows "1 Merge(s) to Apply"; its tooltip lists the asset. Open, or the status bar entry, opens
**Window > Asset Merges** with the asset as **Ready**. The log has `Checked 1 merge file(s) in ...`.

### 3.2 No merges

1. With no merge files, open the editor.

Expected: no notification, no status bar entry. The tab says there are no asset merges and where the merge tool saves them.

### 3.3 Refresh

1. With the editor open, make another merge (2.1) and press **Refresh** in the tab.

Expected: the new merge is listed, the notification shows again, the count in the status bar goes up.

## 4. Applying

### 4.1 Rows

1. Select the merge in the tab.

Expected: the rows of the values the merge changes compared with the saved asset: Use, Object, Path, Current, Merged, Action.
Set, Add, Remove and Reset rows are ticked. Graph and other `!` lines, added or removed objects and values the reader can't decode
are **Not applicable**, greyed, with the reason in the tooltip.

### 4.2 Apply

1. Untick one row and press **Apply**.

Expected: the ticked rows show "applied, not saved"; the unticked one stays ticked off and applicable. The asset is dirty, not
saved. A toast "Applied N merge row(s) to <asset>. Not saved; Ctrl+Z reverts." Each row is in the log as Applied. The values are
in the Details panel.

2. Edit > Undo.

Expected: the values are back, the rows can be ticked again. Redo applies them again.

### 4.3 Propagation

1. Merge the parent Blueprint from 1. Apply a row for the member the child overrides and a row for another member.

Expected: the child (open it) gets the value of the member it didn't override and keeps its own override.

### 4.4 Apply and Save

1. Press **Apply and Save**.

Expected: the Blueprints are compiled and the assets saved. After the save the rows are worked out again from the saved file:
the merge says **Done** if every applicable row was applied.

### 4.5 Failed rows

1. Edit `merged.txt` to give a number value a bad text (`abc`) and add a line for a property the asset doesn't have. Refresh and Apply.

Expected: those two rows fail with the reason in the tooltip and the log; the other rows are applied. A toast says some rows could
not be applied.

### 4.6 Several merges

1. With two Ready merges, select both (Ctrl) and Apply.

Expected: both are applied in one undo step; a parent before its child.

### 4.7 Other buttons

1. **Show in Content Browser**, then double-click a merge.

Expected: the selected assets are selected in the Content Browser; double-click opens the asset.

## 5. Statuses

For each, change `merged.txt` or the setup, press Refresh, then put it back.

| Change | Expected status |
|---|---|
| Leave conflict markers in `merged.txt` | **Has conflict markers**, the lines in the tooltip; Apply off |
| A line without ` = ` inside a section | **Has errors** with the line |
| Change the `# Asset:` line | **Has errors** |
| Change the first line's format number | **Format differs** |
| Move the merge folder to a package that doesn't exist | **Asset not found** |
| Unset `uassreader.path` | **Reader not set up** |
| Point `uassreader.path` at a program that fails | **Reader failed**, the message in the tooltip |
| Edit the asset in the Details panel without saving | **Asset has unsaved changes**; after Save or revert, Ready again |

## 6. Deleting a merge

1. Press the delete button (recycle bin) of a merge, then **No**.

Expected: nothing changes.

2. Press it again, then **Yes**.

Expected: `merged.txt` is gone, and the folders above it that are left empty. The merge leaves the list; with no merges left the
status bar entry is hidden.

3. Open `merged.txt` in a program that locks it and delete.

Expected: a toast says it can't be deleted; the merge stays.

## 7. Console commands

1. `UAssPainMerger.Merges`.

Expected: the log lists each merge with its status and rows.

2. `UAssPainMerger.ApplyMerge <package>`, then `UAssPainMerger.ApplyMerge <package> save` on another Ready merge.

Expected: as Apply and Apply and Save; the log ends with "Applied N of M row(s) to <package>". A merge that isn't Ready is skipped
with a warning.

## 8. The pre-push hook

Set up `.git/hooks/pre-push` as the README says.

1. With a `merged.txt` there, push.

Expected: "Push refused: these Unreal assets have a merge that isn't applied yet:", the asset, and what to do. Nothing is
pushed.

2. During a rebase with a `merged.txt` there, continue the rebase.

Expected: the commits are made; no hook message.

3. Delete the merge (6) and push.

Expected: the push goes through and Git LFS uploads the objects as before.

## 9. Cleanup

- Delete the merges left in the tab.
- Restore the test assets (`git checkout` the scratch branch's files) and delete the scratch branches.
- Check that `uassreader.path` and `diff.unreal.textconv` are set back.
