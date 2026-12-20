#pragma once
#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QJsonObject>
#include <QJsonArray>
#include <QString>
#include <QStringList>
#include <functional>

class ApiClient : public QObject {
    Q_OBJECT
public:
    explicit ApiClient(QObject* parent = nullptr);

    void setBaseUrl(const QString& url) { base_ = url; }
    QString token() const { return token_; }
    void setToken(const QString& t) { token_ = t; }

    void registerUser(const QString& login, const QString& password,
                      std::function<void(bool, QString)> cb);
    void login(const QString& login, const QString& password,
               std::function<void(bool, QString, QString)> cb);
    void logout(std::function<void(bool)> cb);

    void contactsList(std::function<void(bool, QJsonArray)> cb);
    void contactRequest(const QString& to, std::function<void(bool, QString)> cb);
    void contactAccept(const QString& from, std::function<void(bool, QString)> cb);
    void contactReject(const QString& from, std::function<void(bool, QString)> cb);
    void contactDelete(const QString& login, std::function<void(bool, QString)> cb);

    void roomsList(std::function<void(bool, QJsonArray)> cb);
    void roomInfo(const QString& roomId, std::function<void(bool, QJsonObject)> cb);
    void createRoom(const QString& peer, const QString& cipher,
                    const QString& mode, const QString& padding,
                    std::function<void(bool, QJsonObject)> cb);
    void joinRoom(const QString& roomId, const QString& publicKey,
                  std::function<void(bool, QJsonObject)> cb);
    void leaveRoom(const QString& roomId, std::function<void(bool, QString)> cb);
    void peerKey(const QString& roomId, std::function<void(bool, QString, QString)> cb);
    void closeRoom(const QString& roomId, std::function<void(bool, QString)> cb);

    void sendMessage(const QString& roomId, const QString& ciphertext,
                     std::function<void(bool, QString)> cb);
    void receiveMessages(const QString& roomId,
                         std::function<void(bool, QStringList, QString)> cb);

private:
    QNetworkAccessManager* nam_;
    QString base_ = "http://localhost:8080";
    QString token_;

    QNetworkReply* postJson(const QString& path, const QJsonObject& body);
    QNetworkReply* getJson(const QString& path);
    QNetworkReply* deleteJson(const QString& path);
    QJsonObject parseReply(QNetworkReply* r, QString& err);
};