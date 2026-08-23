#include "CabV2EditorFactory.h"

#include "CabBackendBindings.h"
#include "CabUiDefinition.h"
#include "../Modulation/CabModulationConfig.h"
#include "../../../TR-Shared/LoaderUIV2/Runtime/LoaderEditorHost.h"
#include "../../../TR-Shared/Modulation/UI/TRSimpleModulationWorkspace.h"
#include "../PluginProcessor.h"

namespace CABTR::UIV2
{
juce::AudioProcessorEditor* createEditor(CABTRAudioProcessor& processor)
{
    std::vector<TR::Modulation::UI::DestinationOption> destinations;
    int telemetryIndex = 0;
    for (const auto& descriptor : TR::CabModulation::destinations())
        destinations.push_back({ descriptor.id, descriptor.group, descriptor.label,
                                 true, {}, telemetryIndex++ });
    auto backend = std::make_unique<CabBackendBindings>(processor);
    auto& modulationBackend = *backend;
    auto modulation = std::make_unique<TR::Modulation::UI::SimpleModulationWorkspace>(
        TR::Modulation::UI::workspaceCallbacks(modulationBackend), std::move(destinations));
    return new TR::LoaderUIV2::LoaderEditorHost(
        processor, definition(), std::move(backend),
        std::move(modulation));
}
}
