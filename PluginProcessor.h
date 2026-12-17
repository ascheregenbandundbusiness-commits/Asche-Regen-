#pragma once
#include <JuceHeader.h>
#include <array>
#include <vector>

class AscheregenIronVoxAudioProcessor final : public juce::AudioProcessor
{
public:
    AscheregenIronVoxAudioProcessor();
    ~AscheregenIronVoxAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    float getMeterIn() const noexcept { return meterIn.load(); }
    float getMeterOut() const noexcept { return meterOut.load(); }

private:
    using Filter = juce::dsp::IIR::Filter<float>;
    using Coeff = juce::dsp::IIR::Coefficients<float>;
    std::array<Filter, 2> hp, low, presence, air, deEss;
    juce::dsp::Reverb reverb;
    juce::AudioBuffer<float> delayBuffer;
    int delayWrite = 0;
    double sr = 44100.0;
    std::atomic<float> meterIn { 0.0f }, meterOut { 0.0f };
    std::array<float, 2> compEnv { 0.0f, 0.0f };
    std::array<float, 2> deEssEnv { 0.0f, 0.0f };
    std::array<float, 2> lowBandEnv { 0.0f, 0.0f };
    juce::SmoothedValue<float> inputGain, outputGain, wetSmooth;
    static juce::AudioProcessorValueTreeState::ParameterLayout makeParams();
    float v(const char* id) const noexcept;
    void refreshFilters();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AscheregenIronVoxAudioProcessor)
};
