// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#pragma once

#include <djv/App/Export.h>
#include <djv/Models/Export.h>
#include <djv/Models/ToolsModel.h>

#include <ftk/UI/Bellows.h>

namespace djv
{
    namespace app
    {
        class App;
        class MainWindow;

        //! Base class for tool widgets.
        class DJV_APP_API_TYPE IToolWidget : public ftk::IWidget
        {
            FTK_NON_COPYABLE(IToolWidget);

        protected:
            // Exported, as the public API is: a tool written in Python is
            // made from another library.
            DJV_APP_API void _init(
                const std::shared_ptr<ftk::Context>&,
                const std::shared_ptr<App>&,
                const std::shared_ptr<MainWindow>&,
                const std::string& name,
                const std::string& icon,
                const std::string& objectName,
                const std::shared_ptr<IWidget>& parent);

            DJV_APP_API IToolWidget();

        public:
            DJV_APP_API virtual ~IToolWidget() = 0;

            //! Get the tool's name, the one its ToolInfo in the tools model
            //! has.
            DJV_APP_API const std::string& getToolName() const;

            //! Scroll to the named section. Tools that lay their content out in
            //! scrollable sections (e.g. bellows) override this; the default
            //! does nothing.
            DJV_APP_API virtual void scrollTo(const std::string& section);

            DJV_APP_API void tickEvent(bool, bool, const ftk::TickEvent&) override;

            //! Get the names of the tool's sections.
            DJV_APP_API std::vector<std::string> getSections() const;

            //! Open the named section and scroll to it.
            DJV_APP_API void openSection(const std::string& section);

            //! Get the geometry of the named section, or of the tool when it
            //! has no such section.
            DJV_APP_API ftk::Box2I getSectionGeometry(const std::string& section) const;

            DJV_APP_API ftk::Size2I getSizeHint() const override;
            DJV_APP_API void setGeometry(const ftk::Box2I&) override;

        protected:
            void _loadSettings(const std::map<std::string, std::shared_ptr<ftk::Bellows> >&);
            void _bellowsSave();
            void _saveSettings(const std::map<std::string, std::shared_ptr<ftk::Bellows> >&);

            //! Add a widget to the tool's header, before the close button.
            DJV_APP_API void _addHeaderWidget(const std::shared_ptr<ftk::IWidget>&);

            DJV_APP_API void _setWidget(const std::shared_ptr<ftk::IWidget>&);

            std::weak_ptr<App> _app;
            std::weak_ptr<MainWindow> _mainWindow;

        private:
            FTK_PRIVATE();
        };
        
        //! Tool widget function.
        typedef std::function<std::shared_ptr<IToolWidget>(
            const std::shared_ptr<ftk::Context>&,
            const std::shared_ptr<App>&,
            const std::shared_ptr<MainWindow>&,
            const std::shared_ptr<ftk::IWidget>&)> ToolWidgetFnc;

        //! Tool widget factory.
        class DJV_APP_API_TYPE ToolWidgetFactory : public std::enable_shared_from_this<ToolWidgetFactory>
        {
            FTK_NON_COPYABLE(ToolWidgetFactory);

        protected:
            ToolWidgetFactory();

        public:
            DJV_APP_API ~ToolWidgetFactory();

            DJV_APP_API static std::shared_ptr<ToolWidgetFactory> create();

            //! Add the function that makes a tool's widget, by the name of the
            //! tool's ToolInfo in the tools model. The widget is made when the
            //! tool is first opened.
            DJV_APP_API void addTool(const std::string& name, const ToolWidgetFnc&);

            DJV_APP_API std::shared_ptr<IToolWidget> createTool(
                const std::string&,
                const std::shared_ptr<ftk::Context>&,
                const std::shared_ptr<App>&,
                const std::shared_ptr<MainWindow>&,
                const std::shared_ptr<ftk::IWidget>& parent = nullptr);

        private:
            FTK_PRIVATE();
        };
    }
}
