    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock, (juce::uint32) channels };
    dryWet.prepare (spec);
    dryWet.setMixingRule (juce::dsp::DryWetMixingRule::linear);

    driveGain.reset (sampleRate, 0.02);
    ceilGain.reset (sampleRate, 0.02);
    outGain.reset (sampleRate, 0.02);
    driveGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pDrive->load()));
    ceilGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pCeil->load()));
    outGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pOut->load()));

    preCopy.setSize ((int) channels, samplesPerBlock);
    samplesPerColumn = juce::jmax (32, (int) (sampleRate / 240.0)); // about 4 columns per 60 Hz frame
    columnCount = 0;
    column = {};
    currentOs = -1;
    updateOversampling ((int) pOs->load());
}

void SmackProcessor::updateOversampling (int choice)
{
    if (choice == currentOs)
        return;
    currentOs = choice;
    float latency = 0.0f;
    if (choice > 0)
    {
        auto& o = *oversamplers[(size_t) choice - 1];
        o.reset();
        latency = o.getLatencyInSamples();
    }
    const int rounded = juce::roundToInt (latency);
    dryWet.setWetLatency (latency);
    setLatencySamples (rounded);
}

void SmackProcessor::pushColumn (const WaveColumn& c)
{
    const auto scope = waveFifo.write (1);
    if (scope.blockSize1 > 0) waveData[(size_t) scope.startIndex1] = c;
    else if (scope.blockSize2 > 0) waveData[(size_t) scope.startIndex2] = c;
}

void SmackProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numCh = getTotalNumOutputChannels();
    const int n = buffer.getNumSamples();
    for (int ch = getTotalNumInputChannels(); ch < numCh; ++ch)
        buffer.clear (ch, 0, n);
    if (n == 0) return;

    updateOversampling ((int) pOs->load());
    const int mode = (int) pMode->load();
    const float knee = pKnee->load();
    const float sat = pSat->load();
    driveGain.setTargetValue (juce::Decibels::decibelsToGain (pDrive->load()));
    ceilGain.setTargetValue (juce::Decibels::decibelsToGain (pCeil->load()));
    outGain.setTargetValue (juce::Decibels::decibelsToGain (pOut->load()));
    dryWet.setWetMixProportion (pMix->load());

    juce::dsp::AudioBlock<float> block (buffer);
    dryWet.pushDrySamples (block);

    // Drive (per-sample smoothing, same gain for every channel).
    {
        auto g = driveGain;
        for (int ch = 0; ch < numCh; ++ch)
        {
            g = driveGain;
            auto* d = buffer.getWritePointer (ch);
            for (int i = 0; i < n; ++i) d[i] *= g.getNextValue();
        }
        driveGain.skip (n);
    }
    if (preCopy.getNumSamples() < n) preCopy.setSize (numCh, n, false, false, true);
    for (int ch = 0; ch < numCh; ++ch)
        preCopy.copyFrom (ch, 0, buffer, ch, 0, n);

    // Clip, oversampled if asked.
    auto clipBlock = [&] (juce::dsp::AudioBlock<float>& b)
    {
        for (size_t ch = 0; ch < b.getNumChannels(); ++ch)
        {
            auto* d = b.getChannelPointer (ch);
            for (size_t i = 0; i < b.getNumSamples(); ++i)
                d[i] = shape (d[i], knee, sat, mode);
        }
    };
    if (currentOs > 0)
    {
        auto& o = *oversamplers[(size_t) currentOs - 1];
        auto up = o.processSamplesUp (block);
        clipBlock (up);
        o.processSamplesDown (block);
    }
    else
    {
        clipBlock (block);
    }

    // Ceiling.
    {
        juce::SmoothedValue<float> g;
        for (int ch = 0; ch < numCh; ++ch)
        {
            g = ceilGain;
            auto* d = buffer.getWritePointer (ch);
            for (int i = 0; i < n; ++i) d[i] *= g.getNextValue();
        }
        ceilGain.skip (n);
    }

    // Meters and waveform (before the dry blend, like the browser version).
    float prePk = 0, postPk = 0;
    for (int i = 0; i < n; ++i)
    {
        for (int ch = 0; ch < numCh; ++ch)
        {
            const float p = preCopy.getSample (ch, i), q = buffer.getSample (ch, i);
            prePk = std::max (prePk, std::abs (p));
            postPk = std::max (postPk, std::abs (q));
            column.preMax = std::max (column.preMax, p); column.preMin = std::min (column.preMin, p);
            column.postMax = std::max (column.postMax, q); column.postMin = std::min (column.postMin, q);
        }
        if (++columnCount >= samplesPerColumn)
