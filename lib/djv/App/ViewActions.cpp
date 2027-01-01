// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/App/ViewActions.h>

#include <djv/UI/Tooltips.h>

#include <djv/App/App.h>
#include <djv/App/MainWindow.h>
#include <djv/UI/Viewport.h>
#include <djv/Models/SettingsModel.h>
#include <djv/Models/ViewportModel.h>

#include <ftk/Core/Format.h>

#include <sstream>

namespace djv
{
    namespace app
    {
        namespace
        {
            //! A menu entry's label: the value, written the way the tlRender
            //! label writes it, and the type by its abbreviation, as the
            //! View tool names it (#940, #941).
            std::string aspectRatioLabel(const tl::AspectRatioOptions& value)
            {
                const bool pixel = tl::AspectRatioType::Pixel == value.type;
                const std::string number = pixel ?
                    std::string(ftk::Format("{0}").arg(static_cast<float>(value.value), 2)) :
                    tl::getLabel(value.value);
                return ftk::Format("{0} {1}").arg(number).arg(pixel ? "PAR" : "DAR");
            }

            //! A menu entry's tooltip, shown in the status bar: the type by
            //! its full name.
            std::string aspectRatioTooltip(const tl::AspectRatioOptions& value)
            {
                const bool pixel = tl::AspectRatioType::Pixel == value.type;
                const std::string number = pixel ?
                    std::string(ftk::Format("{0}").arg(static_cast<float>(value.value), 2)) :
                    tl::getLabel(value.value);
                return ftk::Format(ui::tooltip("View/AspectRatioEntry")).
                    arg(number).
                    arg(pixel ? "pixel aspect ratio (PAR)" : "display aspect ratio (DAR)");
            }
        }

        struct ViewActions::Private
        {
            std::shared_ptr<ftk::Observer<bool> > frameViewObserver;
            std::shared_ptr<ftk::Observer<tl::DisplayOptions> > displayOptionsObserver;
            std::shared_ptr<ftk::Observer<models::AspectRatioOptions> > aspectRatioOptionsObserver;
            std::shared_ptr<ftk::Observer<tl::BackgroundOptions> > bgOptionsObserver;
            std::shared_ptr<ftk::Observer<tl::ForegroundOptions> > fgOptionsObserver;
            std::shared_ptr<ftk::Observer<models::HUDOptions> > hudOptionsObserver;
            std::shared_ptr<ftk::Observer<models::MouseSettings> > mouseObserver;
            std::shared_ptr<ftk::Observer<std::shared_ptr<tl::Player> > > playerObserver;
        };

        void ViewActions::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<App>& app,
            const std::shared_ptr<MainWindow>& mainWindow)
        {
            IActions::_init(context, app, "View");
            FTK_P();

            auto mainWindowWeak = std::weak_ptr<MainWindow>(mainWindow);
            auto appWeak = std::weak_ptr<App>(app);

            // Register the commands.
            _addCheckCommand(
                "Frame",
                ui::tooltip("View/Frame"),
                [mainWindowWeak](const nlohmann::json& args)
                {
                    const bool value = args.at("value").get<bool>();
                    if (auto mainWindow = mainWindowWeak.lock())
                    {
                        mainWindow->getViewport()->setFrameView(value);
                    }
                });

            _addCommand(
                "ZoomReset",
                ui::tooltip("View/ZoomReset"),
                [mainWindowWeak](const nlohmann::json&)
                {
                    if (auto mainWindow = mainWindowWeak.lock())
                    {
                        mainWindow->getViewport()->resetZoom();
                    }
                });

            _addCommand(
                "ZoomIn",
                ui::tooltip("View/ZoomIn"),
                [mainWindowWeak](const nlohmann::json&)
                {
                    if (auto mainWindow = mainWindowWeak.lock())
                    {
                        mainWindow->getViewport()->zoomIn();
                    }
                });

            _addCommand(
                "ZoomOut",
                ui::tooltip("View/ZoomOut"),
                [mainWindowWeak](const nlohmann::json&)
                {
                    if (auto mainWindow = mainWindowWeak.lock())
                    {
                        mainWindow->getViewport()->zoomOut();
                    }
                });

            _addCommand(
                "Center",
                ui::tooltip("View/Center"),
                [mainWindowWeak](const nlohmann::json&)
                {
                    if (auto mainWindow = mainWindowWeak.lock())
                    {
                        mainWindow->getViewport()->center();
                    }
                });

            _addCheckCommand(
                "Red",
                ui::tooltip("View/Red"),
                [appWeak](const nlohmann::json& args)
                {
                    const bool value = args.at("value").get<bool>();
                    if (auto app = appWeak.lock())
                    {
                        auto options = app->getViewportModel()->getDisplayOptions();
                        options.channels = value ?
                            ftk::ChannelDisplay::Red :
                            ftk::ChannelDisplay::Color;
                        app->getViewportModel()->setDisplayOptions(options);
                    }
                });

            _addCheckCommand(
                "Green",
                ui::tooltip("View/Green"),
                [appWeak](const nlohmann::json& args)
                {
                    const bool value = args.at("value").get<bool>();
                    if (auto app = appWeak.lock())
                    {
                        auto options = app->getViewportModel()->getDisplayOptions();
                        options.channels = value ?
                            ftk::ChannelDisplay::Green :
                            ftk::ChannelDisplay::Color;
                        app->getViewportModel()->setDisplayOptions(options);
                    }
                });

            _addCheckCommand(
                "Blue",
                ui::tooltip("View/Blue"),
                [appWeak](const nlohmann::json& args)
                {
                    const bool value = args.at("value").get<bool>();
                    if (auto app = appWeak.lock())
                    {
                        auto options = app->getViewportModel()->getDisplayOptions();
                        options.channels = value ?
                            ftk::ChannelDisplay::Blue :
                            ftk::ChannelDisplay::Color;
                        app->getViewportModel()->setDisplayOptions(options);
                    }
                });

            _addCheckCommand(
                "Alpha",
                ui::tooltip("View/Alpha"),
                [appWeak](const nlohmann::json& args)
                {
                    const bool value = args.at("value").get<bool>();
                    if (auto app = appWeak.lock())
                    {
                        auto options = app->getViewportModel()->getDisplayOptions();
                        options.channels = value ?
                            ftk::ChannelDisplay::Alpha :
                            ftk::ChannelDisplay::Color;
                        app->getViewportModel()->setDisplayOptions(options);
                    }
                });

            _addCheckCommand(
                "Normalize",
                ui::tooltip("View/Normalize"),
                [appWeak](const nlohmann::json& args)
                {
                    const bool value = args.at("value").get<bool>();
                    if (auto app = appWeak.lock())
                    {
                        auto options = app->getViewportModel()->getDisplayOptions();
                        options.normalize = value;
                        app->getViewportModel()->setDisplayOptions(options);
                    }
                });

            _addCheckCommand(
                "Negative",
                ui::tooltip("View/Negative"),
                [appWeak](const nlohmann::json& args)
                {
                    const bool value = args.at("value").get<bool>();
                    if (auto app = appWeak.lock())
                    {
                        auto options = app->getViewportModel()->getDisplayOptions();
                        options.negative = value;
                        app->getViewportModel()->setDisplayOptions(options);
                    }
                });

            _addCheckCommand(
                "MirrorHorizontal",
                ui::tooltip("View/MirrorHorizontal"),
                [appWeak](const nlohmann::json& args)
                {
                    const bool value = args.at("value").get<bool>();
                    if (auto app = appWeak.lock())
                    {
                        auto options = app->getViewportModel()->getDisplayOptions();
                        options.mirror.x = value;
                        app->getViewportModel()->setDisplayOptions(options);
                    }
                });

            _addCheckCommand(
                "MirrorVertical",
                ui::tooltip("View/MirrorVertical"),
                [appWeak](const nlohmann::json& args)
                {
                    const bool value = args.at("value").get<bool>();
                    if (auto app = appWeak.lock())
                    {
                        auto options = app->getViewportModel()->getDisplayOptions();
                        options.mirror.y = value;
                        app->getViewportModel()->setDisplayOptions(options);
                    }
                });

            _addCommand(
                "AspectRatio_0",
                ui::tooltip("View/AspectRatio_0"),
                [appWeak](const nlohmann::json&)
                {
                    if (auto app = appWeak.lock())
                    {
                        auto options = app->getViewportModel()->getAspectRatioOptions();
                        options.index = 0;
                        app->getViewportModel()->setAspectRatioOptions(options);
                    }
                });

            _addCheckCommand(
                "Outline",
                ui::tooltip("View/Outline"),
                [appWeak](const nlohmann::json& args)
                {
                    const bool value = args.at("value").get<bool>();
                    if (auto app = appWeak.lock())
                    {
                        auto options = app->getViewportModel()->getBackgroundOptions();
                        options.outline.enabled = value;
                        app->getViewportModel()->setBackgroundOptions(options);
                    }
                });

            _addCheckCommand(
                "Grid",
                ui::tooltip("View/Grid"),
                [appWeak](const nlohmann::json& args)
                {
                    const bool value = args.at("value").get<bool>();
                    if (auto app = appWeak.lock())
                    {
                        auto options = app->getViewportModel()->getForegroundOptions();
                        options.grid.enabled = value;
                        app->getViewportModel()->setForegroundOptions(options);
                    }
                });

            _addCheckCommand(
                "CenterMarker",
                ui::tooltip("View/CenterMarker"),
                [appWeak](const nlohmann::json& args)
                {
                    const bool value = args.at("value").get<bool>();
                    if (auto app = appWeak.lock())
                    {
                        auto options = app->getViewportModel()->getForegroundOptions();
                        options.centerMarker.enabled = value;
                        app->getViewportModel()->setForegroundOptions(options);
                    }
                });

            _addCheckCommand(
                "FrameGuide",
                ui::tooltip("View/FrameGuide"),
                [appWeak](const nlohmann::json& args)
                {
                    const bool value = args.at("value").get<bool>();
                    if (auto app = appWeak.lock())
                    {
                        auto options = app->getViewportModel()->getForegroundOptions();
                        options.frameGuide.enabled = value;
                        app->getViewportModel()->setForegroundOptions(options);
                    }
                });

            _addCheckCommand(
                "SafeAreas",
                ui::tooltip("View/SafeAreas"),
                [appWeak](const nlohmann::json& args)
                {
                    const bool value = args.at("value").get<bool>();
                    if (auto app = appWeak.lock())
                    {
                        auto options = app->getViewportModel()->getForegroundOptions();
                        options.safeAreas.enabled = value;
                        app->getViewportModel()->setForegroundOptions(options);
                    }
                });

            _addCheckCommand(
                "DataWindow",
                ui::tooltip("View/DataWindow"),
                [appWeak](const nlohmann::json& args)
                {
                    const bool value = args.at("value").get<bool>();
                    if (auto app = appWeak.lock())
                    {
                        auto options = app->getViewportModel()->getForegroundOptions();
                        options.dataWindow.enabled = value;
                        app->getViewportModel()->setForegroundOptions(options);
                    }
                });

            _addCheckCommand(
                "ClippingWarning",
                ui::tooltip("View/ClippingWarning"),
                [appWeak](const nlohmann::json& args)
                {
                    const bool value = args.at("value").get<bool>();
                    if (auto app = appWeak.lock())
                    {
                        auto options = app->getViewportModel()->getForegroundOptions();
                        options.clippingWarning.enabled = value;
                        app->getViewportModel()->setForegroundOptions(options);
                    }
                });

            _addCheckCommand(
                "HUD",
                ui::tooltip("View/HUD"),
                [appWeak](const nlohmann::json& args)
                {
                    const bool value = args.at("value").get<bool>();
                    if (auto app = appWeak.lock())
                    {
                        auto options = app->getViewportModel()->getHUDOptions();
                        options.enabled = value;
                        app->getViewportModel()->setHUDOptions(options);
                    }
                });

            const models::AspectRatioOptions aspectRatioOptions;
            for (size_t i = 1; i < aspectRatioOptions.options.size(); ++i)
            {
                _addCommand(
                    ftk::Format("AspectRatio_{0}").arg(i),
                    // The entry's number rather than its value, which can be
                    // changed: the tooltip says the value (see below).
                    ftk::Format(ui::tooltip("View/AspectRatioCustom")).arg(i),
                    [appWeak, i](const nlohmann::json&)
                    {
                        if (auto app = appWeak.lock())
                        {
                            auto options = app->getViewportModel()->getAspectRatioOptions();
                            options.index = i;
                            app->getViewportModel()->setAspectRatioOptions(options);
                        }
                    });
                _actions[ftk::Format("AspectRatio_{0}").arg(i)] = ftk::Action::create(
                    "",
                    _command(ftk::Format("AspectRatio_{0}").arg(i)));

                // Register the shortcut.
                _addShortcut(
                    ftk::Format("AspectRatio_{0}").arg(i),
                    ftk::Format("Custom Aspect Ratio {0}").arg(i));
            }

            // The mouse tools, one check command each: checking one sets
            // it, and unchecking the one set leaves none.
            for (size_t i = 0; i < static_cast<size_t>(models::MouseTool::Count); ++i)
            {
                const auto tool = static_cast<models::MouseTool>(i);
                _addCheckCommand(
                    ftk::Format("MouseTool_{0}").arg(i),
                    ftk::Format(ui::tooltip("View/MouseToolCommand")).arg(models::to_string(tool)),
                    [appWeak, tool](const nlohmann::json& args)
                    {
                        const bool value = args.at("value").get<bool>();
                        if (auto app = appWeak.lock())
                        {
                            auto mouse = app->getSettingsModel()->getMouse();
                            mouse.tool = value ? tool : models::MouseTool::None;
                            app->getSettingsModel()->setMouse(mouse);
                        }
                    });
            }

            // Create the actions.
            _actions["Frame"] = ftk::Action::create(
                "Frame",
                "ViewFrame",
                _checkCommand("Frame"));
            _actions["ZoomReset"] = ftk::Action::create(
                "Zoom Reset",
                "ViewZoomReset",
                _command("ZoomReset"));
            _actions["ZoomIn"] = ftk::Action::create(
                "Zoom In",
                "ViewZoomIn",
                _command("ZoomIn"));
            _actions["ZoomOut"] = ftk::Action::create(
                "Zoom Out",
                "ViewZoomOut",
                _command("ZoomOut"));
            _actions["Center"] = ftk::Action::create(
                "Center",
                _command("Center"));
            _actions["Red"] = ftk::Action::create(
                "Red Channel",
                _checkCommand("Red"));
            _actions["Green"] = ftk::Action::create(
                "Green Channel",
                _checkCommand("Green"));
            _actions["Blue"] = ftk::Action::create(
                "Blue Channel",
                _checkCommand("Blue"));
            _actions["Alpha"] = ftk::Action::create(
                "Alpha Channel",
                _checkCommand("Alpha"));
            _actions["Normalize"] = ftk::Action::create(
                "Normalize",
                _checkCommand("Normalize"));
            _actions["Negative"] = ftk::Action::create(
                "Negative",
                _checkCommand("Negative"));
            _actions["MirrorHorizontal"] = ftk::Action::create(
                "Mirror Horizontal",
                _checkCommand("MirrorHorizontal"));
            _actions["MirrorVertical"] = ftk::Action::create(
                "Mirror Vertical",
                _checkCommand("MirrorVertical"));
            _actions["AspectRatio_0"] = ftk::Action::create(
                "Default",
                _command("AspectRatio_0"));
            _actions["Outline"] = ftk::Action::create(
                "Outline",
                _checkCommand("Outline"));
            _actions["Grid"] = ftk::Action::create(
                "Grid",
                _checkCommand("Grid"));
            _actions["CenterMarker"] = ftk::Action::create(
                "Center Marker",
                _checkCommand("CenterMarker"));
            _actions["FrameGuide"] = ftk::Action::create(
                "Frame Guide",
                _checkCommand("FrameGuide"));
            _actions["SafeAreas"] = ftk::Action::create(
                "Safe Areas",
                _checkCommand("SafeAreas"));
            _actions["DataWindow"] = ftk::Action::create(
                "Data Window",
                _checkCommand("DataWindow"));
            _actions["ClippingWarning"] = ftk::Action::create(
                "Clipping Warning",
                _checkCommand("ClippingWarning"));
            _actions["HUD"] = ftk::Action::create(
                "HUD / Information Display",
                _checkCommand("HUD"));

            {
                const std::vector<std::string> icons =
                {
                    "",
                    "ViewPan",
                    "CompareWipe",
                    "ColorPicker",
                    "Shuttle0"
                };
                for (size_t i = 0; i < static_cast<size_t>(models::MouseTool::Count); ++i)
                {
                    const auto tool = static_cast<models::MouseTool>(i);
                    const std::string name = ftk::Format("MouseTool_{0}").arg(i);
                    const std::string text = models::to_string(tool);
                    _actions[name] = icons[i].empty() ?
                        ftk::Action::create(text, _checkCommand(name)) :
                        ftk::Action::create(text, icons[i], _checkCommand(name));
                    _actions[name]->setTooltip(ftk::Format(
                        ui::tooltip("View/MouseTool")).arg(text));
                }
            }

            // Register the shortcuts.
            _addShortcut("Frame");
            _addShortcut("ZoomReset");
            _addShortcut("ZoomIn");
            _addShortcut("ZoomOut");
            _addShortcut("Center");
            _addShortcut("Red");
            _addShortcut("Green");
            _addShortcut("Blue");
            _addShortcut("Alpha");
            _addShortcut("Normalize");
            _addShortcut("Negative");
            _addShortcut("MirrorHorizontal");
            _addShortcut("MirrorVertical");
            _addShortcut("AspectRatio_0", "Default Aspect Ratio");
            _addShortcut("Grid");
            _addShortcut("Outline");
            _addShortcut("CenterMarker");
            _addShortcut("FrameGuide");
            _addShortcut("SafeAreas");
            _addShortcut("DataWindow");
            _addShortcut("ClippingWarning");
            _addShortcut("HUD");

            _shortcutsUpdate(app->getSettingsModel()->getShortcuts());

            p.frameViewObserver = ftk::Observer<bool>::create(
                mainWindow->getViewport()->observeFrameView(),
                [this](bool value)
                {
                    _actions["Frame"]->setChecked(value);
                });

            p.displayOptionsObserver = ftk::Observer<tl::DisplayOptions>::create(
                app->getViewportModel()->observeDisplayOptions(),
                [this](const tl::DisplayOptions& value)
                {
                    _actions["Red"]->setChecked(ftk::ChannelDisplay::Red == value.channels);
                    _actions["Green"]->setChecked(ftk::ChannelDisplay::Green == value.channels);
                    _actions["Blue"]->setChecked(ftk::ChannelDisplay::Blue == value.channels);
                    _actions["Alpha"]->setChecked(ftk::ChannelDisplay::Alpha == value.channels);

                    _actions["Normalize"]->setChecked(value.normalize);
                    _actions["Negative"]->setChecked(value.negative);
                    _actions["MirrorHorizontal"]->setChecked(value.mirror.x);
                    _actions["MirrorVertical"]->setChecked(value.mirror.y);
                });

            p.aspectRatioOptionsObserver = ftk::Observer<models::AspectRatioOptions>::create(
                app->getViewportModel()->observeAspectRatioOptions(),
                [this, appWeak](const models::AspectRatioOptions& value)
                {
                    _actions["AspectRatio_0"]->setChecked(0 == value.index);
                    for (size_t i = 1; i < value.options.size(); ++i)
                    {
                        const std::string key = ftk::Format("AspectRatio_{0}").arg(i);
                        auto& action = _actions[key];
                        action->setText(aspectRatioLabel(value.options[i]));
                        action->setChecked(static_cast<int>(i) == value.index);
                        _tooltips[key] = aspectRatioTooltip(value.options[i]);
                    }
                    // Applied with the shortcut suffix, the way the
                    // shortcuts update applies every tooltip.
                    if (auto app = appWeak.lock())
                    {
                        _shortcutsUpdate(app->getSettingsModel()->getShortcuts());
                    }
                });

            p.bgOptionsObserver = ftk::Observer<tl::BackgroundOptions>::create(
                app->getViewportModel()->observeBackgroundOptions(),
                [this](const tl::BackgroundOptions& value)
                {
                    _actions["Outline"]->setChecked(value.outline.enabled);
                });

            p.fgOptionsObserver = ftk::Observer<tl::ForegroundOptions>::create(
                app->getViewportModel()->observeForegroundOptions(),
                [this](const tl::ForegroundOptions& value)
                {
                    _actions["Grid"]->setChecked(value.grid.enabled);
                    _actions["CenterMarker"]->setChecked(value.centerMarker.enabled);
                    _actions["FrameGuide"]->setChecked(value.frameGuide.enabled);
                    _actions["SafeAreas"]->setChecked(value.safeAreas.enabled);
                    _actions["DataWindow"]->setChecked(value.dataWindow.enabled);
                    _actions["ClippingWarning"]->setChecked(value.clippingWarning.enabled);
                });

            p.mouseObserver = ftk::Observer<models::MouseSettings>::create(
                app->getSettingsModel()->observeMouse(),
                [this](const models::MouseSettings& value)
                {
                    for (size_t i = 0; i < static_cast<size_t>(models::MouseTool::Count); ++i)
                    {
                        _actions[ftk::Format("MouseTool_{0}").arg(i)]->setChecked(
                            static_cast<models::MouseTool>(i) == value.tool);
                    }
                });

            p.hudOptionsObserver = ftk::Observer<models::HUDOptions>::create(
                app->getViewportModel()->observeHUDOptions(),
                [this](const models::HUDOptions& value)
                {
                    _actions["HUD"]->setChecked(value.enabled);
                });

            p.playerObserver = ftk::Observer<std::shared_ptr<tl::Player> >::create(
                app->observePlayer(),
                [this](const std::shared_ptr<tl::Player>& value)
                {
                    // Framing, zooming and centering all describe where an
                    // image sits in the view. Media with no video has no
                    // image to place, so the zoom would report a number for
                    // something that is not there.
                    const bool video =
                        value && !value->getIOInfo().video.empty();
                    _actions["Frame"]->setEnabled(video);
                    _actions["ZoomReset"]->setEnabled(video);
                    _actions["ZoomIn"]->setEnabled(video);
                    _actions["ZoomOut"]->setEnabled(video);
                    _actions["Center"]->setEnabled(video);
                });
        }

        ViewActions::ViewActions() :
            _p(new Private)
        {}

        ViewActions::~ViewActions()
        {}

        std::shared_ptr<ViewActions> ViewActions::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<App>& app,
            const std::shared_ptr<MainWindow>& mainWindow)
        {
            auto out = std::shared_ptr<ViewActions>(new ViewActions);
            out->_init(context, app, mainWindow);
            return out;
        }
    }
}
