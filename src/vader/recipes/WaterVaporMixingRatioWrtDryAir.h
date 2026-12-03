/*
 * (C) Copyright 2024 UCAR
 * (C) Crown Copyright 2025 Met Office.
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

class WaterVaporMixingRatioWrtDryAir_AParameters : public RecipeParametersBase {
  OOPS_CONCRETE_PARAMETERS(WaterVaporMixingRatioWrtDryAir_AParameters,
                           RecipeParametersBase)

 public:
  oops::RequiredParameter<std::string> name{
     "recipe name",
     this};
};

class WaterVaporMixingRatioWrtDryAir_BParameters : public RecipeParametersBase {
  OOPS_CONCRETE_PARAMETERS(WaterVaporMixingRatioWrtDryAir_BParameters,
                           RecipeParametersBase)

 public:
  oops::RequiredParameter<std::string> name{
     "recipe name",
     this};
};

class WaterVaporMixingRatioWrtDryAir_CParameters : public RecipeParametersBase {
  OOPS_CONCRETE_PARAMETERS(WaterVaporMixingRatioWrtDryAir_CParameters,
                           RecipeParametersBase)

 public:
  oops::RequiredParameter<std::string> name{
     "recipe name",
     this};
};

// ------------------------------------------------------------------------------------------------
/*! \brief WaterVaporMixingRatioWrtDryAir_A class defines a recipe for water
 *         vapor mixing ratio wrt dry air
 *
 *  \details This instantiation of RecipeBase produces the water vapor mixing ratio wrt dry air
 *          increment using the increment of water vapor mixing ratio wrt moist air
 *          and condensed water
 *          The trajectory uses quantities that involve mixing ratios wrt dry air
 */
class WaterVaporMixingRatioWrtDryAir_A : public RecipeBase {
 public:
    static const char Name[];
    static const oops::Variables Ingredients;

    typedef WaterVaporMixingRatioWrtDryAir_AParameters Parameters_;

    WaterVaporMixingRatioWrtDryAir_A(const Parameters_ &, const VaderConfigVars &);

    // Recipe base class overrides
    std::string name() const override;
    oops::Variable product() const override;
    oops::Variables ingredients() const override;
    size_t productLevels(const atlas::FieldSet &) const override;
    oops::Variables trajectoryVars() const override;
    atlas::FunctionSpace productFunctionSpace(const atlas::FieldSet &) const override;
    bool hasTLAD() const override { return true; }
    bool hasNL() const override { return false; }
    void executeTL(atlas::FieldSet &, const atlas::FieldSet &) override;
    void executeAD(atlas::FieldSet &, const atlas::FieldSet &) override;

 private:
};

// ------------------------------------------------------------------------------------------------
/*! \brief WaterVaporMixingRatioWrtDryAir_B class defines a recipe for water
 *         vapor mixing ratio wrt dry air
 *
 *  \details This instantiation of RecipeBase produces the water vapor mixing ratio wrt dry air
 *          increment using the increment of water vapor mixing ratio wrt moist air
 *          and condensed water
 *          The trajectory uses quantities that involve mixing ratios wrt moist air
 *          and condensed water.
 *          This is the more standard recipe
 */
class WaterVaporMixingRatioWrtDryAir_B : public RecipeBase {
 public:
    static const char Name[];
    static const oops::Variables Ingredients;

    typedef WaterVaporMixingRatioWrtDryAir_BParameters Parameters_;

    WaterVaporMixingRatioWrtDryAir_B(const Parameters_ &, const VaderConfigVars &);

    // Recipe base class overrides
    std::string name() const override;
    oops::Variable product() const override;
    oops::Variables ingredients() const override;
    size_t productLevels(const atlas::FieldSet &) const override;
    oops::Variables trajectoryVars() const override;
    atlas::FunctionSpace productFunctionSpace(const atlas::FieldSet &) const override;
    bool hasTLAD() const override { return true; }
    bool hasNL() const override { return true; }
    void executeNL(atlas::FieldSet &) override;
    void executeTL(atlas::FieldSet &, const atlas::FieldSet &) override;
    void executeAD(atlas::FieldSet &, const atlas::FieldSet &) override;

 private:
};

// ------------------------------------------------------------------------------------------------
/*! \brief WaterVaporMixingRatioWrtDryAir_C class defines a recipe for
 *         water_vapor_mixing_ratio_wrt_dry_air (r) from
 *         water_vapor_mixing_ratio_wrt_moist_air (q).
 *
 *  \details Use this recipe when the model's moist air excludes condensed water. _A and _B
 *           take ratios wrt moist air and condensed water instead.
 *
 *           NL r = q / (1 - q)
 *           TL dr = dq / (1 - q)^2
 *           AD dq += dr / (1 - q)^2;  dr = 0
 */
class WaterVaporMixingRatioWrtDryAir_C : public RecipeBase {
 public:
    static const char Name[];
    static const oops::Variables Ingredients;

    typedef WaterVaporMixingRatioWrtDryAir_CParameters Parameters_;

    WaterVaporMixingRatioWrtDryAir_C(const Parameters_ &, const VaderConfigVars &);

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
    oops::Variables trajectoryVars() const override;

 private:
    const VaderConfigVars & configVariables_;
};

}  // namespace vader
