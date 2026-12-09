/*
 * (C) Copyright 2024  UCAR.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 */

#include <cmath>
#include <iostream>
#include <vector>

#include "atlas/array.h"
#include "eckit/exception/Exceptions.h"
#include "oops/util/for_each.h"
#include "oops/util/Logger.h"
#include "vader/recipes/AirPressureAtInterface.h"

namespace vader {

// -------------------------------------------------------------------------------------------------

// Static attribute initialization
const char AirPressureAtInterface_C::Name[] = "AirPressureAtInterface_C";
const oops::Variables AirPressureAtInterface_C::Ingredients{
      std::vector<std::string>{"air_pressure_at_surface", "air_pressure",
                               "geometric_height_of_layer_interfaces"}};

// -------------------------------------------------------------------------------------------------

// Register the maker
static RecipeMaker<AirPressureAtInterface_C>
       makerAirPressureAtInterface_C_(AirPressureAtInterface_C::Name);

// -------------------------------------------------------------------------------------------------

AirPressureAtInterface_C::AirPressureAtInterface_C(
                          const AirPressureAtInterface_CParameters & params,
                          const VaderConfigVars & configVariables):
                          configVariables_{configVariables}
{
    oops::Log::trace() << "AirPressureAtInterface_C::AirPressureAtInterface_C Starting"
                       << std::endl;
    oops::Log::trace() << "AirPressureAtInterface_C::AirPressureAtInterface_C Done"
                       << std::endl;
}

// -------------------------------------------------------------------------------------------------

std::string AirPressureAtInterface_C::name() const {
    return AirPressureAtInterface_C::Name;
}

// -------------------------------------------------------------------------------------------------

oops::Variable AirPressureAtInterface_C::product() const {
    return oops::Variable("air_pressure_levels");
}

// -------------------------------------------------------------------------------------------------

oops::Variables AirPressureAtInterface_C::ingredients() const {
    return AirPressureAtInterface_C::Ingredients;
}

// -------------------------------------------------------------------------------------------------

size_t AirPressureAtInterface_C::productLevels(const atlas::FieldSet & afieldset) const {
    return afieldset.field("geometric_height_of_layer_interfaces").shape(1);
}

// -------------------------------------------------------------------------------------------------

atlas::FunctionSpace AirPressureAtInterface_C::productFunctionSpace(const atlas::FieldSet
& afieldset) const {
    return afieldset.field("geometric_height_of_layer_interfaces").functionspace();
}

// -------------------------------------------------------------------------------------------------

void AirPressureAtInterface_C::executeNL(atlas::FieldSet & afieldset) {
    oops::Log::trace() << "AirPressureAtInterface_C::executeNL Starting" << std::endl;

    // Get the input fields
    atlas::Field ps = afieldset.field("air_pressure_at_surface");
    atlas::Field p = afieldset.field("air_pressure");
    atlas::Field zi = afieldset.field("geometric_height_of_layer_interfaces");
    // output:
    atlas::Field prsi = afieldset.field("air_pressure_levels");

    // Get and set the units
    std::string p_units, ps_units;
    p.metadata().get("units", p_units);
    ps.metadata().get("units", ps_units);
    ASSERT_MSG(p_units.empty() || ps_units.empty() || p_units == ps_units,
               "In Vader::AirPressureAtInterface_C::executeNL the units for air pressure "
               + p_units + " do not match the surface pressure units " + ps_units);
    prsi.metadata().set("units", p_units);

    const int nLevels = p.shape(1);
    ASSERT(ps.shape(1) == 1);
    ASSERT(zi.shape(1) == nLevels + 1);
    ASSERT(prsi.shape(1) == nLevels + 1);
    ASSERT(nLevels >= 2);
    const bool topDown = configVariables_.getBool("levels_are_top_down");

    // The loop below counts interfaces and layers from the model top, so that it works for
    // either storage order. These give the storage index of interface or layer k counted from
    // the top. Counting from the top, interface k is the top of layer k.
    const auto ifaceFromTop = [nLevels, topDown](const int k) {
        return topDown ? k : nLevels - k;
    };
    const auto layerFromTop = [nLevels, topDown](const int k) {
        return topDown ? k : nLevels - 1 - k;
    };

    // Heights must rise from the surface to the top in the declared level order. Checking the
    // first column is enough to catch a wrong levels_are_top_down.
    const auto zi_view = atlas::array::make_view<const double, 2>(zi);
    if (zi.shape(0) > 0) {
        for (int k = 0; k < nLevels; ++k) {
            ASSERT_MSG(zi_view(0, ifaceFromTop(k)) > zi_view(0, ifaceFromTop(k + 1)),
                       "AirPressureAtInterface_C::executeNL: "
                       "geometric_height_of_layer_interfaces does not increase upward. "
                       "Check levels_are_top_down.");
        }
    }

    util::for_each_column(
        [&](const auto p_col,
            const auto ps_col,
            const auto zi_col,
            auto prsi_col) {
            // Height of the middle of layer k
            const auto zmid = [&](const int k) {
                return 0.5 * (zi_col(ifaceFromTop(k)) + zi_col(ifaceFromTop(k + 1)));
            };
            const auto logp = [&](const int k) { return std::log(p_col(layerFromTop(k))); };
            // The bottom interface is at the surface
            prsi_col(ifaceFromTop(nLevels)) = ps_col(0);
            // An interior interface k lies between layer k-1 above and layer k below. Interpolate
            // log(p) linearly in height between the middles of those two layers.
            for (int k = 1; k < nLevels; ++k) {
                const double w1 = (zi_col(ifaceFromTop(k)) - zmid(k)) / (zmid(k - 1) - zmid(k));
                const double w2 = 1.0 - w1;
                prsi_col(ifaceFromTop(k)) = std::exp(w1 * logp(k - 1) + w2 * logp(k));
            }
            // Extrapolate log(p) linearly in height from the two top layers to the top interface
            const double w1 = (zi_col(ifaceFromTop(0)) - zmid(1)) / (zmid(0) - zmid(1));
            const double w2 = 1.0 - w1;
            prsi_col(ifaceFromTop(0)) = std::exp(w1 * logp(0) + w2 * logp(1));
        },
        p,
        ps,
        zi,
        prsi);

    oops::Log::trace() << "AirPressureAtInterface_C::executeNL Done" << std::endl;
}

// -------------------------------------------------------------------------------------------------

}  // namespace vader

// -------------------------------------------------------------------------------------------------
