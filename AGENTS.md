# HiGHS-energy development instructions

This repository is HiGHS-energy, a fork of HiGHS
(<https://github.com/ERGO-Code/HiGHS>) for large unit commitment MIPs. Upstream
HiGHS code, documentation and conventions apply unless this file says otherwise.
Follow `CONTRIBUTING.md` and the existing code style (`.clang-format`).

## Branches and pull requests

- `master` holds upstream HiGHS plus the fork's changes. Every change reaches it
  through a pull request that is squash-merged, so each fork change is one commit.
- Name branches `feat/<name>` for new behaviour, `fix/<name>` for bug fixes and
  `docs/<name>` for documentation-only changes. Base them on the current `master`.
- Upstream syncs are the exception: they must keep upstream's commits as
  ancestors of `master`, so they are never squashed. A squashed sync hides
  them: the next sync re-merges everything since the fork point and GitHub
  reports the fork hundreds of commits behind. This repository allows only
  squash merges, so a sync lands without the merge button:
  1. On a branch from `master`, merge upstream `master` or a release tag with a
     merge commit, open a pull request and let its checks run.
  2. Fetch `master` and check that the branch contains it:
     `git merge-base --is-ancestor fork/master HEAD`.
  3. Push the branch to `master` as a fast-forward:
     `git push fork HEAD:master`. GitHub marks the pull request as merged.
  4. Check that `git merge-base --is-ancestor <upstream commit> fork/master`
     succeeds.
- Keep one change per branch, so that it can later be offered upstream as an
  issue or pull request on its own.

## Changelog

Update `CHANGELOG-energy.md` in the same branch as the code for every change that
affects behaviour or results: new or changed features, bug fixes, options and
defaults, performance, public APIs and build options.

## Checks

Build and run the unit tests before opening a pull request:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

For changes to MIP heuristics or the MIP search, also report the effect on at
least one unit commitment model: solution, bound, gap and time, before and after.

## Continuous integration

`.github/workflows/energy.yml` is the only workflow: a Linux Release build with
all unit tests, a Linux Debug build, and Windows and macOS Release builds,
each with `ctest`. The README's one status badge shows this workflow. Upstream's other workflows were removed. When merging upstream `master`,
keep them deleted: resolve their modify/delete conflicts with `git rm`, and
delete any workflow upstream adds.
