// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/App/ColorMenu.h>

#include <djv/App/ColorActions.h>

namespace djv
{
    namespace app
    {
        void ColorMenu::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<ColorActions>& colorActions,
            const std::shared_ptr<IWidget>& parent)
        {
            Menu::_init(context, parent);

            auto actions = colorActions->getActions();
            addAction(actions["OCIO"]);
            addAction(actions["LUT"]);
            addAction(actions["PrevLUT"]);
            addAction(actions["NextLUT"]);
            addDivider();
            addAction(actions["NewTab"]);
            addAction(actions["CloseTab"]);
            addAction(actions["PrevTab"]);
            addAction(actions["NextTab"]);
            addDivider();
            addAction(actions["Enabled"]);
            addAction(actions["Reset"]);
        }

        ColorMenu::~ColorMenu()
        {}

        std::shared_ptr<ColorMenu> ColorMenu::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<ColorActions>& actions,
            const std::shared_ptr<IWidget>& parent)
        {
            auto out = std::shared_ptr<ColorMenu>(new ColorMenu);
            out->_init(context, actions, parent);
            return out;
        }
    }
}
