/*
 * (C) Crown Copyright 2024 Met Office.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 */


#pragma once

#include <string>
#include <vector>

#include "atlas/field/FieldSet.h"
#include "atlas/functionspace/FunctionSpace.h"
#include "vader/RecipeBase.h"

namespace vader
{

// -------------------------------------------------------------------------------------------------

/*! \brief The class 'SaturationSpecificHumidity_A' defines a recipe for
 *         'saturation specific humidity (qsat)'
 *
 *  \details This instantiation of RecipeBase produces saturation specific humidity (qsat)
 *           using air pressure, saturation vapour pressure (svp), and air temperature as inputs.
 *
 */
class SaturationSpecificHumidity_A : public RecipeBase
{
 public:
    static const char Name[];

    typedef EmptyRecipeParameters Parameters_;

    SaturationSpecificHumidity_A(const Parameters_ &, const VaderConfigVars &);

    std::string name() const override;
    oops::Variable product() const override;
    oops::Variables ingredients() const override;
    size_t productLevels(const atlas::FieldSet &) const override;
    atlas::FunctionSpace productFunctionSpace(const atlas::FieldSet &) const override;

    void executeNL(atlas::FieldSet &) override;
};

// -------------------------------------------------------------------------------------------------

class SaturationSpecificHumidity_BParameters : public RecipeParametersBase {
  OOPS_CONCRETE_PARAMETERS(SaturationSpecificHumidity_BParameters, RecipeParametersBase)
 public:
};

// -------------------------------------------------------------------------------------------------

/*! \brief The class 'SaturationSpecificHumidity_B' defines a recipe for qsat
 *
 *  \details This instantiation of RecipeBase produces saturation specific humidity (qsat)
 *           using exact formula with TL/AD support.
 *           Inputs: svp, air_pressure
 *           Output: water_vapor_mixing_ratio_wrt_moist_air_assuming_saturation (kg/kg)
 *
 *           Formula: qsat = 0.622 * es / (p - 0.378 * es)
 *
 *           This is the thermodynamic saturation specific humidity, independent of the actual q.
 */
class SaturationSpecificHumidity_B : public RecipeBase
{
 public:
    static const char Name[];
    static const oops::Variables Ingredients;

    typedef SaturationSpecificHumidity_BParameters Parameters_;

    SaturationSpecificHumidity_B(const Parameters_ &, const VaderConfigVars &);

    std::string name() const override;
    oops::Variable product() const override;
    oops::Variables ingredients() const override;
    size_t productLevels(const atlas::FieldSet &) const override;
    atlas::FunctionSpace productFunctionSpace(const atlas::FieldSet &) const override;

    bool hasTLAD() const override { return true; }
    void executeNL(atlas::FieldSet &) override;
    oops::Variables trajectoryVars() const override;
    void executeTL(atlas::FieldSet &, const atlas::FieldSet &) override;
    void executeAD(atlas::FieldSet &, const atlas::FieldSet &) override;

 private:
    const VaderConfigVars & configVariables_;
};

// -------------------------------------------------------------------------------------------------

// -------------------------------------------------------------------------------------------------

class WaterVaporMixingRatioWrtMoistAirAtSaturation_BParameters : public RecipeParametersBase {
  OOPS_CONCRETE_PARAMETERS(WaterVaporMixingRatioWrtMoistAirAtSaturation_BParameters,
                           RecipeParametersBase)
 public:
};

// -------------------------------------------------------------------------------------------------

/*! \brief The class 'WaterVaporMixingRatioWrtMoistAirAtSaturation_B' defines a recipe for
 *         saturation specific humidity as saturation vapor density over moist-air density:
 *         qsat = eps * svp * (1 + zvir * q) / p,   eps = Rd/Rv, zvir = Rv/Rd - 1
 *
 *  \details Input: svp, air_pressure, water_vapor_mixing_ratio_wrt_moist_air
 *           Output: water_vapor_mixing_ratio_wrt_moist_air_assuming_saturation
 *
 *           Definition: qsat is the saturation vapor density divided by the density of the
 *           actual moist air, rho_vs / rho = (es / (Rv T)) / (p / (Rd T (1 + zvir q))).
 *           This differs from the thermodynamic saturation specific humidity of
 *           SaturationSpecificHumidity_B, eps * es / (p - (1 - eps) * es), the specific
 *           humidity the air would have if it were saturated at the same p and T.
 *           - The two agree exactly for saturated air: setting q = qsat above and solving gives
 *             eps * es / (p - eps * zvir * es), and eps * zvir = 1 - eps.
 *           - For subsaturated air this recipe gives a smaller qsat, by the factor
 *             (1 + zvir q) / (1 + zvir qsat_B). At 300 K and 1000 hPa: -1.3% for q = 0,
 *             -0.4% for q = 0.015 kg/kg.
 *           - It depends on q, so it has a q sensitivity in the TL/AD that _B does not.
 */
class WaterVaporMixingRatioWrtMoistAirAtSaturation_B : public RecipeBase
{
 public:
    static const char Name[];
    static const oops::Variables Ingredients;

    typedef WaterVaporMixingRatioWrtMoistAirAtSaturation_BParameters Parameters_;

    WaterVaporMixingRatioWrtMoistAirAtSaturation_B(const Parameters_ &, const VaderConfigVars &);

    std::string name() const override;
    oops::Variable product() const override;
    oops::Variables ingredients() const override;
    size_t productLevels(const atlas::FieldSet &) const override;
    atlas::FunctionSpace productFunctionSpace(const atlas::FieldSet &) const override;

    bool hasTLAD() const override { return true; }
    void executeNL(atlas::FieldSet &) override;
    oops::Variables trajectoryVars() const override;
    void executeTL(atlas::FieldSet &, const atlas::FieldSet &) override;
    void executeAD(atlas::FieldSet &, const atlas::FieldSet &) override;

 private:
    const VaderConfigVars & configVariables_;
};

}  // namespace vader
