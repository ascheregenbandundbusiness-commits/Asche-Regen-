#include "PluginProcessor.h"
#include "PluginEditor.h"

AscheregenIronVoxAudioProcessor::AscheregenIronVoxAudioProcessor()
    : AudioProcessor(BusesProperties()
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "IRON_VOX_STATE", makeParams())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout AscheregenIronVoxAudioProcessor::makeParams()
{
    using Float = juce::AudioParameterFloat;
    using Bool = juce::AudioParameterBool;
    juce::AudioProcessorValueTreeState::ParameterLayout p;
    auto f = [&p](const char* id, const char* name, float lo, float hi, float def, float step = 0.01f)
    {
        p.add(std::make_unique<Float>(juce::ParameterID{id, 1}, name,
            juce::NormalisableRange<float>(lo, hi, step), def));
    };
    auto b = [&p](const char* id, const char* name, bool def)
    {
        p.add(std::make_unique<Bool>(juce::ParameterID{id, 1}, name, def));
    };

    f("input", "Input", -24, 24, 0);
    f("hpf", "High Pass", 20, 350, 75, 1);
    f("low", "Low Body", -12, 12, 0);
    f("presence", "Presence", -12, 12, 2);
    f("air", "Air", -12, 12, 1);
    f("threshold", "Comp Threshold", -48, 0, -18);
    f("ratio", "Comp Ratio", 1, 12, 4);
    f("attack", "Comp Attack", 0.2f, 100, 8);
    f("release", "Comp Release", 10, 500, 90);
    f("drive", "Saturation", 0, 24, 3);
    f("verb", "Reverb Mix", 0, 1, 0.12f);
    f("room", "Reverb Size", 0, 1, 0.55f);
    f("delayMix", "Delay Mix", 0, 1, 0);
    f("delayTime", "Delay Time", 30, 600, 240, 1);
    f("deEss", "De-Esser Amount", 0, 1, 0.35f);
    f("deEssFreq", "De-Esser Frequency", 3500, 12000, 6500, 10);
    f("ceiling", "Limiter Ceiling", -12, 0, -1);
    f("output", "Output", -24, 12, 0);
    f("pitchAmount", "Pitch Amount (reserved)", 0, 1, 0);
    f("retune", "Retune Speed (reserved)", 1, 100, 25);
    b("eqOn", "EQ", true); b("compOn", "Compressor", true);
    b("satOn", "Saturation", true); b("verbOn", "Reverb", true);
    b("delayOn", "Delay", false); b("deEssOn", "De-Esser", true);
    b("limOn", "Limiter", true); b("bypass", "Bypass", false);
    return p;
}

float AscheregenIronVoxAudioProcessor::v(const char* id) const noexcept
{
    return apvts.getRawParameterValue(id)->load(std::memory_order_relaxed);
}

bool AscheregenIronVoxAudioProcessor::isBusesLayoutSupported(const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet();
    const auto out = l.getMainOutputChannelSet();
    return in == out && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void AscheregenIronVoxAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32)samplesPerBlock, 1 };
    for (int c = 0; c < 2; ++c)
    {
        hp[(size_t)c].prepare(spec); low[(size_t)c].prepare(spec);
        presence[(size_t)c].prepare(spec); air[(size_t)c].prepare(spec);
        deEss[(size_t)c].prepare(spec);
        hp[(size_t)c].reset(); low[(size_t)c].reset();
        presence[(size_t)c].reset(); air[(size_t)c].reset(); deEss[(size_t)c].reset();
    }
    inputGain.reset(sampleRate, 0.02);
    outputGain.reset(sampleRate, 0.02);
    wetSmooth.reset(sampleRate, 0.02);
    inputGain.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(v("input")));
    outputGain.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(v("output")));
    wetSmooth.setCurrentAndTargetValue(v("verb"));
    delayBuffer.setSize(2, (int)(sampleRate * 0.7) + samplesPerBlock + 1);
    delayBuffer.clear();
    delayWrite = 0;
    reverb.reset();
    refreshFilters();
}

void AscheregenIronVoxAudioProcessor::refreshFilters()
{
    const auto hpC = Coeff::makeHighPass(sr, v("hpf"), 0.7071f);
    const auto lowC = Coeff::makeLowShelf(sr, 140.0f, 0.7071f, juce::Decibels::decibelsToGain(v("low")));
    const auto presC = Coeff::makePeakFilter(sr, 4200.0f, 0.9f, juce::Decibels::decibelsToGain(v("presence")));
    const auto airC = Coeff::makeHighShelf(sr, 10500.0f, 0.7071f, juce::Decibels::decibelsToGain(v("air")));
    const auto deC = Coeff::makeHighPass(sr, v("deEssFreq"), 0.7071f);
    for (int c = 0; c < 2; ++c)
    {
        *hp[(size_t)c].coefficients = *hpC;
        *low[(size_t)c].coefficients = *lowC;
        *presence[(size_t)c].coefficients = *presC;
        *air[(size_t)c].coefficients = *airC;
        *deEss[(size_t)c].coefficients = *deC;
    }
}

void AscheregenIronVoxAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ignoreUnused(midi);
    juce::ScopedNoDenormals noDenormals;
    const int channels = juce::jmin(2, buffer.getNumChannels());
    const int n = buffer.getNumSamples();
    if (v("bypass") > 0.5f) return;

    inputGain.setTargetValue(juce::Decibels::decibelsToGain(v("input")));
    outputGain.setTargetValue(juce::Decibels::decibelsToGain(v("output")));
    wetSmooth.setTargetValue(v("verb"));
    refreshFilters();

    float peakIn = 0.0f, peakOut = 0.0f;
    juce::Reverb::Parameters rp;
    rp.roomSize = v("room"); rp.damping = 0.55f; rp.wetLevel = v("verb");
    rp.dryLevel = 1.0f - v("verb") * 0.35f; rp.width = 1.0f;
    reverb.setParameters(rp);

    const int delayLen = juce::jlimit(1, delayBuffer.getNumSamples() - 1, (int)(sr * v("delayTime") / 1000.0));
    const float ceiling = juce::Decibels::decibelsToGain(v("ceiling"));

    for (int i = 0; i < n; ++i)
    {
        const float inG = inputGain.getNextValue();
        const float outG = outputGain.getNextValue();
        float dryL = 0, dryR = 0;
        for (int c = 0; c < channels; ++c)
        {
            float* x = buffer.getWritePointer(c);
            float s = x[i] * inG;
            peakIn = juce::jmax(peakIn, std::abs(s));

            if (v("eqOn") > 0.5f)
            {
                s = hp[(size_t)c].processSample(s);
                s = low[(size_t)c].processSample(s);
                s = presence[(size_t)c].processSample(s);
                s = air[(size_t)c].processSample(s);
            }

            if (v("deEssOn") > 0.5f && v("deEss") > 0.001f)
            {
                const float hi = deEss[(size_t)c].processSample(s);
                float& env = deEssEnv[(size_t)c];
                env += 0.015f * (std::abs(hi) - env);
                const float reduction = juce::jlimit(0.0f, 0.75f, env * v("deEss") * 2.5f);
                s -= hi * reduction;
            }

            if (v("compOn") > 0.5f)
            {
                float& env = compEnv[(size_t)c];
                const float a = std::exp(-1.0f / (0.001f * v("attack") * (float)sr));
                const float r = std::exp(-1.0f / (0.001f * v("release") * (float)sr));
                const float level = std::abs(s);
                env = level > env ? a * env + (1.0f - a) * level : r * env + (1.0f - r) * level;
                const float db = juce::Decibels::gainToDecibels(env + 1.0e-9f);
                const float over = db - v("threshold");
                if (over > 0.0f)
                    s *= juce::Decibels::decibelsToGain(-over * (1.0f - 1.0f / v("ratio")));
            }

            if (v("satOn") > 0.5f)
            {
                const float d = juce::Decibels::decibelsToGain(v("drive"));
                const float norm = std::tanh(d);
                s = norm > 0.0001f ? std::tanh(s * d) / norm : s;
            }
            if (c == 0) dryL = s; else dryR = s;
        }

        if (v("verbOn") > 0.5f)
        {
            if (channels == 2)
                reverb.processStereo(&dryL, &dryR, 1);
            else
                reverb.processMono(&dryL, 1);
        }

        float wetL = dryL, wetR = dryR;
        if (v("delayOn") > 0.5f && v("delayMix") > 0.001f)
        {
            for (int c = 0; c < channels; ++c)
            {
                float* db = delayBuffer.getWritePointer(c);
                const float delayed = db[(delayWrite - delayLen + delayBuffer.getNumSamples()) % delayBuffer.getNumSamples()];
                const float current = c == 0 ? wetL : wetR;
                db[delayWrite] = current + delayed * 0.28f;
                const float mixed = current * (1.0f - v("delayMix")) + delayed * v("delayMix");
                if (c == 0) wetL = mixed; else wetR = mixed;
            }
            delayWrite = (delayWrite + 1) % delayBuffer.getNumSamples();
        }
        else
        {
            for (int c = 0; c < channels; ++c)
                delayBuffer.setSample(c, delayWrite, c == 0 ? wetL : wetR);
            delayWrite = (delayWrite + 1) % delayBuffer.getNumSamples();
        }

        if (channels > 0)
        {
            float s = wetL * outG;
            if (v("limOn") > 0.5f) s = ceiling * std::tanh(s / juce::jmax(ceiling, 1.0e-5f));
            buffer.setSample(0, i, s);
            peakOut = juce::jmax(peakOut, std::abs(s));
        }
        if (channels > 1)
        {
            float s = wetR * outG;
            if (v("limOn") > 0.5f) s = ceiling * std::tanh(s / juce::jmax(ceiling, 1.0e-5f));
            buffer.setSample(1, i, s);
            peakOut = juce::jmax(peakOut, std::abs(s));
        }
    }
    meterIn.store(peakIn); meterOut.store(peakOut);
}

juce::AudioProcessorEditor* AscheregenIronVoxAudioProcessor::createEditor()
{
    return new AscheregenIronVoxAudioProcessorEditor(*this);
}

void AscheregenIronVoxAudioProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, dest);
}
void AscheregenIronVoxAudioProcessor::setStateInformation(const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, size));
    if (xml && xml->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AscheregenIronVoxAudioProcessor();
}
