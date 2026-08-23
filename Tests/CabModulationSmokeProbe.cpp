#include "../Source/PluginProcessor.h"
#include "../Source/UIV2/CabBackendBindings.h"
#include "../Source/UIV2/CabUiDefinition.h"
#include "../../TR-Shared/Testing/TRPluginCpuBenchmark.h"
#include "../../TR-Shared/Modulation/Tests/TRModulationJourneyAssertions.h"
#include "../../TR-Shared/Modulation/Tests/TRJitterMotionEvidence.h"
#include "../../TR-Shared/Modulation/Tests/TRNativeSidechainBaseline.h"
#include "../../TR-Shared/Modulation/Tests/TRMotionRecipeUiAssertions.h"
#include "../../TR-Shared/SimpleUIV2/Preset/TRPresetManager.h"

#include <array>
#include <cmath>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>

struct CabVariationParityTestAccess
{
    static juce::AudioProcessorValueTreeState& parameters(CABTRAudioProcessor& processor) noexcept
    {
        return processor.parameters;
    }

    static std::array<float, 3> advanceNative(CABTRAudioProcessor& processor,
                                              int loader, float amount,
                                              int blockSize) noexcept
    {
        CABTRAudioProcessor::IRLoaderState* states[] {
            &processor.stateA, &processor.stateB, &processor.stateC };
        float size = 0.0f, angle = 0.0f, distance = 0.0f;
        const auto coefficient = 1.0f - std::exp(-1.0f
            / (static_cast<float>(processor.currentSampleRate) * 0.030f));
        processor.advanceVariationState(*states[juce::jlimit(0, 2, loader)], amount,
                                        coefficient, blockSize, size, angle, distance);
        return { size, angle, distance };
    }

    static std::array<float, 3> matrixRaw(const CABTRAudioProcessor& processor,
                                          int loader, int sample) noexcept
    {
        const auto base = TR::CabModulation::variationSizeA + loader * 3;
        return { processor.modulation.effectiveNativeAtSample(base, sample, 0.0f),
                 processor.modulation.effectiveNativeAtSample(base + 1, sample, 0.0f),
                 processor.modulation.effectiveNativeAtSample(base + 2, sample, 0.0f) };
    }
};

namespace
{
void require(bool condition, const char* message) { if (!condition) throw std::runtime_error(message); }

juce::Component* findById(juce::Component& parent, const juce::String& id)
{
    if (parent.getComponentID() == id) return &parent;
    for (auto* child : parent.getChildren())
        if (auto* found = findById(*child, id)) return found;
    return nullptr;
}

void process(CABTRAudioProcessor& processor, bool noteOn, float sidechainLevel = 0.0f)
{
    constexpr int blockSize = 512;
    juce::AudioBuffer<float> audio(processor.getTotalNumInputChannels(), blockSize);
    for (int sample = 0; sample < blockSize; ++sample)
    {
        const auto value = 0.05f * std::sin(0.01f * static_cast<float>(sample));
        audio.setSample(0, sample, value);
        audio.setSample(1, sample, value);
        if (audio.getNumChannels() >= 4)
        {
            audio.setSample(2, sample, sidechainLevel);
            audio.setSample(3, sample, sidechainLevel);
        }
    }
    juce::MidiBuffer midi;
    if (noteOn) midi.addEvent(juce::MidiMessage::noteOn(1, 127, static_cast<juce::uint8>(127)), 16);
    processor.processBlock(audio, midi);
    for (int channel = 0; channel < audio.getNumChannels(); ++channel)
        for (int sample = 0; sample < blockSize; ++sample)
            require(std::isfinite(audio.getSample(channel, sample)), "CAB produced non-finite audio");
}

std::vector<float> renderVariationControls(int path, double sampleRate, int blockSize,
                                           bool automate)
{
    constexpr juce::int64 seed = 0x2345671234ll;
    auto processor = std::make_unique<CABTRAudioProcessor>();
    processor->prepareToPlay(sampleRate, blockSize);
    processor->setVariationInstanceSeed(seed);
    using TR::Modulation::Tests::setNativeBaselineParameter;
    const auto initialAmount = automate ? 0.2f : 0.6f;
    if (path == 2)
    {
        const auto recipe = TR::CabModulation::makeVariationParityRecipe(
            TR::Modulation::makeDefaultState(), static_cast<std::uint64_t>(seed));
        require(setNativeBaselineParameter(CabVariationParityTestAccess::parameters(*processor),
                    "mod_macro_1", initialAmount) && processor->setModulationState(recipe),
                "CAB Variation parity recipe rejected");
    }
    const auto totalSamples = static_cast<int>(sampleRate * (automate ? 8.0 : 4.0));
    std::array<std::array<float, 3>, 3> matrixSmoothed {};
    std::vector<float> result;
    result.reserve(static_cast<std::size_t>((totalSamples / blockSize + 1) * 9));
    for (int offset = 0; offset < totalSamples; offset += blockSize)
    {
        const auto count = juce::jmin(blockSize, totalSamples - offset);
        constexpr std::array<float, 4> amounts { 0.2f, 0.6f, 1.0f, 0.35f };
        const auto segment = static_cast<std::size_t>((offset
            / juce::jmax(1, static_cast<int>(sampleRate * 0.5))) & 3);
        const auto amount = automate ? amounts[segment] : initialAmount;
        if (path == 2)
            require(setNativeBaselineParameter(CabVariationParityTestAccess::parameters(*processor),
                        "mod_macro_1", amount), "CAB Variation automation rejected");

        juce::AudioBuffer<float> block(2, count);
        block.clear();
        juce::MidiBuffer midi;
        if (path == 2) processor->processBlock(block, midi);
        const auto smooth = 1.0f - std::exp(-static_cast<float>(count)
            / (static_cast<float>(sampleRate) * 0.020f));
        for (int loader = 0; loader < 3; ++loader)
        {
            std::array<float, 3> values;
            if (path == 1)
                values = CabVariationParityTestAccess::advanceNative(
                    *processor, loader, amount, count);
            else
            {
                const auto raw = CabVariationParityTestAccess::matrixRaw(
                    *processor, loader, count - 1);
                for (int lane = 0; lane < 3; ++lane)
                    matrixSmoothed[static_cast<std::size_t>(loader)][static_cast<std::size_t>(lane)]
                        += (raw[static_cast<std::size_t>(lane)]
                            - matrixSmoothed[static_cast<std::size_t>(loader)][static_cast<std::size_t>(lane)])
                            * smooth;
                values = matrixSmoothed[static_cast<std::size_t>(loader)];
            }
            result.insert(result.end(), values.begin(), values.end());
        }
    }
    return result;
}

bool writeVariationMatrix(const juce::File& output, bool automate)
{
    std::ofstream csv(output.getFullPathName().toStdString(), std::ios::trunc);
    csv << "sample_rate_hz,block_size,rms_ratio,correlation,rms_error,max_window_rms_ratio_error,passed\n";
    bool passed = true;
    for (const auto sampleRate : { 44100.0, 48000.0, 96000.0, 192000.0 })
        for (const auto blockSize : { 64, 257, 2048 })
        {
            const auto native = renderVariationControls(1, sampleRate, blockSize, automate);
            const auto matrix = renderVariationControls(2, sampleRate, blockSize, automate);
            const auto skip = static_cast<std::size_t>(juce::jmax(9,
                static_cast<int>(sampleRate / blockSize) * 9));
            const auto ratio = TR::Modulation::Tests::rmsRatio(native, matrix, skip);
            const auto correlation = TR::Modulation::Tests::correlation(native, matrix, skip);
            const auto error = TR::Modulation::Tests::rmsDifference(native, matrix, skip);
            const auto window = static_cast<std::size_t>(juce::jmax(18,
                static_cast<int>(sampleRate * 0.25 / blockSize) * 9));
            const auto windowError = TR::Modulation::Tests::maximumWindowedRmsRatioError(
                native, matrix, skip, window);
            const auto rowPassed = ratio >= 0.97 && ratio <= 1.03
                && (automate ? windowError <= 0.15
                             : correlation >= 0.995 && error <= 0.002);
            passed = passed && rowPassed;
            csv << sampleRate << ',' << blockSize << ',' << ratio << ',' << correlation
                << ',' << error << ',' << windowError << ',' << rowPassed << '\n';
        }
    return csv.good() && passed;
}

bool writeVariationPresetEvidence(const juce::File& output)
{
    require(output.createDirectory(), "CAB Variation evidence directory unavailable");
    auto processor = std::make_unique<CABTRAudioProcessor>();
    const auto seed = processor->getVariationInstanceSeed();
    const auto state = TR::CabModulation::makeVariationParityRecipe(
        TR::Modulation::makeDefaultState(), static_cast<std::uint64_t>(seed));
    using TR::Modulation::Tests::setNativeBaselineParameter;
    auto& parameters = CabVariationParityTestAccess::parameters(*processor);
    require(setNativeBaselineParameter(parameters, CABTRAudioProcessor::kParamVariationA, 0.0f)
                && setNativeBaselineParameter(parameters, CABTRAudioProcessor::kParamVariationB, 0.0f)
                && setNativeBaselineParameter(parameters, CABTRAudioProcessor::kParamVariationC, 0.0f)
                && setNativeBaselineParameter(parameters, "mod_macro_1", 1.0f)
                && processor->setModulationState(state), "CAB Variation preset state rejected");
    const auto staging = output.getChildFile("preset-staging");
    CABTR::UIV2::CabBackendBindings backend(*processor);
    const auto& definition = CABTR::UIV2::definition();
    TR::SimpleUIV2::TRPresetManager manager(
        definition.product, definition.preset, backend, staging);
    constexpr const char* name = "CAB Variation MATRIX 100";
    require(manager.saveAs(name, true).wasOk(), "CAB Variation preset save failed");
    const auto saved = manager.libraryFolder().getChildFile(juce::String(name) + ".trpreset");
    const auto evidence = output.getChildFile(saved.getFileName());
    require(saved.existsAsFile() && saved.copyFileTo(evidence), "CAB Variation preset copy failed");
    auto restored = std::make_unique<CABTRAudioProcessor>();
    CABTR::UIV2::CabBackendBindings restoredBackend(*restored);
    TR::SimpleUIV2::TRPresetManager restoredManager(
        definition.product, definition.preset, restoredBackend, staging);
    require(restoredManager.load(name).wasOk() && restored->modulationState() == state
                && restored->getVariationInstanceSeed() == seed,
            "CAB Variation preset state/seed round-trip failed");
    auto& restoredParameters = CabVariationParityTestAccess::parameters(*restored);
    require(std::abs(restoredParameters.getRawParameterValue("mod_macro_1")->load() - 1.0f) <= 1.0e-7f,
            "CAB Variation preset macro round-trip failed");
    std::ofstream proof(output.getChildFile("preset-verification.csv")
                            .getFullPathName().toStdString(), std::ios::trunc);
    proof << "preset,native_jitter,macro_1,route_count,round_trip\n"
          << name << ",0,1," << state.routes.size() << ",1\n";
    return proof.good();
}
}

int main(int argc, char** argv)
{
    try
    {
        juce::ScopedJuceInitialiser_GUI juceInitialiser;
        if (argc == 3 && juce::String(argv[1]) == "--qualify-jitter-host-matrix")
            return writeVariationMatrix(juce::File(argv[2]), false) ? 0 : 3;
        if (argc == 3 && juce::String(argv[1]) == "--qualify-jitter-automation")
            return writeVariationMatrix(juce::File(argv[2]), true) ? 0 : 4;
        if (argc == 3 && juce::String(argv[1]) == "--export-jitter-motion-evidence")
            return writeVariationPresetEvidence(juce::File(argv[2])) ? 0 : 2;
        {
            auto auditProcessor = std::make_unique<CABTRAudioProcessor>();
            CABTR::UIV2::CabBackendBindings auditBackend(*auditProcessor);
            require(TR::Modulation::Tests::auditMotionRecipeBackend(
                        auditBackend, auditProcessor->getValueTreeState(),
                        CABTRAudioProcessor::kParamVariationA, "variation-a", 3, 3, 4).passed(),
                    "CAB Variation recipe UI/backend contract failed");
        }
        auto processor = std::make_unique<CABTRAudioProcessor>();
        require(processor->acceptsMidi(), "CAB does not advertise MIDI input");
        auto layout = processor->getBusesLayout();
        layout.inputBuses.set(1, juce::AudioChannelSet::stereo());
        require(processor->isBusesLayoutSupported(layout) && processor->setBusesLayout(layout),
                "CAB rejected its optional stereo sidechain layout");
        auto monoLayout = layout;
        monoLayout.inputBuses.set(1, juce::AudioChannelSet::mono());
        require(processor->isBusesLayoutSupported(monoLayout),
                "CAB rejected its optional mono sidechain layout");
        processor->prepareToPlay(48000.0, 512);
        const auto sidechainLatencyBaseline = processor->getLatencySamples();

        auto state = TR::Modulation::makeDefaultState();
        state.midiSources[static_cast<std::size_t>(TR::Modulation::MidiSourceType::note)].smoothingSeconds = 0.0f;
        require(TR::Modulation::appendRoute(state, { 0, 0, true,
            TR::Modulation::SourceId::midi(TR::Modulation::MidiSourceType::note),
            TR::Modulation::Polarity::unipolar, 1.0f, "macro:1", TR::Modulation::SourceId::none(),
            TR::Modulation::Polarity::unipolar, TR::Modulation::makeLinearCurve(), TR::Modulation::makeLinearCurve() }),
            "CAB MIDI to Macro route rejected");
        require(TR::Modulation::appendRoute(state, { 0, 0, true, TR::Modulation::SourceId::macro(1),
            TR::Modulation::Polarity::unipolar, 1.0f, "loader:a:tilt", TR::Modulation::SourceId::none(),
            TR::Modulation::Polarity::unipolar, TR::Modulation::makeLinearCurve(), TR::Modulation::makeLinearCurve() }),
            "CAB Macro to Tilt route rejected");
        require(TR::Modulation::appendRoute(state, { 0, 0, true,
            TR::Modulation::SourceId::sidechainEnvelope(), TR::Modulation::Polarity::unipolar,
            1.0f, "loader:b:tilt", TR::Modulation::SourceId::none(),
            TR::Modulation::Polarity::unipolar, TR::Modulation::makeLinearCurve(),
            TR::Modulation::makeLinearCurve() }), "CAB Sidechain to Loader B Tilt route rejected");
        require(TR::Modulation::appendRoute(state, { 0, 0, true,
            TR::Modulation::SourceId::sidechainAnalysis(2), TR::Modulation::Polarity::unipolar,
            1.0f, "loader:c:tilt", TR::Modulation::SourceId::none(),
            TR::Modulation::Polarity::unipolar, TR::Modulation::makeLinearCurve(),
            TR::Modulation::makeLinearCurve() }), "CAB Sidechain:2 to Loader C Tilt route rejected");
        require(TR::Modulation::appendRoute(state, { 0, 0, true,
            TR::Modulation::SourceId::sidechainAnalysis(3), TR::Modulation::Polarity::unipolar,
            1.0f, "loader:a:pan", TR::Modulation::SourceId::none(),
            TR::Modulation::Polarity::unipolar, TR::Modulation::makeLinearCurve(),
            TR::Modulation::makeLinearCurve() }), "CAB Sidechain:3 to Loader A Pan route rejected");
        require(processor->setModulationState(state), "CAB modulation state rejected");

        CABTR::UIV2::CabBackendBindings backend(*processor);
        const auto presetState = backend.readMusicalState();
        require(backend.validateMusicalState(presetState)
                    && presetState.textValues.count(TR::Modulation::Integration::presetStateId) == 1,
                "CAB internal preset omitted modulation XML");
        require(backend.parameterSnapshot().count("mod_macro_1") == 1,
                "CAB internal preset omitted Macro parameters");
        require(!backend.parameters().getParameter("route")->isAutomatable()
                    && backend.parameters().getParameter("mod_macro_1")->isAutomatable(),
                "CAB Route/Macro automation contract changed");
        auto legacyPresetState = presetState;
        legacyPresetState.textValues.erase(TR::Modulation::Integration::presetStateId);
        legacyPresetState.values[TR::Modulation::Integration::presetStateId] = 0.0;
        require(backend.validateMusicalState(legacyPresetState),
                "CAB legacy preset marker was rejected");
        backend.writeMusicalState(legacyPresetState);
        require(processor->modulationState().routes.empty(),
                "CAB legacy preset did not migrate to default modulation state");
        require(processor->setModulationState(state), "CAB could not restore modulation state");

        std::unique_ptr<juce::AudioProcessorEditor> editor(processor->createEditor());
        editor->addToDesktop(juce::ComponentPeer::windowIsTemporary);
        editor->setVisible(true);
        juce::Timer::callPendingTimersSynchronously();
        auto* macrosButton = dynamic_cast<juce::Button*>(findById(*editor, "macros-panel-button"));
        auto* matrixButton = dynamic_cast<juce::Button*>(findById(*editor, "matrix-workspace-button"));
        auto* workspace = findById(*editor, "auxiliary-workspace");
        require(macrosButton != nullptr && matrixButton != nullptr
                    && workspace != nullptr && !workspace->isVisible(),
                "CAB MACROS/MATRIX controls are missing");
        const auto productSize = juce::Point<int> { editor->getWidth(), editor->getHeight() };
        TR::Modulation::Tests::clickButton(*macrosButton);
        auto* compactPanel = findById(*editor, "macro-panel");
        require(compactPanel != nullptr && compactPanel->isShowing()
                    && !workspace->isVisible()
                    && editor->getWidth() == productSize.x + 200
                    && editor->getHeight() == productSize.y,
                "First MACROS click did not open the compact Macro panel");
        TR::Modulation::Tests::clickButton(*matrixButton);
        require(workspace->isVisible() && matrixButton->getToggleState(),
                "CAB MATRIX workspace did not open");
        require(editor->getWidth() == 1040 && editor->getHeight() == 680,
                "CAB MATRIX workspace did not request the canonical editor size");
        const auto journey = TR::Modulation::Tests::auditMacroJourney(workspace);
        require(journey.workspaceFound && journey.visible && journey.hasAllMacroCards
                    && journey.hasFocusTargets && journey.containerHasNoFocusRing
                    && journey.nameEditingContract,
                "CAB MATRIX journey has complete cards and control-local focus");
        auto* modulationWorkspace = dynamic_cast<TR::Modulation::UI::SimpleModulationWorkspace*>(workspace);
        auto* recipeButton = dynamic_cast<juce::Button*>(findById(*editor, "matrix-motion-recipes"));
        require(modulationWorkspace != nullptr && recipeButton != nullptr && recipeButton->isShowing(),
                "CAB motion recipe selector is not reachable from the real editor");
        auto* variationB = processor->getValueTreeState().getParameter(
            CABTRAudioProcessor::kParamVariationB);
        require(variationB != nullptr, "CAB Variation B parameter is missing");
        variationB->setValueNotifyingHost(0.73f);
        modulationWorkspace->focusMacro(2);
        modulationWorkspace->openMotionRecipeSelector();
        modulationWorkspace->setSelectorSearchText("VARIATION B");
        require(modulationWorkspace->visibleSelectorChoiceCount() == 1
                    && modulationWorkspace->chooseVisibleSelectorItem(0),
                "CAB real editor could not install the Variation B recipe");
        require(std::abs(processor->getValueTreeState()
                             .getRawParameterValue(CABTRAudioProcessor::kParamVariationB)
                             ->load(std::memory_order_relaxed)) <= 1.0e-7f,
                "CAB real editor recipe did not clear native Variation B");
        require(processor->setModulationState(state),
                "CAB could not restore modulation state after the recipe UI audit");
        TR::Modulation::Tests::clickButton(*matrixButton);
        require(!workspace->isVisible() && compactPanel->isShowing()
                    && editor->getWidth() == productSize.x + 200
                    && editor->getHeight() == productSize.y,
                "CAB MATRIX did not restore the originating MACROS panel");

        process(*processor, true);
        for (int block = 0; block < 32; ++block) process(*processor, false);
        const auto workspaceTelemetry = processor->modulationTelemetry();
        require(workspaceTelemetry.destinationCount > 0,
                "CAB MACROS destination telemetry is empty");
        require(workspaceTelemetry.sources[1].available
                    && workspaceTelemetry.sources[1].signalState
                        == TR::Modulation::Runtime::SourceSignalState::silent,
                "CAB connected silent sidechain telemetry is inconsistent");
        float base = 0.0f, effective = 0.0f;
        require(processor->modulationDestinationValues("loader:a:tilt", base, effective),
                "CAB destination telemetry unavailable");
        require(effective > base + 1.0f, "CAB MIDI Macro route did not reach DSP destination");

        auto noSidechainLayout = layout;
        noSidechainLayout.inputBuses.set(1, juce::AudioChannelSet::disabled());
        require(processor->isBusesLayoutSupported(noSidechainLayout)
                    && processor->setBusesLayout(noSidechainLayout),
                "CAB rejected layout without sidechain bus");
        processor->prepareToPlay(48000.0, 512);
        require(processor->getLatencySamples() == sidechainLatencyBaseline,
                "CAB no-sidechain layout changed plugin latency");
        process(*processor, false);
        const auto disconnected = processor->modulationTelemetry();
        require(disconnected.sources[1].signalState
                    == TR::Modulation::Runtime::SourceSignalState::disconnected,
                "CAB disconnected sidechain state was not reported");

        require(processor->setBusesLayout(layout), "CAB could not restore stereo sidechain layout");
        processor->prepareToPlay(48000.0, 512);
        require(processor->getLatencySamples() == sidechainLatencyBaseline,
                "CAB restored sidechain layout changed plugin latency");
        process(*processor, false);
        const auto restoredSilent = processor->modulationTelemetry();
        require(restoredSilent.sources[1].signalState
                    == TR::Modulation::Runtime::SourceSignalState::silent,
                "CAB restored sidechain bus did not report silent state");
        for (int block = 0; block < 32; ++block) process(*processor, false, 0.5f);
        const auto activeSidechain = processor->modulationTelemetry();
        for (int source = 1; source <= 3; ++source)
            require(activeSidechain.sources[static_cast<std::size_t>(source)].signalState
                        == TR::Modulation::Runtime::SourceSignalState::active,
                    "CAB external sidechain analysis source did not become active");
        require(activeSidechain.sources[1].value > 0.45f,
                "CAB external sidechain did not drive the shared envelope detector");
        require(TR::Testing::writePluginCpuComparison (std::cout, "CAB", *processor),
                "CAB CPU comparison could not restore modulation state");

        juce::MemoryBlock preset;
        processor->getStateInformation(preset);
        editor.reset();
        auto restored = std::make_unique<CABTRAudioProcessor>();
        restored->setStateInformation(preset.getData(), static_cast<int>(preset.getSize()));
        require(restored->modulationState().routes.size() == 5, "CAB routes did not survive preset round-trip");
        std::cout << "CAB modulation smoke probe passed\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << "CAB modulation smoke probe failed: " << error.what() << '\n';
        return 1;
    }
}
