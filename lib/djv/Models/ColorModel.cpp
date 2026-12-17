// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/Models/ColorModel.h>
#include <djv/Models/SettingsKeys.h>

#include <ftk/UI/Settings.h>
#include <ftk/Core/Context.h>
#include <ftk/Core/Format.h>
#include <ftk/Core/LogSystem.h>
#include <ftk/Core/Path.h>
#include <ftk/Core/String.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <set>
#include <sstream>

#if defined(TLRENDER_OCIO)
#include <OpenColorIO/OpenColorIO.h>
#endif // TLRENDER_OCIO

#if defined(TLRENDER_OCIO)
namespace OCIO = OCIO_NAMESPACE;
#endif // TLRENDER_OCIO

namespace djv
{
    namespace models
    {
        namespace
        {
#if defined(TLRENDER_OCIO)
            // The configuration the options name, or nothing when it cannot
            // be read; the caller says what a failure means.
            OCIO::ConstConfigRcPtr readOCIOConfig(const tl::OCIOOptions& options)
            {
                OCIO::ConstConfigRcPtr out;
                switch (options.config)
                {
                case tl::OCIOConfig::BuiltIn:
                    out = OCIO::Config::CreateFromFile(tl::getBuiltInOCIOConfig().c_str());
                    break;
                case tl::OCIOConfig::EnvVar:
                    // Without the variable there is no configuration to
                    // read; OpenColorIO would answer with one that manages
                    // nothing. See the warning below.
                    if (tl::hasOCIOEnvVar())
                    {
                        out = OCIO::Config::CreateFromEnv();
                    }
                    break;
                case tl::OCIOConfig::File:
                    if (!options.fileName.empty())
                    {
                        out = OCIO::Config::CreateFromFile(options.fileName.c_str());
                    }
                    break;
                default: break;
                }
                return out;
            }
#endif // TLRENDER_OCIO

            // The display and view the configuration leads with, which is
            // what it is showing when nothing else says. Only filled in when
            // there is nothing there: an empty display is "None" in the color
            // tool, and that is the user's to choose.
            void defaultDisplayView(tl::OCIOOptions& options)
            {
#if defined(TLRENDER_OCIO)
                if (!options.display.empty() || !options.view.empty())
                {
                    return;
                }
                try
                {
                    if (auto config = readOCIOConfig(options))
                    {
                        const char* display = config->getDefaultDisplay();
                        if (display && display[0])
                        {
                            options.display = display;
                            const char* view = config->getDefaultView(display);
                            options.view = view ? view : std::string();
                        }
                    }
                }
                catch (const std::exception&)
                {
                    // Said where the configuration is read for rendering;
                    // here it only means there are no defaults to take.
                }
#endif // TLRENDER_OCIO
            }
        }

        std::vector<std::string> getLUTFiles(const std::string& fileName)
        {
            std::vector<std::string> out;
            std::set<std::string> exts;
            for (const auto& ext : tl::getLUTFormatExts())
            {
                const std::string s = ftk::toLower(ext);
                exts.insert(!s.empty() && '.' == s[0] ? s : "." + s);
            }
            // The files are listed beside the name given, so that the paths
            // are written the way it is.
            const std::filesystem::path path = ftk::toFileSystem(fileName);
            const std::string prefix = fileName.substr(
                0,
                fileName.size() - ftk::fromFileSystem(path.filename()).size());
            std::error_code ec;
            for (std::filesystem::directory_iterator
                i(path.has_parent_path() ? path.parent_path() : std::filesystem::path("."), ec), end;
                !ec && i != end;
                i.increment(ec))
            {
                const auto name = i->path().filename();
                if (exts.find(ftk::toLower(ftk::fromFileSystem(name.extension()))) != exts.end())
                {
                    out.push_back(prefix + ftk::fromFileSystem(name));
                }
            }
            if (std::find(out.begin(), out.end(), fileName) == out.end())
            {
                out.push_back(fileName);
            }
            std::sort(
                out.begin(),
                out.end(),
                [](const std::string& a, const std::string& b)
                {
                    const std::string a2 = ftk::toLower(a);
                    const std::string b2 = ftk::toLower(b);
                    return a2 != b2 ? a2 < b2 : a < b;
                });
            return out;
        }

        struct ColorModel::Private
        {
            std::weak_ptr<ftk::LogSystem> logSystem;
            std::shared_ptr<ftk::Settings> settings;
            std::shared_ptr<ftk::Observable<tl::OCIOOptions> > ocioOptions;
            std::shared_ptr<ftk::Observable<tl::OCIOOptions> > resolvedOCIOOptions;
            std::shared_ptr<ftk::Observable<std::string> > resolvedInput;
            std::shared_ptr<ftk::Observable<std::string> > resolvedInputAlways;
            std::string resolvedInputAlwaysLabel;
            std::shared_ptr<ftk::Observable<tl::LUTOptions> > lutOptions;
            std::shared_ptr<ftk::Observable<std::map<std::string, std::string> > > extColorSpaces;
            std::vector<std::pair<std::string, ftk::ImageTags> > activeFiles;
            std::shared_ptr<ftk::Observable<std::vector<std::string> > > resolvedInputs;
            // Set beside the resolved options: the input color space and
            // where it came from, for display.
            std::string resolvedInputLabel;
            // What the log was last told for each path, so that a
            // resolution is logged when it is made or changes and not on
            // every draw that asks.
            mutable std::map<std::string, std::string> loggedInputs;
#if defined(TLRENDER_OCIO)
            OCIO_NAMESPACE::ConstConfigRcPtr ocioConfig;
#endif // TLRENDER_OCIO
        };

        void ColorModel::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<ftk::Settings>& settings)
        {
            FTK_P();

            p.logSystem = context->getLogSystem();
            p.settings = settings;

            tl::OCIOOptions ocioOptions;
            if (p.settings->contains(settingsKeys::colorOCIO))
            {
                p.settings->getT(settingsKeys::colorOCIO, ocioOptions);
            }
            else
            {
                ocioOptions = getDefaultOCIOOptions();
            }
            // Settings from a version that had "None" for the display and
            // the view, where OCIO was on and did nothing.
            defaultDisplayView(ocioOptions);
            _ocioConfigUpdate(ocioOptions);
            _fitToConfig(ocioOptions);
            p.ocioOptions = ftk::Observable<tl::OCIOOptions>::create(ocioOptions);
            std::map<std::string, std::string> extColorSpaces;
            p.settings->getT(settingsKeys::colorOCIOExtColorSpaces, extColorSpaces);
            p.extColorSpaces = ftk::Observable<std::map<std::string, std::string> >::create(extColorSpaces);
            p.resolvedOCIOOptions = ftk::Observable<tl::OCIOOptions>::create(
                _resolvedOCIOOptions());
            p.resolvedInput = ftk::Observable<std::string>::create(
                p.resolvedInputLabel);
            p.resolvedInputAlways = ftk::Observable<std::string>::create(
                p.resolvedInputAlwaysLabel);
            p.resolvedInputs = ftk::Observable<std::vector<std::string> >::create(
                std::vector<std::string>());

            tl::LUTOptions lutOptions;
            p.settings->getT(settingsKeys::colorLUT, lutOptions);
            p.lutOptions = ftk::Observable<tl::LUTOptions>::create(lutOptions);
        }

        namespace
        {
            bool defaultOCIOEnabled = false;
        }

        void ColorModel::setDefaultOCIOEnabled(bool value)
        {
            defaultOCIOEnabled = value;
        }

        tl::OCIOOptions ColorModel::getDefaultOCIOOptions()
        {
            tl::OCIOOptions out;
            out.enabled = defaultOCIOEnabled;
            // The OCIO environment variable is taken as the configuration
            // to use, as other applications do. It is only a default: once
            // there are color settings they are the user's choice, and the
            // variable does not override them.
            const char* env = std::getenv("OCIO");
            if (env && env[0])
            {
                out.enabled = true;
                out.config = tl::OCIOConfig::EnvVar;
            }
            // The configuration's own default display and view, so that a
            // reset shows the picture the way the configuration says rather
            // than leaving the display transform out.
            defaultDisplayView(out);
            return out;
        }

        ColorModel::ColorModel() :
            _p(new Private)
        {}

        ColorModel::~ColorModel()
        {
            save();
        }

        void ColorModel::save()
        {
            FTK_P();
            p.settings->setT(settingsKeys::colorOCIO, p.ocioOptions->get());
            p.settings->setT(settingsKeys::colorOCIOExtColorSpaces, p.extColorSpaces->get());
            p.settings->setT(settingsKeys::colorLUT, p.lutOptions->get());
        }

        std::shared_ptr<ColorModel> ColorModel::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<ftk::Settings>& settings)
        {
            auto out = std::shared_ptr<ColorModel>(new ColorModel);
            out->_init(context, settings);
            return out;
        }

        const tl::OCIOOptions& ColorModel::getOCIOOptions() const
        {
            return _p->ocioOptions->get();
        }

        std::shared_ptr<ftk::IObservable<tl::OCIOOptions> > ColorModel::observeOCIOOptions() const
        {
            return _p->ocioOptions;
        }

        void ColorModel::setOCIOOptions(const tl::OCIOOptions& value)
        {
            FTK_P();
            const bool configChanged =
                value.config != p.ocioOptions->get().config ||
                value.fileName != p.ocioOptions->get().fileName;
            auto options = value;
            if (configChanged)
            {
                // A configuration arriving without a display or a view, as
                // from the command line, is shown the way it says to.
                defaultDisplayView(options);
                _ocioConfigUpdate(options);
            }
            _fitToConfig(options);
            p.ocioOptions->setIfChanged(options);
            _resolvedUpdate();
        }

        std::shared_ptr<ftk::IObservable<tl::OCIOOptions> > ColorModel::observeResolvedOCIOOptions() const
        {
            return _p->resolvedOCIOOptions;
        }

        void ColorModel::setActiveFiles(
            const std::vector<std::pair<std::string, ftk::ImageTags> >& value)
        {
            FTK_P();
            if (value != p.activeFiles)
            {
                p.activeFiles = value;
                _resolvedUpdate();
            }
        }

        std::string ColorModel::resolveInputLabel(
            const std::string& path,
            const ftk::ImageTags& tags) const
        {
            std::string out;
            _resolveInput(path, tags, &out);
            return out;
        }

        std::string ColorModel::resolveInput(
            const std::string& path,
            const ftk::ImageTags& tags) const
        {
            std::string label;
            const std::string out = _resolveInput(path, tags, &label);
            _logInput(path, label);
            return out;
        }

        std::shared_ptr<ftk::IObservable<std::vector<std::string> > > ColorModel::observeResolvedInputs() const
        {
            return _p->resolvedInputs;
        }

        const std::map<std::string, std::string>& ColorModel::getExtColorSpaces() const
        {
            return _p->extColorSpaces->get();
        }

        std::shared_ptr<ftk::IObservable<std::map<std::string, std::string> > > ColorModel::observeExtColorSpaces() const
        {
            return _p->extColorSpaces;
        }

        void ColorModel::setExtColorSpaces(const std::map<std::string, std::string>& value)
        {
            FTK_P();
            if (p.extColorSpaces->setIfChanged(value))
            {
                _resolvedUpdate();
            }
        }

        const tl::LUTOptions& ColorModel::getLUTOptions() const
        {
            return _p->lutOptions->get();
        }

        std::shared_ptr<ftk::IObservable<tl::LUTOptions> > ColorModel::observeLUTOptions() const
        {
            return _p->lutOptions;
        }

        void ColorModel::setLUTOptions(const tl::LUTOptions& value)
        {
            _p->lutOptions->setIfChanged(value);
        }

        void ColorModel::stepLUT(int value)
        {
            tl::LUTOptions options = getLUTOptions();
            if (options.fileName.empty())
                return;
            const auto files = getLUTFiles(options.fileName);
            const int count = static_cast<int>(files.size());
            const int index = static_cast<int>(
                std::find(files.begin(), files.end(), options.fileName) - files.begin());
            options.fileName = files[((index + value) % count + count) % count];
            options.enabled = true;
            setLUTOptions(options);
        }

        std::shared_ptr<ftk::IObservable<std::string> > ColorModel::observeResolvedInput() const
        {
            return _p->resolvedInput;
        }

        std::shared_ptr<ftk::IObservable<std::string> > ColorModel::observeResolvedInputAlways() const
        {
            return _p->resolvedInputAlways;
        }

        void ColorModel::_resolvedUpdate()
        {
            FTK_P();
            p.resolvedOCIOOptions->setIfChanged(_resolvedOCIOOptions());
            p.resolvedInput->setIfChanged(p.resolvedInputLabel);
            p.resolvedInputAlways->setIfChanged(p.resolvedInputAlwaysLabel);

            // One resolution per active file, for the per item display
            // options; all empty when the user chose an input themselves.
            const tl::OCIOOptions& options = p.ocioOptions->get();
            std::vector<std::string> inputs(p.activeFiles.size());
            if (options.enabled && options.input.empty())
            {
                for (size_t i = 0; i < p.activeFiles.size(); ++i)
                {
                    inputs[i] = _resolveInput(
                        p.activeFiles[i].first,
                        p.activeFiles[i].second,
                        nullptr);
                }
            }
            p.resolvedInputs->setIfChanged(inputs);
        }

        tl::OCIOOptions ColorModel::_resolvedOCIOOptions()
        {
            FTK_P();
            p.resolvedInputLabel = std::string();
            tl::OCIOOptions out = p.ocioOptions->get();
            // An empty input color space means automatic: it is resolved
            // for the active file. Resolved whether or not OpenColorIO is
            // on -- the input is a fact about the file, and an output that
            // color manages itself while the viewport does not (DJV Studio's
            // BMD output with a display of its own) starts from these
            // options, where without the input the display transform has
            // nothing to transform from. Disabled options change nothing
            // else: the render ignores them.
            if (out.input.empty() &&
                !p.activeFiles.empty() &&
                !p.activeFiles[0].first.empty())
            {
                std::string label;
                const std::string input = _resolveInput(
                    p.activeFiles[0].first,
                    p.activeFiles[0].second,
                    &label);
                if (!input.empty())
                {
                    out.input = input;
                }
                // The resolved row and the log stay the Color tool's: they
                // say what is managed, so they follow the enabled state.
                //
                // The label is kept when the input is empty as well: an
                // unresolved declaration labels itself, so the row can say
                // why the image is unmanaged rather than saying nothing.
                if (out.enabled)
                {
                    p.resolvedInputLabel = label;
                    _logInput(p.activeFiles[0].first, label);
                }
                p.resolvedInputAlwaysLabel = label;
            }
            else if (!out.input.empty())
            {
                // The settings name the input, so nothing resolves; the
                // label says where this one came from too.
                p.resolvedInputAlwaysLabel = out.input + " (settings)";
            }
            else
            {
                p.resolvedInputAlwaysLabel = std::string();
            }
            return out;
        }

        void ColorModel::_logInput(
            const std::string& path,
            const std::string& label) const
        {
            FTK_P();
            // How each file's color was decided, in the log, where the
            // Color tool's resolved row cannot say it for every clip of a
            // timeline: the timeline itself resolves per clip and is not
            // logged. A file that resolves nothing is said to be
            // unmanaged.
            if (path.empty() || "Per clip" == label)
                return;
            const std::string text = !label.empty() ? label : "unmanaged";
            const auto i = p.loggedInputs.find(path);
            if (i != p.loggedInputs.end() && i->second == text)
                return;
            p.loggedInputs[path] = text;
            if (auto logSystem = p.logSystem.lock())
            {
                logSystem->print(
                    "djv::models::ColorModel",
                    ftk::Format("Input color space for \"{0}\": {1}").
                        arg(path).
                        arg(text));
            }
        }

        std::string ColorModel::_resolveInput(
            const std::string& path,
            const ftk::ImageTags& tags,
            std::string* label) const
        {
            FTK_P();
            std::string out;
#if defined(TLRENDER_OCIO)
            std::string source;

            // A timeline is a container of media in whatever color spaces
            // they each are, so it has no input color space of its own; the
            // clips resolve individually in the render. Resolving the
            // container would paint every clip with the first clip's space,
            // since that is where a timeline's metadata is borrowed from.
            const std::string ext = ftk::toLower(ftk::Path(path).getExt());
            if (".otio" == ext || ".otioz" == ext)
            {
                // Said rather than left blank, so that the resolved row does
                // not simply vanish for a timeline. No one clip can be named
                // instead: several tracks can make up the frame at once.
                if (label)
                {
                    *label = "Per clip";
                }
                return out;
            }

            // The user's own extension assignments come before what the
            // file says and before the configuration's rules: they are set
            // from inside DJV, so they are the most deliberate of the
            // three.
            const auto& extColorSpaces = p.extColorSpaces->get();
            const auto i = extColorSpaces.find(ext);
            if (i != extColorSpaces.end() && !i->second.empty())
            {
                out = i->second;
                source = "extension";
            }
            else if (bool declaredUnmatched = false; true)
            {
                std::string declaredName;
                const std::string declared = _declaredColorSpace(
                    tags, declaredUnmatched, declaredName);
                if (!declared.empty())
                {
                    out = declared;
                    source = "file";
                }
                else if (declaredUnmatched)
                {
                    // The file said what it is and the configuration cannot
                    // name it. Guessing from the extension rules here would
                    // dress a wrong answer as a resolution -- an XYZ or
                    // E-Gamut EXR shown as ACES2065-1 -- so nothing resolves
                    // and the image is shown unmanaged. The label says so,
                    // where a resolution would be shown.
                    if (label)
                    {
                        *label = declaredName + " (not in the configuration)";
                    }
                    return out;
                }
                else if (p.ocioConfig)
                {
                // A file that says nothing is what the configuration says it
                // is. Its file rules are taken whole, the default rule
                // included: that rule is the configuration's own answer for
                // everything else -- and, in a configuration without rules,
                // its default role -- so DJV agrees with the other
                // applications using the same configuration. Anyone who
                // wants another answer for an extension assigns one above.
                //
                // A name the configuration cannot resolve is not taken: a
                // version 1 configuration with no default role has a default
                // rule naming a role that is not there.
                try
                {
                    const char* colorSpace =
                        p.ocioConfig->getColorSpaceFromFilepath(path.c_str());
                    if (colorSpace &&
                        colorSpace[0] &&
                        p.ocioConfig->getColorSpace(colorSpace))
                    {
                        out = colorSpace;
                        source =
                            p.ocioConfig->filepathOnlyMatchesDefaultRule(path.c_str()) ?
                            "default rule" :
                            "file rules";
                    }
                }
                catch (const std::exception&)
                {}
                }
            }
            if (label && !out.empty())
            {
                *label = out + " (" + source + ")";
            }
#endif // TLRENDER_OCIO
            return out;
        }

        std::string ColorModel::_declaredColorSpace(
            const ftk::ImageTags& tags,
            bool& declaredUnmatched,
            std::string& declaredName) const
        {
            FTK_P();
            std::string out;
            declaredUnmatched = false;
            declaredName = std::string();
#if defined(TLRENDER_OCIO)
            // What the file was flagged with, matched against the color
            // spaces the configuration has. The names tried are the
            // canonical names and aliases the OpenColorIO configurations
            // use, so a configuration that renamed everything and carries
            // no aliases simply does not match. Only the common video
            // encodings are recognized; camera log material is almost never
            // flagged.
            if (p.ocioConfig)
            {
                std::vector<std::string> candidates;
                bool declared = false;

                // The OpenEXR 3.4 colorInteropID attribute is the file
                // saying its color space by the color interop forum's
                // names, which the configurations carry as aliases -- the
                // most direct declaration there is, so it comes first.
                if (const auto i = tags.find("colorInteropID");
                    i != tags.end() && !i->second.empty())
                {
                    candidates.push_back(i->second);
                    declared = true;
                    declaredName = i->second;
                }

                // EXR files carry their primaries in the header, exact
                // for the standard sets and measured for everything else.
                // The tolerance is generous: primaries near a standard set
                // are that set within a small error, while falling through
                // to a configuration rule written for the extension risks
                // a gross one -- a camera characterization near Rec.709
                // shown as ACES2065-1 is unrecognizable. The standard sets
                // are about 0.04 apart at their closest, so the tolerance
                // cannot confuse two of them.
                if (const auto i = tags.find("Chromaticities");
                    i != tags.end() && candidates.empty())
                {
                    declared = true;
                    // Named after the standard set when one matches below;
                    // primaries the tables do not know keep this.
                    declaredName = "chromaticities";
                    float c[8] = { 0.F };
                    std::stringstream ss(i->second);
                    for (size_t j = 0; j < 8; ++j)
                    {
                        ss >> c[j];
                    }
                    struct Primaries
                    {
                        float c[8];
                        std::vector<std::string> candidates;
                    };
                    const std::vector<Primaries> known =
                    {
                        { { .64F, .33F, .3F, .6F, .15F, .06F, .3127F, .329F },
                            { "lin_rec709", "lin_srgb", "Linear Rec.709 (sRGB)",
                              "Linear Rec.709" } },
                        { { .68F, .32F, .265F, .69F, .15F, .06F, .3127F, .329F },
                            { "lin_p3d65", "Linear P3-D65" } },
                        { { .708F, .292F, .17F, .797F, .131F, .046F, .3127F, .329F },
                            { "lin_rec2020", "Linear Rec.2020" } },
                        { { .7347F, .2653F, 0.F, 1.F, .0001F, -.077F, .32168F, .33767F },
                            { "aces2065_1", "ACES2065-1" } },
                        { { .713F, .293F, .165F, .83F, .128F, .044F, .32168F, .33767F },
                            { "acescg", "ACEScg" } }
                    };
                    for (const auto& k : known)
                    {
                        bool match = true;
                        for (size_t j = 0; j < 8 && match; ++j)
                        {
                            match = std::abs(c[j] - k.c[j]) < .02F;
                        }
                        if (match)
                        {
                            candidates = k.candidates;
                            declaredName = k.candidates.front();
                            break;
                        }
                    }
                }

                // An OpenEXR that declares nothing is not given the format's
                // default, linear Rec.709, here: that would outrank the
                // configuration, which knows the pipeline the file came from
                // where the format can only guess. It falls through to the
                // file rules instead.

                std::string primaries;
                std::string transfer;
                if (const auto i = tags.find("Color Primaries");
                    i != tags.end())
                {
                    primaries = i->second;
                }
                if (const auto i = tags.find("Color Transfer");
                    i != tags.end())
                {
                    transfer = i->second;
                }
                if ("bt709" == primaries && "iec61966-2-1" == transfer)
                {
                    candidates = { "srgb_tx", "sRGB - Texture", "sRGB" };
                }
                else if ("smpte432" == primaries && "iec61966-2-1" == transfer)
                {
                    // Display P3: an iPhone's photos, and movies from a Mac.
                    candidates = { "srgb_p3d65_scene", "sRGB Encoded P3-D65", "srgb_p3d65_tx" };
                }
                else if ("bt709" == primaries && "bt709" == transfer)
                {
                    candidates =
                    {
                        "rec1886_rec709_display",
                        "Rec.1886 Rec.709 - Display",
                        "Rec.709"
                    };
                }
                else if ("bt2020" == primaries && "smpte2084" == transfer)
                {
                    candidates = { "rec2100_pq_display", "Rec.2100-PQ - Display" };
                }
                else if ("bt2020" == primaries && "arib-std-b67" == transfer)
                {
                    candidates = { "rec2100_hlg_display", "Rec.2100-HLG - Display" };
                }
                for (const auto& candidate : candidates)
                {
                    try
                    {
                        if (const auto colorSpace =
                            p.ocioConfig->getColorSpace(candidate.c_str()))
                        {
                            out = colorSpace->getName();
                            break;
                        }
                    }
                    catch (const std::exception&)
                    {}
                }
                declaredUnmatched = declared && out.empty();
            }
#endif // TLRENDER_OCIO
            return out;
        }

        void ColorModel::_fitToConfig(tl::OCIOOptions& options) const
        {
            FTK_P();
#if defined(TLRENDER_OCIO)
            if (!p.ocioConfig)
                return;
            std::vector<std::string> said;
            try
            {
                // A role or an alias names a color space as well as its
                // name does.
                if (!options.input.empty() &&
                    !p.ocioConfig->getColorSpace(options.input.c_str()))
                {
                    said.push_back(ftk::Format(
                        "The input color space \"{0}\" is not in the OCIO "
                        "configuration; it is chosen automatically.").
                        arg(options.input));
                    options.input = std::string();
                }

                bool displayFound = false;
                for (int i = 0; i < p.ocioConfig->getNumDisplays(); ++i)
                {
                    displayFound |= options.display == p.ocioConfig->getDisplay(i);
                }
                if (!options.display.empty() && !displayFound)
                {
                    const char* display = p.ocioConfig->getDefaultDisplay();
                    const std::string fallback = display ? display : std::string();
                    said.push_back(ftk::Format(
                        "The OCIO display \"{0}\" is not in the configuration; "
                        "\"{1}\" is used.").
                        arg(options.display).
                        arg(fallback));
                    options.display = fallback;
                    const char* view = p.ocioConfig->getDefaultView(fallback.c_str());
                    options.view = view ? view : std::string();
                }
                else if (!options.display.empty() && !options.view.empty())
                {
                    bool viewFound = false;
                    for (int i = 0; i < p.ocioConfig->getNumViews(options.display.c_str()); ++i)
                    {
                        viewFound |= options.view == p.ocioConfig->getView(options.display.c_str(), i);
                    }
                    if (!viewFound)
                    {
                        const char* view = p.ocioConfig->getDefaultView(options.display.c_str());
                        const std::string fallback = view ? view : std::string();
                        said.push_back(ftk::Format(
                            "The OCIO view \"{0}\" is not in the display \"{1}\"; "
                            "\"{2}\" is used.").
                            arg(options.view).
                            arg(options.display).
                            arg(fallback));
                        options.view = fallback;
                    }
                }

                if (!options.look.empty() &&
                    !p.ocioConfig->getLook(options.look.c_str()))
                {
                    said.push_back(ftk::Format(
                        "The OCIO look \"{0}\" is not in the configuration; "
                        "none is used.").
                        arg(options.look));
                    options.look = std::string();
                }
            }
            catch (const std::exception&)
            {}
            // Said when it would have shown: options that are off change
            // nothing on the screen.
            if (options.enabled)
            {
                if (auto logSystem = p.logSystem.lock())
                {
                    for (const auto& i : said)
                    {
                        logSystem->print(
                            "djv::models::ColorModel",
                            i,
                            ftk::LogType::Warning);
                    }
                }
            }
#endif // TLRENDER_OCIO
        }

        void ColorModel::_ocioConfigUpdate(const tl::OCIOOptions& options)
        {
            FTK_P();
#if defined(TLRENDER_OCIO)
            try
            {
                p.ocioConfig.reset();
                p.ocioConfig = readOCIOConfig(options);
                if (options.enabled &&
                    tl::OCIOConfig::EnvVar == options.config &&
                    !tl::hasOCIOEnvVar())
                {
                    // The setting outlives the environment it was made in:
                    // a session started without the variable, or with it
                    // emptied, shows the picture unmanaged and says why.
                    if (auto logSystem = p.logSystem.lock())
                    {
                        logSystem->print(
                            "djv::models::ColorModel",
                            "The OCIO environment variable is not set; the "
                            "picture is shown unmanaged. Choose another "
                            "configuration in the Color tool, or set the "
                            "variable.",
                            ftk::LogType::Warning);
                    }
                }
            }
            catch (const std::exception& e)
            {
                // Said rather than swallowed: without the configuration
                // nothing resolves and the picture is shown unmanaged, which
                // otherwise looks like color management quietly doing
                // nothing. A configuration moved away, or one a review names
                // on another machine, is the usual cause.
                if (options.enabled)
                {
                    if (auto logSystem = p.logSystem.lock())
                    {
                        logSystem->print(
                            "djv::models::ColorModel",
                            ftk::Format("Cannot read the OCIO configuration: {0}").arg(e.what()),
                            ftk::LogType::Error);
                    }
                }
            }
#endif // TLRENDER_OCIO
        }
    }
}
