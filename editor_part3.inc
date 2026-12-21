    const float ceilLin = juce::Decibels::decibelsToGain (proc.apvts.getRawParameterValue ("ceiling")->load());
    float gr = 0.0f;
    if (pre > 1.0e-4f)
        gr = juce::jmax (0.0f, 20.0f * std::log10 (pre * ceilLin / juce::jmax (post, 1.0e-6f)));
    grHold = juce::jmax (gr, grHold * 0.9f);
    if (out > 1.0e-5f) outDb = juce::Decibels::gainToDecibels (out);
    else outDb = juce::jmax (-100.0f, outDb - 1.5f);

    look.glow = juce::jlimit (0.0f, 1.0f, grHold / 7.0f);

    const int shape = getChoice ("shape"), os = getChoice ("oversampling");
    for (int i = 0; i < 3; ++i)
    {
        shapeButtons[i].setToggleState (i == shape, juce::dontSendNotification);
        osButtons[i].setToggleState (i == os, juce::dontSendNotification);
    }
    knobs[1].slider.setEnabled (shape != 0); // Soft does nothing on Hard

    repaint();
}

void SmackEditor::drawScope (juce::Graphics& g, juce::Rectangle<float> a)
{
    g.setColour (scopeBg);
    g.fillRoundedRectangle (a, 6.0f);
    auto inner = a.reduced (10.0f);
    const float w = inner.getWidth(), h = inner.getHeight();
    const float mid = inner.getCentreY();
    const float sc = h * 0.5f * 0.8f;
    auto Y = [&] (float v) { return mid - juce::jlimit (-1.24f, 1.24f, v) * sc; };

    g.setColour (cream.withAlpha (0.08f));
    g.fillRect (inner.getX(), mid, w, 1.0f);

    const float startX = inner.getRight() - (float) history.size() * 2.0f;
    int i = 0;
    for (const auto& c : history)
    {
        const float x = startX + (float) i++ * 2.0f;
        g.setColour (rust);
        if (c.preMax > c.postMax) g.fillRect (x, Y (c.preMax), 2.0f, Y (c.postMax) - Y (c.preMax));
        if (c.preMin < c.postMin) g.fillRect (x, Y (c.postMin), 2.0f, Y (c.preMin) - Y (c.postMin));
        g.setColour (cream);
        g.fillRect (x, Y (c.postMax), 2.0f, juce::jmax (1.0f, Y (c.postMin) - Y (c.postMax)));
    }

    const float cl = juce::Decibels::decibelsToGain (proc.apvts.getRawParameterValue ("ceiling")->load());
    g.setColour (mustard.withAlpha (0.8f));
    const float dashes[] = { 5.0f, 5.0f };
    g.drawDashedLine ({ inner.getX(), Y (cl), inner.getRight(), Y (cl) }, dashes, 2, 1.5f);
    g.drawDashedLine ({ inner.getX(), Y (-cl), inner.getRight(), Y (-cl) }, dashes, 2, 1.5f);

    if (history.empty())
    {
        g.setColour (juce::Colour (0xffB5A38F));
        g.setFont (uiFont (14.0f));
        g.drawText ("Play some drums to see the waveform", inner, juce::Justification::centred);
    }
}

void SmackEditor::paint (juce::Graphics& g)
{
    g.fillAll (panel);
    g.setColour (panelEdge);
    g.drawRect (getLocalBounds(), 1);

    auto r = getLocalBounds().reduced (20);

    // stripes
    auto stripes = r.removeFromTop (34).toFloat().withTrimmedTop (0).withHeight (26.0f);
    const juce::Colour sc[] = { orange, rust, green };
    for (int i = 0; i < 3; ++i)
    {
        g.setColour (sc[i]);
        g.fillRoundedRectangle (stripes.getX(), stripes.getY() + (float) i * 10.0f, stripes.getWidth(), 6.0f, 3.0f);
    }

    // title
    auto header = r.removeFromTop (48);
    g.setColour (ink);
    g.setFont (uiFont (22.0f, true, 0.18f));
    g.drawText ("SMACK", header.removeFromLeft (110), juce::Justification::centredLeft);
    g.setColour (mute);
    g.setFont (uiFont (14.0f));
    g.drawText ("by FreeWill", header.removeFromLeft (120), juce::Justification::centredLeft);
    g.setFont (uiFont (12.0f, true, 0.1f));
    g.drawText ("PRESETS", presetButtons[0].getBounds().translated (-104, 0).withWidth (96), juce::Justification::centredRight);

    // LEDs
    {
        const int NL = 16;
        const int lit = juce::roundToInt (juce::jmin (1.0f, grHold / 12.0f) * (float) NL);
        auto la = ledArea.toFloat();
        const float step = la.getHeight() / (float) NL;
        for (int i = 0; i < NL; ++i)
        {
            juce::Colour c = ledOff;
            if (i < lit) c = i < NL / 2 ? ledGreen : (i < (int) (NL * 0.8f) ? mustard : rust);
            g.setColour (c);
            g.fillRoundedRectangle (la.getX(), la.getBottom() - (float) (i + 1) * step + 1.0f, 14.0f, 6.0f, 3.0f);
        }
    }

    // drive value
    {
        auto v = juce::Rectangle<int> (faderArea.getX() - 30, faderArea.getBottom() + 4, 160, 30);
        const float d = proc.apvts.getRawParameterValue ("drive")->load();
        g.setColour (ink);
        g.setFont (uiFont (26.0f, true));
        g.drawText ((d >= 0 ? "+" : "") + juce::String (d, 1) + " dB", v, juce::Justification::centred);
        g.setColour (mute);
        g.setFont (uiFont (12.0f, true, 0.1f));
