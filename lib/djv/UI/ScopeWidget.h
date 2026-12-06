// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#pragma once

#include <djv/UI/Export.h>

#include <tlRender/Timeline/Scope.h>

#include <ftk/UI/IWidget.h>

namespace djv
{
    namespace ui
    {
        //! Scope widget: a scope of a picture, with its graticule.
        class DJV_UI_API_TYPE ScopeWidget : public ftk::IWidget
        {
            FTK_NON_COPYABLE(ScopeWidget);

        protected:
            void _init(
                const std::shared_ptr<ftk::Context>&,
                const std::shared_ptr<IWidget>& parent);

            ScopeWidget();

        public:
            DJV_UI_API virtual ~ScopeWidget();

            DJV_UI_API static std::shared_ptr<ScopeWidget> create(
                const std::shared_ptr<ftk::Context>&,
                const std::shared_ptr<IWidget>& parent = nullptr);

            //! Get the scope.
            DJV_UI_API tl::Scope getScope() const;

            //! Set the scope.
            DJV_UI_API void setScope(tl::Scope);

            //! Get what the values are read as.
            DJV_UI_API tl::ScopeScale getScale() const;

            //! Set what the values are read as. Percent is the default.
            DJV_UI_API void setScale(tl::ScopeScale);

            //! Set values to mark on the scope, in what the scale is
            //! labelled in.
            DJV_UI_API void setMarks(const std::vector<tl::ScopeMark>&);

            //! Set the picture the scope is of; see
            //! tl::ui::Viewport::observeScopePicture().
            DJV_UI_API void setPicture(const std::shared_ptr<ftk::Image>&);

            DJV_UI_API ftk::Size2I getSizeHint() const override;
            DJV_UI_API void sizeHintEvent(const ftk::SizeHintEvent&) override;
            DJV_UI_API void drawEvent(const ftk::Box2I&, const ftk::DrawEvent&) override;

        private:
            void _scopeUpdate();

            FTK_PRIVATE();
        };
    }
}
