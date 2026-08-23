#include "CabUiDefinition.h"
#include "../../../TR-Shared/LoaderUIV2/Runtime/LoaderUiRuntime.h"

#include <array>
#include <cctype>
#include <iterator>

namespace CABTR::UIV2
{
namespace L = TR::LoaderUIV2;
namespace S = TR::SimpleUIV2;

namespace
{
S::SimpleControlSpec control(std::string id, std::string parameter, std::string label,
                             S::ControlRole role = S::ControlRole::fader)
{
    S::SimpleControlSpec value;
    value.controlId = std::move(id);
    value.parameterId = std::move(parameter);
    value.label = std::move(label);
    value.role = role;
    return value;
}

S::SimpleControlSpec action(std::string id, std::string label, std::string actionId)
{
    auto value = control(std::move(id), {}, std::move(label), S::ControlRole::action);
    value.domain = S::StateDomain::uiInstance;
    value.contextualActionId = std::move(actionId);
    value.visibleAlternativeControlId = value.controlId;
    return value;
}

S::SimpleGroupSpec group(std::string id, std::initializer_list<S::SimpleControlSpec> controls)
{
    S::SimpleGroupSpec value;
    value.groupId = std::move(id);
    value.labelVisibility = S::GroupLabelVisibility::hidden;
    value.controls = controls;
    return value;
}

S::SimplePageSpec page(S::TaskId task,
                       std::initializer_list<S::SimpleGroupSpec> groups,
                       std::initializer_list<S::SimpleControlSpec> fixed = {})
{
    S::SimplePageSpec value;
    value.taskId = task;
    value.label = S::taskName(task);
    value.groups = groups;
    value.fixedActions = fixed;
    return value;
}

S::Condition truthy(const std::string& parameter) { return { parameter, S::Comparison::truthy, 0.0 }; }
S::Condition equal(const std::string& parameter, double value) { return { parameter, S::Comparison::equal, value }; }

std::string scoped(const char* root, char suffix)
{
    return std::string(root) + "_" + static_cast<char>(std::tolower(suffix));
}

void addParameter(L::LoaderPluginDefinition& result, const std::string& id,
                  S::StateDomain domain = S::StateDomain::musicalParameter,
                  S::ParameterAccess access = S::ParameterAccess::direct,
                  std::string target = {}, std::string backendJustification = {})
{
    result.parameters.push_back({ id, domain, access, std::move(target),
                                  std::move(backendJustification) });
    if (domain == S::StateDomain::musicalParameter)
        result.preset.parameterWhitelist.push_back(id);
    else if (domain == S::StateDomain::musicalState)
        result.preset.musicalStateWhitelist.push_back(id);
}

S::SimplePromptSpec prompt(std::string id, std::string title,
                            std::initializer_list<std::string> parameters)
{
    S::SimplePromptSpec value;
    value.promptId = std::move(id);
    value.title = std::move(title);
    value.parameterIds = parameters;
    return value;
}

S::SimplePromptSpec promptControls(std::string id, std::string title,
                                   std::vector<S::SimpleControlSpec> controls)
{
    S::SimplePromptSpec value;
    value.promptId = std::move(id);
    value.title = std::move(title);
    value.controls = std::move(controls);
    return value;
}

S::SimpleInspectorSpec inspector(std::string id, std::string title,
                                  std::initializer_list<S::SimpleControlSpec> controls)
{
    S::SimpleInspectorSpec value;
    value.inspectorId = std::move(id);
    value.title = std::move(title);
    value.groups.push_back(group(value.inspectorId + "-parameters", controls));
    return value;
}

S::SimpleInspectorSpec inspectorControls(std::string id, std::string title,
                                         std::vector<S::SimpleControlSpec> controls)
{
    S::SimpleInspectorSpec value;
    value.inspectorId = std::move(id);
    value.title = std::move(title);
    S::SimpleGroupSpec parameters;
    parameters.groupId = value.inspectorId + "-parameters";
    parameters.labelVisibility = S::GroupLabelVisibility::hidden;
    parameters.controls = std::move(controls);
    value.groups.push_back(std::move(parameters));
    return value;
}

L::ScopeSpec loaderScope(L::ScopeId scopeId, char suffix)
{
    const auto s = [suffix](const char* root) { return scoped(root, suffix); };
    const auto tag = std::string(1, static_cast<char>(std::toupper(suffix)));
    const auto enabled = s("enable");
    const auto type = s("loader_type");
    const auto isIr = equal(type, 1.0);

    L::ScopeSpec scope;
    scope.scopeId = scopeId;
    scope.kind = L::ScopeKind::loader;
    scope.label = tag;
    scope.enableParameterId = enabled;
    scope.typeParameterId = type;
    scope.asset = { L::AssetKind::impulseResponse, "irPath" + tag, ".wav",
                    "browse-ir-" + std::string(1, suffix),
                    "clear-ir-" + std::string(1, suffix), true };
    scope.signatureKind = L::SignatureKind::impulseKernel;

    scope.macros = {
        control("macro-mix-" + tag, s("mix"), "MIX", S::ControlRole::macro),
        control("macro-size-" + tag, s("size"), "SIZE", S::ControlRole::macro),
        control("macro-distance-" + tag, s("pos"), "DISTANCE", S::ControlRole::macro),
        control("macro-angle-" + tag, s("fred"), "ANGLE", S::ControlRole::macro)
    };

    auto browse = action("browse-" + tag, "LOAD IR", "browse-ir-" + std::string(1, suffix));
    browse.visibleWhen = { isIr };
    auto clear = action("clear-" + tag, "CLEAR", "clear-ir-" + std::string(1, suffix));
    clear.visibleWhen = { isIr };

    auto envelope = control("envelope-" + tag, s("env"), "ENVELOPE", S::ControlRole::toggle);
    envelope.inspectorId = "envelope-" + tag;
    auto expander = control("expander-" + tag, s("exp"), "EXPANDER", S::ControlRole::toggle);
    expander.inspectorId = "expander-" + tag;
    auto chaosDelay = control("chaos-delay-" + tag, s("chaos"), "CHAOS DELAY", S::ControlRole::toggle);
    chaosDelay.inspectorId = "chaos-delay-" + tag;
    auto chaosFilter = control("chaos-filter-" + tag, s("chaos_filter"), "CHAOS FILTER", S::ControlRole::toggle);
    chaosFilter.inspectorId = "chaos-filter-" + tag;

    auto filter = action("filter-options-" + tag, "FILTER OPTIONS", "open-filter-" + tag);
    filter.contextualActionId.clear();
    filter.promptId = "filter-" + tag;
    auto routing = action("routing-" + tag, "ROUTING", "open-routing-" + tag);
    routing.contextualActionId.clear();
    routing.promptId = "routing-" + tag;

    auto input = control("input-" + tag, s("in"), "INPUT");
    input.meterSource = S::MeterSource::input;
    auto output = control("output-" + tag, s("out"), "OUTPUT");
    output.meterSource = S::MeterSource::output;

    scope.pages = {
        page(S::TaskId::core,
             { group("source-" + tag,
                     { control("type-" + tag, type, "SOURCE", S::ControlRole::choice),
                       browse, clear,
                       control("start-" + tag, s("start"), "START"),
                       control("end-" + tag, s("end"), "END") }) }),
        page(S::TaskId::shape,
             { group("shape-" + tag,
                     { control("offset-" + tag, s("offset"), "OFFSET"),
                       control("resonance-" + tag, s("reso"), "RESONANCE"),
                       control("normalize-" + tag, s("norm"), "NORMALIZE", S::ControlRole::toggle),
                       control("reverse-" + tag, s("rvs"), "REVERSE", S::ControlRole::toggle) }) }),
        page(S::TaskId::control,
             { group("control-" + tag,
                     { control("invert-" + tag, s("inv"), "INVERT", S::ControlRole::toggle),
                       envelope, expander, chaosFilter, chaosDelay }) }),
        page(S::TaskId::io,
             { group("io-" + tag,
                     { input, output, control("pan-" + tag, s("pan"), "PAN") }) },
             { filter, routing })
    };
    return scope;
}

L::LoaderPluginDefinition buildDefinition()
{
    L::LoaderPluginDefinition result;
    for (int macro = 1; macro <= 8; ++macro)
    {
        const auto id = "mod_macro_" + std::to_string(macro);
        addParameter(result, id, S::StateDomain::musicalParameter,
                     S::ParameterAccess::backendOnly, {},
                     "Automatable Macro value exposed by the shared MACROS workspace.");
        result.preset.missingParameterDefaults.push_back({ id, 0.0 });
    }
    addParameter(result, "modulation_v1", S::StateDomain::musicalState,
                 S::ParameterAccess::backendOnly, {},
                 "Macro names, routes, source settings and transfer curves.");
    result.preset.missingMusicalStateDefaults.push_back({ "modulation_v1", 0.0 });
    result.product = { "cab-tr", "CAB-TR", "1.4.0",
                       "https://github.com/nmstr/tr-series/issues" };
    result.capabilities = { true, true, true, true, true, false, true };

    constexpr std::array<const char*, 51> loaderRoots {
        "enable", "loader_type", "hp_freq", "lp_freq", "hp_on", "lp_on",
        "hp_slope", "lp_slope", "in", "out", "tilt", "start", "end", "size",
        "offset", "pan", "fred", "pos", "variation", "reso", "inv", "norm",
        "env", "env_atk", "env_rls", "rvs", "exp", "exp_order", "exp_ratio",
        "exp_thresh", "exp_knee", "exp_atk", "exp_rel", "exp_sc_hp", "exp_sc_lp",
        "exp_sc_hp_on", "exp_sc_lp_on", "exp_sc_hp_slope", "exp_sc_lp_slope",
        "exp_sc_gain", "chaos", "chaos_filter", "chaos_amt", "chaos_spd",
        "chaos_amt_filter", "chaos_spd_filter", "mode_in", "mode_out", "sum_bus",
        "filter_pos", "mix"
    };
    for (const char suffix : { 'a', 'b', 'c' })
        for (const auto* root : loaderRoots)
        {
            const std::string rootName(root);
            const auto tag = std::string(1, static_cast<char>(std::toupper(suffix)));
            S::ParameterAccess access = S::ParameterAccess::direct;
            std::string target;
            std::string backendJustification;
            if (rootName == "variation")
            {
                access = S::ParameterAccess::backendOnly;
                backendJustification = "Legacy Variation parameter retained for presets and host automation; new editing uses a MACROS motion recipe.";
            }
            else if (rootName == "hp_freq" || rootName == "lp_freq" || rootName == "hp_on"
                || rootName == "lp_on" || rootName == "hp_slope" || rootName == "lp_slope"
                || rootName == "tilt")
            {
                access = S::ParameterAccess::prompt;
                target = "filter-" + tag;
            }
            else if (rootName == "mode_in" || rootName == "mode_out"
                     || rootName == "sum_bus" || rootName == "filter_pos")
            {
                access = S::ParameterAccess::prompt;
                target = "routing-" + tag;
            }
            else if (rootName == "env_atk" || rootName == "env_rls")
            {
                access = S::ParameterAccess::inspector;
                target = "envelope-" + tag;
            }
            else if (rootName.rfind("exp_", 0) == 0)
            {
                access = S::ParameterAccess::inspector;
                target = "expander-" + tag;
            }
            else if (rootName == "chaos_amt" || rootName == "chaos_spd")
            {
                access = S::ParameterAccess::inspector;
                target = "chaos-delay-" + tag;
            }
            else if (rootName == "chaos_amt_filter" || rootName == "chaos_spd_filter")
            {
                access = S::ParameterAccess::inspector;
                target = "chaos-filter-" + tag;
            }
            addParameter(result, scoped(root, suffix), S::StateDomain::musicalParameter,
                         access, std::move(target), std::move(backendJustification));
        }

    constexpr std::array<const char*, 15> globalParameters {
        "input", "output", "route", "align", "mix", "mix_mode", "dry_level",
        "wet_level", "match", "trim", "lim_threshold", "lim_mode", "lim_quality", "inv_pol", "inv_str"
    };
    for (const auto* id : globalParameters)
        addParameter(result, id, S::StateDomain::musicalParameter,
                     std::string(id) == "route" ? S::ParameterAccess::prompt
                                                 : S::ParameterAccess::direct,
                     std::string(id) == "route" ? "global-routing" : "");

    for (const auto* id : { "ui_width", "ui_height", "ui_palette", "ui_fx_tail",
                            "ui_io_fx", "ui_color0", "ui_color1", "ui_color2", "ui_color3" })
        addParameter(result, id, S::StateDomain::uiInstance, S::ParameterAccess::notPresented);
    for (const auto* id : { "irPathA", "irPathB", "irPathC", "uiDryAlignMode" })
        addParameter(result, id, S::StateDomain::musicalState, S::ParameterAccess::direct);
    addParameter(result, "variationInstanceSeed", S::StateDomain::musicalState,
                 S::ParameterAccess::backendOnly, {},
                 "Processor-owned deterministic seed consumed by CAB variation generation");

    result.scopes = { loaderScope(L::ScopeId::loaderA, 'a'),
                      loaderScope(L::ScopeId::loaderB, 'b'),
                      loaderScope(L::ScopeId::loaderC, 'c') };

    L::ScopeSpec global;
    global.scopeId = L::ScopeId::global;
    global.kind = L::ScopeKind::global;
    global.label = "GLOBAL";
    global.signatureKind = L::SignatureKind::routingTopology;
    auto globalMix = control("global-mix", "mix", "MIX", S::ControlRole::macro);
    globalMix.parameterAlternatives = { "wet_level" };
    global.macros = {
        control("global-input", "input", "INPUT", S::ControlRole::macro),
        std::move(globalMix),
        control("global-output", "output", "OUTPUT", S::ControlRole::macro)
    };
    auto globalRoute = action("global-routing", "GLOBAL ROUTING", "open-global-routing");
    globalRoute.contextualActionId.clear();
    globalRoute.promptId = "global-routing";
    auto dryAlign = control("dry-align", "uiDryAlignMode", "ALIGN + DI", S::ControlRole::toggle);
    dryAlign.domain = S::StateDomain::musicalState;
    dryAlign.tooltip = "Include global and per-loader dry paths in alignment";
    auto alignAction = action("align-action", "LOADER AUTO ALIGN", "trigger-align");
    alignAction.parameterId = "align";
    alignAction.tooltip = "Calculate timing and polarity alignment for active IR loaders; this is not host compensation";
    auto mixMode = control("mix-mode", "mix_mode", "MIX MODE", S::ControlRole::choice);
    auto dry = control("dry-level", "dry_level", "DRY");
    dry.visibleWhen = { equal("mix_mode", 1.0) };
    auto limitMode = control("limit-mode", "lim_mode", "LIMIT MODE", S::ControlRole::choice);
    limitMode.choiceLabels = { "NONE", "WET", "GLOBAL" };
    auto limitQuality = control("limit-quality", "lim_quality", "LIMIT QUALITY", S::ControlRole::choice);
    limitQuality.choiceLabels = { "FAST", "CLEAN", "TRUE PEAK" };
    limitQuality.enabledWhen = { S::Condition { "lim_mode", S::Comparison::equal, 2.0 } };
    limitQuality.unavailableReason = "Wet always uses Fast; select Global for Clean or True Peak";
    auto threshold = control("limit-threshold", "lim_threshold", "THRESHOLD");
    threshold.enabledWhen = { S::Condition { "lim_mode", S::Comparison::greater, 0.0 } };
    threshold.unavailableReason = "Choose WET or GLOBAL limiter mode first";
    global.pages = {
        page(S::TaskId::core,
             { group("global-core", { control("match", "match", "MATCH", S::ControlRole::choice),
                                       control("trim", "trim", "TRIM", S::ControlRole::choice) }) }),
        page(S::TaskId::shape,
             { group("global-shape", { control("invert-polarity", "inv_pol", "INVERT POLARITY", S::ControlRole::choice),
                                        control("invert-stereo", "inv_str", "INVERT STEREO", S::ControlRole::choice) }) }),
        page(S::TaskId::control, {}, { alignAction, dryAlign }),
        page(S::TaskId::io,
             { group("global-io", { mixMode, dry, limitMode, limitQuality, threshold }) },
             { globalRoute, action("export-ir", "EXPORT IR", "export-ir") })
    };
    result.scopes.push_back(std::move(global));

    for (const char suffix : { 'a', 'b', 'c' })
    {
        const auto tag = std::string(1, static_cast<char>(std::toupper(suffix)));
        const auto s = [suffix](const char* root) { return scoped(root, suffix); };
        result.prompts.push_back(promptControls("filter-" + tag, "FILTER OPTIONS",
            L::makeFilterStageControls("filter-" + tag,
                { s("hp_on"), s("hp_freq"), s("hp_slope"), s("lp_on"),
                  s("lp_freq"), s("lp_slope"), s("tilt") })));
        auto inputMode = control("routing-input-" + tag, s("mode_in"),
                                 "INPUT MODE", S::ControlRole::choice);
        inputMode.choiceLabels = { "L+R", "M/S", "MID", "SIDE" };
        auto outputMode = control("routing-output-" + tag, s("mode_out"),
                                  "OUTPUT MODE", S::ControlRole::choice);
        outputMode.choiceLabels = inputMode.choiceLabels;
        auto sumBus = control("routing-sum-" + tag, s("sum_bus"),
                              "SUM BUS", S::ControlRole::choice);
        sumBus.choiceLabels = { "ST", "->M", "->S" };
        auto filterPosition = control("routing-filter-position-" + tag, s("filter_pos"),
                                      "F / T POSITION", S::ControlRole::choice);
        filterPosition.choiceLabels = { "POST/POST", "PRE/PRE", "PRE/POST", "POST/PRE" };
        result.prompts.push_back(promptControls("routing-" + tag, "ROUTING",
            { std::move(inputMode), std::move(outputMode), std::move(sumBus),
              std::move(filterPosition) }));
        result.inspectors.push_back(inspector("envelope-" + tag, "ENVELOPE",
            { control("env-atk-" + tag, s("env_atk"), "ATTACK"),
              control("env-rls-" + tag, s("env_rls"), "RELEASE") }));
        std::vector<S::SimpleControlSpec> expanderControls {
            L::makePrePostPositionControl("exp-position-" + tag, s("exp_order")),
            control("exp-ratio-" + tag, s("exp_ratio"), "RATIO"),
            control("exp-threshold-" + tag, s("exp_thresh"), "THRESHOLD"),
            control("exp-knee-" + tag, s("exp_knee"), "KNEE"),
            control("exp-attack-" + tag, s("exp_atk"), "ATTACK"),
            control("exp-release-" + tag, s("exp_rel"), "RELEASE")
        };
        auto expanderFilters = L::makeFilterStageControls("expander-filter-" + tag,
            { s("exp_sc_hp_on"), s("exp_sc_hp"), s("exp_sc_hp_slope"),
              s("exp_sc_lp_on"), s("exp_sc_lp"), s("exp_sc_lp_slope"), {} }, "SC ");
        expanderControls.insert(expanderControls.end(),
                                std::make_move_iterator(expanderFilters.begin()),
                                std::make_move_iterator(expanderFilters.end()));
        expanderControls.push_back(control("exp-sc-gain-" + tag, s("exp_sc_gain"), "SC GAIN"));
        result.inspectors.push_back(inspectorControls("expander-" + tag, "EXPANDER",
                                                     std::move(expanderControls)));
        result.inspectors.push_back(inspector("chaos-delay-" + tag, "CHAOS DELAY",
            { control("chaos-amount-" + tag, s("chaos_amt"), "AMOUNT"),
              control("chaos-speed-" + tag, s("chaos_spd"), "SPEED") }));
        result.inspectors.push_back(inspector("chaos-filter-" + tag, "CHAOS FILTER",
            { control("chaos-filter-amount-" + tag, s("chaos_amt_filter"), "AMOUNT"),
              control("chaos-filter-speed-" + tag, s("chaos_spd_filter"), "SPEED") }));
    }
    result.prompts.push_back(prompt("global-routing", "GLOBAL ROUTING", { "route" }));
    result.routing = { "route", { "A>B>C", "A|B|C", "A>B|C", "A|B>C", "(A|B)>C", "A>(B|C)" },
                       { "mode_in_a", "mode_out_a", "sum_bus_a", "filter_pos_a",
                         "mode_in_b", "mode_out_b", "sum_bus_b", "filter_pos_b",
                         "mode_in_c", "mode_out_c", "sum_bus_c", "filter_pos_c" },
                       "global-routing", "routing" };
    return result;
}
}

const L::LoaderPluginDefinition& definition()
{
    static const auto value = buildDefinition();
    return value;
}
}
