// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#pragma once

#include <djv/Models/Export.h>

#include <djv/Models/ViewportModel.h>

#include <tlRender/Timeline/ColorOptions.h>
#include <tlRender/Timeline/CompareOptions.h>
#include <tlRender/Timeline/BackgroundOptions.h>
#include <tlRender/Timeline/DisplayOptions.h>
#include <tlRender/Timeline/ForegroundOptions.h>
#include <tlRender/Core/Time.h>

#include <ftk/Core/Path.h>
#include <ftk/Core/Vector.h>

#include <opentimelineio/timeline.h>

#include <nlohmann/json.hpp>

#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace tl
{
    class Player;
}

namespace djv
{
    namespace models
    {
        //! The newest review document version this DJV reads and writes.
        //! Version 2 added strokes that are shapes or text; a document with
        //! only freehand strokes is written as version 1, which older versions
        //! read (see reviewVersionFor()). Version 3 is markers and drawings
        //! at their frames' own times where those are not the timeline's
        //! (see ReviewTimes).
        //!
        //! Incremented only when a document this version writes can no longer
        //! be read correctly by an older DJV. Additive changes -- a new key, a
        //! new section -- keep the version, because the reader ignores what it
        //! does not recognize. A reader that meets a higher version refuses the
        //! document rather than guess at it. See docs/review-format.md.
        constexpr int reviewVersion = 3;

        //! Whose times the markers and the drawings are at.
        //!
        //! A marker or a drawing is about frames of a file. Kept at the
        //! frames' own times it stays with them however the file is played:
        //! a sequence read with its missing frames left out plays only the
        //! frames it has, end to end, and a clip trimmed at its head starts
        //! part way into its media, so for those the timeline's times are
        //! not the frames'. Documents were written with the timeline's times
        //! before DJV 3.9, and say nothing; since then they are written with
        //! the frames' own, and say so.
        enum class DJV_MODELS_API_TYPE ReviewTimes
        {
            Timeline,
            Media,

            Count,
            First = Timeline
        };
        FTK_ENUM(DJV_MODELS_API, ReviewTimes);

        //! Whether this build can read a review document of the given version.
        //!
        //! False means the document was written by a newer DJV. Reading it
        //! anyway would drop what this build does not understand, and the next
        //! save would write that loss back over the user's file.
        DJV_MODELS_API bool reviewVersionSupported(int version);

        //! \name Optional time comparison
        //! Compare strictly: either both unset, or both set to the same value
        //! at the same rate.
        //!
        //! std::optional would otherwise use OTIO's operator==, which converts
        //! between rates -- frame 12 at 24fps would equal frame 24 at 48fps,
        //! and two annotations on different frames would compare equal.
        ///@{

        //! Whether two optional times are the same: both unset, or the same
        //! value at the same rate.
        DJV_MODELS_API bool sameTime(
            const std::optional<OTIO_NS::RationalTime>&,
            const std::optional<OTIO_NS::RationalTime>&);
        //! Whether two optional time ranges are the same: both unset, or the
        //! same start and duration at the same rate.
        DJV_MODELS_API bool sameRange(
            const std::optional<OTIO_NS::TimeRange>&,
            const std::optional<OTIO_NS::TimeRange>&);

        ///@}

        //! Generate a stable, unique identifier for a review file entry.
        //!
        //! Assigned when a file is opened so that annotations and notes (phase 3)
        //! can reference a file by identity rather than by list index, which is
        //! not stable across close/reorder.
        DJV_MODELS_API std::string generateId();

        //! The current UTC time, ISO 8601 (e.g. "2026-07-26T18:05:00Z").
        DJV_MODELS_API std::string timestamp();

        //! Who is making the markers and the drawings: the author set with
        //! setReviewAuthor(), and where none is set the user name the system
        //! gives (USERNAME on Windows, USER elsewhere), except on the iPad,
        //! whose user is the same for everyone. DJV has no accounts and
        //! reviews are passed from hand to hand, so this is a label rather
        //! than an identity: it says who wrote a note when a session comes
        //! back from someone else.
        DJV_MODELS_API std::string reviewAuthor();

        //! Set the author, from the settings. Empty goes back to the user
        //! name the system gives.
        DJV_MODELS_API void setReviewAuthor(const std::string&);

        //! A single file entry in a review.
        struct DJV_MODELS_API_TYPE ReviewFile
        {
            //! The file's identifier, which the rest of the review refers to it
            //! by.
            std::string id;
            std::string path;          //!< Preferred: relative to the .djvr.
            std::string pathAbsolute;  //!< Fallback: absolute path.

            //! Separate audio, resolved like the file above: the relative form
            //! is preferred, the absolute one is the fallback.
            std::string audioPath;
            //! The separate audio's absolute path.
            std::string audioPathAbsolute;
            //! The video layer shown, by index.
            int         videoLayer = 0;
            //! The media reference key; empty for the authored references.
            std::string mediaReferenceKey;
            //! The playback speed, in frames per second. Negative is none
            //! saved, and the file plays at its own speed.
            double      speed = -1.0;
            //! The current time. Unset when the file had not been played.
            std::optional<OTIO_NS::RationalTime> currentTime;
            //! The in/out points. Unset when the file had not been played.
            std::optional<OTIO_NS::TimeRange>    inOutRange;
        };

        //! Comparison setup for a review.
        struct DJV_MODELS_API_TYPE ReviewCompare
        {
            std::string              aId;   //!< The "A" file, by ReviewFile::id.
            std::vector<std::string> bIds;  //!< The "B" files, by ReviewFile::id.
            //! The compare options.
            tl::CompareOptions       options;
            //! The compare time mode.
            tl::CompareTime          time = tl::CompareTime::Relative;
        };

        //! Viewport view state for a review.
        struct DJV_MODELS_API_TYPE ReviewView
        {
            bool     frameView = true;  //!< If true, pos/zoom are ignored on load.
            //! Where the image's origin is in the view, in pixels of the view.
            ftk::V2I pos;
            //! The view zoom: the pixels of the view to a pixel of the image.
            double   zoom = 1.0;
        };

        //! Color and image display state for a review.
        struct DJV_MODELS_API_TYPE ReviewColor
        {
            //! The OCIO options.
            tl::OCIOOptions       ocio;
            //! The LUT options.
            tl::LUTOptions        lut;
            //! The display options.
            tl::DisplayOptions    display;
            //! The background options.
            tl::BackgroundOptions background;
            //! The foreground options.
            tl::ForegroundOptions foreground;
            //! The aspect ratio options.
            AspectRatioOptions    aspectRatio;
            //! The HUD options.
            HUDOptions            hud;
        };

        //! Interface state for a review. The window layout is
        //! deliberately absent: it belongs to the reader, not the session.
        struct DJV_MODELS_API_TYPE ReviewUI
        {
            //! The open tool panels, in their listed order.
            std::vector<std::string> openTools;
        };

        //! What a stroke is: freehand ink along its points, a shape between
        //! them, or text at one of them.
        enum class ReviewStrokeKind
        {
            Freehand,
            Line,
            Arrow,
            Rectangle,
            Ellipse,
            Text,

            Count,
            First = Freehand
        };
        FTK_ENUM(DJV_MODELS_API, ReviewStrokeKind);

        //! A single stroke of an annotation: freehand ink, a shape, or text.
        //!
        //! The points and the width are expressed in the pixels of the source
        //! image, so a stroke keeps its position and its weight whatever the
        //! zoom, the pan or the comparison mode. Both are written with the space
        //! they are expressed in, and a stroke in a space this version does not
        //! know is skipped rather than misplaced. See docs/review-format.md.
        //!
        //! What the points are depends on the kind: the path of freehand ink;
        //! the two ends of a line or an arrow, the head at the second; two
        //! opposite corners of a rectangle or of the box an ellipse fills; the
        //! top left of text. A stroke of a kind other than freehand makes the
        //! document version 2; see reviewVersionFor().
        struct DJV_MODELS_API_TYPE ReviewStroke
        {
            //! What the stroke is.
            ReviewStrokeKind      kind = ReviewStrokeKind::Freehand;
            //! The color, orange by default.
            ftk::Color4F          color = ftk::Color4F(1.F, .365F, .02F, 1.F);
            //! The width of the line, in the pixels of the source image.
            float                 width = 4.F;
            //! The points, in the pixels of the source image.
            std::vector<ftk::V2F> points;
            //! How hard a pen pressed at each point, zero to one, for a
            //! freehand stroke drawn with one; empty for a mouse or a
            //! finger, which draw at the width as it is. A reader that
            //! does not know it draws the stroke at its width.
            std::vector<float>    pressures;

            //! The text, for a text stroke, and its height in the pixels of
            //! the source image.
            std::string           text;
            //! The height of the text, in the pixels of the source image.
            float                 textSize = 48.F;

            //! Whether text is drawn on a plate, dark behind light text and
            //! light behind dark, so it reads over any picture. A reader that
            //! does not know it draws the text alone.
            bool                  textBackground = false;

            bool operator == (const ReviewStroke&) const = default;
        };

        //! The drawing on one frame of one source.
        struct DJV_MODELS_API_TYPE ReviewAnnotation
        {
            //! The annotation's identifier.
            std::string id;

            //! The source the drawing belongs to, by ReviewFile::id.
            std::string sourceId;

            //! The frame the drawing appears on. A drawing is visible on this
            //! frame only.
            std::optional<OTIO_NS::RationalTime> time;

            //! Who drew it, and when, ISO 8601. Both are optional: a document
            //! written before they existed simply leaves them empty.
            std::string author;
            //! When it was drawn, ISO 8601.
            std::string created;

            //! The strokes, in the order they were drawn.
            std::vector<ReviewStroke> strokes;

            DJV_MODELS_API bool operator == (const ReviewAnnotation&) const;
            DJV_MODELS_API bool operator != (const ReviewAnnotation&) const;
        };

        //! The default marker color.
        DJV_MODELS_API const ftk::Color4F& reviewMarkerColor();

        //! The default color of the markers Detect Cuts adds: apart from the
        //! notes' green, the playhead, and the in/out band, so the cuts read
        //! as cuts in the list and on the timeline.
        DJV_MODELS_API const ftk::Color4F& cutMarkerColor();

        //! The markers Detect Cuts adds: a name, none by default -- the
        //! frame says where, and seventy cards saying "Cut" say nothing --
        //! and a color.
        struct DJV_MODELS_API_TYPE CutMarkerOptions
        {
            std::string name;
            ftk::Color4F color = cutMarkerColor();

            bool operator == (const CutMarkerOptions&) const = default;
        };

        //! Review feedback: a marker anchored to a span of frames.
        //!
        //! One type covers what used to be two: a note is a marker with text
        //! and a one-frame span, a named range is a marker with a name and a
        //! wider one, and a marker may be both. The fields map one to one
        //! onto OTIO markers, so import and export are lossless by
        //! construction. A marker about frames belongs to the file they
        //! are frames of. See docs/review-format.md.
        struct DJV_MODELS_API_TYPE ReviewMarker
        {
            //! The marker's identifier.
            std::string id;

            //! The file the marker is about, by ReviewFile::id. Empty for a
            //! marker about every file: one about no frame in particular,
            //! and the markers of a review from before DJV 3.9.
            std::string sourceId;

            //! Short label. Optional: the interface shows the frames when
            //! there is no name to show.
            std::string name;

            //! The frames the marker is about; a single frame is a one-frame
            //! span. Optional: a marker about no frame in particular speaks
            //! about the whole review.
            std::optional<OTIO_NS::TimeRange> range;

            //! The color, green by default.
            ftk::Color4F color = reviewMarkerColor();

            //! The body.
            std::string text;

            //! Who wrote it. Optional: empty when the environment does not say.
            std::string author;

            //! When the marker was made, ISO 8601.
            std::string created;

            DJV_MODELS_API bool operator == (const ReviewMarker&) const;
            DJV_MODELS_API bool operator != (const ReviewMarker&) const;
        };

        //! A complete review: files, comparison, view, color and interface state.
        //!
        //! Serialized to a versioned JSON document with the ".djvr" extension.
        struct DJV_MODELS_API_TYPE Review
        {
            //! The version the document was read as. It is written as
            //! reviewVersionFor() says.
            int         version = reviewVersion;
            //! The application and version that wrote the document.
            std::string app;
            //! When the document was written, ISO 8601 UTC.
            std::string created;

            //! The files, in tab order.
            std::vector<ReviewFile> files;
            //! The A/B comparison: the files, the options and the time mode.
            ReviewCompare           compare;
            //! The view's framing, pan and zoom.
            ReviewView              view;
            //! The color and image display options.
            ReviewColor             color;
            //! The interface state: the open tools.
            ReviewUI                ui;
            //! The drawings, by file and frame.
            std::vector<ReviewAnnotation> annotations;
            //! The markers.
            std::vector<ReviewMarker> markers;
            //! Whose times the markers and the drawings are at: the frames'
            //! own, as documents are written; the timeline's for a document
            //! read that does not say.
            ReviewTimes times = ReviewTimes::Media;
            //! Whether the frames' own times are other than the timeline's
            //! for the file the review is of. That makes the document
            //! version 3: a reader of version 2 takes the times for the
            //! timeline's and would put the markers on other frames.
            bool timesMapped = false;

            //! The document as loaded, verbatim. Used to carry unknown top-level
            //! sections through a load/save cycle without loss. See
            //! docs/review-format.md.
            nlohmann::json raw;

            //! The top-level sections that were present but could not be read,
            //! by name.
            //!
            //! A section is written by a serializer that requires every key it
            //! knows, so a single key added upstream makes the whole section
            //! fail. Letting that failure through would cost the user the rest
            //! of the document -- the annotations and the notes above all -- so
            //! the section is skipped instead, and saving copies it back out of the
            //! raw document untouched rather than overwriting it with defaults.
            std::vector<std::string> unreadSections;

            //! The items of the annotations, markers and files lists that
            //! could not be read, verbatim, keyed by section name.
            //!
            //! Those lists are edited during the session, so they cannot simply
            //! be left alone the way a section above is: a new note has to reach
            //! the file. The items that were not understood are re-emitted after
            //! the ones that were, so an annotation drawn by a newer DJV is not
            //! destroyed by an older one opening the review and saving it.
            nlohmann::json unreadItems;
        };

        //! The version a review is written as: the lowest one that reads
        //! everything in it, so that a document stays open to older versions
        //! until it holds something they would get wrong.
        DJV_MODELS_API int reviewVersionFor(const Review&);

        //! \name Serialize
        ///@{

        DJV_MODELS_API void to_json(nlohmann::json&, const CutMarkerOptions&);
        DJV_MODELS_API void from_json(const nlohmann::json&, CutMarkerOptions&);
        DJV_MODELS_API void to_json(nlohmann::json&, const ReviewFile&);
        DJV_MODELS_API void to_json(nlohmann::json&, const ReviewCompare&);
        DJV_MODELS_API void to_json(nlohmann::json&, const ReviewView&);
        DJV_MODELS_API void to_json(nlohmann::json&, const ReviewColor&);
        DJV_MODELS_API void to_json(nlohmann::json&, const ReviewUI&);
        DJV_MODELS_API void to_json(nlohmann::json&, const ReviewStroke&);
        DJV_MODELS_API void to_json(nlohmann::json&, const ReviewAnnotation&);
        DJV_MODELS_API void to_json(nlohmann::json&, const ReviewMarker&);
        DJV_MODELS_API void to_json(nlohmann::json&, const Review&);

        DJV_MODELS_API void from_json(const nlohmann::json&, ReviewFile&);
        DJV_MODELS_API void from_json(const nlohmann::json&, ReviewCompare&);
        DJV_MODELS_API void from_json(const nlohmann::json&, ReviewView&);
        DJV_MODELS_API void from_json(const nlohmann::json&, ReviewColor&);
        DJV_MODELS_API void from_json(const nlohmann::json&, ReviewUI&);
        DJV_MODELS_API void from_json(const nlohmann::json&, ReviewStroke&);
        DJV_MODELS_API void from_json(const nlohmann::json&, ReviewAnnotation&);
        DJV_MODELS_API void from_json(const nlohmann::json&, ReviewMarker&);
        DJV_MODELS_API void from_json(const nlohmann::json&, Review&);

        ///@}

        //! \name Review files
        ///@{

        //! The review file extension (".djvr").
        DJV_MODELS_API const std::string& reviewExtension();

        //! Extract review markers from a timeline: the stack's, the
        //! tracks', and the clips', with clip markers transformed into the
        //! timeline's time. The mapping is one to one -- name, range,
        //! color, and the comment as the text -- and a marker written by
        //! DJV comes back with its identity and attribution from the
        //! marker's "djv" metadata.
        DJV_MODELS_API std::vector<ReviewMarker> reviewMarkersFromTimeline(
            const OTIO_NS::SerializableObject::Retainer<OTIO_NS::Timeline>&);

        //! Write review markers into a timeline's stack, the timeline
        //! level. The inverse of reviewMarkersFromTimeline(): the text
        //! becomes the comment, and the identity and attribution ride the
        //! marker's "djv" metadata. A marker about no frame in particular
        //! is written at the start with no duration, flagged in the
        //! metadata so a round trip restores it.
        DJV_MODELS_API void reviewMarkersToTimeline(
            const std::vector<ReviewMarker>&,
            const OTIO_NS::SerializableObject::Retainer<OTIO_NS::Timeline>&);

        //! Write review markers to an OTIO file, about what the player
        //! has open. A timeline is written as a copy of itself with the
        //! markers in it, the editorial round trip; other media as a
        //! timeline of one clip referencing it, so the file always says
        //! what the feedback is about. The player's timeline is not
        //! touched. Returns why it could not, or an empty string.
        DJV_MODELS_API std::string exportReviewMarkers(
            const std::vector<ReviewMarker>&,
            const std::shared_ptr<tl::Player>&,
            const std::filesystem::path&);

        //! The frame to go to from the current one, among the frames with
        //! a marker or a drawing (sorted, without repeats): the first after
        //! it, or the last before it, around from one end to the other so
        //! that the jump is never a dead end. None without any frames.
        DJV_MODELS_API std::optional<int> getReviewJump(
            const std::vector<int>& frames,
            int current,
            bool next);

        //! Open a review from a ".djvr" file.
        //!
        //! Throws on a file that cannot be read, and on a review written by a
        //! newer DJV, since silently dropping what the newer version wrote
        //! would corrupt it on the next save. The sections that were present
        //! but could not be read are in Review::unreadSections.
        DJV_MODELS_API Review reviewOpen(const std::string& fileName);

        //! Save a review to a ".djvr" file. Throws on a file that cannot be
        //! written. The document as written becomes Review::raw, so a
        //! following save carries forward from this one.
        DJV_MODELS_API void reviewSave(const std::string& fileName, Review&);

        //! Make an absolute path string relative to the review's directory,
        //! falling back to the absolute form when no relative path exists
        //! (e.g. a different drive on Windows).
        DJV_MODELS_API std::string reviewRelativePath(
            const std::string& path,
            const std::filesystem::path& base);

        //! Store a path with forward slashes, whatever the platform wrote.
        //!
        //! Windows accepts either separator, so this costs nothing there and
        //! keeps a document legible -- and diffable -- when it travels.
        DJV_MODELS_API std::string reviewGenericPath(const std::string& path);

        //! Resolve a stored relative/absolute path pair to a path on disk,
        //! preferring the relative form, then the absolute form, then the
        //! file's name inside an optional substitute root (used by the
        //! relocation dialog). Reports whether the target exists.
        DJV_MODELS_API std::filesystem::path resolveReviewPath(
            const std::string& relative,
            const std::string& absolute,
            const std::filesystem::path& base,
            const std::filesystem::path& substituteRoot,
            const ftk::PathOptions&,
            bool& exists);

        ///@}
    }
}
