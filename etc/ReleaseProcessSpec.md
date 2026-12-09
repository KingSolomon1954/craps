# Royal Craps Release Process Specification

Status: **Draft 0.4.0** (phases A to E built), for review and fine tuning. The Alpine/musl static
build is proven by a spike (section 8); the rest is not built.
Decisions D1 to D14 are agreed (section 16).
When agreed, the stable parts move into the design doc and this file goes
away, as with the Buddy Automation spec.

Changes from draft 0.2: D2 settled as a static musl build; D3 settled
(the `version` file is the last released version, section 4); D12 settled
(notices generated from the licenses pages) and the licenses pages are
done; D11 reversed: no checked-in `docs/site`, versioned docs live on a
`gh-pages` branch (section 12.2); phases reordered (section 14).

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
| Binary tarball | `RoyalCraps-X.Y.Z-linux-x86_64.tar.gz` | Section 7. One static executable (section 8). |
| Checksums | `SHA256SUMS` | One line per asset. |
| Release notes | GitHub Release body | The `X.Y.Z` section of the changelog. |
| Source | GitHub's automatic source archives | Not built by us. |
| Docs | GitHub Pages, under `/vX.Y.Z/` | Section 12.2. All released versions stay online. |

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
* **The `version` file holds the last released version** (Decision D3,
  model 1). Nobody edits it by hand during development, and a feature branch
  never touches it. The release step bumps it, in the release commit only.
* **Development builds identify themselves from git.** At configure time
  `tools/cmake/buildinfodefs.cmake` runs `git describe --tags --long --dirty`
  and the build info shows:

  | Build | Shows |
  |---|---|
  | exactly the commit tagged `v1.0.0` | `1.0.0` |
  | 37 commits after it | `1.0.0+37.gabc1234` |
  | the same with uncommitted changes | `1.0.0+37.gabc1234.dirty` |
  | no release tag exists yet | `0.1.0+dev.gabc1234` |
  | not a git tree, nothing supplied | `0.1.0+dev` |

  A string without `+` identifies a release. It is the "version" in
  `--version`, the log's start line, and the About text. `BuildInfo::describe()`
  returns it. The build epoch and builder fields stay.
* **Release builds are stamped from the `version` file.** The release
  process bumps `version` and creates the tag afterwards, so at build time
  the tag does not exist. The pipeline sets `RELEASE_BUILD=1`, and the
  binary shows exactly the contents of `version`. A plain
  `make release-build` without it shows the development string.
* **The container needs no git.** `tools/scripts/git-build-info.bash` runs
  on the host and hands the epoch, date, branch, commit and `git describe`
  to the container as `BLD_GIT_*` environment variables, which the CMake
  file prefers over running git itself. The Debian development container,
  which does run git over a mounted tree owned by another user, passes
  `-c safe.directory` on each command.
* Stamping happens when CMake configures, as the epoch and commit already
  did. A new commit shows in the version after the next configure, not after
  a plain `make`.
* **The release picks the next number from two workflow inputs.**
  `level` is `major`, `minor`, `patch` or `same`; `prerelease` is empty or a
  suffix such as `rc.1`. `bump-version.bash` is extended to apply them:

  | `version` now | `level` | `prerelease` | New version |
  |---|---|---|---|
  | `0.1.0` | `major` | `rc.1` | `1.0.0-rc.1` |
  | `1.0.0-rc.1` | `same` | `rc.2` | `1.0.0-rc.2` |
  | `1.0.0-rc.2` | `same` | (empty) | `1.0.0` |
  | `1.0.0` | `minor` | (empty) | `1.1.0` |
  | `1.1.0` | `patch` | (empty) | `1.1.1` |

  `same` is accepted only when the current version carries a pre-release
  suffix, and the result is checked against the tags so a version can never
  be reused.
* **What this needs in the build.** The Alpine build container needs `git`
  and the repository mounted with its `.git`, with a `safe.directory`
  setting for the mount. The spike script today copies the tree without
  `.git`, which is why its build shows "no branch (not in a repo)". Stamping
  moves into `tools/cmake/buildinfodefs.cmake`.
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
    share/royalcraps/images/ ...        (only when the game uses any;
    share/royalcraps/audio/  ...         none ship today)
    share/doc/royalcraps/Readme.md
    share/doc/royalcraps/changelog.md
    share/doc/royalcraps/THIRD-PARTY-NOTICES.txt   (generated, Decision D12)
    LICENSE                              (a copy of etc/License)
    version
    install.sh
    uninstall.sh
```

* `bin/royalcraps` is the static musl executable of section 8.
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

* A real **install** definition (built): CMake `install()` rules in
  `tools/cmake/install-rules.cmake` for the binary, the assets and the docs.
  The static build stages with `cmake --install --strip --prefix`, so the
  release uses the same rules as anyone packaging from source. A Makefile
  `install` target for development builds is not built; `cmake --install`
  does the job.
* The notes in `etc/todo-install.txt` (`/usr/games`, setgid `games`,
  `/var/games/royalcraps`) assume shared system-wide score files. The game
  keeps state per user under XDG directories, so none of that is needed.
  Recommend retiring that file when the install rules land. (Decision D5.)
* **Third-party notices** (Decision D12). The libraries are linked into the
  binary, and their licenses ask that the copyright and permission notice
  travel with copies. The published `docs/src/licenses` pages already hold
  the texts, so the notices file is *generated from those pages* by a script
  at packaging time. There is one source of truth and nothing is typed
  twice. The pages are adjudicated (section 13). The generator
  `tools/scripts/gen-notices.py` reads the page order from
  `docs/src/licenses/licenses.rst`, takes the groups *In the Game* and
  *In the Static Linux Edition*, skips *Used to Build and Test*, strips the
  reStructuredText markup, and writes one plain text file.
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

## 8. Portability: the Static Build

A binary that does not start on the player's distribution is the worst
outcome of a first release. The plan removes the question: the release
binary is **one fully static executable** that needs nothing from the system
it runs on except the Linux kernel. (Decision D2: this was a spike, and it
worked.)

**How.** Alpine Linux uses musl instead of glibc, and musl can link
completely statically. A glibc program effectively cannot, because glibc
loads parts of itself at run time.

* **A separate release-build container**, `alpine-static-tools`
  (`tools/containers/spec-files/dockerfile-alpine-static-tools`, names in
  `tools/submakes/container-names-alpine-static.mak`). It is used only to
  build the release binary. The Debian-based `gcc` container stays for
  development, debugging, valgrind, coverage, static analysis and docs.
* **Libraries are compiled once, in the image.** Conan's prebuilt binaries
  are linked against glibc and must not be mixed with musl, so every Conan
  library is compiled from source. That is done at image build time with
  `conan install --build="*"` from `tools/conan/conanfile.py` and the lock
  file, and the result stays in the image's Conan cache. A later run only
  compiles the game. The remotes are disabled after the bake, so a missing
  package fails loudly. The image is rebuilt only when the conanfile or lock
  changes.
* **Conan remote.** The image uses `conancenter2` (`center2.conan.io`), as
  `tools/conan/registry-conancenter.properties` does for the day-to-day
  build. Conan 2.4.0's built-in remote is the frozen old one.
* **ncurses is the system one.** The CMake build finds wide ncurses with
  `find_package(Curses)` through `tools/cmake/curses.cmake` and links it
  through the `curses_dep` target, which also defines `NCURSES_WIDECHAR`.
  In the Alpine image that is the `ncurses-dev` and `ncurses-static`
  packages. Conan's `ncurses` requirement was removed: it was never used,
  and its terminfo directory was a path relative to its install prefix.
* **Static link.** `-static` in the linker flags; `curses.cmake` then looks
  for the `.a` library only.

**Proven by the spike** (`make cntr-spike-alpine-static`, then
`make cntr-try-alpine-static`): the unit tests pass linked statically
against musl, `file` reports "statically linked", and the binary starts and
plays on Debian 12, Ubuntu 22.04 and Fedora 41 with the `TERM` variations
tried by hand, including the too-small-terminal handling. The terminfo
lookup concern from draft 0.2 did not materialize.

**Editions.** The 1.0 release is the console edition, which is what this
section covers. A future GUI cannot be fully static: static musl programs
cannot `dlopen`, and GUI stacks (SDL, OpenGL, Vulkan, X11, Wayland, audio)
load system libraries and drivers at run time. Expect two flavors then: the
static console edition, and a dynamic glibc GUI edition shipped as an
AppImage or Flatpak. The Alpine container remains the right home of the
console edition either way. `lib-gui` is a placeholder today and was not
examined.

**Pinning.** The release-build image is built once and pushed to `ghcr.io`
(`make cntr-push-alpine-static-tools`). `make cntr-digest-alpine-static-tools`
prints its digest, which is recorded as `CNTR_ALPINE_STATIC_TOOLS_DIGEST` in
`tools/submakes/container-names-alpine-static.mak`. From then on
`release-build-static` and `cntr-pull-alpine-static-tools` use the image by
digest, so the build runs in exactly the image that was tested. The Alpine
base tag is fixed (`3.21`). The image is rebuilt, re-pushed and re-pinned
only when the conanfile or lock changes.

**Architectures.** x86_64 only for 1.0. An `aarch64` build is a natural
second asset using GitHub's Arm runners or a cross build, and is deferred
(Decision D4).

**Fallback.** If a future problem makes the static build unacceptable, the
alternative is a glibc build on a pinned older Debian or Ubuntu container
with `-static-libstdc++ -static-libgcc`. It is not planned.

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
4. Static check: `file` reports "statically linked", `readelf -l` shows no
   interpreter and no `NEEDED` entries, and `ldd` says "not a dynamic
   executable".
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
8. Repeat 5 and 6 inside containers of other distributions: Debian 12,
   Ubuntu 22.04 and Fedora 41 at least, using `podman`, which the project
   already requires. `make cntr-try-alpine-static` does this for `--version`
   today and grows into this step. Run with `TERM=xterm-256color`,
   `TERM=xterm` and `TERM=linux`, and `LANG=C.UTF-8`.

### 9.1 As built (Phase C)

`make release-build-static release-package release-verify`, with
`RELEASE_BUILD=1` for a release stamp. `release-verify-distros` adds step 8.

* `tools/scripts/release-package.bash` assembles the tree, runs
  `gen-notices.py`, and writes a reproducible tarball (sorted names, owner
  0/0, `gzip -n`, times from `SOURCE_DATE_EPOCH`, default the last commit)
  and `SHA256SUMS`.
* `tools/scripts/release-verify.bash` does steps 1 to 8. The pseudo-terminal
  driver is `tools/scripts/smoke-run.py` (Python standard library only).
  The driver reaches the table, presses `r`, quits with `Q` then `y`, and
  needs exit status 0. The verifier then expects `state.yaml` and the log in
  the state directory. A missing user config or data area is a warning.
* `EXPECT_VERSION` makes the verifier compare against the tag, as the
  pipeline will in Phase E.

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

### 10.1 As built (Phase E)

Option A was built. `etc/changelog.md` is a Keep a Changelog file with an
`## Unreleased` section that the owner edits. `tools/scripts/changelog.py`
does the three things the release needs:

* `check`: the Unreleased section has at least one entry. A sub heading or
  an HTML comment is not an entry. The release gate runs it, so an empty
  changelog stops a release before anything is built.
* `roll`: for a **final** release, Unreleased becomes `## X.Y.Z (date)` and
  a new empty Unreleased goes above it. It refuses a version that has a
  section already.
* `notes`: prints one section.

A **pre-release does not touch the changelog.** Its notes are the Unreleased
text under a line saying it is a pre-release, and the changelog is rolled
once, by the final release, so the changelog never holds `-rc` sections and
1.0.0 lists everything. The old `update-changelog.bash`, which wrote the
file from commit subjects, is gone.

`release-notes.bash` adds to every release's notes how to check the
checksum, unpack and install, the `gh attestation verify` command, and the
link to that version's docs. The same text is the GitHub Release body.

The file starts with a draft of the first release written from the Readme's
feature list. Edit it before 1.0.0.

## 11. Pipeline

### 11.1 Make targets

All under `tools/submakes/release.mak` (the current `release-tarball.mak`
renamed and reorganized). `LEVEL` is `major`, `minor` or `patch`.

| Target | Stage | What it does |
|---|---|---|
| `release-test-scripts` | 0 | Tests of `bump-version.bash` and `changelog.py`. Seconds. |
| `release-check` | gate | Section 6 automated checks, including that the changelog has entries and the new tag is free. No changes. |
| `release-version` | 1 | Computes the new version from `LEVEL` and `PRERELEASE`, writes `version`. |
| `release-build` | 2 | Debug build and unit tests in the `gcc` container; the production binary and its unit tests in the Alpine static container (section 8). |
| `release-analysis` | 3 | Static analysis, then coverage. The release binary is already staged, so clobbering the debug tree is harmless and the old copy trick is gone. |
| `release-docs` | 4 | Builds the docs, then checks that they carry this version and real coverage and analysis pages. |
| `release-notes` | 5 | Section 10: rolls the changelog (final releases), writes `_build/release/notes.md`. |
| `release-package` | 6 and 7 | Stages the install tree, notices; sorted, fixed-time tar and `gzip -n`; `SHA256SUMS`. |
| `release-verify-distros` | 8 | Section 9, with the other distributions. |
| `release-outgoing` | | Gathers tarball, checksums, notes, the new `version` and `changelog.md`, the docs site and `manifest.env` into `_build/release/outgoing`. This folder is what the workflow hands from the building job to the publishing job. |
| `release-prepare` | 0 to 8 | All of the above in order. Leaves the new version and changelog in the working tree. |
| `release-dry-run` | all | `release-prepare`, then puts `version` and the changelog back and prints what the publish step would do. Changes nothing in git. `GATE_ADVISORY=1` lets it run on a feature branch to rehearse the build stages. |
| `release-publish` | 9 | Draft Release, commit, tag, push, publish the Release, then the docs. CI, or an explicit `CONFIRM=yes`. Refuses any branch but `main` and `release/*`. |
| `release-docs-publish` | 10 | The docs step of `release-publish`, runnable alone. |
| `release-reset` | | Puts `version` and `etc/changelog.md` back. |
| `release-clean` | | Deletes `_build/release`. |

`LEVEL` is `major`, `minor`, `patch` or `same`, and `PRERELEASE` is a suffix
such as `rc.1` or empty. The rules are in `bump-version.bash` and in the
table of section 4. A level other than `same` needs a final version to start
from, and `same` needs a pre-release.

`release-major`, `release-minor`, `release-patch` and `release-same` stay as
shortcuts for `release-dry-run LEVEL=...`. Any step has its own target so a failure can be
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
   2. Commit `version` and `etc/changelog.md` (the docs are not in `main`,
      section 12.2) with the message `Release vX.Y.Z [skip-all]`. Create the
      annotated tag `vX.Y.Z` on it. Push the commit and the tag together,
      atomically. If `main` moved since the build, the push is refused, the
      draft is deleted, the local commit and tag are removed, and the release
      is run again from the new head.
   3. Publish the draft, now pointing at the tag.
   4. `release-docs-publish` updates the `gh-pages` branch (section 12.2).
      This comes last because a docs failure must not undo a release that
      players can already download.
6. **After.** GitHub Pages serves the new `/vX.Y.Z/` docs. The owner opens
   the release page and downloads the tarball as a player would, once.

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
* **Environment:** the Podman package and the container images (the `gcc`
  image and the Alpine static image, by digest) are pinned, not
  `ubuntu-latest` and `gcc` as they are today. The job pulls the Alpine image
  from `ghcr.io` with `make cntr-pull-alpine-static-tools`, so CI never
  compiles the libraries.
* **Provenance** (Decision D9, included): `actions/attest-build-provenance`
  on the tarball, which needs the `attestations: write` and `id-token: write`
  permissions on the publish job. A player can then run
  `gh attestation verify <tarball> --repo KingSolomon1954/craps` to prove
  that GitHub built it from this repository. Attestations are free for
  public repositories. The Readme shows the command.
* **Pages:** the `Deploy docs to GitHub Pages` workflow is retired. The
  Release job publishes the docs itself by pushing to `gh-pages` and needs
  `contents: write` for that push (section 12.2).

### 12.0 As built (Phase E)

`release.yml` has three jobs.

* `guard-branch`: `main` or `release/*` only.
* `prepare` (permissions: `contents: read`, `actions: read`): checks out with
  tags, installs podman, pulls the pinned Alpine image, runs
  `make release-prepare LEVEL=... PRERELEASE=...`, prints the publish plan,
  and uploads `_build/release/outgoing` as the artifact `release-bundle`
  (14 days). It runs with `dry-run` true or false, so a dry run is the real
  preparation.
* `publish` (only when `dry-run` is false; `contents: write`,
  `id-token: write`, `attestations: write`): checks out, downloads the
  bundle, **builds nothing**, attests the tarball with
  `actions/attest-build-provenance`, then runs `release-publish.bash`.
  The script re-checks the bundle (checksums, version, that the docs pass
  their checks, that the head is the commit that was built, that the tag is
  free) before it touches anything.

Inputs are `level`, `prerelease` and `dry-run` (default true). Concurrency
group `release`, not cancelled. The workflow contains no release logic. The
`Build` workflow (`shared-build.yml`) lost every release step, takes no
inputs, has `contents: read`, and no longer makes a tarball. The tarball is
made and verified by the release dry run only; running a dry run now and then
before a release is the way to find packaging breakage early.

`tools/scripts/pin-actions.bash` pins every `uses:` in the workflows to a
commit SHA, keeping the tag as a comment. It needs `gh`, so it is run by the
owner once, and again to take newer versions. Until it is run the actions are
referenced by tag.

Things to know:

* The release commit is pushed to `main` by the workflow token. A branch
  protection rule on `main` must allow it (Decision D8).
* A push made with the workflow token does not start other workflows, which
  is wanted for the release commit. GitHub's own Pages build for the
  `gh-pages` branch is separate; Phase F confirms that it runs after such a
  push.
* The Build check in the gate wants a passing `Build` run on the head commit.
  Right after a release the head is the release commit, which skips the
  build, so the next release needs at least one ordinary commit first.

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

### 12.2 Versioned documentation on GitHub Pages

Goal: several released versions of the docs online at once, each at a stable
URL, with a way to reach the latest. (Decision D11, revised: the published
docs move off `main`.)

**Layout of the `gh-pages` branch** (generated content only, no source):

```
index.html          the list of versions, newest stable marked; links down
versions.json       machine readable list, written by the publish step
latest/             a copy of the newest stable release's docs
v1.0.0/             complete docs of 1.0.0, never changed afterwards
v1.1.0/
v1.0.0-rc.1/        pre-releases are published but do not move latest/
    index.html, user-guide/, design-doc/, licenses/ ...
    code-coverage/, static-analysis/        reports of that version
```

* **Root URL.** `https://kingsolomon1954.github.io/craps/` shows the version
  list. `.../craps/latest/` is the address for "the current docs".
* **Per version coverage and analysis reports.** `release-analysis` already
  produces them. They now live inside that version's folder. The
  preserve-and-restore logic in `docs-publish.bash` for coverage and static
  analysis goes away.
* **Publish step** (built): `make release-docs-stage` and `make
  release-docs-publish`, both running `tools/scripts/docs-publish-pages.bash`.
  *Stage* is the dry run and *publish* is the same run plus the push.
  The script adds a git worktree of `gh-pages` at `_build/gh-pages` (an orphan
  branch the first time), copies `_build/site` to `vX.Y.Z/`, and refuses when
  that folder exists. It has two more refusals: the built docs must mention
  the version being published (stale docs under a new version are the classic
  mistake), and a stable version needs real code coverage and static
  analysis pages, not placeholders (`ALLOW_PLACEHOLDER=yes` overrides).
  `tools/scripts/docs-versions.py` then updates `versions.json` and the
  root `index.html`, and says which version `latest/` must hold: the highest
  *stable* version by semantic version order, so a pre-release never moves
  it, and neither does a patch to an older line. `latest/` is refreshed from
  that version's folder, and the result is committed as `Docs vX.Y.Z`.
  Pushes made with the workflow token still run GitHub's built-in Pages
  deployment. The commit and push use the repository's own git
  configuration, so CI credentials work the same way.
* **Settings, once:** repository Settings, Pages, source "Deploy from a
  branch", branch `gh-pages`, folder `/ (root)`. The `Deploy docs to GitHub
  Pages` workflow file is deleted.
* **In `main`:** `docs/site` is removed (`git rm -r docs/site`, a
  separate commit because of its size). `docs-publish.bash` is gone and
  `docs-publish.mak` now holds the two targets above. The Pages workflow
  file is deleted, and `build.yml` no longer ignores `docs/site`. Until
  Phase E rewrites `shared-build.yml`, the existing Release workflow no
  longer publishes docs. The unversioned site that exists today stays up
  until the Pages source is switched, which is done after the first versioned
  publish so that the site is never empty.
* **Links** (Decision D13, built). The Readme in the repository links to
  `.../craps/latest/...`, which is right for GitHub's front page. The
  tarball's copy is rewritten at packaging time to `.../craps/vX.Y.Z/...`,
  and `release-verify` fails if a `latest/` link is left in it. The in-game
  Help works out its address at run time from the build's version:
  `HelpText::docsBaseUrl()` gives `v1.0.0/` for a release build and
  `latest/` for a development build (any version containing `+`). A
  pre-release such as `1.0.0-rc.12` makes the user guide link wider than the
  Help dialog, so Help then shows the docs front page and says to choose
  User Guide. The bare unversioned paths stop working once the root becomes
  the version list; this is acceptable before 1.0.
* **Version awareness inside the docs** is added in two steps. First (built),
  each page's sidebar gets an "All versions" link to the root, from
  `docs/src/templates/layout.html`. Later, optional: a
  Sphinx template that reads `versions.json` to show a version dropdown and a
  banner on old versions ("you are reading 1.0.0; the latest is 1.2.0").
* **Repository size.** Pages content is generated, so history on `gh-pages`
  has no value. Start with ordinary commits (Decision D14). If the branch
  grows too large, a publish can replace the branch with a single squashed
  commit, because every older version is carried forward unchanged in the
  tree.
* **Correcting old docs.** A release is immutable, but a typo in a published
  version's docs may be fixed by hand with `release-docs-publish
  VERSION=X.Y.Z FORCE=yes`, run from that tag's checkout. The fix is
  recorded in the commit message. This is the one allowed exception.

## 13. Documentation Needed for 1.0

* **Readme:** replace "Installation: To be supplied" with the download,
  verify (checksum and `gh attestation verify`), unpack, run, install and
  uninstall steps, the system requirements (any 64-bit x86 Linux, a UTF-8
  terminal), and a link to the latest release. Add the license line from
  section 7.2. Its documentation links move to the versioned URLs
  (section 12.2).
* **User guide:** the two placeholder sections, System Requirements and
  Installation Instructions, with the terminal size and `TERM` notes and the
  data folders (`~/.config/royalcraps`, `~/.local/share/royalcraps`,
  `~/.local/state/royalcraps`).
* **Help:** the in-game Help keeps pointing at the published documentation
  on GitHub Pages, at the versioned URL of the running release, or at
  `latest/` for a development build (Decision D13, `HelpText.h`). The
  user guide is not packaged in the tarball, and there is no man page,
  because the user guide has a section that covers what the man page would.
* **Licenses page** (`docs/src/licenses`), which is also the source of the
  notices file. **Done** in the patch that accompanies this draft:
  * Added **ncurses**, **musl libc** and the **GCC runtime libraries**
    (libstdc++ and libgcc, under the GCC Runtime Library Exception).
  * Removed `poco.rst`. The unused `nlohmann_json` and the unused Conan
    `ncurses` requirement are removed from the conanfile and lock files.
  * Grouped the page in three: *In the Game*, *In the Static Linux Edition*
    (musl, GCC runtime) and *Used to Build and Test* (Conan, doctest, the
    C++ Bootstrap project). The first two go into the tarball's notices.
  * New words are added to the spelling dictionary.
  * To verify when the notices generator exists: the musl and ncurses
    copyright lines are current for the versions in the Alpine image.
* **Design doc:** a short "Release Process" section replacing this spec once
  it is built.

## 14. Phases

| Phase | Content | Done when |
|---|---|---|
| A | **Built.** Fix the defects in 12.1 that need no new design: body text, branch guard, `build.yml` paths. Make `release-check`. | Existing workflow no longer harms `main`. |
| B | **Built.** Static build productionized: `release-build`, `release-build-static`, `release-try-distros`, git stamping (section 4), pinning by digest. The spike targets are gone. | `make release-build` yields a static binary and tests pass; dev builds show `X.Y.Z+N.gHASH`. |
| C | Install rules, staging, packaging, notices generator, `release-verify` including the multi-distribution step. | A tarball passes verification locally on three other distributions. |
| D | **Built.** Versioned docs: `release-docs`, `release-docs-publish`, remove `docs/site`, retire the Pages workflow, change the Pages source, versioned Readme and Help links, "All versions" sidebar link. | A throw-away version `v0.0.0-test` publishes to `gh-pages` and shows in the list. |
| E | **Built.** Changelog (section 10), `bump-version.bash` levels (section 4), and the rewritten workflow with dry run and the publish order of 11.2. | A dry run on GitHub produces the artifact. |
| F | Rehearsal: a real `v1.0.0-rc.1` pre-release, downloaded and played by hand from a clean account. | Checklist ticked. |
| G | `v1.0.0`. | |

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
| D2 | glibc floor with static `libstdc++`, or a musl-static build | **Agreed:** Alpine/musl static console edition, proven by the spike (section 8). The `gcc` container stays for development. A GUI edition will be dynamic. |
| D3 | Where the version number lives during development, and who bumps it | **Agreed:** model 1. `version` is the last released version; dev builds use `git describe`; the release inputs bump it (section 4). |
| D4 | x86_64 only for 1.0 | **Agreed.** |
| D5 | Retire the `/usr/games`, setgid and `/var/games` ideas | **Agreed.** |
| D6 | Static analysis and coverage as gates | **Agreed:** analysis, no new findings; coverage reported. **Spelling is reported, not a gate.** Revisit when the docs are clean. |
| D7 | Changelog | **Agreed:** curated. |
| D8 | Release commit to `main` by the bot | **Agreed.** |
| D9 | Provenance attestation | **Agreed:** included. |
| D10 | User guide in the tarball; man page | **Agreed:** neither. Help points to GitHub Pages. |
| D11 | Keep `docs/site` checked in | **Reversed:** no checked-in site. Versioned docs on a `gh-pages` branch (section 12.2). |
| D12 | Third-party notices: generate the tarball notices file from `docs/src/licenses`, or only link to the published page | **Agreed:** generate. Licenses pages done. |
| D13 | Which docs the Readme and in-game Help link to | **Agreed:** the versioned URL of the running release; `latest/` for development builds and the Readme. |
| D14 | History of the `gh-pages` branch | **Agreed:** ordinary commits; squash later only if the size matters. |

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
