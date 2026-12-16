// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/Models/Review.h>

#include <tlRender/Timeline/OTIOCompat.h>
#include <tlRender/Timeline/OTIOVersion.h>
#include <tlRender/Timeline/Player.h>
#include <tlRender/UI/ItemOptions.h>

#include <ftk/Core/Format.h>
#include <ftk/Core/OS.h>
#include <ftk/Core/Path.h>
#include <ftk/Core/String.h>

#include <opentimelineio/clip.h>
#include <opentimelineio/externalReference.h>
#include <opentimelineio/marker.h>
#include <opentimelineio/stack.h>
#include <opentimelineio/track.h>

#include <algorithm>
#include <atomic>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <random>
#include <sstream>
#include <stdexcept>

#if defined(__APPLE__)
#include <TargetConditionals.h>
#endif

namespace djv
{
    namespace models
    {
        namespace
        {
            nlohmann::json timeToJson(const OTIO_NS::RationalTime& value)
            {
                nlohmann::json out;
                out["value"] = value.value();
                out["rate"] = value.rate();
                return out;
            }

            OTIO_NS::RationalTime jsonToTime(const nlohmann::json& json)
            {
                return OTIO_NS::RationalTime(
                    json.at("value").get<double>(),
                    json.at("rate").get<double>());
            }

            nlohmann::json rangeToJson(const OTIO_NS::TimeRange& value)
            {
                nlohmann::json out;
                out["start"] = timeToJson(value.start_time());
                out["duration"] = timeToJson(value.duration());
                return out;
            }

            OTIO_NS::TimeRange jsonToRange(const nlohmann::json& json)
            {
                return OTIO_NS::TimeRange(
                    jsonToTime(json.at("start")),
                    jsonToTime(json.at("duration")));
            }

            //! The only coordinate space this version knows: the pixels of the
            //! source image.
            const std::string imageSpace = "image";

            //! Check a coordinate space, refusing one this version cannot place.
            //!
            //! An absent space means the image space, which was not always
            //! written. Refusing here means the caller keeps the item verbatim
            //! instead of drawing it in the wrong coordinates.
            void requireSpace(const nlohmann::json& json, const std::string& key)
            {
                const auto i = json.find(key);
                if (i == json.end())
                {
                    return;
                }
                if (!i->is_string() || i->get<std::string>() != imageSpace)
                {
                    throw std::runtime_error("unknown " + key + ": " + i->dump());
                }
            }

            //! Read one top-level section, containing a failure to that section.
            //!
            //! The color, compare and interface sections delegate to serializers
            //! that require every key they know, so a key added upstream makes
            //! the whole section throw. Letting that reach the caller would cost
            //! the reader the entire document.
            template<typename T>
            void readSection(
                const nlohmann::json& json,
                const std::string& key,
                T& out,
                Review& review)
            {
                const auto i = json.find(key);
                if (i == json.end())
                {
                    return;
                }
                try
                {
                    i->get_to(out);
                }
                catch (const std::exception&)
                {
                    // A partial read leaves the section half-written.
                    out = T();
                    review.unreadSections.push_back(key);
                }
            }

            //! Read a list section, containing a failure to the offending item.
            //!
            //! Unlike the sections above, these lists are edited during the
            //! session, so they must be written back. An item that cannot be
            //! read is kept verbatim and re-emitted on save rather than dropped:
            //! it belongs to whoever wrote it.
            template<typename T>
            void readList(
                const nlohmann::json& json,
                const std::string& key,
                std::vector<T>& out,
                Review& review)
            {
                const auto i = json.find(key);
                if (i == json.end())
                {
                    return;
                }
                if (!i->is_array())
                {
                    review.unreadSections.push_back(key);
                    return;
                }
                out.clear();
                for (const auto& item : *i)
                {
                    try
                    {
                        out.push_back(item.get<T>());
                    }
                    catch (const std::exception&)
                    {
                        review.unreadItems[key].push_back(item);
                    }
                }
            }
        }

        bool sameTime(
            const std::optional<OTIO_NS::RationalTime>& a,
            const std::optional<OTIO_NS::RationalTime>& b)
        {
            if (a.has_value() != b.has_value())
            {
                return false;
            }
            return !a.has_value() || a->strictly_equal(*b);
        }

        bool sameRange(
            const std::optional<OTIO_NS::TimeRange>& a,
            const std::optional<OTIO_NS::TimeRange>& b)
        {
            if (a.has_value() != b.has_value())
            {
                return false;
            }
            return !a.has_value() || tl::compareExact(*a, *b);
        }

        std::string generateId()
        {
            // 64 random bits plus a monotonic counter: random enough to keep two
            // separately-authored reviews from colliding, and the counter
            // guarantees uniqueness within a single session even if the engine is
            // re-seeded to the same value. Not a formal UUID, which is not needed.
            static std::mt19937_64 engine(std::random_device{}());
            static std::atomic<uint64_t> counter{ 0 };
            const uint64_t r = engine();
            const uint64_t c = counter.fetch_add(1);
            std::stringstream ss;
            ss << std::hex << std::setw(16) << std::setfill('0') << r
               << std::setw(8) << std::setfill('0') << static_cast<uint32_t>(c);
            return ss.str();
        }

        FTK_ENUM_IMPL(
            ReviewTimes,
            "timeline",
            "media");

        bool reviewVersionSupported(int version)
        {
            return version <= reviewVersion;
        }

        int reviewVersionFor(const Review& review)
        {
            // Version 2 is strokes that are shapes or text; a version 1 reader
            // would draw those as ink between their points.
            int out = 1;
            for (const auto& annotation : review.annotations)
            {
                for (const auto& stroke : annotation.strokes)
                {
                    if (stroke.kind != ReviewStrokeKind::Freehand)
                    {
                        out = std::max(out, 2);
                    }
                }
            }
            // Version 3 is markers and drawings at their frames' own times
            // where those are not the timeline's; a version 2 reader would
            // take them for the timeline's, and put them on other frames.
            // Where the two are the same the document reads the same as it
            // always did.
            if (ReviewTimes::Media == review.times && review.timesMapped)
            {
                const bool timed =
                    std::any_of(
                        review.annotations.begin(),
                        review.annotations.end(),
                        [](const ReviewAnnotation& value)
                        {
                            return value.time.has_value();
                        }) ||
                    std::any_of(
                        review.markers.begin(),
                        review.markers.end(),
                        [](const ReviewMarker& value)
                        {
                            return value.range.has_value();
                        });
                if (timed)
                {
                    out = std::max(out, 3);
                }
            }
            return out;
        }

        namespace
        {
            std::string author;
        }

        std::string reviewAuthor()
        {
            std::string out = author;
#if !(defined(__APPLE__) && TARGET_OS_IPHONE)
            // The iPad's user is the same for everyone ("mobile"): no
            // name rather than that one.
            if (out.empty())
            {
#if defined(_WIN32)
                ftk::getEnv("USERNAME", out);
#else
                ftk::getEnv("USER", out);
#endif
            }
#endif
            return out;
        }

        void setReviewAuthor(const std::string& value)
        {
            author = value;
        }

        std::string timestamp()
        {
            const std::time_t t = std::time(nullptr);
            std::tm tm {};
#if defined(_WIN32)
            gmtime_s(&tm, &t);
#else
            gmtime_r(&t, &tm);
#endif
            char buf[32] = {};
            std::strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%SZ", &tm);
            return std::string(buf);
        }

        void to_json(nlohmann::json& json, const ReviewFile& in)
        {
            json = nlohmann::json::object();
            json["id"] = in.id;
            json["path"] = in.path;
            if (!in.pathAbsolute.empty())
            {
                json["pathAbsolute"] = in.pathAbsolute;
            }
            if (!in.audioPath.empty())
            {
                json["audioPath"] = in.audioPath;
            }
            if (!in.audioPathAbsolute.empty())
            {
                json["audioPathAbsolute"] = in.audioPathAbsolute;
            }
            json["videoLayer"] = in.videoLayer;
            if (!in.mediaReferenceKey.empty())
            {
                json["mediaReferenceKey"] = in.mediaReferenceKey;
            }
            if (in.speed >= 0.0)
            {
                json["speed"] = in.speed;
            }
            if (in.currentTime.has_value())
            {
                json["currentTime"] = timeToJson(in.currentTime.value());
            }
            if (in.inOutRange.has_value())
            {
                json["inOutRange"] = rangeToJson(in.inOutRange.value());
            }
        }

        void from_json(const nlohmann::json& json, ReviewFile& out)
        {
            if (json.contains("id")) json.at("id").get_to(out.id);
            if (json.contains("path")) json.at("path").get_to(out.path);
            if (json.contains("pathAbsolute")) json.at("pathAbsolute").get_to(out.pathAbsolute);
            if (json.contains("audioPath")) json.at("audioPath").get_to(out.audioPath);
            if (json.contains("audioPathAbsolute")) json.at("audioPathAbsolute").get_to(out.audioPathAbsolute);
            if (json.contains("videoLayer")) json.at("videoLayer").get_to(out.videoLayer);
            if (json.contains("mediaReferenceKey")) json.at("mediaReferenceKey").get_to(out.mediaReferenceKey);
            if (json.contains("speed")) json.at("speed").get_to(out.speed);
            if (json.contains("currentTime")) out.currentTime = jsonToTime(json.at("currentTime"));
            if (json.contains("inOutRange")) out.inOutRange = jsonToRange(json.at("inOutRange"));
        }

        void to_json(nlohmann::json& json, const ReviewCompare& in)
        {
            json = nlohmann::json::object();
            json["aId"] = in.aId;
            json["bIds"] = in.bIds;
            json["options"] = in.options;
            json["time"] = to_string(in.time);
        }

        void from_json(const nlohmann::json& json, ReviewCompare& out)
        {
            if (json.contains("aId")) json.at("aId").get_to(out.aId);
            if (json.contains("bIds")) json.at("bIds").get_to(out.bIds);
            if (json.contains("options")) json.at("options").get_to(out.options);
            if (json.contains("time"))
            {
                std::string s;
                json.at("time").get_to(s);
                from_string(s, out.time);
            }
        }

        void to_json(nlohmann::json& json, const ReviewView& in)
        {
            json = nlohmann::json::object();
            json["frameView"] = in.frameView;
            json["pos"] = in.pos;
            json["zoom"] = in.zoom;
        }

        void from_json(const nlohmann::json& json, ReviewView& out)
        {
            if (json.contains("frameView")) json.at("frameView").get_to(out.frameView);
            if (json.contains("pos")) json.at("pos").get_to(out.pos);
            if (json.contains("zoom")) json.at("zoom").get_to(out.zoom);
        }

        void to_json(nlohmann::json& json, const ReviewColor& in)
        {
            json = nlohmann::json::object();
            json["ocio"] = in.ocio;
            json["lut"] = in.lut;
            json["display"] = in.display;
            json["background"] = in.background;
            json["foreground"] = in.foreground;
            json["aspectRatio"] = in.aspectRatio;
            json["hud"] = in.hud;
        }

        void from_json(const nlohmann::json& json, ReviewColor& out)
        {
            if (json.contains("ocio")) json.at("ocio").get_to(out.ocio);
            if (json.contains("lut")) json.at("lut").get_to(out.lut);
            if (json.contains("display")) json.at("display").get_to(out.display);
            if (json.contains("background")) json.at("background").get_to(out.background);
            if (json.contains("foreground")) json.at("foreground").get_to(out.foreground);
            if (json.contains("aspectRatio")) json.at("aspectRatio").get_to(out.aspectRatio);
            if (json.contains("hud")) json.at("hud").get_to(out.hud);
        }

        void to_json(nlohmann::json& json, const ReviewUI& in)
        {
            json = nlohmann::json::object();
            json["openTools"] = in.openTools;
        }

        void from_json(const nlohmann::json& json, ReviewUI& out)
        {
            if (json.contains("openTools")) json.at("openTools").get_to(out.openTools);
        }

        FTK_ENUM_IMPL(
            ReviewStrokeKind,
            "Freehand",
            "Line",
            "Arrow",
            "Rectangle",
            "Ellipse",
            "Text");

        bool ReviewAnnotation::operator == (const ReviewAnnotation& other) const
        {
            return
                id == other.id &&
                sourceId == other.sourceId &&
                sameTime(time, other.time) &&
                author == other.author &&
                created == other.created &&
                strokes == other.strokes;
        }

        bool ReviewAnnotation::operator != (const ReviewAnnotation& other) const
        {
            return !(*this == other);
        }

        void to_json(nlohmann::json& json, const ReviewStroke& in)
        {
            json = nlohmann::json::object();
            // Freehand ink is written as it always was, with no kind, so a
            // document of nothing else is the same document version 1
            // readers know.
            if (in.kind != ReviewStrokeKind::Freehand)
            {
                json["kind"] = to_string(in.kind);
            }
            if (ReviewStrokeKind::Text == in.kind)
            {
                json["text"] = in.text;
                json["textSize"] = in.textSize;
                if (in.textBackground)
                {
                    json["textBackground"] = true;
                }
            }
            json["color"] = in.color;
            json["width"] = in.width;
            json["widthSpace"] = "image";
            // Flat [x, y, x, y, ...] keeps long strokes compact and readable.
            nlohmann::json points = nlohmann::json::array();
            for (const auto& point : in.points)
            {
                points.push_back(point.x);
                points.push_back(point.y);
            }
            json["points"] = points;
            if (!in.pressures.empty())
            {
                json["pressures"] = in.pressures;
            }
        }

        void from_json(const nlohmann::json& json, ReviewStroke& out)
        {
            requireSpace(json, "widthSpace");
            // A kind this version does not know is refused like a space it
            // does not know: the annotation is kept verbatim, not drawn wrong.
            out.kind = ReviewStrokeKind::Freehand;
            if (json.contains("kind"))
            {
                const std::string kind = json.at("kind").get<std::string>();
                if (!from_string(kind, out.kind))
                {
                    throw std::runtime_error("unknown kind: " + kind);
                }
            }
            out.text.clear();
            if (json.contains("text")) json.at("text").get_to(out.text);
            if (json.contains("textSize")) json.at("textSize").get_to(out.textSize);
            out.textBackground = false;
            if (json.contains("textBackground")) json.at("textBackground").get_to(out.textBackground);
            if (json.contains("color")) json.at("color").get_to(out.color);
            if (json.contains("width")) json.at("width").get_to(out.width);
            out.pressures.clear();
            if (json.contains("pressures"))
            {
                json.at("pressures").get_to(out.pressures);
            }
            out.points.clear();
            if (json.contains("points"))
            {
                const auto& points = json.at("points");
                for (size_t i = 0; i + 1 < points.size(); i += 2)
                {
                    out.points.push_back(ftk::V2F(
                        points[i].get<float>(),
                        points[i + 1].get<float>()));
                }
            }
        }

        void to_json(nlohmann::json& json, const ReviewAnnotation& in)
        {
            json = nlohmann::json::object();
            json["id"] = in.id;
            json["sourceId"] = in.sourceId;
            json["space"] = imageSpace;
            if (in.time.has_value())
            {
                json["time"] = timeToJson(in.time.value());
            }
            if (!in.author.empty())
            {
                json["author"] = in.author;
            }
            if (!in.created.empty())
            {
                json["created"] = in.created;
            }
            json["strokes"] = in.strokes;
        }

        void from_json(const nlohmann::json& json, ReviewAnnotation& out)
        {
            requireSpace(json, "space");
            if (json.contains("id")) json.at("id").get_to(out.id);
            if (json.contains("sourceId")) json.at("sourceId").get_to(out.sourceId);
            if (json.contains("time")) out.time = jsonToTime(json.at("time"));
            if (json.contains("author")) json.at("author").get_to(out.author);
            if (json.contains("created")) json.at("created").get_to(out.created);
            if (json.contains("strokes")) json.at("strokes").get_to(out.strokes);
        }

        const ftk::Color4F& reviewMarkerColor()
        {
            // Green: the traditional marker color, and distinct from the
            // drawing default so feedback and strokes read apart.
            static const ftk::Color4F out(0.F, .6F, 0.F, 1.F);
            return out;
        }

        const ftk::Color4F& cutMarkerColor()
        {
            // Sky blue, from the color blind safe set the style's colors
            // come from.
            static const ftk::Color4F out(.337F, .706F, .914F, 1.F);
            return out;
        }

        void to_json(nlohmann::json& json, const CutMarkerOptions& value)
        {
            json["Name"] = value.name;
            json["Color"] = value.color;
        }

        void from_json(const nlohmann::json& json, CutMarkerOptions& value)
        {
            value.name = json.value("Name", std::string());
            if (json.contains("Color"))
            {
                json.at("Color").get_to(value.color);
            }
        }

        bool ReviewMarker::operator == (const ReviewMarker& other) const
        {
            return
                id == other.id &&
                sourceId == other.sourceId &&
                name == other.name &&
                sameRange(range, other.range) &&
                color == other.color &&
                text == other.text &&
                author == other.author &&
                created == other.created;
        }

        bool ReviewMarker::operator != (const ReviewMarker& other) const
        {
            return !(*this == other);
        }

        void to_json(nlohmann::json& json, const ReviewMarker& in)
        {
            json = nlohmann::json::object();
            json["id"] = in.id;
            if (!in.sourceId.empty())
            {
                json["sourceId"] = in.sourceId;
            }
            if (!in.name.empty())
            {
                json["name"] = in.name;
            }
            if (in.range.has_value())
            {
                json["range"] = rangeToJson(in.range.value());
            }
            json["color"] = in.color;
            if (!in.text.empty())
            {
                json["text"] = in.text;
            }
            if (!in.author.empty())
            {
                json["author"] = in.author;
            }
            if (!in.created.empty())
            {
                json["created"] = in.created;
            }
        }

        void from_json(const nlohmann::json& json, ReviewMarker& out)
        {
            if (json.contains("id")) json.at("id").get_to(out.id);
            if (json.contains("sourceId")) json.at("sourceId").get_to(out.sourceId);
            if (json.contains("name")) json.at("name").get_to(out.name);
            if (json.contains("range")) out.range = jsonToRange(json.at("range"));
            if (json.contains("color")) json.at("color").get_to(out.color);
            if (json.contains("text")) json.at("text").get_to(out.text);
            if (json.contains("author")) json.at("author").get_to(out.author);
            if (json.contains("created")) json.at("created").get_to(out.created);
        }

        void to_json(nlohmann::json& json, const Review& in)
        {
            // Start from the loaded document so unknown sections survive a
            // load/save round-trip untouched.
            json = in.raw.is_object() ? in.raw : nlohmann::json::object();

            // A section that could not be read is left exactly as it was found.
            // Overwriting it with the defaults the application fell back to
            // would destroy state this version merely failed to understand.
            const auto& unread = in.unreadSections;
            auto write = [&json, &unread](
                const std::string& key, nlohmann::json value)
            {
                if (std::find(unread.begin(), unread.end(), key) == unread.end())
                {
                    json[key] = std::move(value);
                }
            };

            // A list is written even when some of its items were not read: it is
            // edited during the session, so a new marker has to reach the file.
            // Those items are appended back, after the ones this version
            // understands.
            auto writeList = [&in, &write](
                const std::string& key, nlohmann::json value)
            {
                if (in.unreadItems.is_object() && in.unreadItems.contains(key))
                {
                    for (const auto& item : in.unreadItems.at(key))
                    {
                        value.push_back(item);
                    }
                }
                write(key, std::move(value));
            };

            json["djvReview"] = reviewVersionFor(in);
            json["app"] = in.app;
            json["created"] = in.created;
            json["times"] = to_string(in.times);
            writeList("files", in.files);
            write("compare", in.compare);
            write("view", in.view);
            write("color", in.color);
            write("ui", in.ui);
            writeList("annotations", in.annotations);
            writeList("markers", in.markers);
            // The development-era sections were lifted into the markers on
            // load; left in the raw copy they would come back as duplicates
            // the next time the document is read.
            json.erase("notes");
            json.erase("ranges");
        }

        void from_json(const nlohmann::json& json, Review& out)
        {
            out.raw = json;

            // The version first: a caller that finds one it does not know must
            // refuse the document before trusting anything below. See
            // docs/review-format.md.
            if (json.contains("djvReview")) json.at("djvReview").get_to(out.version);
            if (json.contains("app")) json.at("app").get_to(out.app);
            if (json.contains("created")) json.at("created").get_to(out.created);
            // A document that does not say is from before there was a
            // choice: the timeline's times.
            out.times = ReviewTimes::Timeline;
            if (json.contains("times") && json.at("times").is_string())
            {
                from_string(json.at("times").get<std::string>(), out.times);
            }
            out.timesMapped = ReviewTimes::Media == out.times && out.version >= 3;

            // Every section below is read on its own. The annotations and the
            // markers are the part of a review that exists nowhere else, and one
            // stale section elsewhere must not be allowed to cost them.
            readList(json, "files", out.files, out);
            readSection(json, "compare", out.compare, out);
            readSection(json, "view", out.view, out);
            readSection(json, "color", out.color, out);
            readSection(json, "ui", out.ui, out);
            readList(json, "annotations", out.annotations, out);
            readList(json, "markers", out.markers, out);

            // Courtesy read of the development-era shape: the "notes" and
            // "ranges" sections written between August 2026 and the marker
            // unification lift into markers on load, for one development
            // cycle. Format version 1 never shipped with them.
            if (json.contains("notes") && json.at("notes").is_array())
            {
                for (const auto& item : json.at("notes"))
                {
                    try
                    {
                        ReviewMarker marker;
                        if (item.contains("id")) item.at("id").get_to(marker.id);
                        if (item.contains("time"))
                        {
                            const OTIO_NS::RationalTime time =
                                jsonToTime(item.at("time"));
                            marker.range = OTIO_NS::TimeRange(
                                time,
                                OTIO_NS::RationalTime(1.0, time.rate()));
                        }
                        if (item.contains("created")) item.at("created").get_to(marker.created);
                        if (item.contains("author")) item.at("author").get_to(marker.author);
                        if (item.contains("text")) item.at("text").get_to(marker.text);
                        out.markers.push_back(marker);
                    }
                    catch (const std::exception&)
                    {}
                }
            }
            if (json.contains("ranges") && json.at("ranges").is_array())
            {
                for (const auto& item : json.at("ranges"))
                {
                    try
                    {
                        ReviewMarker marker;
                        if (item.contains("id")) item.at("id").get_to(marker.id);
                        if (item.contains("name")) item.at("name").get_to(marker.name);
                        if (item.contains("range")) marker.range = jsonToRange(item.at("range"));
                        out.markers.push_back(marker);
                    }
                    catch (const std::exception&)
                    {}
                }
            }
        }

        const std::string& reviewExtension()
        {
            static const std::string out = ".djvr";
            return out;
        }

        namespace
        {
#if TLRENDER_OTIO_MARKER_COLOR
            ftk::Color4F fromOTIOColor(const std::optional<OTIO_NS::Color>& value)
            {
                // OTIO gives markers green by default, the same default the
                // review markers use.
                return value.has_value() ?
                    ftk::Color4F(
                        static_cast<float>(value->r()),
                        static_cast<float>(value->g()),
                        static_cast<float>(value->b()),
                        static_cast<float>(value->a())) :
                    reviewMarkerColor();
            }
#else // TLRENDER_OTIO_MARKER_COLOR
            ftk::Color4F fromOTIOColor(const std::string& value)
            {
                // Older OpenTimelineIO names a marker's color; the timeline
                // widget knows the names.
                return tl::ui::getMarkerColor(value);
            }
#endif // TLRENDER_OTIO_MARKER_COLOR

            std::string getMeta(
                const OTIO_NS::AnyDictionary& dict,
                const std::string& key)
            {
                std::string out;
                const auto i = dict.find(key);
                if (i != dict.end() && i->second.type() == typeid(std::string))
                {
                    out = std::any_cast<std::string>(i->second);
                }
                return out;
            }

            void markerFromOTIO(
                const OTIO_NS::SerializableObject::Retainer<OTIO_NS::Marker>& marker,
                const std::optional<OTIO_NS::TimeRange>& range,
                std::vector<ReviewMarker>& out)
            {
                ReviewMarker m;
                m.name = marker->name();
                m.range = range;
#if TLRENDER_OTIO_MARKER_COLOR
                m.color = fromOTIOColor(tl::getOTIOMarkerColor(marker.value));
#else // TLRENDER_OTIO_MARKER_COLOR
                m.color = fromOTIOColor(marker->color());
#endif // TLRENDER_OTIO_MARKER_COLOR
                m.text = marker->comment();
                // A marker DJV wrote comes back with its identity and
                // attribution; a foreign marker gets a fresh identity and
                // no false attribution.
                const auto& metadata = marker->metadata();
                const auto i = metadata.find("djv");
                if (i != metadata.end() &&
                    i->second.type() == typeid(OTIO_NS::AnyDictionary))
                {
                    const auto djv =
                        std::any_cast<OTIO_NS::AnyDictionary>(i->second);
                    m.id = getMeta(djv, "id");
                    m.author = getMeta(djv, "author");
                    m.created = getMeta(djv, "created");
                    if (m.text.empty())
                    {
                        m.text = getMeta(djv, "text");
                    }
                    const auto j = djv.find("rangeless");
                    if (j != djv.end() &&
                        j->second.type() == typeid(bool) &&
                        std::any_cast<bool>(j->second))
                    {
                        m.range.reset();
                    }
                }
                if (m.id.empty())
                {
                    m.id = generateId();
                }
                out.push_back(m);
            }
        }

        std::vector<ReviewMarker> reviewMarkersFromTimeline(
            const OTIO_NS::SerializableObject::Retainer<OTIO_NS::Timeline>& timeline)
        {
            std::vector<ReviewMarker> out;
            const auto stack = timeline->tracks();
            for (const auto& marker : stack->markers())
            {
                markerFromOTIO(marker, marker->marked_range(), out);
            }
            for (const auto& child : stack->children())
            {
                auto track = OTIO_NS::dynamic_retainer_cast<OTIO_NS::Track>(child);
                if (!track)
                {
                    continue;
                }
                for (const auto& marker : track->markers())
                {
                    markerFromOTIO(marker, marker->marked_range(), out);
                }
                for (const auto& item : track->children())
                {
                    auto clip = OTIO_NS::dynamic_retainer_cast<OTIO_NS::Item>(item);
                    if (!clip)
                    {
                        continue;
                    }
                    for (const auto& marker : clip->markers())
                    {
                        // Clip markers are in the clip's own time; the
                        // review's clock is the timeline's.
                        OTIO_NS::ErrorStatus errorStatus;
                        const OTIO_NS::TimeRange transformed =
                            clip->transformed_time_range(
                                marker->marked_range(),
                                stack,
                                &errorStatus);
                        if (!OTIO_NS::is_error(errorStatus))
                        {
                            markerFromOTIO(marker, transformed, out);
                        }
                    }
                }
            }
            return out;
        }

        void reviewMarkersToTimeline(
            const std::vector<ReviewMarker>& markers,
            const OTIO_NS::SerializableObject::Retainer<OTIO_NS::Timeline>& timeline)
        {
            const auto stack = timeline->tracks();
            const double rate = timeline->duration().rate();
            for (const auto& marker : markers)
            {
                OTIO_NS::AnyDictionary djv;
                djv["id"] = marker.id;
                if (!marker.author.empty())
                {
                    djv["author"] = marker.author;
                }
                if (!marker.created.empty())
                {
                    djv["created"] = marker.created;
                }
                if (!marker.range.has_value())
                {
                    djv["rangeless"] = true;
                }
                OTIO_NS::AnyDictionary metadata;
                metadata["djv"] = djv;
                auto otioMarker =
                    OTIO_NS::SerializableObject::Retainer<OTIO_NS::Marker>(
                        new OTIO_NS::Marker(
                            marker.name,
                            marker.range.has_value() ?
                                *marker.range :
                                OTIO_NS::TimeRange(
                                    OTIO_NS::RationalTime(0.0, rate),
                                    OTIO_NS::RationalTime(0.0, rate)),
#if TLRENDER_OTIO_MARKER_COLOR
                            OTIO_NS::Color(
                                marker.color.r,
                                marker.color.g,
                                marker.color.b,
                                marker.color.a),
#else // TLRENDER_OTIO_MARKER_COLOR
                            // Older OpenTimelineIO names a marker's color;
                            // the default name is the closest thing to
                            // leaving it unsaid.
                            OTIO_NS::Marker::Color::green,
#endif // TLRENDER_OTIO_MARKER_COLOR
                            metadata,
                            marker.text));
                stack->markers().push_back(otioMarker);
            }
        }

        std::string exportReviewMarkers(
            const std::vector<ReviewMarker>& markers,
            const std::shared_ptr<tl::Player>& player,
            const std::filesystem::path& path)
        {
            if (!player)
            {
                return "Nothing is open";
            }
            OTIO_NS::ErrorStatus errorStatus;
            OTIO_NS::SerializableObject::Retainer<OTIO_NS::Timeline> timeline;
            const ftk::Path& aPath = player->getPath();
            const std::string ext = ftk::toLower(aPath.getExt());
            if (".otio" == ext || ".otioz" == ext)
            {
                timeline = dynamic_cast<OTIO_NS::Timeline*>(
                    player->getTimeline()->getOTIOTimeline()->clone(&errorStatus));
            }
            else
            {
                const OTIO_NS::TimeRange timeRange = player->getTimeRange();
                auto clip = new OTIO_NS::Clip(
                    aPath.getFileName(),
                    new OTIO_NS::ExternalReference(aPath.getFileName(true)),
                    timeRange);
                auto track = new OTIO_NS::Track(
                    "Video",
                    std::nullopt,
                    OTIO_NS::Track::Kind::video);
                track->append_child(clip, &errorStatus);
                timeline = new OTIO_NS::Timeline;
                timeline->tracks()->append_child(track, &errorStatus);
            }
            if (!timeline || OTIO_NS::is_error(errorStatus))
            {
                return errorStatus.details;
            }
            reviewMarkersToTimeline(markers, timeline);
            if (!tl::toOTIOJSONFile(timeline.value, ftk::fromFileSystem(path), &errorStatus))
            {
                return errorStatus.details;
            }
            return std::string();
        }

        Review reviewOpen(const std::string& fileName)
        {
            std::ifstream f(ftk::toFileSystem(fileName));
            if (!f.is_open())
            {
                throw std::runtime_error(ftk::Format(
                    "Cannot open review: {0}").arg(fileName));
            }
            Review out;
            try
            {
                nlohmann::json json;
                f >> json;
                out = json.get<Review>();
            }
            catch (const std::exception& e)
            {
                throw std::runtime_error(ftk::Format(
                    "Cannot read review \"{0}\": {1}").
                    arg(fileName).arg(e.what()));
            }
            if (!reviewVersionSupported(out.version))
            {
                throw std::runtime_error(ftk::Format(
                    "Cannot read review \"{0}\": it is format version {1}, "
                    "and this build of DJV reads up to version {2}. Open it "
                    "with a newer DJV.").
                    arg(fileName).
                    arg(out.version).
                    arg(reviewVersion));
            }
            return out;
        }

        void reviewSave(const std::string& fileName, Review& review)
        {
            nlohmann::json json = review;
            std::ofstream f(ftk::toFileSystem(fileName));
            if (!f.is_open())
            {
                throw std::runtime_error(ftk::Format(
                    "Cannot save review: {0}").arg(fileName));
            }
            f << std::setw(4) << json << std::endl;
            review.raw = json;
        }

        std::string reviewRelativePath(
            const std::string& path,
            const std::filesystem::path& base)
        {
            if (path.empty() || base.empty())
            {
                return path;
            }
            std::error_code ec;
            const std::filesystem::path rel = std::filesystem::relative(
                ftk::toFileSystem(path), base, ec);
            if (ec || rel.empty())
            {
                return path;
            }
            return ftk::fromFileSystemGeneric(rel);
        }

        std::string reviewGenericPath(const std::string& path)
        {
            if (path.empty())
            {
                return path;
            }
            return ftk::fromFileSystemGeneric(ftk::toFileSystem(path));
        }

        namespace
        {
            //! Does the file exist on disk? A single file is checked exactly; an
            //! image sequence -- whose padded/pattern path is not a literal file
            //! -- is considered present when its directory holds a matching frame.
            bool reviewFilePresent(
                const std::filesystem::path& p,
                const ftk::PathOptions& pathOptions)
            {
                std::error_code ec;
                if (std::filesystem::exists(p, ec))
                {
                    return true;
                }
                const ftk::Path ftkPath(ftk::fromFileSystem(p), pathOptions);
                if (ftkPath.getNum().empty())
                {
                    // Single file: genuinely missing.
                    return false;
                }
                const std::filesystem::path dir = ftk::toFileSystem(ftkPath.getDir());
                if (!std::filesystem::exists(dir, ec))
                {
                    return false;
                }
                const std::string base = ftkPath.getBase();
                const std::string ext = ftkPath.getExt();
                for (const auto& entry : std::filesystem::directory_iterator(dir, ec))
                {
                    const std::string name = ftk::fromFileSystem(entry.path().filename());
                    if (name.size() >= base.size() + ext.size() &&
                        0 == name.compare(0, base.size(), base) &&
                        0 == name.compare(name.size() - ext.size(), ext.size(), ext))
                    {
                        return true;
                    }
                }
                return false;
            }
        }

        std::filesystem::path resolveReviewPath(
            const std::string& relative,
            const std::string& absolute,
            const std::filesystem::path& base,
            const std::filesystem::path& substituteRoot,
            const ftk::PathOptions& pathOptions,
            bool& exists)
        {
            if (!relative.empty())
            {
                const std::filesystem::path rel =
                    (base / ftk::toFileSystem(relative)).lexically_normal();
                if (reviewFilePresent(rel, pathOptions))
                {
                    exists = true;
                    return rel;
                }
            }
            if (!absolute.empty())
            {
                const std::filesystem::path abs =
                    ftk::toFileSystem(absolute);
                if (reviewFilePresent(abs, pathOptions))
                {
                    exists = true;
                    return abs;
                }
            }
            if (!substituteRoot.empty())
            {
                std::filesystem::path fileName;
                if (!relative.empty())
                {
                    fileName = ftk::toFileSystem(relative).filename();
                }
                else if (!absolute.empty())
                {
                    fileName = ftk::toFileSystem(absolute).filename();
                }
                if (!fileName.empty())
                {
                    const std::filesystem::path candidate = substituteRoot / fileName;
                    if (reviewFilePresent(candidate, pathOptions))
                    {
                        exists = true;
                        return candidate;
                    }
                }
            }
            exists = false;
            if (!relative.empty())
            {
                return (base / ftk::toFileSystem(relative)).lexically_normal();
            }
            return ftk::toFileSystem(absolute);
        }

        std::optional<int> getReviewJump(
            const std::vector<int>& frames,
            int current,
            bool next)
        {
            std::optional<int> out;
            if (!frames.empty())
            {
                if (next)
                {
                    const auto i = std::upper_bound(frames.begin(), frames.end(), current);
                    out = i != frames.end() ? *i : frames.front();
                }
                else
                {
                    const auto i = std::lower_bound(frames.begin(), frames.end(), current);
                    out = i != frames.begin() ? *(i - 1) : frames.back();
                }
            }
            return out;
        }
    }
}
