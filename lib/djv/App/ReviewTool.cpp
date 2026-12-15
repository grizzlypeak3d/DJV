// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/App/ReviewTool.h>

#include <djv/UI/Tooltips.h>

#include <djv/App/App.h>
#include <djv/App/MainWindow.h>
#include <djv/App/ReviewActions.h>
#include <djv/Models/AnnotationsModel.h>
#include <djv/Models/DrawModel.h>
#include <djv/Models/FilesModel.h>
#include <djv/Models/MarkersModel.h>
#include <djv/Models/TimeUnitsModel.h>

#include <tlRender/Timeline/Player.h>

#include <ftk/UI/Bellows.h>
#include <ftk/UI/CheckBox.h>
#include <ftk/UI/ColorDot.h>
#include <ftk/UI/ColorSwatch.h>
#include <ftk/UI/ComboBox.h>
#include <ftk/UI/DialogSystem.h>
#include <ftk/UI/FloatEditSlider.h>
#include <ftk/UI/FormLayout.h>
#include <ftk/UI/IntEdit.h>
#include <ftk/UI/IntEditSlider.h>
#include <ftk/UI/IWindow.h>
#include <ftk/UI/ItemButton.h>
#include <ftk/UI/ItemButtonList.h>
#include <ftk/UI/Label.h>
#include <ftk/UI/LineEdit.h>
#include <ftk/UI/RowLayout.h>
#include <ftk/UI/ScreenshotTag.h>
#include <ftk/UI/ScrollWidget.h>
#include <ftk/UI/TextEdit.h>

#include <tlRender/UI/TimeEdit.h>
#include <ftk/UI/ToolBar.h>
#include <ftk/UI/PushButton.h>
#include <ftk/UI/ToolButton.h>

#include <ftk/Core/Format.h>
#include <ftk/Core/String.h>
#include <ftk/Core/Timer.h>

#include <algorithm>
#include <ctime>
#include <stdexcept>
#include <cmath>

namespace djv
{
    namespace app
    {
        namespace
        {
            //! Format an ISO 8601 timestamp for display, e.g.
            //! "2026-07-26T17:22:06Z" -> "26/07/2026 - 19:22" at UTC+2. Falls
            //! back to the raw string if it is not the expected shape.
            //!
            //! Markers are stored in UTC so that a review stays unambiguous
            //! when it travels between time zones, which means the stored
            //! digits are not the ones to show: they must be converted to the
            //! reader's local time, or a marker made at 19:22 reads 17:22.
            std::string formatCreated(const std::string& iso)
            {
                if (iso.size() < 16 || 'T' != iso[10])
                {
                    return iso;
                }
                std::tm tm {};
                try
                {
                    tm.tm_year = std::stoi(iso.substr(0, 4)) - 1900;
                    tm.tm_mon = std::stoi(iso.substr(5, 2)) - 1;
                    tm.tm_mday = std::stoi(iso.substr(8, 2));
                    tm.tm_hour = std::stoi(iso.substr(11, 2));
                    tm.tm_min = std::stoi(iso.substr(14, 2));
                    tm.tm_sec = iso.size() >= 19 ? std::stoi(iso.substr(17, 2)) : 0;
                }
                catch (const std::exception&)
                {
                    return iso;
                }
                // The input is UTC, so interpret it as such rather than with
                // std::mktime, which would apply the local offset a second time.
#if defined(_WIN32)
                const std::time_t t = _mkgmtime(&tm);
#else
                const std::time_t t = timegm(&tm);
#endif
                if (static_cast<std::time_t>(-1) == t)
                {
                    return iso;
                }
                std::tm local {};
#if defined(_WIN32)
                localtime_s(&local, &t);
#else
                localtime_r(&t, &local);
#endif
                char buf[32] = {};
                std::strftime(buf, sizeof(buf), "%d/%m/%Y - %H:%M", &local);
                return std::string(buf);
            }

            //! Whether a marker's span is a single frame.
            bool isSingleFrame(const OTIO_NS::TimeRange& range)
            {
                return range.duration().value() <= 1.0;
            }

            //! Format a range in the current time units, so the labels
            //! read the same as the times on the timeline. A single frame is
            //! one value; a span is both ends, inclusive -- the range reads
            //! as the frames you will see, not as a half-open interval.
            std::string formatRange(
                const OTIO_NS::TimeRange& range,
                const tl::TimeUnitsModel& model)
            {
                if (isSingleFrame(range))
                {
                    return model.getLabel(range.start_time());
                }
                // Frame numbers read as one token; the longer forms need
                // the space.
                const char* separator =
                    tl::TimeUnits::Frames == model.getTimeUnits() ? "-" : " - ";
                return
                    model.getLabel(range.start_time()) +
                    separator +
                    model.getLabel(range.end_time_inclusive());
            }

            //! Whether the marker speaks about the frame being shown.
            bool markerShowing(
                const models::ReviewMarker& marker,
                const std::optional<OTIO_NS::RationalTime>& currentTime)
            {
                return
                    marker.range.has_value() &&
                    currentTime.has_value() &&
                    marker.range->contains(*currentTime);
            }

            //! Soft-wrap text to a column. ftk::Label renders newlines but does
            //! not wrap on its own, so long lines would otherwise overflow.
            std::string wrapText(const std::string& text, size_t columns)
            {
                std::string out;
                size_t lineLength = 0;
                for (const auto& line : ftk::split(text, '\n'))
                {
                    if (!out.empty())
                    {
                        out += "\n";
                        lineLength = 0;
                    }
                    for (const auto& word : ftk::split(line, ' '))
                    {
                        if (lineLength > 0 && lineLength + word.size() + 1 > columns)
                        {
                            out += "\n";
                            lineLength = 0;
                        }
                        else if (lineLength > 0)
                        {
                            out += " ";
                            ++lineLength;
                        }
                        out += word;
                        lineLength += word.size();
                    }
                }
                return out;
            }
        }

        struct ReviewTool::Private
        {
            std::shared_ptr<ftk::ToolButton> addNoteButton;
            std::shared_ptr<ftk::ToolButton> addRangeButton;
            std::shared_ptr<ftk::ToolButton> deleteButton;
            std::shared_ptr<ftk::ItemButtonList> markerListLayout;
            //! The row buttons, by marker identifier, so the highlight can be
            //! moved without rebuilding the list.
            std::map<std::string, std::shared_ptr<ftk::ItemButton> > markerButtons;
            //! The row color dots, by marker identifier, so a color
            //! change can update in place rather than rebuild.
            std::map<std::string, std::shared_ptr<ftk::ColorDot> > swatches;
            //! A list row: the item, what it stands for, and its frames.
            struct RowRef
            {
                std::shared_ptr<ftk::ItemButton> button;
                std::string id;
                std::optional<OTIO_NS::TimeRange> range;
            };
            //! The rows in display order, aligned with the list's items.
            std::vector<RowRef> itemOrder;
            std::vector<models::ReviewMarker> markers;

            std::shared_ptr<ftk::ColorSwatch> colorSwatch;
            std::shared_ptr<ftk::ToolButton> selectButton;
            std::shared_ptr<ftk::ToolButton> penButton;
            std::shared_ptr<ftk::ToolButton> lineButton;
            std::shared_ptr<ftk::ToolButton> arrowButton;
            std::shared_ptr<ftk::ToolButton> rectangleButton;
            std::shared_ptr<ftk::ToolButton> ellipseButton;
            std::shared_ptr<ftk::ToolButton> textButton;
            std::shared_ptr<ftk::ToolButton> eraserButton;
            std::shared_ptr<ftk::IntEditSlider> sizeSlider;
            std::shared_ptr<ftk::IntEditSlider> textSizeSlider;
            std::shared_ptr<ftk::CheckBox> onionSkinCheckBox;
            std::shared_ptr<ftk::IntEdit> onionSkinFramesEdit;
            std::shared_ptr<ftk::ComboBox> onionSkinModeComboBox;
            std::shared_ptr<ftk::CheckBox> constrainCheckBox;
            std::shared_ptr<ftk::CheckBox> textBackgroundCheckBox;
            std::shared_ptr<ftk::ToolButton> undoButton;
            std::shared_ptr<ftk::ToolButton> redoButton;
            std::shared_ptr<ftk::ToolButton> clearDrawingButton;

            std::map<std::string, std::shared_ptr<ftk::Bellows> > bellows;

            //! The marker being edited in place, or empty.
            std::string editingId;
            //! The live in-place editor and its item, for the commit to read
            //! and the scroll to find.
            std::shared_ptr<ftk::TextEdit> editEdit;
            std::shared_ptr<tl::ui::TimeEdit> editStart;
            std::shared_ptr<tl::ui::TimeEdit> editEnd;
            std::shared_ptr<ftk::LineEdit> editName;
            std::shared_ptr<ftk::ItemButton> editItem;
            //! The field of the edit that last had the focus, for a rebuild
            //! to give it back to: the text, the start (or frame), or the
            //! end.
            enum class EditField { Text, Start, End, Name };
            EditField editField = EditField::Text;
            //! Scroll the edited item into view on the next layout, when the
            //! rebuilt list has a geometry to scroll to.
            bool scrollToEdit = false;
            //! The marker newly highlighted, to scroll into view on the next
            //! layout when the list was just rebuilt.
            std::shared_ptr<ftk::ItemButton> scrollToHighlight;
            //! The editor commits when it loses the key focus, deferred a
            //! tick: the loss is reported from inside the editor, and the
            //! commit rebuilds the list that owns it.
            std::shared_ptr<ftk::Timer> commitTimer;
            //! A rebuild from a time edit waits for the next tick: the
            //! edit's own widgets are on the stack, a field in its key
            //! event or an arrow in its tick, and would be destroyed under
            //! it. The edit updates in place until then.
            bool editTimeActive = false;
            std::shared_ptr<ftk::Timer> rebuildTimer;
            std::vector<std::shared_ptr<ftk::Observer<std::string> > > tooltipObservers;

            std::optional<OTIO_NS::RationalTime> currentTime;
            std::shared_ptr<models::TimeUnitsModel> timeUnitsModel;

            std::shared_ptr<tl::Player> player;
            std::optional<OTIO_NS::TimeRange> inOutRange;

            std::shared_ptr<ftk::ListObserver<models::ReviewMarker> > markersObserver;
            std::shared_ptr<ftk::Observer<bool> > timeUnitsObserver;
            std::shared_ptr<ftk::Observer<std::shared_ptr<tl::Player> > > playerObserver;
            std::shared_ptr<ftk::Observer<OTIO_NS::RationalTime> > currentTimeObserver;
            std::shared_ptr<ftk::Observer<OTIO_NS::TimeRange> > inOutRangeObserver;
            std::shared_ptr<ftk::Observer<models::DrawTool> > toolObserver;
            std::shared_ptr<ftk::Observer<bool> > enabledObserver;
            std::shared_ptr<ftk::Observer<ftk::Color4F> > colorObserver;
            std::shared_ptr<ftk::Observer<float> > sizeObserver;
            std::shared_ptr<ftk::Observer<float> > textSizeObserver;
            std::shared_ptr<ftk::Observer<bool> > onionSkinObserver;
            std::shared_ptr<ftk::Observer<int> > onionSkinFramesObserver;
            std::shared_ptr<ftk::Observer<models::OnionSkinMode> > onionSkinModeObserver;
            std::shared_ptr<ftk::Observer<bool> > constrainObserver;
            std::shared_ptr<ftk::Observer<bool> > textBackgroundObserver;
            std::shared_ptr<ftk::Observer<bool> > hasUndoObserver;
            std::shared_ptr<ftk::Observer<bool> > hasRedoObserver;
        };

        void ReviewTool::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<App>& app,
            const std::shared_ptr<MainWindow>& mainWindow,
            const std::shared_ptr<IWidget>& parent)
        {
            IToolWidget::_init(
                context,
                app,
                mainWindow,
                "Review",
                "Review",
                "djv::app::ReviewTool",
                parent);
            FTK_P();

            // The marker times are written through it, and the markers
            // observer below builds the list as it is made: set before it.
            p.timeUnitsModel = app->getTimeUnitsModel();

            // Markers. The list is the bellows content with no margin, so the
            // items run edge to edge.
            // The add buttons live in the bellows title row, so the list
            // reads like the lists elsewhere: + in the header, - on the rows.
            p.addNoteButton = ftk::ToolButton::create(context);
            p.addNoteButton->setIcon("Add");

            p.addRangeButton = ftk::ToolButton::create(context);
            p.addRangeButton->setIcon("FrameInOut");

            // One delete for the list, acting on the focused row, rather
            // than one on every row.
            p.deleteButton = ftk::ToolButton::create(context);
            p.deleteButton->setIcon("Remove");
            p.deleteButton->setTooltip(
                ui::tooltip("Review/DeleteMarker"));
            p.deleteButton->setEnabled(false);
            // The delete takes the key focus like any button. Taking it
            // puts down the row focus, and the target falls back to the
            // marker on the current frame -- the row's own Delete key is
            // the path that acts on a focused row exactly.

            auto markerToolLayout = ftk::HorizontalLayout::create(context);
            markerToolLayout->setSpacingRole(ftk::SizeRole::None);
            p.addNoteButton->setParent(markerToolLayout);
            p.addRangeButton->setParent(markerToolLayout);
            p.deleteButton->setParent(markerToolLayout);

            // The list is the focus unit: one tab stop, a current item the
            // arrows move, and rows that do not take the focus themselves.
            // The current item outlives the focus leaving, so the delete
            // button always has its target.
            // Each marker a card of its own, apart from the others: a note,
            // not a row in a table.
            p.markerListLayout = ftk::ItemButtonList::create(context);
            p.markerListLayout->setMarginRole(ftk::SizeRole::MarginSmall);
            p.markerListLayout->setSpacingRole(ftk::SizeRole::SpacingSmall);

            // Drawing.
            auto drawingWidget = ftk::VerticalLayout::create(context);
            drawingWidget->setMarginRole(ftk::SizeRole::MarginSmall);
            drawingWidget->setSpacingRole(ftk::SizeRole::SpacingSmall);

            auto drawModel = app->getDrawModel();

            auto toolLayout = ftk::HorizontalLayout::create(context, drawingWidget);
            toolLayout->setSpacingRole(ftk::SizeRole::SpacingLarge);

            p.colorSwatch = ftk::ColorSwatch::create(context, toolLayout);
            p.colorSwatch->setEditable(true);
            p.colorSwatch->setSizeRole(ftk::SizeRole::MarginLarge);
            // Centered rather than filling the row: the buttons beside it
            // set the row height, and a filled swatch reads as a rectangle.
            p.colorSwatch->setVAlign(ftk::VAlign::Center);
            p.colorSwatch->setColor(drawModel->getColor());
            p.colorSwatch->setTooltip(ui::tooltip("Review/StrokeColor"));

            // Grouped by space, like the main tool bars: the draw tools, the
            // history, and the clear.
            auto drawToolBar = ftk::ToolBar::create(context, ftk::Orientation::Horizontal, toolLayout);
            drawToolBar->setSpacingRole(ftk::SizeRole::None);
            p.selectButton = ftk::ToolButton::create(context);
            drawToolBar->addWidget(p.selectButton);
            p.selectButton->setIcon("DrawSelect");

            p.penButton = ftk::ToolButton::create(context);
            drawToolBar->addWidget(p.penButton);
            p.penButton->setIcon("DrawTool");
            // Deliberately not checkable: IButton::click() flips its own checked
            // state *after* running the callback, which would invert whatever
            // the model observer had just set. The model stays the only source
            // of truth and the observer drives the highlight.

            p.lineButton = ftk::ToolButton::create(context);
            drawToolBar->addWidget(p.lineButton);
            p.lineButton->setIcon("DrawLine");

            p.arrowButton = ftk::ToolButton::create(context);
            drawToolBar->addWidget(p.arrowButton);
            p.arrowButton->setIcon("DrawArrow");

            p.rectangleButton = ftk::ToolButton::create(context);
            drawToolBar->addWidget(p.rectangleButton);
            p.rectangleButton->setIcon("DrawRectangle");

            p.ellipseButton = ftk::ToolButton::create(context);
            drawToolBar->addWidget(p.ellipseButton);
            p.ellipseButton->setIcon("DrawEllipse");

            p.textButton = ftk::ToolButton::create(context);
            drawToolBar->addWidget(p.textButton);
            p.textButton->setIcon("DrawText");

            p.eraserButton = ftk::ToolButton::create(context);
            drawToolBar->addWidget(p.eraserButton);
            p.eraserButton->setIcon("Eraser");

            // The history and the clear go in the section's title row, as
            // the markers' buttons do, which keeps the tool row to the
            // tools.
            auto drawingToolLayout = ftk::HorizontalLayout::create(context);
            drawingToolLayout->setSpacingRole(ftk::SizeRole::None);
            p.undoButton = ftk::ToolButton::create(context, drawingToolLayout);
            p.undoButton->setIcon("Undo");
            p.redoButton = ftk::ToolButton::create(context, drawingToolLayout);
            p.redoButton->setIcon("Redo");
            p.clearDrawingButton = ftk::ToolButton::create(context, drawingToolLayout);
            p.clearDrawingButton->setIcon("Remove");

            // The two sizes in a form, so their labels line up.
            auto sizeLayout = ftk::FormLayout::create(context, drawingWidget);
            sizeLayout->setSpacingRole(ftk::SizeRole::SpacingSmall);
            // Whole pixels: the sizes are pixels on an HD picture, where a
            // fraction is nothing anyone can see.
            p.sizeSlider = ftk::IntEditSlider::create(context);
            p.sizeSlider->setRange(1, 50);
            p.sizeSlider->setValue(static_cast<int>(std::round(drawModel->getSize())));
            p.sizeSlider->setTooltip(ui::tooltip("Review/StrokeWidth"));
            sizeLayout->addRow("Width:", p.sizeSlider);
            p.textSizeSlider = ftk::IntEditSlider::create(context);
            p.textSizeSlider->setRange(8, 400);
            p.textSizeSlider->setValue(static_cast<int>(std::round(drawModel->getTextSize())));
            p.textSizeSlider->setTooltip(
                ui::tooltip("Review/TextSize"));
            sizeLayout->addRow("Text size:", p.textSizeSlider);

            p.textBackgroundCheckBox = ftk::CheckBox::create(context, "Text background", drawingWidget);
            p.textBackgroundCheckBox->setChecked(drawModel->isTextBackground());
            ftk::setScreenshotTag(p.textBackgroundCheckBox, "Review.TextBackground");

            // The onion skin, and how many frames on either side it shows:
            // frames, or the nearest frames with drawings.
            auto onionSkinLayout = ftk::HorizontalLayout::create(context, drawingWidget);
            onionSkinLayout->setSpacingRole(ftk::SizeRole::SpacingSmall);
            p.onionSkinCheckBox = ftk::CheckBox::create(context, "Onion skin", onionSkinLayout);
            p.onionSkinCheckBox->setChecked(drawModel->isOnionSkin());
            p.onionSkinFramesEdit = ftk::IntEdit::create(context, onionSkinLayout);
            p.onionSkinFramesEdit->setRange(1, models::onionSkinFramesMax);
            p.onionSkinFramesEdit->setValue(drawModel->getOnionSkinFrames());
            p.onionSkinFramesEdit->setTooltip(
                ui::tooltip("Review/OnionSkinFrames"));
            p.onionSkinModeComboBox = ftk::ComboBox::create(
                context,
                models::getOnionSkinModeLabels(),
                onionSkinLayout);
            p.onionSkinModeComboBox->setCurrentIndex(static_cast<int>(drawModel->getOnionSkinMode()));
            p.onionSkinModeComboBox->setTooltip(
                ui::tooltip("Review/OnionSkinMode"));
            p.constrainCheckBox = ftk::CheckBox::create(context, "Constrain shapes", drawingWidget);
            p.constrainCheckBox->setChecked(drawModel->isConstrain());
            ftk::setScreenshotTag(p.constrainCheckBox, "Review.Constrain");

            ftk::setScreenshotTag(p.addNoteButton, "Review.AddNote");
            ftk::setScreenshotTag(p.addRangeButton, "Review.AddRange");
            ftk::setScreenshotTag(p.deleteButton, "Review.Delete");
            ftk::setScreenshotTag(p.selectButton, "Review.Select");
            ftk::setScreenshotTag(p.penButton, "Review.Pen");
            ftk::setScreenshotTag(p.lineButton, "Review.Line");
            ftk::setScreenshotTag(p.arrowButton, "Review.Arrow");
            ftk::setScreenshotTag(p.rectangleButton, "Review.Rectangle");
            ftk::setScreenshotTag(p.ellipseButton, "Review.Ellipse");
            ftk::setScreenshotTag(p.textButton, "Review.Text");
            ftk::setScreenshotTag(p.eraserButton, "Review.Eraser");
            ftk::setScreenshotTag(p.onionSkinCheckBox, "Review.OnionSkin");
            ftk::setScreenshotTag(p.onionSkinFramesEdit, "Review.OnionSkinFrames");
            ftk::setScreenshotTag(p.onionSkinModeComboBox, "Review.OnionSkinMode");
            ftk::setScreenshotTag(p.undoButton, "Review.Undo");
            ftk::setScreenshotTag(p.redoButton, "Review.Redo");
            ftk::setScreenshotTag(p.clearDrawingButton, "Review.ClearDrawing");

            auto layout = ftk::VerticalLayout::create(context);
            layout->setSpacingRole(ftk::SizeRole::Border);
            p.bellows["Drawing"] = ftk::Bellows::create(context, "Drawing", layout);
            p.bellows["Drawing"]->setWidget(drawingWidget);
            p.bellows["Drawing"]->setToolWidget(drawingToolLayout);
            p.bellows["Drawing"]->setOpen(true);
            p.bellows["Markers"] = ftk::Bellows::create(context, "Markers", layout);
            p.bellows["Markers"]->setWidget(p.markerListLayout);
            p.bellows["Markers"]->setToolWidget(markerToolLayout);
            p.bellows["Markers"]->setOpen(true);

            // The tools share one scroll area, so the markers scroll with
            // the panel rather than inside it.
            _setWidget(layout);

            auto appWeak = std::weak_ptr<App>(app);

            // The tooltips come from the actions, where the shortcut
            // bindings are appended (#839). The buttons stay unbound
            // otherwise: see the pen button above for why.
            const auto& reviewActions =
                mainWindow->getReviewActions()->getActions();
            auto bindTooltip = [&p](
                const std::shared_ptr<ftk::IWidget>& widget,
                const std::shared_ptr<ftk::Action>& action)
            {
                p.tooltipObservers.push_back(ftk::Observer<std::string>::create(
                    action->observeTooltip(),
                    [widget](const std::string& value)
                    {
                        widget->setTooltip(value);
                    }));
            };
            bindTooltip(p.addNoteButton, reviewActions.at("AddNote"));
            bindTooltip(p.addRangeButton, reviewActions.at("AddRange"));
            bindTooltip(p.selectButton, reviewActions.at("Select"));
            bindTooltip(p.penButton, reviewActions.at("Draw"));
            bindTooltip(p.lineButton, reviewActions.at("Line"));
            bindTooltip(p.arrowButton, reviewActions.at("Arrow"));
            bindTooltip(p.rectangleButton, reviewActions.at("Rectangle"));
            bindTooltip(p.ellipseButton, reviewActions.at("Ellipse"));
            bindTooltip(p.textButton, reviewActions.at("Text"));
            bindTooltip(p.eraserButton, reviewActions.at("Erase"));
            bindTooltip(p.onionSkinCheckBox, reviewActions.at("OnionSkin"));
            bindTooltip(p.constrainCheckBox, reviewActions.at("Constrain"));
            bindTooltip(p.textBackgroundCheckBox, reviewActions.at("TextBackground"));
            bindTooltip(p.undoButton, reviewActions.at("Undo"));
            bindTooltip(p.redoButton, reviewActions.at("Redo"));
            bindTooltip(p.clearDrawingButton, reviewActions.at("ClearDrawing"));

            p.commitTimer = ftk::Timer::create(context);
            p.rebuildTimer = ftk::Timer::create(context);

            p.colorSwatch->setCallback(
                [appWeak](const ftk::Color4F& value)
                {
                    if (auto app = appWeak.lock())
                    {
                        app->getDrawModel()->setColor(value);
                    }
                });

            // Pen and eraser are the only way in and out of drawing: selecting
            // one turns drawing on, clicking the active one turns it off and
            // gives the left mouse button back to the frame shuttle.
            auto toolClicked = [appWeak](models::DrawTool tool)
            {
                if (auto app = appWeak.lock())
                {
                    auto drawModel = app->getDrawModel();
                    const bool active =
                        drawModel->isEnabled() && drawModel->getTool() == tool;
                    drawModel->setTool(tool);
                    drawModel->setEnabled(!active);
                }
            };
            p.selectButton->setClickedCallback(
                [toolClicked] { toolClicked(models::DrawTool::Select); });
            p.penButton->setClickedCallback(
                [toolClicked] { toolClicked(models::DrawTool::Pen); });
            p.lineButton->setClickedCallback(
                [toolClicked] { toolClicked(models::DrawTool::Line); });
            p.arrowButton->setClickedCallback(
                [toolClicked] { toolClicked(models::DrawTool::Arrow); });
            p.rectangleButton->setClickedCallback(
                [toolClicked] { toolClicked(models::DrawTool::Rectangle); });
            p.ellipseButton->setClickedCallback(
                [toolClicked] { toolClicked(models::DrawTool::Ellipse); });
            p.textButton->setClickedCallback(
                [toolClicked] { toolClicked(models::DrawTool::Text); });
            p.eraserButton->setClickedCallback(
                [toolClicked] { toolClicked(models::DrawTool::Eraser); });

            p.textSizeSlider->setCallback(
                [appWeak](int value)
                {
                    if (auto app = appWeak.lock())
                    {
                        app->getDrawModel()->setTextSize(value);
                    }
                });

            p.onionSkinCheckBox->setCheckedCallback(
                [appWeak](bool value)
                {
                    if (auto app = appWeak.lock())
                    {
                        app->getDrawModel()->setOnionSkin(value);
                    }
                });
            p.onionSkinFramesEdit->setCallback(
                [appWeak](int value)
                {
                    if (auto app = appWeak.lock())
                    {
                        app->getDrawModel()->setOnionSkinFrames(value);
                    }
                });
            p.onionSkinModeComboBox->setIndexCallback(
                [appWeak](int value)
                {
                    if (auto app = appWeak.lock())
                    {
                        app->getDrawModel()->setOnionSkinMode(static_cast<models::OnionSkinMode>(value));
                    }
                });
            p.constrainCheckBox->setCheckedCallback(
                [appWeak](bool value)
                {
                    if (auto app = appWeak.lock())
                    {
                        app->getDrawModel()->setConstrain(value);
                    }
                });
            p.textBackgroundCheckBox->setCheckedCallback(
                [appWeak](bool value)
                {
                    if (auto app = appWeak.lock())
                    {
                        app->getDrawModel()->setTextBackground(value);
                    }
                });

            p.sizeSlider->setCallback(
                [appWeak](int value)
                {
                    if (auto app = appWeak.lock())
                    {
                        app->getDrawModel()->setSize(value);
                    }
                });

            p.undoButton->setClickedCallback(
                [appWeak]
                {
                    if (auto app = appWeak.lock())
                    {
                        app->getAnnotationsModel()->undo();
                    }
                });
            p.redoButton->setClickedCallback(
                [appWeak]
                {
                    if (auto app = appWeak.lock())
                    {
                        app->getAnnotationsModel()->redo();
                    }
                });

            p.clearDrawingButton->setClickedCallback(
                [appWeak]
                {
                    if (auto app = appWeak.lock())
                    {
                        auto player = app->observePlayer()->get();
                        if (player)
                        {
                            std::vector<std::string> ids;
                            for (const auto& i : app->getFilesModel()->getActive())
                            {
                                ids.push_back(i->id);
                            }
                            app->getAnnotationsModel()->clearFrame(
                                ids,
                                player->getCurrentTime());
                        }
                    }
                });

            p.toolObserver = ftk::Observer<models::DrawTool>::create(
                drawModel->observeTool(),
                [this](models::DrawTool)
                {
                    _drawStateUpdate();
                });

            p.enabledObserver = ftk::Observer<bool>::create(
                drawModel->observeEnabled(),
                [this](bool)
                {
                    _drawStateUpdate();
                });

            p.colorObserver = ftk::Observer<ftk::Color4F>::create(
                drawModel->observeColor(),
                [this](const ftk::Color4F& value)
                {
                    _p->colorSwatch->setColor(value);
                });

            p.sizeObserver = ftk::Observer<float>::create(
                drawModel->observeSize(),
                [this](float value)
                {
                    _p->sizeSlider->setValue(static_cast<int>(std::round(value)));
                });

            p.textSizeObserver = ftk::Observer<float>::create(
                drawModel->observeTextSize(),
                [this](float value)
                {
                    _p->textSizeSlider->setValue(static_cast<int>(std::round(value)));
                });

            p.onionSkinObserver = ftk::Observer<bool>::create(
                drawModel->observeOnionSkin(),
                [this](bool value)
                {
                    _p->onionSkinCheckBox->setChecked(value);
                });
            p.onionSkinFramesObserver = ftk::Observer<int>::create(
                drawModel->observeOnionSkinFrames(),
                [this](int value)
                {
                    _p->onionSkinFramesEdit->setValue(value);
                });
            p.onionSkinModeObserver = ftk::Observer<models::OnionSkinMode>::create(
                drawModel->observeOnionSkinMode(),
                [this](models::OnionSkinMode value)
                {
                    _p->onionSkinModeComboBox->setCurrentIndex(static_cast<int>(value));
                });
            p.constrainObserver = ftk::Observer<bool>::create(
                drawModel->observeConstrain(),
                [this](bool value)
                {
                    _p->constrainCheckBox->setChecked(value);
                });
            p.textBackgroundObserver = ftk::Observer<bool>::create(
                drawModel->observeTextBackground(),
                [this](bool value)
                {
                    _p->textBackgroundCheckBox->setChecked(value);
                });

            p.hasUndoObserver = ftk::Observer<bool>::create(
                app->getAnnotationsModel()->observeHasUndo(),
                [this](bool value)
                {
                    _p->undoButton->setEnabled(value);
                });

            p.hasRedoObserver = ftk::Observer<bool>::create(
                app->getAnnotationsModel()->observeHasRedo(),
                [this](bool value)
                {
                    _p->redoButton->setEnabled(value);
                });

            p.addNoteButton->setClickedCallback(
                [this]
                {
                    addNote();
                });

            p.addRangeButton->setClickedCallback(
                [this]
                {
                    addRange();
                });

            p.deleteButton->setClickedCallback(
                [this]
                {
                    _deleteMarker();
                });

            p.markerListLayout->setCurrentCallback(
                [this](int value)
                {
                    FTK_P();
                    // Browsing the feedback is looking at the frames it is
                    // about, so the arrows follow.
                    if (value >= 0 &&
                        value < static_cast<int>(p.itemOrder.size()) &&
                        p.itemOrder[value].range.has_value())
                    {
                        _goToRange(*p.itemOrder[value].range);
                    }
                    _deleteButtonUpdate();
                });
            // Return and the double click are the same gesture: open the
            // marker for editing. The arrows and a single click already go
            // to its frames.
            auto editItem = [this](int value)
                {
                    FTK_P();
                    if (value >= 0 &&
                        value < static_cast<int>(p.itemOrder.size()))
                    {
                        _editMarker(p.itemOrder[value].id);
                    }
                };
            p.markerListLayout->setActivateCallback(editItem);
            p.markerListLayout->setDoubleClickCallback(editItem);
            p.markerListLayout->setDeleteCallback(
                [this](int value)
                {
                    FTK_P();
                    if (value >= 0 &&
                        value < static_cast<int>(p.itemOrder.size()))
                    {
                        _deleteMarkerId(p.itemOrder[value].id, value);
                    }
                });

            p.markersObserver = ftk::ListObserver<models::ReviewMarker>::create(
                app->getMarkersModel()->observeMarkers(),
                [this](const std::vector<models::ReviewMarker>& value)
                {
                    FTK_P();
                    // A color-only change updates the rows in place:
                    // rebuilding would destroy the very swatch whose popup
                    // the user is still picking from.
                    bool colorOnly =
                        !p.markers.empty() &&
                        value.size() == p.markers.size();
                    for (size_t i = 0; colorOnly && i < value.size(); ++i)
                    {
                        models::ReviewMarker recolored = value[i];
                        recolored.color = p.markers[i].color;
                        colorOnly = recolored == p.markers[i];
                    }
                    const bool editOnly = !colorOnly && _editOnly(value);
                    p.markers = value;
                    if (editOnly)
                    {
                        _editUpdate();
                    }
                    else if (p.editTimeActive)
                    {
                        _editUpdate();
                        p.rebuildTimer->start(
                            std::chrono::milliseconds(0),
                            [this]
                            {
                                _markersUpdate();
                            });
                    }
                    else if (colorOnly)
                    {
                        for (const auto& marker : value)
                        {
                            const auto i = p.swatches.find(marker.id);
                            if (i != p.swatches.end())
                            {
                                i->second->setColor(marker.color);
                            }
                        }
                    }
                    else
                    {
                        _markersUpdate();
                    }
                });

            // The labels show times, so they follow the units the timeline
            // shows, and whether its timecode is drop frame.
            // And whether they count from the start.
            p.timeUnitsObserver = ftk::Observer<bool>::create(
                app->getTimeUnitsModel()->observeTimeUnitsChanged(),
                [this](bool)
                {
                    _markersUpdate();
                });

            // The list shows every marker; the playhead moves the highlight.
            p.playerObserver = ftk::Observer<std::shared_ptr<tl::Player> >::create(
                app->observePlayer(),
                [this](const std::shared_ptr<tl::Player>& value)
                {
                    FTK_P();
                    p.player = value;
                    // A marker is anchored to the current frame, so without
                    // media there is nothing to attach it to.
                    p.addNoteButton->setEnabled(value.get());
                    if (value)
                    {
                        p.currentTimeObserver = ftk::Observer<OTIO_NS::RationalTime>::create(
                            value->observeCurrentTime(),
                            [this](const OTIO_NS::RationalTime& value)
                            {
                                _p->currentTime = value;
                                _selectionUpdate();
                            });

                        p.inOutRangeObserver = ftk::Observer<OTIO_NS::TimeRange>::create(
                            value->observeInOutRange(),
                            [this](const OTIO_NS::TimeRange& value)
                            {
                                _p->inOutRange = value;
                                _inOutUpdate();
                            });
                    }
                    else
                    {
                        p.currentTimeObserver.reset();
                        p.inOutRangeObserver.reset();
                        p.currentTime.reset();
                        p.inOutRange.reset();
                        _selectionUpdate();
                        _inOutUpdate();
                    }
                });

            _loadSettings(p.bellows);
        }

        ReviewTool::ReviewTool() :
            _p(new Private)
        {}

        ReviewTool::~ReviewTool()
        {
            _saveSettings(_p->bellows);
        }

        std::shared_ptr<ReviewTool> ReviewTool::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<App>& app,
            const std::shared_ptr<MainWindow>& mainWindow,
            const std::shared_ptr<IWidget>& parent)
        {
            auto out = std::shared_ptr<ReviewTool>(new ReviewTool);
            out->_init(context, app, mainWindow, parent);
            return out;
        }

        void ReviewTool::_drawStateUpdate()
        {
            FTK_P();
            if (auto app = _app.lock())
            {
                auto drawModel = app->getDrawModel();
                const bool enabled = drawModel->isEnabled();
                const models::DrawTool tool = drawModel->getTool();
                p.selectButton->setChecked(enabled && models::DrawTool::Select == tool);
                p.penButton->setChecked(enabled && models::DrawTool::Pen == tool);
                p.lineButton->setChecked(enabled && models::DrawTool::Line == tool);
                p.arrowButton->setChecked(enabled && models::DrawTool::Arrow == tool);
                p.rectangleButton->setChecked(enabled && models::DrawTool::Rectangle == tool);
                p.ellipseButton->setChecked(enabled && models::DrawTool::Ellipse == tool);
                p.textButton->setChecked(enabled && models::DrawTool::Text == tool);
                p.eraserButton->setChecked(enabled && models::DrawTool::Eraser == tool);
            }
        }

        void ReviewTool::_inOutUpdate()
        {
            FTK_P();
            // Adding is only meaningful once the in/out points actually narrow
            // the timeline.
            const bool narrowed =
                p.player &&
                p.inOutRange.has_value() &&
                !tl::compareExact(*p.inOutRange, p.player->getTimeRange());
            p.addRangeButton->setEnabled(narrowed);
        }

        void ReviewTool::addRange()
        {
            FTK_P();
            if (!p.player || !p.inOutRange.has_value())
            {
                return;
            }
            // No dialog and no name: the marker's row is titled by its
            // frames, and words belong in its text -- the editor opens in
            // place, and leaving it empty leaves the bare span. The two add
            // gestures differ only in the span they stamp.
            if (auto app = _app.lock())
            {
                _commitMarker();
                const std::string id = app->getMarkersModel()->add(
                    *p.inOutRange, std::string(), std::string());
                _editMarker(id);
            }
        }

        void ReviewTool::setGeometry(const ftk::Box2I& value)
        {
            IToolWidget::setGeometry(value);
            FTK_P();
            // Deferred from the rebuild: only now does the edited item have a
            // geometry to scroll to.
            if (p.scrollToEdit && p.editItem)
            {
                p.scrollToEdit = false;
                p.scrollToHighlight.reset();
                _scrollTo(p.editItem);
            }
            else if (p.scrollToHighlight)
            {
                const auto item = p.scrollToHighlight;
                p.scrollToHighlight.reset();
                _scrollTo(item);
            }
        }

        void ReviewTool::keyPressEvent(ftk::KeyEvent& event)
        {
            IToolWidget::keyPressEvent(event);
            FTK_P();
            // Return with the command modifier, bubbled up from the marker
            // being edited: keep it. (Escape also commits, by way of the
            // editor releasing the focus.)
            if (!event.accept &&
                p.editEdit &&
                ftk::Key::Return == event.key &&
                static_cast<int>(ftk::commandKeyModifier) == event.modifiers)
            {
                event.accept = true;
                _commitMarker();
            }
        }

        void ReviewTool::keyReleaseEvent(ftk::KeyEvent& event)
        {
            IToolWidget::keyReleaseEvent(event);
        }

        void ReviewTool::addNote()
        {
            FTK_P();
            auto app = _app.lock();
            if (!app)
            {
                return;
            }
            auto player = app->observePlayer()->get();
            if (!player)
            {
                return;
            }
            // Keep whatever was being written before starting the next marker.
            _commitMarker();
            // The marker exists from the moment it is asked for -- a bare
            // frame marker is a flag, the way a bare span is -- and its text
            // is edited in place.
            const OTIO_NS::RationalTime time = player->getCurrentTime();
            const std::string id = app->getMarkersModel()->add(
                OTIO_NS::TimeRange(
                    time,
                    OTIO_NS::RationalTime(1.0, time.rate())),
                std::string(),
                std::string());
            _editMarker(id);
        }

        void ReviewTool::_goToRange(const OTIO_NS::TimeRange& range)
        {
            FTK_P();
            if (!p.player)
            {
                return;
            }
            if (isSingleFrame(range))
            {
                _seekTo(range.start_time());
            }
            else
            {
                // Going to a span narrows the timeline to it: the span is
                // what the marker is about, and the in/out points are how
                // the timeline says "these frames". Going elsewhere is what
                // gives the timeline back.
                p.player->setInOutRange(range);
                p.player->seek(range.start_time());
            }
        }

        std::string ReviewTool::_deleteTarget() const
        {
            FTK_P();
            // The list's current item first: it outlives the focus moving
            // to the delete button itself. Failing that, the marker on the
            // current frame -- what the highlight shows; with several there
            // the first goes, and the button stays enabled for the rest.
            const int current = p.markerListLayout->getCurrent();
            if (current >= 0 &&
                current < static_cast<int>(p.itemOrder.size()))
            {
                return p.itemOrder[current].id;
            }
            for (const auto& row : p.itemOrder)
            {
                if (row.button->isChecked())
                {
                    return row.id;
                }
            }
            return std::string();
        }

        void ReviewTool::_deleteButtonUpdate()
        {
            FTK_P();
            p.deleteButton->setEnabled(!_deleteTarget().empty());
        }

        void ReviewTool::_deleteMarker()
        {
            FTK_P();
            const std::string id = _deleteTarget();
            if (id.empty())
            {
                return;
            }
            size_t index = 0;
            for (size_t i = 0; i < p.itemOrder.size(); ++i)
            {
                if (p.itemOrder[i].id == id)
                {
                    index = i;
                    break;
                }
            }
            _deleteMarkerId(id, static_cast<int>(index));
        }

        void ReviewTool::_deleteMarkerId(const std::string& id, int index)
        {
            FTK_P();
            if (auto app = _app.lock())
            {
                app->getMarkersModel()->remove(id);
            }
            // The current item lands on the neighbour, without following
            // its frames: repeated deletes cull the list without browsing.
            if (!p.itemOrder.empty())
            {
                p.markerListLayout->setCurrent(std::min(
                    index,
                    static_cast<int>(p.itemOrder.size()) - 1));
            }
            _deleteButtonUpdate();
        }

        void ReviewTool::_seekTo(const OTIO_NS::RationalTime& time)
        {
            FTK_P();
            if (!p.player)
            {
                return;
            }
            // Going to feedback wins over a narrower in/out range: with the
            // target outside it, the seek would move the clock into a span
            // the player cannot show.
            if (!p.player->getInOutRange().contains(time))
            {
                p.player->resetInPoint();
                p.player->resetOutPoint();
            }
            p.player->seek(time);
        }

        void ReviewTool::_editMarker(const std::string& id)
        {
            FTK_P();
            if (id == p.editingId)
            {
                return;
            }
            _commitMarker();
            p.editingId = id;
            p.editField = Private::EditField::Text;
            // The editor is in the list: with the section closed, adding a
            // marker looks like it did nothing (#927).
            p.bellows["Markers"]->setOpen(true);
            _markersUpdate();
        }

        void ReviewTool::_commitMarker()
        {
            FTK_P();
            if (!p.editEdit)
            {
                return;
            }
            const std::string text = ftk::join(p.editEdit->getText(), '\n');
            const std::string id = p.editingId;
            // Clear the state before touching the model: the model observer
            // rebuilds the list, and must not find a half-finished edit.
            p.editingId.clear();
            p.editEdit.reset();
            p.editStart.reset();
            p.editEnd.reset();
            p.editName.reset();
            p.editItem.reset();
            if (auto app = _app.lock())
            {
                if (!id.empty())
                {
                    // Emptied text is kept as emptied: a bare marker is a
                    // flag, not a mistake.
                    app->getMarkersModel()->update(id, text);
                }
            }
            // An unchanged edit does not move the model, so rebuild by hand;
            // the extra rebuild after a model change is harmless.
            _markersUpdate();
        }

        void ReviewTool::_editFocus(
            const std::shared_ptr<ftk::TextEdit>& editor,
            bool value)
        {
            FTK_P();
            if (!editor || editor != p.editEdit)
            {
                return;
            }
            if (value)
            {
                // Focus came back before the deferred commit fired.
                p.commitTimer->stop();
                return;
            }
            // Commit on the next tick: the loss is reported from inside the
            // editor, and the commit rebuilds the list that owns it.
            auto weak = std::weak_ptr<ReviewTool>(
                std::dynamic_pointer_cast<ReviewTool>(shared_from_this()));
            std::weak_ptr<ftk::TextEdit> editWeak(editor);
            p.commitTimer->start(
                std::chrono::milliseconds(0),
                [weak, editWeak]
                {
                    if (auto widget = weak.lock())
                    {
                        if (auto editor = editWeak.lock())
                        {
                            // Still in the edit: moved from the text to
                            // its time, or back. A press inside it, on a
                            // time's arrows or between the fields, takes
                            // the focus from them without leaving it: the
                            // focus goes back.
                            if (editor == widget->_p->editEdit &&
                                !widget->_editHasFocus())
                            {
                                if (widget->_editPressed())
                                {
                                    widget->_editTakeFocus(widget->_editFieldAtCursor());
                                }
                                else
                                {
                                    widget->_commitMarker();
                                }
                            }
                        }
                    }
                });
        }

        bool ReviewTool::_editPressed()
        {
            FTK_P();
            auto window = getWindow();
            return
                window &&
                p.editItem &&
                !window->isLastPressKey() &&
                ftk::contains(p.editItem->getGeometry(), window->getCursorPos());
        }

        bool ReviewTool::_editOnly(const std::vector<models::ReviewMarker>& value) const
        {
            FTK_P();
            if (p.editingId.empty() || !p.editEdit || value.size() != p.markers.size())
            {
                return false;
            }
            // The end field is there or not by the range: a change to that
            // is a rebuild.
            for (size_t i = 0; i < value.size(); ++i)
            {
                const models::ReviewMarker& prev = p.markers[i];
                if (value[i].id != prev.id)
                {
                    return false;
                }
                if (value[i].id != p.editingId)
                {
                    if (!(value[i] == prev))
                    {
                        return false;
                    }
                    continue;
                }
                if (value[i].range.has_value() != prev.range.has_value() ||
                    (prev.range.has_value() &&
                        isSingleFrame(*value[i].range) != isSingleFrame(*prev.range)))
                {
                    return false;
                }
                models::ReviewMarker edited = value[i];
                edited.range = prev.range;
                edited.text = prev.text;
                edited.name = prev.name;
                if (!(edited == prev))
                {
                    return false;
                }
            }
            return true;
        }

        void ReviewTool::_editUpdate()
        {
            FTK_P();
            const auto i = std::find_if(
                p.markers.begin(),
                p.markers.end(),
                [&p](const models::ReviewMarker& marker) { return marker.id == p.editingId; });
            if (i == p.markers.end())
            {
                return;
            }
            // The text is the editor's already, and the header does not show
            // the frames while they are edited.
            if (i->range.has_value())
            {
                const OTIO_NS::TimeRange& range = *i->range;
                if (p.editStart)
                {
                    p.editStart->setValue(range.start_time());
                }
                if (p.editEnd)
                {
                    p.editEnd->setValue(range.end_time_inclusive());
                }
            }
            _selectionUpdate();
        }

        std::optional<int> ReviewTool::_editFieldAtCursor()
        {
            FTK_P();
            std::optional<int> out;
            if (auto window = getWindow())
            {
                const ftk::V2I& pos = window->getCursorPos();
                if (p.editStart && ftk::contains(p.editStart->getGeometry(), pos))
                {
                    out = static_cast<int>(Private::EditField::Start);
                }
                else if (p.editEnd && ftk::contains(p.editEnd->getGeometry(), pos))
                {
                    out = static_cast<int>(Private::EditField::End);
                }
            }
            return out;
        }

        void ReviewTool::_editTakeFocus(const std::optional<int>& field)
        {
            // Given back, not newly taken: the time fields keep their text
            // unselected, as it was.
            FTK_P();
            if (field.has_value())
            {
                p.editField = static_cast<Private::EditField>(*field);
            }
            switch (p.editField)
            {
            case Private::EditField::Start:
                if (p.editStart)
                {
                    p.editStart->setSelectAllOnFocus(false);
                    p.editStart->takeKeyFocus();
                    p.editStart->setSelectAllOnFocus(true);
                    return;
                }
                break;
            case Private::EditField::Name:
                if (p.editName)
                {
                    p.editName->takeKeyFocus();
                    return;
                }
                break;
            case Private::EditField::End:
                if (p.editEnd)
                {
                    p.editEnd->setSelectAllOnFocus(false);
                    p.editEnd->takeKeyFocus();
                    p.editEnd->setSelectAllOnFocus(true);
                    return;
                }
                break;
            default: break;
            }
            if (p.editEdit)
            {
                p.editEdit->takeKeyFocus();
            }
        }

        bool ReviewTool::_editHasFocus()
        {
            FTK_P();
            auto window = getWindow();
            auto item = p.editItem;
            if (!window || !item)
            {
                return false;
            }
            for (auto widget = window->getKeyFocus(); widget; widget = widget->getParent())
            {
                if (widget == item)
                {
                    return true;
                }
            }
            return false;
        }

        void ReviewTool::_editTime(
            const std::string& id,
            const OTIO_NS::RationalTime& value,
            bool start)
        {
            FTK_P();
            auto app = _app.lock();
            const auto i = std::find_if(
                p.markers.begin(),
                p.markers.end(),
                [&id](const models::ReviewMarker& marker) { return marker.id == id; });
            if (!app || i == p.markers.end() || !i->range.has_value())
            {
                return;
            }
            // Kept to the timeline's frames.
            std::optional<OTIO_NS::TimeRange> bounds;
            if (p.player)
            {
                bounds = p.player->getTimeRange();
            }
            const OTIO_NS::TimeRange out = models::moveMarkerRange(*i->range, value, start, bounds);
            // What was typed so far stays, with the marker still open.
            p.editTimeActive = true;
            if (p.editEdit)
            {
                app->getMarkersModel()->update(id, ftk::join(p.editEdit->getText(), '\n'));
            }
            app->getMarkersModel()->setRange(id, out);
            p.editTimeActive = false;
            // The fields show the range as it is, where it was stopped.
            _editUpdate();
            // Showing where it went.
            _seekTo(out.start_time());
        }

        void ReviewTool::_markerClicked(const std::string& id)
        {
            FTK_P();
            if (id == p.editingId)
            {
                return;
            }
            const auto i = std::find_if(
                p.markers.begin(),
                p.markers.end(),
                [&id](const models::ReviewMarker& value) { return value.id == id; });
            if (i == p.markers.end())
            {
                return;
            }
            for (size_t j = 0; j < p.itemOrder.size(); ++j)
            {
                if (p.itemOrder[j].id == id)
                {
                    p.markerListLayout->setCurrent(static_cast<int>(j));
                    break;
                }
            }
            // A click goes to the marker's frames -- a span narrows the
            // timeline to itself on the way. Nowhere to go for a marker
            // about no frame in particular, which still becomes the current
            // item. Editing is the double click.
            if (i->range.has_value() && p.player)
            {
                _goToRange(*i->range);
                // The keyboard continues from here: the arrows walk on
                // without a trip through the tab order.
                p.markerListLayout->takeKeyFocus();
            }
            _deleteButtonUpdate();
        }

        void ReviewTool::_markersUpdate()
        {
            FTK_P();
            p.rebuildTimer->stop();
            // The current item survives the rebuild by identifier.
            std::string currentId;
            const int current = p.markerListLayout->getCurrent();
            if (current >= 0 && current < static_cast<int>(p.itemOrder.size()))
            {
                currentId = p.itemOrder[current].id;
            }
            // Where the focus is in the edit, to give the rebuilt one: the
            // field with it, or the one it is moving to (the field it leaves
            // commits its time, which can move the marker past another), or
            // with none the field pressed or last used. A fresh edit starts
            // in the text. Focus outside the edit stays there.
            bool editFocus = false;
            std::optional<int> editFocusField;
            if (!p.editingId.empty())
            {
                editFocus = true;
                std::shared_ptr<ftk::IWidget> focus;
                if (auto window = getWindow())
                {
                    focus = window->getKeyFocus();
                }
                if (p.editItem && focus)
                {
                    editFocus = false;
                    for (auto widget = focus; widget; widget = widget->getParent())
                    {
                        if (p.editStart && widget == p.editStart)
                        {
                            editFocusField = static_cast<int>(Private::EditField::Start);
                        }
                        else if (p.editEnd && widget == p.editEnd)
                        {
                            editFocusField = static_cast<int>(Private::EditField::End);
                        }
                        else if (p.editName && widget == p.editName)
                        {
                            editFocusField = static_cast<int>(Private::EditField::Name);
                        }
                        else if (widget == p.editEdit)
                        {
                            editFocusField = static_cast<int>(Private::EditField::Text);
                        }
                        if (widget == p.editItem)
                        {
                            editFocus = true;
                            break;
                        }
                    }
                }
                else if (p.editItem && _editPressed())
                {
                    editFocusField = _editFieldAtCursor();
                }
            }
            // Let go of any editor before the clear destroys it, so the focus
            // loss it reports on the way out finds nothing left to commit.
            p.editEdit.reset();
            p.editStart.reset();
            p.editEnd.reset();
            p.editName.reset();
            p.editItem.reset();
            p.markerListLayout->clear();
            p.markerButtons.clear();
            p.swatches.clear();
            p.itemOrder.clear();
            auto context = getContext();
            if (!context)
            {
                return;
            }

            // Every marker, so the panel reads as the review's feedback
            // rather than one frame's -- browsing beats following bread
            // crumbs. The model keeps the list in time order, with the
            // markers about no frame in particular first: they speak about
            // the whole review.
            const std::vector<models::ReviewMarker>& value = p.markers;
            if (value.empty())
            {
                // Without this the section is silently empty, which reads as a
                // bug rather than as "nothing to say yet".
                auto label = ftk::Label::create(
                    context,
                    "No markers yet.",
                    p.markerListLayout);
                label->setMarginRole(ftk::SizeRole::MarginSmall);
                label->setTextRole(ftk::ColorRole::TextDisabled);
                _deleteButtonUpdate();
                return;
            }

            auto appWeak = _app;
            std::weak_ptr<ReviewTool> weak(
                std::dynamic_pointer_cast<ReviewTool>(shared_from_this()));
            for (const auto& marker : value)
            {
                // The whole marker is one item button: the marker is what the
                // click selects, not one widget inside it.
                auto button = ftk::ItemButton::create(context, p.markerListLayout);
                button->setButtonRole(ftk::ColorRole::Base);
                button->setCornerRadiusRole(ftk::SizeRole::CornerRadius);
                const bool hasRange = marker.range.has_value();
                const bool editing =
                    !marker.id.empty() && marker.id == p.editingId;
                if (!editing)
                {
                    button->setTooltip(hasRange ?
                        (isSingleFrame(*marker.range) ?
                            ui::tooltip("Review/MarkerFrame") :
                            ui::tooltip("Review/MarkerFrames")) :
                        ui::tooltip("Review/MarkerEdit"));
                }
                const std::string id = marker.id;
                button->setClickedCallback(
                    [weak, id]
                    {
                        if (auto widget = weak.lock())
                        {
                            widget->_markerClicked(id);
                        }
                    });
                if (!marker.id.empty())
                {
                    // Tagged by position in the list, the order a capture
                    // step sees them in.
                    ftk::setScreenshotTag(
                        button,
                        ftk::Format("Review.Marker{0}").arg(p.itemOrder.size()));
                    p.markerButtons[marker.id] = button;
                    p.itemOrder.push_back({ button, marker.id, marker.range });
                }
                // The list is the focus unit; the rows are not tab stops.
                button->setAcceptsKeyFocus(false);

                // One margin around the whole marker, carried by the card,
                // so the header and the text sit evenly inside the item.
                auto card = ftk::VerticalLayout::create(context);
                card->setMarginRole(ftk::SizeRole::MarginSmall);
                card->setSpacingRole(ftk::SizeRole::SpacingTool);
                button->setWidget(card);

                auto header = ftk::HorizontalLayout::create(context, card);
                header->setSpacingRole(ftk::SizeRole::SpacingSmall);

                // The marker's color, editable in place as a small dot --
                // quieter than a swatch in a list of many. The dot takes
                // the click itself, so choosing a color does not read as
                // clicking the row.
                if (!marker.id.empty())
                {
                    auto swatch = ftk::ColorDot::create(context, header);
                    p.swatches[marker.id] = swatch;
                    swatch->setColor(marker.color);
                    swatch->setEditable(true);
                    // The row is the focus unit in this list; the dot acts
                    // like the header delete button and stays out of the
                    // tab order. After setEditable, which opts in.
                    swatch->setAcceptsKeyFocus(false);
                    swatch->setVAlign(ftk::VAlign::Center);
                    swatch->setTooltip(ui::tooltip("Review/MarkerColor"));
                    swatch->setCallback(
                        [weak, id](const ftk::Color4F& value)
                        {
                            if (auto widget = weak.lock())
                            {
                                if (auto app = widget->_app.lock())
                                {
                                    app->getMarkersModel()->updateColor(id, value);
                                }
                            }
                        });
                }

                // Being edited, a marker's frames are its time fields, in the
                // header in place of the frames label or title.
                const bool editingTimes = editing && hasRange;
                // First, where an unnamed marker shows its frames, so they
                // stay put when it opens.
                std::shared_ptr<ftk::HorizontalLayout> headerTimes;
                if (editingTimes)
                {
                    headerTimes = ftk::HorizontalLayout::create(context, header);
                    headerTimes->setSpacingRole(ftk::SizeRole::SpacingSmall);
                    headerTimes->setVAlign(ftk::VAlign::Center);
                }
                // The header is where and when: the frames, and the date.
                // The name is on a row of its own below, with the text,
                // edited or not, so nothing moves when the marker opens.
                if (editingTimes)
                {
                    auto spacer = ftk::Label::create(context, header);
                    spacer->setHStretch(ftk::Stretch::Expanding);
                }
                else
                {
                    // The frames' own times, as the time counter shows them,
                    // where the player's are not those: a sequence read
                    // with its missing frames left out.
                    OTIO_NS::TimeRange shown;
                    if (hasRange)
                    {
                        shown = *marker.range;
                        auto app = _app.lock();
                        if (app && !p.timeUnitsModel->isStartAtZero())
                        {
                            shown = app->getMarkersModel()->getTimeMap().toMedia(shown);
                        }
                    }
                    auto framesLabel = ftk::Label::create(
                        context,
                        hasRange ?
                            formatRange(shown, *p.timeUnitsModel) :
                            std::string("No frame"),
                        header);
                    framesLabel->setMarginRole(ftk::SizeRole::LabelPad, ftk::SizeRole::None);
                    framesLabel->setVAlign(ftk::VAlign::Center);
                    framesLabel->setHStretch(ftk::Stretch::Expanding);
                }

                if (!marker.created.empty())
                {
                    auto createdLabel = ftk::Label::create(
                        context, formatCreated(marker.created), header);
                    createdLabel->setMarginRole(ftk::SizeRole::LabelPad, ftk::SizeRole::None);
                    createdLabel->setTextRole(ftk::ColorRole::TextDisabled);
                    createdLabel->setVAlign(ftk::VAlign::Center);
                }

                if (editing)
                {
                    // Where it is, edited with what it says: typing a time
                    // moves this marker, the one open, keeping its length;
                    // a range's end makes it longer or shorter. In the header,
                    // above the text, so Escape in the text, which moves the
                    // focus on, moves it out of the marker and keeps it. No
                    // labels, for the room: the tooltips say which is which.
                    p.editStart.reset();
                    p.editEnd.reset();
                    auto app = _app.lock();
                    if (headerTimes && app)
                    {
                        const OTIO_NS::TimeRange range = *marker.range;
                        auto timeLayout = headerTimes;
                        const bool single = isSingleFrame(range);
                        p.editStart = tl::ui::TimeEdit::create(
                            context, app->getTimeUnitsModel(), timeLayout);
                        p.editStart->setValue(range.start_time());
                        p.editStart->setTooltip(single ?
                            ui::tooltip("Review/MarkerStartFrame") :
                            ui::tooltip("Review/MarkerStart"));
                        ftk::setScreenshotTag(p.editStart, "Review.MarkerStart");
                        if (!single)
                        {
                            p.editEnd = tl::ui::TimeEdit::create(
                                context, app->getTimeUnitsModel(), timeLayout);
                            p.editEnd->setValue(range.end_time_inclusive());
                            p.editEnd->setTooltip(ui::tooltip("Review/MarkerEnd"));
                            ftk::setScreenshotTag(p.editEnd, "Review.MarkerEnd");
                        }
                        for (const auto& edit : { p.editStart, p.editEnd })
                        {
                            if (!edit)
                                continue;
                            // Wide enough for any frame of the timeline, so
                            // a long one's frames are not cut off (#959).
                            if (p.player)
                            {
                                edit->setRange(p.player->getTimeRange());
                            }
                            // Shown and typed as the frames' own times, as
                            // the time counter is.
                            const tl::MediaTimeMap map = app->getMarkersModel()->getTimeMap();
                            if (!map.isIdentity())
                            {
                                tl::ui::TimeMap timeMap;
                                timeMap.toMedia = [map](const OTIO_NS::RationalTime& value)
                                {
                                    return map.toMedia(value);
                                };
                                timeMap.fromMedia = [map](const OTIO_NS::RationalTime& value)
                                {
                                    return map.fromMedia(value);
                                };
                                edit->setTimeMap(timeMap);
                            }
                            const bool start = edit == p.editStart;
                            edit->setCallback(
                                [weak, id, start](const OTIO_NS::RationalTime& value)
                                {
                                    if (auto widget = weak.lock())
                                    {
                                        widget->_editTime(id, value, start);
                                    }
                                });
                            edit->setFocusCallback(
                                [weak, start](bool value)
                                {
                                    if (auto widget = weak.lock())
                                    {
                                        if (value)
                                        {
                                            widget->_p->editField = start ?
                                                Private::EditField::Start :
                                                Private::EditField::End;
                                        }
                                        widget->_editFocus(widget->_p->editEdit, value);
                                    }
                                });
                        }
                    }

                    // The name, above the text: what the marker says. Kept
                    // as it is typed, on Return or leaving the field.
                    p.editName = ftk::LineEdit::create(context, card);
                    p.editName->setText(marker.name);
                    p.editName->setFont(ftk::FontType::Bold);
                    p.editName->setPlaceholder("Name");
                    p.editName->setHStretch(ftk::Stretch::Expanding);
                    p.editName->setTooltip(ui::tooltip("Review/MarkerName"));
                    ftk::setScreenshotTag(p.editName, "Review.MarkerName");
                    p.editName->setCallback(
                        [weak, id](const std::string& value)
                        {
                            if (auto widget = weak.lock())
                            {
                                if (auto app = widget->_app.lock())
                                {
                                    app->getMarkersModel()->setName(id, value);
                                }
                            }
                        });
                    p.editName->setFocusCallback(
                        [weak](bool value)
                        {
                            if (auto widget = weak.lock())
                            {
                                if (value)
                                {
                                    widget->_p->editField = Private::EditField::Name;
                                }
                                widget->_editFocus(widget->_p->editEdit, value);
                            }
                        });

                    // Written and edited in place. The marker keeps itself
                    // when the editor loses the focus, or on Command-Return
                    // where the key bubbles to.
                    p.editEdit = ftk::TextEdit::create(context, card);
                    p.editEdit->setSizeHintRole(ftk::SizeRole::ScrollAreaSmall);
                    p.editEdit->setText(ftk::split(marker.text, '\n'));
                    std::weak_ptr<ftk::TextEdit> editWeak(p.editEdit);
                    p.editEdit->setFocusCallback(
                        [weak, editWeak](bool value)
                        {
                            if (auto widget = weak.lock())
                            {
                                if (value)
                                {
                                    widget->_p->editField = Private::EditField::Text;
                                }
                                widget->_editFocus(editWeak.lock(), value);
                            }
                        });
                    ftk::setScreenshotTag(p.editEdit, "Review.MarkerEdit");

                    p.editItem = button;
                    // Its fields take the hover; the item highlighting as
                    // the mouse crosses between them flashes.
                    button->setMouseHighlight(false);
                    p.scrollToEdit = true;
                }
                else
                {
                    if (!marker.name.empty())
                    {
                        auto nameLabel = ftk::Label::create(context, marker.name, card);
                        nameLabel->setFont(ftk::FontType::Bold);
                        nameLabel->setMarginRole(ftk::SizeRole::LabelPad, ftk::SizeRole::None);
                        nameLabel->setAlign(ftk::HAlign::Left, ftk::VAlign::Top);
                    }
                    if (!marker.text.empty())
                    {
                        auto textLabel = ftk::Label::create(context, wrapText(marker.text, 40), card);
                        textLabel->setMarginRole(ftk::SizeRole::LabelPad, ftk::SizeRole::None);
                        textLabel->setAlign(ftk::HAlign::Left, ftk::VAlign::Top);
                    }
                }
            }
            for (size_t i = 0; i < p.itemOrder.size(); ++i)
            {
                if (p.itemOrder[i].id == currentId)
                {
                    p.markerListLayout->setCurrent(static_cast<int>(i));
                    break;
                }
            }
            if (editFocus)
            {
                _editTakeFocus(editFocusField);
            }
            _selectionUpdate();
        }

        void ReviewTool::_selectionUpdate()
        {
            FTK_P();
            // Highlight the markers about the frame being shown, and bring
            // the first one newly highlighted into view, so the list follows
            // next and previous marker and playback (#933). Only a change
            // scrolls: a list scrolled by hand is left where it is while the
            // same marker stays highlighted.
            std::shared_ptr<ftk::ItemButton> scrollTo;
            for (const auto& marker : p.markers)
            {
                const auto i = p.markerButtons.find(marker.id);
                if (i != p.markerButtons.end())
                {
                    const bool showing = markerShowing(marker, p.currentTime);
                    if (showing && !i->second->isChecked() && !scrollTo)
                    {
                        scrollTo = i->second;
                    }
                    i->second->setChecked(showing);
                }
            }
            if (scrollTo)
            {
                // A list just rebuilt has no geometry yet.
                if (scrollTo->getGeometry().isValid())
                {
                    _scrollTo(scrollTo);
                }
                else
                {
                    p.scrollToHighlight = scrollTo;
                }
            }
            _deleteButtonUpdate();
        }

        void ReviewTool::_scrollTo(const std::shared_ptr<ftk::IWidget>& widget)
        {
            // The scroll area belongs to the widget holding the tools.
            if (auto scrollWidget = getParentT<ftk::ScrollWidget>())
            {
                if (const auto& content = scrollWidget->getWidget())
                {
                    const ftk::Box2I& g = widget->getGeometry();
                    scrollWidget->scrollTo(ftk::Box2I(
                        g.min - content->getGeometry().min,
                        g.size()));
                }
            }
        }
    }
}
