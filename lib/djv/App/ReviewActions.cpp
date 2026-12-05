// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/App/ReviewActions.h>

#include <djv/UI/Tooltips.h>

#include <djv/App/App.h>
#include <djv/App/MainWindow.h>
#include <djv/Models/AnnotationsModel.h>
#include <djv/Models/DrawModel.h>
#include <djv/Models/FilesModel.h>
#include <djv/Models/MarkersModel.h>

#include <tlRender/Timeline/Player.h>

namespace djv
{
    namespace app
    {
        struct ReviewActions::Private
        {
            bool hasPlayer = false;
            bool hasMarkers = false;
            bool hasMarkerItems = false;
            //! Whether the in/out points narrow the timeline: adding a range
            //! marker is only meaningful when they do.
            bool narrowed = false;

            std::shared_ptr<ftk::ListObserver<std::shared_ptr<models::FilesModelItem> > > filesObserver;
            std::shared_ptr<ftk::Observer<models::DrawTool> > toolObserver;
            std::shared_ptr<ftk::Observer<bool> > enabledObserver;
            std::shared_ptr<ftk::Observer<bool> > onionSkinObserver;
            std::shared_ptr<ftk::Observer<bool> > constrainObserver;
            std::shared_ptr<ftk::Observer<bool> > textBackgroundObserver;
            std::shared_ptr<ftk::Observer<bool> > hasUndoObserver;
            std::shared_ptr<ftk::Observer<bool> > hasRedoObserver;
            std::shared_ptr<ftk::ListObserver<int> > markersObserver;
            std::shared_ptr<ftk::ListObserver<models::ReviewMarker> > markerItemsObserver;
            std::shared_ptr<ftk::Observer<std::shared_ptr<tl::Player> > > playerObserver;
            std::shared_ptr<ftk::Observer<OTIO_NS::TimeRange> > inOutObserver;
        };

        void ReviewActions::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<App>& app,
            const std::shared_ptr<MainWindow>& mainWindow)
        {
            IActions::_init(context, app, "Review");
            FTK_P();

            // Register the commands.
            auto appWeak = std::weak_ptr<App>(app);
            _addCommand(
                "Open",
                ui::tooltip("Review/Open"),
                [appWeak](const nlohmann::json&)
                {
                    if (auto app = appWeak.lock())
                    {
                        app->openReviewDialog();
                    }
                });

            _addCommand(
                "Save",
                ui::tooltip("Review/Save"),
                [appWeak](const nlohmann::json&)
                {
                    if (auto app = appWeak.lock())
                    {
                        app->saveReview();
                    }
                });

            _addCommand(
                "SaveAs",
                ui::tooltip("Review/SaveAs"),
                [appWeak](const nlohmann::json&)
                {
                    if (auto app = appWeak.lock())
                    {
                        app->saveReviewAs();
                    }
                });

            _addCommand(
                "Import",
                ui::tooltip("Review/Import"),
                [appWeak](const nlohmann::json&)
                {
                    if (auto app = appWeak.lock())
                    {
                        app->importReviewDialog();
                    }
                });

            _addCommand(
                "Export",
                ui::tooltip("Review/Export"),
                [appWeak](const nlohmann::json&)
                {
                    if (auto app = appWeak.lock())
                    {
                        app->exportReviewMarkers();
                    }
                });

            _addCommand(
                "Close",
                ui::tooltip("Review/Close"),
                [appWeak](const nlohmann::json&)
                {
                    if (auto app = appWeak.lock())
                    {
                        app->closeReview();
                    }
                });

            // Selecting a tool turns drawing on, and turning the active tool
            // off gives the left mouse button back to the frame shuttle --
            // the same as the review tool's own buttons.
            _addCheckCommand(
                "Draw",
                ui::tooltip("Review/Draw"),
                [appWeak](const nlohmann::json& args)
                {
                    const bool value = args.at("value").get<bool>();
                    if (auto app = appWeak.lock())
                    {
                        auto drawModel = app->getDrawModel();
                        if (value)
                        {
                            drawModel->setTool(models::DrawTool::Pen);
                            drawModel->setEnabled(true);
                        }
                        else if (models::DrawTool::Pen == drawModel->getTool())
                        {
                            drawModel->setEnabled(false);
                        }
                    }
                });

            // The shapes and text work as the pen does: selecting one turns
            // drawing on with it, and turning the active one off gives the
            // mouse back.
            const std::vector<std::pair<std::string, models::DrawTool> > tools =
            {
                { "Line", models::DrawTool::Line },
                { "Arrow", models::DrawTool::Arrow },
                { "Rectangle", models::DrawTool::Rectangle },
                { "Ellipse", models::DrawTool::Ellipse },
                { "Text", models::DrawTool::Text },
                { "Select", models::DrawTool::Select }
            };
            const std::map<std::string, std::string> toolDocs =
            {
                { "Line", "Draw lines on the frame." },
                { "Arrow", "Draw arrows on the frame." },
                { "Rectangle", "Draw rectangles on the frame." },
                { "Ellipse", "Draw ellipses on the frame." },
                { "Text", "Write text on the frame." },
                { "Select", "Select a stroke on the frame, to move, change, or remove it." }
            };
            for (const auto& i : tools)
            {
                const models::DrawTool tool = i.second;
                _addCheckCommand(
                    i.first,
                    toolDocs.at(i.first),
                    [appWeak, tool](const nlohmann::json& args)
                    {
                        const bool value = args.at("value").get<bool>();
                        if (auto app = appWeak.lock())
                        {
                            auto drawModel = app->getDrawModel();
                            if (value)
                            {
                                drawModel->setTool(tool);
                                drawModel->setEnabled(true);
                            }
                            else if (tool == drawModel->getTool())
                            {
                                drawModel->setEnabled(false);
                            }
                        }
                    });
            }

            _addCheckCommand(
                "OnionSkin",
                ui::tooltip("Review/OnionSkin"),
                [appWeak](const nlohmann::json& args)
                {
                    if (auto app = appWeak.lock())
                    {
                        app->getDrawModel()->setOnionSkin(args.at("value").get<bool>());
                    }
                });

            _addCheckCommand(
                "Constrain",
                ui::tooltip("Review/Constrain"),
                [appWeak](const nlohmann::json& args)
                {
                    if (auto app = appWeak.lock())
                    {
                        app->getDrawModel()->setConstrain(args.at("value").get<bool>());
                    }
                });

            _addCheckCommand(
                "TextBackground",
                ui::tooltip("Review/TextBackground"),
                [appWeak](const nlohmann::json& args)
                {
                    if (auto app = appWeak.lock())
                    {
                        app->getDrawModel()->setTextBackground(args.at("value").get<bool>());
                    }
                });

            _addCheckCommand(
                "Erase",
                ui::tooltip("Review/Erase"),
                [appWeak](const nlohmann::json& args)
                {
                    const bool value = args.at("value").get<bool>();
                    if (auto app = appWeak.lock())
                    {
                        auto drawModel = app->getDrawModel();
                        if (value)
                        {
                            drawModel->setTool(models::DrawTool::Eraser);
                            drawModel->setEnabled(true);
                        }
                        else if (models::DrawTool::Eraser == drawModel->getTool())
                        {
                            drawModel->setEnabled(false);
                        }
                    }
                });

            _addCommand(
                "Undo",
                ui::tooltip("Review/Undo"),
                [appWeak](const nlohmann::json&)
                {
                    if (auto app = appWeak.lock())
                    {
                        app->getAnnotationsModel()->undo();
                    }
                });

            _addCommand(
                "Redo",
                ui::tooltip("Review/Redo"),
                [appWeak](const nlohmann::json&)
                {
                    if (auto app = appWeak.lock())
                    {
                        app->getAnnotationsModel()->redo();
                    }
                });

            _addCommand(
                "ClearDrawing",
                ui::tooltip("Review/ClearDrawing"),
                [appWeak](const nlohmann::json&)
                {
                    if (auto app = appWeak.lock())
                    {
                        auto player = app->observePlayer()->get();
                        if (player)
                        {
                            // Every active file, so a compared frame's "B"
                            // strokes go with the "A" strokes.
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

            auto mainWindowWeak = std::weak_ptr<MainWindow>(mainWindow);
            // The identifier stays "AddNote" so saved shortcut bindings
            // survive the marker unification.
            _addCommand(
                "AddNote",
                ui::tooltip("Review/AddNote"),
                [mainWindowWeak](const nlohmann::json&)
                {
                    if (auto mainWindow = mainWindowWeak.lock())
                    {
                        mainWindow->addReviewNote();
                    }
                });

            _addCommand(
                "AddRange",
                ui::tooltip("Review/AddRange"),
                [mainWindowWeak](const nlohmann::json&)
                {
                    if (auto mainWindow = mainWindowWeak.lock())
                    {
                        mainWindow->addReviewRange();
                    }
                });

            // Jump between the frames that carry a marker or a drawing. In a
            // review these are the only frames that matter, and stepping to
            // them by hand over a long timeline is the slow part.
            _addCommand(
                "PrevFrame",
                ui::tooltip("Review/PrevFrame"),
                [appWeak](const nlohmann::json&)
                {
                    if (auto app = appWeak.lock())
                    {
                        app->seekReviewMarker(false);
                    }
                });

            _addCommand(
                "NextFrame",
                ui::tooltip("Review/NextFrame"),
                [appWeak](const nlohmann::json&)
                {
                    if (auto app = appWeak.lock())
                    {
                        app->seekReviewMarker(true);
                    }
                });

            // Create the actions.
            // The file type is in the labels for someone handed a review
            // who does not know which item opens it (#930).
            _actions["Open"] = ftk::Action::create(
                "Open (.djvr)",
                _command("Open"));
            _actions["Save"] = ftk::Action::create(
                "Save",
                _command("Save"));
            _actions["SaveAs"] = ftk::Action::create(
                "Save As (.djvr)...",
                _command("SaveAs"));
            _actions["Import"] = ftk::Action::create(
                "Import...",
                _command("Import"));
            // What is exported, and to what: the review itself is saved.
            _actions["Export"] = ftk::Action::create(
                "Export Markers (.otio)...",
                _command("Export"));
            _actions["Close"] = ftk::Action::create(
                "Close",
                _command("Close"));
            _actions["Draw"] = ftk::Action::create(
                "Pen",
                "DrawTool",
                _checkCommand("Draw"));
            _actions["Line"] = ftk::Action::create(
                "Line",
                "DrawLine",
                _checkCommand("Line"));
            _actions["Arrow"] = ftk::Action::create(
                "Arrow",
                "DrawArrow",
                _checkCommand("Arrow"));
            _actions["Rectangle"] = ftk::Action::create(
                "Rectangle",
                "DrawRectangle",
                _checkCommand("Rectangle"));
            _actions["Ellipse"] = ftk::Action::create(
                "Ellipse",
                "DrawEllipse",
                _checkCommand("Ellipse"));
            _actions["Text"] = ftk::Action::create(
                "Text",
                "DrawText",
                _checkCommand("Text"));
            _actions["Erase"] = ftk::Action::create(
                "Eraser",
                "Eraser",
                _checkCommand("Erase"));
            _actions["Select"] = ftk::Action::create(
                "Select",
                "DrawSelect",
                _checkCommand("Select"));
            _actions["OnionSkin"] = ftk::Action::create(
                "Onion Skin",
                _checkCommand("OnionSkin"));
            _actions["Constrain"] = ftk::Action::create(
                "Square and Straight Shapes",
                _checkCommand("Constrain"));
            _actions["TextBackground"] = ftk::Action::create(
                "Text Background",
                _checkCommand("TextBackground"));
            _actions["Undo"] = ftk::Action::create(
                "Undo Drawing",
                "Undo",
                _command("Undo"));
            _actions["Redo"] = ftk::Action::create(
                "Redo Drawing",
                "Redo",
                _command("Redo"));
            _actions["ClearDrawing"] = ftk::Action::create(
                "Clear Drawing",
                "Remove",
                _command("ClearDrawing"));
            _actions["AddNote"] = ftk::Action::create(
                "Add Marker",
                _command("AddNote"));
            _actions["AddRange"] = ftk::Action::create(
                "Add Range",
                _command("AddRange"));
            _actions["PrevFrame"] = ftk::Action::create(
                "Previous Marker",
                "ReviewPrev",
                _command("PrevFrame"));
            _actions["NextFrame"] = ftk::Action::create(
                "Next Marker",
                "ReviewNext",
                _command("NextFrame"));

            // The tooltips the review tool's buttons show, richer than the
            // command documentation that fills these in by default: the
            // buttons bind to them, and the shortcut suffix follows the
            // bindings.
            _tooltips["Draw"] =
                ui::tooltip("Review/DrawMenu");
            _tooltips["Line"] =
                ui::tooltip("Review/LineMenu");
            _tooltips["Arrow"] =
                ui::tooltip("Review/ArrowMenu");
            _tooltips["Rectangle"] =
                ui::tooltip("Review/RectangleMenu");
            _tooltips["Ellipse"] =
                ui::tooltip("Review/EllipseMenu");
            _tooltips["Text"] =
                ui::tooltip("Review/TextMenu");
            _tooltips["Erase"] =
                ui::tooltip("Review/EraseMenu");
            _tooltips["Select"] =
                ui::tooltip("Review/SelectMenu");
            _tooltips["OnionSkin"] =
                ui::tooltip("Review/OnionSkinMenu");
            _tooltips["Constrain"] =
                ui::tooltip("Review/ConstrainMenu");
            _tooltips["TextBackground"] =
                ui::tooltip("Review/TextBackgroundMenu");
            _tooltips["ClearDrawing"] = ui::tooltip("Review/ClearDrawingMenu");
            _tooltips["AddNote"] =
                ui::tooltip("Review/AddNoteMenu");
            _tooltips["AddRange"] =
                ui::tooltip("Review/AddRangeMenu");

            // Register the shortcuts.
            _addShortcut("Open", "Open review");
            _addShortcut("Save", "Save review");
            _addShortcut("SaveAs", "Save review as");
            _addShortcut("Import", "Import a timeline");
            _addShortcut("Export", "Export markers");
            _addShortcut("Close", "Close review");
            // No default keys yet: which keys serve drawing best is still
            // being worked out with the users (#838). The actions are in the
            // shortcuts editor, so any key can be bound today.
            _addShortcut("Draw", "Draw strokes");
            _addShortcut("Line", "Draw lines");
            _addShortcut("Arrow", "Draw arrows");
            _addShortcut("Rectangle", "Draw rectangles");
            _addShortcut("Ellipse", "Draw ellipses");
            _addShortcut("Text", "Write text");
            _addShortcut("Erase", "Erase strokes");
            _addShortcut("Select", "Select strokes");
            _addShortcut("OnionSkin", "Onion skin");
            _addShortcut("Constrain", "Square and straight shapes");
            _addShortcut("TextBackground", "Text background");
            _addShortcut("Undo", "Undo drawing");
            _addShortcut("Redo", "Redo drawing");
            _addShortcut("ClearDrawing", "Clear drawing");
            _addShortcut("AddNote", "Add a marker");
            _addShortcut("AddRange", "Add a range");
            _addShortcut("PrevFrame", "Previous marker");
            _addShortcut("NextFrame", "Next marker");

            _shortcutsUpdate(app->getSettingsModel()->getShortcuts());

            p.filesObserver = ftk::ListObserver<std::shared_ptr<models::FilesModelItem> >::create(
                app->getFilesModel()->observeFiles(),
                [this](const std::vector<std::shared_ptr<models::FilesModelItem> >& value)
                {
                    // There is nothing to save, and nothing to close, until a
                    // file is open. Opening a review stays available.
                    _actions["Save"]->setEnabled(!value.empty());
                    _actions["SaveAs"]->setEnabled(!value.empty());
                    _actions["Close"]->setEnabled(!value.empty());
                });

            auto drawModel = app->getDrawModel();
            // The menu's checks follow the settings however they change.
            p.onionSkinObserver = ftk::Observer<bool>::create(
                drawModel->observeOnionSkin(),
                [this](bool value)
                {
                    _actions["OnionSkin"]->setChecked(value);
                });
            p.constrainObserver = ftk::Observer<bool>::create(
                drawModel->observeConstrain(),
                [this](bool value)
                {
                    _actions["Constrain"]->setChecked(value);
                });
            p.textBackgroundObserver = ftk::Observer<bool>::create(
                drawModel->observeTextBackground(),
                [this](bool value)
                {
                    _actions["TextBackground"]->setChecked(value);
                });

            p.toolObserver = ftk::Observer<models::DrawTool>::create(
                drawModel->observeTool(),
                [this, appWeak](models::DrawTool)
                {
                    if (auto app = appWeak.lock())
                    {
                        _drawStateUpdate(app);
                    }
                });
            p.enabledObserver = ftk::Observer<bool>::create(
                drawModel->observeEnabled(),
                [this, appWeak](bool)
                {
                    if (auto app = appWeak.lock())
                    {
                        _drawStateUpdate(app);
                    }
                });

            p.hasUndoObserver = ftk::Observer<bool>::create(
                app->getAnnotationsModel()->observeHasUndo(),
                [this](bool value)
                {
                    _actions["Undo"]->setEnabled(value);
                });
            p.hasRedoObserver = ftk::Observer<bool>::create(
                app->getAnnotationsModel()->observeHasRedo(),
                [this](bool value)
                {
                    _actions["Redo"]->setEnabled(value);
                });

            p.markerItemsObserver = ftk::ListObserver<models::ReviewMarker>::create(
                app->getMarkersModel()->observeMarkers(),
                [this](const std::vector<models::ReviewMarker>& value)
                {
                    FTK_P();
                    p.hasMarkerItems = !value.empty();
                    _actions["Export"]->setEnabled(
                        p.hasPlayer && p.hasMarkerItems);
                });

            p.markersObserver = ftk::ListObserver<int>::create(
                app->observeReviewMarkers(),
                [this](const std::vector<int>& value)
                {
                    _p->hasMarkers = !value.empty();
                    _markersUpdate();
                });

            p.playerObserver = ftk::Observer<std::shared_ptr<tl::Player> >::create(
                app->observePlayer(),
                [this](const std::shared_ptr<tl::Player>& value)
                {
                    FTK_P();
                    p.hasPlayer = value.get();
                    _actions["Draw"]->setEnabled(p.hasPlayer);
                    _actions["Erase"]->setEnabled(p.hasPlayer);
                    _actions["ClearDrawing"]->setEnabled(p.hasPlayer);
                    _actions["AddNote"]->setEnabled(p.hasPlayer);
                    _actions["Export"]->setEnabled(
                        p.hasPlayer && p.hasMarkerItems);
                    if (value)
                    {
                        p.inOutObserver = ftk::Observer<OTIO_NS::TimeRange>::create(
                            value->observeInOutRange(),
                            [this, value](const OTIO_NS::TimeRange& range)
                            {
                                FTK_P();
                                p.narrowed = !tl::compareExact(
                                    range, value->getTimeRange());
                                _actions["AddRange"]->setEnabled(p.narrowed);
                            });
                    }
                    else
                    {
                        p.inOutObserver.reset();
                        p.narrowed = false;
                        _actions["AddRange"]->setEnabled(false);
                    }
                    _markersUpdate();
                });
        }

        ReviewActions::ReviewActions() :
            _p(new Private)
        {}

        ReviewActions::~ReviewActions()
        {}

        std::shared_ptr<ReviewActions> ReviewActions::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<App>& app,
            const std::shared_ptr<MainWindow>& mainWindow)
        {
            auto out = std::shared_ptr<ReviewActions>(new ReviewActions);
            out->_init(context, app, mainWindow);
            return out;
        }

        void ReviewActions::_drawStateUpdate(const std::shared_ptr<App>& app)
        {
            auto drawModel = app->getDrawModel();
            const bool enabled = drawModel->isEnabled();
            const models::DrawTool tool = drawModel->getTool();
            // Every tool's action, so that the one left checked by the tool
            // before does not take its next shortcut press to uncheck it
            // (#981).
            const std::vector<std::pair<std::string, models::DrawTool> > tools =
            {
                { "Draw", models::DrawTool::Pen },
                { "Erase", models::DrawTool::Eraser },
                { "Line", models::DrawTool::Line },
                { "Arrow", models::DrawTool::Arrow },
                { "Rectangle", models::DrawTool::Rectangle },
                { "Ellipse", models::DrawTool::Ellipse },
                { "Text", models::DrawTool::Text },
                { "Select", models::DrawTool::Select }
            };
            for (const auto& i : tools)
            {
                _actions[i.first]->setChecked(enabled && i.second == tool);
            }
        }

        void ReviewActions::_markersUpdate()
        {
            FTK_P();
            // There is nowhere to jump until a frame carries a marker or a
            // drawing.
            const bool enabled = p.hasPlayer && p.hasMarkers;
            _actions["PrevFrame"]->setEnabled(enabled);
            _actions["NextFrame"]->setEnabled(enabled);
        }
    }
}
