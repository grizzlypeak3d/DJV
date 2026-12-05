// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/Models/OCIOModel.h>

#include <ftk/Core/Context.h>
#include <ftk/Core/OS.h>
#include <ftk/Core/Path.h>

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
        std::string getOCIOVersion()
        {
#if defined(TLRENDER_OCIO)
            return OCIO::GetVersion();
#else // TLRENDER_OCIO
            return std::string();
#endif // TLRENDER_OCIO
        }

        struct OCIOModel::Private
        {
            std::weak_ptr<ftk::Context> context;
#if defined(TLRENDER_OCIO)
            OCIO_NAMESPACE::ConstConfigRcPtr ocioConfig;
#endif // TLRENDER_OCIO
            std::shared_ptr<ftk::Observable<tl::OCIOOptions> > options;
            std::shared_ptr<ftk::Observable<OCIOModelData> > data;
        };

        void OCIOModel::_init(const std::shared_ptr<ftk::Context>& context)
        {
            FTK_P();

            p.context = context;

            tl::OCIOOptions options;
            _configUpdate(options);
#if defined(TLRENDER_OCIO)
            if (p.ocioConfig)
            {
                const char* display = p.ocioConfig->getDefaultDisplay();
                options.display = display;
                options.view = p.ocioConfig->getDefaultView(display);
            }
#endif // TLRENDER_OCIO
            p.options = ftk::Observable<tl::OCIOOptions>::create(options);

            p.data = ftk::Observable<OCIOModelData>::create(_getData(options));
        }

        OCIOModel::OCIOModel() :
            _p(new Private)
        {}

        OCIOModel::~OCIOModel()
        {}

        std::shared_ptr<OCIOModel> OCIOModel::create(const std::shared_ptr<ftk::Context>& context)
        {
            auto out = std::shared_ptr<OCIOModel>(new OCIOModel);
            out->_init(context);
            return out;
        }

        std::shared_ptr<ftk::IObservable<tl::OCIOOptions> > OCIOModel::observeOptions() const
        {
            return _p->options;
        }

        void OCIOModel::setOptions(const tl::OCIOOptions& value)
        {
            FTK_P();
            const bool configChanged = value.config != p.options->get().config;
            const bool fileNameChanged = value.fileName != p.options->get().fileName;
            auto options = value;
            if (configChanged || fileNameChanged)
            {
                _configUpdate(options);
            }
            p.options->setIfChanged(options);
            p.data->setIfChanged(_getData(options));
        }

        void OCIOModel::setEnabled(bool value)
        {
            FTK_P();
            auto options = p.options->get();
            options.enabled = value;
            p.options->setIfChanged(options);
            p.data->setIfChanged(_getData(options));
        }

        void OCIOModel::setConfig(tl::OCIOConfig value)
        {
            FTK_P();
            const bool changed = value != p.options->get().config;
            tl::OCIOOptions options;
            options.enabled = true;
            options.config = value;
            options.fileName = p.options->get().fileName;
            if (changed)
            {
                _configUpdate(options);
#if defined(TLRENDER_OCIO)
                if (p.ocioConfig)
                {
                    const char* display = p.ocioConfig->getDefaultDisplay();
                    options.display = display;
                    options.view = p.ocioConfig->getDefaultView(display);
                }
#endif // TLRENDER_OCIO
            }
            p.options->setIfChanged(options);
            p.data->setIfChanged(_getData(options));
        }

        void OCIOModel::setFileName(const std::string& fileName)
        {
            FTK_P();
            const bool changed = fileName != p.options->get().fileName;
            auto options = p.options->get();
            options.enabled = true;
            options.fileName = fileName;
            if (changed)
            {
                _configUpdate(options);
            }
            p.options->setIfChanged(options);
            p.data->setIfChanged(_getData(options));
        }

        std::shared_ptr<ftk::IObservable<OCIOModelData> > OCIOModel::observeData() const
        {
            return _p->data;
        }

        void OCIOModel::setInputIndex(size_t value)
        {
            FTK_P();
            auto data = p.data->get();
            if (value < data.inputs.size())
            {
                auto options = p.options->get();
                options.enabled = true;
                options.input = value > 0 ? data.inputs[value] : std::string();
                data = _getData(options);
                if (data.displays[data.displayIndex] != options.display)
                {
                    options.display = std::string();
                }
                if (data.views[data.viewIndex] != options.view)
                {
                    options.view = std::string();
                }
                if (data.looks[data.lookIndex] != options.look)
                {
                    options.look = std::string();
                }
                p.options->setIfChanged(options);
                // The lists follow, as setOptions() has them: a new input or
                // display has views of its own.
                p.data->setIfChanged(_getData(options));
            }
        }

        void OCIOModel::setDisplayIndex(size_t value)
        {
            FTK_P();
            auto data = p.data->get();
            if (value < data.displays.size())
            {
                auto options = p.options->get();
                options.enabled = true;
                options.display = data.displays[value];
                data = _getData(options);
                if (data.views.empty() || data.views[data.viewIndex] != options.view)
                {
                    // The view of the display that was showing may not be
                    // one of this display's; it shows what it leads with.
                    options.view = std::string();
#if defined(TLRENDER_OCIO)
                    if (p.ocioConfig)
                    {
                        const char* view = p.ocioConfig->getDefaultView(options.display.c_str());
                        options.view = view ? view : std::string();
                    }
#endif // TLRENDER_OCIO
                    data = _getData(options);
                }
                if (data.looks[data.lookIndex] != options.look)
                {
                    options.look = std::string();
                }
                p.options->setIfChanged(options);
                // The lists follow, as setOptions() has them: a new input or
                // display has views of its own.
                p.data->setIfChanged(_getData(options));
            }
        }

        void OCIOModel::setViewIndex(size_t value)
        {
            FTK_P();
            auto data = p.data->get();
            if (value < data.views.size())
            {
                auto options = p.options->get();
                options.enabled = true;
                options.view = data.views[value];
                data = _getData(options);
                if (data.looks[data.lookIndex] != options.look)
                {
                    options.look = std::string();
                }
                p.options->setIfChanged(options);
                // The lists follow, as setOptions() has them: a new input or
                // display has views of its own.
                p.data->setIfChanged(_getData(options));
            }
        }

        void OCIOModel::setLookIndex(size_t value)
        {
            FTK_P();
            const auto& looks = p.data->get().looks;
            if (value < looks.size())
            {
                auto options = p.options->get();
                options.enabled = true;
                options.look = value > 0 ? looks[value] : std::string();
                p.options->setIfChanged(options);
                // The lists follow, as setOptions() has them: a new input or
                // display has views of its own.
                p.data->setIfChanged(_getData(options));
            }
        }

        OCIOModelData OCIOModel::_getData(const tl::OCIOOptions& options) const
        {
            FTK_P();
            OCIOModelData out;
            out.enabled = options.enabled;
            out.config = options.config;
            out.fileName = options.fileName;
#if defined(TLRENDER_OCIO)
            if (p.ocioConfig)
            {
                out.name = p.ocioConfig->getName();
                if (out.name.empty())
                {
                    const std::filesystem::path path = ftk::toFileSystem(options.fileName);
                    out.name = ftk::fromFileSystem(path.filename());
                    if ("config.ocio" == out.name)
                    {
                        out.name = ftk::fromFileSystem(path.parent_path().filename());
                    }
                }
                // Not "None": an empty input means the color space is
                // resolved automatically -- extension assignments, then what
                // the file declares, then the configuration's file rules.
                out.inputs.push_back("Automatic");
                for (int i = 0; i < p.ocioConfig->getNumColorSpaces(); ++i)
                {
                    out.inputs.push_back(p.ocioConfig->getColorSpaceNameByIndex(i));
                }
                auto j = std::find(out.inputs.begin(), out.inputs.end(), options.input);
                if (j != out.inputs.end())
                {
                    out.inputIndex = j - out.inputs.begin();
                }

                // No "None": a display and a view are what OCIO shows the
                // picture through, and without them it does nothing at all,
                // which is what the enabled check box is for.
                for (int i = 0; i < p.ocioConfig->getNumDisplays(); ++i)
                {
                    out.displays.push_back(p.ocioConfig->getDisplay(i));
                }
                j = std::find(out.displays.begin(), out.displays.end(), options.display);
                if (j != out.displays.end())
                {
                    out.displayIndex = j - out.displays.begin();
                }


                const std::string display = options.display;
                for (int i = 0; i < p.ocioConfig->getNumViews(display.c_str()); ++i)
                {
                    out.views.push_back(p.ocioConfig->getView(display.c_str(), i));
                }
                j = std::find(out.views.begin(), out.views.end(), options.view);
                if (j != out.views.end())
                {
                    out.viewIndex = j - out.views.begin();
                }
                if (!out.views.empty())
                {
                    const std::string& view = out.views[out.viewIndex];
                    const char* name = p.ocioConfig->getDisplayViewColorSpaceName(
                        display.c_str(), view.c_str());
                    std::string colorSpaceName = name ? name : "";
                    if (OCIO::OCIO_VIEW_USE_DISPLAY_NAME == colorSpaceName)
                    {
                        colorSpaceName = display;
                    }
                    if (auto colorSpace = p.ocioConfig->getColorSpace(colorSpaceName.c_str()))
                    {
                        const char* encoding = colorSpace->getEncoding();
                        out.hdr = encoding && std::string(encoding) == "hdr-video";
                    }
                }

                out.looks.push_back("None");
                for (int i = 0; i < p.ocioConfig->getNumLooks(); ++i)
                {
                    out.looks.push_back(p.ocioConfig->getLookNameByIndex(i));
                }
                j = std::find(out.looks.begin(), out.looks.end(), options.look);
                if (j != out.looks.end())
                {
                    out.lookIndex = j - out.looks.begin();
                }
            }
#endif // TLRENDER_OCIO
            return out;
        }

        void OCIOModel::_configUpdate(tl::OCIOOptions& options)
        {
            FTK_P();
#if defined(TLRENDER_OCIO)
            try
            {
                p.ocioConfig.reset();
                switch (options.config)
                {
                case tl::OCIOConfig::BuiltIn:
                    p.ocioConfig = OCIO::Config::CreateFromFile(tl::getBuiltInOCIOConfig().c_str());
                    break;
                case tl::OCIOConfig::EnvVar:
                    // Without the variable there is nothing to read; the
                    // color model says so once.
                    if (tl::hasOCIOEnvVar())
                    {
                        p.ocioConfig = OCIO::Config::CreateFromEnv();
                    }
                    break;
                case tl::OCIOConfig::File:
                    p.ocioConfig = OCIO::Config::CreateFromFile(options.fileName.c_str());
                    break;
                default: break;
                }
            }
            catch (const std::exception& e)
            {}
#endif // TLRENDER_OCIO
        }
    }
}
