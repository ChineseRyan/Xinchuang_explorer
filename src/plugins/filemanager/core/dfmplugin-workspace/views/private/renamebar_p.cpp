// SPDX-FileCopyrightText: 2022 - 2023 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "renamebar_p.h"
#include "views/renamebar.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QComboBox>
#include <QStackedWidget>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QCheckBox>
#include <QSpinBox>
#include <QTableWidget>
#include <QHeaderView>
#include <QFileInfo>
#include <QRegularExpression>
#include <QColor>
#include <QSplitter>
#include <QWidget>

#include <DGuiApplicationHelper>
#include <dtkwidget_global.h>
#ifdef DTKWIDGET_CLASS_DSizeMode
#    include <DSizeMode>
#endif

DWIDGET_USE_NAMESPACE
DGUI_USE_NAMESPACE

using namespace dfmplugin_workspace;

static constexpr int kPreviewRowLimit { 500 };

static void splitFileName(const QString &name, bool isDir, QString *base, QString *suffix)
{
    if (isDir) {
        *base = name;
        suffix->clear();
        return;
    }

    const int dot = name.lastIndexOf('.');
    if (dot <= 0) {
        *base = name;
        suffix->clear();
    } else {
        *base = name.left(dot);
        *suffix = name.mid(dot);
    }
}

RenameBarPrivate::RenameBarPrivate(RenameBar *const qPtr)
    : q_ptr(qPtr)
{
    initUI();
    setUIParameters();
    layoutItems();
}

void RenameBarPrivate::initUI()
{
    outerLayout = new QVBoxLayout(q_ptr);
    mainLayout = new QHBoxLayout;
    comboBox = new QComboBox;
    stackWidget = new QStackedWidget;

    replaceOperatorItems = std::make_tuple(new QLabel, new QLineEdit, new QLabel, new QLineEdit);
    frameForLayoutReplaceArea = QPair<QHBoxLayout *, QFrame *> { new QHBoxLayout, new QFrame };
    regexCheckBox = new QCheckBox;

    addOperatorItems = std::make_tuple(new QLabel, new QLineEdit, new QLabel, new QComboBox);
    frameForLayoutAddArea = QPair<QHBoxLayout *, QFrame *> { new QHBoxLayout, new QFrame };
    insertPosLabel = new QLabel;
    insertPosSpin = new QSpinBox;

    customOPeratorItems = std::make_tuple(new QLabel, new QLineEdit, new QLabel, new QLineEdit, new QLabel);
    frameForLayoutCustomArea = QPair<QHBoxLayout *, QFrame *> { new QHBoxLayout, new QFrame };
    stepLabel = new QLabel;
    stepEdit = new QLineEdit;
    digitsLabel = new QLabel;
    digitsEdit = new QLineEdit;
    positionLabel = new QLabel;
    positionCombo = new QComboBox;

    buttonsArea = std::make_tuple(new QPushButton, new QPushButton, new QHBoxLayout, new QFrame);
    undoBtn = new QPushButton;

    statusLabel = new QLabel;
    previewTable = new QTableWidget(0, 4);
}

void RenameBarPrivate::setUIParameters()
{
    comboBox->addItems(QList<QString> { QObject::tr("Replace Text"), QObject::tr("Add Text"), QObject::tr("序号") });
    comboBox->setFixedWidth(180);

    QComboBox *comboBox { nullptr };
    QLabel *label { std::get<0>(replaceOperatorItems) };
    QLineEdit *lineEdit { std::get<1>(replaceOperatorItems) };

    label->setText(QObject::tr("Find"));
    lineEdit->setMinimumWidth(120);
    label->setObjectName(QString { "RenameBarLabel" });
    lineEdit->setPlaceholderText(QObject::tr("Required"));
    label->setBuddy(lineEdit);

    label = std::get<2>(replaceOperatorItems);
    label->setObjectName(QString { "RenameBarLabel" });
    lineEdit = std::get<3>(replaceOperatorItems);
    label->setText(QObject::tr("Replace"));
    lineEdit->setMinimumWidth(120);
    lineEdit->setPlaceholderText(QObject::tr("Optional"));
    label->setBuddy(lineEdit);

    regexCheckBox->setText(QObject::tr("正则"));

    label = std::get<0>(addOperatorItems);
    label->setObjectName(QString { "RenameBarLabel" });
    lineEdit = std::get<1>(addOperatorItems);
    label->setText(QObject::tr("文本"));
    lineEdit->setMinimumWidth(120);
    lineEdit->setPlaceholderText(QObject::tr("Required"));
    label->setBuddy(lineEdit);

    label = std::get<2>(addOperatorItems);
    label->setObjectName(QString { "RenameBarLabel" });
    comboBox = std::get<3>(addOperatorItems);
    label->setText(QObject::tr("方式"));
    comboBox->addItems(QList<QString> { QObject::tr("加前缀"), QObject::tr("加后缀"),
                                       QObject::tr("插入文本"), QObject::tr("减前缀"), QObject::tr("减后缀") });
    label->setBuddy(comboBox);

    insertPosLabel->setText(QObject::tr("位置"));
    insertPosLabel->setObjectName(QString { "RenameBarLabel" });
    insertPosSpin->setRange(0, 9999);
    insertPosSpin->setFixedWidth(80);
    insertPosSpin->setSpecialValueText(QObject::tr("开头"));
    insertPosSpin->setToolTip(QObject::tr("在第 N 个字符后插入；0 表示文件开头"));
    insertPosLabel->setBuddy(insertPosSpin);
    insertPosLabel->hide();
    insertPosSpin->hide();

    countValidator = new QRegExpValidator { QRegExp { QString { "[0-9]+" } }, q_ptr };

    label = std::get<0>(customOPeratorItems);
    label->setObjectName(QString { "RenameBarLabel" });
    lineEdit = std::get<1>(customOPeratorItems);
    label->setText(QObject::tr("File name"));
    lineEdit->setMinimumWidth(100);
    lineEdit->setPlaceholderText(QObject::tr("留空则保留原名"));
    label->setBuddy(lineEdit);

    label = std::get<2>(customOPeratorItems);
    label->setObjectName(QString { "RenameBarLabel" });
    lineEdit = std::get<3>(customOPeratorItems);
    label->setText(QObject::tr("Start at"));
    lineEdit->setPlaceholderText(QObject::tr("Required"));
    lineEdit->setText(QString { "1" });
    lineEdit->setFixedWidth(60);

    QRegExp regStr { QString { "[0-9]+" } };
    validator = new QRegExpValidator { regStr, lineEdit };

    lineEdit->setValidator(validator);
    label->setBuddy(lineEdit);
    label = std::get<4>(customOPeratorItems);
    label->setObjectName(QString { "RenameBarLabel" });
    label->hide();

    stepLabel->setText(QObject::tr("步长"));
    stepLabel->setObjectName(QString { "RenameBarLabel" });
    stepEdit->setText(QString { "1" });
    stepEdit->setFixedWidth(50);
    stepEdit->setValidator(new QRegExpValidator { regStr, stepEdit });
    stepEdit->setToolTip(QObject::tr("每个文件序号递增的数值"));

    digitsLabel->setText(QObject::tr("位数"));
    digitsLabel->setObjectName(QString { "RenameBarLabel" });
    digitsEdit->setText(QString { "0" });
    digitsEdit->setFixedWidth(50);
    digitsEdit->setValidator(new QRegExpValidator { regStr, digitsEdit });
    digitsEdit->setToolTip(QObject::tr("序号补零位数，0 表示不补零"));

    positionLabel->setText(QObject::tr("位置"));
    positionLabel->setObjectName(QString { "RenameBarLabel" });
    positionCombo->addItems(QList<QString> { QObject::tr("名称后"), QObject::tr("名称前") });
    positionCombo->setFixedWidth(80);
    positionCombo->setToolTip(QObject::tr("序号放在名称前还是后"));

    QPushButton *button { std::get<0>(buttonsArea) };
    button->setText(QObject::tr("Cancel", "button"));
    button->setFixedWidth(82);
    renameBtn = new DSuggestButton();
    renameBtn->setText(QObject::tr("Rename", "button"));
    renameBtn->setFixedWidth(82);
    button->setEnabled(true);

    undoBtn->setText(QObject::tr("撤销上次"));
    undoBtn->setFixedWidth(90);

    statusLabel->setObjectName(QString { "RenameBarStatus" });
    statusLabel->setText(QObject::tr("未选择文件"));

    previewTable->setHorizontalHeaderLabels(QList<QString> { QObject::tr("#"), QObject::tr("原名"),
                                                             QObject::tr("新名"), QObject::tr("状态") });
    previewTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    previewTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    previewTable->setSelectionMode(QAbstractItemView::SingleSelection);
    previewTable->verticalHeader()->hide();
    previewTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    previewTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    previewTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    previewTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    previewTable->setMinimumHeight(120);
}

void RenameBarPrivate::layoutItems() noexcept
{
    QHBoxLayout *hBoxLayout { nullptr };
    QFrame *frame { nullptr };

    hBoxLayout = frameForLayoutReplaceArea.first;
    frame = frameForLayoutReplaceArea.second;
    hBoxLayout->setMargin(0);
    hBoxLayout->addWidget(std::get<0>(replaceOperatorItems));
    hBoxLayout->setSpacing(5);
    hBoxLayout->addWidget(std::get<1>(replaceOperatorItems));
    hBoxLayout->addSpacing(20);
    hBoxLayout->addWidget(std::get<2>(replaceOperatorItems));
    hBoxLayout->addWidget(std::get<3>(replaceOperatorItems));
    hBoxLayout->addSpacing(10);
    hBoxLayout->addWidget(regexCheckBox);
    hBoxLayout->addStretch(0);
    frame->setLayout(hBoxLayout);
    stackWidget->addWidget(frame);

    hBoxLayout = frameForLayoutAddArea.first;
    frame = frameForLayoutAddArea.second;
    hBoxLayout->addSpacing(20);
    hBoxLayout->setMargin(0);
    hBoxLayout->addWidget(std::get<2>(addOperatorItems));
    hBoxLayout->addWidget(std::get<3>(addOperatorItems));
    hBoxLayout->addSpacing(20);
    hBoxLayout->addWidget(insertPosLabel);
    hBoxLayout->addWidget(insertPosSpin);
    hBoxLayout->addSpacing(20);
    hBoxLayout->addWidget(std::get<0>(addOperatorItems));
    hBoxLayout->setSpacing(5);
    hBoxLayout->addWidget(std::get<1>(addOperatorItems));
    hBoxLayout->addSpacing(20);
    hBoxLayout->addStretch();
    frame->setLayout(hBoxLayout);
    stackWidget->addWidget(frame);

    hBoxLayout = frameForLayoutCustomArea.first;
    frame = frameForLayoutCustomArea.second;
    hBoxLayout->setSpacing(0);
    hBoxLayout->setMargin(0);
    hBoxLayout->addWidget(std::get<0>(customOPeratorItems));
    hBoxLayout->setSpacing(5);
    hBoxLayout->addWidget(std::get<1>(customOPeratorItems));
    hBoxLayout->addSpacing(10);
    hBoxLayout->addWidget(std::get<2>(customOPeratorItems));
    hBoxLayout->addWidget(std::get<3>(customOPeratorItems));
    hBoxLayout->addSpacing(10);
    hBoxLayout->addWidget(stepLabel);
    hBoxLayout->addWidget(stepEdit);
    hBoxLayout->addSpacing(10);
    hBoxLayout->addWidget(digitsLabel);
    hBoxLayout->addWidget(digitsEdit);
    hBoxLayout->addSpacing(10);
    hBoxLayout->addWidget(positionLabel);
    hBoxLayout->addWidget(positionCombo);
    hBoxLayout->addStretch(0);
    frame->setLayout(hBoxLayout);
    stackWidget->addWidget(frame);

    hBoxLayout = std::get<2>(buttonsArea);
    hBoxLayout->setSpacing(0);
    hBoxLayout->setMargin(0);
    frame = std::get<3>(buttonsArea);
    hBoxLayout->addWidget(undoBtn);
    hBoxLayout->addSpacing(10);
    hBoxLayout->addWidget(std::get<0>(buttonsArea));
    hBoxLayout->addSpacing(10);
    hBoxLayout->addWidget(renameBtn);
    hBoxLayout->setContentsMargins(0, 0, 0, 0);
    frame->setLayout(hBoxLayout);

    // header row: mode selector + actions
    mainLayout->addWidget(comboBox);
    mainLayout->addStretch(0);
    mainLayout->addWidget(frame);

    // controls: header + rule area + status
    QWidget *controls = new QWidget;
    QVBoxLayout *controlsLayout = new QVBoxLayout(controls);
    controlsLayout->setContentsMargins(0, 0, 0, 0);
    controlsLayout->setSpacing(6);
    controlsLayout->addLayout(mainLayout);
    controlsLayout->addWidget(stackWidget);
    controlsLayout->addWidget(statusLabel);

    // preview is resizable by dragging the splitter handle
    QSplitter *splitter = new QSplitter(Qt::Vertical);
    splitter->setChildrenCollapsible(false);
    splitter->addWidget(controls);
    splitter->addWidget(previewTable);
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes(QList<int> { 120, 180 });

    outerLayout->addWidget(splitter);
    stackWidget->setCurrentIndex(0);

    q_ptr->setSizePolicy(QSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred));
    q_ptr->setLayout(outerLayout);
}

void RenameBarPrivate::setRenameBtnStatus(const bool &value) noexcept
{
    renameBtn->setEnabled(value);
}

QString RenameBarPrivate::filteringText(const QString &text)
{
    if (text.isEmpty())
        return text;

    QString readyText = text;
    return readyText.remove(QRegExp("[\\\\/:\\*\\?\"<>|%&]"));
}

void RenameBarPrivate::updateLineEditText(QLineEdit *lineEdit, const QString &defaultValue)
{
    QString olderText = lineEdit->text();
    QString text = filteringText(olderText);
    if (olderText != text) {
        lineEdit->setText(text);
    }
    if (text.isEmpty()) {
        lineEdit->setText(defaultValue);
    }
}

QString RenameBarPrivate::buildNewName(const QString &oldName, bool isDir, int index, QString *error)
{
    QString base, suffix;
    splitFileName(oldName, isDir, &base, &suffix);

    QString newBase { base };
    switch (currentPattern) {
    case RenamePattern::kReplace: {
        const QString find { std::get<1>(replaceOperatorItems)->text() };
        const QString replace { std::get<3>(replaceOperatorItems)->text() };
        if (!find.isEmpty()) {
            if (regexCheckBox->isChecked()) {
                const QRegularExpression re { find };
                if (!re.isValid()) {
                    *error = QObject::tr("正则表达式无效");
                    break;
                }
                newBase.replace(re, replace);
            } else {
                newBase.replace(find, replace);
            }
        }
        break;
    }
    case RenamePattern::kAdd: {
        const QString text { std::get<1>(addOperatorItems)->text() };
        switch (addOperation) {
        case AddOperation::kAddPrefix:
            newBase = text + base;
            break;
        case AddOperation::kAddSuffix:
            newBase = base + text;
            break;
        case AddOperation::kInsert: {
            const int pos { qBound(0, insertPosSpin->value(), base.size()) };
            newBase = base;
            newBase.insert(pos, text);
            break;
        }
        case AddOperation::kRemovePrefix: {
            const int count { text.toInt() };
            newBase = base.mid(qMin(count, base.size()));
            break;
        }
        case AddOperation::kRemoveSuffix: {
            const int count { text.toInt() };
            newBase = base.left(qMax(0, base.size() - count));
            break;
        }
        }
        break;
    }
    case RenamePattern::kCustom: {
        const QString baseText { std::get<1>(customOPeratorItems)->text() };
        const int start { std::get<3>(customOPeratorItems)->text().toInt() };
        const int step { stepEdit->text().isEmpty() ? 1 : stepEdit->text().toInt() };
        const int digits { digitsEdit->text().toInt() };
        QString number { QString::number(start + index * step) };
        if (digits > 0)
            number = number.rightJustified(digits, QLatin1Char('0'), true);
        const QString stem { baseText.isEmpty() ? base : baseText };
        newBase = (positionCombo->currentIndex() == static_cast<int>(NumberPosition::kAfter))
                ? stem + number
                : number + stem;
        break;
    }
    }

    return newBase + suffix;
}

void RenameBarPrivate::updatePreview()
{
    previewEntries.clear();
    if (!previewTable)
        return;

    const QList<QUrl> urls { q_ptr->getSelectFiles() };
    QSet<QString> sourcePaths;

    int index = 0;
    for (const QUrl &url : urls) {
        RenamePreviewEntry entry;
        entry.url = url;

        if (!url.isLocalFile()) {
            entry.oldName = url.toString();
            entry.newName = entry.oldName;
            entry.error = QObject::tr("仅支持本地文件");
        } else {
            const QFileInfo info { url.toLocalFile() };
            entry.oldName = info.fileName();
            sourcePaths.insert(info.absoluteFilePath());

            QString error;
            entry.newName = buildNewName(entry.oldName, info.isDir(), index, &error);
            entry.error = error;
            entry.changed = entry.newName != entry.oldName;

            if (entry.newName.isEmpty())
                entry.error = QObject::tr("名称为空");
            else if (entry.newName.contains(QRegularExpression { QStringLiteral("[\\\\/:*?\"<>|%&]") }))
                entry.error = QObject::tr("含非法字符");
        }

        previewEntries.append(entry);
        ++index;
    }

    QHash<QString, int> nameCount;
    for (const auto &entry : previewEntries)
        ++nameCount[entry.newName];

    for (auto &entry : previewEntries) {
        if (entry.error.isEmpty() && nameCount.value(entry.newName) > 1)
            entry.error = QObject::tr("目标重名");
    }

    for (auto &entry : previewEntries) {
        if (!entry.url.isLocalFile())
            continue;

        const QFileInfo info { entry.url.toLocalFile() };
        if (entry.error.isEmpty() && entry.changed) {
            const QString target { info.absolutePath() + QLatin1Char('/') + entry.newName };
            if (QFileInfo::exists(target))
                entry.error = QObject::tr("目标已存在");
        }

        if (entry.error.isEmpty()) {
            const QString path { info.absoluteFilePath() };
            for (const QString &other : sourcePaths) {
                if (other != path
                    && (path.startsWith(other + QLatin1Char('/'))
                        || other.startsWith(path + QLatin1Char('/')))) {
                    entry.error = QObject::tr("与父/子目录同批改名");
                    break;
                }
            }
        }
    }

    fillPreviewTable();

    int changed = 0, errors = 0, unchanged = 0;
    for (const auto &entry : previewEntries) {
        if (!entry.error.isEmpty())
            ++errors;
        else if (entry.changed)
            ++changed;
        else
            ++unchanged;
    }

    if (previewEntries.isEmpty()) {
        statusLabel->setText(QObject::tr("未选择文件"));
    } else if (errors > 0) {
        statusLabel->setText(QObject::tr("%1 项需处理，%2 项可重命名，%3 项未变化")
                                     .arg(errors)
                                     .arg(changed)
                                     .arg(unchanged));
    } else {
        statusLabel->setText(QObject::tr("%1 项将重命名，%2 项未变化").arg(changed).arg(unchanged));
    }

    setRenameBtnStatus(errors == 0 && changed > 0);
}

void RenameBarPrivate::fillPreviewTable()
{
    previewTable->setRowCount(0);

    const int showCount { qMin(previewEntries.size(), kPreviewRowLimit) };
    for (int i = 0; i < showCount; ++i) {
        const RenamePreviewEntry &entry { previewEntries.at(i) };
        previewTable->insertRow(i);

        auto *indexItem = new QTableWidgetItem { QString::number(i + 1) };
        auto *oldItem = new QTableWidgetItem { entry.oldName };
        auto *newItem = new QTableWidgetItem { entry.newName };
        QString stateText;
        if (!entry.error.isEmpty())
            stateText = entry.error;
        else if (entry.changed)
            stateText = QObject::tr("将重命名");
        else
            stateText = QObject::tr("未变化");
        auto *stateItem = new QTableWidgetItem { stateText };

        if (!entry.error.isEmpty()) {
            const QColor errorColor { 255, 220, 220 };
            for (auto *item : { indexItem, oldItem, newItem, stateItem })
                item->setBackground(errorColor);
        } else if (!entry.changed) {
            for (auto *item : { indexItem, oldItem, newItem, stateItem })
                item->setForeground(Qt::gray);
        }

        previewTable->setItem(i, 0, indexItem);
        previewTable->setItem(i, 1, oldItem);
        previewTable->setItem(i, 2, newItem);
        previewTable->setItem(i, 3, stateItem);
    }
}

void RenameBarPrivate::onRenamePatternChanged(const int &index) noexcept
{
    currentPattern = static_cast<RenamePattern>(index);
}
