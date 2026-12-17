// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#pragma once

#include <djv/Models/Export.h>

#include <tlRender/Timeline/ColorOptions.h>
#include <tlRender/Timeline/DisplayOptions.h>

#include <ftk/Core/ObservableList.h>

#include <map>

namespace ftk
{
    class Context;
    class Settings;
}

namespace djv
{
    namespace models
    {
        class ColorModel;
        class ViewportModel;

        //! What a tab of the Color tool holds: everything the tool sets.
        struct DJV_MODELS_API_TYPE ColorTab
        {
            //! The name it was given, or empty to be named for what it does.
            std::string                        name;

            tl::OCIOOptions                    ocio;
            std::map<std::string, std::string> extColorSpaces;
            tl::LUTOptions                     lut;
            tl::Color                          color;
            tl::Levels                         levels;
            tl::Exposure                       exposure;
            tl::SoftClip                       softClip;

            bool operator == (const ColorTab&) const = default;
        };

        //! The names to show for tabs: the ones they were given, or else for
        //! what each does, which is its look before anything, and numbered
        //! where two would be the same.
        DJV_MODELS_API std::vector<std::string> getColorTabLabels(
            const std::vector<ColorTab>&);

        DJV_MODELS_API void to_json(nlohmann::json&, const ColorTab&);
        DJV_MODELS_API void from_json(const nlohmann::json&, ColorTab&);

        //! Tabs of color settings, to switch between. The current tab's are
        //! the ones in the color and viewport models, and it keeps whatever
        //! is changed there, so there is nothing to save. There is always
        //! at least one.
        class DJV_MODELS_API_TYPE ColorTabsModel : public std::enable_shared_from_this<ColorTabsModel>
        {
            FTK_NON_COPYABLE(ColorTabsModel);

        protected:
            void _init(
                const std::shared_ptr<ftk::Settings>&,
                const std::shared_ptr<ColorModel>&,
                const std::shared_ptr<ViewportModel>&);

            ColorTabsModel();

        public:
            DJV_MODELS_API ~ColorTabsModel();

            //! Create a new model. The tabs are the ones saved; the current
            //! one takes the settings the other models have, which can be
            //! from the command line.
            DJV_MODELS_API static std::shared_ptr<ColorTabsModel> create(
                const std::shared_ptr<ftk::Settings>&,
                const std::shared_ptr<ColorModel>&,
                const std::shared_ptr<ViewportModel>&);

            //! Save the settings.
            DJV_MODELS_API void save();

            //! Get the tabs.
            DJV_MODELS_API const std::vector<ColorTab>& getTabs() const;

            //! Observe the tabs.
            DJV_MODELS_API std::shared_ptr<ftk::IObservableList<ColorTab> > observeTabs() const;

            //! Get the current tab.
            DJV_MODELS_API int getCurrent() const;

            //! Observe the current tab.
            DJV_MODELS_API std::shared_ptr<ftk::IObservable<int> > observeCurrent() const;

            //! Set the current tab, which puts its settings in place.
            DJV_MODELS_API void setCurrent(int);

            //! Go to the next tab, around at the end.
            DJV_MODELS_API void next();

            //! Go to the previous tab, around at the start.
            DJV_MODELS_API void prev();

            //! Add a tab after the current one and go to it. It is a copy,
            //! to change something in and compare.
            DJV_MODELS_API void add();

            //! Close a tab. The last one stays.
            DJV_MODELS_API void close(int);

            //! Close every tab but the current one.
            DJV_MODELS_API void closeOthers();

            //! Get whether closing a tab loses settings: it has some that
            //! are not the defaults, and no other tab has the same.
            DJV_MODELS_API bool closeLoses(int) const;

            //! Get whether closing every tab but the current one loses
            //! settings.
            DJV_MODELS_API bool closeOthersLoses() const;

            //! Name a tab, or with an empty name have it named for what it
            //! does.
            DJV_MODELS_API void rename(int, const std::string&);

        private:
            //! Get the settings the other models have.
            void _get(ColorTab&) const;
            void _set(const ColorTab&);
            void _currentUpdate();

            FTK_PRIVATE();
        };
    }
}
