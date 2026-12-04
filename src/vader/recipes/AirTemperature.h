/*
 * (C) Crown Copyright 2022 Met Office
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
#include "mo/constants.h"
#include "oops/util/parameters/Parameter.h"
#include "oops/util/parameters/RequiredParameter.h"
#include "vader/RecipeBase.h"

namespace vader {

class AirTemperature_A_Parameters : public RecipeParametersBase {
  OOPS_CONCRETE_PARAMETERS(AirTemperature_A_Parameters, RecipeParametersBase)

 public:
  oops::RequiredParameter<std::string> name{
     "recipe name",
     this};
};

class AirTemperature_B_Parameters : public RecipeParametersBase {
  OOPS_CONCRETE_PARAMETERS(AirTemperature_B_Parameters, RecipeParametersBase)

 public:
  oops::RequiredParameter<std::string> name{
     "recipe name",
     this};
};

class AirTemperature_C_Parameters : public RecipeParametersBase {
  OOPS_CONCRETE_PARAMETERS(AirTemperature_C_Parameters, RecipeParametersBase)

 public:
  oops::RequiredParameter<std::string> name{
     "recipe name",
     this};

  oops::Parameter<double> referencePressure{
     "reference pressure",
     mo::constants::p_zero,
     this};
};

// ------------------------------------------------------------------------------------------------
/* CCPP Names for (hopefully near) future:
 *  \brief AirTemperature_A class defines a recipe for air_temperature_at_interface
 *         from air_potential_temperature_at_interface and
 *         dimensionless_exner_function_at_interface
 *
 *         NL air_temperature_at_interface = air_potential_temperature_at_interface
 *                                              * dimensionless_exner_function_at_interface
 */
/*! \brief AirTemperature_A class defines a recipe for air_temperature
 *         from air_potential_temperature and exner
 *
 *         NL air_temperature = air_potential_temperature * exner
 */
class AirTemperature_A : public RecipeBase {
 public:
    static const char Name[];
    static const oops::Variables Ingredients;

    typedef AirTemperature_A_Parameters Parameters_;

    AirTemperature_A(const Parameters_ &, const VaderConfigVars &);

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
};

// ------------------------------------------------------------------------------------------------
/*! \brief AirTemperature_B class defines a recipe for temperature from virtual temperature
 *         and specific humidity.
 *
 *         NL air_temperature = virtual_temperature /
 *                              (1 + epsilon_star * water_vapor_mixing_ratio_wrt_moist_air)
 *            with epsilon_star = 1/epsilon - 1
 */
class AirTemperature_B : public RecipeBase {
 public:
    static const char Name[];
    static const oops::Variables Ingredients;

    typedef AirTemperature_B_Parameters Parameters_;

    AirTemperature_B(const Parameters_ &, const VaderConfigVars &);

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

// ------------------------------------------------------------------------------------------------
/*! \brief AirTemperature_C class defines a recipe for air_temperature from
 *         air_potential_temperature and air_pressure.
 *
 *  \details Unlike AirTemperature_A, which takes the Exner function as an ingredient, this
 *           recipe computes it from air_pressure. Reads "kappa" (R_d / c_p) from model data.
 *           The reference pressure p0 (Pa) is the "reference pressure" parameter, default
 *           mo::constants::p_zero.
 *           (See https://glossary.ametsoc.org/wiki/Potential_temperature)
 *
 *           NL air_temperature (K) = air_potential_temperature (K) * exner,
 *              with exner = (air_pressure (Pa) / p0)^kappa
 *           TL dT = exner * dtheta + kappa * T / p * dp
 *           AD dtheta += exner * dT;  dp += kappa * T / p * dT;  dT = 0
 */
class AirTemperature_C : public RecipeBase {
 public:
    static const char Name[];
    static const oops::Variables Ingredients;

    typedef AirTemperature_C_Parameters Parameters_;

    AirTemperature_C(const Parameters_ &, const VaderConfigVars &);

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
    const double p0_;
};

}  // namespace vader

