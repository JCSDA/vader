/*
 * (C) Copyright 2026 UCAR
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 */

/*
 * WaterVaporMixingRatioWrtMoistAirAtSaturation_B: saturation specific humidity as saturation
 * vapor density over moist-air density,
 *
 *   qsat = eps * svp * (1 + zvir * q) / p,   eps = Rd/Rv, zvir = Rv/Rd - 1,
 *
 * i.e. the saturation vapor density divided by the density of the actual moist air,
 * (es / (Rv T)) / (p / (Rd T (1 + zvir q))).
 *
 * Compared with the thermodynamic saturation specific humidity of SaturationSpecificHumidity_B,
 * eps * es / (p - (1 - eps) * es):
 *   - identical for saturated air (q = qsat), since eps * zvir = 1 - eps;
 *   - smaller for subsaturated air, by (1 + zvir q) / (1 + zvir qsat_B): at 300 K and 1000 hPa,
 *     -1.3% for q = 0 and -0.4% for q = 0.015 kg/kg;
 *   - depends on q, so the TL/AD carry a q term that _B does not have.
 * Use this recipe when qsat (and rh = q / qsat) should be relative to the density of the
 * actual moist air; use SaturationSpecificHumidity_B for the thermodynamic definition.
 */

#include <cmath>
#include <iostream>
#include <vector>

#include "oops/util/for_each.h"
#include "oops/util/Logger.h"
#include "vader/recipes/SaturationSpecificHumidity.h"

namespace vader {

// Static attribute initialization
const char WaterVaporMixingRatioWrtMoistAirAtSaturation_B::Name[] =
  "WaterVaporMixingRatioWrtMoistAirAtSaturation_B";
const oops::Variables WaterVaporMixingRatioWrtMoistAirAtSaturation_B::Ingredients{
  std::vector<std::string>{"svp", "air_pressure", "water_vapor_mixing_ratio_wrt_moist_air"}};

// Register the maker
static RecipeMaker<WaterVaporMixingRatioWrtMoistAirAtSaturation_B>
  makerWaterVaporMixingRatioWrtMoistAirAtSaturation_B_(
    WaterVaporMixingRatioWrtMoistAirAtSaturation_B::Name);

WaterVaporMixingRatioWrtMoistAirAtSaturation_B::WaterVaporMixingRatioWrtMoistAirAtSaturation_B(
  const Parameters_ & params, const VaderConfigVars & configVariables):
  configVariables_{configVariables} {
  oops::Log::trace() << "WaterVaporMixingRatioWrtMoistAirAtSaturation_B::"
                     << "WaterVaporMixingRatioWrtMoistAirAtSaturation_B"
                     << std::endl;
}

std::string WaterVaporMixingRatioWrtMoistAirAtSaturation_B::name() const {
  return WaterVaporMixingRatioWrtMoistAirAtSaturation_B::Name;
}

oops::Variable WaterVaporMixingRatioWrtMoistAirAtSaturation_B::product() const {
  return oops::Variable{"water_vapor_mixing_ratio_wrt_moist_air_assuming_saturation"};
}

oops::Variables WaterVaporMixingRatioWrtMoistAirAtSaturation_B::ingredients() const {
  return Ingredients;
}

oops::Variables WaterVaporMixingRatioWrtMoistAirAtSaturation_B::trajectoryVars() const {
  return oops::Variables{std::vector<std::string>{
    "svp", "air_pressure", "water_vapor_mixing_ratio_wrt_moist_air"}};
}

size_t WaterVaporMixingRatioWrtMoistAirAtSaturation_B::productLevels(
  const atlas::FieldSet & afieldset) const {
  return afieldset.field("air_pressure").shape(1);
}

atlas::FunctionSpace WaterVaporMixingRatioWrtMoistAirAtSaturation_B::productFunctionSpace(
  const atlas::FieldSet & afieldset) const {
  return afieldset.field("air_pressure").functionspace();
}

// -------------------------------------------------------------------------------------------------

void WaterVaporMixingRatioWrtMoistAirAtSaturation_B::executeNL(atlas::FieldSet & afieldset) {
  oops::Log::trace() << "WaterVaporMixingRatioWrtMoistAirAtSaturation_B::executeNL Starting"
                     << std::endl;

  // qsat = esl * es * (1 + zvir * q) / p
  const double eps = configVariables_.getDouble("epsilon");
  const double zvir = 1.0 / eps - 1.0;
  util::for_each_value(
      [=](const double svp,
         const double pressure,
         const double q,
         double & qsat) {
        qsat = eps * svp * (1.0 + zvir * q) / pressure;
      },
      afieldset["svp"],
      afieldset["air_pressure"],
      afieldset["water_vapor_mixing_ratio_wrt_moist_air"],
      afieldset["water_vapor_mixing_ratio_wrt_moist_air_assuming_saturation"]);

  oops::Log::trace() << "WaterVaporMixingRatioWrtMoistAirAtSaturation_B::executeNL Done"
                     << std::endl;
}

// -------------------------------------------------------------------------------------------------

void WaterVaporMixingRatioWrtMoistAirAtSaturation_B::executeTL(atlas::FieldSet & afieldsetTL,
                                               const atlas::FieldSet & afieldsetTraj) {
  oops::Log::trace() << "WaterVaporMixingRatioWrtMoistAirAtSaturation_B::executeTL Starting"
                     << std::endl;

  const double eps = configVariables_.getDouble("epsilon");
  const double zvir = 1.0 / eps - 1.0;
  util::for_each_value(
      [=](const double svp,
         const double pressure,
         const double q,
         const double svp_tl,
         const double pressure_tl,
         const double q_tl,
         double & qsat_tl) {
        const double qsat = eps * svp * (1.0 + zvir * q) / pressure;
        qsat_tl = eps * (1.0 + zvir * q) / pressure * svp_tl
                + eps * svp * zvir / pressure * q_tl
                - qsat / pressure * pressure_tl;
      },
      afieldsetTraj["svp"],
      afieldsetTraj["air_pressure"],
      afieldsetTraj["water_vapor_mixing_ratio_wrt_moist_air"],
      afieldsetTL["svp"],
      afieldsetTL["air_pressure"],
      afieldsetTL["water_vapor_mixing_ratio_wrt_moist_air"],
      afieldsetTL["water_vapor_mixing_ratio_wrt_moist_air_assuming_saturation"]);

  oops::Log::trace() << "WaterVaporMixingRatioWrtMoistAirAtSaturation_B::executeTL Done"
                     << std::endl;
}

// -------------------------------------------------------------------------------------------------

void WaterVaporMixingRatioWrtMoistAirAtSaturation_B::executeAD(atlas::FieldSet & afieldsetAD,
                                               const atlas::FieldSet & afieldsetTraj) {
  oops::Log::trace() << "WaterVaporMixingRatioWrtMoistAirAtSaturation_B::executeAD Starting"
                     << std::endl;

  const double eps = configVariables_.getDouble("epsilon");
  const double zvir = 1.0 / eps - 1.0;
  util::for_each_value(
      [=](const double svp,
         const double pressure,
         const double q,
         double & svp_ad,
         double & pressure_ad,
         double & q_ad,
         double & qsat_ad) {
        const double qsat = eps * svp * (1.0 + zvir * q) / pressure;
        svp_ad += eps * (1.0 + zvir * q) / pressure * qsat_ad;
        q_ad += eps * svp * zvir / pressure * qsat_ad;
        pressure_ad -= qsat / pressure * qsat_ad;
        qsat_ad = 0.0;
      },
      afieldsetTraj["svp"],
      afieldsetTraj["air_pressure"],
      afieldsetTraj["water_vapor_mixing_ratio_wrt_moist_air"],
      afieldsetAD["svp"],
      afieldsetAD["air_pressure"],
      afieldsetAD["water_vapor_mixing_ratio_wrt_moist_air"],
      afieldsetAD["water_vapor_mixing_ratio_wrt_moist_air_assuming_saturation"]);

  oops::Log::trace() << "WaterVaporMixingRatioWrtMoistAirAtSaturation_B::executeAD Done"
                     << std::endl;
}

}  // namespace vader
