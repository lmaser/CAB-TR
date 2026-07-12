#pragma once

#include <cstdint>
#include <atomic>
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "../../TR-Shared/LoaderUI/TRLoaderUI.h"
#include "CrtEffect.h"

class CABTRAudioProcessorEditor : public juce::AudioProcessorEditor,
                                   private juce::Slider::Listener,
                                   private juce::Button::Listener,
                                   private juce::ComboBox::Listener,
                                   private juce::AudioProcessorValueTreeState::Listener,
                                   private juce::Timer
{
public:
	// Shared template access
	template <typename, typename> friend class TR::LoaderFilterBarComponent;
	template <typename, typename> friend class TR::LoaderDualMixBarComponent;

	explicit CABTRAudioProcessorEditor (CABTRAudioProcessor&);
	~CABTRAudioProcessorEditor() override;

	void paint (juce::Graphics&) override;
	void paintOverChildren (juce::Graphics&) override;
	void resized() override;
	void moved() override;
	void parentHierarchyChanged() override;

	// Public API for updating UI from processor state
	void updateFileDisplayLabels (const juce::String& pathA, const juce::String& pathB, const juce::String& pathC);

private:
	void mouseDown (const juce::MouseEvent& e) override;
	void mouseDoubleClick (const juce::MouseEvent& e) override;
	void mouseDrag (const juce::MouseEvent& e) override;

	void timerCallback() override;
	void sliderValueChanged (juce::Slider* slider) override;
	void buttonClicked (juce::Button* button) override;
	void comboBoxChanged (juce::ComboBox* combo) override;
	void parameterChanged (const juce::String& paramID, float newValue) override;

	void openNumericEntryPopupForSlider (juce::Slider& s);
	void openFileExplorer (int loaderIndex);
	void browseToParentFolder (int loaderIndex);
	void loadIRFile (const juce::String& path, int loaderIndex);
	void openInfoPopup();
	void openGraphicsPopup();
	void openChaosPrompt (int loaderIndex, bool isFilter);
	void openExpPrompt (int loaderIndex);
	void openEnvPrompt (int loaderIndex);
	void openFilterPrompt (int loaderIndex);
	void openExportPrompt();
	void openMixSendPrompt();
	void applyLabelTextColour (juce::Label& label, juce::Colour colour);
	void layoutIRSection (juce::Rectangle<int> area, int loaderIndex);
	int getCompactTargetWidthForLoaderCount (int loaderCount) noexcept;
	int getMaxVisibleLoaderCountForWidth (int width) noexcept;
	void clearCompactRailAreas() noexcept;
	void setVisibleLoaderCount (int loaderCount, bool requestResize);
	void setFirstVisibleLoaderIndex (int loaderIndex);
	void syncSingleLoaderIoExpandedState (bool expanded);
	void setFooterExpanded (bool shouldBeExpanded);
	void hideLoaderSection (int loaderIndex);
	void hideFooterControls();
	void layoutFooterControls (juce::Rectangle<int> area);
	void updateLoaderEnabledState (int loaderIndex);
	bool loaderHasLoadedIR (int loaderIndex) const;
	juce::String getMixText() const;
	juce::String getMixTextShort() const;

	// TR-style label/value display system
	bool legendDirty = true;
	bool refreshLegendTextCache();
	juce::Rectangle<int> getValueAreaFor (const juce::Rectangle<int>& barBounds, int columnRight) const;
	juce::Slider* getSliderForValueAreaPoint (juce::Point<int> p);
	juce::Rectangle<int> getInfoIconArea() const;
	void updateInfoIconCache();
	juce::Rectangle<int> getExportIconArea() const;
	void updateExportIconCache();
	void setupBar (juce::Slider& s);
	void updateAlignModeUi();

	CABTRAudioProcessor& audioProcessor;

	// ============================================================================
	//  Shared components (aliases to TR::LoaderBarSlider etc.)
	// ============================================================================
	using BarSlider    = TR::LoaderBarSlider<CABTRAudioProcessorEditor>;
	using BrowseButton = TR::LoaderBrowseButton<CABTRAudioProcessorEditor>;
	using IRFileLabel  = TR::LoaderFileLabel<CABTRAudioProcessorEditor>;

	// Allow shared template to access activeScheme for paint()
	template<typename> friend class TR::LoaderBarSlider;

	using PromptToggleButton = TR::PromptToggleButton;
	using FilterBarComponent = TR::LoaderFilterBarComponent<CABTRAudioProcessorEditor, CABTRAudioProcessor>;
	using DualMixBarComponent = TR::LoaderDualMixBarComponent<CABTRAudioProcessorEditor, CABTRAudioProcessor>;
	using MinimalLNF = TR::LoaderLookAndFeel;
	MinimalLNF lnf;

	// ============================================================================
	//  DRY helpers for tripled loader A/B/C setup
	// ============================================================================
	struct LoaderRefs
	{
		juce::ToggleButton &enableBtn;  juce::ComboBox &loaderType; BrowseButton &browseBtn;  IRFileLabel &fileDisp;
		BarSlider &hp, &lp, &in, &out, &tilt, &start, &end, &size, &offset, &pan, &fred, &pos, &reso, &variation;
		juce::ToggleButton &inv, &norm, &env, &rvs, &exp, &chaos, &chaosFilter;  juce::Label &envDisp, &chaosDisp, &chaosFilterDisp, &expDisp;
		juce::ComboBox &modeIn, &modeOut, &sumBus, &filterPos;
		FilterBarComponent &filterBar;  BarSlider &mix;
	};
	struct AttachRefs
	{
		std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>   &enableAtt;
		std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> &loaderTypeAtt;
		std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>   &hpAtt, &lpAtt, &inAtt, &outAtt, &tiltAtt, &startAtt, &endAtt, &sizeAtt, &offsetAtt, &panAtt, &fredAtt, &posAtt, &resoAtt, &variationAtt;
		std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>   &invAtt, &normAtt, &envAtt, &rvsAtt, &expAtt, &chaosAtt, &chaosFilterAtt;
		std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> &modeInAtt, &modeOutAtt, &sumBusAtt, &filterPosAtt;
		std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>   &mixAtt;
	};
	LoaderRefs  getLoaderRefs (int index);
	AttachRefs  getAttachRefs (int index);
	TR::LoaderPanelSpec describeLoaderPanelSpec (int index);
	void setupLoaderUI (int loaderIndex, LoaderRefs refs, const char* chaosAmtId, const char* chaosSpdId);
	void createLoaderAttachments (juce::AudioProcessorValueTreeState& params, int loaderIndex,
	                              LoaderRefs ui, AttachRefs att);

	struct LoaderParamIds
	{
		const char* enable;
		const char* loaderType;
		const char* hpFreq;  const char* lpFreq;  const char* in;  const char* out;  const char* tilt;
		const char* hpOn;    const char* lpOn;    const char* hpSlope; const char* lpSlope;
		const char* start;   const char* end;     const char* size;
		const char* offset;   const char* pan;     const char* fred;   const char* pos;   const char* reso;
		const char* variation;
		const char* inv;     const char* norm;    const char* env;    const char* envAtk; const char* envRls;
		const char* rvs;     const char* exp;     const char* chaos;  const char* chaosFilter;
		const char* expOrder; const char* expRatio; const char* expThresh; const char* expKnee;
		const char* expAtk;   const char* expRel;   const char* expScHp;   const char* expScLp;
		const char* expScHpOn; const char* expScLpOn; const char* expScHpSlope; const char* expScLpSlope;
		const char* expScGain;
		const char* chaosAmt; const char* chaosSpd;
		const char* chaosAmtFilter; const char* chaosSpdFilter;
		const char* modeIn;  const char* modeOut; const char* sumBus; const char* filterPos; const char* mix;
	};
	static const LoaderParamIds kLoaderParams[3];

	// ============================================================================
	//  File Explorer State
	// ============================================================================
	juce::File currentFolderA;
	juce::File currentFolderB;
	juce::File currentFolderC;
	juce::String currentFileA;
	juce::String currentFileB;
	juce::String currentFileC;

	// ============================================================================
	//  UI Components - IR Loader A
	// ============================================================================
	PromptToggleButton enableButtonA;
	juce::ComboBox loaderTypeComboA;
	BrowseButton browseButtonA;
	IRFileLabel fileDisplayA;
	TR::LoaderClearButton irClearButtonA;

	BarSlider hpFreqSliderA;
	BarSlider lpFreqSliderA;
	BarSlider inSliderA;
	BarSlider outSliderA;
	BarSlider tiltSliderA;
	BarSlider startSliderA;
	BarSlider endSliderA;
	BarSlider sizeSliderA;
	BarSlider offsetSliderA;
	BarSlider panSliderA;
	BarSlider fredSliderA;
	BarSlider posSliderA;
	BarSlider resoSliderA;
	BarSlider variationSliderA;

	PromptToggleButton invButtonA;
	PromptToggleButton normButtonA;
	PromptToggleButton envButtonA;
	PromptToggleButton rvsButtonA;
	PromptToggleButton expButtonA;
	PromptToggleButton chaosButtonA;
	PromptToggleButton chaosFilterButtonA;
	juce::Label envDisplayA;
	juce::Label chaosDisplayA;
	juce::Label chaosFilterDisplayA;
	juce::Label expDisplayA;

	std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> enableAttachA;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> loaderTypeAttachA;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> hpFreqAttachA;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> lpFreqAttachA;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> inAttachA;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> outAttachA;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> tiltAttachA;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> startAttachA;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> endAttachA;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sizeAttachA;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> offsetAttachA;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> panAttachA;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> fredAttachA;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> posAttachA;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> resoAttachA;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> variationAttachA;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> invAttachA;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> normAttachA;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> envAttachA;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> rvsAttachA;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> expAttachA;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> chaosAttachA;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> chaosFilterAttachA;
	juce::ComboBox modeInComboA;
	juce::ComboBox modeOutComboA;
	juce::ComboBox sumBusComboA;
	juce::ComboBox filterPosComboA;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modeInAttachA;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modeOutAttachA;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> sumBusAttachA;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> filterPosAttachA;

	// ============================================================================
	//  UI Components - IR Loader B
	// ============================================================================
	PromptToggleButton enableButtonB;
	juce::ComboBox loaderTypeComboB;
	BrowseButton browseButtonB;
	IRFileLabel fileDisplayB;
	TR::LoaderClearButton irClearButtonB;

	BarSlider hpFreqSliderB;
	BarSlider lpFreqSliderB;
	BarSlider inSliderB;
	BarSlider outSliderB;
	BarSlider tiltSliderB;
	BarSlider startSliderB;
	BarSlider endSliderB;
	BarSlider sizeSliderB;
	BarSlider offsetSliderB;
	BarSlider panSliderB;
	BarSlider fredSliderB;
	BarSlider posSliderB;
	BarSlider resoSliderB;
	BarSlider variationSliderB;

	PromptToggleButton invButtonB;
	PromptToggleButton normButtonB;
	PromptToggleButton envButtonB;
	PromptToggleButton rvsButtonB;
	PromptToggleButton expButtonB;
	PromptToggleButton chaosButtonB;
	PromptToggleButton chaosFilterButtonB;
	juce::Label envDisplayB;
	juce::Label chaosDisplayB;
	juce::Label chaosFilterDisplayB;
	juce::Label expDisplayB;

	std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> enableAttachB;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> loaderTypeAttachB;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> hpFreqAttachB;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> lpFreqAttachB;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> inAttachB;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> outAttachB;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> tiltAttachB;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> startAttachB;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> endAttachB;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sizeAttachB;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> offsetAttachB;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> panAttachB;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> fredAttachB;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> posAttachB;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> resoAttachB;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> variationAttachB;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> invAttachB;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> normAttachB;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> envAttachB;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> rvsAttachB;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> expAttachB;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> chaosAttachB;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> chaosFilterAttachB;
	juce::ComboBox modeInComboB;
	juce::ComboBox modeOutComboB;
	juce::ComboBox sumBusComboB;
	juce::ComboBox filterPosComboB;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modeInAttachB;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modeOutAttachB;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> sumBusAttachB;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> filterPosAttachB;

	// ============================================================================
	//  UI Components - IR Loader C
	// ============================================================================
	PromptToggleButton enableButtonC;
	juce::ComboBox loaderTypeComboC;
	BrowseButton browseButtonC;
	IRFileLabel fileDisplayC;
	TR::LoaderClearButton irClearButtonC;

	BarSlider hpFreqSliderC;
	BarSlider lpFreqSliderC;
	BarSlider inSliderC;
	BarSlider outSliderC;
	BarSlider tiltSliderC;
	BarSlider startSliderC;
	BarSlider endSliderC;
	BarSlider sizeSliderC;
	BarSlider offsetSliderC;
	BarSlider panSliderC;
	BarSlider fredSliderC;
	BarSlider posSliderC;
	BarSlider resoSliderC;
	BarSlider variationSliderC;

	PromptToggleButton invButtonC;
	PromptToggleButton normButtonC;
	PromptToggleButton envButtonC;
	PromptToggleButton rvsButtonC;
	PromptToggleButton expButtonC;
	PromptToggleButton chaosButtonC;
	PromptToggleButton chaosFilterButtonC;
	juce::Label envDisplayC;
	juce::Label chaosDisplayC;
	juce::Label chaosFilterDisplayC;
	juce::Label expDisplayC;

	std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> enableAttachC;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> loaderTypeAttachC;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> hpFreqAttachC;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> lpFreqAttachC;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> inAttachC;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> outAttachC;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> tiltAttachC;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> startAttachC;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> endAttachC;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sizeAttachC;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> offsetAttachC;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> panAttachC;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> fredAttachC;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> posAttachC;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> resoAttachC;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> variationAttachC;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> invAttachC;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> normAttachC;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> envAttachC;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> rvsAttachC;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> expAttachC;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> chaosAttachC;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> chaosFilterAttachC;
	juce::ComboBox modeInComboC;
	juce::ComboBox modeOutComboC;
	juce::ComboBox sumBusComboC;
	juce::ComboBox filterPosComboC;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modeInAttachC;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modeOutAttachC;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> sumBusAttachC;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> filterPosAttachC;

	// ============================================================================
	//  UI Components - Filter Bars & per-loader MIX
	// ============================================================================
	FilterBarComponent filterBarA_;
	FilterBarComponent filterBarB_;
	FilterBarComponent filterBarC_;

	BarSlider mixSliderA;   // per-loader MIX A (kParamMixA)
	BarSlider mixSliderB;   // per-loader MIX B (kParamMixB)
	BarSlider mixSliderC;   // per-loader MIX C (kParamMixC)
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mixAttachA;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mixAttachB;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mixAttachC;

	// ============================================================================
	//  Collapse/Expand state  (per-loader independent)
	// ============================================================================
	bool ioExpandedA_ = false;
	bool ioExpandedB_ = false;
	bool ioExpandedC_ = false;
	juce::Rectangle<int> cachedToggleBarAreaA_;
	juce::Rectangle<int> cachedToggleBarAreaB_;
	juce::Rectangle<int> cachedToggleBarAreaC_;

	// Loader/footer compaction state. Mirrors SAT-TR; later phases wire this
	// into CAB-TR's IR-specific layout without changing DSP behaviour.
	int visibleLoaderCount_ = 3;
	int firstVisibleLoaderIndex_ = 0;
	bool footerExpanded_ = false;
	bool singleLoaderIoExpanded_ = false;
	bool applyingCompactResize_ = false;

	TR::LoaderLayoutSpec layoutSpec_;
	void syncLayoutSpecToMembers();
	int cachedHeaderTitleX_ = 16;
	juce::Rectangle<int> cachedLoaderTabAreas_[3];
	int cachedLoaderTabStartIndices_[3] = {};
	int cachedLoaderTabCount_ = 0;
	juce::Rectangle<int> cachedFooterRailArea_;
	juce::Rectangle<int> cachedFooterPanelArea_;
	juce::Rectangle<int> cachedFooterTitleArea_;

	// ============================================================================
	//  UI Components - Global
	// ============================================================================
	juce::ComboBox routeCombo;
	PromptToggleButton alignButton;
	juce::ComboBox matchCombo;
	juce::ComboBox trimCombo;
	juce::ComboBox mixModeCombo;
	juce::ComboBox limModeCombo;
	juce::ComboBox invPolCombo;
	juce::ComboBox invStrCombo;

	BarSlider globalMixSlider;   // Global dry/wet MIX (kParamMix)
	BarSlider globalOutputSlider; // Global output gain (kParamOutput)
	BarSlider limThresholdSlider; // Limiter threshold (kParamLimThreshold)
	DualMixBarComponent dualMixBar_;

	std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> routeAttach;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> alignAttach;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> matchAttach;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> trimAttach;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> mixModeAttach;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> limModeAttach;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> invPolAttach;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> invStrAttach;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> globalMixAttach;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> globalOutputAttach;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> limThresholdAttach;

	// ============================================================================
	//  CRT Effect
	// ============================================================================
	CrtEffect crtEffect;
	float crtTime = 0.0f;
	bool crtEnabled = false;
	bool ioFxEnabled = true;

	void applyCrtState (bool enabled);
	void updateIoFxMeterSliders();

	// ============================================================================
	//  Palette & Colour Scheme
	// ============================================================================
	TR::LoaderPaletteState paletteState;
	TR::TRScheme activeScheme;

	void refreshActivePalette()
	{
		TR::applyLoaderPalette (*this, paletteState, lnf, activeScheme,
			{
				&loaderTypeComboA, &modeInComboA, &modeOutComboA, &sumBusComboA, &filterPosComboA,
				&loaderTypeComboB, &modeInComboB, &modeOutComboB, &sumBusComboB, &filterPosComboB,
				&loaderTypeComboC, &modeInComboC, &modeOutComboC, &sumBusComboC, &filterPosComboC,
				&routeCombo, &matchCombo, &trimCombo, &mixModeCombo, &limModeCombo, &invPolCombo, &invStrCombo
			},
			{ &filterBarA_, &filterBarB_, &filterBarC_ },
			{ &irClearButtonA, &irClearButtonB, &irClearButtonC },
			[this] (const TR::TRScheme& scheme)
			{
				for (int i = 0; i < 3; ++i)
				{
					auto r = getLoaderRefs (i);
					r.browseBtn.setColour (juce::TextButton::buttonColourId, scheme.bg);
					r.fileDisp.setColour (juce::Label::textColourId, scheme.text);
				}

				dualMixBar_.setScheme (scheme);
				updateIoFxMeterSliders();
			});
	}

	// ============================================================================
	//  Misc UI State
	// ============================================================================
	bool isDraggingWindow = false;
	juce::Point<int> dragStartPos;
	bool normVisualOverrideActive_[3] = { false, false, false };

	// ============================================================================
	//  TR-style legend text cache (for value display)
	// ============================================================================
	struct CachedParamText { juce::String full, short_, intOnly; };
	// Param indices mirror the loader slider order in paint()/refreshLegendTextCache().
	static constexpr int kNumCachedParams = 15;
	CachedParamText cachedTexts[3][kNumCachedParams];  // [loader][param]

	// Global mix legend cache (for SEND mode dB display)
	juce::String cachedMixTextFull;
	juce::String cachedMixTextShort;
	juce::String cachedMixIntOnly;

	// Column right edges (set in resized(), used by getValueAreaFor())
	int columnLeft_[3] = {};
	int columnRight_[3] = {};

	// Value display areas (calculated in paint(), used for click detection)
	std::array<juce::Rectangle<int>, 45> cachedValueAreas_;  // 15 per loader x 3

	// Gear icon for info button
	juce::Path cachedInfoGearPath;
	juce::Rectangle<float> cachedInfoGearHole;

	// Export icon (download arrow)
	juce::Path cachedExportIconPath;
	std::unique_ptr<juce::FileChooser> exportChooser;
	std::unique_ptr<juce::FileChooser> irFileChooser;

public:
	// Public for shared prompt/loader template access
	using PromptOverlay = TR::PromptOverlay;
	PromptOverlay promptOverlay;
	std::unique_ptr<juce::TooltipWindow> tooltipWindow;
	void setPromptOverlayActive (bool shouldBeActive);
	bool promptOverlayActive = false;

private:
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CABTRAudioProcessorEditor)
};
