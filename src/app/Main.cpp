#include "app/MainComponent.h"
#include "settings/AppProperties.h"
#include "ui/theme/LookAndFeel.h"
#include <juce_gui_extra/juce_gui_extra.h>

class CalliopeApplication : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return "Calliope"; }
    const juce::String getApplicationVersion() override { return "0.1.0"; }
    bool moreThanOneInstanceAllowed() override { return false; }

    void initialise(const juce::String&) override
    {
        juce::PropertiesFile::Options options;
        options.applicationName = getApplicationName();
        options.filenameSuffix = ".settings";
        options.osxLibrarySubFolder = "Application Support";
        options.folderName = getApplicationName();
        options.storageFormat = juce::PropertiesFile::storeAsXML;
        appProperties.setStorageParameters(options);

        juce::LookAndFeel::setDefaultLookAndFeel(&lookAndFeel);
        mainWindow = std::make_unique<MainWindow>(getApplicationName());
    }

    void shutdown() override
    {
        mainWindow.reset();
        juce::LookAndFeel::setDefaultLookAndFeel(nullptr);
    }

    void systemRequestedQuit() override
    {
        if (mainWindow != nullptr)
        {
            if (auto* content = dynamic_cast<MainComponent*>(mainWindow->getContentComponent()))
            {
                content->saveIfNeededThen(
                    [content]
                    {
                        content->stopAutoSaveAndDiscardRecovery();
                        juce::JUCEApplication::quit();
                    });
                return;
            }
        }
        quit();
    }

    friend juce::ApplicationProperties& getAppProperties();

private:
    class MainWindow : public juce::DocumentWindow
    {
    public:
        explicit MainWindow(const juce::String& name)
            : DocumentWindow(
                  name,
                  juce::Desktop::getInstance().getDefaultLookAndFeel().findColour(ResizableWindow::backgroundColourId),
                  DocumentWindow::allButtons)
        {
            setUsingNativeTitleBar(true);
            auto* mainComponent = new MainComponent();
            setContentOwned(mainComponent, true);
            setResizeLimits(640, mainComponent->getMinimumHeight(), 32768, 32768);
            setResizable(true, true);

            restoreWindowStateFromString(getAppProperties().getUserSettings()->getValue("mainWindowState"));

            setVisible(true);
        }

        ~MainWindow() override
        {
            getAppProperties().getUserSettings()->setValue("mainWindowState", getWindowStateAsString());
        }

        void closeButtonPressed() override { JUCEApplication::getInstance()->systemRequestedQuit(); }

        void activeWindowStatusChanged() override
        {
            if (isActiveWindow())
            {
                auto safeThis = juce::Component::SafePointer<MainWindow>(this);
                juce::MessageManager::callAsync(
                    [safeThis]()
                    {
                        if (safeThis != nullptr)
                            if (auto* content = safeThis->getContentComponent())
                                content->grabKeyboardFocus();
                    });
            }
        }
    };

    calliope::LookAndFeel lookAndFeel;
    std::unique_ptr<MainWindow> mainWindow;
    juce::ApplicationProperties appProperties;
};

juce::ApplicationProperties& getAppProperties()
{
    return static_cast<CalliopeApplication*>(juce::JUCEApplication::getInstance())->appProperties;
}

START_JUCE_APPLICATION(CalliopeApplication)
