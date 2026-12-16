/*
 * (C) Copyright 2026 UCAR
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 */

#pragma once

#include <map>
#include <string>
#include <vector>

#include "atlas/field/FieldSet.h"
#include "atlas/functionspace/FunctionSpace.h"
#include "oops/util/parameters/Parameter.h"
#include "oops/util/parameters/RequiredParameter.h"
#include "vader/RecipeBase.h"

namespace vader {

class TropopausePressure_A_Parameters : public RecipeParametersBase {
  OOPS_CONCRETE_PARAMETERS(TropopausePressure_A_Parameters, RecipeParametersBase)

 public:
  oops::RequiredParameter<std::string> name{
     "recipe name",
     this};
};

// -------------------------------------------------------------------------------------------------

/*! \brief TropopausePressure_A computes tropopause pressure
 *
 *  \details Follows Greg Thompson's tropprs_th in fv3-jedi and mpas-jedi, for either level
 *           order. Walking down from 150 hPa, the tropopause is the midpoint of the first window
 *           with dtheta/dz below 10 K / 1500 m. A window widens downward to span 35 hPa, but
 *           stops at 700 hPa. If no window passes, the result is the second level below 50 hPa.
 *           tropprs_th takes the lowest window instead. Reads "kappa", "reference_pressure" and
 *           "levels_are_top_down" from model data.
 */
class TropopausePressure_A : public RecipeBase {
 public:
  static const char Name[];
  static const oops::Variables Ingredients;

  typedef TropopausePressure_A_Parameters Parameters_;

  TropopausePressure_A(const Parameters_ &, const VaderConfigVars &);

  // Recipe base class overrides
  std::string name() const override;
  oops::Variable product() const override;
  oops::Variables ingredients() const override;
  size_t productLevels(const atlas::FieldSet &) const override;
  atlas::FunctionSpace productFunctionSpace(const atlas::FieldSet &) const override;
  bool hasTLAD() const override { return true; }
  void executeNL(atlas::FieldSet &) override;
  void executeTL(atlas::FieldSet &, const atlas::FieldSet &) override;
  void executeAD(atlas::FieldSet &, const atlas::FieldSet &) override;

 private:
  const VaderConfigVars & configVariables_;
};

}  // namespace vader
