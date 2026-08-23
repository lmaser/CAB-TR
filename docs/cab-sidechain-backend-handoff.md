# CAB-TR Sidechain Backend Handoff

## Status

CAB-TR now advertises the shared global Sidechain capability to MACROS. The
plugin already owns an optional JUCE input bus named `Sidechain`, accepts mono
and stereo layouts, forwards the bus to `TRParameterModulationBridge`, and
publishes the shared telemetry states.

No new CAB parameters, UI controls, PDC or latency were introduced.

## Contract

- Global Sidechain sources are provided by `TR-Shared/Modulation`:
  `sidechain:env`, `sidechain:2` and `sidechain:3`.
- CAB destinations remain product-owned and are exposed as `loader:a:*`,
  `loader:b:*` and `loader:c:*`.
- Loader expander Sidechain filters remain internal loader processing and are
  unrelated to the global MACROS source.
- Source capability is advertised as supported because the real bus and DSP
  forwarding are present. Connected/silent/active state is runtime telemetry,
  not a separate UI parameter.

## Verification

`CabModulationSmokeProbe` covers:

- no-sidechain, mono and stereo layouts;
- disconnected, connected-silent and connected-active states;
- `sidechain:env`, `sidechain:2` and `sidechain:3` telemetry;
- routes to loader A, B and C;
- MACROS open/close state preservation;
- modulation state preset round-trip.
- latency remains unchanged when switching between no-bus, mono and stereo
  Sidechain layouts.

The Loader UI definition probe, pluginval strictness level 5 and the shared
limiter latency/ceiling probes also pass.

The editor render probe passes the current UI/UX semantic palette and layout
contract.
