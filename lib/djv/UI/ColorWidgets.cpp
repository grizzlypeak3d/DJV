// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/UI/ColorWidgets.h>
#include <djv/Models/SettingsModel.h>

#include <djv/UI/FolderAccess.h>
#include <djv/UI/LevelsHistogramWidget.h>
#include <djv/UI/Tooltips.h>

#include <djv/Models/Adjustments.h>
#include <djv/Models/ColorModel.h>
#include <djv/Models/DisplaysModel.h>
#include <djv/Models/OCIOModel.h>
#include <djv/Models/SettingsKeys.h>
#include <djv/Models/ViewportModel.h>

#include <tlRender/UI/Viewport.h>
#include <tlRender/Timeline/Util.h>

#include <ftk/UI/Action.h>
#include <ftk/UI/CheckBox.h>
#include <ftk/UI/ComboBox.h>
#include <ftk/UI/FileBrowser.h>
#include <ftk/UI/FileEdit.h>
#include <ftk/UI/FloatEditSlider.h>
#include <ftk/UI/FormLayout.h>
#include <ftk/UI/Label.h>
#include <ftk/UI/Menu.h>
#include <ftk/UI/RowLayout.h>
#include <ftk/UI/ScreenshotTag.h>
#include <ftk/UI/Settings.h>
#include <ftk/UI/ToolButton.h>
#include <ftk/Core/Format.h>
#include <ftk/Core/Path.h>
#include <ftk/Core/String.h>

#include <algorithm>
#include <cmath>
#include <optional>
#include <set>

namespace djv
{
    namespace ui
    {
        namespace
        {
            // The extensions offered for a color space assignment: the
            // formats in common use. The plugins read sixty or more
            // extensions between them, most of them camera raw and bare
            // streams, which made a menu too long to find ".dpx" in and
            // which nobody assigns a color space to. The Export tool keeps
            // its own lists, of what it writes.
            const std::set<std::string> ocioExts =
            {
                ".avi", ".avif", ".bmp", ".cin", ".dpx", ".exr", ".hdr",
                ".heic", ".jpeg", ".jpg", ".jxl", ".m4v", ".mkv", ".mov",
                ".mp4", ".mxf", ".png", ".psd", ".sgi", ".tga", ".tif",
                ".tiff", ".webm", ".webp"
            };

            // Choose a LUT file, for the look or for the display: which is
            // where it is applied.
            void chooseLUT(
                const std::shared_ptr<ftk::Context>& context,
                const std::shared_ptr<ftk::IWindow>& window,
                const std::shared_ptr<models::ColorModel>& colorModel,
                tl::LUTOrder order)
            {
                ftk::FileBrowserOpenOptions options;
                options.title = "Open LUT";
                options.purpose = models::fileBrowserPurpose::lut;
                const std::string& fileName = colorModel->getLUTOptions().fileName;
                if (!fileName.empty())
                {
                    options.path = ftk::toFileSystem(fileName).parent_path();
                }
                context->getSystem<ftk::FileBrowserSystem>()->open(
                    window,
                    [colorModel, order](const ftk::Path& value)
                    {
                        auto options = colorModel->getLUTOptions();
                        options.enabled = true;
                        options.fileName = value.get();
                        options.order = order;
                        colorModel->setLUTOptions(options);
                    },
                    options);
            }

            // The formats a LUT can be in, for a tooltip.
            std::string getLUTFormats()
            {
                std::vector<std::string> out;
                const auto names = tl::getLUTFormatNames();
                const auto exts = tl::getLUTFormatExts();
                for (size_t i = 0; i < names.size() && i < exts.size(); ++i)
                {
                    out.push_back(ftk::Format("* {0}: {1}").arg(names[i]).arg(exts[i]));
                }
                return ftk::join(out, '\n');
            }

            std::shared_ptr<ftk::ToolButton> createMenuButton(
                const std::shared_ptr<ftk::Context>& context,
                const std::shared_ptr<ftk::IWidget>& parent)
            {
                auto out = ftk::ToolButton::create(context, parent);
                out->setIcon("More");
                out->setTooltip(tooltip("Color/RowMenu"));
                return out;
            }

            std::shared_ptr<ftk::ToolButton> createAddButton(
                const std::shared_ptr<ftk::Context>& context,
                const std::string& text,
                const std::string& tooltip,
                const std::shared_ptr<ftk::IWidget>& parent)
            {
                auto out = ftk::ToolButton::create(context, parent);
                // As wide as its text.
                out->setHAlign(ftk::HAlign::Left);
                out->setIcon("AddSmall");
                out->setText(text);
                out->setTooltip(tooltip);
                return out;
            }
        }

        struct OCIOConfigWidget::Private
        {
            std::shared_ptr<ftk::CheckBox> enabledCheckBox;
            std::shared_ptr<ftk::ComboBox> configComboBox;
            std::shared_ptr<ftk::FileEdit> fileEdit;
            std::shared_ptr<ftk::FormLayout> layout;

            std::shared_ptr<ftk::Observer<models::OCIOModelData> > dataObserver;
        };

        void OCIOConfigWidget::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<models::OCIOModel>& ocioModel,
            const std::shared_ptr<ftk::IWidget>& parent)
        {
            ftk::IContainer::_init(context, "djv::ui::OCIOConfigWidget", parent);
            FTK_P();

            p.enabledCheckBox = ftk::CheckBox::create(context);
            p.enabledCheckBox->setTooltip(tooltip("Color/OCIO"));
            ftk::setScreenshotTag(p.enabledCheckBox, "Color.OCIO.Enabled");

            p.configComboBox = ftk::ComboBox::create(context, tl::getOCIOConfigLabels());
            p.configComboBox->setHStretch(ftk::Stretch::Expanding);
            ftk::setScreenshotTag(p.configComboBox, "Color.OCIO.Config");

            p.fileEdit = ftk::FileEdit::create(context);
            p.fileEdit->setPurpose(models::fileBrowserPurpose::ocio);
            ftk::setScreenshotTag(p.fileEdit, "Color.OCIO.File");

            p.layout = ftk::FormLayout::create(context);
            _setWidget(p.layout);
            p.layout->setMarginRole(ftk::SizeRole::Margin);
            p.layout->setSpacingRole(ftk::SizeRole::SpacingSmall);
            p.layout->addRow("Configuration:", p.configComboBox);
            p.layout->addRow("File name:", p.fileEdit);

            p.dataObserver = ftk::Observer<models::OCIOModelData>::create(
                ocioModel->observeData(),
                [this](const models::OCIOModelData& value)
                {
                    FTK_P();
                    p.enabledCheckBox->setChecked(value.enabled);
                    p.configComboBox->setCurrentIndex(static_cast<int>(value.config));
                    p.fileEdit->setPath(ftk::Path(value.fileName));
                    p.layout->setRowVisible(p.fileEdit, tl::OCIOConfig::File == value.config);
                });

            p.enabledCheckBox->setCheckedCallback(
                [ocioModel](bool value)
                {
                    ocioModel->setEnabled(value);
                });

            p.configComboBox->setIndexCallback(
                [ocioModel](int value)
                {
                    ocioModel->setConfig(static_cast<tl::OCIOConfig>(value));
                });

            p.fileEdit->setCallback(
                [this, ocioModel](const ftk::Path& value)
                {
                    // A configuration refers to its transforms by path; on
                    // a tablet those need the folder's grant.
                    requestFolderAccess(
                        getContext(),
                        getWindow(),
                        ftk::toFileSystem(value.get()),
                        "{0} may refer to transforms beside it\n"
                        "which need additional permission to open.\n"
                        "\n"
                        "Pick the folder containing the configuration?",
                        [ocioModel, value]
                        {
                            ocioModel->setFileName(value.get());
                        });
                });
        }

        OCIOConfigWidget::OCIOConfigWidget() :
            _p(new Private)
        {}

        OCIOConfigWidget::~OCIOConfigWidget()
        {}

        std::shared_ptr<OCIOConfigWidget> OCIOConfigWidget::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<models::OCIOModel>& ocioModel,
            const std::shared_ptr<IWidget>& parent)
        {
            auto out = std::shared_ptr<OCIOConfigWidget>(new OCIOConfigWidget);
            out->_init(context, ocioModel, parent);
            return out;
        }

        std::shared_ptr<ftk::CheckBox> OCIOConfigWidget::getEnabledCheckBox() const
        {
            return _p->enabledCheckBox;
        }

        struct ColorInputWidget::Private
        {
            std::shared_ptr<models::ColorModel> colorModel;
            std::map<std::string, std::string> extColorSpaces;
            std::vector<std::string> colorSpaces;
            std::vector<std::string> exts;

            std::shared_ptr<ftk::ComboBox> inputComboBox;
            std::shared_ptr<ftk::ComboBox> extAddExtComboBox;
            std::shared_ptr<ftk::ComboBox> extAddColorSpaceComboBox;
            std::shared_ptr<ftk::ToolButton> extAddButton;
            std::shared_ptr<ftk::HorizontalLayout> extAddLayout;
            std::vector<std::shared_ptr<ftk::IWidget> > extRows;
            std::shared_ptr<ftk::FormLayout> formLayout;

            std::shared_ptr<ftk::Observer<models::OCIOModelData> > dataObserver;
            std::shared_ptr<ftk::Observer<std::map<std::string, std::string> > > extObserver;
        };

        void ColorInputWidget::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<models::ColorModel>& colorModel,
            const std::shared_ptr<models::OCIOModel>& ocioModel,
            const std::shared_ptr<ftk::IWidget>& parent)
        {
            ftk::IContainer::_init(context, "djv::ui::ColorInputWidget", parent);
            FTK_P();

            p.colorModel = colorModel;

            p.inputComboBox = ftk::ComboBox::create(context);
            p.inputComboBox->setHStretch(ftk::Stretch::Expanding);
            p.inputComboBox->setTooltip(tooltip("Color/Input"));
            ftk::setScreenshotTag(p.inputComboBox, "Color.Input.ColorSpace");

            // Audio has no color, and timelines are containers of other
            // files, so an input color space for either would name nothing
            // that gets decoded.
            p.exts = tl::getExts(
                context,
                static_cast<int>(tl::FileType::Media) |
                static_cast<int>(tl::FileType::Seq));
            // Of those, only the formats in common use.
            p.exts.erase(
                std::remove_if(
                    p.exts.begin(),
                    p.exts.end(),
                    [](const std::string& value)
                    {
                        return ocioExts.find(value) == ocioExts.end();
                    }),
                p.exts.end());
            p.extAddExtComboBox = ftk::ComboBox::create(context, p.exts);
            // The list is sorted; the extension offered first is the one most
            // likely to want a color space of its own.
            const auto exr = std::find(p.exts.begin(), p.exts.end(), ".exr");
            if (exr != p.exts.end())
            {
                p.extAddExtComboBox->setCurrentIndex(static_cast<int>(exr - p.exts.begin()));
            }
            p.extAddExtComboBox->setHStretch(ftk::Stretch::Expanding);
            p.extAddExtComboBox->setTooltip(
                tooltip("Color/Extension"));
            ftk::setScreenshotTag(p.extAddExtComboBox, "Color.Input.ExtAdd");

            p.extAddColorSpaceComboBox = ftk::ComboBox::create(context);
            p.extAddColorSpaceComboBox->setHStretch(ftk::Stretch::Expanding);
            p.extAddColorSpaceComboBox->setTooltip(
                tooltip("Color/ExtensionColorSpace"));

            p.extAddButton = ftk::ToolButton::create(context);
            p.extAddButton->setIcon("AddSmall");
            ftk::setScreenshotTag(p.extAddButton, "Color.Input.ExtAddButton");
            p.extAddButton->setTooltip(
                tooltip("Color/ExtensionAdd"));

            p.formLayout = ftk::FormLayout::create(context);
            _setWidget(p.formLayout);
            p.formLayout->setMarginRole(ftk::SizeRole::Margin);
            p.formLayout->setSpacingRole(ftk::SizeRole::SpacingSmall);
            p.formLayout->addRow("Color space:", p.inputComboBox);
            // The extension and its color space are on two rows. On one,
            // with the button, they made the tool wider than anything else
            // in it; this way an assignment is no wider than the rows of
            // the assignments already made.
            p.extAddLayout = ftk::HorizontalLayout::create(context);
            p.extAddLayout->setSpacingRole(ftk::SizeRole::SpacingSmall);
            p.extAddColorSpaceComboBox->setParent(p.extAddLayout);
            p.extAddButton->setParent(p.extAddLayout);
            p.formLayout->addRow("Extensions:", p.extAddExtComboBox);
            p.formLayout->addRow(std::string(), p.extAddLayout);

            p.dataObserver = ftk::Observer<models::OCIOModelData>::create(
                ocioModel->observeData(),
                [this](const models::OCIOModelData& value)
                {
                    FTK_P();
                    p.inputComboBox->setItems(value.inputs);
                    p.inputComboBox->setCurrentIndex(value.inputIndex);
                    // The first input is "Automatic", which is not a color
                    // space an extension can be assigned to.
                    std::vector<std::string> colorSpaces;
                    if (!value.inputs.empty())
                    {
                        colorSpaces.assign(value.inputs.begin() + 1, value.inputs.end());
                    }
                    if (colorSpaces != p.colorSpaces)
                    {
                        p.colorSpaces = colorSpaces;
                        p.extAddColorSpaceComboBox->setItems(p.colorSpaces);
                        _extUpdate();
                    }
                });

            p.inputComboBox->setIndexCallback(
                [ocioModel](int index)
                {
                    ocioModel->setInputIndex(index);
                });

            p.extAddButton->setClickedCallback(
                [this]
                {
                    FTK_P();
                    const int extIndex = p.extAddExtComboBox->getCurrentIndex();
                    const int index = p.extAddColorSpaceComboBox->getCurrentIndex();
                    if (extIndex >= 0 &&
                        extIndex < static_cast<int>(p.exts.size()) &&
                        index >= 0 &&
                        index < static_cast<int>(p.colorSpaces.size()))
                    {
                        auto extColorSpaces = p.colorModel->getExtColorSpaces();
                        extColorSpaces[p.exts[extIndex]] = p.colorSpaces[index];
                        p.colorModel->setExtColorSpaces(extColorSpaces);
                    }
                });

            p.extObserver = ftk::Observer<std::map<std::string, std::string> >::create(
                colorModel->observeExtColorSpaces(),
                [this](const std::map<std::string, std::string>& value)
                {
                    _p->extColorSpaces = value;
                    _extUpdate();
                });
        }

        ColorInputWidget::ColorInputWidget() :
            _p(new Private)
        {}

        ColorInputWidget::~ColorInputWidget()
        {}

        std::shared_ptr<ColorInputWidget> ColorInputWidget::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<models::ColorModel>& colorModel,
            const std::shared_ptr<models::OCIOModel>& ocioModel,
            const std::shared_ptr<IWidget>& parent)
        {
            auto out = std::shared_ptr<ColorInputWidget>(new ColorInputWidget);
            out->_init(context, colorModel, ocioModel, parent);
            return out;
        }

        void ColorInputWidget::_extUpdate()
        {
            FTK_P();
            // The rows share the form layout with the rest of the widgets
            // so that everything lines up, which means rebuilding them is
            // removing the old rows and the add row, and appending the new
            // rows with the add row after them again.
            for (const auto& row : p.extRows)
            {
                p.formLayout->removeRow(row);
            }
            p.extRows.clear();
            p.formLayout->removeRow(p.extAddExtComboBox);
            p.formLayout->removeRow(p.extAddLayout);
            if (auto context = getContext())
            {
                for (const auto& i : p.extColorSpaces)
                {
                    const std::string ext = i.first;

                    auto hLayout = ftk::HorizontalLayout::create(context);
                    hLayout->setSpacingRole(ftk::SizeRole::SpacingSmall);

                    auto comboBox = ftk::ComboBox::create(context, p.colorSpaces, hLayout);
                    comboBox->setHStretch(ftk::Stretch::Expanding);
                    const auto j = std::find(p.colorSpaces.begin(), p.colorSpaces.end(), i.second);
                    comboBox->setCurrentIndex(
                        j != p.colorSpaces.end() ? (j - p.colorSpaces.begin()) : -1);
                    comboBox->setIndexCallback(
                        [this, ext](int index)
                        {
                            FTK_P();
                            if (index >= 0 && index < static_cast<int>(p.colorSpaces.size()))
                            {
                                auto extColorSpaces = p.colorModel->getExtColorSpaces();
                                extColorSpaces[ext] = p.colorSpaces[index];
                                p.colorModel->setExtColorSpaces(extColorSpaces);
                            }
                        });

                    auto removeButton = ftk::ToolButton::create(context, hLayout);
                    removeButton->setIcon("CloseSmall");
                    removeButton->setTooltip(tooltip("Color/ExtensionRemove"));
                    removeButton->setClickedCallback(
                        [this, ext]
                        {
                            FTK_P();
                            auto extColorSpaces = p.colorModel->getExtColorSpaces();
                            extColorSpaces.erase(ext);
                            p.colorModel->setExtColorSpaces(extColorSpaces);
                        });

                    p.formLayout->addRow(ext + ":", hLayout);
                    p.extRows.push_back(hLayout);
                }
            }
            p.formLayout->addRow("Extensions:", p.extAddExtComboBox);
            p.formLayout->addRow(std::string(), p.extAddLayout);
        }

        struct LUTWidget::Private
        {
            std::shared_ptr<models::ColorModel> colorModel;
            std::vector<std::string> files;

            std::shared_ptr<ftk::CheckBox> checkBox;
            std::shared_ptr<ftk::ComboBox> comboBox;
            std::shared_ptr<ftk::ToolButton> menuButton;
            std::shared_ptr<ftk::Menu> menu;

            std::shared_ptr<ftk::Observer<tl::LUTOptions> > optionsObserver;
        };

        void LUTWidget::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<models::ColorModel>& colorModel,
            const std::shared_ptr<ftk::IWidget>& parent)
        {
            ftk::IContainer::_init(context, "djv::ui::LUTWidget", parent);
            FTK_P();

            p.colorModel = colorModel;

            setHStretch(ftk::Stretch::Expanding);
            auto layout = ftk::HorizontalLayout::create(context);
            _setWidget(layout);
            layout->setSpacingRole(ftk::SizeRole::SpacingSmall);

            p.checkBox = ftk::CheckBox::create(context, layout);
            p.checkBox->setTooltip(tooltip("Color/LUT"));
            ftk::setScreenshotTag(p.checkBox, "Color.LUT.Enabled");

            // Both ends of the name: a LUT's says what it is from, what it
            // is to, and which version it is.
            p.comboBox = ftk::ComboBox::create(context, layout);
            p.comboBox->setElide(0, ftk::ElideMode::Middle);
            p.comboBox->setHStretch(ftk::Stretch::Expanding);
            // The menu button is taller.
            p.comboBox->setVAlign(ftk::VAlign::Center);
            ftk::setScreenshotTag(p.comboBox, "Color.LUT.File");

            p.menuButton = createMenuButton(context, layout);
            ftk::setScreenshotTag(p.menuButton, "Color.LUT.Menu");

            p.optionsObserver = ftk::Observer<tl::LUTOptions>::create(
                colorModel->observeLUTOptions(),
                [this](const tl::LUTOptions& value)
                {
                    FTK_P();
                    p.checkBox->setChecked(value.enabled);
                    std::vector<std::string> files;
                    if (!value.fileName.empty())
                    {
                        files = models::getLUTFiles(value.fileName);
                    }
                    if (files != p.files)
                    {
                        p.files = files;
                        std::vector<std::string> names;
                        for (const auto& file : files)
                        {
                            names.push_back(ftk::Path(file).getFileName());
                        }
                        p.comboBox->setItems(names);
                    }
                    const auto i = std::find(p.files.begin(), p.files.end(), value.fileName);
                    if (i != p.files.end())
                    {
                        p.comboBox->setCurrentIndex(static_cast<int>(i - p.files.begin()));
                    }
                    p.comboBox->setTooltip(ftk::Format(tooltip("Color/LUTFile")).
                        arg(value.fileName).
                        arg(getLUTFormats()));
                });

            p.checkBox->setCheckedCallback(
                [colorModel](bool value)
                {
                    auto options = colorModel->getLUTOptions();
                    options.enabled = value;
                    colorModel->setLUTOptions(options);
                });

            p.comboBox->setIndexCallback(
                [this](int value)
                {
                    FTK_P();
                    if (value >= 0 && value < static_cast<int>(p.files.size()))
                    {
                        auto options = p.colorModel->getLUTOptions();
                        options.enabled = true;
                        options.fileName = p.files[value];
                        p.colorModel->setLUTOptions(options);
                    }
                });

            p.menuButton->setPressedCallback(
                [this]
                {
                    _showMenu();
                });
        }

        LUTWidget::LUTWidget() :
            _p(new Private)
        {}

        LUTWidget::~LUTWidget()
        {}

        std::shared_ptr<LUTWidget> LUTWidget::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<models::ColorModel>& colorModel,
            const std::shared_ptr<IWidget>& parent)
        {
            auto out = std::shared_ptr<LUTWidget>(new LUTWidget);
            out->_init(context, colorModel, parent);
            return out;
        }

        void LUTWidget::_showMenu()
        {
            FTK_P();
            // The click on the button of an open menu closes it.
            if (p.menu && p.menu->isOpen())
            {
                p.menu->close();
                return;
            }
            auto context = getContext();
            if (!context)
                return;
            auto colorModel = p.colorModel;
            p.menu = ftk::Menu::create(context);
            auto inverse = ftk::Action::create(
                "Inverse",
                [colorModel](bool value)
                {
                    auto options = colorModel->getLUTOptions();
                    options.direction = value ?
                        tl::LUTDirection::Inverse :
                        tl::LUTDirection::Forward;
                    colorModel->setLUTOptions(options);
                });
            inverse->setTooltip(tooltip("Color/LUTInverse"));
            p.menu->addAction(inverse);
            p.menu->setChecked(
                inverse,
                tl::LUTDirection::Inverse == colorModel->getLUTOptions().direction);
            p.menu->addAction(ftk::Action::create(
                "Choose File...",
                [this]
                {
                    FTK_P();
                    if (auto context = getContext())
                    {
                        chooseLUT(
                            context,
                            getWindow(),
                            p.colorModel,
                            p.colorModel->getLUTOptions().order);
                    }
                }));
            p.menu->addDivider();
            p.menu->addAction(ftk::Action::create(
                "Remove",
                [colorModel]
                {
                    colorModel->setLUTOptions(tl::LUTOptions());
                }));
            p.menu->open(getWindow(), p.menuButton->getGeometry());
        }

        struct LookWidget::Private
        {
            std::shared_ptr<models::ColorModel> colorModel;
            models::OCIOModelData data;
            std::shared_ptr<models::OCIOModel> ocioModel;

            std::shared_ptr<LUTWidget> lutWidget;
            std::shared_ptr<ftk::ComboBox> lookComboBox;
            std::shared_ptr<ftk::ToolButton> lookMenuButton;
            std::shared_ptr<ftk::HorizontalLayout> lookLayout;
            std::shared_ptr<ftk::FormLayout> formLayout;
            std::shared_ptr<ftk::ToolButton> addLUTButton;
            std::shared_ptr<ftk::ToolButton> addLookButton;
            std::shared_ptr<ftk::Menu> menu;

            std::shared_ptr<ftk::Observer<tl::LUTOptions> > lutObserver;
            std::shared_ptr<ftk::Observer<models::OCIOModelData> > dataObserver;
        };

        void LookWidget::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<models::ColorModel>& colorModel,
            const std::shared_ptr<models::OCIOModel>& ocioModel,
            const std::shared_ptr<ftk::IWidget>& parent)
        {
            ftk::IContainer::_init(context, "djv::ui::LookWidget", parent);
            FTK_P();

            p.colorModel = colorModel;
            p.ocioModel = ocioModel;

            auto layout = ftk::VerticalLayout::create(context);
            _setWidget(layout);
            layout->setMarginRole(ftk::SizeRole::Margin);
            layout->setSpacingRole(ftk::SizeRole::SpacingSmall);

            p.formLayout = ftk::FormLayout::create(context, layout);
            p.formLayout->setSpacingRole(ftk::SizeRole::SpacingSmall);

            p.lutWidget = LUTWidget::create(context, colorModel);
            p.formLayout->addRow("LUT:", p.lutWidget);

            p.lookLayout = ftk::HorizontalLayout::create(context);
            p.lookLayout->setHStretch(ftk::Stretch::Expanding);
            p.lookLayout->setSpacingRole(ftk::SizeRole::SpacingSmall);
            p.formLayout->addRow("OCIO look:", p.lookLayout);
            p.lookComboBox = ftk::ComboBox::create(context, p.lookLayout);
            p.lookComboBox->setElide(0, ftk::ElideMode::Middle);
            p.lookComboBox->setHStretch(ftk::Stretch::Expanding);
            p.lookComboBox->setVAlign(ftk::VAlign::Center);
            ftk::setScreenshotTag(p.lookComboBox, "Color.Look.OCIO");
            p.lookMenuButton = createMenuButton(context, p.lookLayout);
            ftk::setScreenshotTag(p.lookMenuButton, "Color.Look.OCIOMenu");

            // The look is a LUT, or with OpenColorIO on, one of the
            // configuration's.
            p.addLUTButton = createAddButton(
                context,
                "Add LUT",
                ftk::Format(tooltip("Color/LUTAdd")).arg(getLUTFormats()),
                layout);
            ftk::setScreenshotTag(p.addLUTButton, "Color.Look.AddLUT");
            p.addLookButton = createAddButton(
                context,
                "Add OCIO Look",
                tooltip("Color/LookAdd"),
                layout);
            ftk::setScreenshotTag(p.addLookButton, "Color.Look.AddOCIO");

            p.lutObserver = ftk::Observer<tl::LUTOptions>::create(
                colorModel->observeLUTOptions(),
                [this](const tl::LUTOptions&)
                {
                    _widgetUpdate();
                });

            p.dataObserver = ftk::Observer<models::OCIOModelData>::create(
                ocioModel->observeData(),
                [this](const models::OCIOModelData& value)
                {
                    _p->data = value;
                    _widgetUpdate();
                });

            // The first look is "None", which is what removing it is.
            p.lookComboBox->setIndexCallback(
                [ocioModel](int value)
                {
                    ocioModel->setLookIndex(value + 1);
                });

            p.lookMenuButton->setPressedCallback(
                [this]
                {
                    FTK_P();
                    // The click on the button of an open menu closes it.
                    if (p.menu && p.menu->isOpen())
                    {
                        p.menu->close();
                        return;
                    }
                    if (auto context = getContext())
                    {
                        auto ocioModel = p.ocioModel;
                        p.menu = ftk::Menu::create(context);
                        p.menu->addAction(ftk::Action::create(
                            "Remove",
                            [ocioModel]
                            {
                                ocioModel->setLookIndex(0);
                            }));
                        p.menu->open(getWindow(), p.lookMenuButton->getGeometry());
                    }
                });

            p.addLUTButton->setClickedCallback(
                [this]
                {
                    if (auto context = getContext())
                    {
                        chooseLUT(
                            context,
                            getWindow(),
                            _p->colorModel,
                            tl::LUTOrder::PreConfig);
                    }
                });
            p.addLookButton->setPressedCallback(
                [this]
                {
                    _showAddMenu();
                });
        }

        LookWidget::LookWidget() :
            _p(new Private)
        {}

        LookWidget::~LookWidget()
        {}

        std::shared_ptr<LookWidget> LookWidget::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<models::ColorModel>& colorModel,
            const std::shared_ptr<models::OCIOModel>& ocioModel,
            const std::shared_ptr<IWidget>& parent)
        {
            auto out = std::shared_ptr<LookWidget>(new LookWidget);
            out->_init(context, colorModel, ocioModel, parent);
            return out;
        }

        void LookWidget::_widgetUpdate()
        {
            FTK_P();
            // A LUT before the configuration is not offered, but it is shown
            // when there is one: from settings, a review, or the command
            // line, or chosen before OpenColorIO was turned on.
            const auto& lut = p.colorModel->getLUTOptions();
            p.addLUTButton->setVisible(!p.data.enabled && lut.fileName.empty());
            p.addLookButton->setVisible(p.data.enabled && 0 == p.data.lookIndex);
            p.addLookButton->setEnabled(p.data.looks.size() > 1);
            const bool lutVisible =
                !lut.fileName.empty() &&
                !models::isCalibration(p.colorModel->getOCIOOptions(), lut);
            const bool lookVisible = p.data.enabled && p.data.lookIndex > 0;
            p.formLayout->setRowVisible(p.lutWidget, lutVisible);
            p.formLayout->setRowVisible(p.lookLayout, lookVisible);
            p.formLayout->setVisible(lutVisible || lookVisible);
            if (!p.data.looks.empty())
            {
                p.lookComboBox->setItems(std::vector<std::string>(
                    p.data.looks.begin() + 1,
                    p.data.looks.end()));
            }
            if (p.data.lookIndex > 0)
            {
                p.lookComboBox->setCurrentIndex(static_cast<int>(p.data.lookIndex) - 1);
            }
        }

        void LookWidget::_showAddMenu()
        {
            FTK_P();
            // The click on the button of an open menu closes it.
            if (p.menu && p.menu->isOpen())
            {
                p.menu->close();
                return;
            }
            auto context = getContext();
            if (!context)
                return;
            p.menu = ftk::Menu::create(context);
            auto ocioModel = p.ocioModel;
            for (size_t i = 1; i < p.data.looks.size(); ++i)
            {
                const int index = static_cast<int>(i);
                p.menu->addAction(ftk::Action::create(
                    p.data.looks[i],
                    [ocioModel, index]
                    {
                        ocioModel->setLookIndex(index);
                    }));
            }
            p.menu->open(getWindow(), p.addLookButton->getGeometry());
        }

        struct AdjustWidget::Private
        {
            std::shared_ptr<ftk::Settings> settings;
            std::shared_ptr<models::ViewportModel> viewportModel;
            // The ones there is a row for, adjusted or not.
            std::set<models::Adjustment> added;

            struct Row
            {
                std::shared_ptr<ftk::FloatEditSlider> slider;
                std::shared_ptr<ftk::ToolButton> menuButton;
                std::shared_ptr<ftk::HorizontalLayout> layout;
            };
            //! The same as the adjustments' values.
            std::vector<Row> rows;
            std::shared_ptr<ftk::FormLayout> formLayout;
            std::shared_ptr<ftk::ToolButton> addButton;
            std::shared_ptr<ftk::Menu> menu;

            //! The histogram the levels are set by, over their rows, of
            //! the viewport's picture while it is in view.
            std::weak_ptr<tl::ui::Viewport> viewport;
            std::shared_ptr<LevelsHistogramWidget> histogram;
            std::shared_ptr<ftk::ToolButton> autoButton;
            std::shared_ptr<ftk::ToolButton> levelsResetButton;
            std::shared_ptr<ftk::VerticalLayout> histogramLayout;
            bool histogramShown = false;
            //! The range of the picture's red, green and blue together.
            std::optional<tl::ImageRange> pictureRange;

            std::shared_ptr<ftk::Observer<tl::DisplayOptions> > optionsObserver;
            std::shared_ptr<ftk::Observer<std::shared_ptr<ftk::Image> > > pictureObserver;
        };

        void AdjustWidget::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<ftk::Settings>& settings,
            const std::shared_ptr<models::ViewportModel>& viewportModel,
            const std::shared_ptr<ftk::IWidget>& parent)
        {
            ftk::IContainer::_init(context, "djv::ui::AdjustWidget", parent);
            FTK_P();

            p.settings = settings;
            p.viewportModel = viewportModel;

            // The exposure is there to begin with: it is the one reached
            // for most.
            std::vector<std::string> names = { models::to_string(models::Adjustment::Exposure) };
            p.settings->getT(models::settingsKeys::colorAdjustments, names);
            for (const auto& name : names)
            {
                models::Adjustment adjustment = models::Adjustment::First;
                if (models::from_string(name, adjustment))
                {
                    p.added.insert(adjustment);
                }
            }

            auto layout = ftk::VerticalLayout::create(context);
            _setWidget(layout);
            layout->setMarginRole(ftk::SizeRole::Margin);
            layout->setSpacingRole(ftk::SizeRole::SpacingSmall);

            // The histogram across the whole width, and Auto under it.
            p.histogramLayout = ftk::VerticalLayout::create(context, layout);
            p.histogramLayout->setSpacingRole(ftk::SizeRole::SpacingSmall);
            p.histogram = LevelsHistogramWidget::create(context, p.histogramLayout);
            p.histogram->setTooltip(tooltip("Color/LevelsHistogram"));
            ftk::setScreenshotTag(p.histogram, "Color.Adjust.Histogram");
            auto levelsButtonsLayout = ftk::HorizontalLayout::create(context, p.histogramLayout);
            levelsButtonsLayout->setSpacingRole(ftk::SizeRole::SpacingSmall);
            p.autoButton = ftk::ToolButton::create(context, "Auto", levelsButtonsLayout);
            p.autoButton->setTooltip(tooltip("Color/LevelsAuto"));
            ftk::setScreenshotTag(p.autoButton, "Color.Adjust.Auto");
            p.levelsResetButton = ftk::ToolButton::create(context, "Reset", levelsButtonsLayout);
            p.levelsResetButton->setTooltip(tooltip("Color/LevelsReset"));
            ftk::setScreenshotTag(p.levelsResetButton, "Color.Adjust.LevelsReset");
            p.histogram->setCallback(
                [viewportModel](const tl::Levels& levels)
                {
                    // Set as they are, and the levels turned on: the
                    // adjustments' values take a change too small for a
                    // slider as none, and a picture's whole range can be
                    // smaller than that.
                    auto options = viewportModel->getDisplayOptions();
                    options.levels.inLow = levels.inLow;
                    options.levels.inHigh = levels.inHigh;
                    options.levels.gamma = levels.gamma;
                    options.levels.enabled = true;
                    viewportModel->setDisplayOptions(options);
                });
            p.histogram->setShownCallback(
                [this](bool value)
                {
                    _p->histogramShown = value;
                    _pictureUpdate();
                });
            p.autoButton->setClickedCallback(
                [this]
                {
                    _levelsAuto();
                });
            p.levelsResetButton->setClickedCallback(
                [this]
                {
                    _levelsReset();
                });

            p.formLayout = ftk::FormLayout::create(context, layout);
            p.formLayout->setSpacingRole(ftk::SizeRole::SpacingSmall);
            const auto& values = models::getAdjustmentValues();
            for (size_t i = 0; i < values.size(); ++i)
            {
                const auto& value = values[i];
                Private::Row row;
                row.layout = ftk::HorizontalLayout::create(context);
                row.layout->setHStretch(ftk::Stretch::Expanding);
                row.layout->setSpacingRole(ftk::SizeRole::SpacingSmall);
                row.slider = ftk::FloatEditSlider::create(context, row.layout);
                row.slider->setRange(value.range);
                row.slider->setDefault(value.defaultValue);
                // A value typed beyond the range extends it.
                row.slider->getModel()->setRangeSoft(true);
                if (models::Adjustment::Hue == value.adjustment)
                {
                    row.slider->setPrecision(0);
                    row.slider->setStep(10.F);
                    row.slider->setLargeStep(60.F);
                }
                // The row's menu has the reset.
                row.slider->setPopupButton(false);
                switch (value.adjustment)
                {
                case models::Adjustment::Exposure:
                    row.slider->setTooltip(tooltip("Color/Exposure"));
                    break;
                case models::Adjustment::SoftClip:
                    row.slider->setTooltip(tooltip("Color/SoftClip"));
                    break;
                default: break;
                }
                ftk::setScreenshotTag(row.slider, "Color.Adjust." + value.name);
                row.slider->setCallback(
                    [viewportModel, i](float v)
                    {
                        auto options = viewportModel->getDisplayOptions();
                        models::setAdjustmentValue(
                            options, models::getAdjustmentValues()[i], v);
                        viewportModel->setDisplayOptions(options);
                    });
                row.menuButton = createMenuButton(context, row.layout);
                ftk::setScreenshotTag(row.menuButton, "Color.Adjust." + value.name + ".Menu");
                row.menuButton->setPressedCallback(
                    [this, i]
                    {
                        _showRowMenu(i);
                    });
                p.formLayout->addRow(value.name + ":", row.layout);
                p.rows.push_back(row);
            }

            p.addButton = createAddButton(context, "Add", tooltip("Color/AdjustAdd"), layout);
            ftk::setScreenshotTag(p.addButton, "Color.Adjust.Add");
            p.addButton->setPressedCallback(
                [this]
                {
                    _showAddMenu();
                });

            p.optionsObserver = ftk::Observer<tl::DisplayOptions>::create(
                viewportModel->observeDisplayOptions(),
                [this](const tl::DisplayOptions& options)
                {
                    FTK_P();
                    const auto& values = models::getAdjustmentValues();
                    for (size_t i = 0; i < values.size(); ++i)
                    {
                        // A value from elsewhere -- the histogram, a
                        // review, a script -- that is beyond the range
                        // extends it, as one that is typed does: kept to
                        // the range it would be written back changed. Put
                        // back to its default, the slider has its own
                        // range again.
                        const float v = values[i].get(options);
                        auto model = p.rows[i].slider->getModel();
                        if (v == values[i].defaultValue && model->getRange() != values[i].range)
                        {
                            model->setRange(values[i].range);
                        }
                        model->setValueSoft(v);
                    }
                    p.histogram->setLevels(options.levels);
                    // What the handles set, back where it was.
                    const tl::Levels defaults;
                    p.levelsResetButton->setEnabled(
                        options.levels.inLow != defaults.inLow ||
                        options.levels.inHigh != defaults.inHigh ||
                        options.levels.gamma != defaults.gamma);
                    // One made some other way, such as by a review that was
                    // opened, has a row as well.
                    const auto added = p.added;
                    for (const auto adjustment : models::getAdjustmentEnums())
                    {
                        if (models::isAdjusted(options, adjustment))
                        {
                            p.added.insert(adjustment);
                        }
                    }
                    if (added != p.added)
                    {
                        _save();
                    }
                    _rowsUpdate();
                });
        }

        AdjustWidget::AdjustWidget() :
            _p(new Private)
        {}

        AdjustWidget::~AdjustWidget()
        {
            FTK_P();
            if (auto viewport = p.viewport.lock())
            {
                viewport->setLevelsPictureSize(ftk::Size2I());
            }
        }

        std::shared_ptr<AdjustWidget> AdjustWidget::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<ftk::Settings>& settings,
            const std::shared_ptr<models::ViewportModel>& viewportModel,
            const std::shared_ptr<IWidget>& parent)
        {
            auto out = std::shared_ptr<AdjustWidget>(new AdjustWidget);
            out->_init(context, settings, viewportModel, parent);
            return out;
        }

        void AdjustWidget::setViewport(const std::shared_ptr<tl::ui::Viewport>& value)
        {
            FTK_P();
            if (auto viewport = p.viewport.lock())
            {
                viewport->setLevelsPictureSize(ftk::Size2I());
            }
            p.viewport = value;
            p.pictureObserver.reset();
            p.pictureRange.reset();
            p.histogram->setHistogram(tl::ImageHistogram());
            if (value)
            {
                p.pictureObserver = ftk::Observer<std::shared_ptr<ftk::Image> >::create(
                    value->observeLevelsPicture(),
                    [this](const std::shared_ptr<ftk::Image>& picture)
                    {
                        FTK_P();
                        // The range of the picture, which the automatic
                        // levels are, and the histogram across it. A value
                        // that stands far apart from the rest, such as a
                        // depth where there is nothing, is not a part of
                        // it, and is counted at the histogram's end.
                        p.pictureRange = tl::getImageColorRange(picture);
                        const tl::ImageRange histogramRange =
                            models::getLevelsHistogramRange(p.pictureRange);
                        p.histogram->setHistogram(tl::getImageHistogram(
                            picture,
                            histogramRange));
                        // The input low and high are written with the
                        // places the picture's values need: two for an
                        // ordinary picture, and more for values that are
                        // all within a hundredth of each other.
                        const int precision = std::clamp(
                            2 - static_cast<int>(std::floor(std::log10(
                                histogramRange.max - histogramRange.min))),
                            2,
                            7);
                        const auto& values = models::getAdjustmentValues();
                        for (size_t i = 0; i < values.size(); ++i)
                        {
                            if ("In low" == values[i].name || "In high" == values[i].name)
                            {
                                p.rows[i].slider->setPrecision(precision);
                            }
                        }
                        p.autoButton->setEnabled(
                            p.pictureRange.has_value() &&
                            p.pictureRange->max > p.pictureRange->min);
                    });
            }
            _pictureUpdate();
        }

        void AdjustWidget::_pictureUpdate()
        {
            FTK_P();
            if (auto viewport = p.viewport.lock())
            {
                // Small: a histogram needs the values and not the detail.
                viewport->setLevelsPictureSize(
                    p.histogramShown ? ftk::Size2I(320, 180) : ftk::Size2I());
            }
        }

        void AdjustWidget::_levelsAuto()
        {
            FTK_P();
            if (!p.pictureRange.has_value() || !(p.pictureRange->max > p.pictureRange->min))
                return;
            auto options = p.viewportModel->getDisplayOptions();
            options.levels.inLow = p.pictureRange->min;
            options.levels.inHigh = p.pictureRange->max;
            options.levels.enabled = true;
            p.viewportModel->setDisplayOptions(options);
        }

        void AdjustWidget::_levelsReset()
        {
            FTK_P();
            // The input low and high and the gamma, which the handles
            // set, and the adjustments they are a part of turned off
            // again where nothing else of them is changed.
            auto options = p.viewportModel->getDisplayOptions();
            const tl::Levels defaults;
            options.levels.inLow = defaults.inLow;
            options.levels.inHigh = defaults.inHigh;
            options.levels.gamma = defaults.gamma;
            for (const auto adjustment : { models::Adjustment::Levels, models::Adjustment::Gamma })
            {
                if (!models::isAdjusted(options, adjustment))
                {
                    models::resetAdjustment(options, adjustment);
                }
            }
            p.viewportModel->setDisplayOptions(options);
        }

        void AdjustWidget::_rowsUpdate()
        {
            FTK_P();
            const auto& values = models::getAdjustmentValues();
            for (size_t i = 0; i < values.size(); ++i)
            {
                p.formLayout->setRowVisible(
                    p.rows[i].layout,
                    p.added.find(values[i].adjustment) != p.added.end());
            }
            p.formLayout->setVisible(!p.added.empty());
            p.histogramLayout->setVisible(
                p.added.find(models::Adjustment::Levels) != p.added.end());
        }

        void AdjustWidget::_save()
        {
            FTK_P();
            std::vector<std::string> names;
            for (const auto adjustment : p.added)
            {
                names.push_back(models::to_string(adjustment));
            }
            p.settings->setT(models::settingsKeys::colorAdjustments, names);
        }

        void AdjustWidget::_showRowMenu(size_t index)
        {
            FTK_P();
            // The click on the button of an open menu closes it.
            if (p.menu && p.menu->isOpen())
            {
                p.menu->close();
                return;
            }
            auto context = getContext();
            if (!context)
                return;
            const auto& value = models::getAdjustmentValues()[index];
            const models::Adjustment adjustment = value.adjustment;
            const std::string name = models::getLabel(adjustment);
            auto viewportModel = p.viewportModel;
            p.menu = ftk::Menu::create(context);
            p.menu->addAction(ftk::Action::create(
                "Reset",
                [viewportModel, index]
                {
                    const auto& value = models::getAdjustmentValues()[index];
                    auto options = viewportModel->getDisplayOptions();
                    if (!models::isAdjusted(options, value.adjustment))
                        return;
                    value.set(options, value.defaultValue);
                    if (!models::isAdjusted(options, value.adjustment))
                    {
                        models::resetAdjustment(options, value.adjustment);
                    }
                    viewportModel->setDisplayOptions(options);
                }));
            // An adjustment with several values is removed whole.
            p.menu->addAction(ftk::Action::create(
                name == value.name ? "Remove" : "Remove " + name,
                [this, adjustment]
                {
                    FTK_P();
                    auto options = p.viewportModel->getDisplayOptions();
                    models::resetAdjustment(options, adjustment);
                    p.viewportModel->setDisplayOptions(options);
                    p.added.erase(adjustment);
                    _save();
                    _rowsUpdate();
                }));
            p.menu->open(getWindow(), p.rows[index].menuButton->getGeometry());
        }

        void AdjustWidget::_showAddMenu()
        {
            FTK_P();
            // The click on the button of an open menu closes it.
            if (p.menu && p.menu->isOpen())
            {
                p.menu->close();
                return;
            }
            auto context = getContext();
            if (!context)
                return;
            p.menu = ftk::Menu::create(context);
            const auto add =
                [this](models::Adjustment adjustment)
                {
                    FTK_P();
                    auto action = ftk::Action::create(
                        models::getLabel(adjustment),
                        [this, adjustment]
                        {
                            _p->added.insert(adjustment);
                            _save();
                            _rowsUpdate();
                        });
                    p.menu->addAction(action);
                    p.menu->setEnabled(action, p.added.find(adjustment) == p.added.end());
                };
            // The ones for a quick look at a picture first.
            add(models::Adjustment::Exposure);
            add(models::Adjustment::Gamma);
            add(models::Adjustment::Saturation);
            add(models::Adjustment::Contrast);
            p.menu->addDivider();
            add(models::Adjustment::Brightness);
            add(models::Adjustment::Offset);
            add(models::Adjustment::Hue);
            add(models::Adjustment::SoftClip);
            add(models::Adjustment::Levels);
            p.menu->open(getWindow(), p.addButton->getGeometry());
        }

        struct ColorDisplayWidget::Private
        {
            std::shared_ptr<models::ColorModel> colorModel;

            std::shared_ptr<ftk::ComboBox> displayComboBox;
            std::shared_ptr<ftk::ComboBox> viewComboBox;
            std::shared_ptr<LUTWidget> lutWidget;
            std::shared_ptr<ftk::FormLayout> formLayout;
            std::shared_ptr<ftk::ToolButton> addButton;

            std::shared_ptr<ftk::Observer<tl::LUTOptions> > lutObserver;
            std::shared_ptr<ftk::Observer<models::OCIOModelData> > dataObserver;
        };

        void ColorDisplayWidget::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<models::ColorModel>& colorModel,
            const std::shared_ptr<models::OCIOModel>& ocioModel,
            const std::shared_ptr<ftk::IWidget>& parent)
        {
            ftk::IContainer::_init(context, "djv::ui::ColorDisplayWidget", parent);
            FTK_P();

            p.colorModel = colorModel;

            p.displayComboBox = ftk::ComboBox::create(context);
            p.displayComboBox->setHStretch(ftk::Stretch::Expanding);
            p.displayComboBox->setTooltip(tooltip("View/ViewportDisplay"));
            ftk::setScreenshotTag(p.displayComboBox, "Color.Display.Display");

            p.viewComboBox = ftk::ComboBox::create(context);
            p.viewComboBox->setHStretch(ftk::Stretch::Expanding);
            p.viewComboBox->setTooltip(tooltip("View/ViewportView"));
            ftk::setScreenshotTag(p.viewComboBox, "Color.Display.View");

            auto layout = ftk::VerticalLayout::create(context);
            _setWidget(layout);
            layout->setMarginRole(ftk::SizeRole::Margin);
            layout->setSpacingRole(ftk::SizeRole::SpacingSmall);
            p.formLayout = ftk::FormLayout::create(context, layout);
            p.formLayout->setSpacingRole(ftk::SizeRole::SpacingSmall);
            p.formLayout->addRow("Display:", p.displayComboBox);
            p.formLayout->addRow("View:", p.viewComboBox);
            p.lutWidget = LUTWidget::create(context, colorModel);
            p.formLayout->addRow("Calibration:", p.lutWidget);
            p.addButton = createAddButton(
                context,
                "Add Calibration LUT",
                tooltip("Color/CalibrationAdd"),
                layout);
            ftk::setScreenshotTag(p.addButton, "Color.Display.Add");

            p.lutObserver = ftk::Observer<tl::LUTOptions>::create(
                colorModel->observeLUTOptions(),
                [this](const tl::LUTOptions& value)
                {
                    FTK_P();
                    const bool calibration = models::isCalibration(
                        p.colorModel->getOCIOOptions(), value);
                    p.formLayout->setRowVisible(p.lutWidget, calibration);
                    p.addButton->setVisible(!calibration);
                    // There is one LUT, here or for the look.
                    p.addButton->setEnabled(value.fileName.empty());
                });

            p.dataObserver = ftk::Observer<models::OCIOModelData>::create(
                ocioModel->observeData(),
                [this](const models::OCIOModelData& value)
                {
                    FTK_P();
                    p.displayComboBox->setItems(value.displays);
                    p.displayComboBox->setCurrentIndex(value.displayIndex);
                    p.viewComboBox->setItems(value.views);
                    p.viewComboBox->setCurrentIndex(value.viewIndex);
                    const bool calibration = models::isCalibration(
                        p.colorModel->getOCIOOptions(),
                        p.colorModel->getLUTOptions());
                    p.formLayout->setRowVisible(p.lutWidget, calibration);
                    p.addButton->setVisible(!calibration);
                });

            p.displayComboBox->setIndexCallback(
                [ocioModel](int index)
                {
                    ocioModel->setDisplayIndex(index);
                });
            p.viewComboBox->setIndexCallback(
                [ocioModel](int index)
                {
                    ocioModel->setViewIndex(index);
                });

            p.addButton->setClickedCallback(
                [this]
                {
                    if (auto context = getContext())
                    {
                        chooseLUT(
                            context,
                            getWindow(),
                            _p->colorModel,
                            tl::LUTOrder::PostConfig);
                    }
                });
        }

        ColorDisplayWidget::ColorDisplayWidget() :
            _p(new Private)
        {}

        ColorDisplayWidget::~ColorDisplayWidget()
        {}

        std::shared_ptr<ColorDisplayWidget> ColorDisplayWidget::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<models::ColorModel>& colorModel,
            const std::shared_ptr<models::OCIOModel>& ocioModel,
            const std::shared_ptr<IWidget>& parent)
        {
            auto out = std::shared_ptr<ColorDisplayWidget>(new ColorDisplayWidget);
            out->_init(context, colorModel, ocioModel, parent);
            return out;
        }
    }
}
