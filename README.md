# UAssPainMerger

An Unreal Engine editor plugin for merging `.uasset` and `.umap` files. Git can't merge two versions of a binary asset; with this
plugin you merge their **merge text** (the values stored in the asset, one per line) in TortoiseGitMerge, and then apply the result
to the asset in the editor, row by row.

- `Tools/uasset-merge.js`, set as TortoiseGit's merge tool for assets, writes the merge text of the three versions and opens
  TortoiseGitMerge on them. The result is saved next to the project, never over the asset.
- The editor lists the saved merges in **Window > Asset Merges**, shows what each would change in its asset, and applies it.
- A pre-push hook stops a push while a merge isn't applied yet.

Graph logic (nodes and pins) can't be merged this way. Such rows are shown, but can't be applied.

## Requirements

- Unreal Engine 5.8 (the version it is developed and tested with). A C++ project, so the plugin can be compiled with it.
- Editor only: it is never built into or shipped with the game.
- **UAssReader**, the standalone program that writes the merge text of an asset file, with its git diff setup: `git config
  uassreader.path` and `git config diff.unreal.textconv`. It is engine code under the Unreal Engine EULA, so it is in a private
  repository of its own; its README has the build and the setup.
- Windows, Git for Windows and TortoiseGit (TortoiseGitMerge).

## Installation

1. Add the plugin to the project's `Plugins/` folder, for example as a git submodule:

   ```
   git submodule add https://github.com/yeahBash/UAssPainMerger.git Plugins/UAssPainMerger
   ```

2. Enable it in the `.uproject` for the editor only:

   ```json
   "Plugins": [
     { "Name": "UAssPainMerger", "Enabled": true, "TargetAllowList": [ "Editor" ] }
   ]
   ```

3. Set up UAssReader and its git diff (see its README).

4. In **TortoiseGit > Settings > Diff Viewer > Merge Tool > Advanced**, add `.uasset` and `.umap` with:

   ```
   wscript.exe "<absolute path to>\Plugins\UAssPainMerger\Tools\uasset-merge.js" %base %mine %theirs %merged %bname %yname %tname //E:javascript
   ```

5. Add the pre-push hook (below).

## Merging an asset

When a merge leaves an asset conflicted, **Edit conflicts** on it in TortoiseGit:

1. The script writes the merge text of the three versions to a temporary folder and opens TortoiseGitMerge on them. It makes the
   texts with the `diff.unreal.textconv` command from git config, the same as `git diff`.
2. Resolve the conflicts and save. The result goes to `merged.txt` in the asset's merge folder,
   `<Project>/Saved/UAssPainMerger/Merge/<package path>/`, for example `Saved/UAssPainMerger/Merge/Game/Features/UI/WBP_HUD/`
   for `/Game/Features/UI/WBP_HUD`. A plugin's assets go under the plugin's name. `merged.txt` is the only file kept there.
3. When TortoiseGitMerge closes, the script deletes the temporary folder. The `.uasset` in the working tree stays as it is,
   which is ours.

If you close TortoiseGitMerge without saving, no merge folder is left. If the merge folder already holds a `merged.txt`, the
script asks whether to start over. Yes deletes `merged.txt` and opens the merge again; No changes nothing.

Then mark the asset resolved in git, apply the merge in the editor (below), save, and commit. The merge is finished when you
delete its `merged.txt` with the delete button in the Asset Merges tab.

## The pre-push hook

`Tools/pre-push-merges.sh` refuses a push while any `merged.txt` exists, because until the merge is applied the `.uasset` is ours'
and theirs' changes would be lost for everyone. It checks at push rather than at commit, so a rebase or a merge can still commit
while a merge is open. A local commit can then hold ours' `.uasset`: apply the merge, commit (or amend), delete `merged.txt`, then
push.

Git LFS already owns `.git/hooks/pre-push` (`git lfs pre-push "$@"`, which uploads the LFS objects). Add the check in front of it,
in the same file. It must not read stdin, because Git LFS reads the pushed refs from there:

```sh
#!/bin/sh
sh "<path from the repository root to>/Plugins/UAssPainMerger/Tools/pre-push-merges.sh" </dev/null || exit 1
command -v git-lfs >/dev/null 2>&1 || { echo >&2 "...the message Git LFS wrote..."; exit 2; }
git lfs pre-push "$@"
```

The last two lines are the ones Git LFS wrote; keep them as they are.

Don't use `core.hooksPath` for it: that turns off the hooks Git LFS keeps in `.git/hooks`.

## The Asset Merges tab

When the editor has started (once the asset registry has loaded), and on **Refresh** in the tab, the plugin checks the merge
folder. If it holds merges that aren't done, a notification says "Asset Merges: N merge(s) to apply" with **Open**, and a status bar entry says
"N Merge(s) to Apply" ("Merges Done" once every merge is done; hidden while there is no merge file). Both open
**Window > Asset Merges**. Each check runs the reader on every merged asset, so it takes a moment per merge.

The plugin runs the reader (`git config uassreader.path`) on the saved asset and compares its text with `merged.txt` line by
line, so the list is right whichever side's `.uasset` is in the working tree, and also after you saved part of the merge.

On the left are the merge files with their status:

- **Ready**: there are rows to apply.
- **Done**: the saved asset has the merged values, apart from rows that can't be applied.
- **Has conflict markers**, **Has errors**: fix `merged.txt` in the merge tool (the status's tooltip has the lines).
- **Format differs**: `merged.txt` was written by another version of the reader. Run the merge again.
- **Asset not found**, **Reader not set up**, **Reader failed** (the tooltip has the reader's message).
- **Asset has unsaved changes** that Apply didn't make: the rows are for the saved file. Save or revert the asset first.

Only Ready merges can be applied. The delete button (recycle bin) of a merge asks "Are you sure you want to delete the file?" and
on Yes deletes its `merged.txt`, and the folders that are left empty. The plugin never deletes a merge file by itself.

On the right are the rows of the selected merges (select several with Ctrl or Shift). Columns: **Use**, the object, the path, the
current value (of the saved asset), the merged value, and the action:

- **Set**, **Add** or **Remove** (map and set entries), **Reset** (the line isn't in `merged.txt`: back to the inherited value).
  These are ticked; untick the ones to leave out.
- **Not applicable** rows are greyed and can't be ticked: graphs, values the reader can't decode, added or removed objects, a
  changed class. The tooltip says why. Take the other side's `.uasset` and merge again, or redo the change by hand.
- **Applied, not saved**: applied in this session. The rows are worked out from the saved file, so they stay until the asset is
  saved, and then the list is worked out again. Undo makes them applicable again.
- **failed**: the last Apply couldn't apply the row. The tooltip says why.

**Apply** applies the ticked rows of all selected merges in one undo step (Edit > Undo), parents before children, and leaves
the assets modified for you to check and save. **Apply and Save** then compiles the changed Blueprints and saves the changed
assets. **Show in Content Browser** selects the assets; double-click a merge to open its asset.

Each value is written by its path, the way the Details panel writes it: child Blueprints and other assets that still had the old
value at that path get the new one, and their own overrides stay. Struct members, array elements, map entries, set elements and the
members of an instanced struct are written one by one:

- `Items.Num` resizes the array; new elements start with default values, and the rows for them follow.
- `Map["key"]` sets or adds an entry, and `(removed)` removes it. `Set["key"] = (added)` or `(removed)` adds or removes an element.
- `Instance.(type)` changes an instanced struct's type. Its members start from the parent's values if the parent holds the same
  type, else from the type's defaults. The rows for the members follow; a type change makes a row of every member line.
- A Reset takes the parent's value at the same path. A map entry or set element the parent doesn't have is removed, and a reset of
  `Items.Num` or `Instance.(type)` takes the parent's whole array or instanced struct.

Each row is logged as Applied, Unchanged or Failed with the reason. These rows fail, and the others are still applied:

- A value for an array element past the end, or for a member of an instanced struct type the asset doesn't hold yet. Apply the
  `Num` or `(type)` row first; rows come in that order.
- A text's developer notes (`.(devnotes)`).
- Values the Details panel can't edit, and values that hold an object of their own (instanced subobjects).
- Properties the asset doesn't have, for example after a rename, and values that can't be read.

Make the failed rows by hand and save. When the merge says **Done**, delete it.

Console commands do the same without the tab: `UAssPainMerger.Merges` checks the merges again and logs each one with its status
and rows. `UAssPainMerger.ApplyMerge <package> [save]` applies every row of a Ready merge as Apply does, or with `save` as Apply
and Save, e.g. `UAssPainMerger.ApplyMerge /Game/Features/UI/WBP_HUD save`. In a run with `-unattended` the editor doesn't save, and
the notification says so.

## Tests

Automation tests are under `UAssPainMerger.*`:

```
UnrealEditor-Cmd.exe <Project>.uproject -ExecCmds="Automation RunTests UAssPainMerger;Quit" -unattended -nullrhi -nosplash
```

They cover reading merge text, the rows, the statuses and applying rows to Blueprints, Widget Blueprints and data assets; they
don't run the reader. [Docs/ManualTests.md](Docs/ManualTests.md) is a checklist for the merge tool, the tab and the hook.

## How it works

[Docs/Internals.md](Docs/Internals.md) describes each part of the plugin and its corner cases.

## License

MIT. See [LICENSE](LICENSE).
