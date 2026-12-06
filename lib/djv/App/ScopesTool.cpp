// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/App/ScopesTool.h>

#include <djv/App/App.h>
#include <djv/App/MainWindow.h>
#include <djv/UI/ScopeWidget.h>
#include <djv/UI/Tooltips.h>
#include <djv/UI/Viewport.h>
#include <djv/Models/SettingsKeys.h>

#include <ftk/UI/Settings.h>

#include <ftk/UI/ComboBox.h>
#include <ftk/UI/FormLayout.h>
#include <ftk/UI/RowLayout.h>
#include <ftk/UI/ScreenshotTag.h>

namespace djv
{
    namespace app
    {
        namespace
        {
            // The size of the picture the scopes are made from.
            const ftk::Size2I pictureSize(512, 288);
        }

        struct ScopesTool::Private
        {
            std::weak_ptr<ui::Viewport> viewport;
            std::shared_ptr<ftk::Settings> settings;
            tl::Scope scope = tl::Scope::Waveform;
            bool viewportSource = true;

            std::shared_ptr<ui::ScopeWidget> widget;
            std::shared_ptr<ftk::ComboBox> comboBox;
            std::shared_ptr<ftk::FormLayout> formLayout;

            std::shared_ptr<ftk::Observer<std::shared_ptr<ftk::Image> > > pictureObserver;
        };

        void ScopesTool::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<App>& app,
            const std::shared_ptr<MainWindow>& mainWindow,
            const std::shared_ptr<IWidget>& parent)
        {
            IToolWidget::_init(
                context,
                app,
                mainWindow,
                "Scopes",
                "Scopes",
                "djv::app::ScopesTool",
                parent);
            FTK_P();

            p.viewport = mainWindow->getViewport();

            p.settings = app->getSettings();
            std::string s;
            p.settings->get(models::settingsKeys::scopesScope, s);
            from_string(s, p.scope);

            p.widget = ui::ScopeWidget::create(context);
            p.widget->setScope(p.scope);
            ftk::setScreenshotTag(p.widget, "Scopes.View");

            p.comboBox = ftk::ComboBox::create(context, tl::getScopeLabels());
            p.comboBox->setCurrentIndex(static_cast<int>(p.scope));
            p.comboBox->setHStretch(ftk::Stretch::Expanding);
            p.comboBox->setTooltip(ui::tooltip("Tools/ScopesScope"));
            ftk::setScreenshotTag(p.comboBox, "Scopes.Scope");

            auto layout = ftk::VerticalLayout::create(context);
            layout->setSpacingRole(ftk::SizeRole::None);
            p.widget->setParent(layout);
            p.formLayout = ftk::FormLayout::create(context, layout);
            p.formLayout->setMarginRole(ftk::SizeRole::Margin);
            p.formLayout->setSpacingRole(ftk::SizeRole::SpacingSmall);
            p.formLayout->addRow("Scope:", p.comboBox);
            setVStretch(ftk::Stretch::Expanding);
            layout->setHStretch(ftk::Stretch::Expanding);
            layout->setVStretch(ftk::Stretch::Expanding);
            _setWidget(layout);

            p.comboBox->setIndexCallback(
                [this](int value)
                {
                    FTK_P();
                    p.scope = static_cast<tl::Scope>(value);
                    // Written when it changes; the destructor is a backstop.
                    p.settings->set(models::settingsKeys::scopesScope, to_string(p.scope));
                    p.widget->setScope(p.scope);
                });

            mainWindow->getViewport()->setScopeSize(pictureSize);

            p.pictureObserver = ftk::Observer<std::shared_ptr<ftk::Image> >::create(
                mainWindow->getViewport()->observeScopePicture(),
                [this](const std::shared_ptr<ftk::Image>& value)
                {
                    FTK_P();
                    if (p.viewportSource)
                    {
                        p.widget->setPicture(value);
                    }
                });
        }

        ScopesTool::ScopesTool() :
            _p(new Private)
        {}

        ScopesTool::~ScopesTool()
        {
            FTK_P();
            p.settings->set(models::settingsKeys::scopesScope, to_string(p.scope));
            if (auto viewport = p.viewport.lock())
            {
                viewport->setScopeSize(ftk::Size2I());
            }
        }

        const std::shared_ptr<ui::ScopeWidget>& ScopesTool::getScopeWidget() const
        {
            return _p->widget;
        }

        bool ScopesTool::hasViewportSource() const
        {
            return _p->viewportSource;
        }

        void ScopesTool::setViewportSource(bool value)
        {
            FTK_P();
            if (value == p.viewportSource)
                return;
            p.viewportSource = value;
            if (auto viewport = p.viewport.lock())
            {
                viewport->setScopeSize(value ? pictureSize : ftk::Size2I());
            }
            if (!value)
            {
                p.widget->setPicture(nullptr);
            }
        }

        void ScopesTool::addRow(
            const std::string& label,
            const std::shared_ptr<ftk::IWidget>& widget)
        {
            _p->formLayout->addRow(label, widget);
        }

        std::shared_ptr<ScopesTool> ScopesTool::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<App>& app,
            const std::shared_ptr<MainWindow>& mainWindow,
            const std::shared_ptr<IWidget>& parent)
        {
            auto out = std::shared_ptr<ScopesTool>(new ScopesTool);
            out->_init(context, app, mainWindow, parent);
            return out;
        }
    }
}
