#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class AscheregenIronVoxAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                                    private juce::Timer
{
public:
    explicit AscheregenIronVoxAudioProcessorEditor(AscheregenIronVoxAudioProcessor&);
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override;
    AscheregenIronVoxAudioProcessor& processor;
    struct Control { std::unique_ptr<juce::Slider> slider; std::unique_ptr<juce::Label> label; };
    std::vector<Control> controls;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> attachments;
    juce::TextButton bypass { "BYPASS" };
    juce::Label brand, sub, status;
    juce::Rectangle<int> inputMeter, outputMeter;
    float inLevel = 0, outLevel = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AscheregenIronVoxAudioProcessorEditor)
};
