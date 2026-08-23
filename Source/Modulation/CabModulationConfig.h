#pragma once

#include "../../../TR-Shared/Modulation/Integration/TRParameterModulationBridge.h"

#include <cstdint>
#include <vector>

namespace TR::CabModulation
{
enum Destination : int
{
    loaderAInput = 0,
    loaderAOutput,
    loaderATilt,
    loaderAPan,
    loaderAMix,
    loaderBInput,
    loaderBOutput,
    loaderBTilt,
    loaderBPan,
    loaderBMix,
    loaderCInput,
    loaderCOutput,
    loaderCTilt,
    loaderCPan,
    loaderCMix,
    globalMix,
    variationSizeA,
    variationAngleA,
    variationDistanceA,
    variationSizeB,
    variationAngleB,
    variationDistanceB,
    variationSizeC,
    variationAngleC,
    variationDistanceC,
    destinationCount
};

const std::vector<Modulation::Integration::ParameterDestination>& destinations();
Modulation::State makeVariationParityRecipe(Modulation::State state,
                                            std::uint64_t instanceSeed,
                                            int macroOneBased = 1,
                                            std::uint32_t loaderMask = 0x7u);
}
