// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/UI/SeparateAudioDialog.h>
#include <djv/Models/SettingsModel.h>

#include <ftk/UI/Divider.h>
#include <ftk/UI/FileEdit.h>
#include <ftk/UI/FormLayout.h>
#include <ftk/UI/Label.h>
#include <ftk/UI/LineEdit.h>
#include <ftk/UI/PushButton.h>
#include <ftk/UI/RowLayout.h>
#include <ftk/UI/Spacer.h>

namespace djv
{
    namespace ui
    {
        struct SeparateAudioWidget::Private
        {
            std::shared_ptr<ftk::FileEdit> videoFileEdit;
            std::shared_ptr<ftk::FileEdit> audioFileEdit;
            std::shared_ptr<ftk::PushButton> okButton;
            std::shared_ptr<ftk::PushButton> cancelButton;
            std::shared_ptr<ftk::VerticalLayout> layout;

            std::function<void(const ftk::Path&, const ftk::Path&)> callback;
            std::function<void(void)> cancelCallback;
        };

        void SeparateAudioWidget::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<IWidget>& parent)
        {
            IMouseWidget::_init(
                context,
                "djv::ui::SeparateAudioWidget",
                parent);
            FTK_P();

            _setMouseHoverEnabled(true);
            _setMousePressEnabled(true);

            p.videoFileEdit = ftk::FileEdit::create(context);
            p.videoFileEdit->setPurpose(models::fileBrowserPurpose::media);

            p.audioFileEdit = ftk::FileEdit::create(context);
            p.audioFileEdit->setPurpose(models::fileBrowserPurpose::audio);
            // The dialog is as wide as they ask for.
            for (const auto& edit : { p.videoFileEdit, p.audioFileEdit })
            {
                edit->getLineEdit()->setFormat(std::string(20, '0'));
            }

            p.okButton = ftk::PushButton::create(context, "OK");
            p.cancelButton = ftk::PushButton::create(context, "Cancel");

            p.layout = ftk::VerticalLayout::create(context, shared_from_this());
            p.layout->setSpacingRole(ftk::SizeRole::None);
            auto formLayout = ftk::FormLayout::create(context, p.layout);
            formLayout->setVStretch(ftk::Stretch::Expanding);
            formLayout->setMarginRole(ftk::SizeRole::Margin);
            formLayout->setSpacingRole(ftk::SizeRole::SpacingSmall);
            formLayout->addRow("Video:", p.videoFileEdit);
            formLayout->addRow("Audio:", p.audioFileEdit);
            ftk::Divider::create(context, ftk::Orientation::Vertical, p.layout);
            auto hLayout = ftk::HorizontalLayout::create(context, p.layout);
            hLayout->setMarginRole(ftk::SizeRole::MarginSmall);
            hLayout->setSpacingRole(ftk::SizeRole::SpacingSmall);
            auto spacer = ftk::Spacer::create(context, ftk::Orientation::Horizontal, hLayout);
            spacer->setSpacingRole(ftk::SizeRole::None);
            spacer->setHStretch(ftk::Stretch::Expanding);
            p.okButton->setParent(hLayout);
            p.cancelButton->setParent(hLayout);

            p.okButton->setClickedCallback(
                [this]
                {
                    if (_p->callback)
                    {
                        _p->callback(
                            ftk::Path(_p->videoFileEdit->getPath()),
                            ftk::Path(_p->audioFileEdit->getPath()));
                    }
                });

            p.cancelButton->setClickedCallback(
                [this]
                {
                    if (_p->cancelCallback)
                    {
                        _p->cancelCallback();
                    }
                });

            p.videoFileEdit->setCallback(
                [this](const ftk::Path&)
                {
                    _widgetUpdate();
                });

            p.audioFileEdit->setCallback(
                [this](const ftk::Path&)
                {
                    _widgetUpdate();
                });

            _widgetUpdate();
        }

        void SeparateAudioWidget::_widgetUpdate()
        {
            FTK_P();
            // Both paths are needed; opening with either of them empty is
            // not something the dialog can do.
            p.okButton->setEnabled(
                !p.videoFileEdit->getPath().isEmpty() &&
                !p.audioFileEdit->getPath().isEmpty());
        }

        SeparateAudioWidget::SeparateAudioWidget() :
            _p(new Private)
        {}

        SeparateAudioWidget::~SeparateAudioWidget()
        {}

        std::shared_ptr<SeparateAudioWidget> SeparateAudioWidget::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<IWidget>& parent)
        {
            auto out = std::shared_ptr<SeparateAudioWidget>(new SeparateAudioWidget);
            out->_init(context, parent);
            return out;
        }

        void SeparateAudioWidget::setCallback(const std::function<void(
            const ftk::Path&,
            const ftk::Path&)>& value)
        {
            _p->callback = value;
        }

        void SeparateAudioWidget::setCancelCallback(const std::function<void(void)>& value)
        {
            _p->cancelCallback = value;
        }

        ftk::Size2I SeparateAudioWidget::getSizeHint() const
        {
            ftk::Size2I out = _p->layout->getSizeHint();
            out.w *= 2;
            return out;
        }

        std::shared_ptr<ftk::IWidget> SeparateAudioWidget::getFirstField() const
        {
            return _p->videoFileEdit->getLineEdit();
        }

        void SeparateAudioWidget::setGeometry(const ftk::Box2I& value)
        {
            IMouseWidget::setGeometry(value);
            _p->layout->setGeometry(value);
        }

        struct SeparateAudioDialog::Private
        {
            std::shared_ptr<SeparateAudioWidget> widget;
        };

        void SeparateAudioDialog::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<IWidget>& parent)
        {
            IDialog::_init(
                context,
                "djv::ui::SeparateAudioDialog",
                parent);
            FTK_P();

            setTitle("Open With Audio");

            p.widget = SeparateAudioWidget::create(
                context,
                shared_from_this());

            p.widget->setCancelCallback(
                [this]
                {
                    close();
                });
        }

        SeparateAudioDialog::SeparateAudioDialog() :
            _p(new Private)
        {}

        SeparateAudioDialog::~SeparateAudioDialog()
        {}

        std::shared_ptr<SeparateAudioDialog> SeparateAudioDialog::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<IWidget>& parent)
        {
            auto out = std::shared_ptr<SeparateAudioDialog>(new SeparateAudioDialog);
            out->_init(context, parent);
            return out;
        }

        void SeparateAudioDialog::setCallback(const std::function<void(
            const ftk::Path&,
            const ftk::Path&)>& value)
        {
            _p->widget->setCallback(value);
        }

        std::shared_ptr<ftk::IWidget> SeparateAudioDialog::getKeyFocus() const
        {
            // The video path, which is the first thing to fill in. "OK" is
            // enabled from the start even with nothing chosen, so it is a
            // poor thing to point Return at.
            return _p->widget->getFirstField();
        }
    }
}
