# Royal Craps Release Process Specification

Status: **Draft 0.2**, for review and fine tuning. Nothing here is built.
Decisions D1 to D11 are recorded in section 16. D3 and D12 are still open.
When agreed, the stable parts move into the design doc and this file goes
away, as with the Buddy Automation spec.

Author's note: this draft is based on the tree as of December 2026: the
`Release`, `Shared Build`, `Build` and `Deploy docs` workflows,
`tools/submakes/release-tarball.mak`, the scripts in `tools/scripts`, and
how `ConfigDefaults` finds its assets.

---

## 1. Purpose and Scope

Define how a version of Royal Craps goes from a clean `main` to something a
stranger can download from GitHub, install and play, and how we know it is
the right thing.

In scope for the first release:

* One GitHub Release per version, with a downloadable Linux x86_64 tarball,
  its checksum, and release notes.
* A version, a tag, a changelog and published docs that all agree.
* Every step is a Makefile target that a developer can run locally. The
  GitHub workflow only calls those targets.
* A dry run that does everything except publish.

Out of scope for the first release (see section 14 for the phases):
`.deb`/`.rpm`, AppImage, Flatpak, Windows, macOS, Conan Center, any
distribution site other than GitHub.

## 2. Constraints and Principles

From the project owner:

* Standard practice for a simple game release.
* Build-tree local Makefile rules, scripts and open source tools.
* The existing Makefile release targets and rules may change.
* GitHub is the only final home of a release.
* The existing `Release` workflow is the starting point and can grow.

Principles drawn from them:

1. **The Makefile is the process.** If a step cannot be run from `make`,
   it is not part of the process. CI is a thin caller.
2. **Dry run equals real run.** The release job and the local dry run run
   the same targets. The only difference is the last step.
3. **Nothing is published until everything is verified.** The repository
   and the GitHub Release change in the final stage only.
4. **A release is immutable.** A bad version is never fixed in place or
   reused. It is superseded by the next patch.
5. **Reproducible where cheap.** Pinned inputs, fixed timestamps, sorted
   archives. The project already follows `SOURCE_DATE_EPOCH` for build info.

## 3. What a Release Is

For version `X.Y.Z`:

| Item | Name | Notes |
|---|---|---|
| Git tag | `vX.Y.Z` | Annotated, on a commit of `main`. |
| Binary tarball | `RoyalCraps-X.Y.Z-linux-x86_64.tar.gz` | Section 7. |
| Checksums | `SHA256SUMS` | One line per asset. |
| Release notes | GitHub Release body | The `X.Y.Z` section of the changelog. |
| Source | GitHub's automatic source archives | Not built by us. |
| Docs | GitHub Pages, as now | Deployed after the release. |

A pre-release (`vX.Y.Z-rc.N`) is the same thing marked as a pre-release on
GitHub. It is how we rehearse (section 12).

## 4. Versioning

* Semantic versioning, `MAJOR.MINOR.PATCH`, in the file `version`, which
  stays the single source of truth. CMake, the build info and the
  `--version` output already read it.
* What the numbers mean for a game:
  * **Major**: an incompatible change the player must notice, such as a
    saved-data format that old versions cannot read, or a rule change that
    alters results.
  * **Minor**: new player-visible features that keep saved data working,
    such as new tables, new buddies, or new menus.
  * **Patch**: fixes only.
* **Saved data compatibility is part of the promise.** Player files, tables,
  `config.yaml` and `state.yaml` written by an older version must load in a
  newer minor or patch. The release gate includes loading the previous
  release's seeded files (section 6).
* The `version` file holds the **last released** version. A development
  build is identified by `git describe`, appended by the build info as
  `X.Y.Z+N.gHASH` where it is not a tagged commit. (Decision D3.)
* The first release is **1.0.0** if the readiness checklist is met, with
  `0.x` pre-releases before it if you want a beta period. (Decision D1.)

## 5. Branching and Roles

* Trunk based. Releases are cut from `main` only. There are no release
  branches until a patch to an old version is actually needed, at which point
  one is created from the tag (`release/1.0.x`).
* One person decides and triggers a release. The workflow is started by hand
  at GitHub (`workflow_dispatch`), as now.
* Branch protection on `main` requires the `Build` workflow to pass.
  The release job needs permission to push the release commit. Either allow
  the Actions bot to bypass the rule, or have the job push a tag only and
  keep the version and changelog commit out of `main` (Decision D8).

## 6. Release Gate

A release is blocked unless all of these hold. Each has a make target so it
can be run without cutting a release (`make release-check`).

**Automated**

* Working tree clean, on `main`, up to date with `origin/main`, the commit
  has a passing `Build` run, and the tag does not exist.
* Debug and production builds compile with `-Werror`.
* Unit tests pass on both.
* Static analysis has no new findings (Decision D6: gate on zero, or on
  the previous baseline).
* Docs build. The spelling check is run and its count is reported, but it
  does not block a release (Decision D6).
* Code coverage is produced. A threshold is optional (Decision D6).
* The packaged tarball passes verification (section 9).
* Saved data compatibility: start the new binary against a copy of the
  seeded user area of the previous release and confirm it loads and runs one
  roll headless. First release has nothing to compare, so it is checked
  against fresh seeding only.

**Manual** (a checklist in `etc/release-checklist.md`, ticked by the owner
before dispatching)

* Play a session on a real terminal: start, bet, roll, buddies roll, change
  tables, quit and restart, check that state is restored.
* Run once in a small, a large and a 256-color and an 8-color terminal.
* Readme, user guide Installation and System Requirements, and the
  changelog read well and are current.

## 7. Artifact: the Tarball

### 7.1 Layout

The game already looks for its system files at
`<exe dir>/../share/royalcraps`, then `/usr/local/share/royalcraps`, then
`/usr/share/royalcraps` (`ConfigDefaults::findSysSharedDir`). The tarball
uses that to be relocatable. It unpacks to a directory that works from
wherever it is put:

```
RoyalCraps-1.0.0/
    bin/royalcraps
    share/royalcraps/config/sys-config.yaml
    share/royalcraps/config/default-config.yaml
    share/royalcraps/players/*.yaml
    share/royalcraps/tables/*.yaml
    share/royalcraps/images/ ...        (only what is used)
    share/royalcraps/audio/  ...        (when there is any)
    share/doc/royalcraps/Readme.md
    share/doc/royalcraps/changelog.md
    share/doc/royalcraps/THIRD-PARTY-NOTICES.txt   (pending Decision D12)
    LICENSE                              (a copy of etc/License)
    version
    install.sh
    uninstall.sh
```

* Top level folder named `RoyalCraps-X.Y.Z`. Files created by `tar` are owned
  by root, and stamped with the commit time.
* **Only the production binary ships.** The `-db` debug binary in today's
  tarball is dropped. If symbols are wanted later, they ship as a separate
  `royalcraps-X.Y.Z-linux-x86_64.debug` asset, not in the player's tarball.
* `install.sh [--prefix DIR]` copies `bin` and `share` under the prefix. The
  default is `/usr/local` when run as root and `~/.local` when not. It never
  touches the user's own `~/.config`, `~/.local/share/royalcraps` or
  `~/.local/state` areas. The game seeds those on its first run
  (`ConfigSeed`). `uninstall.sh` removes what the installer put in, and says
  where the player's own data is and that it was left alone.
* Running straight from the unpacked folder (`./bin/royalcraps`) must work
  with no install at all. That is the simplest path for a new player.

### 7.2 What changes in the repository

* A real **install** definition: CMake `install()` rules for the binary and
  a Makefile `install` target honoring `PREFIX` and `DESTDIR`. The release
  staging step is just `make install DESTDIR=_build/release/stage PREFIX=/`.
  This replaces the ad hoc `cp` commands in `create-tarball`, so a
  distribution maintainer can later package from the same rule.
* The notes in `etc/todo-install.txt` (`/usr/games`, setgid `games`,
  `/var/games/royalcraps`) assume shared system-wide score files. The game
  keeps state per user under XDG directories, so none of that is needed.
  Recommend retiring that file when the install rules land. (Decision D5.)
* **Third-party notices** (Decision D12). The libraries are linked into the
  binary, and their licenses ask that the copyright and permission notice
  travel with copies. The published `docs/src/licenses` pages already hold
  the texts, so the notices file is *generated from those pages* by a script
  at packaging time. There is one source of truth and nothing is typed
  twice. The page set is first adjudicated: see section 13.
* **The license file stays at `etc/License`.** No new files in the project
  root. The tarball carries a copy as `LICENSE` at its top, which is the
  place a person unpacking it looks. The Readme gets a line saying the game
  is MIT licensed and pointing at `etc/License`. GitHub's license badge may
  not appear for a file outside the root, which is cosmetic. Copyright years
  are made consistent (`etc/License` says 2024, the Makefile says 2025).

### 7.3 Naming

`RoyalCraps-X.Y.Z-linux-x86_64.tar.gz`. The project name and the platform
suffix match what the existing release makefile calls `PROJ_NAME`, and leave
room for `linux-aarch64` later without renaming.

## 8. Portability

This is the largest risk to a first release, because a binary that does not
start on the player's distribution is the worst outcome.

Today the build runs in a container made from the unpinned `gcc` image, so
the binary requires that image's glibc and a recent `libstdc++`. A player
on an older distribution would see
`GLIBCXX_3.4.xx not found` or `GLIBC_2.xx not found`.

Recommendation for 1.0:

1. **Pin the build container** to a specific tag, so builds are the same
   next year.
2. **Choose a glibc floor** and build on a container at that floor. Debian
   12 (glibc 2.36) or Ubuntu 22.04 (glibc 2.35) are reasonable floors for a
   2026 release. The floor is stated in the Readme and the user guide's
   System Requirements.
3. **Link `libstdc++` and `libgcc` statically** (`-static-libstdc++
   -static-libgcc`), so the game does not depend on the player's compiler
   runtime.
4. Conan libraries (ncurses, yaml-cpp, fmt, and so on) should link
   statically. This is the default for those recipes unless an option says
   otherwise. The verification step proves it.
5. **ncurses and terminfo.** A statically linked ncurses looks for terminal
   descriptions at a path baked in at its build time. Verification must run
   the game on at least one other distribution to prove `TERM=xterm-256color`
   works. If it does not, the fix is to build ncurses with the common
   terminfo search paths, or to fall back on `TERMINFO_DIRS`. (To verify.)

Alternative worth a spike before choosing: build in an Alpine container
against musl, which can give one fully static binary that runs on any
x86_64 Linux. The cost is a new toolchain image and a check that wide
characters and locale handling in ncursesw behave. If the spike works, it
removes items 2, 3 and 5 as concerns. (Decision D2.)

Architectures: x86_64 only for 1.0. An `aarch64` build (Raspberry Pi, Arm
laptops) is a natural second asset using GitHub's Arm runners if available
to the repository, or a cross build, and is deferred (Decision D4).

## 9. Verification of the Artifact

The existing `test-tarball.bash` only checks that files exist. The
replacement, `make release-verify`, does the following on the finished tarball
and runs the same on a developer machine:

1. Checksum file matches.
2. Unpack to a temporary directory **outside the build tree**, with no
   environment from the build (`env -i`).
3. Layout check: every file in section 7.1 is present, binaries are
   executable, nothing unexpected is included (no `_build`, no `.git`, no
   debug binary).
4. `readelf`/`objdump` check: the highest `GLIBC_` and `GLIBCXX_` symbol
   versions needed are at or below the floor from section 8. `ldd` lists only
   the system libraries that are allowed (`libc`, `libm`, `libpthread`,
   `libdl`, `ld-linux`, and `libtinfo` if used).
5. `bin/royalcraps --version` prints the version from the `version` file and
   it equals the tag.
6. A **smoke run in a pseudo-terminal**, with an empty temporary `HOME` and
   XDG variables, started from the unpacked tarball: first-run seeding
   creates the user area, the game reaches the table screen, a roll is
   performed, and it quits cleanly with state saved. A small `script`/`expect`
   style driver is enough; both are open source and available in the
   containers.
7. Repeat step 6 with the tarball installed by `install.sh --prefix` to a
   temporary directory, to prove the installed layout.
8. Optionally repeat 5 to 7 inside a second container on another
   distribution image (for example Ubuntu 22.04 and Fedora), using `podman`,
   which the project already requires.

## 10. Changelog and Release Notes

Today `update-changelog.bash` writes `etc/changelog.md` from the commit
subjects between **existing tags**. That has three problems for a first
release: there are no tags, so the file is empty; the section for the
release being made is never written because its tag does not yet exist; and
the whole file is regenerated, so nothing can be edited by hand. The link in
each line is still the placeholder `todo-add-link-to-repo`.

Decision D7: **curated** (A below). B is kept only as a way to draft entries.

Two ways forward:

* **A. Curated** (recommended for a game). `etc/changelog.md` follows the
  Keep a Changelog layout, with an `## Unreleased` section that the owner
  edits as work goes in, written for players ("Buddies now roll the dice by
  themselves"). The release step renames `Unreleased` to
  `## X.Y.Z (YYYY-MM-DD)`, adds a fresh `Unreleased`, and the same text is
  the GitHub Release body. A check refuses a release with an empty section.
* **B. Generated.** Fix the script to take `last-tag..HEAD` for the new
  version, use real commit links, and keep only commits whose subjects start
  with an agreed prefix (`feat:`, `fix:`, and so on). Less work per release,
  but only as good as the commit subjects.

A hybrid is possible: generate a draft with B into the `Unreleased` section
for the owner to edit, then release with A.

## 11. Pipeline

### 11.1 Make targets

All under `tools/submakes/release.mak` (the current `release-tarball.mak`
renamed and reorganized). `LEVEL` is `major`, `minor` or `patch`.

| Target | Stage | What it does |
|---|---|---|
| `release-check` | gate | Section 6 automated checks, no changes. |
| `release-version` | 1 | Computes the new version from `LEVEL`, writes `version`. |
| `release-build` | 2 | Clean debug and production builds, unit tests. |
| `release-analysis` | 3 | Static analysis, coverage. Uses its own build folders so the debug build is not clobbered (replaces the copy trick in the workflow). |
| `release-docs` | 4 | Builds docs and spelling. |
| `release-notes` | 5 | Section 10: rolls the changelog, writes `_build/release/notes.md`. |
| `release-stage` | 6 | `make install` into the staging folder, notices, docs. |
| `release-package` | 7 | Sorted, fixed-time tar and `gzip -n`, then `SHA256SUMS`. |
| `release-verify` | 8 | Section 9. |
| `release-dry-run` | all | Runs 1 to 8 on a throw-away copy of the version and changelog, and prints what the publish step would do. Changes nothing in git. |
| `release-publish` | 9 | Commit, tag, push, create the GitHub Release. CI only, or with an explicit `CONFIRM=yes`. |
| `release-clean` | | Deletes `_build/release`. |

`release-major`, `release-minor` and `release-patch` stay as shortcuts for
`release-dry-run LEVEL=...`. Any step has its own target so a failure can be
re-run on its own.

### 11.2 Stage order and why

1. **Preflight** (`release-check`). Fail early, before building anything.
2. **Bump the version in the working copy only.** Not committed.
3. **Build, test, analyze, docs.** These all use the new version, so the
   binary and the docs both show it.
4. **Notes, stage, package, verify.**
5. **Publish, in this order**, because each step only happens once the
   previous one has succeeded and the early steps are the easiest to undo:
   1. Create the GitHub Release as a **draft** with all assets uploaded.
   2. Commit `version`, `etc/changelog.md` and the published docs with the
      message `Release vX.Y.Z [skip-all]`. Create the annotated tag `vX.Y.Z`
      on it. Push the commit and the tag together, atomically.
   3. Publish the draft, now pointing at the tag.
6. **After.** The docs workflow deploys to GitHub Pages. The owner opens the
   release page and downloads the tarball as a player would, once.

If a step fails before 5.2, nothing in the repository has changed and the
draft is deleted. If 5.3 fails, the tag exists and the draft can be published
by hand. Today's workflow pushes the commit first, so a failure leaves a
bumped version on `main` with no release.

## 12. GitHub Workflow

`release.yml` stays the entry point. `shared-build.yml` remains for ordinary
builds and loses its release branches, so a plain build cannot publish.
Changes to what exists:

* **Inputs:** `level` (major/minor/patch), `prerelease` (a suffix such as
  `rc.1`, empty for a final release), `dry-run` (boolean, default true).
  A dry run runs everything and uploads the tarball as a workflow artifact
  instead of a release.
* **Guard:** run only on `main` (or a `release/*` branch, section 15). Fail
  at once if dispatched from any other branch.
* **Steps:** `make release-check`, `make release-dry-run LEVEL=...`, and if
  `dry-run` is false, `make release-publish`. The workflow contains no
  release logic of its own.
* **No skip keywords.** The `[skip-...]` commit message controls are for
  development builds. A release job ignores them.
* **Concurrency:** one release at a time.
* **Permissions:** `contents: write` only for the publish step.
* **Publishing** uses the `gh` command that is already on the runner with the
  workflow token, so there is no third-party action to trust. If the
  `softprops/action-gh-release` action is kept, it is pinned to a commit
  SHA. Other actions are pinned the same way.
* **Environment:** the Podman package and the container image are pinned,
  not `ubuntu-latest` and `gcc` as they are today.
* **Provenance** (Decision D9, included): `actions/attest-build-provenance`
  on the tarball, which needs the `attestations: write` and `id-token: write`
  permissions on the publish job. A player can then run
  `gh attestation verify <tarball> --repo KingSolomon1954/craps` to prove
  that GitHub built it from this repository. Attestations are free for
  public repositories. The Readme shows the command.
* **Pages:** the existing `Deploy docs` workflow keeps its trigger on a
  completed `Release`.

### 12.1 Problems found in the current workflow

These are fixed by this spec. Listed so they are not forgotten:

1. The release body links `KingSolomon1954/ksl-bash-lib#installation`,
   left over from another project.
2. The workflow can be dispatched from any branch and would push the bump
   commit to it.
3. The changelog misses the new version and has placeholder links (section 10).
4. The release commit is pushed **before** the GitHub Release is created
   (section 11.2).
5. `build.yml` ignores the paths `./version` and `etc/changelog`, which do
   not match the real files (`version`, `etc/changelog.md`). The release
   commit may therefore trigger a build. `[skip-all]` in the message avoids
   it.
6. The tarball has no assets, license or docs, carries two binaries, and is
   "tested" by `-f` and `-x` checks only. The test script reads `APP_EXEC`
   by grepping the Makefile.
7. `ubuntu-latest`, `apt install podman`, and the `gcc` image are unpinned.
8. Skip keywords are honored during a release.

## 13. Documentation Needed for 1.0

* **Readme:** replace "Installation: To be supplied" with the download,
  verify (checksum and `gh attestation verify`), unpack, run, install and
  uninstall steps, the system requirements, and a link to the latest
  release. Add the license line from section 7.2.
* **User guide:** the two placeholder sections, System Requirements and
  Installation Instructions, with the terminal size and `TERM` notes and the
  data folders (`~/.config/royalcraps`, `~/.local/share/royalcraps`,
  `~/.local/state/royalcraps`).
* **Help:** the in-game Help keeps pointing at the published documentation
  on GitHub Pages. The user guide is not packaged in the tarball, and there
  is no man page, because the user guide has a section that covers what the
  man page would.
* **Licenses page** (`docs/src/licenses`), which is also the source of the
  notices file. Adjudication:
  * Add **ncurses**. It is linked into the binary through Conan and has no
    page today. Its license is an MIT-style one that asks for the notice to
    be kept.
  * `nlohmann_json` is a Conan requirement, but no source file uses it. Drop
    the requirement. If it is ever used, it gets a page.
  * Remove `poco.rst`. It is not linked from the page and the game does not
    use Poco.
  * Group the page in two: *In the game* (ncurses, yaml-cpp, {fmt}, cxxopts,
    rang, zeus::expected) and *Used to build and test* (Conan, doctest, the
    C++ Bootstrap project). Only the first group goes into the tarball's
    notices. The compiler runtime (`libstdc++`, `libgcc`) is covered by the
    GCC Runtime Library Exception and needs no notice, but gets one line in
    the page.
* **Design doc:** a short "Release Process" section replacing this spec once
  it is built.

## 14. Phases

| Phase | Content | Done when |
|---|---|---|
| A | Fix the defects in 12.1 that need no new design: body text, branch guard, `build.yml` paths. Make `release-check`. | Existing workflow no longer harms `main`. |
| B | Install rules, staging, packaging, notices from the licenses page, `release-verify`. | A tarball passes verification locally and in a second container. |
| C | Portability: pinned container, glibc floor, static `libstdc++`, terminfo check, or the Alpine spike. | Verified on at least two other distributions. |
| D | Changelog (section 10) and rewritten workflow with dry run and the publish order of 11.2. | A dry run on GitHub produces the artifact. |
| E | Rehearsal: a real `v1.0.0-rc.1` pre-release, downloaded and played by hand from a clean account. | Checklist ticked. |
| F | `v1.0.0`. | |

Later: `.deb` built with `dpkg-deb` from the same staging tree, an AppImage,
`aarch64`, signed artifacts.

## 15. Rollback and Hotfix

* A defective release is not edited. Mark it as a pre-release or add a
  warning at the top of its notes, and release the next patch.
* A tag is never moved or deleted once a release is published. A draft that
  never published may be deleted with its tag.
* A fix for an old version branches from its tag as `release/X.Y.x`, and goes
  through the same targets. Everything works on the branch because the
  guard in section 12 allows `main` and `release/*`.

## 16. Decisions

| # | Question | Status |
|---|---|---|
| D1 | First version number | **Agreed:** a `v1.0.0-rc.1` rehearsal, then `1.0.0`. |
| D2 | glibc floor with static `libstdc++`, or a musl-static spike | **Open as a spike.** Keep the current container for development. Try a separate Alpine/musl release-build container, time boxed. Fall back to the glibc plan. |
| D3 | Where the version number lives during development, and who bumps it | **Open.** Two models described in the discussion, not yet chosen. |
| D4 | x86_64 only for 1.0 | **Agreed.** |
| D5 | Retire the `/usr/games`, setgid and `/var/games` ideas | **Agreed.** |
| D6 | Static analysis and coverage as gates | **Agreed:** analysis, no new findings; coverage reported. **Spelling is reported, not a gate.** Revisit when the docs are clean. |
| D7 | Changelog | **Agreed:** curated. |
| D8 | Release commit to `main` by the bot | **Agreed.** |
| D9 | Provenance attestation | **Agreed:** included. |
| D10 | User guide in the tarball; man page | **Agreed:** neither. Help points to GitHub Pages. |
| D11 | Keep `docs/site` checked in | **Agreed.** |
| D12 | Third-party notices: generate the tarball notices file from `docs/src/licenses`, or only link to the published page | **Open.** Recommendation: generate. |

## 17. Acceptance

The release process is done when:

* `make release-dry-run LEVEL=patch` works on a clean checkout, offline except
  for the pulls of pinned container images, and leaves git untouched.
* The same targets run by the workflow in dry-run mode produce an identical
  tarball (same SHA256) to the local run, because the inputs are pinned and
  the time is fixed.
* A tarball from the workflow starts and plays, as in section 9, on the
  build distribution and on at least two others.
* A published release has the tag, notes, tarball and checksum, the changelog
  and `version` on `main` agree with the tag, and the Pages docs show the same
  version.
