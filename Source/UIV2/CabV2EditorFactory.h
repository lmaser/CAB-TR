#pragma once

class CABTRAudioProcessor;
namespace juce { class AudioProcessorEditor; }

namespace CABTR::UIV2
{
juce::AudioProcessorEditor* createEditor(CABTRAudioProcessor& processor);
}
