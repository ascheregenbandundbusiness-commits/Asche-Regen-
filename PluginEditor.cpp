#include "PluginEditor.h"

AscheregenIronVoxAudioProcessorEditor::AscheregenIronVoxAudioProcessorEditor(AscheregenIronVoxAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setSize(1120, 700);
    brand.setText("ASCHEREGEN  |  IRON VOX", juce::dontSendNotification);
    brand.setFont(juce::Font(juce::FontOptions(30.0f, juce::Font::bold)));
    brand.setColour(juce::Label::textColourId, juce::Colour(0xffffeeee));
    brand.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(brand);

    sub.setText("ULTIMATE METAL VOCAL SUITE   •   CLEAN / SCREAM / GROWL", juce::dontSendNotification);
    sub.setFont(juce::Font(juce::FontOptions(12.0f)));
    sub.setColour(juce::Label::textColourId, juce::Colour(0xffff4b43));
    sub.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(sub);

    const std::pair<const char*, const char*> defs[] = {
        {"input","INPUT"},{"hpf","HIGH PASS"},{"low","LOW BODY"},{"presence","PRESENCE"},
        {"air","AIR"},{"threshold","COMP THRESH"},{"ratio","RATIO"},{"attack","ATTACK"},
        {"release","RELEASE"},{"drive","SATURATION"},{"verb","REVERB MIX"},{"room","ROOM"},
        {"delayMix","DELAY MIX"},{"delayTime","DELAY TIME"},{"deEss","DE-ESS AMOUNT"},
        {"deEssFreq","DE-ESS FREQ"},{"ceiling","LIMITER CEILING"},{"output","OUTPUT"},
        {"pitchAmount","PITCH AMOUNT*"},{"retune","RETUNE SPEED*"}
    };
    for (auto [id, name] : defs)
    {
        Control c;
        c.label = std::make_unique<juce::Label>();
        c.label->setText(name, juce::dontSendNotification);
        c.label->setJustificationType(juce::Justification::centred);
        c.label->setColour(juce::Label::textColourId, juce::Colours::white);
        addAndMakeVisible(*c.label);
        c.slider = std::make_unique<juce::Slider>();
        c.slider->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        c.slider->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 72, 18);
        c.slider->setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xffe52b25));
        c.slider->setColour(juce::Slider::thumbColourId, juce::Colours::white);
        c.slider->setColour(juce::Slider::textBoxTextColourId, juce::Colours::white);
        addAndMakeVisible(*c.slider);
        attachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            processor.apvts, id, *c.slider));
        controls.push_back(std::move(c));
    }
    bypass.onClick = [this] {
        auto* param = processor.apvts.getParameter("bypass");
        param->setValueNotifyingHost(param->getValue() > 0.5f ? 0.0f : 1.0f);
    };
    addAndMakeVisible(bypass);
    status.setText("READY  •  *PITCH CORRECTION ENGINE NOT YET IMPLEMENTED", juce::dontSendNotification);
    status.setColour(juce::Label::textColourId, juce::Colour(0xffbbbbbb));
    status.setFont(juce::Font(juce::FontOptions(10.0f)));
    addAndMakeVisible(status);
    startTimerHz(20);
}

void AscheregenIronVoxAudioProcessorEditor::timerCallback()
{
    inLevel = juce::jmax(inLevel * 0.78f, processor.getMeterIn());
    outLevel = juce::jmax(outLevel * 0.78f, processor.getMeterOut());
    repaint();
}

void AscheregenIronVoxAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff090a0d));
    auto bounds = getLocalBounds().toFloat();
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff29272a), 0, 0,
        juce::Colour(0xff08090b), 0, (float)getHeight(), false));
    g.fillRect(bounds);
    g.setColour(juce::Colour(0xff3a3537));
    g.drawRect(getLocalBounds(), 1);
    g.setColour(juce::Colour(0xffb51f1c));
    g.fillRect(0, 94, getWidth(), 2);

    // Industrial panel framing
    const int x0 = 18, y0 = 112, gap = 9, panelW = (getWidth() - 36 - 5 * gap) / 6;
    for (int i = 0; i < 6; ++i)
    {
        juce::Rectangle<float> r((float)(x0 + i * (panelW + gap)), (float)y0, (float)panelW, 420.0f);
        g.setColour(juce::Colour(0xff202126));
        g.fillRoundedRectangle(r, 7.0f);
        g.setColour(juce::Colour(0xff777477));
        g.drawRoundedRectangle(r, 7.0f, 1.0f);
        g.setColour(juce::Colour(0xffb52b27));
        g.fillRect(r.getX() + 1, r.getY() + 1, r.getWidth() - 2, 2);
    }

    auto drawMeter = [&g](int x, int y, int w, int h, float level)
    {
        g.setColour(juce::Colour(0xff08090b));
        g.fillRoundedRectangle((float)x, (float)y, (float)w, (float)h, 3.0f);
        const float db = juce::Decibels::gainToDecibels(level + 1.0e-6f);
        const float norm = juce::jlimit(0.0f, 1.0f, (db + 48.0f) / 48.0f);
        g.setColour(juce::Colour(0xffe23a32));
        g.fillRect((float)x + 3, (float)y + h * (1.0f - norm), (float)w - 6, h * norm - 3);
    };
    drawMeter(22, 38, 12, 42, inLevel);
    drawMeter(getWidth() - 34, 38, 12, 42, outLevel);

    g.setColour(juce::Colour(0xffd8d4d2));
    g.setFont(juce::Font(juce::FontOptions(11.0f)));
    g.drawText("INPUT", 40, 43, 55, 18, juce::Justification::left);
    g.drawText("OUTPUT", getWidth() - 100, 43, 65, 18, juce::Justification::right);
    g.setColour(juce::Colour(0xffa51e1a));
    g.drawLine(18.0f, (float)getHeight() - 31, (float)getWidth() - 18, (float)getHeight() - 31, 1.0f);
}

void AscheregenIronVoxAudioProcessorEditor::resized()
{
    brand.setBounds(120, 8, getWidth() - 240, 42);
    sub.setBounds(120, 49, getWidth() - 240, 26);
    bypass.setBounds(getWidth() - 108, 12, 88, 30);

    const int x0 = 18, y0 = 122, gap = 9, panelW = (getWidth() - 36 - 5 * gap) / 6;
    const int topControls = 10;
    for (int i = 0; i < (int)controls.size(); ++i)
    {
        int col = i < topControls ? i / 2 : (i - topControls) % 5;
        int row = i < topControls ? i % 2 : 2 + (i - topControls) / 5;
        int x = i < topControls ? x0 + col * (panelW + gap) : x0 + col * (panelW + gap);
        int y = i < topControls ? y0 + row * 190 : y0 + row * 145;
        int w = panelW - 8;
        int cellX = x + 4;
        controls[(size_t)i].label->setBounds(cellX, y + 4, w, 18);
        controls[(size_t)i].slider->setBounds(cellX + 4, y + 23, w - 8, 118);
    }
    // Keep pitch controls visually grouped in the first module and avoid crowding lower strip.
    status.setBounds(20, getHeight() - 25, getWidth() - 40, 18);
}
