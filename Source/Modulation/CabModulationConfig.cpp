#include "CabModulationConfig.h"

#include "../PluginProcessor.h"
#include "../../../TR-Shared/Modulation/Recipes/TRMotionRecipeUtilities.h"

namespace TR::CabModulation
{
const std::vector<Modulation::Integration::ParameterDestination>& destinations()
{
    using D = Modulation::Integration::ParameterDestination;
    static const std::vector<D> result {
        { "loader:a:input", "LOADER A", "INPUT", CABTRAudioProcessor::kParamInA,
          CABTRAudioProcessor::kInMin, CABTRAudioProcessor::kInMax, false, 0.01f },
        { "loader:a:output", "LOADER A", "OUTPUT", CABTRAudioProcessor::kParamOutA,
          CABTRAudioProcessor::kOutMin, CABTRAudioProcessor::kOutMax, false, 0.01f },
        { "loader:a:tilt", "LOADER A", "TILT", CABTRAudioProcessor::kParamTiltA,
          CABTRAudioProcessor::kTiltMin, CABTRAudioProcessor::kTiltMax, false, 0.02f },
        { "loader:a:pan", "LOADER A", "PAN", CABTRAudioProcessor::kParamPanA,
          CABTRAudioProcessor::kPanMin, CABTRAudioProcessor::kPanMax, false, 0.01f },
        { "loader:a:mix", "LOADER A", "MIX", CABTRAudioProcessor::kParamMixA,
          CABTRAudioProcessor::kGlobalMixMin, CABTRAudioProcessor::kGlobalMixMax, false, 0.01f },
        { "loader:b:input", "LOADER B", "INPUT", CABTRAudioProcessor::kParamInB,
          CABTRAudioProcessor::kInMin, CABTRAudioProcessor::kInMax, false, 0.01f },
        { "loader:b:output", "LOADER B", "OUTPUT", CABTRAudioProcessor::kParamOutB,
          CABTRAudioProcessor::kOutMin, CABTRAudioProcessor::kOutMax, false, 0.01f },
        { "loader:b:tilt", "LOADER B", "TILT", CABTRAudioProcessor::kParamTiltB,
          CABTRAudioProcessor::kTiltMin, CABTRAudioProcessor::kTiltMax, false, 0.02f },
        { "loader:b:pan", "LOADER B", "PAN", CABTRAudioProcessor::kParamPanB,
          CABTRAudioProcessor::kPanMin, CABTRAudioProcessor::kPanMax, false, 0.01f },
        { "loader:b:mix", "LOADER B", "MIX", CABTRAudioProcessor::kParamMixB,
          CABTRAudioProcessor::kGlobalMixMin, CABTRAudioProcessor::kGlobalMixMax, false, 0.01f },
        { "loader:c:input", "LOADER C", "INPUT", CABTRAudioProcessor::kParamInC,
          CABTRAudioProcessor::kInMin, CABTRAudioProcessor::kInMax, false, 0.01f },
        { "loader:c:output", "LOADER C", "OUTPUT", CABTRAudioProcessor::kParamOutC,
          CABTRAudioProcessor::kOutMin, CABTRAudioProcessor::kOutMax, false, 0.01f },
        { "loader:c:tilt", "LOADER C", "TILT", CABTRAudioProcessor::kParamTiltC,
          CABTRAudioProcessor::kTiltMin, CABTRAudioProcessor::kTiltMax, false, 0.02f },
        { "loader:c:pan", "LOADER C", "PAN", CABTRAudioProcessor::kParamPanC,
          CABTRAudioProcessor::kPanMin, CABTRAudioProcessor::kPanMax, false, 0.01f },
        { "loader:c:mix", "LOADER C", "MIX", CABTRAudioProcessor::kParamMixC,
          CABTRAudioProcessor::kGlobalMixMin, CABTRAudioProcessor::kGlobalMixMax, false, 0.01f },
        { "global:mix", "GLOBAL", "MIX", CABTRAudioProcessor::kParamMix,
          CABTRAudioProcessor::kGlobalMixMin, CABTRAudioProcessor::kGlobalMixMax, false, 0.01f },
        { "variation:a:size", "VARIATION A", "SIZE", "", -0.08f, 0.08f, false, 0.0f,
          Modulation::Runtime::ModulationDomain::sampleControl,
          Modulation::Runtime::SignalRepresentation::control, true, 0.0f, 0 },
        { "variation:a:angle", "VARIATION A", "ANGLE", "", -0.16f, 0.16f, false, 0.0f,
          Modulation::Runtime::ModulationDomain::sampleControl,
          Modulation::Runtime::SignalRepresentation::control, true, 0.0f, 1 },
        { "variation:a:distance", "VARIATION A", "DISTANCE", "", -0.08f, 0.08f, false, 0.0f,
          Modulation::Runtime::ModulationDomain::sampleControl,
          Modulation::Runtime::SignalRepresentation::control, true, 0.0f, 2 },
        { "variation:b:size", "VARIATION B", "SIZE", "", -0.08f, 0.08f, false, 0.0f,
          Modulation::Runtime::ModulationDomain::sampleControl,
          Modulation::Runtime::SignalRepresentation::control, true, 0.0f, 0 },
        { "variation:b:angle", "VARIATION B", "ANGLE", "", -0.16f, 0.16f, false, 0.0f,
          Modulation::Runtime::ModulationDomain::sampleControl,
          Modulation::Runtime::SignalRepresentation::control, true, 0.0f, 1 },
        { "variation:b:distance", "VARIATION B", "DISTANCE", "", -0.08f, 0.08f, false, 0.0f,
          Modulation::Runtime::ModulationDomain::sampleControl,
          Modulation::Runtime::SignalRepresentation::control, true, 0.0f, 2 },
        { "variation:c:size", "VARIATION C", "SIZE", "", -0.08f, 0.08f, false, 0.0f,
          Modulation::Runtime::ModulationDomain::sampleControl,
          Modulation::Runtime::SignalRepresentation::control, true, 0.0f, 0 },
        { "variation:c:angle", "VARIATION C", "ANGLE", "", -0.16f, 0.16f, false, 0.0f,
          Modulation::Runtime::ModulationDomain::sampleControl,
          Modulation::Runtime::SignalRepresentation::control, true, 0.0f, 1 },
        { "variation:c:distance", "VARIATION C", "DISTANCE", "", -0.08f, 0.08f, false, 0.0f,
          Modulation::Runtime::ModulationDomain::sampleControl,
          Modulation::Runtime::SignalRepresentation::control, true, 0.0f, 2 }
    };
    return result;
}

Modulation::State makeVariationParityRecipe(Modulation::State state,
                                            std::uint64_t instanceSeed,
                                            int macroOneBased,
                                            std::uint32_t loaderMask)
{
    macroOneBased = juce::jlimit(1, Modulation::macroCount, macroOneBased);
    state.macros[static_cast<std::size_t>(macroOneBased - 1)].name = "VARIATION DEPTH";
    constexpr std::array<const char*, 9> destinations {
        "variation:a:size", "variation:a:angle", "variation:a:distance",
        "variation:b:size", "variation:b:angle", "variation:b:distance",
        "variation:c:size", "variation:c:angle", "variation:c:distance"
    };
    for (int loader = 0; loader < 3; ++loader)
    {
        if ((loaderMask & (1u << loader)) == 0) continue;
        Modulation::Recipes::removeRoutesTo(state, {
            destinations[static_cast<std::size_t>(loader * 3)],
            destinations[static_cast<std::size_t>(loader * 3 + 1)],
            destinations[static_cast<std::size_t>(loader * 3 + 2)] });
        auto& source = state.motionSources[static_cast<std::size_t>(loader)];
        source.algorithm = Modulation::MotionAlgorithm::correlatedVariation;
        source.seed = 0x5A7CAB00ull + static_cast<std::uint64_t>(loader) * 0x101ull;
        source.seedOffset = instanceSeed ^ (0x6C8E9CF570932BD5ull
            + static_cast<std::uint64_t>(loader) * 0x1F123BB5A6D1ull);
        source.initialisation = Modulation::MotionInitialisation::randomised;
        source.lanePolicy = Modulation::MotionLanePolicy::destination;
        source.rateControl = Modulation::SourceId::macro(macroOneBased);
        source.adaptiveControlSmoothingSeconds = 0.030f;
        for (int lane = 0; lane < 3; ++lane)
        {
            Modulation::Route route;
            route.source = Modulation::SourceId::motion(loader + 2);
            route.polarity = Modulation::Polarity::bipolar;
            route.amount = 1.0f;
            route.destinationId = destinations[static_cast<std::size_t>(loader * 3 + lane)];
            route.curve = Modulation::makeLinearCurve();
            route.auxCurve = Modulation::makeLinearCurve();
            Modulation::appendRoute(state, std::move(route));
        }
    }
    return state;
}
}
