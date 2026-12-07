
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
#include "oops/util/parameters/Parameter.h"
#include "vader/RecipeBase.h"

namespace vader
{

// -------------------------------------------------------------------------------------------------

/*! \brief The class 'SaturationVaporPressure_A' defines a recipe for 'saturation water pressure (svp)'
 *
 *  \details This instantiation of RecipeBase produces saturation vapour pressure (svp)
 *           using air temperature as input.
 *
 */
class SaturationVaporPressure_A : public RecipeBase
{
 public:
    static const char Name[];

    typedef EmptyRecipeParameters Parameters_;

    SaturationVaporPressure_A(const Parameters_ &, const VaderConfigVars &);

    std::string name() const override;
    oops::Variable product() const override;
    oops::Variables ingredients() const override;
    size_t productLevels(const atlas::FieldSet &) const override;
    atlas::FunctionSpace productFunctionSpace(const atlas::FieldSet &) const override;

    void executeNL(atlas::FieldSet &) override;
};

// -------------------------------------------------------------------------------------------------

class SaturationVaporPressure_B_Parameters : public RecipeParametersBase {
  OOPS_CONCRETE_PARAMETERS(SaturationVaporPressure_B_Parameters, RecipeParametersBase)
 public:
  oops::Parameter<bool> useGoffGratchTable{
     "use goff-gratch table",
     "use the Goff-Gratch formula over liquid water at all temperatures, tabulated every 0.1 K "
     "(as fv3-jedi qs_table/qsmith), instead of Murphy & Koop (2005) over water and ice",
     false,
     this};
};

// -------------------------------------------------------------------------------------------------

/*! \brief The class 'SaturationVaporPressure_B' defines a recipe for 'saturation vapor pressure'
 *
 *  \details This instantiation of RecipeBase produces saturation vapor pressure (svp)
 *           with TL/AD support.
 *           Input: air_temperature
 *           Output: svp (Pa)
 *
 *           Two algorithms, selected with the recipe parameter "use goff-gratch table":
 *
 *           * Murphy & Koop (default, "use goff-gratch table: false")
 *             - NL: analytic Murphy & Koop (2005) fits, ln(es) = A/T + B + C*T + D*T^2
 *               + E*T^3 + F*ln(T), over liquid water for T >= 273.15 K and over ice for
 *               T < 273.15 K. Valid 110-332 K with ~0.01% accuracy.
 *             - TL/AD: analytic derivative, dsvp = svp * dln(es)/dT * dT.
 *             - Trajectory: air_temperature and svp.
 *             - Reference: Murphy & Koop (2005), Q. J. R. Meteorol. Soc., 131, 1539-1565.
 *
 *           * Goff-Gratch table ("use goff-gratch table: true")
 *             - NL: reproduces fv3-jedi qs_table/qsmith (and GSI). The Smithsonian
 *               (Goff-Gratch) formula over liquid water is used at all temperatures, also
 *               below freezing (no ice phase). It is tabulated every 0.1 K from 113.16 K to
 *               375.16 K and linearly interpolated; T outside that range is clamped to the
 *               table ends.
 *             - TL/AD: slope of the table segment containing T, so the TL is piecewise
 *               constant in T; zero where T is clamped at the table ends.
 *             - Trajectory: air_temperature only.
 *             Below freezing this gives a larger svp than the default (svp over water exceeds
 *             svp over ice), so derived qsat is larger and rh is smaller.
 */
class SaturationVaporPressure_B : public RecipeBase
{
 public:
    static const char Name[];
    static const oops::Variables Ingredients;

    typedef SaturationVaporPressure_B_Parameters Parameters_;

    SaturationVaporPressure_B(const Parameters_ &, const VaderConfigVars &);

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
    const bool useGoffGratchTable_;
};

}  // namespace vader
