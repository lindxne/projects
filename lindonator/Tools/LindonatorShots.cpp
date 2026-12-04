// Renders the editor off-screen to PNG files for documentation.
#include "PluginProcessor.h"
#include "PluginEditor.h"

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::File outDir (argc > 1 ? juce::String (argv[1]) : juce::File::getCurrentWorkingDirectory().getFullPathName());
    outDir.createDirectory();

    struct Shot { const char* file; int state; float dose; int tuning; float t; };
    const Shot shots[] = {
        { "lindonator-clean.png", -1, 40.0f, 0, 1.0f },
        { "lindonator-weed-stage2.png", 0, 40.0f, 0, 1.3f },
        { "lindonator-lean-stage4.png", 1, 80.0f, 0, 2.1f },
        { "lindonator-vodka-stage3.png", 2, 60.0f, 2, 3.4f },
        { "lindonator-lsd-stage5.png", 3, 100.0f, 1, 5.2f },
        { "lindonator-molly-stage3.png", 4, 60.0f, 4, 0.7f },
        { "lindonator-pills-stage2.png", 5, 40.0f, 1, 0.0f },
    };

    for (const auto& s : shots)
    {
        LindonatorProcessor proc;
        proc.apvts.getParameter ("state")->setValueNotifyingHost (proc.apvts.getParameter ("state")->convertTo0to1 ((float) (s.state + 1)));
        proc.apvts.getParameter ("dose")->setValueNotifyingHost (s.dose / 100.0f);
        proc.apvts.getParameter ("tuning")->setValueNotifyingHost (proc.apvts.getParameter ("tuning")->convertTo0to1 ((float) s.tuning));

        lnd::ui::MainView view (proc);
        view.setAnimationTime (s.t);
        juce::Image img (juce::Image::ARGB, view.getWidth() * 2, view.getHeight() * 2, true);
        {
            juce::Graphics g (img);
            g.addTransform (juce::AffineTransform::scale (2.0f));
            view.paintEntireComponent (g, true);
        }
        auto file = outDir.getChildFile (s.file);
        file.deleteFile();
        juce::FileOutputStream os (file);
        juce::PNGImageFormat().writeImageToStream (img, os);
        std::printf ("wrote %s\n", file.getFullPathName().toRawUTF8());
    }
    return 0;
}
