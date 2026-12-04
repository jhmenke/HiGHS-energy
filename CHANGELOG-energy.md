# HiGHS-energy changelog

This file lists only the changes of the HiGHS-energy fork
(<https://github.com/jhmenke/HiGHS-energy>) on top of upstream HiGHS
(<https://github.com/ERGO-Code/HiGHS>). Upstream changes are described in
`FEATURES.md` and the upstream release notes.

The fork targets large unit commitment MIPs (hundreds of thousands of binaries,
millions of rows) solved with fixed time budgets. Each entry names the fork pull
request that made the change.

## Unreleased

Based on upstream `master` at `68b9b1726` (HiGHS 1.16.0).

### Added

- Unit commitment chain rounding heuristic (source K), run after randomized
  rounding on the first optimal root LP. Integer columns are cut into chains (in
  unit commitment models, one unit's commitment over time) and each chain is
  rounded at one threshold, so that minimum up and down time rows stay satisfied.
  The continuous rest is solved as an LP warm-started from the root basis.
  Thresholds 0.25, 0.5 and 0.75 are tried until the gap reaches the optimality
  limit. New advanced option `mip_heuristic_run_uc_rounding` (default `true`).
  Development knobs: the environment variables `HIGHS_UC_THRESHOLDS` and
  `HIGHS_UC_LP_PRESOLVE`. On window MIPs with 1.47M rows and 187k binaries, its
  best solution is 0.1–0.3 % above the root bound. The existing root heuristics
  reach about 1.1 % or find nothing.
  ([#2](https://github.com/jhmenke/HiGHS-energy/pull/2))
- Advanced option `mip_root_analytic_centre` (default `true`), which skips the
  root analytic-centre computation when `false`. Before this, the computation
  always ran. ([#2](https://github.com/jhmenke/HiGHS-energy/pull/2))

### Changed

- Feasibility jump stops after `max(1 s, 5 % of the time left)` when a time limit
  is set. On a unit commitment MIP it had run for about 600 s without finding a
  solution. ([#4](https://github.com/jhmenke/HiGHS-energy/pull/4))
- `cliquePartition` finds a variable's neighbours through the clique lists
  instead of testing every candidate pair, which took time quadratic in the
  number of binaries. The partition is unchanged. MIP setup on a unit commitment
  model fell from 368 s to 0.0 s.
  ([#3](https://github.com/jhmenke/HiGHS-energy/pull/3))
- `setupIntCols` computes the lock and clique scores once per column instead of
  in every sort comparison. The order is unchanged, and no measurable effect was
  seen. ([#1](https://github.com/jhmenke/HiGHS-energy/pull/1))

### Fixed

- The LP solver of the MIP now uses the user's `presolve_rule_off` and
  `presolve_substitution_maxfillin`. Before this, the LP presolve of the first
  root LP ignored them, so switching off a rule (such as the aggregator, bit 12)
  only took effect in the MIP presolve. On a unit commitment window MIP with
  2.8M rows, switching off the aggregator now takes the whole MIP from 136 s to
  108 s (−21 %); before this fix it gained about 2 %.
  ([#6](https://github.com/jhmenke/HiGHS-energy/pull/6))

- The root analytic-centre IPM now gets the remaining MIP time, at least 1 s.
  Before this it had no time limit, and with one thread the root node could run
  well past `time_limit` (266 s against 150 s on a one-week unit commitment
  model). ([#2](https://github.com/jhmenke/HiGHS-energy/pull/2))
