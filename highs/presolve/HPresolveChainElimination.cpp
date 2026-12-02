/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */
/*                                                                       */
/*    This file is part of the HiGHS linear optimization suite           */
/*                                                                       */
/*    Available as open-source under the MIT License                     */
/*                                                                       */
/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */
#include "presolve/HPresolve.h"
#include "presolve/HPresolveUtils.h"

namespace presolve {

// Eliminate continuous columns of short chains of equations (such as storage
// levels in a level equation per time step): the column is removed from its
// other rows by adding a multiple of one of its equations, and then relaxed
// out of that equation as a singleton, whose bounds turn the equation into a
// range row. Each row receives fill from at most one elimination per pass, so
// along a chain every other column is eliminated and rows stay short. Columns
// that appear in a long row (such as a balance row) are left alone, since
// eliminating them would couple the chains through that row. MIP presolve
// only: row additions are not compatible with basis postsolve.
HPresolve::Result HPresolve::chainElimination(
    HighsPostsolveStack& postsolve_stack) {
  const HighsInt maxRowLen = options->presolve_chain_elimination_max_len;
  if (mipsolver == nullptr || maxRowLen <= 0 || may_require_basis_postsolve_)
    return Result::kOk;
  if (!this->allow_rule_[kPresolveRuleZeroCostSingleton]) return Result::kOk;

  std::vector<uint8_t> touched(model->num_row_, 0);
  std::vector<std::pair<HighsInt, double>> others;
  std::vector<HighsInt> pivotPositions;
  HighsInt numEliminated = 0;
  for (HighsInt col = 0; col != model->num_col_; ++col) {
    if (colDeleted[col] ||
        model->integrality_[col] != HighsVarType::kContinuous)
      continue;
    if (colsize[col] < 2 || colsize[col] > 4) continue;

    HighsInt pivotRow = -1;
    double pivotVal = 0.0;
    bool ok = true;
    for (const HighsSliceNonzero& nz : getColumnVector(col)) {
      const HighsInt row = nz.index();
      if (touched[row] || rowsize[row] > maxRowLen) {
        ok = false;
        break;
      }
      if (pivotRow == -1 && isEquation(row)) {
        pivotRow = row;
        pivotVal = nz.value();
      }
    }
    if (!ok || pivotRow == -1) continue;
    if (std::abs(pivotVal) <
        options->presolve_pivot_threshold * getMaxAbsRowVal(pivotRow))
      continue;

    others.clear();
    for (const HighsSliceNonzero& nz : getColumnVector(col))
      if (nz.index() != pivotRow) others.emplace_back(nz.index(), nz.value());
    touched[pivotRow] = 1;
    for (const auto& other : others) touched[other.first] = 1;

    // Adding s times the pivot row to row i changes the pivot row's dual to
    // y_p - s * y_i, while all other row duals keep their meaning. Drop the
    // implied bounds of the pivot row's dual, as other parts of presolve do
    // when a bound's derivation no longer holds.
    if (implRowDualUpper[pivotRow] != kHighsInf)
      changeImplRowDualUpper(pivotRow, kHighsInf, -1);
    if (implRowDualLower[pivotRow] != -kHighsInf)
      changeImplRowDualLower(pivotRow, -kHighsInf, -1);

    for (const auto& other : others) {
      const HighsInt row = other.first;
      if (rowDeleted[row]) continue;
      const double scale = -other.second / pivotVal;
      storeRow(pivotRow);
      postsolve_stack.equalityRowAddition(row, pivotRow, scale,
                                          getStoredRow());
      getRowPositions(pivotRow, pivotPositions);
      for (HighsInt pos : pivotPositions) {
        if (Acol[pos] == col) continue;
        addToMatrix(row, Acol[pos], scale * Avalue[pos]);
      }
      const HighsInt colPos = findNonzero(row, col);
      if (colPos != -1) unlink(colPos);
      addToRowLower(row, static_cast<HighsCDouble>(scale) *
                             model->row_upper_[pivotRow]);
      addToRowUpper(row, static_cast<HighsCDouble>(scale) *
                             model->row_upper_[pivotRow]);
      reinsertEquation(row);
    }

    if (colsize[col] == 1) {
      HPRESOLVE_CHECKED_CALL(zeroCostSingleton(postsolve_stack, col, true));
      if (colDeleted[col]) ++numEliminated;
    }
    HPRESOLVE_CHECKED_CALL(checkLimits(postsolve_stack));
  }
  highsLogDev(options->log_options, HighsLogType::kInfo,
              "Chain elimination: %d columns\n", (int)numEliminated);
  return Result::kOk;
}

}  // namespace presolve
