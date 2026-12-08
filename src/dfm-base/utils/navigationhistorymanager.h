// SPDX-FileCopyrightText: 2026 ChineseRyan
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef NAVIGATIONHISTORYMANAGER_H
#define NAVIGATIONHISTORYMANAGER_H

#include <dfm-base/dfm_base_global.h>

#include <QList>
#include <QObject>
#include <QUrl>

namespace dfmbase {

// Keeps the recently visited paths of the whole application. The list is
// persisted in the user's config directory so it survives restarts.
class NavigationHistoryManager : public QObject
{
    Q_OBJECT

public:
    static NavigationHistoryManager *instance();

    QList<QUrl> history() const;
    void addUrl(const QUrl &url);
    void removeUrl(const QUrl &url);
    void clear();

    static bool isRecordableUrl(const QUrl &url);

Q_SIGNALS:
    void historyChanged();

private:
    explicit NavigationHistoryManager(QObject *parent = nullptr);

    void load();
    void save() const;
    static QString storagePath();

    QList<QUrl> urlList;
};

}   // namespace dfmbase

#endif   // NAVIGATIONHISTORYMANAGER_H
