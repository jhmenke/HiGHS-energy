# HiGHS-energy changelog

This file lists only the changes of the HiGHS-energy fork
(<https://github.com/jhmenke/HiGHS-energy>) on top of upstream HiGHS
(<https://github.com/ERGO-Code/HiGHS>). Upstream changes are described in
`FEATURES.md` and the upstream release notes.

The fork targets large unit commitment MIPs (hundreds of thousands of binaries,
millions of rows) solved with fixed time budgets. Each entry names the fork pull
request that made the change.

## Unreleased

Based on upstream `master` at `ae2dc9ee9` (HiGHS 1.16.0 and later).

### Experimental

- The advanced option `dual_simplex_short_row_penalty` (default `false`)
  divides the leaving merit of basic slacks on rows with at most three
  coefficients by 16 in the serial dual simplex. Equilibration scaling makes
  such rows (unit commitment start-up and minimum up/down rows) attractive
  leaving candidates, which leads to dense bases on flow-based LPs. On three
  six-week flow-based LPs, together with the terminal pivot filter, it cut the
  solve time to 31–40 % of master. This can change the simplex path.
  ([#10](https://github.com/jhmenke/HiGHS-energy/pull/10))

### Added

- Advanced option `presolve_round_near_fixed_columns` (default `false`). When
  on, presolve fixes columns whose bounds are apart by less than the primal
  feasibility tolerance, as HiGHS did up to 1.16.0. Upstream stopped this
  (ERGO-Code/HiGHS#3768) because the small moves of many such columns can add
  up in a row and make a feasible MIP infeasible. On a hardened 168-hour unit
  commitment LP the upstream change leaves 647 more rows after presolve. The
  simplex then takes 1,632 s instead of 1,370 s; with the option on, presolve
  and the iteration path are as before.
  ([#12](https://github.com/jhmenke/HiGHS-energy/pull/12))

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
- Advanced option `presolve_slack_singleton_max_cost` (default `0`, which
  keeps the old behaviour). Presolve removes a continuous singleton column with
  cost c and coefficient a in an equation if |c/a| is at most this value. It
  moves the cost onto the row's other columns, which changes the objective only
  by a constant on the feasible set, and then relaxes the column out like a
  zero-cost singleton, so the equation becomes a ranged row. Postsolve adds c/a
  to the row dual; reduced costs are unchanged. This removes cheap slack columns
  such as spill. The MIP's LP solver uses the option too. On a unit commitment
  model with the aggregator off (`presolve_rule_off = 4096`), value `1` takes a
  window MIP with 2.8M rows from 108 s to 97 s and a bound LP from 620 s to
  411 s, and a 672 h red-black run of such windows from 3554 s to 2707 s
  (−24 %) at the same cost.
  ([#7](https://github.com/jhmenke/HiGHS-energy/pull/7))
- Advanced option `presolve_chain_elimination_max_len` (default `0`: off). MIP
  presolve makes one pass over continuous columns with 2 to 4 entries, all in
  rows with at most this many entries, one of them an equation. Such a column
  (for example a storage level in its level equations) is removed from its other
  rows by adding a multiple of the equation, and then relaxed out of the equation
  like a costed slack singleton, so the equation becomes a ranged row. Each row
  takes part in at most one elimination per pass, so rows stay short; long rows
  such as balance rows are left alone. Not available for LPs, since row
  additions do not support basis postsolve. On a unit commitment window MIP with
  2.8M rows (aggregator off, `presolve_slack_singleton_max_cost = 1`), value `8`
  removes 24,399 columns and takes the MIP from 97 s to 89 s; a 672 h red-black
  run of such windows went from 2707 s to 2653 s.
  ([#8](https://github.com/jhmenke/HiGHS-energy/pull/8))

### Changed

- HiPO uses upstream's faster factorisation (`highs/ipm/hipo/factorhighs` and
  `auxiliary` at ERGO-Code/HiGHS `38794606c`): less memory allocation, own
  kernels for small dense blocks and tree parallelism for all but small
  factorisations. The interior point loop, with this fork's stopping rule,
  stays. Upstream also fixed the static regularisation, which pivoting had
  swapped between primal and dual and added twice. With the intended 1e-10, the
  dual objective of a flow-based LP stalled at a relative gap of 4e-5, so the
  pivots keep the values that were in effect (2e-12, and 2e-10 for the primal
  block of the augmented system). With two random seeds, the LP (847,000 rows
  after presolve) takes 328 and 315 s instead of 473 and 471 s on one thread, and
  247 and 253 s instead of 403 and 377 s on 6 threads.

- Continuous integration runs only `.github/workflows/energy.yml`: Linux
  Release with all unit tests, Linux Debug, and Windows and macOS Release,
  each with `ctest`. The README shows its status instead of upstream's build,
  PyPI, NuGet and Conan badges. Upstream's 60 workflows for other interfaces, packages and
  platforms are removed.
  ([#15](https://github.com/jhmenke/HiGHS-energy/pull/15),
  [#17](https://github.com/jhmenke/HiGHS-energy/pull/17))

- `README.md` opens with a HiGHS-energy section: what the fork is for and an
  LP benchmark against HiGHS 1.16.1 on European unit commitment windows.
  ([#13](https://github.com/jhmenke/HiGHS-energy/pull/13))

- Skip unused terminal U pivots when computing serial dual steepest-edge
  weights on models with many long columns. Gathering the requested
  terminal values by row can change floating-point summation order.
  The reduced vector density can also change the simplex path.
  ([#9](https://github.com/jhmenke/HiGHS-energy/pull/9))

- Feasibility jump stops after `max(1 s, 5 % of the time left)` when a time limit
  is set. On a unit commitment MIP it had run for about 600 s without finding a
  solution. ([#4](https://github.com/jhmenke/HiGHS-energy/pull/4))
- `setupIntCols` computes the lock and clique scores once per column instead of
  in every sort comparison. The order is unchanged, and no measurable effect was
  seen. ([#1](https://github.com/jhmenke/HiGHS-energy/pull/1))

### Removed

- The advanced option `mip_root_analytic_centre` (#2). Upstream's
  `mip_find_analytic_centre` does the same, with the same default `true`.
- The fork's clique-list neighbour search in `cliquePartition` (#3). Upstream
  now finds the neighbours through the cliques in the same way.

### Fixed

- If HiPO hands IPX a feasible point with a relative gap of at most 1e-3 and IPX
  then breaks down while improving it, IPX returns to that point and runs
  crossover from there. Before, it reported "no progress" without running
  crossover, HiGHS dropped the point and simplex started from scratch. On a
  flow-based LP with 5.3 million rows where this happens, 6 threads now reach the
  optimum in 1,905 s, with 3,630 simplex iterations after crossover. Before,
  simplex had done 419,000 iterations at the time limit of 2,400 s and was still
  infeasible. Simplex still cleans up after crossover, so the solution is as
  accurate as before.
- With an interior point solver as `mip_lp_solver`, two parts of the MIP solver
  now use it as intended:
  - The LP after unit commitment chain rounding (source K) is presolved and
    solved from scratch by that solver. Before, simplex solved it from the root
    basis, also after an interior point root LP, because interior point only
    runs without a basis.
  - The MIP's LPs use the user's `ipm_optimality_tolerance` and
    `start_crossover_tolerance`. Before, they always used the defaults.

  On a flow-based window MIP with 3.1 million rows and `mip_lp_solver = hipo`,
  the solve time falls from 2,766 s to 1,092 s with the same solution and
  bound. MIPs with the default `mip_lp_solver` are not affected.
  ([#22](https://github.com/jhmenke/HiGHS-energy/pull/22))
- Two steps after the interior point solver on large LPs are faster:
  - Simplex clean-up after an imprecise crossover (IPX or HiPO) now runs primal
    simplex without perturbation. The basis is close to optimal, and dual
    simplex with perturbed costs moved it away. If primal simplex ends without
    a conclusion, the clean-up continues with the user's options. On a
    flow-based LP with 2.9 million rows, the clean-up takes 3,142 iterations
    and 23 s instead of 126,526 iterations and 1,378 s from the same basis.
  - If HiPO stagnates at a point that HiGHS accepts, crossover starts at once
    (`run_crossover = on`). Before, IPX first iterated to the tighter IPM
    tolerances. On another LP of that size this cut the solve from 1,547 s to
    1,065 s.

  ([#21](https://github.com/jhmenke/HiGHS-energy/pull/21))

- The simplex clean-up after postsolve no longer discards an almost optimal
  basis because of a few dual infeasibilities. With fewer than 1,000 primal and
  dual infeasibilities, and primal ones below 1e-3, it now keeps the costs
  unperturbed and removes the dual infeasibilities by flips and shifts. On a
  flow-based LP with 3.6 million rows, 4 dual infeasibilities had led to more
  than 248,000 clean-up iterations; it now takes 17 iterations and 7 s from the
  same basis. MIP node LPs are not affected.
  ([#20](https://github.com/jhmenke/HiGHS-energy/pull/20))
- HiPO no longer stops with "no progress" while short steps still reduce the
  complementarity gap. After five steps in a row below 5 %, it now stops only if
  they reduced mu by less than 5 % in total. On the root LP of a flow-based
  window MIP (847,000 rows after presolve), HiPO stopped after 48 iterations and
  the solve reached its limit of 2,700 s in IPX. Now HiPO converges and the
  whole solve takes 600 s.
  ([#23](https://github.com/jhmenke/HiGHS-energy/pull/23))

- Unit test `3015` in `check/TestSemiVariables.cpp` turns the chain rounding
  heuristic off. With it on, the fork finds an incumbent without the
  semi-variable infeasibility the test checks for, and the test failed.
  ([#16](https://github.com/jhmenke/HiGHS-energy/pull/16))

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
