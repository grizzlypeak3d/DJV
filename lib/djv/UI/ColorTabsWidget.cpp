// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/UI/ColorTabsWidget.h>

#include <djv/UI/Tooltips.h>

#include <djv/Models/ColorTabsModel.h>

#include <ftk/UI/Action.h>
#include <ftk/UI/DialogSystem.h>
#include <ftk/UI/Menu.h>
#include <ftk/UI/RowLayout.h>
#include <ftk/UI/ScreenshotTag.h>
#include <ftk/UI/TabBar.h>
#include <ftk/UI/ToolButton.h>
#include <ftk/Core/Format.h>
#include <ftk/Core/String.h>

namespace djv
{
    namespace ui
    {
        struct ColorTabsWidget::Private
        {
            std::shared_ptr<models::ColorTabsModel> model;

            std::shared_ptr<ftk::TabBar> tabBar;
            std::shared_ptr<ftk::ToolButton> menuButton;
            std::shared_ptr<ftk::Menu> menu;

            std::shared_ptr<ftk::ListObserver<models::ColorTab> > tabsObserver;
            std::shared_ptr<ftk::Observer<int> > currentObserver;
        };

        void ColorTabsWidget::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<models::ColorTabsModel>& model,
            const std::shared_ptr<IWidget>& parent)
        {
            ftk::IContainer::_init(context, "djv::ui::ColorTabsWidget", parent);
            FTK_P();

            p.model = model;

            auto layout = ftk::HorizontalLayout::create(context);
            _setWidget(layout);
            layout->setSpacingRole(ftk::SizeRole::None);
            p.tabBar = ftk::TabBar::create(context, layout);
            p.tabBar->setHStretch(ftk::Stretch::Expanding);
            p.tabBar->setClosable(true);
            // This has a menu of its own, with the tabs in it.
            p.tabBar->setMenuVisible(false);
            ftk::setScreenshotTag(p.tabBar, "Color.Tabs");
            p.menuButton = ftk::ToolButton::create(context, layout);
            p.menuButton->setIcon("More");
            p.menuButton->setTooltip(tooltip("Color/TabsMenu"));
            ftk::setScreenshotTag(p.menuButton, "Color.Tabs.Menu");

            p.tabBar->setCallback(
                [model](int value)
                {
                    model->setCurrent(value);
                });
            p.tabBar->setCloseCallback(
                [this](int value)
                {
                    if (auto context = getContext())
                    {
                        closeColorTab(context, getWindow(), _p->model, value);
                    }
                });
            p.menuButton->setPressedCallback(
                [this]
                {
                    _showMenu();
                });

            p.tabsObserver = ftk::ListObserver<models::ColorTab>::create(
                model->observeTabs(),
                [this](const std::vector<models::ColorTab>& value)
                {
                    FTK_P();
                    const std::vector<std::string> labels = models::getColorTabLabels(value);
                    std::vector<std::string> text;
                    for (const auto& label : labels)
                    {
                        text.push_back(ftk::elide(label, 16, ftk::ElideMode::Middle));
                    }
                    if (text.size() != p.tabBar->getTabs().size())
                    {
                        p.tabBar->setTabs(text, labels);
                        p.tabBar->setCurrent(p.model->getCurrent());
                    }
                    else
                    {
                        // In place: this is for every change to the
                        // settings, a slider being dragged included.
                        for (size_t i = 0; i < text.size(); ++i)
                        {
                            if (text[i] != p.tabBar->getTabs()[i])
                            {
                                p.tabBar->setText(i, text[i]);
                            }
                            p.tabBar->setTabTooltip(i, labels[i]);
                        }
                    }
                    setVisible(value.size() > 1);
                });

            p.currentObserver = ftk::Observer<int>::create(
                model->observeCurrent(),
                [this](int value)
                {
                    _p->tabBar->setCurrent(value);
                });
        }

        ColorTabsWidget::ColorTabsWidget() :
            _p(new Private)
        {}

        ColorTabsWidget::~ColorTabsWidget()
        {}

        std::shared_ptr<ColorTabsWidget> ColorTabsWidget::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<models::ColorTabsModel>& model,
            const std::shared_ptr<IWidget>& parent)
        {
            auto out = std::shared_ptr<ColorTabsWidget>(new ColorTabsWidget);
            out->_init(context, model, parent);
            return out;
        }

        void ColorTabsWidget::_showMenu()
        {
            FTK_P();
            // The click on the button of an open menu closes it.
            if (p.menu && p.menu->isOpen())
            {
                p.menu->close();
                return;
            }
            auto context = getContext();
            if (!context)
                return;
            auto model = p.model;
            p.menu = ftk::Menu::create(context);
            // The tabs, since in a narrow tool they are not all in sight.
            const auto labels = models::getColorTabLabels(model->getTabs());
            for (size_t i = 0; i < labels.size(); ++i)
            {
                const int index = static_cast<int>(i);
                auto action = ftk::Action::create(
                    labels[i],
                    [model, index](bool)
                    {
                        model->setCurrent(index);
                    });
                p.menu->addAction(action);
                p.menu->setChecked(action, index == model->getCurrent());
            }
            p.menu->addDivider();
            p.menu->addAction(ftk::Action::create(
                "Rename...",
                [this]
                {
                    if (auto context = getContext())
                    {
                        renameColorTabDialog(context, getWindow(), _p->model);
                    }
                }));
            p.menu->addAction(ftk::Action::create(
                "Duplicate",
                [model]
                {
                    model->add();
                }));
            p.menu->addDivider();
            p.menu->addAction(ftk::Action::create(
                "Close",
                [this]
                {
                    if (auto context = getContext())
                    {
                        closeColorTab(context, getWindow(), _p->model, _p->model->getCurrent());
                    }
                }));
            p.menu->addAction(ftk::Action::create(
                "Close Others",
                [this]
                {
                    if (auto context = getContext())
                    {
                        closeOtherColorTabs(context, getWindow(), _p->model);
                    }
                }));
            p.menu->open(getWindow(), p.menuButton->getGeometry());
        }

        void closeColorTab(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<ftk::IWindow>& window,
            const std::shared_ptr<models::ColorTabsModel>& model,
            int index)
        {
            if (!model->closeLoses(index))
            {
                model->close(index);
                return;
            }
            context->getSystem<ftk::DialogSystem>()->confirm(
                "Close Color Tab",
                ftk::Format("Close \"{0}\" and its color settings?").
                    arg(models::getColorTabLabels(model->getTabs())[index]),
                window,
                [model, index](bool value)
                {
                    if (value)
                    {
                        model->close(index);
                    }
                },
                "Close");
        }

        void closeOtherColorTabs(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<ftk::IWindow>& window,
            const std::shared_ptr<models::ColorTabsModel>& model)
        {
            if (!model->closeOthersLoses())
            {
                model->closeOthers();
                return;
            }
            const size_t count = model->getTabs().size() - 1;
            context->getSystem<ftk::DialogSystem>()->confirm(
                "Close Other Color Tabs",
                1 == count ?
                    std::string("Close the other color tab and its color settings?") :
                    std::string(ftk::Format(
                        "Close the {0} other color tabs and their color settings?").
                        arg(count)),
                window,
                [model](bool value)
                {
                    if (value)
                    {
                        model->closeOthers();
                    }
                },
                "Close");
        }

        void renameColorTabDialog(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<ftk::IWindow>& window,
            const std::shared_ptr<models::ColorTabsModel>& model)
        {
            const int index = model->getCurrent();
            context->getSystem<ftk::DialogSystem>()->input(
                "Rename Color Tab",
                "Name, or nothing to name it for its look:",
                models::getColorTabLabels(model->getTabs())[index],
                window,
                [model, index](const std::string& value)
                {
                    // Accepted as it was offered, it goes on being named
                    // for its look.
                    if (value != models::getColorTabLabels(model->getTabs())[index])
                    {
                        model->rename(index, value);
                    }
                });
        }
    }
}
