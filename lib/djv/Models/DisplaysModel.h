// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#pragma once

#include <djv/Models/Export.h>

#include <tlRender/Timeline/ColorOptions.h>
#include <tlRender/Core/HDR.h>

#include <ftk/Core/Observable.h>
#include <ftk/Core/Size.h>
#include <ftk/Core/Util.h>
#include <ftk/Core/Vector.h>

#include <nlohmann/json_fwd.hpp>

#include <memory>
#include <optional>
#include <string>
#include <vector>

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

        //! The color a place the picture goes is given, beside the viewport:
        //! an OpenColorIO display and view of its own, or, with no display,
        //! the viewport's. An HDR television as a second monitor wants a PQ
        //! display when the desktop does not.
        struct DJV_MODELS_API_TYPE DisplayColor
        {
            std::string display;
            std::string view;

            bool operator == (const DisplayColor&) const = default;
        };

        //! The display and view an output is given, from what was chosen
        //! for it and what the configuration has: the display when the
        //! configuration has it, and the view when that display has it, or
        //! else its first. Nothing, which follows the viewport, when the
        //! display is not chosen or the configuration does not have it.
        DJV_MODELS_API DisplayColor validateDisplayColor(
            const DisplayColor& chosen,
            const std::vector<std::string>& displays,
            const std::vector<std::string>& views);

        //! The viewport's options with an output's display and view in
        //! place of its own. Choosing a display for an output is choosing to
        //! color manage it, whether or not the viewport is, so the options
        //! are turned on; the input is left as it is, to resolve per clip
        //! when none is given.
        DJV_MODELS_API tl::OCIOOptions applyDisplayColor(
            const tl::OCIOOptions&,
            const DisplayColor&);

        //! How the secondary window's view is zoomed: to fit the picture,
        //! whatever the viewport shows of it, or as the viewport's is.
        enum class DJV_MODELS_API_TYPE SecondaryZoom
        {
            Fit,
            SameAsViewport,

            Count,
            First = Fit
        };
        FTK_ENUM(DJV_MODELS_API, SecondaryZoom);

        //! A view of the picture: where it is and how far it is zoomed, or
        //! that it is fitted.
        struct DJV_MODELS_API_TYPE OutputView
        {
            ftk::V2I pos;
            double zoom = 1.0;
            bool frame = true;

            bool operator == (const OutputView&) const = default;
        };

        //! Get the view of an output of the viewport's picture, a second
        //! window or a device: fitted, or following the viewport.
        //!
        //! Following, the point of the picture in the middle of the viewport
        //! is in the middle of the output, zoomed as far past fitting as the
        //! viewport is. A picture fitted in the viewport is then fitted in
        //! the output, whatever the shapes of the two, and zooming goes on
        //! from that; scaled by the two widths, an output of another shape
        //! jumped at the first step.
        //!
        //! The viewport's view is its position, zoom and whether it is
        //! fitted; the sizes are the viewport's, the picture's as it is
        //! drawn at a zoom of one, and the output's.
        DJV_MODELS_API OutputView getOutputView(
            SecondaryZoom,
            const ftk::V2I& viewPos,
            double viewZoom,
            bool viewFrame,
            const ftk::Size2I& viewSize,
            const ftk::Size2I& renderSize,
            const ftk::Size2I& outputSize);

        //! What the secondary window shows and where.
        struct DJV_MODELS_API_TYPE SecondaryDisplay
        {
            //! Its color, as chosen.
            DisplayColor color;

            //! How its view is zoomed.
            SecondaryZoom zoom = SecondaryZoom::Fit;

            //! The monitor it fills, by name, or empty for a window of its
            //! own. A monitor is known by name: the order the system lists
            //! them in changes when one is plugged in.
            std::string monitor;

            //! Whether it was open when the application quit, to open again
            //! at the next start, as the Blackmagic output turns on again.
            bool open = false;

            bool operator == (const SecondaryDisplay&) const = default;
        };

        //! The path the picture takes to a place it is shown, for saying
        //! it in that place's section: what the file is, what is applied
        //! on the way, and what the screen is given.
        struct DJV_MODELS_API_TYPE ColorChain
        {
            //! Whether the place is color managed: OpenColorIO is on, or it
            //! has a display of its own.
            bool managed = false;

            //! The input color space and where it came from, as the color
            //! model says it ("ACEScg (file)", "Per clip"); empty with no
            //! file open.
            std::string input;

            //! Whether the file declares a color space the configuration
            //! does not have, so the picture is shown as it is.
            bool unresolved = false;

            //! The look, or empty for none.
            std::string look;

            //! The display and view the place is given.
            std::string display;
            std::string view;

            //! The LUT's file name, or empty for none, and whether it is
            //! applied before the configuration rather than after, and
            //! inverted.
            std::string lut;
            bool lutFirst = false;
            bool lutInverse = false;

            //! What a video output is sent, where that is said: its mode
            //! and pixel type.
            std::string signal;

            //! What the screen is told of HDR, or empty where the picture
            //! is SDR: "HDR (PQ)".
            std::string hdr;

            bool operator == (const ColorChain&) const = default;
        };

        //! The chain a place is given, from the viewport's options with
        //! the input resolved (ColorModel::observeResolvedOCIOOptions()),
        //! the input as it is said (observeResolvedInputAlways()), the LUT,
        //! and the place's own display and view as the configuration has
        //! them (validateDisplayColor()), or none for the viewport's.
        DJV_MODELS_API ColorChain getColorChain(
            const tl::OCIOOptions&,
            const std::string& resolvedInput,
            const tl::LUTOptions&,
            const DisplayColor& = DisplayColor());

        //! Get whether a LUT is the display's calibration: it is applied
        //! after the display and view. With OpenColorIO off there is no
        //! display to calibrate, and a LUT is the picture's look.
        DJV_MODELS_API bool isCalibration(const tl::OCIOOptions&, const tl::LUTOptions&);

        //! What is done to the picture for its look, in a line: the LUT and
        //! the look. Empty for nothing.
        DJV_MODELS_API std::string getLookLabel(const ColorChain&);

        //! What is done to it for the display, in a line: the display, the
        //! view, a calibration LUT, and what the screen is told of HDR.
        //! Empty for nothing.
        DJV_MODELS_API std::string getDisplayLabel(const ColorChain&);

        //! The chain as it is said, a step a line, each after the first
        //! led by an arrow.
        DJV_MODELS_API std::vector<std::string> getChainLabels(const ColorChain&);

        //! The chain as one text, the steps on lines of their own.
        DJV_MODELS_API std::string getChainLabel(const ColorChain&);

        DJV_MODELS_API void to_json(nlohmann::json&, const DisplayColor&);
        DJV_MODELS_API void from_json(const nlohmann::json&, DisplayColor&);
        DJV_MODELS_API void to_json(nlohmann::json&, const SecondaryDisplay&);
        DJV_MODELS_API void from_json(const nlohmann::json&, SecondaryDisplay&);

        //! The lists an output's color is chosen from: the configuration's
        //! displays, and the views of the display the output has.
        struct DJV_MODELS_API_TYPE DisplayColorLists
        {
            std::vector<std::string> displays;
            std::vector<std::string> views;

            bool operator == (const DisplayColorLists&) const = default;
        };

        //! The places the picture goes beside the main viewport, and the
        //! color each is given. DJV has the secondary window; DJV Studio's
        //! Blackmagic output keeps its own choice in its devices model and
        //! resolves it with the same functions.
        class DJV_MODELS_API_TYPE DisplaysModel : public std::enable_shared_from_this<DisplaysModel>
        {
            FTK_NON_COPYABLE(DisplaysModel);

        protected:
            void _init(
                const std::shared_ptr<ftk::Context>&,
                const std::shared_ptr<ftk::Settings>&,
                const std::shared_ptr<ColorModel>&);

            DisplaysModel();

        public:
            DJV_MODELS_API ~DisplaysModel();

            //! Create a new model.
            DJV_MODELS_API static std::shared_ptr<DisplaysModel> create(
                const std::shared_ptr<ftk::Context>&,
                const std::shared_ptr<ftk::Settings>&,
                const std::shared_ptr<ColorModel>&);

            //! Save the settings.
            DJV_MODELS_API void save();

            //! Get the secondary window's settings.
            DJV_MODELS_API const SecondaryDisplay& getSecondary() const;

            //! Observe the secondary window's settings.
            DJV_MODELS_API std::shared_ptr<ftk::IObservable<SecondaryDisplay> > observeSecondary() const;

            //! Set the secondary window's color.
            DJV_MODELS_API void setSecondaryColor(const DisplayColor&);

            //! Set the monitor the secondary window fills, or empty for a
            //! window.
            DJV_MODELS_API void setSecondaryMonitor(const std::string&);

            //! Set how the secondary window's view is zoomed.
            DJV_MODELS_API void setSecondaryZoom(SecondaryZoom);

            //! Set whether the secondary window is open, as the user left
            //! it: opened or closed, not closed by the application quitting.
            DJV_MODELS_API void setSecondaryOpen(bool);

            //! Observe the secondary window's color as the configuration
            //! has it: what the viewport is given (see
            //! validateDisplayColor()).
            DJV_MODELS_API std::shared_ptr<ftk::IObservable<DisplayColor> > observeSecondaryColor() const;

            //! Observe whether the secondary window shows the picture as HDR:
            //! nothing while it follows the viewport, which then follows the
            //! View tool's setting, and with a display of its own, PQ for an
            //! HDR display and SDR otherwise. The secondary window is the
            //! one place an HDR television beside an SDR desktop wants
            //! otherwise.
            DJV_MODELS_API std::shared_ptr<ftk::IObservable<std::optional<tl::HDR_EOTF> > > observeSecondaryHDRTransfer() const;

            //! Observe the lists the secondary window's color is chosen
            //! from.
            DJV_MODELS_API std::shared_ptr<ftk::IObservable<DisplayColorLists> > observeSecondaryLists() const;

            //! Observe the path the picture takes to the viewport, and to
            //! the secondary window. What each screen is told (the signal)
            //! is the application's to add: whether a window is HDR is the
            //! renderer's to say.
            DJV_MODELS_API std::shared_ptr<ftk::IObservable<ColorChain> > observeViewportChain() const;
            DJV_MODELS_API std::shared_ptr<ftk::IObservable<ColorChain> > observeSecondaryChain() const;

        private:
            void _secondaryUpdate();
            void _chainUpdate();

            FTK_PRIVATE();
        };
    }
}
