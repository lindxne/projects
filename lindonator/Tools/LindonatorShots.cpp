// Renders the editor off-screen to PNG files for documentation.
#include "PluginProcessor.h"
#include "PluginEditor.h"

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc > 1 && juce::String (argv[1]) == "--bench")
    {
        // per-frame editor paint cost at 150% display scale: animation frame vs cached-background repaint vs meter-only repaint
        for (int st = -1; st < lnd::numStates; ++st)
        {
            LindonatorProcessor proc;
            proc.apvts.getParameter ("state")->setValueNotifyingHost (proc.apvts.getParameter ("state")->convertTo0to1 ((float) (st + 1)));
            proc.apvts.getParameter ("dose")->setValueNotifyingHost (0.8f);
            lnd::ui::MainView view (proc);
            juce::Image img (juce::Image::ARGB, view.getWidth() * 3 / 2, view.getHeight() * 3 / 2, true, juce::SoftwareImageType());
            const auto frame = [&] (bool animate, bool meterOnly)
            {
                juce::Graphics g (img);
                g.addTransform (juce::AffineTransform::scale (1.5f));
                if (meterOnly)
                    g.reduceClipRegion (850, 30, 132, 18);
                if (animate)
                    view.setAnimationTime ((float) juce::Time::getMillisecondCounterHiRes() * 0.001f);
                view.paintEntireComponent (g, true);
            };
            const auto ms = [&] (bool animate, bool meterOnly)
            {
                frame (animate, meterOnly);
                const double t0 = juce::Time::getMillisecondCounterHiRes();
                for (int i = 0; i < 20; ++i)
                    frame (animate, meterOnly);
                return (juce::Time::getMillisecondCounterHiRes() - t0) / 20.0;
            };
            const double a = ms (true, false), c = ms (false, false), m = ms (false, true);
            std::printf ("%-24s animated %6.2f ms  cached %6.2f ms  meter %5.2f ms  | ui thread: smooth %4.0f  eco %4.0f  still %3.0f ms/s\n",
                         lnd::stateDisplayName (st).toRawUTF8(), a, c, m, 30.0 * a, 12.0 * a + 18.0 * m, 30.0 * m);
        }
        return 0;
    }
    const juce::File outDir (argc > 1 ? juce::String (argv[1]) : juce::File::getCurrentWorkingDirectory().getFullPathName());
    outDir.createDirectory();

    struct Shot { const char* file; int state; float dose; int tuning; float t; int program = -1; float chop = -1.0f; int custom = 0; };
    const Shot shots[] = {
        { "lindonator-clean.png", -1, 40.0f, 0, 1.0f },
        { "lindonator-weed-stage2.png", 0, 40.0f, 0, 1.3f },
        { "lindonator-lean-stage4.png", 1, 80.0f, 0, 2.1f },
        { "lindonator-vodka-stage3.png", 2, 60.0f, 2, 3.4f },
        { "lindonator-lsd-stage5.png", 3, 100.0f, 1, 5.2f },
        { "lindonator-molly-stage3.png", 4, 60.0f, 4, 0.7f },
        { "lindonator-pills-stage2.png", 5, 40.0f, 1, 0.0f },
        { "lindonator-origin-stage4.png", 6, 80.0f, 0, 2.6f },
        { "lindonator-preset-houston.png", 0, 0.0f, 0, 1.8f, lnd::programForFactoryPreset (3) },
        { "lindonator-clean-modules.png", -1, 0.0f, 0, 4.0f, lnd::programForFactoryPreset (13), 45.0f },
        { "lindonator-preset-glitch.png", -1, 0.0f, 0, 6.0f, lnd::programForFactoryPreset (12) },
        { "lindonator-slowed-reverb.png", 7, 80.0f, 0, 3.0f },
        { "lindonator-sped-up.png", 8, 80.0f, 0, 2.2f },
        { "lindonator-clean-trims.png", -1, 0.0f, 0, 5.0f, -1, -1.0f, 3 },
        { "lindonator-look-editor.png", 4, 60.0f, 0, 2.0f, -1, -1.0f, 2 },
        { "lindonator-user-preset.png", 4, 60.0f, 0, 3.5f, -1, -1.0f, 1 },
    };

    for (const auto& s : shots)
    {
        LindonatorProcessor proc;
        proc.apvts.getParameter ("state")->setValueNotifyingHost (proc.apvts.getParameter ("state")->convertTo0to1 ((float) (s.state + 1)));
        proc.apvts.getParameter ("dose")->setValueNotifyingHost (s.dose / 100.0f);
        proc.apvts.getParameter ("tuning")->setValueNotifyingHost (proc.apvts.getParameter ("tuning")->convertTo0to1 ((float) s.tuning));
        if (s.program >= 0)
            proc.setCurrentProgram (s.program);
        if (s.chop >= 0.0f)
            proc.apvts.getParameter ("chop")->setValueNotifyingHost (proc.apvts.getParameter ("chop")->convertTo0to1 (s.chop));

        if (s.custom == 1 || s.custom == 2)
        {
            proc.look.active = s.custom == 1;
            proc.look.name = "Night Drive";
            proc.look.a = juce::Colour (0xff07080b);
            proc.look.b = juce::Colour (0xff3a1fd6);
            proc.look.accent = juce::Colour (0xffff5ccf);
            proc.look.orbs = 0.8f;
            proc.look.size = 1.3f;
            proc.look.font = 1;
            proc.userPresetName = s.custom == 1 ? "Night Drive" : "";
        }
        if (s.custom == 3)
            for (auto [id, v] : { std::pair { "tSpace", 70.0f }, { "tEcho", 50.0f }, { "tHeat", 40.0f }, { "tMotion", 60.0f } })
                proc.apvts.getParameter (id)->setValueNotifyingHost (proc.apvts.getParameter (id)->convertTo0to1 (v));

        lnd::ui::MainView view (proc);
        view.setAnimationTime (s.t);
        if (s.custom == 2)
            view.openLookEditor();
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
