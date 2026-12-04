/*
 * (C) Copyright 2025 UCAR
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 */

#include <cmath>
#include <iostream>
#include <vector>

#include "oops/util/for_each.h"
#include "oops/util/Logger.h"
#include "vader/recipes/AirTemperature.h"

namespace vader
{
// ------------------------------------------------------------------------------------------------

// Static attribute initialization
const char AirTemperature_C::Name[] = "AirTemperature_C";
const char AT[] = "air_temperature";
const char APT[] = "air_potential_temperature";
const char AP[] = "air_pressure";
const oops::Variables AirTemperature_C::Ingredients{std::vector<std::string>{APT, AP}};

// Register the maker
static RecipeMaker<AirTemperature_C> makerAirTemperature_C_(AirTemperature_C::Name);

AirTemperature_C::AirTemperature_C(const Parameters_ & params,
                                   const VaderConfigVars & configVariables):
                                   configVariables_{configVariables},
                                   p0_{params.referencePressure.value()}
{
    oops::Log::trace() << "AirTemperature_C::AirTemperature_C(params)" << std::endl;
}

std::string AirTemperature_C::name() const
{
    return AirTemperature_C::Name;
}

oops::Variable AirTemperature_C::product() const
{
    return oops::Variable("air_temperature");
}

oops::Variables AirTemperature_C::ingredients() const
{
    return AirTemperature_C::Ingredients;
}

size_t AirTemperature_C::productLevels(const atlas::FieldSet & fields) const
{
    return fields[APT].levels();
}

atlas::FunctionSpace AirTemperature_C::productFunctionSpace(const atlas::FieldSet & fields) const
{
    return fields[APT].functionspace();
}

oops::Variables AirTemperature_C::trajectoryVars() const
{
    return AirTemperature_C::Ingredients;
}

// -------------------------------------------------------------------------------------------------

void AirTemperature_C::executeNL(atlas::FieldSet & fields)
{
    oops::Log::trace() << "entering AirTemperature_C::executeNL function" << std::endl;

    const double kappa = configVariables_.getDouble("kappa");

    util::for_each_value(
        [kappa, p0 = p0_](const double apt,
                          const double ap,
                          double& temp) {
           temp = apt * std::pow(ap / p0, kappa);
        },
        fields[APT],
        fields[AP],
        fields[AT]);

    oops::Log::trace() << "leaving AirTemperature_C::executeNL function" << std::endl;
}

// -------------------------------------------------------------------------------------------------

void AirTemperature_C::executeTL(atlas::FieldSet & fieldsTL, const atlas::FieldSet & fieldsTraj)
{
    oops::Log::trace() << "entering AirTemperature_C::executeTL function" << std::endl;

    const double kappa = configVariables_.getDouble("kappa");

    util::for_each_value(
        [kappa, p0 = p0_](const double traj_apt,
                          const double traj_ap,
                          const double tl_apt,
                          const double tl_ap,
                          double& tl_temp) {
           const double exner = std::pow(traj_ap / p0, kappa);
           tl_temp = exner * tl_apt + traj_apt * kappa * exner / traj_ap * tl_ap;
        },
        fieldsTraj[APT],
        fieldsTraj[AP],
        fieldsTL[APT],
        fieldsTL[AP],
        fieldsTL[AT]);

    oops::Log::trace() << "leaving AirTemperature_C::executeTL function" << std::endl;
}

// -------------------------------------------------------------------------------------------------

void AirTemperature_C::executeAD(atlas::FieldSet & fieldsAD, const atlas::FieldSet & fieldsTraj)
{
    oops::Log::trace() << "entering AirTemperature_C::executeAD function" << std::endl;

    const double kappa = configVariables_.getDouble("kappa");

    util::for_each_value(
        [kappa, p0 = p0_](const double traj_apt,
                          const double traj_ap,
                          double& ad_apt,
                          double& ad_ap,
                          double& ad_temp) {
           const double exner = std::pow(traj_ap / p0, kappa);
           ad_apt += exner * ad_temp;
           ad_ap += traj_apt * kappa * exner / traj_ap * ad_temp;
           ad_temp = 0.0;
        },
        fieldsTraj[APT],
        fieldsTraj[AP],
        fieldsAD[APT],
        fieldsAD[AP],
        fieldsAD[AT]);

    oops::Log::trace() << "leaving AirTemperature_C::executeAD function" << std::endl;
}

}  // namespace vader
