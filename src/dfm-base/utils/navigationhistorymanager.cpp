// SPDX-FileCopyrightText: 2026 ChineseRyan
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "navigationhistorymanager.h"

#include <dfm-base/dfm_global_defines.h>
#include <dfm-base/utils/universalutils.h>

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>

#include <algorithm>

namespace dfmbase {

namespace {
constexpr int kMaxHistoryCount { 20 };

bool isRecordableScheme(const QString &scheme)
{
    static const QSet<QString> schemes {
        Global::Scheme::kFile, Global::Scheme::kSmb, Global::Scheme::kSmbShare,
        Global::Scheme::kFtp, Global::Scheme::kSFtp, Global::Scheme::kDav,
        Global::Scheme::kMtp, Global::Scheme::kAfc, Global::Scheme::kGPhoto,
        Global::Scheme::kGPhoto2, Global::Scheme::kUserShare
    };
    return schemes.contains(scheme);
}
}   // namespace

NavigationHistoryManager *NavigationHistoryManager::instance()
{
    static NavigationHistoryManager *manager = new NavigationHistoryManager;
    return manager;
}

NavigationHistoryManager::NavigationHistoryManager(QObject *parent)
    : QObject(parent)
{
    load();

    // Flush the in-memory list on shutdown as well: the deb upgrade path sends
    // SIGTERM to running instances, and this keeps the history intact even if
    // the file on disk was removed or overwritten by another process.
    if (auto *app = QCoreApplication::instance())
        connect(app, &QCoreApplication::aboutToQuit, this, [this] { save(); });
}

QList<QUrl> NavigationHistoryManager::history() const
{
    return urlList;
}

void NavigationHistoryManager::addUrl(const QUrl &url)
{
    if (!isRecordableUrl(url))
        return;
    if (!urlList.isEmpty() && UniversalUtils::urlEquals(urlList.first(), url))
        return;

    for (int i = urlList.size() - 1; i >= 0; --i) {
        if (UniversalUtils::urlEquals(urlList.at(i), url))
            urlList.removeAt(i);
    }

    urlList.prepend(url);
    while (urlList.size() > kMaxHistoryCount)
        urlList.removeLast();

    save();
    emit historyChanged();
}

void NavigationHistoryManager::removeUrl(const QUrl &url)
{
    bool removed { false };
    for (int i = urlList.size() - 1; i >= 0; --i) {
        if (UniversalUtils::urlEquals(urlList.at(i), url)) {
            urlList.removeAt(i);
            removed = true;
        }
    }

    if (!removed)
        return;

    save();
    emit historyChanged();
}

void NavigationHistoryManager::clear()
{
    if (urlList.isEmpty())
        return;

    urlList.clear();
    save();
    emit historyChanged();
}

bool NavigationHistoryManager::isRecordableUrl(const QUrl &url)
{
    if (!url.isValid() || url.isEmpty())
        return false;
    if (url.isLocalFile())
        return !url.path().isEmpty();
    return isRecordableScheme(url.scheme());
}

QString NavigationHistoryManager::storagePath()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
            + QStringLiteral("/xinchuang-explorer/navigation-history.json");
}

void NavigationHistoryManager::load()
{
    QFile file(storagePath());
    if (!file.open(QIODevice::ReadOnly))
        return;

    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isArray())
        return;

    // Note: use copy initialization, not braces. QJsonArray has an
    // initializer_list<QJsonValue> constructor and QJsonArray converts to
    // QJsonValue, so `QJsonArray array { doc.array() }` would wrap the whole
    // array as a single element instead of copying it.
    const QJsonArray array = doc.array();
    for (int i = 0; i < array.size(); ++i) {
        const QUrl url { array.at(i).toString() };
        if (!isRecordableUrl(url))
            continue;

        const bool duplicated = std::any_of(urlList.cbegin(), urlList.cend(),
                                           [&url](const QUrl &saved) {
                                               return UniversalUtils::urlEquals(saved, url);
                                           });
        if (!duplicated)
            urlList.append(url);

        if (urlList.size() >= kMaxHistoryCount)
            break;
    }
}

void NavigationHistoryManager::save() const
{
    const QString path { storagePath() };
    QDir().mkpath(QFileInfo(path).absolutePath());

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return;

    QJsonArray array;
    for (const QUrl &url : urlList)
        array.append(url.toString());

    file.write(QJsonDocument(array).toJson(QJsonDocument::Compact));
    file.commit();
}

}   // namespace dfmbase
