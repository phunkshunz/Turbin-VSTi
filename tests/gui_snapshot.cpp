// Ritar TURBIN-panelen till PNG: TurbinSnapshot ut.png [skala] [flik 0-3]
#include "PluginEditor.h"
#include <cstdio>
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::String out = argc > 1 ? argv[1] : "panel.png";
    const float scale = argc > 2 ? (float) std::atof (argv[2]) : 1.0f;
    TurbinProcessor p; p.setRateAndBufferSizeDetails (48000.0, 512); p.prepareToPlay (48000.0, 512);
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
    if (argc > 3)
    {
        // klicka på fliken: leta upp knappen med fliknamnet
        const int t = std::atoi (argv[3]);
        std::function<void (juce::Component&)> find = [&] (juce::Component& c)
        {
            for (auto* ch : c.getChildren())
            {
                if (auto* b = dynamic_cast<juce::Button*> (ch)) if (b->getProperties().contains ("flik") && (int) b->getProperties()["flik"] == t) b->triggerClick();
                find (*ch);
            }
        };
        find (*ed);
    }
    for (int i = 0; i < 8; ++i) juce::MessageManager::getInstance()->runDispatchLoopUntil (30);
    auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, scale);
    juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile (out)); f.deleteFile();
    juce::FileOutputStream os (f); juce::PNGImageFormat png; png.writeImageToStream (img, os);
    std::printf ("wrote %s (%dx%d)\n", out.toRawUTF8(), img.getWidth(), img.getHeight());
}
