#pragma once

#include <JuceHeader.h>
#include "ThreadedConvolver.h"
#include <array>
#include <atomic>
#include <vector>

class CABTRAudioProcessor : public juce::AudioProcessor,
                             private juce::Timer
{
public:
	CABTRAudioProcessor();
	~CABTRAudioProcessor() override;

	// ============================================================================
	//  Parameter IDs - IR Loader A
	// ============================================================================
	static constexpr const char* kParamEnableA      = "enable_a";
	static constexpr const char* kParamLoaderTypeA  = "loader_type_a";
	static constexpr const char* kParamFilePathA    = "file_path_a";
	static constexpr const char* kParamHpFreqA      = "hp_freq_a";
	static constexpr const char* kParamLpFreqA      = "lp_freq_a";
	static constexpr const char* kParamHpOnA        = "hp_on_a";
	static constexpr const char* kParamLpOnA        = "lp_on_a";
	static constexpr const char* kParamHpSlopeA     = "hp_slope_a";
	static constexpr const char* kParamLpSlopeA     = "lp_slope_a";
	static constexpr const char* kParamInA          = "in_a";
	static constexpr const char* kParamOutA         = "out_a";
	static constexpr const char* kParamTiltA        = "tilt_a";
	static constexpr const char* kParamStartA       = "start_a";
	static constexpr const char* kParamEndA         = "end_a";
	static constexpr const char* kParamSizeA        = "size_a";
	static constexpr const char* kParamOffsetA       = "offset_a";
	static constexpr const char* kParamPanA         = "pan_a";
	static constexpr const char* kParamFredA        = "fred_a";
	static constexpr const char* kParamPosA         = "pos_a";
	static constexpr const char* kParamVariationA   = "variation_a";
	static constexpr const char* kParamResoA        = "reso_a";
	static constexpr const char* kParamInvA         = "inv_a";
	static constexpr const char* kParamNormA        = "norm_a";
	static constexpr const char* kParamEnvA         = "env_a";
	static constexpr const char* kParamEnvAtkA      = "env_atk_a";
	static constexpr const char* kParamEnvRlsA      = "env_rls_a";
	static constexpr const char* kParamRvsA         = "rvs_a";
	static constexpr const char* kParamExpA         = "exp_a";
	static constexpr const char* kParamExpOrderA    = "exp_order_a";   // 0=PRE, 1=POST
	static constexpr const char* kParamExpRatioA    = "exp_ratio_a";
	static constexpr const char* kParamExpThreshA   = "exp_thresh_a";
	static constexpr const char* kParamExpKneeA     = "exp_knee_a";
	static constexpr const char* kParamExpAtkA      = "exp_atk_a";
	static constexpr const char* kParamExpRelA      = "exp_rel_a";
	static constexpr const char* kParamExpScHpA     = "exp_sc_hp_a";
	static constexpr const char* kParamExpScLpA     = "exp_sc_lp_a";
	static constexpr const char* kParamExpScHpOnA   = "exp_sc_hp_on_a";
	static constexpr const char* kParamExpScLpOnA   = "exp_sc_lp_on_a";
	static constexpr const char* kParamExpScHpSlopeA = "exp_sc_hp_slope_a";
	static constexpr const char* kParamExpScLpSlopeA = "exp_sc_lp_slope_a";
	static constexpr const char* kParamExpScGainA   = "exp_sc_gain_a";
	static constexpr const char* kParamChaosA       = "chaos_a";
	static constexpr const char* kParamChaosFilterA    = "chaos_filter_a";
	static constexpr const char* kParamChaosAmtA       = "chaos_amt_a";
	static constexpr const char* kParamChaosSpdA       = "chaos_spd_a";
	static constexpr const char* kParamChaosAmtFilterA = "chaos_amt_filter_a";
	static constexpr const char* kParamChaosSpdFilterA = "chaos_spd_filter_a";
	static constexpr const char* kParamModeInA      = "mode_in_a";  // 0=L+R, 1=M/S, 2=MID, 3=SIDE
	static constexpr const char* kParamModeOutA     = "mode_out_a"; // 0=L+R, 1=M/S, 2=MID, 3=SIDE
	static constexpr const char* kParamSumBusA      = "sum_bus_a"; // 0=ST, 1=->M, 2=->S
	static constexpr const char* kParamFilterPosA   = "filter_pos_a"; // 0=F-post T-post, 1=F-pre T-pre, 2=F-pre T-post, 3=F-post T-pre
	static constexpr const char* kParamMixA         = "mix_a";     // Per-loader dry/wet

	// ============================================================================
	//  Parameter IDs - IR Loader B
	// ============================================================================
	static constexpr const char* kParamEnableB      = "enable_b";
	static constexpr const char* kParamLoaderTypeB  = "loader_type_b";
	static constexpr const char* kParamFilePathB    = "file_path_b";
	static constexpr const char* kParamHpFreqB      = "hp_freq_b";
	static constexpr const char* kParamLpFreqB      = "lp_freq_b";
	static constexpr const char* kParamHpOnB        = "hp_on_b";
	static constexpr const char* kParamLpOnB        = "lp_on_b";
	static constexpr const char* kParamHpSlopeB     = "hp_slope_b";
	static constexpr const char* kParamLpSlopeB     = "lp_slope_b";
	static constexpr const char* kParamInB          = "in_b";
	static constexpr const char* kParamOutB         = "out_b";
	static constexpr const char* kParamTiltB        = "tilt_b";
	static constexpr const char* kParamStartB       = "start_b";
	static constexpr const char* kParamEndB         = "end_b";
	static constexpr const char* kParamSizeB        = "size_b";
	static constexpr const char* kParamOffsetB       = "offset_b";
	static constexpr const char* kParamPanB         = "pan_b";
	static constexpr const char* kParamFredB        = "fred_b";
	static constexpr const char* kParamPosB         = "pos_b";
	static constexpr const char* kParamVariationB   = "variation_b";
	static constexpr const char* kParamResoB        = "reso_b";
	static constexpr const char* kParamInvB         = "inv_b";
	static constexpr const char* kParamNormB        = "norm_b";
	static constexpr const char* kParamEnvB         = "env_b";
	static constexpr const char* kParamEnvAtkB      = "env_atk_b";
	static constexpr const char* kParamEnvRlsB      = "env_rls_b";
	static constexpr const char* kParamRvsB         = "rvs_b";
	static constexpr const char* kParamExpB         = "exp_b";
	static constexpr const char* kParamExpOrderB    = "exp_order_b";
	static constexpr const char* kParamExpRatioB    = "exp_ratio_b";
	static constexpr const char* kParamExpThreshB   = "exp_thresh_b";
	static constexpr const char* kParamExpKneeB     = "exp_knee_b";
	static constexpr const char* kParamExpAtkB      = "exp_atk_b";
	static constexpr const char* kParamExpRelB      = "exp_rel_b";
	static constexpr const char* kParamExpScHpB     = "exp_sc_hp_b";
	static constexpr const char* kParamExpScLpB     = "exp_sc_lp_b";
	static constexpr const char* kParamExpScHpOnB   = "exp_sc_hp_on_b";
	static constexpr const char* kParamExpScLpOnB   = "exp_sc_lp_on_b";
	static constexpr const char* kParamExpScHpSlopeB = "exp_sc_hp_slope_b";
	static constexpr const char* kParamExpScLpSlopeB = "exp_sc_lp_slope_b";
	static constexpr const char* kParamExpScGainB   = "exp_sc_gain_b";
	static constexpr const char* kParamChaosB       = "chaos_b";
	static constexpr const char* kParamChaosFilterB    = "chaos_filter_b";
	static constexpr const char* kParamChaosAmtB       = "chaos_amt_b";
	static constexpr const char* kParamChaosSpdB       = "chaos_spd_b";
	static constexpr const char* kParamChaosAmtFilterB = "chaos_amt_filter_b";
	static constexpr const char* kParamChaosSpdFilterB = "chaos_spd_filter_b";
	static constexpr const char* kParamModeInB      = "mode_in_b";  // 0=L+R, 1=M/S, 2=MID, 3=SIDE
	static constexpr const char* kParamModeOutB     = "mode_out_b"; // 0=L+R, 1=M/S, 2=MID, 3=SIDE
	static constexpr const char* kParamSumBusB      = "sum_bus_b"; // 0=ST, 1=->M, 2=->S
	static constexpr const char* kParamFilterPosB   = "filter_pos_b";
	static constexpr const char* kParamMixB         = "mix_b";     // Per-loader dry/wet

	// ============================================================================
	//  Parameter IDs - IR Loader C
	// ============================================================================
	static constexpr const char* kParamEnableC      = "enable_c";
	static constexpr const char* kParamLoaderTypeC  = "loader_type_c";
	static constexpr const char* kParamFilePathC    = "file_path_c";
	static constexpr const char* kParamHpFreqC      = "hp_freq_c";
	static constexpr const char* kParamLpFreqC      = "lp_freq_c";
	static constexpr const char* kParamHpOnC        = "hp_on_c";
	static constexpr const char* kParamLpOnC        = "lp_on_c";
	static constexpr const char* kParamHpSlopeC     = "hp_slope_c";
	static constexpr const char* kParamLpSlopeC     = "lp_slope_c";
	static constexpr const char* kParamInC          = "in_c";
	static constexpr const char* kParamOutC         = "out_c";
	static constexpr const char* kParamTiltC        = "tilt_c";
	static constexpr const char* kParamStartC       = "start_c";
	static constexpr const char* kParamEndC         = "end_c";
	static constexpr const char* kParamSizeC        = "size_c";
	static constexpr const char* kParamOffsetC       = "offset_c";
	static constexpr const char* kParamPanC         = "pan_c";
	static constexpr const char* kParamFredC        = "fred_c";
	static constexpr const char* kParamPosC         = "pos_c";
	static constexpr const char* kParamVariationC   = "variation_c";
	static constexpr const char* kParamResoC        = "reso_c";
	static constexpr const char* kParamInvC         = "inv_c";
	static constexpr const char* kParamNormC        = "norm_c";
	static constexpr const char* kParamEnvC         = "env_c";
	static constexpr const char* kParamEnvAtkC      = "env_atk_c";
	static constexpr const char* kParamEnvRlsC      = "env_rls_c";
	static constexpr const char* kParamRvsC         = "rvs_c";
	static constexpr const char* kParamExpC         = "exp_c";
	static constexpr const char* kParamExpOrderC    = "exp_order_c";
	static constexpr const char* kParamExpRatioC    = "exp_ratio_c";
	static constexpr const char* kParamExpThreshC   = "exp_thresh_c";
	static constexpr const char* kParamExpKneeC     = "exp_knee_c";
	static constexpr const char* kParamExpAtkC      = "exp_atk_c";
	static constexpr const char* kParamExpRelC      = "exp_rel_c";
	static constexpr const char* kParamExpScHpC     = "exp_sc_hp_c";
	static constexpr const char* kParamExpScLpC     = "exp_sc_lp_c";
	static constexpr const char* kParamExpScHpOnC   = "exp_sc_hp_on_c";
	static constexpr const char* kParamExpScLpOnC   = "exp_sc_lp_on_c";
	static constexpr const char* kParamExpScHpSlopeC = "exp_sc_hp_slope_c";
	static constexpr const char* kParamExpScLpSlopeC = "exp_sc_lp_slope_c";
	static constexpr const char* kParamExpScGainC   = "exp_sc_gain_c";
	static constexpr const char* kParamChaosC       = "chaos_c";
	static constexpr const char* kParamChaosFilterC    = "chaos_filter_c";
	static constexpr const char* kParamChaosAmtC       = "chaos_amt_c";
	static constexpr const char* kParamChaosSpdC       = "chaos_spd_c";
	static constexpr const char* kParamChaosAmtFilterC = "chaos_amt_filter_c";
	static constexpr const char* kParamChaosSpdFilterC = "chaos_spd_filter_c";
	static constexpr const char* kParamModeInC      = "mode_in_c";
	static constexpr const char* kParamModeOutC     = "mode_out_c";
	static constexpr const char* kParamSumBusC      = "sum_bus_c"; // 0=ST, 1=->M, 2=->S
	static constexpr const char* kParamFilterPosC   = "filter_pos_c";
	static constexpr const char* kParamMixC         = "mix_c";

	static constexpr int kLoaderTypeClean = 0;
	static constexpr int kLoaderTypeIr = 1;
	static constexpr int kLoaderTypeDefault = kLoaderTypeIr;

	// ============================================================================
	//  Global Parameters
	// ============================================================================
	static constexpr const char* kParamInput        = "input";
	static constexpr const char* kParamOutput       = "output";
	static constexpr const char* kParamRoute        = "route";     // 0=A->B->C, 1=A|B|C, 2=A->B|C, 3=A|B->C, 4=(A|B)->C, 5=A->(B|C)
	static constexpr const char* kParamAlign        = "align";     // Auto phase alignment
	static constexpr const char* kParamMix          = "mix";       // Global dry/wet mix
	static constexpr const char* kParamMixMode      = "mix_mode";  // 0=INSERT, 1=SEND
	static constexpr const char* kParamDryLevel     = "dry_level"; // SEND mode dry level
	static constexpr const char* kParamWetLevel     = "wet_level"; // SEND mode wet level
	static constexpr const char* kParamMatch        = "match";
	static constexpr const char* kParamTrim         = "trim";     // Tilt EQ profile (0=None..5=Bright+)

	// Limiter
	static constexpr const char* kParamLimThreshold = "lim_threshold";
	static constexpr const char* kParamLimMode      = "lim_mode";

	// Invert Polarity / Invert Stereo
	static constexpr const char* kParamInvPol       = "inv_pol";
	static constexpr const char* kParamInvStr       = "inv_str";

	// ============================================================================
	//  UI State Parameters (hidden from DAW automation)
	// ============================================================================
	static constexpr const char* kParamUiWidth      = "ui_width";
	static constexpr const char* kParamUiHeight     = "ui_height";
	static constexpr const char* kParamUiPalette    = "ui_palette";
	static constexpr const char* kParamUiFxTail     = "ui_fx_tail";
	static constexpr const char* kParamUiIoFx       = "ui_io_fx";
	static constexpr const char* kParamUiColor0     = "ui_color0";
	static constexpr const char* kParamUiColor1     = "ui_color1";
	static constexpr const char* kParamUiColor2     = "ui_color2";
	static constexpr const char* kParamUiColor3     = "ui_color3";

	// ============================================================================
	//  UI State Keys (non-automatable, stored in APVTS tree)
	// ============================================================================
	struct UiStateKeys
	{
		static constexpr const char* ioExpandedA = "uiIoExpandedA";
		static constexpr const char* ioExpandedB = "uiIoExpandedB";
		static constexpr const char* ioExpandedC = "uiIoExpandedC";
		static constexpr const char* firstVisibleLoader = "uiFirstVisibleLoader";
		static constexpr const char* dryAlignMode = "uiDryAlignMode";
	};

	void  setUiIoExpanded (int loaderIndex, bool expanded);
	bool  getUiIoExpanded (int loaderIndex) const noexcept;
	void  setUiFirstVisibleLoaderIndex (int loaderIndex);
	int   getUiFirstVisibleLoaderIndex() const noexcept;
	void  setDryAlignModeEnabled (bool enabled);
	bool  isDryAlignModeEnabled() const noexcept;

	// ============================================================================
	//  Parameter Ranges & Defaults - Filters
	// ============================================================================
	static constexpr float kFilterFreqMin           = 20.0f;
	static constexpr float kFilterFreqMax           = 20000.0f;
	static constexpr float kFilterHpFreqDefault     = 80.0f;
	static constexpr float kFilterLpFreqDefault     = 12000.0f;
	static constexpr int   kFilterSlopeMin          = 0;       // 6 dB/oct
	static constexpr int   kFilterSlopeMax          = 2;       // 24 dB/oct
	static constexpr int   kFilterSlopeDefault      = 1;       // 12 dB/oct

	// Butterworth Q constants for 24 dB/oct (4th-order cascaded pair)
	static constexpr float kBW4_Q1 = 0.54119610f;   // 1/(2cos(3pi/8))
	static constexpr float kBW4_Q2 = 1.30656296f;   // 1/(2cos(pi/8))

	// Shared DSP constants
	static constexpr float kSqrt2Over2   = 0.707106781f;  // sqrt(2)/2  - Butterworth Q, M/S scaling, -3 dB
	static constexpr float kSqrt2        = 1.41421356f;   // sqrt(2)    - MID impulse compensation
	static constexpr float kTwoPi        = 6.2831853f;     // 2pi
	static constexpr float kDistDecay    = 2.0794f;        // DIST exponential rolloff rate
	static constexpr float kGainFloorDb  = -144.0f;        // Fader floor displayed as -INF
	static constexpr float kGainMaxDb    =   24.0f;
	static constexpr float kGainDefaultDb =   0.0f;
	static constexpr float kGainSkew     = 4.4965561056f;  // Places 0 dB exactly at the centre of -144..+24

	// Limiter ranges
	static constexpr float kLimThresholdMin     = -36.0f;
	static constexpr float kLimThresholdMax     =   0.0f;
	static constexpr float kLimThresholdDefault =   0.0f;
	static constexpr int   kLimModeDefault      = 0;

	// Invert Polarity / Invert Stereo defaults
	static constexpr int   kInvPolDefault       = 0;   // 0=NONE  1=WET  2=GLOBAL
	static constexpr int   kInvStrDefault       = 0;   // 0=NONE  1=WET  2=GLOBAL

	// MATCH tilt target slopes (dB/oct): None, White, Pink, Brown, Bright, Bright+
	static constexpr float kTargetSlopes[] = { 0.0f, 0.0f, -3.0f, -6.0f, 3.0f, 6.0f };
	static constexpr int   kNumTargetSlopes = 6;

	// NORM peak-target levels: Off, 0 dB, -3 dB, -6 dB, -12 dB, -18 dB
	static constexpr float kNormTargets[] = { 1.0f, 1.0f, 0.70795f, 0.50119f, 0.25119f, 0.12589f };
	static constexpr int   kNumNormTargets = 6;
	static constexpr float kMaxNormBoost   = 7.94328f; // +18 dB

	// ============================================================================
	//  Parameter Ranges & Defaults - IR Controls
	// ============================================================================
	static constexpr float kInMin                   = kGainFloorDb;
	static constexpr float kInMax                   = kGainMaxDb;
	static constexpr float kInDefault               = kGainDefaultDb;

	static constexpr float kOutMin                  = kGainFloorDb;
	static constexpr float kOutMax                  = kGainMaxDb;
	static constexpr float kOutDefault              = kGainDefaultDb;

	static constexpr float kTiltMin                 = -6.0f;
	static constexpr float kTiltMax                 = 6.0f;
	static constexpr float kTiltDefault             = 0.0f;

	static constexpr float kStartMin                = 0.0f;
	static constexpr float kStartMax                = 10000.0f; // 10 seconds max IR
	static constexpr float kStartDefault            = 0.0f;

	static constexpr float kEndMin                  = 0.0f;
	static constexpr float kEndMax                  = 10000.0f;
	static constexpr float kEndDefault              = 100.0f;

	static constexpr float kEnvTimeMin              = 0.0f;
	static constexpr float kEnvTimeMax              = 5000.0f;
	static constexpr float kEnvTimeDefault          = 0.0f;

	static constexpr float kSizeMin                 = 0.25f;      // 25%
	static constexpr float kSizeMax                 = 4.0f;       // 400%
	static constexpr float kSizeDefault             = 1.0f;       // 100%

	static constexpr float kOffsetMin                = 0.0f;
	static constexpr float kOffsetMax                = 1000.0f;    // ms
	static constexpr float kOffsetDefault            = 0.0f;

	static constexpr float kPanMin                  = 0.0f;       // 0% = full left
	static constexpr float kPanMax                  = 1.0f;       // 100% = full right
	static constexpr float kPanDefault              = 0.5f;       // 50% = center

	static constexpr float kChaosAmtMin              = 0.0f;
	static constexpr float kChaosAmtMax              = 100.0f;
	static constexpr float kChaosAmtDefault          = 50.0f;
	static constexpr float kChaosSpdMin              = 0.01f;      // Hz
	static constexpr float kChaosSpdMax              = 100.0f;     // Hz
	static constexpr float kChaosSpdDefault          = 5.0f;       // Hz
	static constexpr float kChaosDriftAmp            = 0.3f;

	// Expander / Noise Gate
	static constexpr float kExpRatioMin              = 0.1f;   // visible 1:0.1 .. 1:10, centred at 1
	static constexpr float kExpRatioMax              = 10.0f;
	static constexpr float kExpRatioDefault          = 1.0f;
	static constexpr float kExpThreshMin             = kGainFloorDb; // dB, displayed as -INF
	static constexpr float kExpThreshMax             = 24.0f;   // dB
	static constexpr float kExpThreshDefault         = 0.0f;   // 0 dB = off
	static constexpr float kExpKneeMin               = 0.0f;   // dB, 0 = hard knee
	static constexpr float kExpKneeMax               = 12.0f;  // dB
	static constexpr float kExpKneeDefault           = 0.0f;
	static constexpr float kExpAtkMin                = 0.0f;   // ms
	static constexpr float kExpAtkMax                = 100.0f; // ms
	static constexpr float kExpAtkDefault            = 0.1f;   // ms
	static constexpr float kExpRelMin                = 5.0f;   // ms
	static constexpr float kExpRelMax                = 2000.0f;// ms
	static constexpr float kExpRelDefault            = 50.0f;  // ms
	static constexpr float kExpScFreqMin             = kFilterFreqMin;
	static constexpr float kExpScFreqMax             = kFilterFreqMax;
	static constexpr float kExpScHpDefault           = kFilterFreqMin;
	static constexpr float kExpScLpDefault           = kFilterFreqMax;
	static constexpr bool  kExpScHpOnDefault         = true;
	static constexpr bool  kExpScLpOnDefault         = true;
	static constexpr int   kExpScHpSlopeDefault      = kFilterSlopeDefault;
	static constexpr int   kExpScLpSlopeDefault      = kFilterSlopeDefault;
	static constexpr float kExpScGainMin             = kGainFloorDb;
	static constexpr float kExpScGainMax             = kGainMaxDb;
	static constexpr float kExpScGainDefault         = kGainDefaultDb;

	static constexpr float kFredMin                 = 0.0f;
	static constexpr float kFredMax                 = 1.0f;
	static constexpr float kFredDefault             = 0.0f;       // 0% = no Fredman effect

	static constexpr float kGlobalMixMin            = 0.0f;
	static constexpr float kGlobalMixMax            = 1.0f;
	static constexpr float kGlobalMixDefault        = 1.0f;       // 100% wet by default

	static constexpr int   kMixModeDefault  = 0;   // 0=INSERT, 1=SEND
	static constexpr float kDryLevelDefault = 0.0f;
	static constexpr float kWetLevelDefault = 1.0f;

	static constexpr float kPosMin                  = 0.0f;       // 0% = no effect
	static constexpr float kPosMax                  = 1.0f;       // 100% = full Friedman simulation
	static constexpr float kPosDefault              = 0.0f;

	static constexpr float kVariationMin            = 0.0f;
	static constexpr float kVariationMax            = 1.0f;
	static constexpr float kVariationDefault        = 0.0f;

	static constexpr float kResoMin                  = 0.0f;       // 0%
	static constexpr float kResoMax                  = 2.0f;       // 200%
	static constexpr float kResoDefault              = 1.0f;       // 100% = original IR

	// ============================================================================
	//  Parameter Ranges & Defaults - Global
	// ============================================================================
	static constexpr float kInputMin                = kGainFloorDb;
	static constexpr float kInputMax                = kGainMaxDb;
	static constexpr float kInputDefault            = kGainDefaultDb;

	static constexpr float kOutputMin               = kGainFloorDb;
	static constexpr float kOutputMax               = kGainMaxDb;
	static constexpr float kOutputDefault           = kGainDefaultDb;

	static constexpr int   kModeMin                 = 0;
	static constexpr int   kModeMax                 = 3;          // L+R, M/S, MID, SIDE
	static constexpr int   kModeDefault             = 0;          // L+R

	static constexpr int   kSumBusMax               = 2;          // 0=ST, 1=->M, 2=->S
	static constexpr int   kSumBusDefault           = 0;          // ST (unchanged)
	static constexpr int   kFilterPosDefault        = 0;          // 0=F-post T-post (current CAB behavior)

	static constexpr int   kRouteMin                = 0;
	static constexpr int   kRouteMax                = 5;          // 0=A->B->C, 1=A|B|C, 2=A->B|C, 3=A|B->C, 4=(A|B)->C, 5=A->(B|C)
	static constexpr int   kRouteDefault            = 1;          // Parallel by default
	static constexpr int   kMatchDefault            = 0;
	static constexpr int   kTrimDefault             = 0;          // None (no tilt)

	// ============================================================================
	//  AudioProcessor overrides
	// ============================================================================
	void prepareToPlay (double sampleRate, int samplesPerBlock) override;
	void releaseResources() override;

#if ! JucePlugin_PreferredChannelConfigurations
	bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
#endif

	void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

	juce::AudioProcessorEditor* createEditor() override;
	bool hasEditor() const override;

	const juce::String getName() const override;

	bool acceptsMidi() const override;
	bool producesMidi() const override;
	bool isMidiEffect() const override;
	double getTailLengthSeconds() const override;

	int getNumPrograms() override;
	int getCurrentProgram() override;
	void setCurrentProgram (int index) override;
	const juce::String getProgramName (int index) override;
	void changeProgramName (int index, const juce::String& newName) override;

	void getStateInformation (juce::MemoryBlock& destData) override;
	void setStateInformation (const void* data, int sizeInBytes) override;

	// ============================================================================
	//  Public API - Parameter access
	// ============================================================================
	juce::AudioProcessorValueTreeState& getValueTreeState() { return parameters; }

	// ============================================================================
	//  UI State Accessors
	// ============================================================================
	int getUiEditorWidth() const
	{
		if (auto* p = parameters.getRawParameterValue (kParamUiWidth))
			return juce::jlimit (360, 1080, static_cast<int> (*p));
		return 360;
	}

	int getUiEditorHeight() const
	{
		return 752;
	}

	void setUiEditorSize (int w, int h)
	{
		const int safeW = juce::jlimit (360, 1080, w);
		const int safeH = 752;
		if (auto* pw = parameters.getParameter (kParamUiWidth))
			pw->setValueNotifyingHost (pw->convertTo0to1 (static_cast<float> (safeW)));
		if (auto* ph = parameters.getParameter (kParamUiHeight))
			ph->setValueNotifyingHost (ph->convertTo0to1 (static_cast<float> (safeH)));
		juce::ignoreUnused (h);
	}

	bool getUiUseCustomPalette() const
	{
		if (auto* p = parameters.getRawParameterValue (kParamUiPalette))
			return static_cast<int> (*p) != 0;
		return false;
	}

	void setUiUseCustomPalette (bool useCustom)
	{
		if (auto* p = parameters.getParameter (kParamUiPalette))
			p->setValueNotifyingHost (useCustom ? 1.0f : 0.0f);
	}

	bool getUiFxTailEnabled() const
	{
		if (auto* p = parameters.getRawParameterValue (kParamUiFxTail))
			return static_cast<bool> (*p);
		return false;
	}

	void setUiFxTailEnabled (bool enabled)
	{
		if (auto* p = parameters.getParameter (kParamUiFxTail))
			p->setValueNotifyingHost (enabled ? 1.0f : 0.0f);
	}

	bool getUiIoFxEnabled() const
	{
		if (auto* p = parameters.getRawParameterValue (kParamUiIoFx))
			return static_cast<bool> (*p);
		return true;
	}

	void setUiIoFxEnabled (bool enabled)
	{
		if (auto* p = parameters.getParameter (kParamUiIoFx))
			p->setValueNotifyingHost (enabled ? 1.0f : 0.0f);
	}

	juce::Colour getUiCustomPaletteColour (int index) const
	{
		static constexpr juce::uint32 fallback[] = { 0x00FF00u, 0x000000u, 0x0000FFu, 0xFF0000u };
		const char* ids[] = { kParamUiColor0, kParamUiColor1, kParamUiColor2, kParamUiColor3 };
		if (index < 0 || index >= 4)
			return juce::Colours::green;

		if (auto* p = parameters.getRawParameterValue (ids[index]))
		{
			const auto rgb = static_cast<juce::uint32> (*p);
			return juce::Colour (0xFF000000 | rgb);
		}
		return juce::Colour (0xFF000000 | fallback[index]);
	}

	void setUiCustomPaletteColour (int index, juce::Colour colour)
	{
		const char* ids[] = { kParamUiColor0, kParamUiColor1, kParamUiColor2, kParamUiColor3 };
		if (index < 0 || index >= 4)
			return;

		if (auto* p = parameters.getParameter (ids[index]))
		{
			const auto rgb = colour.getARGB() & 0x00FFFFFF;
			const float normalized = static_cast<float> (rgb) / static_cast<float> (0xFFFFFF);
			p->setValueNotifyingHost (normalized);
		}
	}

	float getLoaderInputMeterPeak (int loaderIndex) const noexcept
	{
		return (loaderIndex >= 0 && loaderIndex < 3) ? loaderInputMeterPeak_[loaderIndex].load (std::memory_order_relaxed) : 0.0f;
	}

	float getLoaderOutputMeterPeak (int loaderIndex) const noexcept
	{
		return (loaderIndex >= 0 && loaderIndex < 3) ? loaderOutputMeterPeak_[loaderIndex].load (std::memory_order_relaxed) : 0.0f;
	}

	float getGlobalInputMeterPeak() const noexcept  { return globalInputMeterPeak_.load (std::memory_order_relaxed); }
	float getGlobalOutputMeterPeak() const noexcept { return globalOutputMeterPeak_.load (std::memory_order_relaxed); }

	// ============================================================================
	//  DSP State - IR Convolution (public for editor access)
	// ============================================================================
	struct IRLoaderState
	{
		juce::AudioBuffer<float> impulseResponse;
		juce::AudioBuffer<float> alignmentImpulseResponse;
		StereoThreadedConvolver convolution;
		std::atomic<bool> needsUpdate { false };
		juce::String currentFilePath;
		double irSampleRate = 44100.0;  // Sample rate of stored impulseResponse buffer
		
		// Filter states (6/12/24 dB/oct slope-selectable)
		juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, 
		                                juce::dsp::IIR::Coefficients<float>> hpFilter;
		juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, 
		                                juce::dsp::IIR::Coefficients<float>> hpFilter2;  // 2nd stage for 24dB/oct
		juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, 
		                                juce::dsp::IIR::Coefficients<float>> lpFilter;
		juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, 
		                                juce::dsp::IIR::Coefficients<float>> lpFilter2;  // 2nd stage for 24dB/oct
		juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, 
		                                juce::dsp::IIR::Coefficients<float>> posFilter;
		
		// Offset line for phase alignment (max 1 second)
		juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> delayLine { 192000 };
		juce::SmoothedValue<float> smoothedDelay { 0.0f }; // Offset smoothing for click-free glide
		juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> dryDelayLine { 192000 };
		juce::SmoothedValue<float> smoothedDryDelay { 0.0f };
		
		// Cache last parameter values to detect changes and reload IR
		std::atomic<float> lastSize { 1.0f };
		std::atomic<bool> lastInv { false };
		std::atomic<bool> lastNorm { false };
		std::atomic<bool> lastEnv { false };
		std::atomic<bool> lastRvs { false };
		std::atomic<float> lastStart { 0.0f };
		std::atomic<float> lastEnd { kEndDefault };
		std::atomic<float> lastEnvAtk { 0.0f };
		std::atomic<float> lastEnvRls { 0.0f };
		std::atomic<float> lastReso { 1.0f };

		float pendingSize { 1.0f };
		bool pendingInv { false };
		bool pendingNorm { false };
		bool pendingEnv { false };
		bool pendingRvs { false };
		float pendingStart { 0.0f };
		float pendingEnd { kEndDefault };
		float pendingEnvAtk { 0.0f };
		float pendingEnvRls { 0.0f };
		float pendingReso { 1.0f };
		
		// Rate-limiting: minimum interval between reloads to avoid overload during slider drag
		juce::int64 lastReloadTime { 0 };
		juce::int64 lastChangeTime { 0 };
		
		// EMA-smoothed filter frequencies (per-sample smoothing, coeff update every 8 samples)
		float smoothedHpFreq = 80.0f;
		float smoothedLpFreq = 12000.0f;
		float smoothedPosFreq = -1.0f;
		float lastHpFreq = -1.0f;
		float lastLpFreq = -1.0f;
		int lastHpSlope = -1;
		int lastLpSlope = -1;
		float lastPosFreq = -1.0f;
		int filterCoeffCountdown = 0;
		static constexpr int kFilterCoeffUpdateInterval = 8;
		float lastPan = -1.0f;
		float lastPanLeft = 1.0f;
		float lastPanRight = 1.0f;
		float lastInGain = 1.0f;
		float lastOutGain = 1.0f;
		float lastMix = 1.0f;
		float lastPosGain = 1.0f;
		float distanceWet = 0.0f;
		juce::AudioBuffer<float> distanceDryBuffer;
		
		// FRED (Fredman miking) state: circular offset buffer for off-axis simulation
		// 7 samples = ~0.15ms @ 48kHz ~= 5cm path difference (realistic Fredman setup)
		// First comb null at ~6.8kHz - musically useful tonal shaping
		static constexpr int kFredDelaySamples = 7;
		float fredDelayBuffer[2][kFredDelaySamples] = {};
		int fredDelayIndex = 0;
		float lastFred = 0.0f;

		// CHAOS micro-delay line (reused by smooth S&H + Drift engine)
		static constexpr int kChaosDelayMaxSamples = 1024;
		float chaosDelayBuffer[2][kChaosDelayMaxSamples] = {};
		int chaosDelayWritePos = 0;
		float chaosDelaySmoothedSamples[2] = {};
		bool chaosDelaySmoothReady[2] = {};
		float chaosLoaderAmtSmoothed = 0.0f;
		float chaosLoaderSpdSmoothed = 0.0f;
		bool chaosLoaderParamSmoothReady = false;
		float chaosFilterAmtSmoothed = 0.0f;
		float chaosFilterSpdSmoothed = 0.0f;
		bool chaosFilterParamSmoothReady = false;

		// CHS D smooth S&H + Drift: offset (per-channel for stereo)
		float chaosDPrev[2]         = {};
		float chaosDCurr[2]         = {};
		float chaosDNext[2]         = {};
		float chaosDPhase[2]        = {};
		float chaosDDriftPhase[2]   = {};
		float chaosDDriftFreqHz[2]  = {};
		float chaosDOut[2]          = {};
		juce::Random chaosDRng[2];

		// CHS D smooth S&H + Drift: gain (per-channel, decorrelated)
		float chaosGPrev[2]         = {};
		float chaosGCurr[2]         = {};
		float chaosGNext[2]         = {};
		float chaosGPhase[2]        = {};
		float chaosGDriftPhase[2]   = {};
		float chaosGDriftFreqHz[2]  = {};
		float chaosGOut[2]          = {};
		juce::Random chaosGRng[2];

		// CHS F smooth S&H + Drift: filter (mono S&H + quadrature drift)
		float chaosFPrev            = 0.0f;
		float chaosFCurr            = 0.0f;
		float chaosFNext            = 0.0f;
		float chaosFPhase           = 0.0f;
		float chaosFDriftPhase      = 0.0f;
		float chaosFDriftFreqHz     = 0.0f;
		float chaosFOut[2]          = {};
		juce::Random chaosFRng;

		struct VariationLaneState
		{
			float prev = 0.0f;
			float curr = 0.0f;
			float next = 0.0f;
			float phase = 0.0f;
			float driftPhase = 0.0f;
			float driftFreqHz = 0.0f;
			float out = 0.0f;
			juce::Random rng;
		};

		float variationAmtSmoothed = 0.0f;
		bool variationParamSmoothReady = false;
		VariationLaneState variationAir;
		VariationLaneState variationSize;
		VariationLaneState variationAngle;
		VariationLaneState variationDistance;
		VariationLaneState variationAirFast;
		VariationLaneState variationSizeFast;
		VariationLaneState variationAngleFast;
		VariationLaneState variationDistanceFast;
		float variationSizeAllpassState[2] = {};
		float variationSizeCoeffSmoothed = 0.0f;
		float variationSizeWetSmoothed = 0.0f;
		float variationSizeOffsetSmoothed = 0.0f;
		float variationAngleOffsetSmoothed = 0.0f;
		float variationDistanceOffsetSmoothed = 0.0f;

		// Spectral profile of this IR, measured once when the IR is loaded.
		std::atomic<float> irSlopeDbPerOct { 0.0f };
		std::atomic<float> irLowResidualDb { 0.0f };
		std::atomic<float> irHighResidualDb { 0.0f };
		std::atomic<float> irBellFreqHz { 1000.0f };
		std::atomic<float> irBellGainDb { 0.0f };
		std::atomic<float> irBellQ { 1.0f };
		std::atomic<float> irBell2FreqHz { 2200.0f };
		std::atomic<float> irBell2GainDb { 0.0f };
		std::atomic<float> irBell2Q { 0.7f };
		std::atomic<float> irDryAnchorSamples { 0.0f };

		// Per-loader tilt EQ state (1st-order shelf, pivot 1kHz)
		float tiltB0 = 1.0f, tiltB1 = 0.0f, tiltA1 = 0.0f;
		float tiltTargetB0 = 1.0f, tiltTargetB1 = 0.0f, tiltTargetA1 = 0.0f;
		float tiltState[2] = { 0.0f, 0.0f };
		float lastTiltDb = 0.0f;
		float expLinkedEnv = 0.0f;

		struct ExpSidechainBiquadState
		{
			float z1[2] = {};
			float z2[2] = {};

			void reset() noexcept
			{
				z1[0] = z1[1] = 0.0f;
				z2[0] = z2[1] = 0.0f;
			}
		};

		ExpSidechainBiquadState expScHpState;
		ExpSidechainBiquadState expScHpState2;
		ExpSidechainBiquadState expScLpState;
		ExpSidechainBiquadState expScLpState2;
		float expScLastGain = 1.0f;
		
		// Delete copy operations (contains atomic)
		IRLoaderState() = default;
		IRLoaderState (const IRLoaderState&) = delete;
		IRLoaderState& operator= (const IRLoaderState&) = delete;
		IRLoaderState (IRLoaderState&&) = default;
		IRLoaderState& operator= (IRLoaderState&&) = default;
	};

	IRLoaderState stateA;
	IRLoaderState stateB;
	IRLoaderState stateC;

	// ============================================================================
	//  Helper methods (public for editor to trigger IR loading)
	// ============================================================================
	void loadImpulseResponse (IRLoaderState& state, const juce::String& filePath);
	void clearImpulseResponse (IRLoaderState& state);
	bool exportCombinedIR (double targetSampleRate, int formatType,
	                       double maxLengthSec, bool trimSilence,
	                       bool normalizeOutput, bool minimumPhase,
	                       const juce::File& outputFile);

private:
	// Timer callback to monitor parameter changes
	void timerCallback() override;
	// ============================================================================
	//  Parameter State
	// ============================================================================
	juce::AudioProcessorValueTreeState parameters;
	juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

	double currentSampleRate = 44100.0;
	int currentBlockSize = 512;
	juce::int64 variationInstanceSeed_ = 0;

	// Cached raw parameter pointers (resolved once in prepareToPlay, avoids hash lookup per block)
	std::atomic<float>* pEnableA = nullptr;
	std::atomic<float>* pEnableB = nullptr;
	std::atomic<float>* pEnableC = nullptr;
	std::atomic<float>* pLoaderTypeA = nullptr;
	std::atomic<float>* pLoaderTypeB = nullptr;
	std::atomic<float>* pLoaderTypeC = nullptr;
	std::atomic<float>* pRoute = nullptr;
	std::atomic<float>* pMix = nullptr;
	std::atomic<float>* pInput = nullptr;
	std::atomic<float>* pOutput = nullptr;
	std::atomic<float>* pHpFreqA = nullptr;
	std::atomic<float>* pLpFreqA = nullptr;
	std::atomic<float>* pHpOnA = nullptr;
	std::atomic<float>* pLpOnA = nullptr;
	std::atomic<float>* pHpSlopeA = nullptr;
	std::atomic<float>* pLpSlopeA = nullptr;
	std::atomic<float>* pExpA = nullptr;
	std::atomic<float>* pExpOrderA = nullptr;
	std::atomic<float>* pExpRatioA = nullptr;
	std::atomic<float>* pExpThreshA = nullptr;
	std::atomic<float>* pExpKneeA = nullptr;
	std::atomic<float>* pExpAtkA = nullptr;
	std::atomic<float>* pExpRelA = nullptr;
	std::atomic<float>* pExpScHpA = nullptr;
	std::atomic<float>* pExpScLpA = nullptr;
	std::atomic<float>* pExpScHpOnA = nullptr;
	std::atomic<float>* pExpScLpOnA = nullptr;
	std::atomic<float>* pExpScHpSlopeA = nullptr;
	std::atomic<float>* pExpScLpSlopeA = nullptr;
	std::atomic<float>* pExpScGainA = nullptr;
	std::atomic<float>* pOffsetA = nullptr;
	std::atomic<float>* pPanA = nullptr;
	std::atomic<float>* pFredA = nullptr;
	std::atomic<float>* pPosA = nullptr;
	std::atomic<float>* pVariationA = nullptr;
	std::atomic<float>* pInA = nullptr;
	std::atomic<float>* pOutA = nullptr;
	std::atomic<float>* pTiltA = nullptr;
	std::atomic<float>* pHpFreqB = nullptr;
	std::atomic<float>* pLpFreqB = nullptr;
	std::atomic<float>* pHpOnB = nullptr;
	std::atomic<float>* pLpOnB = nullptr;
	std::atomic<float>* pHpSlopeB = nullptr;
	std::atomic<float>* pLpSlopeB = nullptr;
	std::atomic<float>* pExpB = nullptr;
	std::atomic<float>* pExpOrderB = nullptr;
	std::atomic<float>* pExpRatioB = nullptr;
	std::atomic<float>* pExpThreshB = nullptr;
	std::atomic<float>* pExpKneeB = nullptr;
	std::atomic<float>* pExpAtkB = nullptr;
	std::atomic<float>* pExpRelB = nullptr;
	std::atomic<float>* pExpScHpB = nullptr;
	std::atomic<float>* pExpScLpB = nullptr;
	std::atomic<float>* pExpScHpOnB = nullptr;
	std::atomic<float>* pExpScLpOnB = nullptr;
	std::atomic<float>* pExpScHpSlopeB = nullptr;
	std::atomic<float>* pExpScLpSlopeB = nullptr;
	std::atomic<float>* pExpScGainB = nullptr;
	std::atomic<float>* pOffsetB = nullptr;
	std::atomic<float>* pPanB = nullptr;
	std::atomic<float>* pFredB = nullptr;
	std::atomic<float>* pPosB = nullptr;
	std::atomic<float>* pVariationB = nullptr;
	std::atomic<float>* pInB = nullptr;
	std::atomic<float>* pOutB = nullptr;
	std::atomic<float>* pTiltB = nullptr;
	std::atomic<float>* pChaosA = nullptr;
	std::atomic<float>* pChaosFilterA = nullptr;
	std::atomic<float>* pChaosAmtA = nullptr;
	std::atomic<float>* pChaosSpdA = nullptr;
	std::atomic<float>* pChaosAmtFilterA = nullptr;
	std::atomic<float>* pChaosSpdFilterA = nullptr;
	std::atomic<float>* pModeInA = nullptr;
	std::atomic<float>* pModeOutA = nullptr;
	std::atomic<float>* pSumBusA = nullptr;
	std::atomic<float>* pFilterPosA = nullptr;
	std::atomic<float>* pChaosB = nullptr;
	std::atomic<float>* pChaosFilterB = nullptr;
	std::atomic<float>* pChaosAmtB = nullptr;
	std::atomic<float>* pChaosSpdB = nullptr;
	std::atomic<float>* pChaosAmtFilterB = nullptr;
	std::atomic<float>* pChaosSpdFilterB = nullptr;
	std::atomic<float>* pModeInB = nullptr;
	std::atomic<float>* pModeOutB = nullptr;
	std::atomic<float>* pSumBusB = nullptr;
	std::atomic<float>* pFilterPosB = nullptr;
	std::atomic<float>* pMixA = nullptr;
	std::atomic<float>* pMixB = nullptr;
	std::atomic<float>* pHpFreqC = nullptr;
	std::atomic<float>* pLpFreqC = nullptr;
	std::atomic<float>* pHpOnC = nullptr;
	std::atomic<float>* pLpOnC = nullptr;
	std::atomic<float>* pHpSlopeC = nullptr;
	std::atomic<float>* pLpSlopeC = nullptr;
	std::atomic<float>* pExpC = nullptr;
	std::atomic<float>* pExpOrderC = nullptr;
	std::atomic<float>* pExpRatioC = nullptr;
	std::atomic<float>* pExpThreshC = nullptr;
	std::atomic<float>* pExpKneeC = nullptr;
	std::atomic<float>* pExpAtkC = nullptr;
	std::atomic<float>* pExpRelC = nullptr;
	std::atomic<float>* pExpScHpC = nullptr;
	std::atomic<float>* pExpScLpC = nullptr;
	std::atomic<float>* pExpScHpOnC = nullptr;
	std::atomic<float>* pExpScLpOnC = nullptr;
	std::atomic<float>* pExpScHpSlopeC = nullptr;
	std::atomic<float>* pExpScLpSlopeC = nullptr;
	std::atomic<float>* pExpScGainC = nullptr;
	std::atomic<float>* pOffsetC = nullptr;
	std::atomic<float>* pPanC = nullptr;
	std::atomic<float>* pFredC = nullptr;
	std::atomic<float>* pPosC = nullptr;
	std::atomic<float>* pVariationC = nullptr;
	std::atomic<float>* pInC = nullptr;
	std::atomic<float>* pOutC = nullptr;
	std::atomic<float>* pTiltC = nullptr;
	std::atomic<float>* pChaosC = nullptr;
	std::atomic<float>* pChaosFilterC = nullptr;
	std::atomic<float>* pChaosAmtC = nullptr;
	std::atomic<float>* pChaosSpdC = nullptr;
	std::atomic<float>* pChaosAmtFilterC = nullptr;
	std::atomic<float>* pChaosSpdFilterC = nullptr;
	std::atomic<float>* pModeInC = nullptr;
	std::atomic<float>* pModeOutC = nullptr;
	std::atomic<float>* pSumBusC = nullptr;
	std::atomic<float>* pFilterPosC = nullptr;
	std::atomic<float>* pMixC = nullptr;
	std::atomic<float>* pMatch = nullptr;
	std::atomic<float>* pTrim  = nullptr;
	std::atomic<float>* pLimThreshold = nullptr;
	std::atomic<float>* pLimMode     = nullptr;
	std::atomic<float>* pInvPol      = nullptr;
	std::atomic<float>* pInvStr      = nullptr;
	std::atomic<float>* pMixMode     = nullptr;
	std::atomic<float>* pDryLevel    = nullptr;
	std::atomic<float>* pWetLevel    = nullptr;

	// Tilt EQ filter state (1st-order shelf, per-channel)
	float tiltState_[2] = { 0.0f, 0.0f };
	int   tiltLastProfile_ = -1;
	float tiltLastSlope_   = 0.0f;  // last applied compensating slope
	float tiltB0_ = 1.0f, tiltB1_ = 0.0f, tiltA1_ = 0.0f;        // current (smoothed)
	float tiltTargetB0_ = 1.0f, tiltTargetB1_ = 0.0f, tiltTargetA1_ = 0.0f; // target
	float matchLastLowDb_  = 0.0f;
	float matchLastHighDb_ = 0.0f;
	float matchLastBellFreqHz_ = 1000.0f;
	float matchLastBellGainDb_ = 0.0f;
	float matchLastBellQ_ = 1.0f;
	float matchLastBell2FreqHz_ = 2200.0f;
	float matchLastBell2GainDb_ = 0.0f;
	float matchLastBell2Q_ = 0.7f;
	float matchLowState1_[2] = { 0.0f, 0.0f }, matchLowState2_[2] = { 0.0f, 0.0f };
	float matchHighState1_[2] = { 0.0f, 0.0f }, matchHighState2_[2] = { 0.0f, 0.0f };
	float matchBellState1_[2] = { 0.0f, 0.0f }, matchBellState2_[2] = { 0.0f, 0.0f };
	float matchBell2State1_[2] = { 0.0f, 0.0f }, matchBell2State2_[2] = { 0.0f, 0.0f };
	float matchLowB0_ = 1.0f, matchLowB1_ = 0.0f, matchLowB2_ = 0.0f, matchLowA1_ = 0.0f, matchLowA2_ = 0.0f;
	float matchLowTargetB0_ = 1.0f, matchLowTargetB1_ = 0.0f, matchLowTargetB2_ = 0.0f, matchLowTargetA1_ = 0.0f, matchLowTargetA2_ = 0.0f;
	float matchHighB0_ = 1.0f, matchHighB1_ = 0.0f, matchHighB2_ = 0.0f, matchHighA1_ = 0.0f, matchHighA2_ = 0.0f;
	float matchHighTargetB0_ = 1.0f, matchHighTargetB1_ = 0.0f, matchHighTargetB2_ = 0.0f, matchHighTargetA1_ = 0.0f, matchHighTargetA2_ = 0.0f;
	float matchBellB0_ = 1.0f, matchBellB1_ = 0.0f, matchBellB2_ = 0.0f, matchBellA1_ = 0.0f, matchBellA2_ = 0.0f;
	float matchBellTargetB0_ = 1.0f, matchBellTargetB1_ = 0.0f, matchBellTargetB2_ = 0.0f, matchBellTargetA1_ = 0.0f, matchBellTargetA2_ = 0.0f;
	float matchBell2B0_ = 1.0f, matchBell2B1_ = 0.0f, matchBell2B2_ = 0.0f, matchBell2A1_ = 0.0f, matchBell2A2_ = 0.0f;
	float matchBell2TargetB0_ = 1.0f, matchBell2TargetB1_ = 0.0f, matchBell2TargetB2_ = 0.0f, matchBell2TargetA1_ = 0.0f, matchBell2TargetA2_ = 0.0f;

	// Wet NORM AGC state (peak follower + gain smoothing) - kept for TRIM
	float normPeakFollower_  = 0.0f;
	float normSmoothedGain_  = 1.0f;
	int   normWarmupSamples_ = 0;    // samples since peak follower activated

	// Dual-stage transparent peak limiter
	static constexpr float kLimFloor = 1.0e-12f;
	float limEnv1_[2] = { kLimFloor, kLimFloor };
	float limEnv2_[2] = { kLimFloor, kLimFloor };
	float limAtt1_  = 0.0f;
	float limRel1_  = 0.0f;
	float limRel2_  = 0.0f;

	inline void applyLimiter (float* leftData, float* rightData, int numSamples,
	                         float thresholdGainStart, float thresholdGainEnd) noexcept
	{
		if (numSamples <= 0)
			return;

		float thresholdGain = thresholdGainStart;
		const float thresholdStep = (thresholdGainEnd - thresholdGainStart) / static_cast<float> (numSamples);

		for (int i = 0; i < numSamples; ++i)
		{
			const float peakL = std::abs (leftData[i]);
			const float peakR = std::abs (rightData[i]);

			// Stage 1 - leveler (2 ms attack, 10 ms release)
			for (int ch = 0; ch < 2; ++ch)
			{
				const float p = (ch == 0) ? peakL : peakR;
				if (p > limEnv1_[ch])
					limEnv1_[ch] = limAtt1_ * limEnv1_[ch] + (1.0f - limAtt1_) * p;
				else
					limEnv1_[ch] = limRel1_ * limEnv1_[ch] + (1.0f - limRel1_) * p;
				if (limEnv1_[ch] < kLimFloor) limEnv1_[ch] = kLimFloor;
			}

			// Stage 2 - brickwall (instant attack, 100 ms release)
			for (int ch = 0; ch < 2; ++ch)
			{
				const float p = (ch == 0) ? peakL : peakR;
				if (p > limEnv2_[ch])
					limEnv2_[ch] = p;
				else
					limEnv2_[ch] = limRel2_ * limEnv2_[ch] + (1.0f - limRel2_) * p;
				if (limEnv2_[ch] < kLimFloor) limEnv2_[ch] = kLimFloor;
			}

			// Stereo-linked gain reduction
			float gr = 1.0f;
			const float maxEnv1 = juce::jmax (limEnv1_[0], limEnv1_[1]);
			const float maxEnv2 = juce::jmax (limEnv2_[0], limEnv2_[1]);
			if (maxEnv1 > thresholdGain)
				gr = juce::jmin (gr, thresholdGain / maxEnv1);
			if (maxEnv2 > thresholdGain)
				gr = juce::jmin (gr, thresholdGain / maxEnv2);

			leftData[i]  *= gr;
			rightData[i] *= gr;
			thresholdGain += thresholdStep;
		}
	}

	inline void applyLimiterMono (float* data, int numSamples,
	                              float thresholdGainStart, float thresholdGainEnd) noexcept
	{
		if (numSamples <= 0)
			return;

		float thresholdGain = thresholdGainStart;
		const float thresholdStep = (thresholdGainEnd - thresholdGainStart) / static_cast<float> (numSamples);

		for (int i = 0; i < numSamples; ++i)
		{
			const float peak = std::abs (data[i]);

			// Keep both internal detector lanes coherent with dual-mono use.
			for (int ch = 0; ch < 2; ++ch)
			{
				if (peak > limEnv1_[ch])
					limEnv1_[ch] = limAtt1_ * limEnv1_[ch] + (1.0f - limAtt1_) * peak;
				else
					limEnv1_[ch] = limRel1_ * limEnv1_[ch] + (1.0f - limRel1_) * peak;
				if (limEnv1_[ch] < kLimFloor) limEnv1_[ch] = kLimFloor;
			}

			for (int ch = 0; ch < 2; ++ch)
			{
				if (peak > limEnv2_[ch])
					limEnv2_[ch] = peak;
				else
					limEnv2_[ch] = limRel2_ * limEnv2_[ch] + (1.0f - limRel2_) * peak;
				if (limEnv2_[ch] < kLimFloor) limEnv2_[ch] = kLimFloor;
			}

			float gr = 1.0f;
			const float maxEnv1 = juce::jmax (limEnv1_[0], limEnv1_[1]);
			const float maxEnv2 = juce::jmax (limEnv2_[0], limEnv2_[1]);
			if (maxEnv1 > thresholdGain)
				gr = juce::jmin (gr, thresholdGain / maxEnv1);
			if (maxEnv2 > thresholdGain)
				gr = juce::jmin (gr, thresholdGain / maxEnv2);

			data[i] *= gr;
			thresholdGain += thresholdStep;
		}
	}

	// Post-prepare fade-in to suppress convolver/filter warmup transients
	int fadeInSamplesRemaining_ = 0;
	int fadeInTotalSamples_     = 0;

	// Reusable format manager (avoid re-creating on every IR load)
	juce::AudioFormatManager formatManager;

	// ============================================================================
	//  DSP Helpers - Reusable buffers to avoid allocations
	// ============================================================================
	juce::AudioBuffer<float> tempBufferA;
	juce::AudioBuffer<float> tempBufferB;
	juce::AudioBuffer<float> tempBufferC;
	juce::AudioBuffer<float> globalDryBuffer;  // For global dry/wet MIX
	juce::AudioBuffer<float> loaderDryBuffer;  // For per-loader dry/wet MIX
	juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> globalDryDelayLine { 192000 };
	juce::SmoothedValue<float> smoothedGlobalDryDelay { 0.0f };
	
	// Debug / rate-limiting
	juce::int64 lastAlignTime = 0;
	std::atomic<bool> dryAlignModeEnabled_ { false };
	std::atomic<bool> dryAlignRuntimeActive_ { false };

	// Pre-computed coefficients (set once in prepareToPlay, avoids per-block std::exp)
	float cachedTiltSmoothCoeff_  = 0.0f;  // 1 - exp(-1/(sr*0.03))
	float cachedDcBlockR_         = 0.0f;  // 1 - 2*pi*5/sr
	float cachedNormFastCoeff_    = 0.0f;  // for NORM AGC 10ms tau
	float cachedNormSlowCoeff_    = 0.0f;  // for NORM AGC 20ms tau
	float lastInputGain_          = 1.0f;
	float lastOutputGain_         = 1.0f;
	float lastGlobalDryMix_       = 0.0f;
	float lastGlobalWetMix_       = 1.0f;
	float lastLimiterThresholdLin_ = 1.0f;

	// DC blocking filter state (per-channel)
	float dcBlockX_[2] = { 0.0f, 0.0f };
	float dcBlockY_[2] = { 0.0f, 0.0f };

	std::atomic<float> loaderInputMeterPeak_[3] {};
	std::atomic<float> loaderOutputMeterPeak_[3] {};
	std::atomic<float> globalInputMeterPeak_ { 0.0f };
	std::atomic<float> globalOutputMeterPeak_ { 0.0f };


	// ============================================================================
	//  Private Helper methods
	// ============================================================================
	// loaderIndex: 0=A, 1=B, 2=C
	void processLoader (IRLoaderState& state, 
	                    juce::AudioBuffer<float>& buffer,
	                    int loaderIndex);
	void applyExpanderBuffer (IRLoaderState& state, juce::AudioBuffer<float>& buffer, float sampleRate,
	                         bool expanderEnabled, float expRatio, float expThreshDb,
	                         float expKneeDb, float expAtkMs, float expRelMs,
	                         float expScHpHz, float expScLpHz,
	                         bool expScHpOn, bool expScLpOn,
	                         int expScHpSlope, int expScLpSlope,
	                         float expScGainDb) noexcept;
	void applyChaosLoaderBuffer (IRLoaderState& state, juce::AudioBuffer<float>& buffer,
	                             bool chaosEnabled, float chaosAmt, float chaosSpd,
	                             float chaosParamSmoothCoeff) noexcept;
	void applyLoaderTonePosition (IRLoaderState& state, juce::AudioBuffer<float>& buffer,
	                              bool applyFiltersStage, bool applyTiltStage, bool filtersFirst,
	                              float hpFreq, float lpFreq, bool hpOn, bool lpOn,
	                              int hpSlope, int lpSlope, float tiltDb,
	                              bool chaosFilterEnabled, float chaosAmtFilter, float chaosSpdFilter,
	                              float chaosParamSmoothCoeff) noexcept;
	void advanceVariationState (IRLoaderState& state, float variationTarget, float variationSmoothCoeff,
	                            int numSamples, float& sizeOffset, float& angleOffset,
	                            float& distanceOffset) noexcept;
	void applyVariationSizeProxy (IRLoaderState& state, juce::AudioBuffer<float>& buffer,
	                              float sizeOffset) noexcept;
	void resetVariationStateForLoader (IRLoaderState& state, int loaderSeedIndex) noexcept;
	void resetAllVariationStates() noexcept;
	void applyDelaySamples (juce::AudioBuffer<float>& buffer, float targetDelaySamples,
	                        juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd>& delayLine,
	                        juce::SmoothedValue<float>& smoother);
	void applyOffset (juce::AudioBuffer<float>& buffer, float offsetMs, int loaderIndex);
	void applyDryAlignDelay (juce::AudioBuffer<float>& buffer, float targetDelaySamples, int loaderIndex);
	void applyGlobalDryAlignDelay (juce::AudioBuffer<float>& buffer, float targetDelaySamples);
	void calculateAutoAlignment();
	void offlineProcessLoaderEffects (juce::AudioBuffer<float>& buffer,
	                                  const juce::AudioBuffer<float>& dryBuffer,
	                                  int loaderIndex, double sampleRate,
	                                  int modeOut, int filterPos, float loaderMix,
	                                  float dryAlignSamples);

	// Shared M/S encoding helper (used by processBlock + offline export)
	static void applyMidSideInputMode (juce::AudioBuffer<float>& buf, int modeVal, int numSamples);
	static void applyMidSideOutputMode (juce::AudioBuffer<float>& buf, int modeVal, int numSamples);

	// Generic smooth S&H + Drift chaos engine (per-sample advance)
	inline void advanceChaosEngine (
		float& prev, float& curr, float& next, float& phase,
		float& driftPhase, float& driftFreqHz, float& output,
		juce::Random& rng, float period, float amtNorm, float sr) noexcept
	{
		const float safePeriod = juce::jmax (1.0f, period);
		phase += 1.0f / safePeriod;
		if (phase >= 1.0f)
		{
			phase -= std::floor (phase);
			prev = curr;
			curr = next;
			next = rng.nextFloat() * 2.0f - 1.0f;
			const float driftBase = sr / safePeriod * 0.37f;
			driftFreqHz = driftBase * (0.88f + rng.nextFloat() * 0.24f);
		}
		const float t = juce::jlimit (0.0f, 1.0f, phase);
		const float t2 = t * t;
		const float t3 = t2 * t;
		const float u = t3 * (t * (t * 6.0f - 15.0f) + 10.0f);
		const float shValue = curr + (next - curr) * u;

		driftPhase += driftFreqHz / sr;
		if (driftPhase > 1e6f) driftPhase -= 1e6f;
		const float driftValue = std::sin (driftPhase * kTwoPi) * kChaosDriftAmp;

		const float shWeight = juce::jlimit (0.0f, 1.0f, amtNorm * 1.5f - 0.15f);
		output = driftValue + shValue * shWeight;
	}

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CABTRAudioProcessor)
};
