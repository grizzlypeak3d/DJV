// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/App/ExportTool.h>

#include <djv/App/App.h>
#include <djv/UI/ExportWidget.h>

#include <tlRender/Timeline/Player.h>

namespace djv
{
    namespace app
    {
        struct ExportTool::Private
        {
            std::shared_ptr<ui::ExportWidget> widget;

            std::shared_ptr<ftk::Observer<std::shared_ptr<tl::Player> > > playerObserver;
        };

        void ExportTool::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<App>& app,
            const std::shared_ptr<MainWindow>& mainWindow,
            const std::shared_ptr<IWidget>& parent)
        {
            IToolWidget::_init(
                context,
                app,
                mainWindow,
                "Export",
                "Export",
                "djv::app::ExportTool",
                parent);
            FTK_P();

            p.widget = ui::ExportWidget::create(
                context,
                app->getFilesModel(),
                app->getColorModel(),
                app->getViewportModel(),
                app->getSettingsModel(),
                app->getTimeUnitsModel(),
                app->getAnnotationsModel(),
                app->getExportQueue());
            p.widget->setMarkersModel(app->getMarkersModel());

            _setWidget(p.widget);

            // A finished export opened as any file is, to look at it; the
            // sequence it belongs to is gathered from the first frame's name.
            std::weak_ptr<App> appWeak(app);
            p.widget->setOpenCallback(
                [appWeak](const ftk::Path& path)
                {
                    if (auto app = appWeak.lock())
                    {
                        app->open(path);
                    }
                });

            p.playerObserver = ftk::Observer<std::shared_ptr<tl::Player> >::create(
                app->observePlayer(),
                [this](const std::shared_ptr<tl::Player>& value)
                {
                    _p->widget->setPlayer(value);
                });
        }

        ExportTool::ExportTool() :
            _p(new Private)
        {}

        ExportTool::~ExportTool()
        {}

        void ExportTool::exportMovie(
            bool overwrite,
            const std::function<void(bool)>& callback)
        {
            _p->widget->exportMovie(overwrite, callback);
        }

        std::shared_ptr<ExportTool> ExportTool::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<App>& app,
            const std::shared_ptr<MainWindow>& mainWindow,
            const std::shared_ptr<IWidget>& parent)
        {
            auto out = std::shared_ptr<ExportTool>(new ExportTool);
            out->_init(context, app, mainWindow, parent);
            return out;
        }
    }
}
