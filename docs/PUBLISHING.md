# Source publication checklist

The source and launcher milestone is v0.8.70; native game runtime restores full vertex-binding synchronization (geometry stability candidate). This is a source release, not a standalone installer.

Before staging, verify the intended remote and branch and fetch the remote.
Review both `git diff` and `git diff --cached`; inspect untracked files with
`git ls-files --others --exclude-standard`. Review pinned submodule revisions
with `git submodule status --recursive`. Do not stage unrelated nested repository
changes or change the pinned versions casually.

Exclude game content, imported game caches, saves, local INI files, build logs,
SDK archives, generated Visual Studio projects and compiled runtime output.
Never force-add ignored files. The optional official AMD DLL is not published.
See [third-party notices](THIRD-PARTY.md). Review previously tracked material as
well: ignore rules do not untrack files or remove past commits. Review inherited
assets and licences, large files, credentials and personal data before pushing.

After staging, inspect `git diff --cached --stat`, `git diff --cached --name-status`,
`git diff --cached --check` and the actual staged diff. Resolve unexpected files,
whitespace or licensing issues before committing. Use the user's fork as `origin`;
never push to the original upstream or force-push. Commit the reviewed source,
then push the current branch. Only create a release tag after checking the commit
and remote tag names. Source release notes must not claim a standalone binary
package, universal game compatibility or unimplemented DLSS 5 support.
