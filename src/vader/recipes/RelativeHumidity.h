/*
 * (C) Crown Copyright 2023 Met Office.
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

class RelativeHumidity_AParameters : public RecipeParametersBase {
  OOPS_CONCRETE_PARAMETERS(RelativeHumidity_AParameters, RecipeParametersBase)

 public:
  oops::RequiredParameter<std::string> name{
     "recipe name",
     this};
};

// ------------------------------------------------------------------------------------------------
/*! \brief RelativeHumidity_A class defines a recipe for relative humidity
 *
 *  \details This instantiation of RecipeBase produces relative humidity
 *           using air temperature (T), specific humidity (q),
 *           specific humidity assuming saturation (qsat) and the derivative of
 *           the logarithm of the saturation vapour pressure with respect to
 *           air temperature (dlsvpdT) as inputs.
 *           Its purpose is to test for adjoitness the adjoint and tangent code.
 *           WARNING! The output is in percents and not a ratio
 *           WARNING! The tangent-linear code is not the exact tangent linear
 *                    of the non-linear code:
 *           * The TL/AD code to be tested derives relative humidity increments
 *             from q and T increments, and from q, qsat and dlsvpdT states.
 *           * The non-linear code derives relative humidity state from q and
 *             qsat states.
 *
 */
class RelativeHumidity_A : public RecipeBase {
 public:
    static const char Name[];
    static const oops::Variables Ingredients;

    typedef RelativeHumidity_AParameters Parameters_;

    RelativeHumidity_A(const Parameters_ &, const VaderConfigVars &);

    // Recipe base class overrides
    std::string name() const override;
    oops::Variable product() const override;
    oops::Variables ingredients() const override;
    oops::Variables trajectoryVars() const override;
    size_t productLevels(const atlas::FieldSet &) const override;
    atlas::FunctionSpace productFunctionSpace(const atlas::FieldSet &) const override;
    bool hasTLAD() const override { return true; }
    void executeNL(atlas::FieldSet &) override;
    void executeTL(atlas::FieldSet &, const atlas::FieldSet &) override;
    void executeAD(atlas::FieldSet &, const atlas::FieldSet &) override;

 private:
    const VaderConfigVars & configVariables_;
};

// ------------------------------------------------------------------------------------------------

class RelativeHumidity_BParameters : public RecipeParametersBase {
  OOPS_CONCRETE_PARAMETERS(RelativeHumidity_BParameters, RecipeParametersBase)

 public:
  oops::RequiredParameter<std::string> name{
     "recipe name",
     this};

  oops::Parameter<bool> clipRelativeHumidity{
     "clip relative humidity",
     "clip relative humidity to [0, 1]; set to false for rh = q / qsat without bounds",
     true,
     this};
};

// ------------------------------------------------------------------------------------------------
/*! \brief RelativeHumidity_B class defines a recipe for relative humidity
 *
 *  \details This instantiation of RecipeBase produces relative humidity
 *           using modular ingredients. Works with any qsat source.
 *           Formula: rh = q / qsat  (rh = 0 where qsat <= 1e-12)
 *           Inputs: water_vapor_mixing_ratio_wrt_moist_air,
 *                   water_vapor_mixing_ratio_wrt_moist_air_assuming_saturation
 *           Output units: fraction (ESM convention)
 *           Full TL/AD support
 *
 *           Two algorithms, selected with the recipe parameter "clip relative humidity":
 *
 *           * Clipped (default, "clip relative humidity: true")
 *             - NL: rh is clipped to [0, 1], so supersaturation and negative q are removed.
 *             - TL/AD: drh = dq / qsat - q / qsat^2 * dqsat where 0 <= rh < 1, and zero
 *               where the clipping is active (rh >= 1 or rh < 0).
 *             - Trajectory: q, qsat and relative_humidity (rh is needed to know where
 *               the clipping is active).
 *
 *           * Unclipped ("clip relative humidity: false")
 *             - NL: rh = q / qsat with no bounds, so rh > 1 (supersaturation) and rh < 0
 *               (negative q) are kept.
 *             - TL/AD: drh = dq / qsat - q / qsat^2 * dqsat everywhere qsat > 1e-12.
 *               The qsat increment is kept (not held fixed), so the TL is the exact
 *               linearization of the NL.
 *             - Trajectory: q and qsat only.
 */
class RelativeHumidity_B : public RecipeBase {
 public:
    static const char Name[];
    static const oops::Variables Ingredients;

    typedef RelativeHumidity_BParameters Parameters_;

    RelativeHumidity_B(const Parameters_ &, const VaderConfigVars &);

    // Recipe base class overrides
    std::string name() const override;
    oops::Variable product() const override;
    oops::Variables ingredients() const override;
    oops::Variables trajectoryVars() const override;
    size_t productLevels(const atlas::FieldSet &) const override;
    atlas::FunctionSpace productFunctionSpace(const atlas::FieldSet &) const override;
    bool hasTLAD() const override { return true; }
    void executeNL(atlas::FieldSet &) override;
    void executeTL(atlas::FieldSet &, const atlas::FieldSet &) override;
    void executeAD(atlas::FieldSet &, const atlas::FieldSet &) override;

 private:
    const VaderConfigVars & configVariables_;
    const bool clipRelativeHumidity_;
};

}  // namespace vader
