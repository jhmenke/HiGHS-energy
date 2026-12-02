/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */
/*                                                                       */
/*    This file is part of the HiGHS linear optimization suite           */
/*                                                                       */
/*    Available as open-source under the MIT License                     */
/*                                                                       */
/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */
#include "presolve/HPresolve.h"

namespace presolve {

HPresolve::Result HPresolve::zeroCostSingleton(
    HighsPostsolveStack& postsolve_stack, HighsInt col, bool anyCost) {
  assert(this->allow_rule_[kPresolveRuleZeroCostSingleton]);
  // For a double-sided row b_0 <= a^Tx + cs <= b_1,
  // where s is a singleton continuous column with 0 cost,
  // relax s out as its value can be determined in postsolve.
  // The row may now admit additional reductions afterwards.
  // Dual fixing already handles single-sided row case with fixings.
  double dualShift = 0.0;
  if (model->integrality_[col] == HighsVarType::kInteger ||
      colsize[col] != 1) {
    return Result::kOk;
  }
  if (model->col_cost_[col] != 0.0) {
    // A cheap slack (such as spill) in an equation: move its cost onto the
    // row's other columns by subtracting a multiple of the equation from the
    // objective, which changes it only by a constant on the feasible set,
    // then relax the slack out as a zero-cost singleton. Postsolve adds the
    // multiple to the row dual; reduced costs are unchanged.
    if (!anyCost && options->presolve_slack_singleton_max_cost <= 0.0)
      return Result::kOk;
    const HighsInt pos = colhead[col];
    const HighsInt eqrow = Arow[pos];
    if (!isEquation(eqrow)) return Result::kOk;
    const double multiple = model->col_cost_[col] / Avalue[pos];
    if (!anyCost &&
        std::abs(multiple) > options->presolve_slack_singleton_max_cost)
      return Result::kOk;
    // The row dual of the new objective is smaller by the multiple. Shift its
    // implied bounds, so that they stay consistent with the new costs in the
    // implied dual row activity bounds of the row's columns. Implied bounds
    // of other row duals derived from them stay valid, since c_k - a_k^T y
    // is unchanged.
    if (implRowDualUpper[eqrow] != kHighsInf)
      changeImplRowDualUpper(eqrow, implRowDualUpper[eqrow] - multiple,
                             rowDualUpperSource[eqrow]);
    if (implRowDualLower[eqrow] != -kHighsInf)
      changeImplRowDualLower(eqrow, implRowDualLower[eqrow] - multiple,
                             rowDualLowerSource[eqrow]);
    for (const HighsSliceNonzero& nz : getRowVector(eqrow)) {
      if (nz.index() == col) continue;
      model->col_cost_[nz.index()] -= multiple * nz.value();
      if (std::abs(model->col_cost_[nz.index()]) <= options->small_matrix_value)
        model->col_cost_[nz.index()] = 0.0;
      markChangedCol(nz.index());
    }
    model->offset_ += multiple * model->row_lower_[eqrow];
    model->col_cost_[col] = 0.0;
    dualShift = multiple;
  }
  assert(!colDeleted[col]);

  HighsInt nzPos = colhead[col];
  HighsInt row = Arow[nzPos];
  assert(!rowDeleted[row]);
  // Row must be ranged, but why can't it be an equation?
  const bool was_equation = isEquation(row);
  if (!isRanged(row)) return Result::kOk;

  double coef = Avalue[nzPos];

  if (std::abs(coef) == kHighsInf) return Result::kOk;

  const bool logging_on = analysis_.logging_on_;
  if (logging_on)
    analysis_.startPresolveRuleLog(kPresolveRuleZeroCostSingleton);
  storeRow(row);

  double lb = model->col_lower_[col];
  double ub = model->col_upper_[col];
  double change_from_col_lb = coef * lb;
  double change_from_col_ub = coef * ub;

  double newRowLower =
      model->row_lower_[row] - std::max(change_from_col_lb, change_from_col_ub);
  double newRowUpper =
      model->row_upper_[row] - std::min(change_from_col_lb, change_from_col_ub);

  postsolve_stack.zeroCostSingleton(row, col, model->row_lower_[row],
                                    model->row_upper_[row], newRowLower,
                                    newRowUpper, lb, ub, coef, getStoredRow(),
                                    dualShift);

  changeRowLower(row, newRowLower);
  changeRowUpper(row, newRowUpper);
  if (was_equation && newRowLower != newRowUpper &&
      eqiters[row] != equations.end()) {
    equations.erase(eqiters[row]);
    eqiters[row] = equations.end();
  }

  // Delete the singleton column
  markColDeleted(col);
  unlink(nzPos);

  analysis_.logging_on_ = logging_on;
  if (logging_on) analysis_.stopPresolveRuleLog(kPresolveRuleZeroCostSingleton);

  return checkLimits(postsolve_stack);
}

}  // namespace presolve
