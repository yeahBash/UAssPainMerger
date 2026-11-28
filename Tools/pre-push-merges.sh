#!/bin/sh
# Pre-push hook: refuses the push while a merge of an Unreal asset made with uasset-merge.js
# isn't finished, that is while a project's Saved/UAssPainMerger/Merge folder holds a
# merged.txt. The .uasset in the working tree is still ours until the plugin applies merged.txt,
# so pushing a commit of it would hand theirs' lost changes to everyone. Deleting merged.txt (the
# delete button in the Asset Merges tab) marks the merge as finished.
#
# It runs at push, not at commit, so that a rebase or a merge can still commit while a merge is
# open. A local commit may then hold ours' .uasset: apply the merge, commit (or amend), delete
# merged.txt, then push.
#
# Setup: call it from .git/hooks/pre-push, in front of the Git LFS line that is already there,
# with stdin closed (Git LFS reads the pushed refs from stdin):
#   sh "<path from the repository root to>/Tools/pre-push-merges.sh" </dev/null || exit 1
# Not core.hooksPath, which would turn off the Git LFS hooks in .git/hooks.

found=$(git ls-files -- '*.uproject' | while IFS= read -r project; do
	merge="$(dirname "$project")/Saved/UAssPainMerger/Merge"
	if [ -d "$merge" ]; then
		find "$merge" -name merged.txt | sed "s|^$merge||; s|/merged.txt\$||; s|^|  |; s|\$|  ($merge)|"
	fi
done)

if [ -n "$found" ]; then
	echo "Push refused: these Unreal assets have a merge that isn't applied yet:" >&2
	echo "$found" >&2
	echo "Apply merged.txt in the editor (Window > Asset Merges), commit, delete the merge there, and push again." >&2
	exit 1
fi
exit 0
