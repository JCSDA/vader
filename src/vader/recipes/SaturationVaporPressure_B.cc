/*
 * (C) Copyright 2025 UCAR
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 */

/*
 * SaturationVaporPressure_B: svp (Pa) from air_temperature.
 *
 * Two algorithms, selected with the recipe parameter "use goff-gratch table":
 *
 *   use goff-gratch table: false   (DEFAULT) - Murphy & Koop (2005)
 *     NL     ln(es) = A/T + B + C*T + D*T^2 + E*T^3 + F*ln(T), over liquid water for
 *            T >= 273.15 K and over ice for T < 273.15 K.
 *            Murphy & Koop (2005), Q. J. R. Meteorol. Soc., 131, 1539-1565.
 *     TL/AD  analytic: dsvp = svp * dln(es)/dT * dT.
 *     Traj.  air_temperature and svp.
 *
 *   use goff-gratch table: true    - Goff-Gratch over liquid water, tabulated
 *     NL     Goff-Gratch saturation vapor pressure over liquid water at all temperatures
 *            (no ice phase, so supercooled water below freezing), tabulated every 0.1 K
 *            from 113.16 K to 375.16 K and linearly interpolated; T outside the table is
 *            clamped to its ends.
 *            Goff & Gratch (1946), as given in the Smithsonian Meteorological Tables
 *            (List 1951, p. 350).
 *     TL/AD  slope of the table segment containing T (piecewise constant in T); zero where
 *            T is clamped.
 *     Traj.  air_temperature only.
 *     Below freezing svp over water exceeds svp over ice, so this gives a larger svp (and
 *     qsat, hence smaller rh) than the default.
 */

#include <algorithm>
#include <cmath>
#include <iostream>
#include <vector>

#include "atlas/array.h"
#include "atlas/field/Field.h"
#include "oops/util/for_each.h"
#include "oops/util/Logger.h"
#include "vader/recipes/SaturationVaporPressure.h"

namespace vader {

namespace {
// -------------------------------------------------------------------------------------------------
// Sonntag (1990) / Murphy & Koop (2005) coefficients for
// ln(es) = A/T + B + C*T + D*T² + E*T³ + F*ln(T)
// Reference: Murphy & Koop (2005), Q. J. R. Meteorol. Soc., 131, 1539-1565
  // Liquid water (valid 123–332 K, ~0.01% accuracy)
  constexpr double A_liq = -6096.9385;
  constexpr double B_liq =  21.2409642;
  constexpr double C_liq = -2.711193e-2;
  constexpr double D_liq =  1.673952e-5;
  constexpr double E_liq =  0.0;         // no T^3 term for liquid water
  constexpr double F_liq =  2.433502;    // ln(T) coefficient

  // Ice (valid 110–273.16 K, ~0.01% accuracy)
  constexpr double A_ice = -6024.5282;
  constexpr double B_ice =  29.32707;
  constexpr double C_ice =  1.0613868e-2;
  constexpr double D_ice = -1.3198825e-5;
  constexpr double E_ice =  0.0;
  constexpr double F_ice = -0.49382577;

  constexpr double T_transition = 273.15;  // K

// Goff-Gratch table: 0.1 K spacing from tbasi - 160 K (113.16 K) to 375.16 K
constexpr int tableLength = 2621;
constexpr double tableDt = 0.1;           // K
constexpr double tbasw = 373.16;          // K
constexpr double tbasi = 273.16;          // K, triple point of water
constexpr double tableTmin = tbasi - 160.0;
constexpr double esbasw = 1013246.0;

/// Saturation vapor pressure over liquid water (Smithsonian Meteorological Tables, p. 350),
/// tabulated every 0.1 K from tableTmin
const std::vector<double> & svpTable() {
  static const std::vector<double> table = [] {
    std::vector<double> t(tableLength);
    for (int i = 0; i < tableLength; ++i) {
      const double tem = tableTmin + tableDt * static_cast<double>(i);
      const double aa = -7.90298 * (tbasw / tem - 1.0);
      const double b = 5.02808 * std::log10(tbasw / tem);
      const double c = -1.3816e-07 * (std::pow(10.0, (1.0 - tem / tbasw) * 11.344) - 1.0);
      const double d = 8.1328e-03 * (std::pow(10.0, (tbasw / tem - 1.0) * (-3.49149)) - 1.0);
      const double e = std::log10(esbasw);
      t[i] = 0.1 * std::pow(10.0, aa + b + c + d + e);
    }
    return t;
  }();
  return table;
}

/// Table increments, des(k) = table(k+1) - table(k), last one repeated
const std::vector<double> & svpTableIncrements() {
  static const std::vector<double> des = [] {
    const std::vector<double> & table = svpTable();
    std::vector<double> d(tableLength);
    for (int i = 0; i < tableLength - 1; ++i) d[i] = table[i + 1] - table[i];
    d[tableLength - 1] = d[tableLength - 2];
    return d;
  }();
  return des;
}

/// 1-based fractional table index, clamped to the table
struct TableIndex {
  int it;           // 1-based index
  double frac;      // weight of des(it)
  bool interior;    // false when T is clamped at either end of the table
};

TableIndex tableIndex(const double T) {
  const double dimT = std::max(T - tableTmin, 0.0);           // Fortran dim(T, tice-160)
  const double ap1Raw = 10.0 * dimT + 1.0;
  const double ap1 = std::min(static_cast<double>(tableLength), ap1Raw);
  const int it = static_cast<int>(ap1);
  return {it, ap1 - static_cast<double>(it), dimT > 0.0 && ap1Raw < tableLength};
}

}  // namespace

// Static attribute initialization
const char SaturationVaporPressure_B::Name[] = "SaturationVaporPressure_B";
const oops::Variables SaturationVaporPressure_B::Ingredients{
  std::vector<std::string>{"air_temperature"}};

// Register the maker
static RecipeMaker<SaturationVaporPressure_B>
  makerSaturationVaporPressure_B_(SaturationVaporPressure_B::Name);

SaturationVaporPressure_B::SaturationVaporPressure_B(const Parameters_ & params,
  const VaderConfigVars & configVariables) :
  configVariables_{configVariables},
  useGoffGratchTable_{params.useGoffGratchTable.value()} {
  oops::Log::trace() << "SaturationVaporPressure_B::SaturationVaporPressure_B" << std::endl;
}

std::string SaturationVaporPressure_B::name() const {
  return SaturationVaporPressure_B::Name;
}

oops::Variable SaturationVaporPressure_B::product() const {
  return oops::Variable{"svp"};
}

oops::Variables SaturationVaporPressure_B::ingredients() const {
  return Ingredients;
}

oops::Variables SaturationVaporPressure_B::trajectoryVars() const {
// The Goff-Gratch table TL/AD only need the temperature
  if (useGoffGratchTable_) return oops::Variables{std::vector<std::string>{"air_temperature"}};
  return oops::Variables{std::vector<std::string>{"air_temperature", "svp"}};
}

size_t SaturationVaporPressure_B::productLevels(const atlas::FieldSet & afieldset) const {
  return afieldset.field("air_temperature").shape(1);
}

atlas::FunctionSpace SaturationVaporPressure_B::productFunctionSpace(
  const atlas::FieldSet & afieldset) const {
  return afieldset.field("air_temperature").functionspace();
}

// -------------------------------------------------------------------------------------------------

void SaturationVaporPressure_B::executeNL(atlas::FieldSet & afieldset) {
  oops::Log::trace() << "SaturationVaporPressure_B::executeNL Starting" << std::endl;

  if (useGoffGratchTable_) {
    const std::vector<double> & table = svpTable();
    const std::vector<double> & des = svpTableIncrements();
    util::for_each_value(
        [&](const double T, double & svp) {
          const TableIndex idx = tableIndex(T);
          svp = table[idx.it - 1] + idx.frac * des[idx.it - 1];
        },
        afieldset["air_temperature"],
        afieldset["svp"]);
    oops::Log::trace() << "SaturationVaporPressure_B::executeNL Done" << std::endl;
    return;
  }

  util::for_each_value(
    [](const double T,
       double & es) {
       const bool liquid = (T >= T_transition);
       const double A = liquid ? A_liq : A_ice;
       const double B = liquid ? B_liq : B_ice;
       const double C = liquid ? C_liq : C_ice;
       const double D = liquid ? D_liq : D_ice;
       const double F = liquid ? F_liq : F_ice;
       const double lnes = A/T + B + C*T + D*T*T + F*std::log(T);
       es = std::max(0.0, std::exp(lnes));
    },
    afieldset["air_temperature"],
    afieldset["svp"]);

  oops::Log::trace() << "SaturationVaporPressure_B::executeNL Done" << std::endl;
}

// -------------------------------------------------------------------------------------------------

void SaturationVaporPressure_B::executeTL(atlas::FieldSet & afieldsetTL,
                                           const atlas::FieldSet & afieldsetTraj) {
  oops::Log::trace() << "SaturationVaporPressure_B::executeTL Starting" << std::endl;

  if (useGoffGratchTable_) {
    const std::vector<double> & des = svpTableIncrements();
    // d(svp)/dT is the slope of the table segment, zero where T is clamped
    util::for_each_value(
        [&](const double T, const double T_tl, double & svp_tl) {
          const TableIndex idx = tableIndex(T);
          svp_tl = idx.interior ? 10.0 * des[idx.it - 1] * T_tl : 0.0;
        },
        afieldsetTraj["air_temperature"],
        afieldsetTL["air_temperature"],
        afieldsetTL["svp"]);
    oops::Log::trace() << "SaturationVaporPressure_B::executeTL Done" << std::endl;
    return;
  }

  // d(ln(es))/dT = -A/T² + C + 2*D*T + F/T
  util::for_each_value(
    [](const double T,
       const double es,
       const double dT,
       double & des) {
       const bool liquid = (T >= T_transition);
       const double A = liquid ? A_liq : A_ice;
       const double C = liquid ? C_liq : C_ice;
       const double D = liquid ? D_liq : D_ice;
       const double F = liquid ? F_liq : F_ice;
       const double dlnes_dT = -A/(T*T) + C + 2.0*D*T + F/T;
       des = es * dlnes_dT * dT;
    },
    afieldsetTraj["air_temperature"],
    afieldsetTraj["svp"],
    afieldsetTL["air_temperature"],
    afieldsetTL["svp"]);

  oops::Log::trace() << "SaturationVaporPressure_B::executeTL Done" << std::endl;
}

// -------------------------------------------------------------------------------------------------

void SaturationVaporPressure_B::executeAD(atlas::FieldSet & afieldsetAD,
                                           const atlas::FieldSet & afieldsetTraj) {
  oops::Log::trace() << "SaturationVaporPressure_B::executeAD Starting" << std::endl;

  if (useGoffGratchTable_) {
    const std::vector<double> & des = svpTableIncrements();
    util::for_each_value(
        [&](const double T, double & T_ad, double & svp_ad) {
          const TableIndex idx = tableIndex(T);
          if (idx.interior) T_ad += 10.0 * des[idx.it - 1] * svp_ad;
          svp_ad = 0.0;
        },
        afieldsetTraj["air_temperature"],
        afieldsetAD["air_temperature"],
        afieldsetAD["svp"]);
    oops::Log::trace() << "SaturationVaporPressure_B::executeAD Done" << std::endl;
    return;
  }

  util::for_each_value(
    [](const double T,
       const double es,
       double & T_ad,
       double & es_ad) {
       const bool liquid = (T >= T_transition);
       const double A = liquid ? A_liq : A_ice;
       const double C = liquid ? C_liq : C_ice;
       const double D = liquid ? D_liq : D_ice;
       const double F = liquid ? F_liq : F_ice;
       const double dlnes_dT = -A/(T*T) + C + 2.0*D*T + F/T;
       T_ad += es * dlnes_dT * es_ad;
       es_ad = 0.0;
    },
    afieldsetTraj["air_temperature"],
    afieldsetTraj["svp"],
    afieldsetAD["air_temperature"],
    afieldsetAD["svp"]);

  oops::Log::trace() << "SaturationVaporPressure_B::executeAD Done" << std::endl;
}

}  // namespace vader
