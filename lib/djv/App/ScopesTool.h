// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#pragma once

#include <djv/App/Export.h>
#include <djv/App/IToolWidget.h>

namespace djv
{
    namespace ui
    {
        class ScopeWidget;
    }

    namespace app
    {
        //! Scopes tool: a scope of the picture in the viewport. An
        //! application with scales or sources of its own adds their
        //! controls with addRow() and sets them on the scope widget.
        class DJV_APP_API_TYPE ScopesTool : public IToolWidget
        {
            FTK_NON_COPYABLE(ScopesTool);

        protected:
            void _init(
                const std::shared_ptr<ftk::Context>&,
                const std::shared_ptr<App>&,
                const std::shared_ptr<MainWindow>&,
                const std::shared_ptr<IWidget>& parent);

            ScopesTool();

        public:
            DJV_APP_API virtual ~ScopesTool();

            DJV_APP_API static std::shared_ptr<ScopesTool> create(
                const std::shared_ptr<ftk::Context>&,
                const std::shared_ptr<App>&,
                const std::shared_ptr<MainWindow>&,
                const std::shared_ptr<IWidget>& parent = nullptr);

            //! Get the widget that draws the scope.
            DJV_APP_API const std::shared_ptr<ui::ScopeWidget>& getScopeWidget() const;

            //! Get whether the scope is of the viewport's picture.
            DJV_APP_API bool hasViewportSource() const;

            //! Set whether the scope is of the viewport's picture, the
            //! default. An application with another source turns this off
            //! and gives the scope widget its pictures; the viewport then
            //! keeps none for scopes.
            DJV_APP_API void setViewportSource(bool);

            //! Add a row after the built in ones: a label and a control.
            DJV_APP_API void addRow(
                const std::string& label,
                const std::shared_ptr<ftk::IWidget>&);

        private:
            FTK_PRIVATE();
        };
    }
}
