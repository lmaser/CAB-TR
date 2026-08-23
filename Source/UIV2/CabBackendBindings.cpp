#include "CabBackendBindings.h"

#include "CabUiDefinition.h"
#include "../PluginProcessor.h"
#include "../Modulation/CabModulationConfig.h"
#include "../../../TR-Shared/Modulation/Integration/TRModulationPresetCodec.h"

#include <cmath>

namespace CABTR::UIV2
{
namespace L = TR::LoaderUIV2;
namespace S = TR::SimpleUIV2;

namespace
{
constexpr const char* selectedTaskKey = "uiV2SelectedTask";
constexpr const char* surfaceKey = "uiV2Surface";
constexpr const char* selectedScopeKey = "uiV2SelectedScope";

CABTRAudioProcessor::IRLoaderState& loader(CABTRAudioProcessor& processor, int index)
{
    return index == 0 ? processor.stateA : (index == 1 ? processor.stateB : processor.stateC);
}

const CABTRAudioProcessor::IRLoaderState& loader(const CABTRAudioProcessor& processor, int index)
{
    return index == 0 ? processor.stateA : (index == 1 ? processor.stateB : processor.stateC);
}

const char* enableId(int index)
{
    constexpr const char* ids[] { CABTRAudioProcessor::kParamEnableA,
                                  CABTRAudioProcessor::kParamEnableB,
                                  CABTRAudioProcessor::kParamEnableC };
    return ids[juce::jlimit(0, 2, index)];
}

const char* typeId(int index)
{
    constexpr const char* ids[] { CABTRAudioProcessor::kParamLoaderTypeA,
                                  CABTRAudioProcessor::kParamLoaderTypeB,
                                  CABTRAudioProcessor::kParamLoaderTypeC };
    return ids[juce::jlimit(0, 2, index)];
}

void setParameter(juce::AudioProcessorValueTreeState& state, const char* id, float plainValue)
{
    if (auto* parameter = state.getParameter(id))
        parameter->setValueNotifyingHost(parameter->convertTo0to1(plainValue));
}
}

CabBackendBindings::CabBackendBindings(CABTRAudioProcessor& value) : processor(value) {}
CabBackendBindings::~CabBackendBindings() = default;

juce::AudioProcessorValueTreeState& CabBackendBindings::parameters() const noexcept
{
    return processor.getValueTreeState();
}

S::ParameterSnapshot CabBackendBindings::parameterSnapshot() const
{
    S::ParameterSnapshot result;
    updateParameterSnapshot(result);
    return result;
}

void CabBackendBindings::updateParameterSnapshot(S::ParameterSnapshot& destination) const
{
    destination.clear();
    for (const auto& item : definition().parameters)
        if (item.domain == S::StateDomain::musicalParameter)
            if (auto* value = parameters().getRawParameterValue(item.parameterId))
                destination[item.parameterId] = value->load();
    const auto musical = readMusicalState();
    for (const auto& item : musical.values) destination[item.first] = item.second;
}

std::optional<juce::String> CabBackendBindings::formatControlValue(
    std::string_view controlId, double value) const
{
    const auto id = juce::String(controlId.data(), controlId.size()).toLowerCase();
    const auto has = [&id](const char* token) { return id.contains(token); };
    const bool gain = has("global-input") || has("global-output")
                      || id.startsWith("input-") || id.startsWith("output-")
                      || has("exp-sc-gain");
    if (gain)
        return value <= CABTRAudioProcessor::kGainFloorDb + 0.01
                   ? juce::String("-INF")
                   : juce::String(value, 1) + " dB";
    if (has("limit-threshold") || has("exp-threshold") || has("exp-knee")
        || id.startsWith("tilt_"))
        return juce::String(value, 1) + " dB";
    if (has("dry-level"))
        return value <= 0.0001 ? juce::String("-INF")
                               : juce::String(20.0 * std::log10(value), 1) + " dB";
    if (has("global-mix") || has("macro-mix") || has("start-") || has("end-"))
        return juce::String(value * 100.0, 1) + "%";
    if (has("pan-"))
    {
        const int percent = juce::roundToInt((value - 0.5) * 200.0);
        if (percent == 0) return juce::String("C");
        return percent < 0 ? "L" + juce::String(-percent) : "R" + juce::String(percent);
    }
    if (has("slope"))
    {
        constexpr int labels[] { 6, 12, 24 };
        return juce::String(labels[juce::jlimit(0, 2, juce::roundToInt(value))]) + " dB/oct";
    }
    const bool frequency = !has("-on") && (has("hp-freq") || has("lp-freq")
                           || has("exp-sc-hp-") || has("exp-sc-lp-")
                           || id.startsWith("hp_freq_") || id.startsWith("lp_freq_"));
    if (frequency)
        return value >= 1000.0 ? juce::String(value / 1000.0, 2) + " kHz"
                               : juce::String(value, value >= 100.0 ? 1 : 2) + " Hz";
    if (has("exp-attack") || has("exp-release"))
        return juce::String(value, value >= 100.0 ? 1 : 2) + " ms";
    if (has("exp-ratio")) return "1:" + juce::String(value, 1);
    return std::nullopt;
}

std::optional<double> CabBackendBindings::parseControlValue(
    std::string_view controlId, const juce::String& text) const
{
    const auto id = juce::String(controlId.data(), controlId.size()).toLowerCase();
    const auto input = text.trim().toUpperCase().replaceCharacter(',', '.');
    const auto number = input.retainCharacters("0123456789-+.").getDoubleValue();
    const auto has = [&id](const char* token) { return id.contains(token); };
    const bool gain = has("global-input") || has("global-output")
                      || id.startsWith("input-") || id.startsWith("output-")
                      || has("exp-sc-gain") || has("limit-threshold")
                      || has("exp-threshold") || has("exp-knee") || id.startsWith("tilt_");
    if (gain) return input.contains("INF") ? CABTRAudioProcessor::kGainFloorDb : number;
    if (has("dry-level"))
        return input.contains("INF") ? 0.0 : std::pow(10.0, number / 20.0);
    if (has("global-mix") || has("macro-mix") || has("start-") || has("end-"))
        return number / 100.0;
    if (has("pan-"))
    {
        if (input == "C" || input == "CENTER" || input == "CENTRE") return 0.5;
        if (input.startsWith("L")) return 0.5 - juce::jlimit(0.0, 100.0, number) / 200.0;
        if (input.startsWith("R")) return 0.5 + juce::jlimit(0.0, 100.0, number) / 200.0;
        return number;
    }
    if (has("slope"))
    {
        if (number >= 18.0) return 2.0;
        if (number >= 9.0) return 1.0;
        return 0.0;
    }
    const bool frequency = !has("-on") && (has("hp-freq") || has("lp-freq")
                           || has("exp-sc-hp-") || has("exp-sc-lp-")
                           || id.startsWith("hp_freq_") || id.startsWith("lp_freq_"));
    if (frequency) return input.contains("K") ? number * 1000.0 : number;
    if (has("exp-attack") || has("exp-release") || has("exp-ratio")) return number;
    return std::nullopt;
}

bool CabBackendBindings::invokeContextualAction(std::string_view actionId)
{
    const auto id = std::string(actionId);
    for (int index = 0; index < 3; ++index)
    {
        const auto suffix = std::string(1, static_cast<char>('a' + index));
        if (id == "browse-ir-" + suffix) { browseIr(index); return true; }
        if (id == "clear-ir-" + suffix) { clearIr(index); return true; }
    }
    if (id == "trigger-align") { triggerAlign(); return true; }
    if (id == "export-ir") { exportIr(); return true; }
    return false;
}

bool CabBackendBindings::isControlAvailable(std::string_view controlId,
                                            std::string_view parameterId) const
{
    juce::ignoreUnused(parameterId);
    const auto id = std::string(controlId);
    for (int index = 0; index < 3; ++index)
    {
        const auto expected = "clear-" + std::string(1, static_cast<char>('A' + index));
        if (id == expected)
            return loader(processor, index).currentFilePath.isNotEmpty();
    }
    return true;
}

int CabBackendBindings::selectedLoaderIndex() const noexcept
{
    const auto scope = readLoaderUiInstanceState().selectedScope;
    return scope == L::ScopeId::loaderA ? 0 : (scope == L::ScopeId::loaderB ? 1 :
           (scope == L::ScopeId::loaderC ? 2 : -1));
}

float CabBackendBindings::inputMeterPeak() const noexcept
{
    return processor.getGlobalInputMeterPeak();
}

float CabBackendBindings::outputMeterPeak() const noexcept
{
    return processor.getGlobalOutputMeterPeak();
}

S::MusicalState CabBackendBindings::readMusicalState() const
{
    S::MusicalState state;
    state.textValues["irPathA"] = processor.stateA.currentFilePath.toStdString();
    state.textValues["irPathB"] = processor.stateB.currentFilePath.toStdString();
    state.textValues["irPathC"] = processor.stateC.currentFilePath.toStdString();
    state.textValues["variationInstanceSeed"] = juce::String(processor.getVariationInstanceSeed()).toStdString();
    state.values["uiDryAlignMode"] = processor.isDryAlignModeEnabled() ? 1.0 : 0.0;
    TR::Modulation::Integration::writePresetState(state, processor.modulationState());
    return state;
}

S::MusicalState CabBackendBindings::defaultMusicalState() const
{
    S::MusicalState state;
    state.textValues = { { "irPathA", "" }, { "irPathB", "" }, { "irPathC", "" } };
    state.textValues["variationInstanceSeed"] = juce::String(processor.getVariationInstanceSeed()).toStdString();
    state.values["uiDryAlignMode"] = 0.0;
    TR::Modulation::Integration::writePresetState(state, TR::Modulation::makeDefaultState());
    return state;
}

bool CabBackendBindings::validateMusicalState(const S::MusicalState& state) const noexcept
{
    for (const auto& item : state.values)
    {
        const bool known = item.first == "uiDryAlignMode"
            || (item.first == TR::Modulation::Integration::presetStateId && item.second == 0.0);
        if (!known || !std::isfinite(item.second)) return false;
    }
    for (const auto& item : state.textValues)
        if (item.first != "irPathA" && item.first != "irPathB" && item.first != "irPathC"
            && item.first != "variationInstanceSeed"
            && item.first != TR::Modulation::Integration::presetStateId)
            return false;
    TR::Modulation::State modulation;
    return TR::Modulation::Integration::readPresetState(state, modulation);
}

void CabBackendBindings::writeMusicalState(const S::MusicalState& state)
{
    if (!validateMusicalState(state)) return;
    for (int index = 0; index < 3; ++index)
    {
        const auto id = "irPath" + std::string(1, static_cast<char>('A' + index));
        const auto found = state.textValues.find(id);
        if (found == state.textValues.end()) continue;
        auto& target = loader(processor, index);
        const juce::String requested(found->second);
        if (target.currentFilePath == requested) continue;
        processor.clearImpulseResponse(target);
        if (requested.isNotEmpty())
        {
            processor.loadImpulseResponse(target, requested);
            if (target.currentFilePath.isEmpty()) target.currentFilePath = requested;
        }
    }
    if (const auto found = state.textValues.find("variationInstanceSeed"); found != state.textValues.end())
        processor.setVariationInstanceSeed(juce::String(found->second).getLargeIntValue());
    if (const auto found = state.values.find("uiDryAlignMode"); found != state.values.end())
        processor.setDryAlignModeEnabled(found->second >= 0.5);
    TR::Modulation::State modulation;
    if (TR::Modulation::Integration::readPresetState(state, modulation))
        processor.setModulationState(modulation);
}

L::LoaderUiInstanceState CabBackendBindings::readLoaderUiInstanceState() const
{
    const auto& tree = parameters().state;
    L::LoaderUiInstanceState state;
    state.selectedTask = static_cast<S::TaskId>(juce::jlimit(0, 3,
        static_cast<int>(tree.getProperty(selectedTaskKey, 0))));
    state.selectedScope = L::scopeAt(static_cast<std::size_t>(juce::jlimit(0, 3,
        static_cast<int>(tree.getProperty(selectedScopeKey, 0)))));
    state.surface = static_cast<S::UiSurface>(juce::jlimit(
        0, 2, static_cast<int>(tree.getProperty(surfaceKey, 0))));
    return state;
}

void CabBackendBindings::writeLoaderUiInstanceState(const L::LoaderUiInstanceState& state)
{
    auto& tree = parameters().state;
    tree.setProperty(selectedTaskKey, static_cast<int>(state.selectedTask), nullptr);
    tree.setProperty(selectedScopeKey, static_cast<int>(L::scopeIndex(state.selectedScope)), nullptr);
    tree.setProperty(surfaceKey, static_cast<int>(state.surface), nullptr);
}

std::array<L::ScopeStatus, 4> CabBackendBindings::scopeStatuses() const
{
    std::array<L::ScopeStatus, 4> result;
    for (int index = 0; index < 3; ++index)
    {
        auto& status = result[static_cast<std::size_t>(index)];
        status.scope = L::scopeAt(static_cast<std::size_t>(index));
        const bool enabled = parameters().getRawParameterValue(enableId(index))->load() > 0.5f;
        const bool irMode = parameters().getRawParameterValue(typeId(index))->load() > 0.5f;
        const auto& path = loader(processor, index).currentFilePath;
        if (irMode && path.isEmpty()) { status.state = L::ScopeState::empty; status.primary = "EMPTY"; }
        else if (irMode && !juce::File(path).existsAsFile())
        {
            status.state = L::ScopeState::error;
            status.primary = "MISSING";
            status.secondary = juce::File(path).getFileName().toStdString();
        }
        else if (!enabled) { status.state = L::ScopeState::bypassed; status.primary = "BYPASSED"; }
        else if (!irMode) { status.state = L::ScopeState::ready; status.primary = "CLEAN"; }
        else
        {
            status.state = L::ScopeState::ready;
            status.primary = "IR";
            status.secondary = juce::File(path).getFileNameWithoutExtension().toStdString();
        }
    }
    auto& global = result[3];
    global.scope = L::ScopeId::global;
    global.state = L::ScopeState::ready;
    global.primary = "GLOBAL";
    if (auto* route = parameters().getParameter(CABTRAudioProcessor::kParamRoute))
        global.secondary = route->getCurrentValueAsText().toStdString();
    return result;
}

L::LoaderSignatureSnapshot CabBackendBindings::signatureSnapshot(L::ScopeId scope) const
{
    L::LoaderSignatureSnapshot result;
    result.scope = scope;
    const auto statuses = scopeStatuses();
    result.state = statuses[L::scopeIndex(scope)].state;
    result.activity = scope == L::ScopeId::global
                          ? processor.getGlobalOutputMeterPeak()
                          : processor.getLoaderOutputMeterPeak(static_cast<int>(L::scopeIndex(scope)));

    if (scope == L::ScopeId::global)
    {
        result.kind = L::SignatureKind::routingTopology;
        result.primary = "GLOBAL / ROUTING";
        if (auto* route = parameters().getParameter(CABTRAudioProcessor::kParamRoute))
        {
            result.topologyIndex = juce::jlimit(0, 5, juce::roundToInt(
                route->convertFrom0to1(route->getValue())));
            result.secondary = route->getCurrentValueAsText().toStdString();
        }
        for (int index = 0; index < 3; ++index)
            result.loaderActive[static_cast<std::size_t>(index)] =
                statuses[static_cast<std::size_t>(index)].state == L::ScopeState::ready;
        return result;
    }

    const int index = static_cast<int>(L::scopeIndex(scope));
    const auto scopeLabel = std::string(L::scopeName(scope));
    const bool irMode = parameters().getRawParameterValue(typeId(index))->load() > 0.5f;
    if (!irMode)
    {
        result.kind = L::SignatureKind::impulseKernel;
        result.primary = scopeLabel + " / CLEAN";
        result.secondary = "IDENTITY";
        return result;
    }

    const auto preview = processor.getIrPreview(index);
    result.kind = L::SignatureKind::impulseKernel;
    result.revision = preview.revision;
    result.primary = scopeLabel + " / " + statuses[static_cast<std::size_t>(index)].primary;
    result.secondary = preview.fileName.toStdString();
    if (preview.columns > 0)
    {
        result.primary += " / " + juce::String(preview.durationMs, 1).toStdString() + " ms";
        for (int column = 0; column < preview.columns; ++column)
        {
            const float x = preview.columns == 1 ? 0.0f
                                                 : static_cast<float>(column) / static_cast<float>(preview.columns - 1);
            result.primaryTrace[static_cast<std::size_t>(column)] =
                { x, preview.minimum[static_cast<std::size_t>(column)] };
            result.secondaryTrace[static_cast<std::size_t>(column)] =
                { x, preview.maximum[static_cast<std::size_t>(column)] };
        }
        result.primaryTraceSize = static_cast<std::size_t>(preview.columns);
        result.secondaryTraceSize = static_cast<std::size_t>(preview.columns);
    }
    else if (result.secondary.empty())
    {
        result.secondary = statuses[static_cast<std::size_t>(index)].secondary;
    }
    return result;
}

bool CabBackendBindings::canAcceptAssetDrop(L::ScopeId scope,
                                            const juce::StringArray& files) const
{
    if (scope == L::ScopeId::global || files.size() != 1) return false;
    const juce::File file(files[0]);
    if (!file.existsAsFile()) return false;
    const auto extension = file.getFileExtension().toLowerCase();
    return extension == ".wav" || extension == ".aif" || extension == ".aiff"
           || extension == ".flac";
}

bool CabBackendBindings::loadDroppedAsset(L::ScopeId scope, const juce::StringArray& files)
{
    if (!canAcceptAssetDrop(scope, files)) return false;
    const int index = static_cast<int>(L::scopeIndex(scope));
    const juce::File file(files[0]);
    processor.loadImpulseResponse(loader(processor, index), file.getFullPathName());
    return loader(processor, index).currentFilePath == file.getFullPathName();
}

void CabBackendBindings::browseIr(int loaderIndex)
{
    auto& chooser = irChoosers[static_cast<std::size_t>(loaderIndex)];
    chooser = std::make_unique<juce::FileChooser>("Load impulse response", juce::File(), "*.wav;*.aif;*.aiff;*.flac");
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this, loaderIndex](const juce::FileChooser& selected)
        {
            const auto file = selected.getResult();
            if (file.existsAsFile()) processor.loadImpulseResponse(loader(processor, loaderIndex), file.getFullPathName());
            irChoosers[static_cast<std::size_t>(loaderIndex)].reset();
        });
}

void CabBackendBindings::clearIr(int loaderIndex)
{
    processor.clearImpulseResponse(loader(processor, loaderIndex));
}

void CabBackendBindings::triggerAlign()
{
    setParameter(parameters(), CABTRAudioProcessor::kParamAlign, 1.0f);
}

void CabBackendBindings::exportIr()
{
    exportChooser = std::make_unique<juce::FileChooser>("Export combined impulse response",
                                                        juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                                                            .getChildFile("CAB-TR Combined.wav"), "*.wav");
    exportChooser->launchAsync(juce::FileBrowserComponent::saveMode
                                   | juce::FileBrowserComponent::canSelectFiles
                                   | juce::FileBrowserComponent::warnAboutOverwriting,
        [this](const juce::FileChooser& selected)
        {
            auto file = selected.getResult();
            if (file != juce::File())
            {
                if (!file.hasFileExtension("wav")) file = file.withFileExtension("wav");
                processor.exportCombinedIR(processor.getSampleRate() > 0.0 ? processor.getSampleRate() : 48000.0,
                                           1, 10.0, true, true, false, file);
            }
            exportChooser.reset();
        });
}
}
void CABTR::UIV2::CabBackendBindings::setMacroName(int index, const juce::String& name)
{
    if (!juce::isPositiveAndBelow(index, TR::Modulation::macroCount)) return;
    auto state = processor.modulationState();
    state.macros[static_cast<std::size_t>(index)].name = name;
    processor.setModulationState(state);
}

TR::Modulation::State CABTR::UIV2::CabBackendBindings::modulationState() const { return processor.modulationState(); }
std::uint64_t CABTR::UIV2::CabBackendBindings::modulationStateGeneration() const noexcept { return processor.modulationStateGeneration(); }
std::array<float, TR::Modulation::macroCount> CABTR::UIV2::CabBackendBindings::modulationMacroValues() const noexcept { return processor.modulationMacroValues(); }
void CABTR::UIV2::CabBackendBindings::setModulationMacroValue(int macro, float value) { processor.setModulationMacroValue(macro, value); }
bool CABTR::UIV2::CabBackendBindings::setModulationState(const TR::Modulation::State& state) { return processor.setModulationState(state); }
TR::Modulation::UI::SourceCapabilities CABTR::UIV2::CabBackendBindings::modulationSourceCapabilities() const noexcept { return { true }; }
std::vector<TR::Modulation::UI::MotionRecipeOption> CABTR::UIV2::CabBackendBindings::modulationRecipeOptions() const
{
    return { { "variation-a", "VARIATION A" }, { "variation-b", "VARIATION B" },
             { "variation-c", "VARIATION C" }, { "variation-all", "VARIATION ALL" } };
}
bool CABTR::UIV2::CabBackendBindings::installModulationRecipe(const juce::String& id, int macro)
{
    const std::uint32_t mask = id == "variation-a" ? 0x1u : id == "variation-b" ? 0x2u
        : id == "variation-c" ? 0x4u : id == "variation-all" ? 0x7u : 0u;
    if (mask == 0) return false;
    constexpr std::array<const char*, 3> parameterIds {
        CABTRAudioProcessor::kParamVariationA, CABTRAudioProcessor::kParamVariationB,
        CABTRAudioProcessor::kParamVariationC };
    std::array<juce::RangedAudioParameter*, 3> parameters {};
    float nativeAmount = 0.0f;
    for (int loader = 0; loader < 3; ++loader)
        if ((mask & (1u << loader)) != 0)
        {
            parameters[static_cast<std::size_t>(loader)] =
                processor.getValueTreeState().getParameter(parameterIds[static_cast<std::size_t>(loader)]);
            if (parameters[static_cast<std::size_t>(loader)] == nullptr) return false;
            nativeAmount = juce::jmax(nativeAmount,
                parameters[static_cast<std::size_t>(loader)]->getValue());
        }
    const auto candidate = TR::CabModulation::makeVariationParityRecipe(
        processor.modulationState(), processor.getVariationInstanceSeed(), macro, mask);
    if (!processor.setModulationState(candidate)) return false;
    processor.setModulationMacroValue(macro - 1, nativeAmount);
    for (int loader = 0; loader < 3; ++loader)
        if (auto* parameter = parameters[static_cast<std::size_t>(loader)])
        {
            parameter->beginChangeGesture();
            parameter->setValueNotifyingHost(parameter->convertTo0to1(0.0f));
            parameter->endChangeGesture();
        }
    return true;
}
TR::Modulation::Runtime::TelemetrySnapshot CABTR::UIV2::CabBackendBindings::modulationTelemetry() const noexcept { return processor.modulationTelemetry(); }
