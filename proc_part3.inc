        {
            pushColumn (column);
            column = {};
            columnCount = 0;
        }
    }

    dryWet.mixWetSamples (block);

    // Output level.
    {
        juce::SmoothedValue<float> g;
        for (int ch = 0; ch < numCh; ++ch)
        {
            g = outGain;
            auto* d = buffer.getWritePointer (ch);
            for (int i = 0; i < n; ++i) d[i] *= g.getNextValue();
        }
        outGain.skip (n);
    }

    float outPk = 0;
    for (int ch = 0; ch < numCh; ++ch)
        outPk = std::max (outPk, buffer.getMagnitude (ch, 0, n));

    meterPrePeak.store (std::max (meterPrePeak.load(), prePk));
    meterPostPeak.store (std::max (meterPostPeak.load(), postPk));
    meterOutPeak.store (std::max (meterOutPeak.load(), outPk));
}

void SmackProcessor::applyPreset (int index)
{
    struct P { float drive, sat, knee, ceil, mix, out; int shape, os; };
    static const P presets[] = {
        { 3.0f,  0.2f, 0.8f,  -0.5f, 1.0f,  0.0f, 1, 2 }, // Gentle
        { 8.0f,  0.3f, 0.45f, -0.3f, 1.0f,  0.0f, 1, 2 }, // Smack
        { 16.0f, 0.6f, 0.1f,  -0.1f, 1.0f, -1.0f, 0, 1 }, // Crushed
    };
    const auto& p = presets[juce::jlimit (0, 2, index)];
    auto set = [this] (const char* id, float v)
    {
        if (auto* prm = apvts.getParameter (id))
            prm->setValueNotifyingHost (prm->convertTo0to1 (v));
    };
    set ("drive", p.drive); set ("sat", p.sat); set ("knee", p.knee);
    set ("ceiling", p.ceil); set ("mix", p.mix); set ("output", p.out);
    set ("shape", (float) p.shape); set ("oversampling", (float) p.os);
}

void SmackProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void SmackProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* SmackProcessor::createEditor()
{
    return new SmackEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SmackProcessor();
}
