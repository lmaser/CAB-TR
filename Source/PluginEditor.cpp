// PluginEditor.cpp - CAB-TR
#include "PluginEditor.h"
#include "InfoContent.h"
#include <functional>

using namespace TR;

#if JUCE_WINDOWS
 #include <windows.h>
#endif

// ============================================================================
//  Timer & display constants
// ============================================================================
static constexpr int kCrtTimerHz   = 10;
static constexpr int kMeterTimerHz = 24;
static constexpr int kIdleTimerHz  = 4;
static constexpr float kSilenceDb  = -80.0f;

// ============================================================================
//  Parameter listener IDs
// ============================================================================
static constexpr std::array<const char*, 13> kUiMirrorParamIds {
	CABTRAudioProcessor::kParamUiPalette,
	CABTRAudioProcessor::kParamUiFxTail,
	CABTRAudioProcessor::kParamUiIoFx,
	CABTRAudioProcessor::kParamUiColor0,
	CABTRAudioProcessor::kParamUiColor1,
	CABTRAudioProcessor::kParamUiColor2,
	CABTRAudioProcessor::kParamUiColor3,
	CABTRAudioProcessor::kParamEnableA,
	CABTRAudioProcessor::kParamEnableB,
	CABTRAudioProcessor::kParamEnableC,
	CABTRAudioProcessor::kParamLoaderTypeA,
	CABTRAudioProcessor::kParamLoaderTypeB,
	CABTRAudioProcessor::kParamLoaderTypeC
};

// ============================================================================
//  Popup helper classes
// ============================================================================
namespace
{
	bool isGainFaderFloor (float dB) noexcept
	{
		return dB <= CABTRAudioProcessor::kGainFloorDb + 0.001f;
	}

	juce::String formatGainFaderDb (float dB)
	{
		if (isGainFaderFloor (dB))
			return "-INF dB";
		return juce::String (dB, 1) + " dB";
	}

	juce::String formatTimeValue (double ms)
	{
		const double clampedMs = juce::jmax (0.0, ms);
		if (clampedMs < 100.0)
			return juce::String (clampedMs, 2) + "ms";
		if (clampedMs < 1000.0)
			return juce::String (clampedMs, 1) + "ms";
		return juce::String (clampedMs / 1000.0, 2) + "s";
	}

	juce::String formatExpTimeMsForPromptValue (double ms)
	{
		const double safeMs = juce::jmax (0.0, ms);

		if (safeMs >= 1000.0)
			return juce::String (juce::roundToInt (safeMs));
		if (safeMs >= 100.0)
			return juce::String (safeMs, 1);
		if (safeMs >= 1.0)
			return juce::String (safeMs, 2);
		return juce::String (safeMs, 3);
	}

	juce::String formatFrequencyValue (double hz)
	{
		const double clampedHz = juce::jmax (0.0, hz);
		if (clampedHz < 1000.0)
			return juce::String (clampedHz, 1) + " Hz";
		return juce::String (clampedHz / 1000.0, 2) + " kHz";
	}

	juce::String formatChaosTooltip (float amountPercent, float speedHz)
	{
		return "AMT " + juce::String (juce::roundToInt (juce::jlimit (0.0f, 100.0f, amountPercent))) + "%"
		     + " | SPD " + juce::String (juce::jlimit (CABTRAudioProcessor::kChaosSpdMin,
		                                               CABTRAudioProcessor::kChaosSpdMax,
		                                               speedHz), 1)
		     + " Hz";
	}

	constexpr int kFooterMixValueWidthPx = 56;
	constexpr int kFooterDbValueWidthPx = 66;
	constexpr int kCompactLoaderColumnWidthPx = 360;
	constexpr int kCompactFixedHeightPx = 752;
	constexpr int kCompactMinVisibleLoaders = 1;
	constexpr int kCompactMaxVisibleLoaders = 3;
	constexpr int kCompactEdgeReserveWidthPx = 18;
	constexpr int kCompactEdgeReserveSlotPx = 32;
	constexpr int kCompactEdgeContentGapPx = 2;
	constexpr int kCompactLoaderTabYInsetPx = 86;
	constexpr int kCompactLoaderTabWidthPx = 34;
	constexpr int kCompactLoaderTabHeightPx = 52;
	constexpr int kCompactLoaderTabGapPx = 10;
	constexpr int kCompactLoaderTabSafeInsetRightPx = 10;
	constexpr int kCompactFooterRailSlotHeightPx = 34;
	constexpr int kCompactFooterRailHeightPx = 28;
	constexpr int kCompactFooterRailWidthPx = 132;
	constexpr int kCompactFooterRailXInsetPx = 18;
	constexpr int kCompactFooterPanelWidthPx = 500;

	constexpr int getCompactLoaderContentSideInsetPx() noexcept
	{
		// Match the simple-plugin visual inset while leaving room for edge tabs.
		return ((kCompactEdgeReserveSlotPx + kCompactEdgeReserveWidthPx) / 2) + kCompactEdgeContentGapPx;
	}

	juce::Rectangle<int> makeFooterValueArea (const juce::Rectangle<int>& barBounds, int valueWidthPx)
	{
		return { barBounds.getRight() + 4, barBounds.getY(), valueWidthPx, barBounds.getHeight() };
	}

	juce::Rectangle<int> makeExpandedFooterValueArea (int panelRight, const juce::Rectangle<int>& barBounds)
	{
		return { barBounds.getRight() + 10, barBounds.getY() - 2,
		         juce::jmax (0, panelRight - barBounds.getRight() - 10),
		         barBounds.getHeight() + 4 };
	}

	float expRatioInternalToDisplay (float internalRatio) noexcept
	{
		return juce::jlimit (CABTRAudioProcessor::kExpRatioMin,
		                     CABTRAudioProcessor::kExpRatioMax,
		                     internalRatio);
	}

	float expRatioDisplayToInternal (float displayRatio) noexcept
	{
		return juce::jlimit (CABTRAudioProcessor::kExpRatioMin,
		                     CABTRAudioProcessor::kExpRatioMax,
		                     displayRatio);
	}

	float expRatioDisplayToNorm (float displayRatio) noexcept
	{
		const float clamped = expRatioInternalToDisplay (displayRatio);
		const float minLog = std::log10 (CABTRAudioProcessor::kExpRatioMin);
		const float maxLog = std::log10 (CABTRAudioProcessor::kExpRatioMax);
		return juce::jlimit (0.0f, 1.0f, (std::log10 (clamped) - minLog) / (maxLog - minLog));
	}

	float expRatioNormToDisplay (float norm) noexcept
	{
		const float minLog = std::log10 (CABTRAudioProcessor::kExpRatioMin);
		const float maxLog = std::log10 (CABTRAudioProcessor::kExpRatioMax);
		return std::pow (10.0f, minLog + juce::jlimit (0.0f, 1.0f, norm) * (maxLog - minLog));
	}

	juce::String formatExpRatioDisplay (float internalRatio, int decimals = 1)
	{
		return juce::String (expRatioInternalToDisplay (internalRatio), decimals);
	}

	juce::String filterSlopeToText (int slope)
	{
		if (slope <= 0) return "6dB";
		if (slope == 1) return "12dB";
		return "24dB";
	}

	juce::String formatExpTooltip (bool post, float ratio)
	{
		return juce::String (post ? "POST" : "PRE")
		     + " | 1:" + formatExpRatioDisplay (ratio);
	}

	juce::String formatEnvTooltip (float atkMs, float rlsMs)
	{
		auto formatEnvTime = [] (float ms)
		{
			const float clamped = juce::jlimit (CABTRAudioProcessor::kEnvTimeMin,
			                                    CABTRAudioProcessor::kEnvTimeMax,
			                                    ms);
			if (clamped >= 1000.0f)
				return juce::String (clamped * 0.001f, 1) + "s";
			return juce::String (clamped, 1) + "ms";
		};

		return "ATK " + formatEnvTime (atkMs) + " | RLS " + formatEnvTime (rlsMs);
	}


	struct BrowserListFrame final : public juce::Component
	{
		explicit BrowserListFrame (const TRScheme& colours) : scheme (colours) {}

		void setParentRow (bool shouldShow, int rowHeight)
		{
			parentRowVisible = shouldShow;
			parentRowHeight = rowHeight;
			repaint();
		}

		void paint (juce::Graphics& g) override
		{
			g.fillAll (scheme.bg);
			g.setColour (scheme.fg);
			g.drawRect (getLocalBounds(), outlineThickness);

			if (parentRowVisible)
			{
				const int dividerY = outlineThickness + parentRowHeight;
				g.fillRect (outlineThickness, dividerY - 1,
				            juce::jmax (0, getWidth() - (outlineThickness * 2)), 2);
			}
		}

		static constexpr int outlineThickness = 3;

	private:
		TRScheme scheme;
		bool parentRowVisible = false;
		int parentRowHeight = 0;
	};

	static juce::String getCanonicalBrowserPath (const juce::File& file)
	{
		return file.getFullPathName()
			.replaceCharacter ('\\', '/')
			.trimCharactersAtEnd ("/");
	}

	static juce::String getDisplayFolderSuffix()
	{
	   #if JUCE_WINDOWS
		return "\\";
	   #else
		return "/";
	   #endif
	}

	static juce::File getNavigableParentFolder (const juce::File& folder)
	{
		if (! folder.exists() || ! folder.isDirectory())
			return {};

		auto parent = folder.getParentDirectory();
		if (! parent.exists() || ! parent.isDirectory())
			return {};

		if (getCanonicalBrowserPath (parent).equalsIgnoreCase (getCanonicalBrowserPath (folder)))
			return {};

		return parent;
	}

	// File browser list model
	class FileListModel : public juce::ListBoxModel
	{
	public:
		FileListModel (const TRScheme& colours) : scheme (colours) {}

		void setCurrentFolder (const juce::File& folder)
		{
			currentFolder = folder;
			refreshFileList();
		}

		void refreshFileList()
		{
			items.clear();

			if (! currentFolder.exists() || ! currentFolder.isDirectory())
				return;

			// Add subdirectories - with validation
			for (const auto& entry : juce::RangedDirectoryIterator (currentFolder, false, "*", juce::File::findDirectories))
			{
				auto dir = entry.getFile();
				// Only add if directory is accessible
				if (dir.exists() && dir.isDirectory())
				{
					items.add ({ true, dir, dir.getFileName() });
				}
			}

			// Add audio files - with validation
			const juce::String pattern = "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg;*.ir";
			juce::StringArray extensions;
			extensions.addTokens (pattern, ";", "");

			for (const auto& ext : extensions)
			{
				for (const auto& entry : juce::RangedDirectoryIterator (currentFolder, false, ext, juce::File::findFiles))
				{
					auto file = entry.getFile();
					// Only add if file exists and has content
					if (file.existsAsFile() && file.getSize() > 0)
					{
						items.add ({ false, file, file.getFileName() });
					}
				}
			}
		}

		int getNumRows() override
		{
			return items.size();
		}

		void paintListBoxItem (int rowNumber, juce::Graphics& g, int width, int height, bool rowIsSelected) override
		{
			if (rowNumber < 0 || rowNumber >= items.size())
				return;

			auto& item = items.getReference (rowNumber);

			juce::String displayText = item.displayName;
			if (item.isDirectory)
				displayText += getDisplayFolderSuffix();

			TR::drawLoaderBrowserListItem (g, scheme, displayText, width, height, rowIsSelected);
		}

		void listBoxItemClicked (int row, const juce::MouseEvent&) override
		{
			if (row < 0 || row >= items.size())
				return;

			selectedRow = row;
		}

		void listBoxItemDoubleClicked (int row, const juce::MouseEvent&) override
		{
			if (row < 0 || row >= items.size())
				return;

			auto& item = items.getReference (row);

			// Validate item before proceeding
			if (! item.file.exists())
				return;

			if (item.isDirectory && item.file.isDirectory())
			{
				// Navigate into directory - double check it's accessible
				// CRITICAL: Copy the File BEFORE passing to callback
				// to avoid reference invalidation if items array is modified
				if (onNavigateInto)
				{
					juce::File folderCopy = item.file;
					onNavigateInto (folderCopy);
				}
			}
			else if (! item.isDirectory && item.file.existsAsFile())
			{
				// Select file - copy before passing
				if (onFileSelected)
				{
					juce::File fileCopy = item.file;
					onFileSelected (fileCopy);
				}
			}
		}

		juce::File getSelectedFile() const
		{
			if (selectedRow >= 0 && selectedRow < items.size())
			{
				auto& item = items.getReference (selectedRow);
				if (! item.isDirectory)
					return item.file;
			}
			return {};
		}

		bool selectedIsDirectory() const
		{
			if (selectedRow >= 0 && selectedRow < items.size())
				return items.getReference (selectedRow).isDirectory;
			return false;
		}

		std::function<void(const juce::File&)> onNavigateInto;
		std::function<void(const juce::File&)> onFileSelected;

		juce::File currentFolder;
		int selectedRow = -1;

		struct Item
		{
			bool isDirectory;
			juce::File file;
			juce::String displayName;
		};

		juce::Array<Item> items;

	private:
		TRScheme scheme;
	};
}

// ============================================================================
//  Slider type identifiers (mirrors SAT-TR pattern; values are arbitrary)
// ============================================================================
namespace BarSliderType { enum { HpFreq, LpFreq, Input, Output, Tilt, Start, End, Size, Offset, Pan, Fred, Pos, Reso, Variation, Mix, GlobalMix, GlobalOutput, LimThreshold }; }

// ============================================================================
//  kLoaderParams — per-loader parameter ID tables
// ============================================================================
const CABTRAudioProcessorEditor::LoaderParamIds CABTRAudioProcessorEditor::kLoaderParams[3] =
{
	{ // A
		CABTRAudioProcessor::kParamEnableA,
		CABTRAudioProcessor::kParamLoaderTypeA,
		CABTRAudioProcessor::kParamHpFreqA, CABTRAudioProcessor::kParamLpFreqA, CABTRAudioProcessor::kParamInA, CABTRAudioProcessor::kParamOutA, CABTRAudioProcessor::kParamTiltA,
		CABTRAudioProcessor::kParamHpOnA, CABTRAudioProcessor::kParamLpOnA, CABTRAudioProcessor::kParamHpSlopeA, CABTRAudioProcessor::kParamLpSlopeA,
		CABTRAudioProcessor::kParamStartA, CABTRAudioProcessor::kParamEndA, CABTRAudioProcessor::kParamSizeA,
		CABTRAudioProcessor::kParamOffsetA, CABTRAudioProcessor::kParamPanA, CABTRAudioProcessor::kParamFredA, CABTRAudioProcessor::kParamPosA, CABTRAudioProcessor::kParamResoA,
		CABTRAudioProcessor::kParamVariationA,
		CABTRAudioProcessor::kParamInvA, CABTRAudioProcessor::kParamNormA, CABTRAudioProcessor::kParamEnvA, CABTRAudioProcessor::kParamEnvAtkA, CABTRAudioProcessor::kParamEnvRlsA,
		CABTRAudioProcessor::kParamRvsA, CABTRAudioProcessor::kParamExpA, CABTRAudioProcessor::kParamChaosA, CABTRAudioProcessor::kParamChaosFilterA,
		CABTRAudioProcessor::kParamExpOrderA, CABTRAudioProcessor::kParamExpRatioA, CABTRAudioProcessor::kParamExpThreshA, CABTRAudioProcessor::kParamExpKneeA,
		CABTRAudioProcessor::kParamExpAtkA, CABTRAudioProcessor::kParamExpRelA, CABTRAudioProcessor::kParamExpScHpA, CABTRAudioProcessor::kParamExpScLpA,
		CABTRAudioProcessor::kParamExpScHpOnA, CABTRAudioProcessor::kParamExpScLpOnA, CABTRAudioProcessor::kParamExpScHpSlopeA, CABTRAudioProcessor::kParamExpScLpSlopeA,
		CABTRAudioProcessor::kParamExpScGainA,
		CABTRAudioProcessor::kParamChaosAmtA, CABTRAudioProcessor::kParamChaosSpdA,
		CABTRAudioProcessor::kParamChaosAmtFilterA, CABTRAudioProcessor::kParamChaosSpdFilterA,
		CABTRAudioProcessor::kParamModeInA, CABTRAudioProcessor::kParamModeOutA, CABTRAudioProcessor::kParamSumBusA, CABTRAudioProcessor::kParamFilterPosA, CABTRAudioProcessor::kParamMixA
	},
	{ // B
		CABTRAudioProcessor::kParamEnableB,
		CABTRAudioProcessor::kParamLoaderTypeB,
		CABTRAudioProcessor::kParamHpFreqB, CABTRAudioProcessor::kParamLpFreqB, CABTRAudioProcessor::kParamInB, CABTRAudioProcessor::kParamOutB, CABTRAudioProcessor::kParamTiltB,
		CABTRAudioProcessor::kParamHpOnB, CABTRAudioProcessor::kParamLpOnB, CABTRAudioProcessor::kParamHpSlopeB, CABTRAudioProcessor::kParamLpSlopeB,
		CABTRAudioProcessor::kParamStartB, CABTRAudioProcessor::kParamEndB, CABTRAudioProcessor::kParamSizeB,
		CABTRAudioProcessor::kParamOffsetB, CABTRAudioProcessor::kParamPanB, CABTRAudioProcessor::kParamFredB, CABTRAudioProcessor::kParamPosB, CABTRAudioProcessor::kParamResoB,
		CABTRAudioProcessor::kParamVariationB,
		CABTRAudioProcessor::kParamInvB, CABTRAudioProcessor::kParamNormB, CABTRAudioProcessor::kParamEnvB, CABTRAudioProcessor::kParamEnvAtkB, CABTRAudioProcessor::kParamEnvRlsB,
		CABTRAudioProcessor::kParamRvsB, CABTRAudioProcessor::kParamExpB, CABTRAudioProcessor::kParamChaosB, CABTRAudioProcessor::kParamChaosFilterB,
		CABTRAudioProcessor::kParamExpOrderB, CABTRAudioProcessor::kParamExpRatioB, CABTRAudioProcessor::kParamExpThreshB, CABTRAudioProcessor::kParamExpKneeB,
		CABTRAudioProcessor::kParamExpAtkB, CABTRAudioProcessor::kParamExpRelB, CABTRAudioProcessor::kParamExpScHpB, CABTRAudioProcessor::kParamExpScLpB,
		CABTRAudioProcessor::kParamExpScHpOnB, CABTRAudioProcessor::kParamExpScLpOnB, CABTRAudioProcessor::kParamExpScHpSlopeB, CABTRAudioProcessor::kParamExpScLpSlopeB,
		CABTRAudioProcessor::kParamExpScGainB,
		CABTRAudioProcessor::kParamChaosAmtB, CABTRAudioProcessor::kParamChaosSpdB,
		CABTRAudioProcessor::kParamChaosAmtFilterB, CABTRAudioProcessor::kParamChaosSpdFilterB,
		CABTRAudioProcessor::kParamModeInB, CABTRAudioProcessor::kParamModeOutB, CABTRAudioProcessor::kParamSumBusB, CABTRAudioProcessor::kParamFilterPosB, CABTRAudioProcessor::kParamMixB
	},
	{ // C
		CABTRAudioProcessor::kParamEnableC,
		CABTRAudioProcessor::kParamLoaderTypeC,
		CABTRAudioProcessor::kParamHpFreqC, CABTRAudioProcessor::kParamLpFreqC, CABTRAudioProcessor::kParamInC, CABTRAudioProcessor::kParamOutC, CABTRAudioProcessor::kParamTiltC,
		CABTRAudioProcessor::kParamHpOnC, CABTRAudioProcessor::kParamLpOnC, CABTRAudioProcessor::kParamHpSlopeC, CABTRAudioProcessor::kParamLpSlopeC,
		CABTRAudioProcessor::kParamStartC, CABTRAudioProcessor::kParamEndC, CABTRAudioProcessor::kParamSizeC,
		CABTRAudioProcessor::kParamOffsetC, CABTRAudioProcessor::kParamPanC, CABTRAudioProcessor::kParamFredC, CABTRAudioProcessor::kParamPosC, CABTRAudioProcessor::kParamResoC,
		CABTRAudioProcessor::kParamVariationC,
		CABTRAudioProcessor::kParamInvC, CABTRAudioProcessor::kParamNormC, CABTRAudioProcessor::kParamEnvC, CABTRAudioProcessor::kParamEnvAtkC, CABTRAudioProcessor::kParamEnvRlsC,
		CABTRAudioProcessor::kParamRvsC, CABTRAudioProcessor::kParamExpC, CABTRAudioProcessor::kParamChaosC, CABTRAudioProcessor::kParamChaosFilterC,
		CABTRAudioProcessor::kParamExpOrderC, CABTRAudioProcessor::kParamExpRatioC, CABTRAudioProcessor::kParamExpThreshC, CABTRAudioProcessor::kParamExpKneeC,
		CABTRAudioProcessor::kParamExpAtkC, CABTRAudioProcessor::kParamExpRelC, CABTRAudioProcessor::kParamExpScHpC, CABTRAudioProcessor::kParamExpScLpC,
		CABTRAudioProcessor::kParamExpScHpOnC, CABTRAudioProcessor::kParamExpScLpOnC, CABTRAudioProcessor::kParamExpScHpSlopeC, CABTRAudioProcessor::kParamExpScLpSlopeC,
		CABTRAudioProcessor::kParamExpScGainC,
		CABTRAudioProcessor::kParamChaosAmtC, CABTRAudioProcessor::kParamChaosSpdC,
		CABTRAudioProcessor::kParamChaosAmtFilterC, CABTRAudioProcessor::kParamChaosSpdFilterC,
		CABTRAudioProcessor::kParamModeInC, CABTRAudioProcessor::kParamModeOutC, CABTRAudioProcessor::kParamSumBusC, CABTRAudioProcessor::kParamFilterPosC, CABTRAudioProcessor::kParamMixC
	}
};

// ============================================================================
//  getLoaderRefs — returns per-loader UI component references
// ============================================================================
CABTRAudioProcessorEditor::LoaderRefs CABTRAudioProcessorEditor::getLoaderRefs (int i)
{
	switch (i)
	{
		case 1: return { enableButtonB,   loaderTypeComboB, browseButtonB, fileDisplayB,
		                 hpFreqSliderB,  lpFreqSliderB,  inSliderB,  outSliderB,  tiltSliderB,
		                 startSliderB,   endSliderB,     sizeSliderB, offsetSliderB, panSliderB, fredSliderB, posSliderB, resoSliderB, variationSliderB,
		                 invButtonB, normButtonB, envButtonB, rvsButtonB, expButtonB, chaosButtonB, chaosFilterButtonB,
		                 envDisplayB, chaosDisplayB, chaosFilterDisplayB, expDisplayB,
		                 modeInComboB, modeOutComboB, sumBusComboB, filterPosComboB, filterBarB_, mixSliderB };
		case 2: return { enableButtonC,   loaderTypeComboC, browseButtonC, fileDisplayC,
		                 hpFreqSliderC,  lpFreqSliderC,  inSliderC,  outSliderC,  tiltSliderC,
		                 startSliderC,   endSliderC,     sizeSliderC, offsetSliderC, panSliderC, fredSliderC, posSliderC, resoSliderC, variationSliderC,
		                 invButtonC, normButtonC, envButtonC, rvsButtonC, expButtonC, chaosButtonC, chaosFilterButtonC,
		                 envDisplayC, chaosDisplayC, chaosFilterDisplayC, expDisplayC,
		                 modeInComboC, modeOutComboC, sumBusComboC, filterPosComboC, filterBarC_, mixSliderC };
		default: return { enableButtonA,   loaderTypeComboA, browseButtonA, fileDisplayA,
		                  hpFreqSliderA,  lpFreqSliderA,  inSliderA,  outSliderA,  tiltSliderA,
		                  startSliderA,   endSliderA,     sizeSliderA, offsetSliderA, panSliderA, fredSliderA, posSliderA, resoSliderA, variationSliderA,
		                  invButtonA, normButtonA, envButtonA, rvsButtonA, expButtonA, chaosButtonA, chaosFilterButtonA,
		                  envDisplayA, chaosDisplayA, chaosFilterDisplayA, expDisplayA,
		                  modeInComboA, modeOutComboA, sumBusComboA, filterPosComboA, filterBarA_, mixSliderA };
	}
}

TR::LoaderPanelSpec CABTRAudioProcessorEditor::describeLoaderPanelSpec (int index)
{
	auto r = getLoaderRefs (index);
	auto& clear = index == 1 ? irClearButtonB : (index == 2 ? irClearButtonC : irClearButtonA);

	TR::LoaderPanelSpec spec;
	spec.kind = TR::LoaderPanelKind::Cab;
	spec.loaderIndex = juce::jlimit (0, 2, index);

	spec.rows.push_back (TR::loaderPanelRow (TR::LoaderPanelView::collapsedMain, TR::LoaderPanelRowKind::header, "cab-header",
		{ TR::loaderPanelComponent (TR::LoaderPanelComponentRole::enable, r.enableBtn, "enable"),
		  TR::loaderPanelComponent (TR::LoaderPanelComponentRole::type, r.loaderType, "loaderType") }));
	spec.rows.push_back (TR::loaderPanelRow (TR::LoaderPanelView::collapsedMain, TR::LoaderPanelRowKind::file, "cab-file",
		{ TR::loaderPanelComponent (TR::LoaderPanelComponentRole::fileDisplay, r.fileDisp, "fileDisplay"),
		  TR::loaderPanelComponent (TR::LoaderPanelComponentRole::clear, clear, "clear") }));
	spec.rows.push_back (TR::loaderPanelRow (TR::LoaderPanelView::collapsedMain, TR::LoaderPanelRowKind::buttonStrip, "cab-button-strip",
		{ TR::loaderPanelComponent (TR::LoaderPanelComponentRole::fileBrowse, r.browseBtn, "browse"),
		  TR::loaderPanelComponent (TR::LoaderPanelComponentRole::inv, r.inv, "inv"),
		  TR::loaderPanelComponent (TR::LoaderPanelComponentRole::norm, r.norm, "norm"),
		  TR::loaderPanelComponent (TR::LoaderPanelComponentRole::env, r.env, "env"),
		  TR::loaderPanelComponent (TR::LoaderPanelComponentRole::reverse, r.rvs, "rvs"),
		  TR::loaderPanelComponent (TR::LoaderPanelComponentRole::exp, r.exp, "exp"),
		  TR::loaderPanelComponent (TR::LoaderPanelComponentRole::chaos, r.chaos, "chaos"),
		  TR::loaderPanelComponent (TR::LoaderPanelComponentRole::chaosFilter, r.chaosFilter, "chaosFilter") }));
	spec.rows.push_back (TR::loaderPanelRow (TR::LoaderPanelView::collapsedMain, TR::LoaderPanelRowKind::toggleBar, "cab-toggle-bar",
		{ TR::loaderPanelComponent (TR::LoaderPanelComponentRole::filter, r.filterBar, "filterBar") }));
	spec.rows.push_back (TR::loaderPanelRow (TR::LoaderPanelView::collapsedMain, TR::LoaderPanelRowKind::sliderSingle, "cab-mix",
		{ TR::loaderPanelComponent (TR::LoaderPanelComponentRole::mix, r.mix, "mix") }));

	spec.rows.push_back (TR::loaderPanelRow (TR::LoaderPanelView::expandedIo, TR::LoaderPanelRowKind::sliderPair, "cab-hp-lp",
		{ TR::loaderPanelComponent (TR::LoaderPanelComponentRole::hp, r.hp, "hp"),
		  TR::loaderPanelComponent (TR::LoaderPanelComponentRole::lp, r.lp, "lp") }));
	spec.rows.push_back (TR::loaderPanelRow (TR::LoaderPanelView::expandedIo, TR::LoaderPanelRowKind::sliderPair, "cab-in-out",
		{ TR::loaderPanelComponent (TR::LoaderPanelComponentRole::in, r.in, "in"),
		  TR::loaderPanelComponent (TR::LoaderPanelComponentRole::out, r.out, "out") }));
	spec.rows.push_back (TR::loaderPanelRow (TR::LoaderPanelView::expandedIo, TR::LoaderPanelRowKind::sliderSingle, "cab-tilt",
		{ TR::loaderPanelComponent (TR::LoaderPanelComponentRole::tilt, r.tilt, "tilt") }));
	spec.rows.push_back (TR::loaderPanelRow (TR::LoaderPanelView::expandedIo, TR::LoaderPanelRowKind::sliderPair, "cab-start-end",
		{ TR::loaderPanelComponent (TR::LoaderPanelComponentRole::start, r.start, "start"),
		  TR::loaderPanelComponent (TR::LoaderPanelComponentRole::end, r.end, "end") }));
	spec.rows.push_back (TR::loaderPanelRow (TR::LoaderPanelView::expandedIo, TR::LoaderPanelRowKind::sliderPair, "cab-size-offset",
		{ TR::loaderPanelComponent (TR::LoaderPanelComponentRole::size, r.size, "size"),
		  TR::loaderPanelComponent (TR::LoaderPanelComponentRole::offset, r.offset, "offset") }));
	spec.rows.push_back (TR::loaderPanelRow (TR::LoaderPanelView::expandedIo, TR::LoaderPanelRowKind::sliderPair, "cab-pan-fred",
		{ TR::loaderPanelComponent (TR::LoaderPanelComponentRole::pan, r.pan, "pan"),
		  TR::loaderPanelComponent (TR::LoaderPanelComponentRole::fred, r.fred, "fred") }));
	spec.rows.push_back (TR::loaderPanelRow (TR::LoaderPanelView::expandedIo, TR::LoaderPanelRowKind::sliderPair, "cab-pos-reso",
		{ TR::loaderPanelComponent (TR::LoaderPanelComponentRole::pos, r.pos, "pos"),
		  TR::loaderPanelComponent (TR::LoaderPanelComponentRole::reso, r.reso, "reso") }));
	spec.rows.push_back (TR::loaderPanelRow (TR::LoaderPanelView::expandedIo, TR::LoaderPanelRowKind::sliderSingle, "cab-variation",
		{ TR::loaderPanelComponent (TR::LoaderPanelComponentRole::variation, r.variation, "variation") }));
	spec.rows.push_back (TR::loaderPanelRow (TR::LoaderPanelView::expandedIo, TR::LoaderPanelRowKind::toggleRow, "cab-labels",
		{ TR::loaderPanelComponent (TR::LoaderPanelComponentRole::chaosLabel, r.chaosDisp, "chaosLabel"),
		  TR::loaderPanelComponent (TR::LoaderPanelComponentRole::chaosFilterLabel, r.chaosFilterDisp, "chaosFilterLabel"),
		  TR::loaderPanelComponent (TR::LoaderPanelComponentRole::envLabel, r.envDisp, "envLabel"),
		  TR::loaderPanelComponent (TR::LoaderPanelComponentRole::expLabel, r.expDisp, "expLabel") }));
	spec.rows.push_back (TR::loaderPanelRow (TR::LoaderPanelView::expandedIo, TR::LoaderPanelRowKind::comboGrid, "cab-routing",
		{ TR::loaderPanelComponent (TR::LoaderPanelComponentRole::modeIn, r.modeIn, "modeIn"),
		  TR::loaderPanelComponent (TR::LoaderPanelComponentRole::modeOut, r.modeOut, "modeOut"),
		  TR::loaderPanelComponent (TR::LoaderPanelComponentRole::sumBus, r.sumBus, "sumBus"),
		  TR::loaderPanelComponent (TR::LoaderPanelComponentRole::filterPos, r.filterPos, "filterPos") }));
	spec.rows.push_back (TR::loaderPanelRow (TR::LoaderPanelView::expandedIo, TR::LoaderPanelRowKind::filterBar, "cab-filter",
		{ TR::loaderPanelComponent (TR::LoaderPanelComponentRole::filter, r.filterBar, "filter") }));
	spec.rows.push_back (TR::loaderPanelRow (TR::LoaderPanelView::expandedIo, TR::LoaderPanelRowKind::sliderSingle, "cab-expanded-mix",
		{ TR::loaderPanelComponent (TR::LoaderPanelComponentRole::mix, r.mix, "mix") }));

	return spec;
}

// ============================================================================
//  getAttachRefs — returns per-loader parameter attachment references
// ============================================================================
CABTRAudioProcessorEditor::AttachRefs CABTRAudioProcessorEditor::getAttachRefs (int i)
{
	switch (i)
	{
		case 1: return { enableAttachB,       loaderTypeAttachB,
		                 hpFreqAttachB,       lpFreqAttachB,       inAttachB,       outAttachB,       tiltAttachB,
		                 startAttachB,        endAttachB,          sizeAttachB,     offsetAttachB,    panAttachB,
		                 fredAttachB,         posAttachB,          resoAttachB,     variationAttachB,
		                 invAttachB,          normAttachB,         envAttachB,      rvsAttachB,      expAttachB,      chaosAttachB, chaosFilterAttachB,
		                 modeInAttachB,       modeOutAttachB,      sumBusAttachB,   filterPosAttachB,
		                 mixAttachB };
		case 2: return { enableAttachC,       loaderTypeAttachC,
		                 hpFreqAttachC,       lpFreqAttachC,       inAttachC,       outAttachC,       tiltAttachC,
		                 startAttachC,        endAttachC,          sizeAttachC,     offsetAttachC,    panAttachC,
		                 fredAttachC,         posAttachC,          resoAttachC,     variationAttachC,
		                 invAttachC,          normAttachC,         envAttachC,      rvsAttachC,      expAttachC,      chaosAttachC, chaosFilterAttachC,
		                 modeInAttachC,       modeOutAttachC,      sumBusAttachC,   filterPosAttachC,
		                 mixAttachC };
		default: return { enableAttachA,       loaderTypeAttachA,
		                  hpFreqAttachA,       lpFreqAttachA,       inAttachA,       outAttachA,       tiltAttachA,
		                  startAttachA,        endAttachA,          sizeAttachA,     offsetAttachA,    panAttachA,
		                  fredAttachA,         posAttachA,          resoAttachA,     variationAttachA,
		                  invAttachA,          normAttachA,         envAttachA,      rvsAttachA,      expAttachA,      chaosAttachA, chaosFilterAttachA,
		                  modeInAttachA,       modeOutAttachA,      sumBusAttachA,   filterPosAttachA,
		                  mixAttachA };
	}
}

// ============================================================================
//  setupLoaderUI — per-loader component initialisation
// ============================================================================
void CABTRAudioProcessorEditor::setupLoaderUI (int loaderIndex, LoaderRefs r,
                                                const char* chaosAmtId, const char* chaosSpdId)
{
	const juce::String suffix = juce::String (loaderIndex == 0 ? "A" : loaderIndex == 1 ? "B" : "C");

	addAndMakeVisible (r.enableBtn);
	r.enableBtn.setButtonText ("ENABLE " + suffix);
	r.enableBtn.addListener (this);

	using ST = int;
	auto setupSlider = [this] (BarSlider& slider, ST type) {
		addAndMakeVisible (slider);
		slider.setOwner (this);
		slider.setType (type);
		setupBar (slider);
		slider.addListener (this);
	};

	setupSlider (r.hp,         BarSliderType::HpFreq);
	setupSlider (r.lp,         BarSliderType::LpFreq);
	setupSlider (r.in,         BarSliderType::Input);
	setupSlider (r.out,        BarSliderType::Output);
	setupSlider (r.tilt,       BarSliderType::Tilt);
	setupSlider (r.start,      BarSliderType::Start);
	setupSlider (r.end,        BarSliderType::End);
	setupSlider (r.size,       BarSliderType::Size);
	setupSlider (r.offset,     BarSliderType::Offset);
	r.offset.setAllowNumericPopup (false);
	setupSlider (r.pan,        BarSliderType::Pan);
	setupSlider (r.fred,       BarSliderType::Fred);
	setupSlider (r.pos,        BarSliderType::Pos);
	setupSlider (r.reso,       BarSliderType::Reso);
	setupSlider (r.variation,  BarSliderType::Variation);

	// Toggle buttons
	addAndMakeVisible (r.inv);   r.inv.setButtonText ("INV");   r.inv.addListener (this);
	addAndMakeVisible (r.norm);  r.norm.setButtonText ("NORM"); r.norm.addListener (this);
	addAndMakeVisible (r.env);   r.env.setButtonText ("ENV");   r.env.addListener (this);
	addAndMakeVisible (r.rvs);   r.rvs.setButtonText ("RVS");   r.rvs.addListener (this);
	r.inv.setTooltip ({}); r.norm.setTooltip ({}); r.env.setTooltip ({}); r.rvs.setTooltip ({});

	addAndMakeVisible (r.chaos); r.chaos.setButtonText ("CHSD"); r.chaos.addListener (this);
	r.chaos.addMouseListener (this, false);
	addAndMakeVisible (r.chaosFilter); r.chaosFilter.setButtonText ("CHSF"); r.chaosFilter.addListener (this);
	r.chaosFilter.addMouseListener (this, false);

	// Chaos/Envelope/Expander display labels
	{
		const auto& ids = kLoaderParams[juce::jlimit (0, 2, loaderIndex)];
		const float savedAmtD = audioProcessor.getValueTreeState().getRawParameterValue (chaosAmtId)->load();
		const float savedSpdD = audioProcessor.getValueTreeState().getRawParameterValue (chaosSpdId)->load();
		const float savedAmtF = audioProcessor.getValueTreeState().getRawParameterValue (ids.chaosAmtFilter)->load();
		const float savedSpdF = audioProcessor.getValueTreeState().getRawParameterValue (ids.chaosSpdFilter)->load();

		r.chaos.setTooltip ({});
		r.chaosFilter.setTooltip ({});
		r.chaosDisp.setText ("", juce::dontSendNotification);
		r.chaosDisp.setInterceptsMouseClicks (true, false);
		r.chaosDisp.addMouseListener (this, false);
		r.chaosDisp.setTooltip (formatChaosTooltip (savedAmtD, savedSpdD));
		r.chaosDisp.setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
		r.chaosDisp.setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
		r.chaosDisp.setOpaque (false);
		addAndMakeVisible (r.chaosDisp);

		r.chaosFilterDisp.setText ("", juce::dontSendNotification);
		r.chaosFilterDisp.setInterceptsMouseClicks (true, false);
		r.chaosFilterDisp.addMouseListener (this, false);
		r.chaosFilterDisp.setTooltip (formatChaosTooltip (savedAmtF, savedSpdF));
		r.chaosFilterDisp.setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
		r.chaosFilterDisp.setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
		r.chaosFilterDisp.setOpaque (false);
		addAndMakeVisible (r.chaosFilterDisp);

		// ENV label + tooltip
		const float savedEnvAtk = audioProcessor.getValueTreeState().getRawParameterValue (ids.envAtk)->load();
		const float savedEnvRls = audioProcessor.getValueTreeState().getRawParameterValue (ids.envRls)->load();
		r.env.setTooltip ({});
		r.envDisp.setText ("", juce::dontSendNotification);
		r.envDisp.setInterceptsMouseClicks (true, false);
		r.envDisp.addMouseListener (this, false);
		r.envDisp.setTooltip (formatEnvTooltip (savedEnvAtk, savedEnvRls));
		r.envDisp.setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
		r.envDisp.setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
		r.envDisp.setOpaque (false);
		addAndMakeVisible (r.envDisp);
	}

	// EXP button + label
	addAndMakeVisible (r.exp); r.exp.setButtonText ("EXP"); r.exp.addListener (this);
	r.exp.addMouseListener (this, false);
	{
		const auto& orderParamId = loaderIndex == 0 ? CABTRAudioProcessor::kParamExpOrderA
		                         : loaderIndex == 1 ? CABTRAudioProcessor::kParamExpOrderB
		                                            : CABTRAudioProcessor::kParamExpOrderC;
		const auto& ratioParamId = loaderIndex == 0 ? CABTRAudioProcessor::kParamExpRatioA
		                         : loaderIndex == 1 ? CABTRAudioProcessor::kParamExpRatioB
		                                            : CABTRAudioProcessor::kParamExpRatioC;
		const bool savedOrder = audioProcessor.getValueTreeState().getRawParameterValue (orderParamId)->load() >= 0.5f;
		const float savedRatio = audioProcessor.getValueTreeState().getRawParameterValue (ratioParamId)->load();
		r.exp.setTooltip ({});
		r.expDisp.setText ("", juce::dontSendNotification);
		r.expDisp.setInterceptsMouseClicks (true, false);
		r.expDisp.addMouseListener (this, false);
		r.expDisp.setTooltip (formatExpTooltip (savedOrder, savedRatio));
		r.expDisp.setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
		r.expDisp.setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
		r.expDisp.setOpaque (false);
		addAndMakeVisible (r.expDisp);
	}

	// Mode combos
	auto setupModeCombo = [this] (juce::ComboBox& combo) {
		addAndMakeVisible (combo);
		combo.addItem ("L+R", 1);
		combo.addItem ("M/S", 2);
		combo.addItem ("MID", 3);
		combo.addItem ("SIDE", 4);
		combo.setJustificationType (juce::Justification::centred);
		combo.setLookAndFeel (&lnf);
		combo.addListener (this);
	};
	setupModeCombo (r.modeIn);
	setupModeCombo (r.modeOut);

	addAndMakeVisible (r.sumBus);
	r.sumBus.addItem ("ST", 1);
	r.sumBus.addItem (juce::String (juce::CharPointer_UTF8 ("\xe2\x86\x92")) + "M", 2);
	r.sumBus.addItem (juce::String (juce::CharPointer_UTF8 ("\xe2\x86\x92")) + "S", 3);
	r.sumBus.setJustificationType (juce::Justification::centred);
	r.sumBus.setLookAndFeel (&lnf);
	r.sumBus.addListener (this);

	addAndMakeVisible (r.filterPos);
	r.filterPos.addItem (juce::String::fromUTF8 ("F\xe2\x96\xbc T\xe2\x96\xbc"), 1);
	r.filterPos.addItem (juce::String::fromUTF8 ("F\xe2\x96\xb2 T\xe2\x96\xb2"), 2);
	r.filterPos.addItem (juce::String::fromUTF8 ("F\xe2\x96\xb2 T\xe2\x96\xbc"), 3);
	r.filterPos.addItem (juce::String::fromUTF8 ("F\xe2\x96\xbc T\xe2\x96\xb2"), 4);
	r.filterPos.setJustificationType (juce::Justification::centred);
	r.filterPos.setLookAndFeel (&lnf);
	r.filterPos.addListener (this);

	r.filterBar.setOwner (this, loaderIndex);
	r.filterBar.setScheme (activeScheme);
	addAndMakeVisible (r.filterBar);

	setupSlider (r.mix, BarSliderType::Mix);

	// Loader type combo
	addAndMakeVisible (r.loaderType);
	r.loaderType.addItem ("CLEAN", 1);
	r.loaderType.addItem ("IR",    2);
	r.loaderType.setJustificationType (juce::Justification::centred);
	r.loaderType.setLookAndFeel (&lnf);
	r.loaderType.addListener (this);

	// IR file browse + label
	addAndMakeVisible (r.browseBtn);
	r.browseBtn.setButtonText ("...");
	r.browseBtn.setOwner (this, loaderIndex);
	r.browseBtn.setLookAndFeel (&lnf);
	r.browseBtn.addListener (this);
	r.browseBtn.setColour (juce::TextButton::buttonColourId, activeScheme.bg);
	r.browseBtn.setTooltip ("No file loaded");

	addAndMakeVisible (r.fileDisp);
	r.fileDisp.setOwner (this, loaderIndex);
	TR::configureLoaderFileLabel (r.fileDisp, activeScheme, "No file loaded", "Drop or browse a .wav IR");

	TR::LoaderClearButton* clearButtons[] = { &irClearButtonA, &irClearButtonB, &irClearButtonC };
	auto& irClear = *clearButtons[juce::jlimit (0, 2, loaderIndex)];
	addAndMakeVisible (irClear);
	irClear.setScheme (activeScheme);
	irClear.addListener (this);
	irClear.setTooltip ("Clear IR");
	irClear.setVisible (false);
}

// ============================================================================
//  createLoaderAttachments — parameter attachment wiring
// ============================================================================
void CABTRAudioProcessorEditor::createLoaderAttachments (juce::AudioProcessorValueTreeState& params,
                                                          int loaderIndex,
                                                          LoaderRefs ui, AttachRefs a)
{
	const auto& ids = kLoaderParams[juce::jlimit (0, 2, loaderIndex)];

	a.enableAtt     = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>   (params, ids.enable,     ui.enableBtn);
	a.loaderTypeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (params, ids.loaderType, ui.loaderType);
	a.hpAtt       = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>   (params, ids.hpFreq,    ui.hp);
	a.lpAtt       = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>   (params, ids.lpFreq,    ui.lp);
	a.inAtt       = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>   (params, ids.in,        ui.in);
	a.outAtt      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>   (params, ids.out,       ui.out);
	a.tiltAtt     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>   (params, ids.tilt,      ui.tilt);
	a.startAtt    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>   (params, ids.start,     ui.start);
	a.endAtt      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>   (params, ids.end,       ui.end);
	a.sizeAtt     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>   (params, ids.size,      ui.size);
	a.offsetAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>   (params, ids.offset,    ui.offset);
	a.panAtt      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>   (params, ids.pan,       ui.pan);
	a.fredAtt     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>   (params, ids.fred,      ui.fred);
	a.posAtt      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>   (params, ids.pos,       ui.pos);
	a.resoAtt     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>   (params, ids.reso,      ui.reso);
	a.variationAtt= std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>   (params, ids.variation, ui.variation);
	a.invAtt      = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>   (params, ids.inv,       ui.inv);
	a.normAtt     = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>   (params, ids.norm,      ui.norm);
	a.envAtt      = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>   (params, ids.env,       ui.env);
	a.rvsAtt      = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>   (params, ids.rvs,       ui.rvs);
	a.expAtt      = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>   (params, ids.exp,       ui.exp);
	a.chaosAtt      = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (params, ids.chaos,       ui.chaos);
	a.chaosFilterAtt= std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (params, ids.chaosFilter, ui.chaosFilter);
	a.modeInAtt   = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (params, ids.modeIn,    ui.modeIn);
	a.modeOutAtt  = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (params, ids.modeOut,   ui.modeOut);
	a.sumBusAtt   = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (params, ids.sumBus,    ui.sumBus);
	a.filterPosAtt= std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (params, ids.filterPos, ui.filterPos);
	a.mixAtt      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>   (params, ids.mix,       ui.mix);

	ui.hp.setSkewFactor (0.35);
	ui.lp.setSkewFactor (0.35);
	ui.in.setSkewFactor (CABTRAudioProcessor::kGainSkew);
	ui.out.setSkewFactor (CABTRAudioProcessor::kGainSkew);
}

// ============================================================================
//  Constructor
// ============================================================================
CABTRAudioProcessorEditor::CABTRAudioProcessorEditor (CABTRAudioProcessor& p)
	: AudioProcessorEditor (&p), audioProcessor (p)
{
	setOpaque (true);
	setBufferedToImage (true);
	setLookAndFeel (&lnf);

	for (int i = 0; i < 3; ++i)
		setupLoaderUI (i, getLoaderRefs (i), kLoaderParams[i].chaosAmt, kLoaderParams[i].chaosSpd);

	addAndMakeVisible (routeCombo);
	routeCombo.addItem ("A>B>C", 1);
	routeCombo.addItem ("A|B|C", 2);
	routeCombo.addItem ("A>B|C", 3);
	routeCombo.addItem ("A|B>C", 4);
	routeCombo.addItem ("(A|B)>C", 5);
	routeCombo.addItem ("A>(B|C)", 6);
	routeCombo.setJustificationType (juce::Justification::centred);
	routeCombo.setLookAndFeel (&lnf);
	routeCombo.addListener (this);

	addAndMakeVisible (matchCombo);
	matchCombo.addItem ("x1", 1);
	matchCombo.addItem ("x2", 2);
	matchCombo.addItem ("x4", 3);
	matchCombo.addItem ("x8", 4);
	matchCombo.addItem ("x16", 5);
	matchCombo.setJustificationType (juce::Justification::centred);
	matchCombo.setLookAndFeel (&lnf);

	addAndMakeVisible (trimCombo);
	trimCombo.addItem ("Off", 1);
	trimCombo.addItem ("0 dB", 2);
	trimCombo.addItem ("-3 dB", 3);
	trimCombo.addItem ("-6 dB", 4);
	trimCombo.addItem ("-12 dB", 5);
	trimCombo.addItem ("-18 dB", 6);
	trimCombo.setJustificationType (juce::Justification::centred);
	trimCombo.setLookAndFeel (&lnf);

	addAndMakeVisible (globalMixSlider);
	globalMixSlider.setOwner (this);
	globalMixSlider.setType (BarSliderType::GlobalMix);
	setupBar (globalMixSlider);
	globalMixSlider.addListener (this);

	addAndMakeVisible (dualMixBar_);
	dualMixBar_.setOwner (this);
	dualMixBar_.setVisible (false);

	addAndMakeVisible (mixModeCombo);
	mixModeCombo.addItem ("INSERT", 1);
	mixModeCombo.addItem ("SEND",   2);
	mixModeCombo.setJustificationType (juce::Justification::centred);
	mixModeCombo.setLookAndFeel (&lnf);

	addAndMakeVisible (globalOutputSlider);
	globalOutputSlider.setOwner (this);
	globalOutputSlider.setType (BarSliderType::GlobalOutput);
	setupBar (globalOutputSlider);
	globalOutputSlider.setSkewFactor (CABTRAudioProcessor::kGainSkew);
	globalOutputSlider.addListener (this);

	addAndMakeVisible (limThresholdSlider);
	limThresholdSlider.setOwner (this);
	limThresholdSlider.setType (BarSliderType::LimThreshold);
	setupBar (limThresholdSlider);
	limThresholdSlider.addListener (this);

	addAndMakeVisible (limModeCombo);
	limModeCombo.addItem ("NONE",   1);
	limModeCombo.addItem ("WET",    2);
	limModeCombo.addItem ("GLOBAL", 3);
	limModeCombo.setJustificationType (juce::Justification::centred);
	limModeCombo.setLookAndFeel (&lnf);

	addAndMakeVisible (invPolCombo);
	invPolCombo.addItem ("NONE",   1);
	invPolCombo.addItem ("WET",    2);
	invPolCombo.addItem ("GLOBAL", 3);
	invPolCombo.setJustificationType (juce::Justification::centred);
	invPolCombo.setLookAndFeel (&lnf);

	addAndMakeVisible (invStrCombo);
	invStrCombo.addItem ("NONE",   1);
	invStrCombo.addItem ("WET",    2);
	invStrCombo.addItem ("GLOBAL", 3);
	invStrCombo.setJustificationType (juce::Justification::centred);
	invStrCombo.setLookAndFeel (&lnf);

	addAndMakeVisible (alignButton);
	alignButton.setButtonText ("ALIGN");
	alignButton.setRightClickTextOnly (true);
	alignButton.onRightClick = [this]()
	{
		audioProcessor.setDryAlignModeEnabled (! audioProcessor.isDryAlignModeEnabled());
		updateAlignModeUi();
	};
	alignButton.addListener (this);

	auto& params = audioProcessor.getValueTreeState();

	for (int i = 0; i < 3; ++i)
		createLoaderAttachments (params, i, getLoaderRefs (i), getAttachRefs (i));

	routeAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
		params, CABTRAudioProcessor::kParamRoute, routeCombo);
	matchAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
		params, CABTRAudioProcessor::kParamMatch, matchCombo);
	trimAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
		params, CABTRAudioProcessor::kParamTrim, trimCombo);
	mixModeAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
		params, CABTRAudioProcessor::kParamMixMode, mixModeCombo);
	globalMixAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
		params, CABTRAudioProcessor::kParamMix, globalMixSlider);
	globalOutputAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
		params, CABTRAudioProcessor::kParamOutput, globalOutputSlider);
	limThresholdAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
		params, CABTRAudioProcessor::kParamLimThreshold, limThresholdSlider);
	limModeAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
		params, CABTRAudioProcessor::kParamLimMode, limModeCombo);
	invPolAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
		params, CABTRAudioProcessor::kParamInvPol, invPolCombo);
	invStrAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
		params, CABTRAudioProcessor::kParamInvStr, invStrCombo);
	alignAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
		params, CABTRAudioProcessor::kParamAlign, alignButton);
	updateAlignModeUi();

	ioExpandedA_ = audioProcessor.getUiIoExpanded (0);
	ioExpandedB_ = audioProcessor.getUiIoExpanded (1);
	ioExpandedC_ = audioProcessor.getUiIoExpanded (2);
	singleLoaderIoExpanded_ = ioExpandedA_;

	layoutSpec_.ioExpandedA = ioExpandedA_;
	layoutSpec_.ioExpandedB = ioExpandedB_;
	layoutSpec_.ioExpandedC = ioExpandedC_;
	layoutSpec_.singleLoaderIoExpanded = singleLoaderIoExpanded_;

	tooltipWindow = std::make_unique<juce::TooltipWindow> (this, 250);
	tooltipWindow->setLookAndFeel (&lnf);
	tooltipWindow->setAlwaysOnTop (true);
	tooltipWindow->setInterceptsMouseClicks (false, false);

	addChildComponent (promptOverlay);
	promptOverlay.setInterceptsMouseClicks (true, true);

	for (auto* paramId : kUiMirrorParamIds)
		params.addParameterListener (paramId, this);

	paletteState.useCustom = audioProcessor.getUiUseCustomPalette();
	ioFxEnabled      = audioProcessor.getUiIoFxEnabled();
	crtEnabled       = audioProcessor.getUiFxTailEnabled();
	applyCrtState (crtEnabled);
	for (int i = 0; i < TR::LoaderPaletteState::colourCount; ++i)
		paletteState.customColours[(size_t) i] = audioProcessor.getUiCustomPaletteColour (i);

	refreshActivePalette();

	auto barFormatFn = [this](int type, double v) -> juce::String
	{
		switch (type)
		{
			case BarSliderType::HpFreq:
			case BarSliderType::LpFreq:
				return juce::String (v, 1) + " Hz";
			case BarSliderType::Input:
			case BarSliderType::Output:
			case BarSliderType::GlobalOutput:
			case BarSliderType::LimThreshold:
				return formatGainFaderDb ((float) v);
			case BarSliderType::Tilt:
				return juce::String (v, 1) + " dB";
			case BarSliderType::Start:
			case BarSliderType::End:
			case BarSliderType::Offset:
				return formatTimeValue (v);
			case BarSliderType::Size:
			case BarSliderType::Reso:
				return juce::String (juce::roundToInt (v * 100.0)) + "%";
			case BarSliderType::Pan:
			{
				double percent = v * 100.0;
				if (std::abs (percent - 50.0) < 1.0) return "C";
				if (percent < 50.0) return "L" + juce::String (50.0 - percent, 0);
				return "R" + juce::String (percent - 50.0, 0);
			}
			case BarSliderType::Fred: case BarSliderType::Pos:
			case BarSliderType::Mix:  case BarSliderType::GlobalMix:
			case BarSliderType::Variation:
				return juce::String (juce::roundToInt (v * 100.0)) + "%";
			default: break;
		}
		return juce::String (v, 2);
	};

	for (auto* s : { &hpFreqSliderA, &lpFreqSliderA, &inSliderA, &outSliderA, &tiltSliderA,
	                 &startSliderA, &endSliderA, &sizeSliderA, &offsetSliderA, &panSliderA, &fredSliderA, &posSliderA, &resoSliderA, &variationSliderA,
	                 &mixSliderA,
	                 &hpFreqSliderB, &lpFreqSliderB, &inSliderB, &outSliderB, &tiltSliderB,
	                 &startSliderB, &endSliderB, &sizeSliderB, &offsetSliderB, &panSliderB, &fredSliderB, &posSliderB, &resoSliderB, &variationSliderB,
	                 &mixSliderB,
	                 &hpFreqSliderC, &lpFreqSliderC, &inSliderC, &outSliderC, &tiltSliderC,
	                 &startSliderC, &endSliderC, &sizeSliderC, &offsetSliderC, &panSliderC, &fredSliderC, &posSliderC, &resoSliderC, &variationSliderC,
	                 &mixSliderC,
	                 &globalMixSlider, &globalOutputSlider, &limThresholdSlider })
		s->setFormatFn (barFormatFn);

	auto irExtCheck = [](const juce::String& p) { return p.endsWithIgnoreCase (".wav") || p.endsWithIgnoreCase (".aif") || p.endsWithIgnoreCase (".aiff") || p.endsWithIgnoreCase (".flac") || p.endsWithIgnoreCase (".mp3") || p.endsWithIgnoreCase (".ogg") || p.endsWithIgnoreCase (".ir"); };
	auto irLoad = [this](int idx, const juce::String& path) { loadIRFile (path, idx); };
	auto irGetFolder = [this](int idx) -> juce::File& {
		return idx == 1 ? currentFolderB : (idx == 2 ? currentFolderC : currentFolderA);
	};
	auto irDblClick = [this](int idx) { openFileExplorer (idx); };
	for (auto* btn : { &browseButtonA, &browseButtonB, &browseButtonC })
		{ btn->setExtCheckFn (irExtCheck); btn->setLoadFn (irLoad); btn->setGetFolderFn (irGetFolder); }
	for (auto* lbl : { &fileDisplayA, &fileDisplayB, &fileDisplayC })
		{ lbl->setExtCheckFn (irExtCheck); lbl->setLoadFn (irLoad); lbl->setGetFolderFn (irGetFolder); lbl->setDblClickFn (irDblClick); }

	refreshLegendTextCache();
	legendDirty = false;

	const int restoredW = juce::jlimit (getCompactTargetWidthForLoaderCount (kCompactMinVisibleLoaders),
	                                    getCompactTargetWidthForLoaderCount (kCompactMaxVisibleLoaders),
	                                    audioProcessor.getUiEditorWidth());
	const int restoredH = kCompactFixedHeightPx;
	visibleLoaderCount_ = getMaxVisibleLoaderCountForWidth (restoredW);
	firstVisibleLoaderIndex_ = juce::jlimit (0,
	                                         kCompactMaxVisibleLoaders - visibleLoaderCount_,
	                                         audioProcessor.getUiFirstVisibleLoaderIndex());
	if (visibleLoaderCount_ == 1)
	{
		const bool selectedExpanded = firstVisibleLoaderIndex_ == 0 ? ioExpandedA_
		                           : firstVisibleLoaderIndex_ == 1 ? ioExpandedB_
		                           :                                  ioExpandedC_;
		syncSingleLoaderIoExpandedState (selectedExpanded);
	}
	setSize (restoredW, restoredH);
	setResizable (true, true);
	setResizeLimits (getCompactTargetWidthForLoaderCount (kCompactMinVisibleLoaders),
	                 kCompactFixedHeightPx,
	                 getCompactTargetWidthForLoaderCount (kCompactMaxVisibleLoaders),
	                 kCompactFixedHeightPx);

	updateFileDisplayLabels (currentFileA, currentFileB, currentFileC);
	updateLoaderEnabledState (0);
	updateLoaderEnabledState (1);
	updateLoaderEnabledState (2);
}

// ============================================================================
//  Destructor
// ============================================================================
CABTRAudioProcessorEditor::~CABTRAudioProcessorEditor()
{
	TR::dismissEditorOwnedModalPrompts (lnf);
	setPromptOverlayActive (false);
	stopTimer();

	audioProcessor.setUiUseCustomPalette (paletteState.useCustom);
	audioProcessor.setUiFxTailEnabled (crtEnabled);
	audioProcessor.setUiIoFxEnabled (ioFxEnabled);

	setComponentEffect (nullptr);
	setLookAndFeel (nullptr);

	if (tooltipWindow != nullptr)
		tooltipWindow->setLookAndFeel (nullptr);

	invPolCombo.setLookAndFeel (nullptr);
	invStrCombo.setLookAndFeel (nullptr);
	limModeCombo.setLookAndFeel (nullptr);
	mixModeCombo.setLookAndFeel (nullptr);
	loaderTypeComboA.setLookAndFeel (nullptr);
	loaderTypeComboB.setLookAndFeel (nullptr);
	loaderTypeComboC.setLookAndFeel (nullptr);
	browseButtonA.setLookAndFeel (nullptr);
	browseButtonB.setLookAndFeel (nullptr);
	browseButtonC.setLookAndFeel (nullptr);

	setLookAndFeel (nullptr);

	auto& params = audioProcessor.getValueTreeState();
	for (auto* paramId : kUiMirrorParamIds)
		params.removeParameterListener (paramId, this);
}

// ============================================================================
//  paint
// ============================================================================
void CABTRAudioProcessorEditor::paint (juce::Graphics& g)
{
	using namespace TR;

	g.fillAll (activeScheme.bg);
	g.setColour (activeScheme.text);

	if (legendDirty)
	{
		refreshLegendTextCache();
		legendDirty = false;
	}

	{
		TR::drawLoaderHeaderAndVersion (g, activeScheme, "CAB-TR", InfoContent::version,
		                                cachedHeaderTitleX_, getInfoIconArea());

		if (footerExpanded_ && ! cachedFooterTitleArea_.isEmpty())
			TR::drawLoaderFooterTitle (g, activeScheme, cachedFooterTitleArea_);

		auto drawFooterComboLabel = [&] (juce::ComboBox& combo, const juce::String& text)
		{
			TR::drawLoaderComboTopLabel (g, activeScheme, combo, text, lnf.getComboBoxFont (combo));
		};

		drawFooterComboLabel (routeCombo, "ROUTE");
		drawFooterComboLabel (matchCombo, "MTCH");
		drawFooterComboLabel (mixModeCombo, "MIX");

		if (globalMixSlider.isVisible())
		{
			const auto mixBounds = globalMixSlider.getBounds();
			if (! footerExpanded_)
			{
				const auto mixArea = mixBounds.withHeight (16).translated (0, -18);
				TR::drawLoaderSmallTopLabel (g, activeScheme, mixArea, "MIX");
			}
			const int gMixPct = juce::roundToInt (globalMixSlider.getValue() * 100.0);
			if (footerExpanded_)
			{
				const auto valArea = makeExpandedFooterValueArea (cachedFooterPanelArea_.getRight(), mixBounds);
				const auto txt = juce::String (gMixPct) + "%";
				TR::drawLoaderValueLegend (g, activeScheme, valArea, txt + " MIX", txt + " MIX", txt);
			}
			else
			{
				const auto valArea = makeFooterValueArea (mixBounds, kFooterMixValueWidthPx);
				TR::drawLoaderCompactValue (g, activeScheme, valArea, juce::String (gMixPct) + "%");
			}
		}
		else if (dualMixBar_.isVisible())
		{
			const auto mixBounds = dualMixBar_.getBounds();
			if (! footerExpanded_)
			{
				const auto mixArea = mixBounds.withHeight (16).translated (0, -18);
				TR::drawLoaderSmallTopLabel (g, activeScheme, mixArea, "MIX");
			}
			if (footerExpanded_)
			{
				const auto valArea = makeExpandedFooterValueArea (cachedFooterPanelArea_.getRight(), mixBounds);
				TR::drawLoaderValueLegend (g, activeScheme, valArea, cachedMixTextFull + " MIX", cachedMixTextShort + " MIX", cachedMixIntOnly);
			}
			else
			{
				const auto valArea = makeFooterValueArea (mixBounds, kFooterMixValueWidthPx);
				TR::drawLoaderCompactValue (g, activeScheme, valArea, cachedMixIntOnly);
			}
		}

		if (globalOutputSlider.isVisible())
		{
			const auto outBounds = globalOutputSlider.getBounds();
			if (! footerExpanded_)
			{
				const auto outArea = outBounds.withHeight (16).translated (0, -18);
				TR::drawLoaderSmallTopLabel (g, activeScheme, outArea, "OUTPUT");
			}
			const float gOutDb = (float) globalOutputSlider.getValue();
			juce::String outTxt = formatGainFaderDb (gOutDb);
			if (footerExpanded_)
			{
				const auto valArea = makeExpandedFooterValueArea (cachedFooterPanelArea_.getRight(), outBounds);
				TR::drawLoaderValueLegend (g, activeScheme, valArea, outTxt + " OUT", outTxt + " OUT", outTxt);
			}
			else
			{
				const auto valArea = makeFooterValueArea (outBounds, kFooterDbValueWidthPx);
				TR::drawLoaderCompactValue (g, activeScheme, valArea, outTxt);
			}
		}

		if (limThresholdSlider.isVisible())
		{
			const auto limBounds = limThresholdSlider.getBounds();
			if (! footerExpanded_)
			{
				const auto limArea = limBounds.withHeight (16).translated (0, -18);
				TR::drawLoaderSmallTopLabel (g, activeScheme, limArea, "LIM");
			}
			const float limDb = (float) limThresholdSlider.getValue();
			juce::String limTxt = formatGainFaderDb (limDb);
			if (footerExpanded_)
			{
				const auto valArea = makeExpandedFooterValueArea (cachedFooterPanelArea_.getRight(), limBounds);
				TR::drawLoaderValueLegend (g, activeScheme, valArea, limTxt + " LIM", limTxt + " LIM", limTxt);
			}
			else
			{
				const auto valArea = makeFooterValueArea (limBounds, kFooterDbValueWidthPx);
				TR::drawLoaderCompactValue (g, activeScheme, valArea, limTxt);
			}
		}

		drawFooterComboLabel (limModeCombo, "LIMIT");
		drawFooterComboLabel (invPolCombo, "INV POL");
		drawFooterComboLabel (invStrCombo, "INV STR");
	}

	{
		auto drawModeLabels = [&] (juce::ComboBox& modeIn, juce::ComboBox& modeOut, juce::ComboBox& sumBus, juce::ComboBox& filterPos, int loaderIndex)
		{
			if (! modeIn.isVisible()) return;
			const auto refs = getLoaderRefs (loaderIndex);
			const float alpha = refs.enableBtn.getToggleState() ? 1.0f : 0.35f;
			TR::drawLoaderModeRoutingLabels (g, activeScheme, modeIn, modeOut, sumBus, filterPos, alpha);
		};
		if (ioExpandedA_) drawModeLabels (modeInComboA, modeOutComboA, sumBusComboA, filterPosComboA, 0);
		if (ioExpandedB_) drawModeLabels (modeInComboB, modeOutComboB, sumBusComboB, filterPosComboB, 1);
		if (ioExpandedC_) drawModeLabels (modeInComboC, modeOutComboC, sumBusComboC, filterPosComboC, 2);
	}

	{
		if (cachedInfoGearPath.isEmpty())
			updateInfoIconCache();

		TR::drawLoaderInfoGear (g, activeScheme, cachedInfoGearPath, cachedInfoGearHole);
	}

	{
		for (int loader = 0; loader < 3; ++loader)
		{
			auto refs = getLoaderRefs (loader);
			const bool enabled = refs.enableBtn.getToggleState();
			const int colR = columnRight_[loader];

			juce::Slider* loaderSliders[kNumCachedParams] = {
				&refs.hp, &refs.lp, &refs.in, &refs.out, &refs.tilt,
				&refs.start, &refs.end, &refs.size, &refs.offset, &refs.pan, &refs.fred, &refs.pos, &refs.reso, &refs.variation,
				&refs.mix
			};

			for (int i = 0; i < kNumCachedParams; ++i)
			{
				if (loaderSliders[i]->isVisible())
				{
					const bool sliderEnabled = enabled && loaderSliders[i]->isEnabled();
					const auto valueArea = getValueAreaFor (loaderSliders[i]->getBounds(), colR);
					cachedValueAreas_[(size_t) (loader * kNumCachedParams + i)] = valueArea;
					TR::drawLoaderValueLegend (g, activeScheme, valueArea,
					                           cachedTexts[loader][i].full,
					                           cachedTexts[loader][i].short_,
					                           cachedTexts[loader][i].intOnly,
					                           sliderEnabled ? 1.0f : 0.35f);
				}
			}

			if (refs.filterBar.isVisible())
			{
				const auto filterValueArea = getValueAreaFor (refs.filterBar.getBounds(), colR);
				TR::drawLoaderFilterLegend (g, activeScheme, filterValueArea, enabled ? 1.0f : 0.35f);
			}
		}
	}
}

// ============================================================================
//  paintOverChildren
// ============================================================================
void CABTRAudioProcessorEditor::paintOverChildren (juce::Graphics& g)
{
	if (promptOverlayActive) return;

	const bool tooltipVisible = tooltipWindow != nullptr && tooltipWindow->isVisible();
	if (tooltipVisible)
	{
		g.saveState();
		g.excludeClipRegion (tooltipWindow->getBounds().expanded (2));
	}

	TR::drawLoaderToggleBar (g, cachedToggleBarAreaA_, ioExpandedA_, activeScheme);
	TR::drawLoaderToggleBar (g, cachedToggleBarAreaB_, ioExpandedB_, activeScheme);
	TR::drawLoaderToggleBar (g, cachedToggleBarAreaC_, ioExpandedC_, activeScheme);

	for (int i = 0; i < cachedLoaderTabCount_; ++i)
	{
		const auto area = cachedLoaderTabAreas_[i];
		if (area.isEmpty()) continue;
		const bool selected = cachedLoaderTabStartIndices_[i] == firstVisibleLoaderIndex_;
		TR::paintLoaderTab (g, area, selected, activeScheme,
			TR::makeLoaderTabLabel (cachedLoaderTabStartIndices_[i], visibleLoaderCount_));
	}

	if (! cachedFooterRailArea_.isEmpty())
		TR::paintLoaderFooterRailTab (g, cachedFooterRailArea_, footerExpanded_, activeScheme);

	if (tooltipVisible)
		g.restoreState();
}

// ============================================================================
//  resized
// ============================================================================
void CABTRAudioProcessorEditor::resized()
{
	if (! applyingCompactResize_)
	{
		const int snappedW = getCompactTargetWidthForLoaderCount (getMaxVisibleLoaderCountForWidth (getWidth()));
		if (getWidth() != snappedW || getHeight() != kCompactFixedHeightPx)
		{
			juce::ScopedValueSetter<bool> guard (applyingCompactResize_, true);
			setSize (snappedW, kCompactFixedHeightPx);
			return;
		}
	}

	audioProcessor.setUiEditorSize (getWidth(), getHeight());

	// Shared layout: tabs, footer rail, column areas → writes to layoutSpec_
	TR::LoaderLayoutEngine::performLayout (layoutSpec_, getLocalBounds());
	syncLayoutSpecToMembers();

	// Clear plugin-owned caches
	cachedToggleBarAreaA_ = {};
	cachedToggleBarAreaB_ = {};
	cachedToggleBarAreaC_ = {};
	cachedValueAreas_.fill (juce::Rectangle<int>());

	// Header: ALIGN button (plugin-specific)
	{
		TR::layoutHeaderAlignButtonShared (alignButton, cachedHeaderTitleX_, 110);
	}

	if (footerExpanded_)
	{
		for (int loader = 0; loader < 3; ++loader)
			hideLoaderSection (loader);
		auto footerArea = getLocalBounds();
		footerArea.removeFromTop (40);
		footerArea.removeFromBottom (TR::LoaderLayoutSpec::kFooterRailSlotHeightPx);
		layoutFooterControls (footerArea);
	}
	else
	{
		hideFooterControls();
		for (int loader = 0; loader < 3; ++loader)
			hideLoaderSection (loader);

		// Restore column edges from layoutSpec (cleared by hideLoaderSection)
		for (int i = 0; i < 3; ++i)
		{
			columnLeft_[i]  = layoutSpec_.columnLeft[i];
			columnRight_[i] = layoutSpec_.columnRight[i];
		}

		// Layout each visible loader column
		for (int viewSlot = 0; viewSlot < visibleLoaderCount_; ++viewSlot)
		{
			const int loader = firstVisibleLoaderIndex_ + viewSlot;
			juce::Rectangle<int> area = layoutSpec_.columnAreas[loader];
			if (! area.isEmpty())
				layoutIRSection (area, loader);
		}
	}

	promptOverlay.setBounds (getLocalBounds());

	legendDirty = true;
	updateInfoIconCache();

	// Sync plugin-only cached areas back to layoutSpec
	layoutSpec_.cachedFooterPanelArea = cachedFooterPanelArea_;
	layoutSpec_.cachedFooterTitleArea = cachedFooterTitleArea_;
}

// ============================================================================
//  moved / parentHierarchyChanged
// ============================================================================
void CABTRAudioProcessorEditor::moved()
{
	TR::anchorLoaderPromptsOnMove (*this, promptOverlayActive, promptOverlay, lnf);
}

void CABTRAudioProcessorEditor::parentHierarchyChanged()
{
	if (promptOverlayActive)
		promptOverlay.toFront (false);
}

// ============================================================================
//  timerCallback
// ============================================================================
void CABTRAudioProcessorEditor::timerCallback()
{
	updateIoFxMeterSliders();

	filterBarA_.updateFromProcessor();
	filterBarB_.updateFromProcessor();
	filterBarC_.updateFromProcessor();

	{
		const float prevDry = dualMixBar_.getDryLevel();
		const float prevWet = dualMixBar_.getWetLevel();
		dualMixBar_.updateFromProcessor();
		const bool isSendMode = mixModeCombo.getSelectedId() == 2;

		if (isSendMode && (dualMixBar_.getDryLevel() != prevDry || dualMixBar_.getWetLevel() != prevWet))
		{
			refreshLegendTextCache();
			repaint();
		}

		if (globalMixSlider.isVisible() == isSendMode)
		{
			resized();
			refreshLegendTextCache();
			repaint();
		}
	}

	if (crtEnabled)
	{
		crtTime += 1.0f / (float) kCrtTimerHz;
		crtEffect.setTime (crtTime);
		repaint();
	}
}

// ============================================================================
//  sliderValueChanged
// ============================================================================
void CABTRAudioProcessorEditor::sliderValueChanged (juce::Slider* slider)
{
	legendDirty = true;

	if (slider == nullptr) { repaint(); return; }

	auto repaintArea = [this] (juce::Rectangle<int> area) {
		area = area.expanded (8, 6).getIntersection (getLocalBounds());
		if (area.isEmpty()) repaint(); else repaint (area);
	};

	auto repaintFooterSlider = [&] (juce::Slider& footerSlider, int valueWidthPx) {
		const auto valueArea = footerExpanded_
			? makeExpandedFooterValueArea (cachedFooterPanelArea_.getRight(), footerSlider.getBounds())
			: makeFooterValueArea (footerSlider.getBounds(), valueWidthPx);
		repaintArea (footerSlider.getBounds().getUnion (valueArea));
	};

	for (int loader = 0; loader < 3; ++loader)
	{
		auto refs = getLoaderRefs (loader);
		const int colR = columnRight_[loader];
		if (colR <= 0) continue;

		juce::Slider* loaderSliders[kNumCachedParams] = {
			&refs.hp, &refs.lp, &refs.in, &refs.out, &refs.tilt,
			&refs.start, &refs.end, &refs.size, &refs.offset, &refs.pan, &refs.fred, &refs.pos, &refs.reso, &refs.variation,
			&refs.mix
		};

		for (auto* s : loaderSliders)
		{
			if (slider == s)
			{
				repaintArea (s->getBounds().getUnion (getValueAreaFor (s->getBounds(), colR)));
				return;
			}
		}
	}

	if (slider == &globalMixSlider)      { repaintFooterSlider (globalMixSlider, kFooterMixValueWidthPx); return; }
	if (slider == &globalOutputSlider)   { repaintFooterSlider (globalOutputSlider, kFooterDbValueWidthPx); return; }
	if (slider == &limThresholdSlider)   { repaintFooterSlider (limThresholdSlider, kFooterDbValueWidthPx); return; }

	repaint();
}

// ============================================================================
//  buttonClicked
// ============================================================================
void CABTRAudioProcessorEditor::buttonClicked (juce::Button* button)
{
	if (button == &browseButtonA) { openFileExplorer (0); return; }
	if (button == &browseButtonB) { openFileExplorer (1); return; }
	if (button == &browseButtonC) { openFileExplorer (2); return; }

	if (button == &irClearButtonA || button == &irClearButtonB || button == &irClearButtonC)
	{
		const int loaderIndex = (button == &irClearButtonB) ? 1 : (button == &irClearButtonC) ? 2 : 0;
		loadIRFile (juce::String(), loaderIndex);
		updateFileDisplayLabels (currentFileA, currentFileB, currentFileC);
		updateLoaderEnabledState (loaderIndex);
		legendDirty = true;
		refreshLegendTextCache();
		resized();
		repaint();
		return;
	}
}

// ============================================================================
//  comboBoxChanged
// ============================================================================
void CABTRAudioProcessorEditor::comboBoxChanged (juce::ComboBox* combo)
{
	for (int i = 0; i < 3; ++i)
	{
		auto refs = getLoaderRefs (i);
		if (combo == &refs.loaderType)
		{
			updateLoaderEnabledState (i);
			resized();
			break;
		}
	}

	legendDirty = true;
	repaint();
}

// ============================================================================
//  parameterChanged
// ============================================================================
void CABTRAudioProcessorEditor::parameterChanged (const juce::String& paramID, float newValue)
{
	if (paramID == CABTRAudioProcessor::kParamUiFxTail) { applyCrtState (newValue > 0.5f); return; }
	if (paramID == CABTRAudioProcessor::kParamUiIoFx)
	{
		ioFxEnabled = newValue > 0.5f;
		stopTimer();
		startTimerHz (crtEnabled ? kCrtTimerHz : (ioFxEnabled ? kMeterTimerHz : kIdleTimerHz));
		updateIoFxMeterSliders();
		repaint();
		return;
	}

	const char* enableIds[] = { CABTRAudioProcessor::kParamEnableA,
	                            CABTRAudioProcessor::kParamEnableB,
	                            CABTRAudioProcessor::kParamEnableC };
	for (int i = 0; i < 3; ++i)
	{
		if (paramID == enableIds[i])
		{
			const int idx = i;
			juce::MessageManager::callAsync ([safeThis = juce::Component::SafePointer<CABTRAudioProcessorEditor> (this), idx] ()
			{
				if (safeThis != nullptr)
					safeThis->updateLoaderEnabledState (idx);
			});
			return;
		}
	}

	const char* loaderTypeIds[] = { CABTRAudioProcessor::kParamLoaderTypeA,
	                                CABTRAudioProcessor::kParamLoaderTypeB,
	                                CABTRAudioProcessor::kParamLoaderTypeC };
	for (int i = 0; i < 3; ++i)
	{
		if (paramID == loaderTypeIds[i])
		{
			const int idx = i;
			juce::MessageManager::callAsync ([safeThis = juce::Component::SafePointer<CABTRAudioProcessorEditor> (this), idx] ()
			{
				if (safeThis != nullptr)
				{
					safeThis->updateLoaderEnabledState (idx);
					safeThis->resized();
				}
			});
			return;
		}
	}
}

// ============================================================================
//  updateIoFxMeterSliders
// ============================================================================
void CABTRAudioProcessorEditor::updateIoFxMeterSliders()
{
	TR::updateIoFxMeterSlidersShared (
		ioFxEnabled, paletteState.useCustom, paletteState.defaultColours, paletteState.customColours,
		[this](int i) { return getLoaderRefs (i); },
		[this](int i) { return audioProcessor.getLoaderInputMeterPeak (i); },
		[this](int i) { return audioProcessor.getLoaderOutputMeterPeak (i); },
		[this]()     { return audioProcessor.getGlobalOutputMeterPeak(); },
		globalOutputSlider);
}

// ============================================================================
//  updateFileDisplayLabels
// ============================================================================
void CABTRAudioProcessorEditor::updateFileDisplayLabels (const juce::String& pathA, const juce::String& pathB, const juce::String& pathC)
{
	IRFileLabel* displays[] = { &fileDisplayA, &fileDisplayB, &fileDisplayC };
	BrowseButton* browseButtons[] = { &browseButtonA, &browseButtonB, &browseButtonC };
	juce::File* folders[] = { &currentFolderA, &currentFolderB, &currentFolderC };
	const juce::String paths[] = { pathA, pathB, pathC };

	for (int i = 0; i < 3; ++i)
	{
		if (paths[i].isNotEmpty())
		{
			juce::File file (paths[i]);
			const auto parent = file.getParentDirectory();
			if (parent.exists() && parent.isDirectory())
				*folders[i] = parent;
			displays[i]->setText (file.getFileName(), juce::dontSendNotification);
			displays[i]->setTooltip (paths[i]);
			browseButtons[i]->setTooltip (file.getFileName());
		}
		else
		{
			displays[i]->setText ("No file loaded", juce::dontSendNotification);
			displays[i]->setTooltip ("Drop or browse a .wav IR");
			browseButtons[i]->setTooltip ("No file loaded");
		}

		updateLoaderEnabledState (i);
	}
}

// ============================================================================
//  mouse events
// ============================================================================
void CABTRAudioProcessorEditor::mouseDown (const juce::MouseEvent& e)
{
	const auto p = e.getEventRelativeTo (this).getPosition();

	if (! e.mods.isPopupMenu())
	{
		if (cachedFooterRailArea_.contains (p))
		{
			setFooterExpanded (! footerExpanded_);
			return;
		}

		for (int i = 0; i < cachedLoaderTabCount_; ++i)
		{
			if (cachedLoaderTabAreas_[i].contains (p))
			{
				setFirstVisibleLoaderIndex (cachedLoaderTabStartIndices_[i]);
				return;
			}
		}
	}

	{
		struct { juce::Rectangle<int>& area; bool& state; int idx; } bars[] = {
			{ cachedToggleBarAreaA_, ioExpandedA_, 0 },
			{ cachedToggleBarAreaB_, ioExpandedB_, 1 },
			{ cachedToggleBarAreaC_, ioExpandedC_, 2 }
		};
		for (auto& b : bars)
		{
			if (b.area.contains (p))
			{
				const bool newState = ! b.state;
				if (visibleLoaderCount_ == 1)
					syncSingleLoaderIoExpandedState (newState);
				else
				{
					b.state = newState;
					audioProcessor.setUiIoExpanded (b.idx, b.state);
				}
				resized();
				repaint();
				return;
			}
		}
	}

	if (getInfoIconArea().contains (p))
	{
		openInfoPopup();
		return;
	}

	if (getExportIconArea().contains (p))
	{
		openExportPrompt();
		return;
	}

	{
		juce::ToggleButton* enableBtns[]      = { &enableButtonA,  &enableButtonB,  &enableButtonC };
		juce::ToggleButton* chaosBtns[]       = { &chaosButtonA,   &chaosButtonB,   &chaosButtonC };
		juce::ToggleButton* chaosFilterBtns[] = { &chaosFilterButtonA, &chaosFilterButtonB, &chaosFilterButtonC };
		juce::Label*        chaosDisps[]      = { &chaosDisplayA,  &chaosDisplayB,  &chaosDisplayC };
		juce::Label*        chaosFilterDisps[]= { &chaosFilterDisplayA, &chaosFilterDisplayB, &chaosFilterDisplayC };
		juce::ToggleButton* envBtns[]         = { &envButtonA,     &envButtonB,     &envButtonC };
		juce::Label*        envDisps[]        = { &envDisplayA,    &envDisplayB,    &envDisplayC };
		juce::ToggleButton* expBtns[]         = { &expButtonA,     &expButtonB,     &expButtonC };
		juce::Label*        expDisps[]        = { &expDisplayA,    &expDisplayB,    &expDisplayC };

		for (int i = 0; i < 3; ++i)
		{
			if (! enableBtns[i]->getToggleState())
				continue;

			const bool hitChaosFilter = chaosFilterDisps[i]->isVisible()
				&& chaosFilterDisps[i]->getBounds().contains (p);
			const bool hitChaos = !hitChaosFilter
				&& chaosDisps[i]->isVisible()
				&& chaosDisps[i]->getBounds().contains (p);

			if (hitChaosFilter)
			{
				if (e.mods.isPopupMenu())
					openChaosPrompt (i, true);
				else if (chaosFilterBtns[i]->isEnabled())
					chaosFilterBtns[i]->setToggleState (! chaosFilterBtns[i]->getToggleState(), juce::sendNotificationSync);
				return;
			}
			if (hitChaos)
			{
				if (e.mods.isPopupMenu())
					openChaosPrompt (i, false);
				else if (chaosBtns[i]->isEnabled())
					chaosBtns[i]->setToggleState (! chaosBtns[i]->getToggleState(), juce::sendNotificationSync);
				return;
			}

			const bool hitEnv = envDisps[i]->isVisible()
				&& envDisps[i]->getBounds().contains (p);
			if (hitEnv)
			{
				if (e.mods.isPopupMenu())
					openEnvPrompt (i);
				else if (envBtns[i]->isEnabled())
					envBtns[i]->setToggleState (! envBtns[i]->getToggleState(), juce::sendNotificationSync);
				return;
			}

			const bool hitExp = expDisps[i]->isVisible()
				&& expDisps[i]->getBounds().contains (p);
			if (hitExp)
			{
				if (e.mods.isPopupMenu())
					openExpPrompt (i);
				else if (expBtns[i]->isEnabled())
					expBtns[i]->setToggleState (! expBtns[i]->getToggleState(), juce::sendNotificationSync);
				return;
			}
		}
	}

	if (e.mods.isPopupMenu())
	{
		if (dualMixBar_.isVisible()
			&& (footerExpanded_ ? makeExpandedFooterValueArea (cachedFooterPanelArea_.getRight(), dualMixBar_.getBounds())
			                    : makeFooterValueArea (dualMixBar_.getBounds(), kFooterMixValueWidthPx)).contains (p))
		{
			openMixSendPrompt();
			return;
		}

		if (auto* slider = getSliderForValueAreaPoint (p))
		{
			openNumericEntryPopupForSlider (*slider);
			return;
		}
	}

	if (e.mods.isMiddleButtonDown() || (e.mods.isLeftButtonDown() && e.mods.isAltDown()))
	{
		isDraggingWindow = true;
		dragStartPos = e.getScreenPosition();
	}
}

void CABTRAudioProcessorEditor::mouseDoubleClick (const juce::MouseEvent&) {}
void CABTRAudioProcessorEditor::mouseDrag (const juce::MouseEvent&) {}

// ============================================================================
//  applyCrtState / updateAlignModeUi / setupBar / syncLayoutSpecToMembers
// ============================================================================
void CABTRAudioProcessorEditor::applyCrtState (bool enabled)
{
	// Legacy Graphic FX/CRT is intentionally disabled. I/O FX owns current
	// visual metering, so old ui_fx_tail state must never attach an ImageEffect.
	juce::ignoreUnused (enabled);
	crtEnabled = false;
	crtEffect.setEnabled (false);
	crtTime = 0.0f;
	crtEffect.setTime (0.0f);
	setComponentEffect (nullptr);
	stopTimer();
	startTimerHz (ioFxEnabled ? kMeterTimerHz : kIdleTimerHz);
	repaint();
}

void CABTRAudioProcessorEditor::updateAlignModeUi()
{
	alignButton.setToggleState (audioProcessor.isDryAlignModeEnabled(), juce::dontSendNotification);
}

void CABTRAudioProcessorEditor::setupBar (juce::Slider& s)
{
	TR::setupLoaderBar (s);
}

void CABTRAudioProcessorEditor::syncLayoutSpecToMembers()
{
	visibleLoaderCount_      = layoutSpec_.visibleLoaderCount;
	firstVisibleLoaderIndex_ = layoutSpec_.firstVisibleLoaderIndex;
	footerExpanded_          = layoutSpec_.footerExpanded;
	singleLoaderIoExpanded_  = layoutSpec_.singleLoaderIoExpanded;
	ioExpandedA_             = layoutSpec_.ioExpandedA;
	ioExpandedB_             = layoutSpec_.ioExpandedB;
	ioExpandedC_             = layoutSpec_.ioExpandedC;
	applyingCompactResize_   = layoutSpec_.applyingCompactResize;
	cachedHeaderTitleX_      = layoutSpec_.headerTitleX;
	for (int i = 0; i < 3; ++i)
	{
		cachedLoaderTabAreas_[i]       = layoutSpec_.cachedLoaderTabAreas[i];
		cachedLoaderTabStartIndices_[i] = layoutSpec_.cachedLoaderTabStartIndices[i];
		columnLeft_[i]                 = layoutSpec_.columnLeft[i];
		columnRight_[i]                = layoutSpec_.columnRight[i];
	}
	cachedLoaderTabCount_    = layoutSpec_.cachedLoaderTabCount;
	cachedFooterRailArea_    = layoutSpec_.cachedFooterRailArea;
	cachedFooterPanelArea_   = layoutSpec_.cachedFooterPanelArea;
	cachedFooterTitleArea_   = layoutSpec_.cachedFooterTitleArea;
}

// ============================================================================
//  Compact layout helpers
// ============================================================================
int CABTRAudioProcessorEditor::getCompactTargetWidthForLoaderCount (int loaderCount) noexcept
{
	return TR::LoaderLayoutEngine::getCompactTargetWidthForLoaderCount (layoutSpec_, loaderCount);
}

int CABTRAudioProcessorEditor::getMaxVisibleLoaderCountForWidth (int width) noexcept
{
	return TR::LoaderLayoutEngine::getMaxVisibleLoaderCountForWidth (layoutSpec_, width);
}

void CABTRAudioProcessorEditor::clearCompactRailAreas() noexcept
{
	TR::LoaderLayoutEngine::clearCompactRailAreas (layoutSpec_);
	syncLayoutSpecToMembers();
}

void CABTRAudioProcessorEditor::syncSingleLoaderIoExpandedState (bool expanded)
{
	TR::LoaderLayoutEngine::syncSingleLoaderIoExpandedState (layoutSpec_, expanded,
		[this] (int idx, bool exp) { audioProcessor.setUiIoExpanded (idx, exp); });
	syncLayoutSpecToMembers();
}

void CABTRAudioProcessorEditor::setVisibleLoaderCount (int loaderCount, bool requestResize)
{
	TR::LoaderLayoutEngine::setVisibleLoaderCount (layoutSpec_, loaderCount, requestResize,
		[this] { return getWidth(); },
		[this] { return getHeight(); },
		[this] (int w, int h) { applyingCompactResize_ = true; setSize (w, h); applyingCompactResize_ = false; },
		[this] { resized(); },
		[this] { repaint(); },
		[this] (int) { audioProcessor.setUiFirstVisibleLoaderIndex (firstVisibleLoaderIndex_); });
	syncLayoutSpecToMembers();
}

void CABTRAudioProcessorEditor::setFirstVisibleLoaderIndex (int loaderIndex)
{
	TR::LoaderLayoutEngine::setFirstVisibleLoaderIndex (layoutSpec_, loaderIndex,
		[this] { resized(); },
		[this] { repaint(); },
		[this] (int idx) { audioProcessor.setUiFirstVisibleLoaderIndex (idx); });
	syncLayoutSpecToMembers();
}

void CABTRAudioProcessorEditor::setFooterExpanded (bool shouldBeExpanded)
{
	TR::LoaderLayoutEngine::setFooterExpanded (layoutSpec_, shouldBeExpanded,
		[this] { resized(); },
		[this] { repaint(); });
	syncLayoutSpecToMembers();
}

void CABTRAudioProcessorEditor::hideLoaderSection (int loaderIndex)
{
	auto r = getLoaderRefs (loaderIndex);

	juce::Component* components[] = {
		&r.enableBtn, &r.loaderType,
		&r.hp, &r.lp, &r.in, &r.out, &r.tilt,
		&r.start, &r.end, &r.size, &r.offset, &r.pan, &r.fred, &r.pos, &r.reso, &r.variation,
		&r.inv, &r.norm, &r.env, &r.rvs, &r.exp, &r.chaos, &r.chaosFilter,
		&r.envDisp, &r.chaosDisp, &r.chaosFilterDisp, &r.expDisp,
		&r.modeIn, &r.modeOut, &r.sumBus, &r.filterPos,
		&r.filterBar, &r.mix,
		&r.browseBtn, &r.fileDisp
	};
	for (auto* component : components)
	{
		component->setVisible (false);
		component->setBounds (0, 0, 0, 0);
	}

	TR::LoaderClearButton* clearBtns[] = { &irClearButtonA, &irClearButtonB, &irClearButtonC };
	clearBtns[loaderIndex]->setVisible (false);
	clearBtns[loaderIndex]->setBounds (0, 0, 0, 0);

	if (loaderIndex >= 0 && loaderIndex < 3)
	{
		columnLeft_[loaderIndex] = 0;
		columnRight_[loaderIndex] = 0;
	}

	if (loaderIndex == 0)      cachedToggleBarAreaA_ = {};
	else if (loaderIndex == 1) cachedToggleBarAreaB_ = {};
	else if (loaderIndex == 2) cachedToggleBarAreaC_ = {};
}

void CABTRAudioProcessorEditor::hideFooterControls()
{
	TR::hideFooterControlsShared ({
		&routeCombo, &alignButton, &matchCombo, &trimCombo,
		&mixModeCombo, &globalMixSlider, &dualMixBar_,
		&globalOutputSlider, &limThresholdSlider, &limModeCombo,
		&invPolCombo, &invStrCombo
	});
}

// ============================================================================
//  layoutIRSection — visible when footer is collapsed
// ============================================================================
void CABTRAudioProcessorEditor::layoutIRSection (juce::Rectangle<int> area, int loaderIndex)
{
	TR::layoutCabLoaderPanel (area,
		loaderIndex,
		getLoaderRefs (loaderIndex),
		ioExpandedA_ || ioExpandedB_ || ioExpandedC_,
		[this] (int i) -> TR::LoaderClearButton*
		{
			TR::LoaderClearButton* clearBtns[] = { &irClearButtonA, &irClearButtonB, &irClearButtonC };
			return juce::isPositiveAndBelow (i, 3) ? clearBtns[i] : nullptr;
		},
		[this] (int i) { return loaderHasLoadedIR (i); },
		[this] (int i, juce::Rectangle<int> areaToCache)
		{
			if (i == 0)      cachedToggleBarAreaA_ = areaToCache;
			else if (i == 1) cachedToggleBarAreaB_ = areaToCache;
			else if (i == 2) cachedToggleBarAreaC_ = areaToCache;
		});
}

// ============================================================================
//  layoutFooterControls
// ============================================================================
void CABTRAudioProcessorEditor::layoutFooterControls (juce::Rectangle<int> area)
{
	TR::layoutCabFooterControls (area,
	                              cachedFooterPanelArea_,
	                              cachedFooterTitleArea_,
	                              routeCombo,
	                              matchCombo,
	                              trimCombo,
	                              mixModeCombo,
	                              limModeCombo,
	                              invPolCombo,
	                              invStrCombo,
	                              globalMixSlider,
	                              dualMixBar_,
	                              globalOutputSlider,
	                              limThresholdSlider);
}

// ============================================================================
//  updateLoaderEnabledState
// ============================================================================
void CABTRAudioProcessorEditor::updateLoaderEnabledState (int loaderIndex)
{
	auto r = getLoaderRefs (loaderIndex);
	const bool enabled = r.enableBtn.getToggleState();
	const bool irSelected = r.loaderType.getSelectedId() == 2;
	const bool irLoaded = !irSelected || loaderHasLoadedIR (loaderIndex);
	const bool active = enabled && irLoaded;

	r.loaderType.setEnabled (true);
	r.hp.setEnabled (active); r.lp.setEnabled (active);
	r.in.setEnabled (active); r.out.setEnabled (active);
	r.tilt.setEnabled (active); r.start.setEnabled (active); r.end.setEnabled (active);
	r.size.setEnabled (active); r.offset.setEnabled (active); r.pan.setEnabled (active);
	r.fred.setEnabled (active); r.pos.setEnabled (active); r.reso.setEnabled (active);
	r.variation.setEnabled (active);
	r.inv.setEnabled (active); r.norm.setEnabled (active); r.env.setEnabled (active);
	r.rvs.setEnabled (active); r.exp.setEnabled (active);
	r.chaos.setEnabled (active); r.chaosFilter.setEnabled (active);
	r.modeIn.setEnabled (active); r.modeOut.setEnabled (active);
	r.sumBus.setEnabled (active); r.filterPos.setEnabled (active);
	r.mix.setEnabled (active);
	r.browseBtn.setEnabled (enabled);

	legendDirty = true;
}

// ============================================================================
//  loaderHasLoadedIR
// ============================================================================
bool CABTRAudioProcessorEditor::loaderHasLoadedIR (int loaderIndex) const
{
	switch (loaderIndex)
	{
		case 1:  return currentFileB.isNotEmpty();
		case 2:  return currentFileC.isNotEmpty();
		default: return currentFileA.isNotEmpty();
	}
}

// ============================================================================
//  Legend text cache methods
// ============================================================================
bool CABTRAudioProcessorEditor::refreshLegendTextCache()
{
	for (int loader = 0; loader < 3; ++loader)
	{
		auto refs = getLoaderRefs (loader);

		struct SliderInfo { BarSlider& slider; juce::String label; std::function<juce::String(double)> fmt; };
		auto makeCache = [&](SliderInfo info, int& idx) {
			const double v = info.slider.getValue();
			const auto txt = info.fmt ? info.fmt (v) : juce::String (v, 2);
			cachedTexts[loader][idx].full    = info.label + " " + txt;
			cachedTexts[loader][idx].short_  = txt;
			cachedTexts[loader][idx].intOnly = info.fmt ? info.fmt ((double) juce::roundToInt (v)) : juce::String (juce::roundToInt (v));
			++idx;
		};

		int i = 0;

		auto freqFmt = [](double hz) { return hz < 1000.0 ? juce::String (hz, 1) + "Hz" : juce::String (hz / 1000.0, 2) + "k"; };
		auto gainFmt = [](double dB) { return formatGainFaderDb ((float) dB); };
		auto pctFmt  = [](double v)  { return juce::String (juce::roundToInt (v * 100.0)) + "%"; };
		auto msFmt   = [](double ms) { return formatTimeValue (ms); };
		auto panFmt  = [](double v) {
			double percent = v * 100.0;
			if (std::abs (percent - 50.0) < 1.0) return juce::String ("C");
			if (percent < 50.0) return juce::String ("L") + juce::String (50.0 - percent, 0);
			return juce::String ("R") + juce::String (percent - 50.0, 0);
		};

		makeCache ({ refs.hp,   "HP", freqFmt }, i);
		makeCache ({ refs.lp,   "LP", freqFmt }, i);
		makeCache ({ refs.in,   "IN", gainFmt }, i);
		makeCache ({ refs.out,  "OUT", gainFmt }, i);
		makeCache ({ refs.tilt, "TILT", [](double v) { return juce::String (v, 1) + "dB"; } }, i);
		makeCache ({ refs.start, "START", msFmt }, i);
		makeCache ({ refs.end, "END", msFmt }, i);
		makeCache ({ refs.size, "SIZE", pctFmt }, i);
		makeCache ({ refs.offset, "OFFS", msFmt }, i);
		makeCache ({ refs.pan, "PAN", panFmt }, i);
		makeCache ({ refs.fred, "FRED", pctFmt }, i);
		makeCache ({ refs.pos, "POS", pctFmt }, i);
		makeCache ({ refs.reso, "RESO", pctFmt }, i);
		makeCache ({ refs.variation, "VAR", pctFmt }, i);
		makeCache ({ refs.mix, "MIX", pctFmt }, i);
	}

	cachedMixTextFull  = getMixText();
	cachedMixTextShort = getMixTextShort();
	cachedMixIntOnly   = getMixTextShort();
	return true;
}

juce::String CABTRAudioProcessorEditor::getMixText() const
{
	return TR::getLoaderMixText (*this, dualMixBar_, globalMixSlider, mixModeCombo);
}

juce::String CABTRAudioProcessorEditor::getMixTextShort() const
{
	return TR::getLoaderMixTextShort (*this, dualMixBar_, globalMixSlider, mixModeCombo);
}

juce::Rectangle<int> CABTRAudioProcessorEditor::getValueAreaFor (const juce::Rectangle<int>& barBounds, int columnRight) const
{
	return TR::getLoaderValueAreaFor (barBounds, columnRight, 4, barBounds.getHeight(), 0);
}

juce::Slider* CABTRAudioProcessorEditor::getSliderForValueAreaPoint (juce::Point<int> p)
{
	for (int loader = 0; loader < 3; ++loader)
	{
		const int colR = columnRight_[loader];
		if (colR <= 0) continue;
		auto refs = getLoaderRefs (loader);

		juce::Slider* loaderSliders[kNumCachedParams] = {
			&refs.hp, &refs.lp, &refs.in, &refs.out, &refs.tilt,
			&refs.start, &refs.end, &refs.size, &refs.offset, &refs.pan, &refs.fred, &refs.pos, &refs.reso, &refs.variation,
			&refs.mix
		};

		for (auto* s : loaderSliders)
		{
			if (s->isVisible() && getValueAreaFor (s->getBounds(), colR).contains (p))
				return s;
		}
	}

	if (globalOutputSlider.isVisible() && makeFooterValueArea (globalOutputSlider.getBounds(), kFooterDbValueWidthPx).contains (p))
		return &globalOutputSlider;
	if (limThresholdSlider.isVisible() && makeFooterValueArea (limThresholdSlider.getBounds(), kFooterDbValueWidthPx).contains (p))
		return &limThresholdSlider;

	return nullptr;
}

juce::Rectangle<int> CABTRAudioProcessorEditor::getInfoIconArea() const
{
	return TR::getLoaderInfoIconArea (getWidth(), 28, 14);
}

void CABTRAudioProcessorEditor::updateInfoIconCache()
{
	TR::updateLoaderInfoIconCache (cachedInfoGearPath, cachedInfoGearHole, getWidth(), 28, 14);
}

juce::Rectangle<int> CABTRAudioProcessorEditor::getExportIconArea() const
{
	return TR::getLoaderExportIconArea (getWidth(), 28, 14);
}

void CABTRAudioProcessorEditor::updateExportIconCache()
{
	TR::updateLoaderExportIconCache (cachedExportIconPath, getWidth(), 28, 14);
}

// ============================================================================
//  setPromptOverlayActive
// ============================================================================
void CABTRAudioProcessorEditor::setPromptOverlayActive (bool shouldBeActive)
{
	TR::setLoaderPromptOverlayActive (*this, promptOverlay, promptOverlayActive, shouldBeActive, lnf, [] {});
}

// ============================================================================
//  Popup methods
// ============================================================================
void CABTRAudioProcessorEditor::openNumericEntryPopupForSlider (juce::Slider& s)
{
	juce::ignoreUnused (s);
}

void CABTRAudioProcessorEditor::openFileExplorer (int loaderIndex)
{
	auto chooser = std::make_unique<juce::FileChooser> ("Load IR file",
		getCanonicalBrowserPath (loaderIndex == 1 ? currentFolderB : (loaderIndex == 2 ? currentFolderC : currentFolderA)).isNotEmpty()
			? (loaderIndex == 1 ? currentFolderB : (loaderIndex == 2 ? currentFolderC : currentFolderA))
			: juce::File::getSpecialLocation (juce::File::userHomeDirectory),
		"*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg;*.ir");

	irFileChooser = std::move (chooser);

	irFileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
		[this, loaderIndex] (const juce::FileChooser& fc)
		{
			auto result = fc.getResult();
			if (result.existsAsFile())
			{
				loadIRFile (result.getFullPathName(), loaderIndex);
				if (loaderIndex == 0) currentFolderA = result.getParentDirectory();
				else if (loaderIndex == 1) currentFolderB = result.getParentDirectory();
				else currentFolderC = result.getParentDirectory();
				updateFileDisplayLabels (currentFileA, currentFileB, currentFileC);
			}
		});
}

void CABTRAudioProcessorEditor::browseToParentFolder (int loaderIndex)
{
	juce::File& folder = loaderIndex == 1 ? currentFolderB : (loaderIndex == 2 ? currentFolderC : currentFolderA);
	auto parent = getNavigableParentFolder (folder);
	if (parent != juce::File())
	{
		folder = parent;
		openFileExplorer (loaderIndex);
	}
}

void CABTRAudioProcessorEditor::loadIRFile (const juce::String& path, int loaderIndex)
{
	if (loaderIndex == 0) currentFileA = path;
	else if (loaderIndex == 1) currentFileB = path;
	else  currentFileC = path;

	if (path.isNotEmpty())
	{
		audioProcessor.loadImpulseResponse (
			loaderIndex == 1 ? audioProcessor.stateB
		                     : (loaderIndex == 2 ? audioProcessor.stateC : audioProcessor.stateA),
			path);
	}
	else
	{
		audioProcessor.clearImpulseResponse (
			loaderIndex == 1 ? audioProcessor.stateB
		                     : (loaderIndex == 2 ? audioProcessor.stateC : audioProcessor.stateA));
	}
}

void CABTRAudioProcessorEditor::openInfoPopup()
{
	TR::openInfoPopupFromXmlShared (this, lnf, activeScheme, InfoContent::xml,
		[this] { openGraphicsPopup(); });
}

void CABTRAudioProcessorEditor::openGraphicsPopup()
{
	paletteState.useCustom = audioProcessor.getUiUseCustomPalette();
	ioFxEnabled = audioProcessor.getUiIoFxEnabled();
	for (int i = 0; i < TR::LoaderPaletteState::colourCount; ++i)
		paletteState.customColours[(size_t) i] = audioProcessor.getUiCustomPaletteColour (i);
	refreshActivePalette();

	TR::openGraphicsPopupShared (this, lnf, activeScheme,
		paletteState.defaultColours, paletteState.customColours, paletteState.useCustom, ioFxEnabled,
		[this] (bool enabled)
		{
			paletteState.useCustom = enabled;
			audioProcessor.setUiUseCustomPalette (enabled);
			refreshActivePalette();
			repaint();
		},
		[this] (int index, juce::Colour colour)
		{
			if (index < 0 || index >= TR::LoaderPaletteState::colourCount)
				return;
			paletteState.customColours[(size_t) index] = colour;
			audioProcessor.setUiCustomPaletteColour (index, colour);
			refreshActivePalette();
			repaint();
		},
		[this] (bool enabled)
		{
			ioFxEnabled = enabled;
			audioProcessor.setUiIoFxEnabled (enabled);
			updateIoFxMeterSliders();
			repaint();
		},
		[this]
		{
			refreshActivePalette();
			repaint();
		});
}

void CABTRAudioProcessorEditor::openChaosPrompt (int loaderIndex, bool isFilter)
{
	const auto& ids = kLoaderParams[juce::jlimit (0, 2, loaderIndex)];
	auto& vts = audioProcessor.getValueTreeState();

	TR::SimpleChaosPromptBinding binding;
	binding.amountParamId = isFilter ? ids.chaosAmtFilter : ids.chaosAmt;
	binding.speedParamId  = isFilter ? ids.chaosSpdFilter : ids.chaosSpd;

	TR::openSimpleChaosPromptAction (this, lnf, activeScheme, vts, binding,
		[this]
		{
			refreshLegendTextCache();
			repaint();
		});
}

void CABTRAudioProcessorEditor::openExpPrompt (int loaderIndex)
{
	const auto& ids = kLoaderParams[juce::jlimit (0, 2, loaderIndex)];
	auto& vts = audioProcessor.getValueTreeState();

	std::vector<TR::SimpleRowsPromptContent::Row> rows;

	{
		TR::SimpleRowsPromptContent::Row row;
		row.label = "ORDER";
		row.min = 0.0f;
		row.max = 1.0f;
		row.value = TR::getParameterPlain (vts, ids.expOrder, 0.0f);
		row.def = 0.0f;
		row.kind = TR::SimpleRowKind::toggle2;
		row.choices = { "PRE", "POST" };
		row.apply = [&vts, ids] (float value)
		{
			TR::setParameterPlain (vts, ids.expOrder, (float) juce::roundToInt (value));
		};
		rows.push_back (std::move (row));
	}

	rows.push_back ({ "RATIO", "", CABTRAudioProcessor::kExpRatioMin, CABTRAudioProcessor::kExpRatioMax,
	                  TR::getParameterPlain (vts, ids.expRatio, CABTRAudioProcessor::kExpRatioDefault),
	                  CABTRAudioProcessor::kExpRatioDefault, 1,
	                  [&vts, ids] (float value) { TR::setParameterPlain (vts, ids.expRatio, value); } });
	rows.push_back ({ "THR", "dB", CABTRAudioProcessor::kExpThreshMin, CABTRAudioProcessor::kExpThreshMax,
	                  TR::getParameterPlain (vts, ids.expThresh, CABTRAudioProcessor::kExpThreshDefault),
	                  CABTRAudioProcessor::kExpThreshDefault, 1,
	                  [&vts, ids] (float value) { TR::setParameterPlain (vts, ids.expThresh, value); } });
	rows.push_back ({ "KNEE", "dB", CABTRAudioProcessor::kExpKneeMin, CABTRAudioProcessor::kExpKneeMax,
	                  TR::getParameterPlain (vts, ids.expKnee, CABTRAudioProcessor::kExpKneeDefault),
	                  CABTRAudioProcessor::kExpKneeDefault, 1,
	                  [&vts, ids] (float value) { TR::setParameterPlain (vts, ids.expKnee, value); } });
	rows.push_back ({ "ATK", "ms", CABTRAudioProcessor::kExpAtkMin, CABTRAudioProcessor::kExpAtkMax,
	                  TR::getParameterPlain (vts, ids.expAtk, CABTRAudioProcessor::kExpAtkDefault),
	                  CABTRAudioProcessor::kExpAtkDefault, 1,
	                  [&vts, ids] (float value) { TR::setParameterPlain (vts, ids.expAtk, value); } });
	rows.push_back ({ "RLS", "ms", CABTRAudioProcessor::kExpRelMin, CABTRAudioProcessor::kExpRelMax,
	                  TR::getParameterPlain (vts, ids.expRel, CABTRAudioProcessor::kExpRelDefault),
	                  CABTRAudioProcessor::kExpRelDefault, 0,
	                  [&vts, ids] (float value) { TR::setParameterPlain (vts, ids.expRel, value); } });
	rows.push_back ({ "SC GAIN", "dB", CABTRAudioProcessor::kExpScGainMin, CABTRAudioProcessor::kExpScGainMax,
	                  TR::getParameterPlain (vts, ids.expScGain, CABTRAudioProcessor::kExpScGainDefault),
	                  CABTRAudioProcessor::kExpScGainDefault, 1,
	                  [&vts, ids] (float value) { TR::setParameterPlain (vts, ids.expScGain, value); } });

	{
		TR::SimpleRowsPromptContent::Row row;
		row.label = "";
		row.min = 0.0f;
		row.max = 1.0f;
		row.value = TR::getParameterPlain (vts, ids.expScHpOn, CABTRAudioProcessor::kExpScHpOnDefault ? 1.0f : 0.0f);
		row.def = CABTRAudioProcessor::kExpScHpOnDefault ? 1.0f : 0.0f;
		row.kind = TR::SimpleRowKind::checkboxWithToggle;
		row.choices = { "HP", "6dB/oct", "12dB/oct", "24dB/oct" };
		row.toggleValue = TR::getParameterPlain (vts, ids.expScHpSlope, (float) CABTRAudioProcessor::kExpScHpSlopeDefault);
		row.apply = [&vts, ids] (float value) { TR::setParameterPlain (vts, ids.expScHpOn, value >= 0.5f ? 1.0f : 0.0f); };
		row.applyToggle = [&vts, ids] (float value) { TR::setParameterPlain (vts, ids.expScHpSlope, (float) juce::jlimit (CABTRAudioProcessor::kFilterSlopeMin, CABTRAudioProcessor::kFilterSlopeMax, juce::roundToInt (value))); };
		rows.push_back (std::move (row));
	}
	rows.push_back ({ "SC HP", "Hz", CABTRAudioProcessor::kExpScFreqMin, CABTRAudioProcessor::kExpScFreqMax,
	                  TR::getParameterPlain (vts, ids.expScHp, CABTRAudioProcessor::kExpScHpDefault),
	                  CABTRAudioProcessor::kExpScHpDefault, 0,
	                  [&vts, ids] (float value) { TR::setParameterPlain (vts, ids.expScHp, value); } });

	{
		TR::SimpleRowsPromptContent::Row row;
		row.label = "";
		row.min = 0.0f;
		row.max = 1.0f;
		row.value = TR::getParameterPlain (vts, ids.expScLpOn, CABTRAudioProcessor::kExpScLpOnDefault ? 1.0f : 0.0f);
		row.def = CABTRAudioProcessor::kExpScLpOnDefault ? 1.0f : 0.0f;
		row.kind = TR::SimpleRowKind::checkboxWithToggle;
		row.choices = { "LP", "6dB/oct", "12dB/oct", "24dB/oct" };
		row.toggleValue = TR::getParameterPlain (vts, ids.expScLpSlope, (float) CABTRAudioProcessor::kExpScLpSlopeDefault);
		row.apply = [&vts, ids] (float value) { TR::setParameterPlain (vts, ids.expScLpOn, value >= 0.5f ? 1.0f : 0.0f); };
		row.applyToggle = [&vts, ids] (float value) { TR::setParameterPlain (vts, ids.expScLpSlope, (float) juce::jlimit (CABTRAudioProcessor::kFilterSlopeMin, CABTRAudioProcessor::kFilterSlopeMax, juce::roundToInt (value))); };
		rows.push_back (std::move (row));
	}
	rows.push_back ({ "SC LP", "Hz", CABTRAudioProcessor::kExpScFreqMin, CABTRAudioProcessor::kExpScFreqMax,
	                  TR::getParameterPlain (vts, ids.expScLp, CABTRAudioProcessor::kExpScLpDefault),
	                  CABTRAudioProcessor::kExpScLpDefault, 0,
	                  [&vts, ids] (float value) { TR::setParameterPlain (vts, ids.expScLp, value); } });

	TR::openRowsPromptShared (this, lnf, activeScheme, "EXP", std::move (rows));
	refreshLegendTextCache();
	repaint();
}

void CABTRAudioProcessorEditor::openEnvPrompt (int loaderIndex)
{
	const auto& ids = kLoaderParams[juce::jlimit (0, 2, loaderIndex)];
	auto& vts = audioProcessor.getValueTreeState();

	std::vector<TR::SimpleRowsPromptContent::Row> rows;
	rows.push_back ({ "ATK", "ms", CABTRAudioProcessor::kEnvTimeMin, CABTRAudioProcessor::kEnvTimeMax,
	                  TR::getParameterPlain (vts, ids.envAtk, CABTRAudioProcessor::kEnvTimeDefault),
	                  CABTRAudioProcessor::kEnvTimeDefault, 0,
	                  [&vts, ids] (float value) { TR::setParameterPlain (vts, ids.envAtk, value); } });
	rows.push_back ({ "RLS", "ms", CABTRAudioProcessor::kEnvTimeMin, CABTRAudioProcessor::kEnvTimeMax,
	                  TR::getParameterPlain (vts, ids.envRls, CABTRAudioProcessor::kEnvTimeDefault),
	                  CABTRAudioProcessor::kEnvTimeDefault, 0,
	                  [&vts, ids] (float value) { TR::setParameterPlain (vts, ids.envRls, value); } });

	TR::openRowsPromptShared (this, lnf, activeScheme, "ENV", std::move (rows));
	refreshLegendTextCache();
	repaint();
}

void CABTRAudioProcessorEditor::openFilterPrompt (int loaderIndex)
{
	const auto& ids = kLoaderParams[juce::jlimit (0, 2, loaderIndex)];

	TR::FilterPromptSpec spec;
	spec.hpParam = ids.hpFreq;
	spec.lpParam = ids.lpFreq;
	spec.hpOnParam = ids.hpOn;
	spec.lpOnParam = ids.lpOn;
	spec.hpSlopeParam = ids.hpSlope;
	spec.lpSlopeParam = ids.lpSlope;
	spec.freqMin = CABTRAudioProcessor::kFilterFreqMin;
	spec.freqMax = CABTRAudioProcessor::kFilterFreqMax;
	spec.hpDefault = CABTRAudioProcessor::kFilterHpFreqDefault;
	spec.lpDefault = CABTRAudioProcessor::kFilterLpFreqDefault;
	spec.slopeMin = CABTRAudioProcessor::kFilterSlopeMin;
	spec.slopeMax = CABTRAudioProcessor::kFilterSlopeMax;
	spec.refreshFilterDisplay = [this, loaderIndex]
	{
		getLoaderRefs (loaderIndex).filterBar.updateFromProcessor();
		refreshLegendTextCache();
		repaint();
	};

	TR::openFilterPromptShared (this, lnf, activeScheme, audioProcessor.getValueTreeState(), spec);
}

void CABTRAudioProcessorEditor::openExportPrompt()
{
}

void CABTRAudioProcessorEditor::openMixSendPrompt()
{
}

void CABTRAudioProcessorEditor::applyLabelTextColour (juce::Label& label, juce::Colour colour)
{
	label.setColour (juce::Label::textColourId, colour);
}
