#!/usr/bin/env bash
# Sync Arbase with upstream Ardour, following UPSTREAM.md.
#
#   master  <- fast-forward only to upstream/master
#   arbase  <- merge master (merge, not rebase: history is public)
#
# Usage:
#   tools/arbase-sync-upstream.sh --dry-run   print the steps, change nothing (default)
#   tools/arbase-sync-upstream.sh             fetch, fast-forward master, merge into arbase (local only)
#   tools/arbase-sync-upstream.sh --push      as above, then push master and arbase to origin
#
# Never force-pushes. Never commits to master. On a merge conflict it aborts
# the merge, lists the conflicting files and exits with status 2.

set -euo pipefail

ORIGIN=origin
UPSTREAM=upstream
MAIN=master
INTEGRATION=arbase

DRY_RUN=1
PUSH=0
for arg in "$@"; do
	case "$arg" in
		--dry-run) DRY_RUN=1 ;;
		--run)     DRY_RUN=0 ;;
		--push)    DRY_RUN=0; PUSH=1 ;;
		-h|--help) sed -n '2,15p' "$0"; exit 0 ;;
		*) echo "unknown option: $arg" >&2; exit 1 ;;
	esac
done

say() { printf '%s\n' "$*"; }
run() {
	if [ "$DRY_RUN" -eq 1 ]; then
		say "[dry-run] $*"
	else
		say "+ $*"
		"$@"
	fi
}

repo_root=$(git rev-parse --show-toplevel)
cd "$repo_root"

if [ "$DRY_RUN" -eq 0 ] && [ -n "$(git status --porcelain --untracked-files=no)" ]; then
	echo "working tree has uncommitted changes; commit or stash first" >&2
	exit 1
fi

original_branch=$(git branch --show-current)

# 1. fetch upstream, with tags
run git fetch "$UPSTREAM" --tags

# 2. fast-forward master only
if [ "$DRY_RUN" -eq 1 ]; then
	say "[dry-run] git checkout $MAIN && git merge --ff-only $UPSTREAM/$MAIN"
	say "[dry-run] (refuses if master cannot fast-forward)"
else
	git checkout -q "$MAIN"
	if ! git merge --ff-only "$UPSTREAM/$MAIN"; then
		echo "master cannot fast-forward to $UPSTREAM/$MAIN; not merging. Resolve by hand." >&2
		git checkout -q "$original_branch"
		exit 1
	fi
fi

# 3. merge master into arbase
if [ "$DRY_RUN" -eq 1 ]; then
	say "[dry-run] git checkout $INTEGRATION && git merge --no-edit $MAIN"
else
	git checkout -q "$INTEGRATION"
	if ! git merge --no-edit "$MAIN"; then
		echo "merge conflicts in:" >&2
		git diff --name-only --diff-filter=U >&2 || true
		git merge --abort
		git checkout -q "$original_branch"
		exit 2
	fi
fi

# 4. push only when asked
if [ "$PUSH" -eq 1 ]; then
	run git push "$ORIGIN" "$MAIN"
	run git push "$ORIGIN" "$INTEGRATION"
else
	say "not pushed (use --push to push $MAIN and $INTEGRATION to $ORIGIN)"
fi

# 5. build and smoke tests are run by hand (see UPSTREAM.md, phase 13)
say "next: ./waf configure ... && ./waf  (build, then the phase 13 tests)"
say "record the sync in UPSTREAM.md's sync log"

if [ "$DRY_RUN" -eq 0 ] && [ "$original_branch" != "" ]; then
	git checkout -q "$original_branch" || true
fi
