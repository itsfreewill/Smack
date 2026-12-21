        g.drawText ("DRIVE", v.translated (0, 28).withHeight (18), juce::Justification::centred);
    }

    drawScope (g, scopeArea.toFloat());

    // legend
    {
        auto lg = juce::Rectangle<int> (scopeArea.getX(), scopeArea.getBottom() + 8, scopeArea.getWidth(), 20);
        struct L { juce::Colour c; const char* t; int w; } items[] = {
            { cream, "What comes out", 130 }, { rust, "What got shaved off", 160 }, { mustard, "Ceiling", 80 } };
        g.setFont (uiFont (13.0f));
        for (auto& it : items)
        {
            auto cell = lg.removeFromLeft (it.w);
            g.setColour (it.c);
            g.fillRoundedRectangle (cell.removeFromLeft (10).withSizeKeepingCentre (10, 10).toFloat(), 3.0f);
            g.setColour (ink.withAlpha (0.35f));
            g.drawRoundedRectangle (juce::Rectangle<float> ((float) cell.getX() - 10.0f, (float) cell.getCentreY() - 5.0f, 10.0f, 10.0f), 3.0f, 1.0f);
            cell.removeFromLeft (6);
            g.setColour (mute);
            g.drawText (it.t, cell, juce::Justification::centredLeft);
        }
    }

    // meters
    {
        auto m = juce::Rectangle<int> (scopeArea.getX(), scopeArea.getBottom() + 36, scopeArea.getWidth(), 24);
        auto drawMeter = [&] (juce::Rectangle<int> row, const char* label, float frac, juce::Colour c, const juce::String& txt)
        {
            g.setColour (mute);
            g.setFont (uiFont (13.0f));
            g.drawText (label, row.removeFromLeft (60), juce::Justification::centredLeft);
            g.setColour (ink);
            g.drawText (txt, row.removeFromRight (70), juce::Justification::centredRight);
            auto bar = row.reduced (6, 7).toFloat();
            g.setColour (darkBar);
            g.fillRoundedRectangle (bar, 5.0f);
            g.setColour (c);
            g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * juce::jlimit (0.0f, 1.0f, frac)), 5.0f);
        };
        drawMeter (m, "Shaved", grHold / 12.0f, rust, juce::String (grHold, 1) + " dB");
        drawMeter (m.translated (0, 32), "Output", (outDb + 36.0f) / 36.0f, orange,
                   outDb <= -99.0f ? juce::String (juce::CharPointer_UTF8 ("-\xe2\x88\x9e")) : juce::String (outDb, 1) + " dB");
    }

    // row labels
    g.setColour (mute);
    g.setFont (uiFont (12.0f, true, 0.1f));
    g.drawText ("CLIP SHAPE", shapeButtons[0].getBounds().translated (-130, 0).withWidth (120), juce::Justification::centredLeft);
    g.drawText ("OVERSAMPLING", osButtons[0].getBounds().translated (-130, 0).withWidth (120), juce::Justification::centredLeft);

    // knob strip
    g.setColour (edge);
    g.fillRect (getLocalBounds().getX(), knobStrip.getY() - 1, getWidth(), 1);
    g.setColour (ink.withAlpha (0.06f));
    g.fillRect (getLocalBounds().getX(), knobStrip.getY(), getWidth(), getHeight() - knobStrip.getY());
    for (auto& k : knobs)
    {
        auto b = k.slider.getBounds();
        auto prm = proc.apvts.getParameter (k.paramId);
        const float alpha = k.slider.isEnabled() ? 1.0f : 0.4f;
        g.setColour (ink.withAlpha (alpha));
        g.setFont (uiFont (15.0f, true));
        g.drawText (prm->getCurrentValueAsText(), b.getX() - 40, b.getBottom() + 4, b.getWidth() + 80, 20, juce::Justification::centred);
        g.setColour (mute.withAlpha (alpha));
        g.setFont (uiFont (12.0f, true, 0.1f));
        g.drawText (k.name.toUpperCase(), b.getX() - 40, b.getBottom() + 24, b.getWidth() + 80, 18, juce::Justification::centred);
    }
}
