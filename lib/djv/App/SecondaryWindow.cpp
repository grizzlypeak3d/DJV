// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/App/SecondaryWindow.h>

#include <djv/Models/DisplaysModel.h>

#include <djv/App/App.h>
#include <djv/Models/ViewportModel.h>
#include <djv/App/MainWindow.h>
#include <djv/UI/Viewport.h>
#include <djv/Models/AppInfoModel.h>

#include <ftk/UI/Action.h>
#include <ftk/UI/MenuBar.h>
#include <ftk/Core/Format.h>

#include <algorithm>
#include <cmath>

namespace djv
{
    namespace app
    {
        struct SecondaryWindow::Private
        {
            std::weak_ptr<App> app;

            std::shared_ptr<ui::Viewport> viewport;
            models::SecondaryZoom zoom = models::SecondaryZoom::Fit;
            ftk::V2I mainPos;
            double mainZoom = 1.0;
            bool mainFrame = true;
            ftk::Size2I mainSize;
            bool viewUpdating = false;
            bool viewChanged = false;
            ftk::V2I viewPos;
            double viewZoom = 1.0;

            std::shared_ptr<ftk::Observer<std::shared_ptr<tl::Player> > > playerObserver;
            std::shared_ptr<ftk::Observer<bool> > ditherObserver;
            std::shared_ptr<ftk::Observer<ftk::ImageType> > colorBufferObserver;
            std::shared_ptr<ftk::Observer<models::DisplayColor> > displayColorObserver;
            std::shared_ptr<ftk::Observer<std::optional<tl::HDR_EOTF> > > hdrTransferObserver;
            std::shared_ptr<ftk::Observer<models::SecondaryDisplay> > secondaryObserver;
            std::shared_ptr<ftk::Observer<std::pair<ftk::V2I, double> > > viewPosZoomObserver;
        };

        void SecondaryWindow::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<App>& app,
            const std::shared_ptr<ftk::Window>& shared,
            int screen,
            const ftk::Size2I& size)
        {
            Window::_init(
                context,
                app,
                ftk::Format("{0} {1} {2}").
                    arg(app->getAppInfoModel()->getFullName()).
                    arg(app->getAppInfoModel()->getVersion()).
                    arg("Secondary"),
                size,
                screen);
            FTK_P();

            p.app = app;

            p.viewport = ui::Viewport::create(
                context,
                app->getFilesModel(),
                app->getColorModel(),
                app->getViewportModel(),
                app->getTimeUnitsModel(),
                app->getSettingsModel(),
                app->getAnnotationsModel(),
                app->getDrawModel(),
                app->getSysLogModel());
            p.viewport->setParent(shared_from_this());

            p.playerObserver = ftk::Observer<std::shared_ptr<tl::Player> >::create(
                app->observePlayer(),
                [this](const std::shared_ptr<tl::Player>& value)
                {
                    _p->viewport->setPlayer(value);
                });

            p.ditherObserver = ftk::Observer<bool>::create(
                app->getViewportModel()->observeDither(),
                [this](bool value)
                {
                    setDither(value);
                });

            // The same buffer as the main window's: without it the window
            // kept the default, eight bits on OpenGL ES and half float
            // elsewhere, whatever the settings chose.
            p.colorBufferObserver = ftk::Observer<ftk::ImageType>::create(
                app->getViewportModel()->observeColorBuffer(),
                [this](ftk::ImageType value)
                {
                    setBufferType(ftk::ImageType::RGBA_U8 == value ?
                        ftk::WindowBufferType::U8 :
                        ftk::WindowBufferType::F16);
                });

            // Its own display and view, when one is chosen for it in the
            // Displays tool.
            p.displayColorObserver = ftk::Observer<models::DisplayColor>::create(
                app->getDisplaysModel()->observeSecondaryColor(),
                [this](const models::DisplayColor& value)
                {
                    _p->viewport->setDisplayColor(value);
                });

            // And with it whether the picture is HDR: a PQ display for an
            // HDR television beside an SDR desktop.
            p.hdrTransferObserver = ftk::Observer<std::optional<tl::HDR_EOTF> >::create(
                app->getDisplaysModel()->observeSecondaryHDRTransfer(),
                [this](const std::optional<tl::HDR_EOTF>& value)
                {
                    _p->viewport->setHDRTransferOverride(value);
                });

            // How its view is zoomed, as chosen in the Displays tool.
            p.secondaryObserver = ftk::Observer<models::SecondaryDisplay>::create(
                app->getDisplaysModel()->observeSecondary(),
                [this](const models::SecondaryDisplay& value)
                {
                    if (value.zoom != _p->zoom)
                    {
                        _p->zoom = value.zoom;
                        _viewUpdate();
                    }
                });

            // Fitting the picture, the view is this window's own: the wheel
            // or a drag here zooms and pans it and the fit is off, as in
            // the main window, whose view is left as it is. Following the
            // viewport, the view is the one the two share, and the wheel
            // or a drag here zooms and pans the main viewport's: zoomed
            // here alone, this window stayed that way until the main
            // viewport's next change took it back (#767).
            //
            // A view set from here, or fitted again by the viewport, is the
            // one a change is measured from; anything else is the mouse,
            // which turns the fit off as it goes.
            p.viewPosZoomObserver = ftk::Observer<std::pair<ftk::V2I, double> >::create(
                p.viewport->observeViewPosAndZoom(),
                [this](const std::pair<ftk::V2I, double>& value)
                {
                    FTK_P();
                    if (p.viewUpdating || p.viewport->hasFrameView())
                    {
                        p.viewPos = value.first;
                        p.viewZoom = value.second;
                    }
                    else if (models::SecondaryZoom::SameAsViewport == p.zoom)
                    {
                        // Passed on at the next tick, not from here: the
                        // viewport is part way through setting its view.
                        p.viewChanged = true;
                    }
                });
        }

        SecondaryWindow::SecondaryWindow() :
            _p(new Private)
        {}

        SecondaryWindow::~SecondaryWindow()
        {
            _makeCurrent();
            _p->viewport->setParent(nullptr);
        }

        std::shared_ptr<SecondaryWindow> SecondaryWindow::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<App>& app,
            const std::shared_ptr<ftk::Window>& shared,
            int screen,
            const ftk::Size2I& size)
        {
            auto out = std::shared_ptr<SecondaryWindow>(new SecondaryWindow);
            out->_init(context, app, shared, screen, size);
            return out;
        }

        const std::shared_ptr<ui::Viewport>& SecondaryWindow::getViewport() const
        {
            return _p->viewport;
        }

        void SecondaryWindow::setView(
            const ftk::V2I& pos,
            double zoom,
            bool frame,
            const ftk::Size2I& size)
        {
            FTK_P();
            p.mainPos = pos;
            p.mainZoom = zoom;
            p.mainFrame = frame;
            p.mainSize = size;
            if (models::SecondaryZoom::SameAsViewport == p.zoom)
            {
                _viewUpdate();
            }
        }

        void SecondaryWindow::setGeometry(const ftk::Box2I& value)
        {
            ftk::Window::setGeometry(value);
            // The viewport's view is scaled to this window's size.
            if (models::SecondaryZoom::SameAsViewport == _p->zoom)
            {
                _viewUpdate();
            }
        }

        void SecondaryWindow::tickEvent(
            bool parentsVisible,
            bool parentsEnabled,
            const ftk::TickEvent& event)
        {
            ftk::Window::tickEvent(parentsVisible, parentsEnabled, event);
            FTK_P();
            if (p.viewChanged)
            {
                p.viewChanged = false;
                // What the mouse did to this view, done to the main
                // viewport's: the same zoom, about the same point of the
                // picture, and the same distance across the picture.
                auto app = p.app.lock();
                if (app && app->getMainWindow() && p.viewZoom > 0.0)
                {
                    auto main = app->getMainWindow()->getViewport();
                    const ftk::V2I& pos = p.viewport->getViewPos();
                    const double zoom = p.viewport->getZoom();
                    const ftk::V2I& mainPos = main->getViewPos();
                    const double mainZoom = main->getZoom();
                    main->setViewPosAndZoom(
                        ftk::V2I(
                            std::lround(mainPos.x + (pos.x - p.viewPos.x) * mainZoom / p.viewZoom),
                            std::lround(mainPos.y + (pos.y - p.viewPos.y) * mainZoom / p.viewZoom)),
                        mainZoom * zoom / p.viewZoom);
                }
                _viewUpdate();
            }
        }

        void SecondaryWindow::_viewUpdate()
        {
            FTK_P();
            if (!p.viewport)
                return;
            p.viewUpdating = true;
            const ftk::Size2I size = p.viewport->getGeometry().size();
            if (models::SecondaryZoom::Fit == p.zoom ||
                p.mainFrame ||
                !p.mainSize.isValid() ||
                !size.isValid())
            {
                p.viewport->setFrameView(true);
            }
            else
            {
                // The same part of the picture across the window's width
                // as across the main viewport's.
                const float scale = size.w / static_cast<float>(p.mainSize.w);
                p.viewport->setViewPosAndZoom(p.mainPos * scale, p.mainZoom * scale);
                p.viewport->setFrameView(false);
            }
            p.viewUpdating = false;
        }

        void SecondaryWindow::keyPressEvent(ftk::KeyEvent& event)
        {
            FTK_P();
            if (auto app = p.app.lock())
            {
                // Fitting the picture, the view is this window's own, and
                // the shortcuts that zoom and fit the view do it here, as
                // the mouse does; every other shortcut, and these while
                // the window follows the viewport, is the main window's.
                if (models::SecondaryZoom::Fit == p.zoom)
                {
                    const auto pressed = [&app, &event](const std::string& name)
                        {
                            bool out = false;
                            if (auto action = app->getMainWindow()->getAction(name))
                            {
                                const auto& shortcuts = action->getShortcuts();
                                out = std::find(
                                    shortcuts.begin(),
                                    shortcuts.end(),
                                    ftk::KeyShortcut(event.key, event.modifiers)) != shortcuts.end();
                            }
                            return out;
                        };
                    if (pressed("View/Frame"))
                    {
                        event.accept = true;
                        p.viewport->setFrameView(!p.viewport->hasFrameView());
                    }
                    else if (pressed("View/ZoomReset"))
                    {
                        event.accept = true;
                        p.viewport->resetZoom();
                    }
                    else if (pressed("View/ZoomIn"))
                    {
                        event.accept = true;
                        p.viewport->zoomIn();
                    }
                    else if (pressed("View/ZoomOut"))
                    {
                        event.accept = true;
                        p.viewport->zoomOut();
                    }
                    else if (pressed("View/Center"))
                    {
                        event.accept = true;
                        p.viewport->center();
                    }
                    if (event.accept)
                    {
                        return;
                    }
                }
                auto menuBar = app->getMainWindow()->getMenuBar();
                event.accept = menuBar->shortcut(event.key, event.modifiers);
            }
            if (!event.accept &&
                ftk::Key::Escape == event.key &&
                0 == event.modifiers)
            {
                // Filling a monitor, Escape gives a window back rather than
                // closing it: the way out of full screen everywhere else.
                event.accept = true;
                auto app = p.app.lock();
                if (app && !app->getDisplaysModel()->getSecondary().monitor.empty())
                {
                    app->getDisplaysModel()->setSecondaryMonitor(std::string());
                }
                else
                {
                    close();
                }
            }
            if (!event.accept)
            {
                Window::keyPressEvent(event);
            }
        }

        void SecondaryWindow::keyReleaseEvent(ftk::KeyEvent& event)
        {
            event.accept = true;
        }
    }
}
