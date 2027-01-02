// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#pragma once

#include <djv/UI/Export.h>
#include <djv/Models/Export.h>

#include <tlRender/Timeline/ColorOptions.h>

#include <ftk/UI/IContainer.h>

namespace ftk
{
    class CheckBox;
    class Settings;
}

namespace tl
{
    namespace ui
    {
        class Viewport;
    }
}

namespace djv
{
    namespace models
    {
        class ColorModel;
        class OCIOModel;
        class ViewportModel;
    }

    namespace ui
    {
        // The sections of the Color tool, each what one thing is: the
        // configuration, and then, in the order of the picture's path, the
        // media's input, its look, the adjustments made for viewing it, and
        // the display. The OpenColorIO model given is kept the same as the
        // color model's options by the tool.

        //! The OpenColorIO configuration.
        class DJV_UI_API_TYPE OCIOConfigWidget : public ftk::IContainer
        {
            FTK_NON_COPYABLE(OCIOConfigWidget);

        protected:
            void _init(
                const std::shared_ptr<ftk::Context>&,
                const std::shared_ptr<models::OCIOModel>&,
                const std::shared_ptr<IWidget>& parent);

            OCIOConfigWidget();

        public:
            DJV_UI_API virtual ~OCIOConfigWidget();

            DJV_UI_API static std::shared_ptr<OCIOConfigWidget> create(
                const std::shared_ptr<ftk::Context>&,
                const std::shared_ptr<models::OCIOModel>&,
                const std::shared_ptr<IWidget>& parent = nullptr);

            //! Get the check box that turns OpenColorIO on and off, which
            //! the Color tool puts in the section's title.
            DJV_UI_API std::shared_ptr<ftk::CheckBox> getEnabledCheckBox() const;

        private:
            FTK_PRIVATE();
        };

        //! The input color space, and the ones assigned to file name
        //! extensions.
        class DJV_UI_API_TYPE ColorInputWidget : public ftk::IContainer
        {
            FTK_NON_COPYABLE(ColorInputWidget);

        protected:
            void _init(
                const std::shared_ptr<ftk::Context>&,
                const std::shared_ptr<models::ColorModel>&,
                const std::shared_ptr<models::OCIOModel>&,
                const std::shared_ptr<IWidget>& parent);

            ColorInputWidget();

        public:
            DJV_UI_API virtual ~ColorInputWidget();

            DJV_UI_API static std::shared_ptr<ColorInputWidget> create(
                const std::shared_ptr<ftk::Context>&,
                const std::shared_ptr<models::ColorModel>&,
                const std::shared_ptr<models::OCIOModel>&,
                const std::shared_ptr<IWidget>& parent = nullptr);

        private:
            void _extUpdate();

            FTK_PRIVATE();
        };

        //! The LUT, in a row: whether it is on, which one, of those in its
        //! directory, and a menu of the rest. The arrow keys go through
        //! them with the picture following.
        class DJV_UI_API_TYPE LUTWidget : public ftk::IContainer
        {
            FTK_NON_COPYABLE(LUTWidget);

        protected:
            void _init(
                const std::shared_ptr<ftk::Context>&,
                const std::shared_ptr<models::ColorModel>&,
                const std::shared_ptr<IWidget>& parent);

            LUTWidget();

        public:
            DJV_UI_API virtual ~LUTWidget();

            DJV_UI_API static std::shared_ptr<LUTWidget> create(
                const std::shared_ptr<ftk::Context>&,
                const std::shared_ptr<models::ColorModel>&,
                const std::shared_ptr<IWidget>& parent = nullptr);

        private:
            void _showMenu();

            FTK_PRIVATE();
        };

        //! The look: a LUT, or with OpenColorIO on, one of the
        //! configuration's looks.
        class DJV_UI_API_TYPE LookWidget : public ftk::IContainer
        {
            FTK_NON_COPYABLE(LookWidget);

        protected:
            void _init(
                const std::shared_ptr<ftk::Context>&,
                const std::shared_ptr<models::ColorModel>&,
                const std::shared_ptr<models::OCIOModel>&,
                const std::shared_ptr<IWidget>& parent);

            LookWidget();

        public:
            DJV_UI_API virtual ~LookWidget();

            DJV_UI_API static std::shared_ptr<LookWidget> create(
                const std::shared_ptr<ftk::Context>&,
                const std::shared_ptr<models::ColorModel>&,
                const std::shared_ptr<models::OCIOModel>&,
                const std::shared_ptr<IWidget>& parent = nullptr);

        private:
            void _widgetUpdate();
            void _showAddMenu();

            FTK_PRIVATE();
        };

        //! The adjustments, added one at a time and shown in the order they
        //! are applied. The ones that were added are kept in the settings.
        class DJV_UI_API_TYPE AdjustWidget : public ftk::IContainer
        {
            FTK_NON_COPYABLE(AdjustWidget);

        protected:
            void _init(
                const std::shared_ptr<ftk::Context>&,
                const std::shared_ptr<ftk::Settings>&,
                const std::shared_ptr<models::ViewportModel>&,
                const std::shared_ptr<IWidget>& parent);

            AdjustWidget();

        public:
            DJV_UI_API virtual ~AdjustWidget();

            DJV_UI_API static std::shared_ptr<AdjustWidget> create(
                const std::shared_ptr<ftk::Context>&,
                const std::shared_ptr<ftk::Settings>&,
                const std::shared_ptr<models::ViewportModel>&,
                const std::shared_ptr<IWidget>& parent = nullptr);

            //! Set the viewport whose picture the levels' histogram is of,
            //! or none for an empty histogram. The picture is asked for
            //! while the histogram is in view.
            DJV_UI_API void setViewport(const std::shared_ptr<tl::ui::Viewport>&);

        private:
            void _rowsUpdate();
            void _save();
            void _showRowMenu(size_t);
            void _showAddMenu();
            void _pictureUpdate();
            void _levelsAuto();
            void _levelsReset();

            FTK_PRIVATE();
        };

        //! The viewport's display and view, and the display's calibration
        //! LUT.
        class DJV_UI_API_TYPE ColorDisplayWidget : public ftk::IContainer
        {
            FTK_NON_COPYABLE(ColorDisplayWidget);

        protected:
            void _init(
                const std::shared_ptr<ftk::Context>&,
                const std::shared_ptr<models::ColorModel>&,
                const std::shared_ptr<models::OCIOModel>&,
                const std::shared_ptr<IWidget>& parent);

            ColorDisplayWidget();

        public:
            DJV_UI_API virtual ~ColorDisplayWidget();

            DJV_UI_API static std::shared_ptr<ColorDisplayWidget> create(
                const std::shared_ptr<ftk::Context>&,
                const std::shared_ptr<models::ColorModel>&,
                const std::shared_ptr<models::OCIOModel>&,
                const std::shared_ptr<IWidget>& parent = nullptr);

        private:
            FTK_PRIVATE();
        };
    }
}
