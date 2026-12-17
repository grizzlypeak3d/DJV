// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#pragma once

#include <djv/UI/Export.h>

#include <ftk/UI/IContainer.h>

namespace djv
{
    namespace models
    {
        class ColorTabsModel;
    }

    namespace ui
    {
        //! The tabs of the Color tool, with a menu for them. Not visible
        //! with only one: the tool is then no different for having them.
        class DJV_UI_API_TYPE ColorTabsWidget : public ftk::IContainer
        {
            FTK_NON_COPYABLE(ColorTabsWidget);

        protected:
            void _init(
                const std::shared_ptr<ftk::Context>&,
                const std::shared_ptr<models::ColorTabsModel>&,
                const std::shared_ptr<IWidget>& parent);

            ColorTabsWidget();

        public:
            DJV_UI_API virtual ~ColorTabsWidget();

            DJV_UI_API static std::shared_ptr<ColorTabsWidget> create(
                const std::shared_ptr<ftk::Context>&,
                const std::shared_ptr<models::ColorTabsModel>&,
                const std::shared_ptr<IWidget>& parent = nullptr);

        private:
            void _showMenu();

            FTK_PRIVATE();
        };

        //! Close a tab, asking first when that loses settings (see
        //! models::ColorTabsModel::closeLoses()).
        DJV_UI_API void closeColorTab(
            const std::shared_ptr<ftk::Context>&,
            const std::shared_ptr<ftk::IWindow>&,
            const std::shared_ptr<models::ColorTabsModel>&,
            int);

        //! Close every tab but the current one, asking first when that
        //! loses settings.
        DJV_UI_API void closeOtherColorTabs(
            const std::shared_ptr<ftk::Context>&,
            const std::shared_ptr<ftk::IWindow>&,
            const std::shared_ptr<models::ColorTabsModel>&);

        //! Ask for a name for the current tab.
        DJV_UI_API void renameColorTabDialog(
            const std::shared_ptr<ftk::Context>&,
            const std::shared_ptr<ftk::IWindow>&,
            const std::shared_ptr<models::ColorTabsModel>&);
    }
}
