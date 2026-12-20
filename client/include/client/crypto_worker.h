#pragma once
#include <QObject>
#include <QByteArray>
#include <QString>
#include <atomic>

class CryptoWorker : public QObject {
    Q_OBJECT
public:
    CryptoWorker(const QString& cipher,
                 const QByteArray& key,
                 const QString& mode,
                 const QString& padding,
                 QObject* parent = nullptr);

    void cancel() { cancel_ = true; }

public slots:
    void encryptBuffer(const QByteArray& data, const QByteArray& iv);
    void decryptBuffer(const QByteArray& data, const QByteArray& iv);
    void encryptFile(const QString& inPath, const QString& outPath, const QByteArray& iv);
    void decryptFile(const QString& inPath, const QString& outPath, const QByteArray& iv);

signals:
    void progress(int percent);
    void finished(QByteArray result, QByteArray iv);
    void finishedFile(QString outPath, QByteArray iv);
    void error(QString message);

private:
    QString cipher_, mode_, padding_;
    QByteArray key_;
    std::atomic<bool> cancel_{false};

    void processFile(const QString& inPath, const QString& outPath,
                     const QByteArray& iv, bool encrypt);
};