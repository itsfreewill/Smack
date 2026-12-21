    const char* ids[]   = { "sat", "knee", "ceiling", "mix", "output" };
    const char* names[] = { "Saturation", "Soft", "Ceiling", "Mix", "Output" };
    const double defs[] = { 0.0, 0.5, -0.3, 1.0, 0.0 };
    for (int i = 0; i < 5; ++i)
    {
        auto& k = knobs[(size_t) i];
        k.name = names[i];
        k.paramId = ids[i];
        k.slider.setSliderStyle (juce::Slider::RotaryVerticalDrag);
        k.slider.setRotaryParameters (juce::degreesToRadians (-135.0f), juce::degreesToRadians (135.0f), true);
        k.slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        k.slider.setMouseDragSensitivity (180);
        k.slider.setDoubleClickReturnValue (true, defs[i]);
        addAndMakeVisible (k.slider);
        k.att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, ids[i], k.slider);
    }

    const char* presetNames[] = { "Gentle", "Smack", "Crushed" };
    const char* shapeNames[]  = { "Hard", "Soft", "Tube" };
    const char* osNames[]     = { "Off", "2x", "4x" };
    for (int i = 0; i < 3; ++i)
    {
        presetButtons[i].setButtonText (presetNames[i]);
        presetButtons[i].onClick = [this, i] { proc.applyPreset (i); };
        addAndMakeVisible (presetButtons[i]);

        shapeButtons[i].setButtonText (shapeNames[i]);
        shapeButtons[i].onClick = [this, i] { setChoice ("shape", i); };
        addAndMakeVisible (shapeButtons[i]);

        osButtons[i].setButtonText (osNames[i]);
        osButtons[i].onClick = [this, i] { setChoice ("oversampling", i); };
        addAndMakeVisible (osButtons[i]);
    }

    setSize (880, 600);
    startTimerHz (60);
}

SmackEditor::~SmackEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void SmackEditor::setChoice (const char* id, int index)
{
    if (auto* prm = proc.apvts.getParameter (id))
    {
        prm->beginChangeGesture();
        prm->setValueNotifyingHost (prm->convertTo0to1 ((float) index));
        prm->endChangeGesture();
    }
}

int SmackEditor::getChoice (const char* id) const
{
    return juce::roundToInt (proc.apvts.getRawParameterValue (id)->load());
}

void SmackEditor::resized()
{
    auto r = getLocalBounds().reduced (20);
    r.removeFromTop (34); // stripes
    auto header = r.removeFromTop (48);
    auto presets = header.removeFromRight (3 * 96 + 2 * 8);
    for (int i = 0; i < 3; ++i)
    {
        presetButtons[i].setBounds (presets.removeFromLeft (96).withSizeKeepingCentre (96, 40));
        presets.removeFromLeft (8);
    }

    knobStrip = r.removeFromBottom (124);
    r.removeFromBottom (12);

    auto left = r.removeFromLeft (150);
    auto valueArea = left.removeFromBottom (56);
    juce::ignoreUnused (valueArea);
    ledArea = left.removeFromLeft (30).reduced (8, 22);
    faderArea = left.removeFromLeft (100);
    drive.setBounds (faderArea);

    r.removeFromLeft (16);
    auto rows = r.removeFromBottom (44 * 2 + 10);
    auto shapeRow = rows.removeFromTop (44);
    rows.removeFromTop (10);
    auto osRow = rows;
    shapeRow.removeFromLeft (130);
    osRow.removeFromLeft (130);
    for (int i = 0; i < 3; ++i)
    {
        shapeButtons[i].setBounds (shapeRow.removeFromLeft (84).reduced (0, 2));
        shapeRow.removeFromLeft (8);
        osButtons[i].setBounds (osRow.removeFromLeft (84).reduced (0, 2));
        osRow.removeFromLeft (8);
    }
    r.removeFromBottom (12);
    r.removeFromBottom (24 * 2 + 8); // meters
    r.removeFromBottom (8);
    r.removeFromBottom (20); // legend
    r.removeFromBottom (8);
    scopeArea = r;

    auto ks = knobStrip.reduced (0, 14);
    const int kw = ks.getWidth() / 5;
    for (auto& k : knobs)
    {
        auto cell = ks.removeFromLeft (kw);
        k.slider.setBounds (cell.removeFromTop (64).withSizeKeepingCentre (64, 64));
    }
}

void SmackEditor::timerCallback()
{
    // Pull new waveform columns from the audio thread.
    const int ready = proc.waveFifo.getNumReady();
    if (ready > 0)
    {
        const auto scope = proc.waveFifo.read (ready);
        for (int i = 0; i < scope.blockSize1; ++i) history.push_back (proc.waveData[(size_t) (scope.startIndex1 + i)]);
        for (int i = 0; i < scope.blockSize2; ++i) history.push_back (proc.waveData[(size_t) (scope.startIndex2 + i)]);
    }
    const size_t maxCols = (size_t) juce::jmax (1, (scopeArea.getWidth() - 20) / 2); // inside the 10 px padding
    while (history.size() > maxCols) history.pop_front();

    const float pre = proc.meterPrePeak.exchange (0.0f);
    const float post = proc.meterPostPeak.exchange (0.0f);
    const float out = proc.meterOutPeak.exchange (0.0f);
