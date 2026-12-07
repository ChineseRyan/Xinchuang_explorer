// SPDX-FileCopyrightText: 2022 - 2023 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "renamebar.h"
#include "private/renamebar_p.h"
#include "utils/fileoperatorhelper.h"
#include <dfm-base/interfaces/abstractjobhandler.h>
#include "workspacewidget.h"
#include "views/fileview.h"

#include <QComboBox>
#include <QPushButton>
#include <QLineEdit>
#include <QStackedWidget>
#include <QApplication>
#include <QKeyEvent>
#include <QCheckBox>
#include <QFileInfo>
#include <QLabel>
#include <QSpinBox>
#include <QTableWidget>

DFMBASE_USE_NAMESPACE
using namespace dfmplugin_workspace;

RenameBar::RenameBar(QWidget *parent)
    : QFrame(parent), d(new RenameBarPrivate(this))
{
    setMinimumHeight(300);
    setMinimumWidth(600);
    initConnect();
}

void RenameBar::reset() noexcept
{
    ///replace
    QLineEdit *lineEdit { std::get<1>(d->replaceOperatorItems) };
    lineEdit->clear();
    lineEdit = std::get<3>(d->replaceOperatorItems);
    lineEdit->clear();

    ///add
    lineEdit = std::get<1>(d->addOperatorItems);
    lineEdit->clear();

    ///custom
    lineEdit = std::get<1>(d->customOPeratorItems);
    lineEdit->clear();
    lineEdit = std::get<3>(d->customOPeratorItems);
    lineEdit->setText(QString { "1" });

    d->flag = RenameBarPrivate::AddTextFlags::kBefore;
    d->currentPattern = RenameBarPrivate::RenamePattern::kReplace;
    d->renameButtonStates = std::array<bool, 3> { false, false, false };

    d->comboBox->setCurrentIndex(0);
    d->stackWidget->setCurrentIndex(0);
    std::get<3>(d->addOperatorItems)->setCurrentIndex(0);

    d->regexCheckBox->setChecked(false);
    d->stepEdit->setText(QString { "1" });
    d->digitsEdit->setText(QString { "0" });
    d->positionCombo->setCurrentIndex(0);
    d->insertPosSpin->setValue(0);
    d->previewEntries.clear();
    d->previewTable->setRowCount(0);
    d->statusLabel->clear();
}

void RenameBar::storeUrlList(const QList<QUrl> &list) noexcept
{
    Q_D(RenameBar);

    d->urlList = list;
}

void RenameBar::setVisible(bool visible)
{
    Q_D(RenameBar);
    if (!d->connectInitOnce) {
        auto widget = qobject_cast<WorkspaceWidget *>(parentWidget());
        if (widget) {
            auto view = dynamic_cast<FileView *>(widget->currentView());
            if (view)
            {
                d->connectInitOnce = true;
                QObject::connect(view, &FileView::selectUrlChanged, this, &RenameBar::onSelectUrlChanged);
            }
        }
    }
    if (visible) {
        QLineEdit *lineEdit { std::get<1>(d->replaceOperatorItems) };
        if (lineEdit)
            lineEdit->setFocus();

        d->updatePreview();
    }

    return QFrame::setVisible(visible);
}

void RenameBar::onVisibleChanged(bool value) noexcept
{
    Q_D(RenameBar);

    using RenamePattern = RenameBarPrivate::RenamePattern;
    if (value) {
        switch (d->currentPattern) {
        case RenamePattern::kReplace: {
            QLineEdit *lineEdit { std::get<1>(d->replaceOperatorItems) };
            lineEdit->setFocus();
            break;
        }
        case RenamePattern::kAdd: {
            QLineEdit *lineEdit { std::get<1>(d->addOperatorItems) };
            lineEdit->setFocus();
            break;
        }
        case RenamePattern::kCustom: {
            QLineEdit *lineEdit { std::get<1>(d->customOPeratorItems) };
            lineEdit->setFocus();
            break;
        }
        }
    } else {
        //还原焦点
        if (parentWidget()) {
            parentWidget()->setFocus();
        }
    }
}

void RenameBar::onRenamePatternChanged(const int &index) noexcept
{
    Q_D(RenameBar);

    d->currentPattern = static_cast<RenameBarPrivate::RenamePattern>(index);

    bool state { d->renameButtonStates[static_cast<std::size_t>(index)] };   //###: we get the value of state of button in current mode.
    d->stackWidget->setCurrentIndex(index);
    std::get<1>(d->buttonsArea)->setEnabled(state);

    ///###: here, call a slot, this function will set focus of QLineEdit in current mode.
    this->onVisibleChanged(true);
    d->updatePreview();
}

void RenameBar::onReplaceOperatorFileNameChanged(const QString &text) noexcept
{
    Q_D(RenameBar);

    QLineEdit *lineEdit { std::get<1>(d->replaceOperatorItems) };
    if (!d->regexCheckBox->isChecked())
        d->updateLineEditText(lineEdit);

    d->renameButtonStates[0] = !text.isEmpty();
    d->updatePreview();
}

void RenameBar::onReplaceOperatorDestNameChanged(const QString &textChanged) noexcept
{
    Q_UNUSED(textChanged)
    Q_D(RenameBar);

    QLineEdit *lineEdit { std::get<3>(d->replaceOperatorItems) };
    if (!d->regexCheckBox->isChecked())
        d->updateLineEditText(lineEdit);

    d->updatePreview();
}

void RenameBar::onAddOperatorAddedContentChanged(const QString &text) noexcept
{
    Q_D(RenameBar);

    QLineEdit *lineEdit { std::get<1>(d->addOperatorItems) };
    d->updateLineEditText(lineEdit);

    d->renameButtonStates[1] = !text.isEmpty();
    d->updatePreview();
}

void RenameBar::onAddOperationChanged(const int &index) noexcept
{
    Q_D(RenameBar);

    d->addOperation = static_cast<RenameBarPrivate::AddOperation>(index);

    const bool removeOperation { d->addOperation == RenameBarPrivate::AddOperation::kRemovePrefix
                                 || d->addOperation == RenameBarPrivate::AddOperation::kRemoveSuffix };
    const bool insertOperation { d->addOperation == RenameBarPrivate::AddOperation::kInsert };
    d->insertPosLabel->setVisible(insertOperation);
    d->insertPosSpin->setVisible(insertOperation);

    QLineEdit *lineEdit { std::get<1>(d->addOperatorItems) };
    lineEdit->setValidator(removeOperation ? d->countValidator : nullptr);
    lineEdit->setPlaceholderText(removeOperation ? tr("字符数") : tr("Required"));
    std::get<0>(d->addOperatorItems)->setText(removeOperation ? tr("字符数") : tr("文本"));

    d->updatePreview();
}

void RenameBar::onCustomOperatorFileNameChanged() noexcept
{

    Q_D(RenameBar);

    QLineEdit *lineEditForFileName { std::get<1>(d->customOPeratorItems) };

    d->updateLineEditText(lineEditForFileName);

    if (lineEditForFileName->text().isEmpty()) {   //###: must be input filename.
        d->renameButtonStates[2] = false;
        d->setRenameBtnStatus(false);

    } else {

        QLineEdit *lineEditForSNNumber { std::get<3>(d->customOPeratorItems) };

        if (lineEditForSNNumber->text().isEmpty()) {
            d->renameButtonStates[2] = false;
            d->setRenameBtnStatus(false);

        } else {
            d->renameButtonStates[2] = true;
            d->setRenameBtnStatus(true);
        }
    }

    d->updatePreview();
}

void RenameBar::onCustomOperatorSNNumberChanged()
{
    Q_D(RenameBar);

    QLineEdit *lineEditForSNNumber { std::get<3>(d->customOPeratorItems) };
    if (lineEditForSNNumber->text().isEmpty()) {   //###: must be input filename.
        d->renameButtonStates[2] = false;
        d->setRenameBtnStatus(false);

    } else {

        QLineEdit *lineEditForFileName { std::get<3>(d->customOPeratorItems) };

        if (lineEditForFileName->text().isEmpty()) {
            d->renameButtonStates[2] = false;
            d->setRenameBtnStatus(false);

        } else {
            d->renameButtonStates[2] = true;
            d->setRenameBtnStatus(true);
        }

        ///###: renew from exception.
        std::string content { lineEditForSNNumber->text().toStdString() };
        try {
            Q_UNUSED(std::stoull(content));
        } catch (const std::out_of_range &err) {
            (void)err;
            lineEditForSNNumber->setText(QString { "1" });

        } catch (...) {
            lineEditForSNNumber->setText(QString { "1" });
        }
    }

    d->updatePreview();
}

void RenameBar::eventDispatcher()
{
    Q_D(RenameBar);

    d->updatePreview();

    QList<QUrl> sources;
    QList<QUrl> targets;
    for (const RenamePreviewEntry &entry : d->previewEntries) {
        if (!entry.error.isEmpty() || !entry.changed)
            continue;

        const QFileInfo info { entry.url.toLocalFile() };
        sources.append(entry.url);
        targets.append(QUrl::fromLocalFile(info.absolutePath() + QLatin1Char('/') + entry.newName));
    }

    if (sources.isEmpty() || sources.size() != targets.size())
        return;

    FileOperatorHelperIns->renameFilesByPlan(parentWidget(), sources, targets);

    setVisible(false);
    reset();

    if (parentWidget())
        parentWidget()->setFocus();
}

void RenameBar::onPreviewDataChanged()
{
    Q_D(RenameBar);
    d->updatePreview();
}

void RenameBar::onUndoClicked()
{
    auto widget = qobject_cast<WorkspaceWidget *>(parentWidget());
    if (!widget)
        return;

    auto view = dynamic_cast<FileView *>(widget->currentView());
    if (view)
        FileOperatorHelperIns->undoFiles(view);
}

void RenameBar::hideRenameBar()
{
    setVisible(false);
    reset();
    if (parentWidget())
        parentWidget()->setFocus();
}

void RenameBar::onSelectUrlChanged(const QList<QUrl> &urls)
{
    if (!isVisible())
        return;

    if (urls.isEmpty()) {
        emit clickCancelButton();
        return;
    }

    Q_D(RenameBar);
    d->updatePreview();
}

void RenameBar::initConnect()
{
    Q_D(RenameBar);

    using funcType = void (QComboBox::*)(int index);

    QObject::connect(d->comboBox, static_cast<funcType>(&QComboBox::activated), this, &RenameBar::onRenamePatternChanged);

    QObject::connect(std::get<0>(d->buttonsArea), &QPushButton::clicked, this, &RenameBar::clickCancelButton);
    QObject::connect(std::get<1>(d->replaceOperatorItems), &QLineEdit::textChanged, this, &RenameBar::onReplaceOperatorFileNameChanged);
    QObject::connect(std::get<3>(d->replaceOperatorItems), &QLineEdit::textChanged, this, &RenameBar::onReplaceOperatorDestNameChanged);
    QObject::connect(std::get<1>(d->addOperatorItems), &QLineEdit::textChanged, this, &RenameBar::onAddOperatorAddedContentChanged);

    QObject::connect(d->renameBtn, &DSuggestButton::clicked, this, &RenameBar::eventDispatcher);
    QObject::connect(std::get<3>(d->addOperatorItems), static_cast<funcType>(&QComboBox::currentIndexChanged), this, &RenameBar::onAddOperationChanged);

    QObject::connect(d->regexCheckBox, &QCheckBox::toggled, this, &RenameBar::onPreviewDataChanged);
    QObject::connect(d->stepEdit, &QLineEdit::textChanged, this, &RenameBar::onPreviewDataChanged);
    QObject::connect(d->digitsEdit, &QLineEdit::textChanged, this, &RenameBar::onPreviewDataChanged);
    QObject::connect(d->positionCombo, static_cast<funcType>(&QComboBox::currentIndexChanged), this, &RenameBar::onPreviewDataChanged);
    QObject::connect(d->insertPosSpin, static_cast<void (QSpinBox::*)(int)>(&QSpinBox::valueChanged), this, &RenameBar::onPreviewDataChanged);
    QObject::connect(d->undoBtn, &QPushButton::clicked, this, &RenameBar::onUndoClicked);

    QObject::connect(std::get<1>(d->customOPeratorItems), &QLineEdit::textChanged, this, &RenameBar::onCustomOperatorFileNameChanged);
    QObject::connect(std::get<3>(d->customOPeratorItems), &QLineEdit::textChanged, this, &RenameBar::onCustomOperatorSNNumberChanged);

    QObject::connect(this, &RenameBar::visibleChanged, this, &RenameBar::onVisibleChanged);
    QObject::connect(this, &RenameBar::clickRenameButton, this, &RenameBar::eventDispatcher);
    QObject::connect(this, &RenameBar::clickCancelButton, this, &RenameBar::hideRenameBar);
}

QList<QUrl> RenameBar::getSelectFiles()
{
    auto widget = qobject_cast<WorkspaceWidget *>(parentWidget());
    if (widget) {
        auto view = dynamic_cast<FileView *>(widget->currentView());
        if (view)
            return view->selectedUrlList();
    }

    return {};
}


void dfmplugin_workspace::RenameBar::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        if (qApp->focusObject() == d->renameBtn
                && d->renameBtn->focusPolicy() == Qt::FocusPolicy::TabFocus)
            emit clickRenameButton();
        if (qApp->focusObject() == std::get<0>(d->buttonsArea)
                && std::get<0>(d->buttonsArea)->focusPolicy() == Qt::FocusPolicy::TabFocus)
            emit clickCancelButton();
    }
    return QFrame::keyPressEvent(event);
}
