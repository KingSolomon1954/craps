# How to Make a Release

Step by step, for the owner. The reasons behind each step are in
`ReleaseProcessSpec.md`, which also describes how it is all built. Everything below is a `make` target or a button on
GitHub. The workflow only calls the same targets, so anything you can do on
GitHub you can rehearse on your own machine first.

Addresses used below:

- Releases:  https://github.com/kingsolomon1954/craps/releases
- Actions:   https://github.com/kingsolomon1954/craps/actions
- Docs:      https://kingsolomon1954.github.io/craps/

## 1. One-time setup (already done unless a check below fails)

- [ ] GitHub Pages deploys from the `gh-pages` branch, root folder.
- [ ] The `alpine-static-tools` package is public.
- [ ] Branch protection on `main` lets the `github-actions` bot push the
      release commit and tag.
- [ ] `tools/scripts/pin-actions.bash` was run, so the workflow actions are
      pinned to commit SHAs.
- [ ] `CNTR_ALPINE_STATIC_TOOLS_DIGEST` in
      `tools/submakes/container-names-alpine-static.mak` is the digest of the
      image in the registry (section 6).

## 2. Before every release

- [ ] Everything you want in the release is merged to `main`.
- [ ] `Build` is green on the newest commit of `main`. Right after a release
      the newest commit is the release commit, which does not run `Build`, so
      merge at least one ordinary commit first.
- [ ] `etc/changelog.md`: the entries under `## Unreleased` say what changed
      for players, and they are **committed**. Commit them on their own
      before anything else.
- [ ] If this release changes a YAML file format (player, table, config,
      state, manifests), the loader still reads files written by the earlier
      releases (`ReleaseProcessSpec.md` section 3.4). Try the new build with
      `HOME` pointed at a copy of the old user folders. A format change that
      old files cannot satisfy is a major version.
- [ ] `git status` is clean, and `git pull` says you are up to date.

## 3. Choose the version

`version` holds the last release. Pick `LEVEL` and `PRERELEASE`:

| You want | version now | LEVEL | PRERELEASE | Result |
|---|---|---|---|---|
| first candidate for 1.0.0 | 0.1.0 | major | rc.1 | 1.0.0-rc.1 |
| next candidate | 1.0.0-rc.1 | same | rc.2 | 1.0.0-rc.2 |
| the final release | 1.0.0-rc.2 | same | (empty) | 1.0.0 |
| bug fix | 1.0.0 | patch | (empty) | 1.0.1 |
| new feature | 1.0.1 | minor | (empty) | 1.1.0 |
| breaking change | 1.1.0 | major | (empty) | 2.0.0 |

A pre-release never becomes "latest" on GitHub or in the docs. It leaves
`etc/changelog.md` alone and uses the Unreleased text as its notes. Only the
final release moves Unreleased under its version and date.

## 4. Rehearse on your machine (optional, 30 to 60 minutes)

```bash
make release-dry-run LEVEL=major PRERELEASE=rc.1
```

It builds everything, tests, verifies the tarball on Debian, Ubuntu and
Fedora, and prints what publishing would do. It puts `version` and
`etc/changelog.md` back exactly as they were. On a feature branch add
`GATE_ADVISORY=1` so the gate does not stop it (such a run can never publish).
Do not use `make -n` on release targets: make runs lines containing `$(MAKE)`
even with `-n`.

## 5. Release on GitHub

### 5.1 Dry run first, every time

- [ ] Actions, Release, **Run workflow**. Branch `main`. Set `level`,
      `prerelease`, and leave **dry-run** ticked.
- [ ] All steps are green.
- [ ] Download the artifact `release-bundle` and unzip it. Look at:
  - [ ] `notes.md`: the text people will read on the Release page.
  - [ ] `manifest.env`: the version and tag are the ones you meant.
  - [ ] `site/`: the docs of this version. View them with
        `cd site && python3 -m http.server 8000`.
  - [ ] `RoyalCraps-X.Y.Z-linux-x86_64.tar.gz`: unpack it, run
        `./bin/royalcraps`, play a few rolls, quit.
  - [ ] `changelog.md`: the rolled changelog (final releases).
- [ ] Anything wrong: fix it on a branch, merge, start again at 2.

### 5.2 The real release

- [ ] Run workflow again, same inputs, **dry-run unticked**. It builds again
      (never trust a stale bundle), then publishes in this order:
      draft Release, release commit and tag pushed together, Release
      published, docs pushed to `gh-pages`.
- [ ] All jobs green.

### 5.3 Check the result

- [ ] The Release page shows `vX.Y.Z` with the tarball and `SHA256SUMS`.
      A pre-release is marked Pre-release and is not "Latest".
- [ ] `git pull`: there is a new commit `Release vX.Y.Z [skip-all]`, and
      `git tag` shows `vX.Y.Z`.
- [ ] Download the tarball somewhere clean and check it:
  ```bash
  sha256sum --check --ignore-missing SHA256SUMS
  gh attestation verify RoyalCraps-X.Y.Z-linux-x86_64.tar.gz --repo kingsolomon1954/craps
  tar xzf RoyalCraps-X.Y.Z-linux-x86_64.tar.gz && cd RoyalCraps-X.Y.Z
  ./bin/royalcraps --version        # Royal Craps vX.Y.Z
  ./bin/royalcraps                  # play
  ```
- [ ] https://kingsolomon1954.github.io/craps/ lists the version. Give the
      Pages build a minute or two. `vX.Y.Z/` opens. For a final release,
      `latest/` shows the same docs.
- [ ] In the game, Help, User Guide shows the `vX.Y.Z` address.

## 6. When the Alpine image changes

Needed when `dockerfile-alpine-static-tools` or a Conan dependency changes.

```bash
make cntr-build-alpine-static-tools
make cntr-push-alpine-static-tools
make cntr-digest-alpine-static-tools    # asks the registry, prints the digest
```

Put the printed `CNTR_ALPINE_STATIC_TOOLS_DIGEST := sha256:...` line in
`tools/submakes/container-names-alpine-static.mak`, commit, merge. Run it
again after every push: the digest changes with the image.

## 7. When something goes wrong

| What you see | What it means and what to do |
|---|---|
| Gate fails, a line says FAIL | The gate lists the reason. Fix it and run again. Nothing was changed. |
| Failed at "changelog ... is empty" | Write and commit entries under Unreleased. |
| Failed at "no passing Build run" | The newest commit of `main` has no green `Build`. Merge an ordinary commit and let it pass. |
| A dry run failed | Nothing was published. Fix the cause and run it again. |
| Real release failed **before** the push | The script deleted its draft Release. Nothing was published. Run again. |
| "The branch moved" / push rejected | Someone merged while it built. The draft was deleted. Run again. |
| Failed **after** the tag was pushed | The log says so and prints what to finish by hand: `gh release edit vX.Y.Z --draft=false`, then `make release-docs-publish`. |
| Release is out but the docs step failed | `make release-docs-publish` finishes it. |
| Docs for a version have a typo | `FORCE=yes make release-docs-publish VERSION=X.Y.Z` replaces that one version's folder. The only allowed edit to a published version. |
| A published release is wrong | Do not delete the tag or the Release. Fix the problem and publish the next version (a patch). Releases are never rewritten. |
| `version` or the changelog changed on your machine after an aborted run | `make release-reset` restores them to the last commit. |

## 8. Notes on the first release (1.0.0)

- [ ] Readme: replace "Installation: To be supplied" with the real steps
      (download, check, unpack, `./install.sh`).
- [ ] Changelog: read the first-release entries again as a player would.
- [ ] Release `1.0.0-rc.1` first and use it for a day. Then `same` with
      `rc.2` if anything had to change, then `same` with an empty
      pre-release for 1.0.0.
- [ ] Until a final release exists, the docs root lists only pre-releases and
      the Readme's `latest/` links do not work.
- [ ] The docs of the test version 0.0.0-test are still on `gh-pages`. Leaving
      them is harmless. To remove them, make one ordinary commit on
      `gh-pages` that deletes the folder `v0.0.0-test`, its entry in
      `versions.json` and its row in `index.html`.
