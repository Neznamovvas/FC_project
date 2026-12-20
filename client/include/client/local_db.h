#pragma once
#include <QString>
#include <QList>
#include <QByteArray>

struct LocalMessage {
    bool outgoing;
    QString type;
    QString name;
    QByteArray content;
};

class LocalDb {
public:
    explicit LocalDb(const QString& path);
    ~LocalDb();

    void saveMessage(const QString& roomId, bool outgoing,
                     const QString& type, const QString& name,
                     const QByteArray& content);
    QList<LocalMessage> loadMessages(const QString& roomId);

private:
    struct Impl;
    Impl* impl_;
};