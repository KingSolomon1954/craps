# Royal Craps Release Process

This document describes how a version of Royal Craps goes from a clean `main`
to something a stranger can download from GitHub, install and play, and how
each step is checked. It describes what is built. The owner's step by step
instructions are in `ReleaseHowTo.md`.

## 1. Principles

1. **The Makefile is the process.** Every step is a `make` target that can be
   run on a developer machine. The GitHub workflow only calls them.
2. **Dry run equals real run.** The dry run and the real release run the same
   preparation. The only difference is that the real release then publishes.
3. **Nothing is published until everything is verified.** The repository, the
   GitHub Release and the docs change in the last stage only.
4. **A release is immutable.** A bad version is never fixed in place or
   reused. The next patch supersedes it.
5. **Pinned inputs.** The release build runs in a container image pinned by
   digest, the workflow's actions are pinned by commit, and the tarball is
   assembled with sorted names and fixed timestamps.

## 2. What a Release Is

For version `X.Y.Z`:

| Item | Name | Notes |
|---|---|---|
| Git tag | `vX.Y.Z` | Annotated, on the release commit on `main`. |
| Tarball | `RoyalCraps-X.Y.Z-linux-x86_64.tar.gz` | Section 6. One static executable (section 7). |
| Checksums | `SHA256SUMS` | Covers the tarball. |
| Release notes | GitHub Release body | The `X.Y.Z` section of the changelog, plus install and verify instructions (section 9). |
| Attestation | GitHub build provenance | Proves GitHub built the tarball from this repository (section 11). |
| Docs | GitHub Pages, under `/vX.Y.Z/` | All released versions stay online (section 12). |
| Source | GitHub's automatic source archives | Not built by us. |

A pre-release (`vX.Y.Z-rc.N`) is the same thing marked as a pre-release on
GitHub. It never becomes "latest".

Not produced: `.deb`/`.rpm`, AppImage, Flatpak, Windows, macOS, `aarch64`. The
only distribution channel is GitHub.

## 3. Versioning

### 3.1 The version file and the numbers

Semantic versioning, `MAJOR.MINOR.PATCH` with an optional pre-release suffix,
in the file `version`. It is the single source of truth. CMake, the build info
and `--version` read it.

* **Major**: an incompatible change the player must notice, such as saved data
  that older versions cannot read, or a rule change that alters results.
* **Minor**: new player-visible features that keep saved data working.
* **Patch**: fixes only.

**The `version` file holds the last released version.** Nobody edits it during
development and a feature branch never touches it. The release step bumps it,
and the release commit is the only commit that changes it.

### 3.2 Development builds and release builds

At configure time `tools/cmake/buildinfodefs.cmake` runs
`git describe --tags --long --dirty --match "v[0-9]*"`. The build shows:

| Build | Shows |
|---|---|
| exactly the commit tagged `v1.0.0` | `1.0.0` |
| 37 commits after it | `1.0.0+37.gabc1234` |
| the same with uncommitted changes | `1.0.0+37.gabc1234.dirty` |
| no release tag exists | `0.1.0+dev.gabc1234` |
| not a git tree, nothing supplied | `0.1.0+dev` |

A version string without `+` identifies a release. It is the "version" in
`--version`, the log's first line and the About text, and
`BuildInfo::describe()` returns it.

* **Release builds are stamped from the `version` file.** The release bumps
  `version` before it builds, and creates the tag afterwards, so at build time
  the tag does not exist. The pipeline sets `RELEASE_BUILD=1` and the binary
  shows exactly the contents of `version`.
  The build also concludes this by itself when `version` differs from the last
  release tag, so the debug and coverage stages of a release agree with it.
* **The containers need no git.** `tools/scripts/git-build-info.bash` runs on
  the host and passes the epoch, date, branch, commit and `git describe` to the
  container as `BLD_GIT_*` environment variables, which the CMake file prefers
  over running git. The Debian development container, which does run git over
  a mounted tree owned by another user, passes `-c safe.directory` on each git
  command.
* Stamping happens when CMake configures. A new commit shows in the version
  after the next configure.

### 3.3 Choosing the next version

The release takes two inputs, `LEVEL` (`major`, `minor`, `patch` or `same`) and
`PRERELEASE` (empty, or a suffix such as `rc.1`). `tools/scripts/bump-version.bash`
applies them:

| `version` now | `LEVEL` | `PRERELEASE` | New version |
|---|---|---|---|
| `0.1.0` | `major` | `rc.1` | `1.0.0-rc.1` |
| `1.0.0-rc.1` | `same` | `rc.2` | `1.0.0-rc.2` |
| `1.0.0-rc.2` | `same` | (empty) | `1.0.0` |
| `1.0.0` | `minor` | (empty) | `1.1.0` |
| `1.1.0` | `patch` | (empty) | `1.1.1` |
| `1.1.0` | `patch` | `rc.1` | `1.1.1-rc.1` |

Rules:

* `major`, `minor` and `patch` need a final version to start from. Finish a
  pre-release with `same` first.
* `same` needs a pre-release to start from, and the new suffix must differ from
  the current one. An empty suffix makes the final release.
* A suffix is dot separated identifiers of letters, digits and hyphens, and a
  numeric identifier has no leading zero (`rc.1`, `beta.2`, `rc.10`).
* The gate refuses a version whose tag already exists, locally or on `origin`.

### 3.4 YAML file formats

The player files, tables, manifests, `config.yaml` and `state.yaml` that the
1.0.0 game reads and writes are the **baseline**. The loaders have no code for
earlier development formats. The two paths that existed (the table-wide
`aggregateLimitBasis`, `aggregateMaximumPotentialWin` and
`aggregateMaximumComponentWager` keys, and the `CandE` spelling of the C&E
aggregate key) were removed before 1.0.0.

Every YAML file starts with `formatVersion: 1` (`Ctrl::FormatVersion`). A
file with no version is read as version 1, and a file with a newer version
than the game knows is refused with a message that says so. Writers always
write the current version. The version number goes up only for a change that
an older release cannot read.

From 1.0.0 on:

* The game seeds a user's folders from the shipped files on first run, and
  only creates files that are missing. An existing user file is never
  overwritten, so files written by an older release stay in the old form.
  **A loader must therefore keep reading files written by every earlier
  release of the same major version.**
* A change to a file format that older files cannot satisfy raises
  `FormatVersion::Current`, and is a major version of the game. The loader
  then reads both formats.
* Loaders already tolerate what a hand-edited file may hold: unknown keys are
  ignored and not written back, and a bad entry in a list (a QuickBets entry,
  a bet in a list of last fills) is skipped with a warning and does not stop
  the load. Writers always write the current form.
* Before a release that changed a file format, run the new build against a
  copy of the previous release's user folders (`~/.config/royalcraps`,
  `~/.local/share/royalcraps`, `~/.local/state/royalcraps`) by pointing `HOME`
  at the copy. This check is by hand; the release scripts do not do it.

## 4. Branches and Roles

* Trunk based. Releases are cut from `main`. A branch `release/X.Y.x` can be
  created from a tag when a patch to an old version is needed; the same
  targets work there, and the guard allows `main` and `release/*` only.
* One person decides and starts a release, by hand, from GitHub's Actions page
  (`workflow_dispatch`).
* The release commit is pushed to the branch by the workflow's token. Branch
  protection on that branch must allow it.
* The `Build` workflow must have passed on the commit being released.

## 5. The Release Gate

`make release-check`, with `LEVEL=` and `PRERELEASE=` when a release is
meant, changes nothing and fails on any of these:

* **Tools:** `git`, `python3`, a container tool (`podman` or `docker`), and
  `gh` are present.
* **Files:** the files the process reads exist, and `version` holds a valid
  version.
* **Changelog** (when a level is given): `etc/changelog.md` has entries under
  `## Unreleased`.
* **Git:** on `main` or `release/*`, not detached; the working tree is clean;
  `HEAD` equals `origin/<branch>` after a fetch.
* **Build run:** the `Build` workflow has a passing run for `HEAD`. If `HEAD`
  changed only paths the workflow ignores, there is no such run and the gate
  fails; merge an ordinary commit first. This is also the case right after a
  release, because the release commit skips the build.
* **Tag** (when a level is given): the new version is computable, and its tag
  exists neither locally nor on `origin`.

Offline (`RELEASE_CHECK_OFFLINE=1`, or `make release-check-offline`) the checks
that need the network are skipped and reported as SKIP.

Beyond the gate, the pipeline itself refuses to continue when any of these
fail: the debug and production unit tests, the docs build, the docs checks of
section 12, the tarball verification of section 8, and the final checks of the
publish step (section 10.2).

**Reported, not gating:** static analysis findings, code coverage, and the
spelling check. The analysis and coverage reports are built and published with
the docs of the version.

## 6. The Tarball

### 6.1 Layout

The game looks for its system files at `<exe dir>/../share/royalcraps`, then
`/usr/local/share/royalcraps`, then `/usr/share/royalcraps`
(`ConfigDefaults::findSysSharedDir`), so the unpacked folder runs from
wherever it is put.

```
RoyalCraps-1.0.0/
    bin/royalcraps
    share/royalcraps/config/sys-config.yaml
    share/royalcraps/config/default-config.yaml
    share/royalcraps/players/*.yaml
    share/royalcraps/tables/*.yaml
    share/doc/royalcraps/Readme.md
    share/doc/royalcraps/changelog.md
    share/doc/royalcraps/LICENSE
    share/doc/royalcraps/THIRD-PARTY-NOTICES.txt
    LICENSE
    version
    install.sh
    uninstall.sh
```

* `bin/royalcraps` is the static musl executable of section 7. Only the
  production binary ships.
* `share/royalcraps/images` and `audio` are installed only if the game has
  files for them; none ship today. The game works without them.
* Files are owned by root (0/0), have fixed permissions, and are stamped with
  the time of the last commit (or `SOURCE_DATE_EPOCH`). The tar has sorted
  names and is compressed with `gzip -n`. Given the same static build tree, the
  tarball is byte for byte the same. Two separate compilations are not, because
  the binary carries its build time and builder in its build info.
* The packaged `Readme.md` has its documentation links rewritten from
  `.../craps/latest/` to `.../craps/vX.Y.Z/`.
* The user guide and a man page are not in the tarball. The in-game Help and
  the Readme point to the published docs.

### 6.2 Install rules

`tools/cmake/install-rules.cmake` defines what is installed: the binary, the
`config`, `players` and `tables` YAML files, and the Readme, changelog and
license under `share/doc/royalcraps`. The static build stages with
`cmake --install --strip --prefix`, so the release uses the same rules as
anyone packaging from source. There is no Makefile `install` target for
development builds.

### 6.3 install.sh and uninstall.sh

* `install.sh [--prefix DIR]` copies `bin` and `share` under the prefix:
  `/usr/local` when run as root, `~/.local` otherwise. It writes
  `share/doc/royalcraps/install-manifest.txt` listing what it installed.
* It does not touch the player's own areas. The game creates them on first
  run.
* `uninstall.sh [--prefix DIR]` removes exactly what the manifest lists, and
  says where the player's own data is and that it was left alone.
* Installing is optional. `./bin/royalcraps` runs straight from the unpacked
  folder.

### 6.4 License and third-party notices

* The license stays at `etc/License`. The tarball carries it as `LICENSE` at
  the top and under `share/doc/royalcraps`.
* The libraries are linked into the binary, and their licenses ask that the
  notices travel with copies. `tools/scripts/gen-notices.py` generates
  `THIRD-PARTY-NOTICES.txt` from the published licenses pages in
  `docs/src/licenses`: it reads the page order from `licenses.rst`, takes the
  groups *In the Game* and *In the Static Linux Edition*, skips *Used to Build
  and Test*, strips the reStructuredText markup, and writes one plain text
  file. The pages are the single source of truth.

### 6.5 Naming

`RoyalCraps-X.Y.Z-linux-x86_64.tar.gz`. The platform suffix leaves room for
`linux-aarch64` later.

## 7. The Static Build

The release binary is one fully static executable that needs nothing from the
system it runs on except the Linux kernel.

* **Alpine and musl.** A musl program can link completely statically, which
  glibc effectively cannot. The release is built in a separate container,
  `alpine-static-tools` (`tools/containers/spec-files/dockerfile-alpine-static-tools`,
  names in `tools/submakes/container-names-alpine-static.mak`). The Debian
  based `gcc` container stays for development, debugging, valgrind, coverage,
  static analysis and docs.
* **Libraries are compiled once, in the image.** Conan's prebuilt binaries are
  linked against glibc and must not be mixed with musl, so every Conan library
  is compiled from source at image build time with `conan install --build="*"`
  from `tools/conan/conanfile.py` and its lock file. The result stays in the
  image's Conan cache. A release build compiles only the game. The remotes are
  disabled after the bake, so a missing package fails loudly. The image uses
  the `conancenter2` remote (`center2.conan.io`), as the day-to-day build does.
* **ncurses is the system one.** CMake finds wide ncurses with
  `find_package(Curses)` through `tools/cmake/curses.cmake` and links it
  through the `curses_dep` target, which also defines `NCURSES_WIDECHAR`. In the
  Alpine image it comes from the `ncurses-dev` and `ncurses-static` packages.
  Conan does not supply ncurses.
* **Static link.** `-static` in the linker flags.
* **Pinning.** The image is built, then pushed to `ghcr.io`
  (`make cntr-build-alpine-static-tools`, `make cntr-push-alpine-static-tools`).
  `make cntr-digest-alpine-static-tools` pulls the tag fresh and prints the
  digest the registry serves; that line is recorded as
  `CNTR_ALPINE_STATIC_TOOLS_DIGEST` in the names file. From then on
  `release-build-static` and `cntr-pull-alpine-static-tools` use the image by
  digest. The Alpine base tag is fixed (`3.24`). The image is rebuilt,
  re-pushed and re-pinned only when the Dockerfile, conanfile or lock changes.
  The package on `ghcr.io` is public.
* **Architecture.** x86_64 only.
* **Editions.** This is the console edition. A future GUI cannot be fully
  static, because static musl programs cannot `dlopen` and GUI stacks load
  system libraries and drivers at run time. It will be a separate, dynamic
  glibc edition in its own tarball, see section 15.1.

`make release-build-static` (script `tools/scripts/release-build-static.bash`)
runs the build and the unit tests in that container, and stages the result
with `cmake --install --strip` into `_build/release/static`. `make
release-try-distros` runs the staged binary's `--version` on Debian 12, Ubuntu
22.04 and Fedora 41.

## 8. Verification of the Tarball

`make release-verify` (script `tools/scripts/release-verify.bash`) checks the
finished tarball as a player would meet it. Nothing trusts the build tree: the
tarball is unpacked into a temporary directory outside it. Steps:

1. `SHA256SUMS` matches the tarball.
2. Unpack. There is exactly one top directory, `RoyalCraps-X.Y.Z`.
3. Layout: every required file is present, the executables are executable,
   nothing else is in the tarball, everything is owned by 0/0, the notices are
   not empty, and the packaged Readme links to this version's docs and not to
   `latest/`.
4. Static: `file` says "statically linked" or "static-pie linked", `readelf`
   shows no interpreter and no `NEEDED` entries, and `ldd` says "not a dynamic
   executable" or "statically linked".
5. Version: `bin/royalcraps --version` prints `Royal Craps vX.Y.Z`, where
   `X.Y.Z` is `EXPECT_VERSION` (the pipeline sets it from `version`) or else the
   tarball's own `version` file, and the file name carries the same version.
6. Smoke run from the unpacked folder: `tools/scripts/smoke-run.py` starts the
   game in a pseudo-terminal with an empty `HOME`, reaches the table screen,
   presses `r` for a roll, quits with `Q` then `y`, and needs exit status 0.
   The verifier then expects the state file and the log in the user's state
   directory. A missing user config or data folder is only a warning.
7. Install with `install.sh --prefix` into a temporary directory, repeat the
   smoke run from there, then uninstall and check that no file is left.
8. Other distributions (`make release-verify-distros`, and always in the
   release pipeline): pull Debian 12, Ubuntu 22.04 and Fedora 41, run
   `--version` in each, and repeat the smoke run with `TERM=xterm-256color`,
   `TERM=xterm` and `TERM=linux`, `LANG=C.UTF-8`. The images are pulled first
   and run with `--pull=never`.

The result is `VERIFIED` or `NOT VERIFIED` with the failures listed, and the
exit status says which.

## 9. Changelog and Release Notes

`etc/changelog.md` follows the Keep a Changelog layout. The owner writes
entries for players under `## Unreleased` as work goes in, and commits them.
`tools/scripts/changelog.py` does what the release needs:

* `check`: the Unreleased section has at least one entry. A sub heading or an
  HTML comment is not an entry. The gate runs it.
* `roll`: for a **final** release, Unreleased becomes `## X.Y.Z (date)` and a
  new empty Unreleased goes above it. It refuses an empty Unreleased and a
  version that already has a section.
* `notes`: prints one section.

A **pre-release does not change the changelog.** Its notes are the Unreleased
text under a line saying it is a pre-release. The changelog is rolled once, by
the final release, so it never holds `-rc` sections and 1.0.0 lists
everything.

`tools/scripts/release-notes.bash` writes `_build/release/notes.md`: the
section, then how to check the checksum, unpack and install, the
`gh attestation verify` command, and the link to that version's docs. This
text is the GitHub Release body.

## 10. The Pipeline

### 10.1 Make targets

All in `tools/submakes/release.mak`. `LEVEL` is `major`, `minor`, `patch` or
`same`; `PRERELEASE` is a suffix or empty (section 3.3).

| Target | Stage | What it does |
|---|---|---|
| `release-test-scripts` | 0 | Tests of `bump-version.bash` and `changelog.py`. Seconds. |
| `release-check` | gate | Section 5. Changes nothing. |
| `release-version` | 1 | Computes the new version and writes `version`. |
| `release-build` | 2 | Debug build and unit tests in the `gcc` container; the production binary and its unit tests in the Alpine static container (section 7). |
| `release-analysis` | 3 | Static analysis, then code coverage. |
| `release-docs` | 4 | Builds the docs, then checks they carry this version and real coverage and analysis pages (section 12). |
| `release-notes` | 5 | Section 9. Rolls the changelog (final releases) and writes `_build/release/notes.md`. |
| `release-package` | 6, 7 | Stages the tree, generates the notices, makes the tarball and `SHA256SUMS`. |
| `release-verify-distros` | 8 | Section 8, including the other distributions. |
| `release-outgoing` | | Gathers the tarball, checksums, notes, the new `version` and `changelog.md`, the docs site and `manifest.env` into `_build/release/outgoing`, the folder the workflow hands from the building job to the publishing job. |
| `release-prepare` | 0 to 8 | All of the above, in order. Leaves the new version and changelog in the working tree. |
| `release-dry-run` | | `release-prepare`, then restores `version` and `etc/changelog.md` to exactly what they were before the run (copies are saved first, so an uncommitted edit survives), and prints what the publish step would do. Changes nothing in git. |
| `release-publish` | 9 | Section 10.2. Runs in GitHub Actions, or with `CONFIRM=yes`. |
| `release-docs-stage`, `release-docs-publish` | | Section 12. `release-publish` runs the second; it can also be run alone. |
| `release-check-offline` | | `release-check` without the network checks. |
| `release-reset` | | `git checkout` of `version` and `etc/changelog.md`: back to the last commit. Discards uncommitted edits to them. |
| `release-clean` | | Deletes `_build/release`. |
| `release-major`, `-minor`, `-patch`, `-same` | | Shortcuts for `release-dry-run LEVEL=...`. |

`GATE_ADVISORY=1` lets a dry run continue past a failed gate, to rehearse the
build stages on a feature branch or a dirty tree. Such a run cannot publish:
`release-publish` runs only from `main` or `release/*` at the commit that was
built. Do not run release targets with `make -n`: make executes recipe lines
that contain `$(MAKE)` even then.

### 10.2 What publish does

`tools/scripts/release-publish.bash` (also run by the workflow) publishes a
bundle that `release-prepare` made. It first checks, and changes nothing if
any fails: the bundle's checksums, that its `version` file matches
`manifest.env`, that the notes name the version, that the docs pass their
checks (section 12), that the branch is `main` or `release/*`, that `HEAD` is
the commit the bundle was built from, that the tag does not exist locally or
on `origin`, and that only `version` and `etc/changelog.md` differ in the
working tree. It then runs, in this order, so that each step happens only after
the previous one has succeeded and the early steps are the easiest to undo:

1. Create the GitHub Release as a **draft**, with the tarball and
   `SHA256SUMS` uploaded.
2. Commit `version` and `etc/changelog.md` as `Release vX.Y.Z [skip-all]`,
   create the annotated tag `vX.Y.Z`, and push the commit and the tag
   together, atomically.
3. Publish the draft (marked pre-release, and not "latest", for a
   pre-release).
4. Push the docs to `gh-pages` (section 12). This comes last because a docs
   failure must not undo a release that players can already download.

Failure handling:

* **Before the push in step 2:** the script deletes its draft, removes the
  local tag, and resets the working tree to the commit that was built. Nothing
  was published.
* **If `main` moved** since the build, the atomic push is refused and the case
  above applies. The release is run again from the new head.
* **After the push:** nothing is rolled back. The script says that the tag is
  on `origin` and how to finish by hand: `gh release edit vX.Y.Z --draft=false`
  and `make release-docs-publish`.

## 11. The GitHub Workflow

`.github/workflows/release.yml` is started by hand (`workflow_dispatch`) with
these inputs:

| Input | Meaning |
|---|---|
| `level` | `major`, `minor`, `patch` or `same` |
| `prerelease` | a suffix such as `rc.1`, empty for a final release |
| `dry-run` | default true. Builds everything and uploads the result; publishes nothing. |

Jobs:

* **`guard-branch`**: the run must be on `main` or `release/*`.
* **`prepare`** (permissions `contents: read`, `actions: read`,
  `packages: read`): checks out with tags, installs podman, logs in to
  `ghcr.io` with the workflow token and pulls the pinned Alpine image, runs
  `make release-prepare`, prints the publish plan, and uploads
  `_build/release/outgoing` as the artifact `release-bundle` (14 days). It runs
  the same way on a dry run and a real release.
* **`publish`** (only when `dry-run` is false; `contents: write`,
  `id-token: write`, `attestations: write`): checks out, downloads the bundle,
  builds nothing, attests the tarball with `actions/attest-build-provenance`,
  and runs `release-publish.bash`.

The workflow contains no release logic. One release runs at a time (a second
waits). The skip keywords in commit messages are not read by it.

Every action is pinned to a commit SHA with its version as a comment, by
`tools/scripts/pin-actions.bash`. The script needs `gh`, and is run by the
owner to pin and to take newer versions: edit the `# vN` comments, then run
it. If any lookup fails, no file is changed.

`Build` (`build.yml`, calling `shared-build.yml`) builds, tests, analyzes and
builds the docs on every push. It has `contents: read`, takes no release
input, and does not make a tarball; the tarball is made and verified by the
release dry run and the release only.

**Provenance.** A player can run
`gh attestation verify <tarball> --repo KingSolomon1954/craps` to prove that
GitHub built the tarball from this repository.

**Settings the process depends on:**

* Pages source is "Deploy from a branch", `gh-pages`, folder `/ (root)`.
* The `alpine-static-tools` package is public.
* Branch protection on `main` lets the `github-actions` bot push the release
  commit and tag.

A push made with the workflow token does not start other workflows. That is
wanted for the release commit (which also says `[skip-all]`). GitHub's own
Pages build for the `gh-pages` branch is separate from workflows.

## 12. Versioned Documentation

Several released versions of the docs are online at once, each at a stable
address. `docs/site` is not in the repository; the published docs live on the
`gh-pages` branch, which holds generated content only.

```
index.html          the list of versions, newest stable marked
versions.json       the same list, machine readable
latest/             a copy of the newest stable release's docs
v1.0.0/             complete docs of 1.0.0, never changed afterwards
v1.1.0/
v1.0.0-rc.1/        pre-releases are published but do not move latest/
    index.html, user-guide/, design-doc/, licenses/, doxygen/ ...
    code-coverage/, static-analysis/        reports of that version
```

* Root: `https://kingsolomon1954.github.io/craps/` shows the version list.
  `.../craps/latest/` is the current docs.
* `make release-docs` builds the docs for the version in `version`, after
  analysis and coverage have produced their reports, and checks them (below).
* `make release-docs-stage` and `make release-docs-publish` run
  `tools/scripts/docs-publish-pages.bash`. *Stage* is the dry run: everything
  except the push, in a git worktree at `_build/gh-pages`. *Publish* is the
  same plus the push. The script refuses:
  * a version whose `vX.Y.Z/` folder already exists (`FORCE=yes` replaces it);
  * docs that do not mention the version being published, which are docs built
    for another version;
  * a final release whose coverage or static analysis pages are placeholders
    (`ALLOW_PLACEHOLDER=yes` overrides; a pre-release only warns).
  It copies `_build/site` to `vX.Y.Z/` and commits `Docs vX.Y.Z` as an ordinary
  commit on `gh-pages`. `CHECK_ONLY=yes` runs only the refusals.
* `tools/scripts/docs-versions.py` updates `versions.json` and `index.html`,
  and decides what `latest/` holds: the highest *stable* version by semantic
  version order. A pre-release never moves it, and neither does a patch to an
  older line.
* **Links.** The Readme in the repository links to `.../craps/latest/...`. The
  tarball's copy is rewritten to the version's folder (section 6.1). The
  in-game Help computes its address at run time: `HelpText::docsBaseUrl()`
  gives `.../craps/vX.Y.Z/` for a release build and `.../craps/latest/` for a
  development build (any version containing `+`). A pre-release name can make
  the user guide link wider than the Help dialog; Help then shows the docs
  front page and says to choose User Guide.
* **"All versions"** is a link in the sidebar of every page
  (`docs/src/templates/layout.html`, address set in `docs/src/conf.py`).
* **Correcting old docs.** A release is immutable, but a typo in a published
  version's docs can be fixed with
  `FORCE=yes make release-docs-publish VERSION=X.Y.Z`. This is the one allowed
  exception, and the commit message says it was replaced.
* **Size.** The branch is ordinary commits. If it grows too large, a publish
  may replace the branch with one squashed commit, because every older version
  is carried unchanged in the tree.

## 13. Project Documentation

* **Readme:** the front page of the repository, with links to the latest docs.
  Its Installation section is written for the first release.
* **User guide:** published with the docs, not packaged.
* **Help:** the in-game Help points to the published docs of the running
  release (section 12).
* **Licenses page** (`docs/src/licenses`): the texts of the libraries in the
  game and in the static edition, grouped *In the Game*, *In the Static Linux
  Edition* and *Used to Build and Test*. It is published with the docs and is
  the source of the tarball's notices file.

## 14. Rollback and Hotfix

* A defective release is not edited. Mark it as a pre-release or add a warning
  at the top of its notes, and release the next patch.
* A tag is never moved or deleted once a release is published. A draft that
  never published is deleted by the script, with no tag.
* A fix for an old version branches from its tag as `release/X.Y.x` and goes
  through the same targets.

## 15. Not Built

* Packages other than the tarball (`.deb`, `.rpm`, AppImage, Flatpak), other
  platforms, and `aarch64`.
* An automated saved-data compatibility check (section 3.4 describes the
  manual one).
* Gates on static analysis findings, coverage, or spelling.
* A debug symbols asset.
* Signed artifacts, beyond the build provenance attestation.
* A version dropdown or "old version" banner in the docs.
* A `Build` job that makes and verifies the tarball on every push.
* The graphical edition, planned below.

### 15.1 The graphical edition (planned)

`royalcraps-gui` is in development and is not in any release. The plan is a
second tarball, made, checked and published by the same steps as the console
one wherever possible.

* **Its own build container**, used only for this release, as Alpine is for the
  console. A glibc program needs a C library at least as new as the one it was
  built with, more or less, so the container has to be an old system with a
  new compiler. AlmaLinux 8 has glibc 2.28 and offers GCC 16 as a package
  (`gcc-toolset-16`). The game has not been built there yet.
* **Not the `gcc` container.** It is Debian 13, and a program built there needs
  glibc 2.38: Ubuntu 24.04, Debian 13, Fedora 39 or newer.
* **Linked into the program:** SFML, the other Conan libraries, and the
  compiler's runtime (`-static-libstdc++ -static-libgcc`).
* **From the player's system:** the C library, OpenGL, udev, and the X11
  libraries (X11, Xrandr, Xcursor, Xi). OpenGL has to match the graphics card.
  Desktops have all of these.
* **Also in the tarball:** the fonts in `assets/fonts` with their licenses, and
  the licenses of SFML and its libraries, which have no page in
  `docs/src/licenses` yet.
* **Checks:** open the window on several distributions, in clean containers
  with a virtual display. A developer's own desktop hides missing libraries.
* **Not an AppImage.** One was built and it worked, but it needed two
  downloaded tools, six bundled libraries and scripts of its own, and it ran
  only on recent systems. It could be added later around the same program.

To be done before the first release of it:

* Give the two programs their final names ("Two Programs" in the design
  document, `docs/src/design-doc/view/GuiOverview.inc`).
* Stop both programs from running at the same time. They save the same files.

## 16. Where Things Are

| What | Where |
|---|---|
| Version | `version` |
| Changelog | `etc/changelog.md` |
| Owner's step by step guide | `etc/ReleaseHowTo.md` |
| Make targets | `tools/submakes/release.mak`, `tools/submakes/docs-publish.mak`, `tools/containers/containers.mak` |
| Scripts | `tools/scripts/` (`release-*.bash`, `bump-version.bash`, `changelog.py`, `gen-notices.py`, `smoke-run.py`, `docs-publish-pages.bash`, `docs-versions.py`, `pin-actions.bash`, `git-build-info.bash`, `test-release-scripts.bash`) |
| Tarball install and uninstall | `tools/release/install.sh`, `tools/release/uninstall.sh` |
| Install rules | `tools/cmake/install-rules.cmake` |
| Version stamping | `tools/cmake/buildinfodefs.cmake`, `tools/cmake/BuildInfoDefs.h.in` |
| Static build image | `tools/containers/spec-files/dockerfile-alpine-static-tools`, `tools/submakes/container-names-alpine-static.mak` |
| Workflows | `.github/workflows/release.yml`, `build.yml`, `shared-build.yml` |
| Docs templates and licenses | `docs/src/templates/`, `docs/src/licenses/` |
