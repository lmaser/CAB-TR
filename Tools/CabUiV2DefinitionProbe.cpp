#include "../Source/UIV2/CabUiDefinition.h"

#include <iostream>
#include <set>
#include <stdexcept>

namespace L = TR::LoaderUIV2;
namespace S = TR::SimpleUIV2;

namespace
{
void require(bool value, const char* message)
{
    if (!value) throw std::runtime_error(message);
}

std::set<std::string> parameterIds(const L::ScopeSpec& scope)
{
    std::set<std::string> ids;
    for (const auto& item : scope.macros) if (!item.parameterId.empty()) ids.insert(item.parameterId);
    for (const auto& page : scope.pages)
    {
        for (const auto& item : page.fixedActions) if (!item.parameterId.empty()) ids.insert(item.parameterId);
        for (const auto& group : page.groups)
            for (const auto& item : group.controls)
                if (!item.parameterId.empty()) ids.insert(item.parameterId);
    }
    return ids;
}

const S::SimpleControlSpec& control(const L::ScopeSpec& scope, const std::string& id)
{
    for (const auto& page : scope.pages)
        for (const auto& group : page.groups)
            for (const auto& item : group.controls)
                if (item.controlId == id) return item;
    throw std::runtime_error("Missing control: " + id);
}
}

int main()
{
    try
    {
        const auto& definition = CABTR::UIV2::definition();
        const auto issues = L::validateDefinition(definition);
        for (const auto& issue : issues)
            std::cerr << issue.code << " " << issue.path << ": " << issue.message << '\n';
        require(!L::hasValidationErrors(issues), "CAB definition rejected");
        require(definition.parameters.size() == 191, "CAB classified-state count changed");
        require(definition.preset.parameterWhitelist.size() == 176, "CAB APVTS preset coverage changed");
        require(definition.preset.musicalStateWhitelist.size() == 6, "CAB external musical state coverage changed");
        for (const auto& parameter : definition.parameters)
            if (parameter.access == S::ParameterAccess::prompt
                || parameter.access == S::ParameterAccess::inspector)
                require(!parameter.accessTargetId.empty(), "Nested parameter lost its access target");
        require(definition.scopes.size() == 4, "CAB requires A/B/C/GLOBAL");
        for (std::size_t index = 0; index < 3; ++index)
        {
            const auto& scope = definition.scopes[index];
            require(scope.macros.size() == 4, "Loader macro deck changed");
            require(scope.pages.size() == 4, "Loader task count changed");
            require(scope.asset.kind == L::AssetKind::impulseResponse, "CAB loader lost IR asset contract");
            const auto& controlRows = scope.pages[2].groups.front().controls;
            require(controlRows.size() >= 2
                        && controlRows[controlRows.size() - 2].label == "CHAOS FILTER"
                        && controlRows.back().label == "CHAOS DELAY",
                    "CAB chaos controls must remain FILTER then DELAY");
        }
        auto a = parameterIds(definition.scopes[0]);
        auto b = parameterIds(definition.scopes[1]);
        auto c = parameterIds(definition.scopes[2]);
        require(a.size() == b.size() && b.size() == c.size(), "A/B/C direct surfaces diverged");
        require(definition.routing.topologyLabels.size() == 6, "CAB topology count changed");
        const auto& globalControl = definition.scopes[3].pages[2];
        require(globalControl.fixedActions.size() == 2, "ALIGN controls are not fixed");
        require(globalControl.fixedActions[0].label == "LOADER AUTO ALIGN"
                    && globalControl.fixedActions[0].contextualActionId == "trigger-align"
                    && globalControl.fixedActions[0].parameterId == "align",
                "LOADER AUTO ALIGN lost its visible backend route");
        require(globalControl.fixedActions[1].label == "ALIGN + DI"
                    && globalControl.fixedActions[1].parameterId == "uiDryAlignMode",
                "ALIGN + DI lost its visible state control");
        const auto globalIoIds = parameterIds(definition.scopes[3]);
        require(globalIoIds.count("lim_quality") == 1, "LIMIT QUALITY lost its GLOBAL I/O route");
        const auto& quality = control(definition.scopes[3], "limit-quality");
        const auto& threshold = control(definition.scopes[3], "limit-threshold");
        require(quality.enabledWhen.size() == 1
                    && quality.enabledWhen.front().comparison == S::Comparison::equal
                    && quality.enabledWhen.front().value == 2.0,
                "CAB LIMIT QUALITY must only be editable in GLOBAL mode");
        require(threshold.enabledWhen.size() == 1
                    && threshold.enabledWhen.front().comparison == S::Comparison::greater
                    && threshold.enabledWhen.front().value == 0.0,
                "CAB LIMIT THRESHOLD must remain editable in WET and GLOBAL modes");
        std::cout << "CAB UI V2 definition probe passed: 191 states, 176 APVTS preset parameters, "
                     "6 external musical states and symmetric loader scopes.\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << "CAB UI V2 definition probe failed: " << error.what() << '\n';
        return 1;
    }
}
