#include "client/api_client.h"
#include <QJsonDocument>
#include <QJsonArray>
#include <QUrl>

ApiClient::ApiClient(QObject* parent) : QObject(parent) {
    nam_ = new QNetworkAccessManager(this);
}

QNetworkReply* ApiClient::postJson(const QString& path, const QJsonObject& body) {
    QUrl url(base_ + path);
    QNetworkRequest req(url);
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    QByteArray data = QJsonDocument(body).toJson(QJsonDocument::Compact);
    return nam_->post(req, data);
}

QNetworkReply* ApiClient::getJson(const QString& path) {
    QUrl url(base_ + path);
    QNetworkRequest req(url);
    return nam_->get(req);
}

QNetworkReply* ApiClient::deleteJson(const QString& path) {
    QUrl url(base_ + path);
    QNetworkRequest req(url);
    return nam_->deleteResource(req);
}

QJsonObject ApiClient::parseReply(QNetworkReply* r, QString& err) {
    QByteArray data = r->readAll();
    auto doc = QJsonDocument::fromJson(data);
    if (!doc.isObject()) {
        err = "invalid JSON response";
        return {};
    }
    return doc.object();
}

void ApiClient::registerUser(const QString& login, const QString& password,
                             std::function<void(bool, QString)> cb) {
    QJsonObject o; o["login"] = login; o["password"] = password;
    auto* r = postJson("/api/register", o);
    connect(r, &QNetworkReply::finished, this, [this, r, cb]() {
        QString err; auto j = parseReply(r, err);
        bool ok = r->error() == QNetworkReply::NoError && !j.contains("error");
        cb(ok, j.contains("error") ? j["error"].toString() : err);
        r->deleteLater();
    });
}

void ApiClient::login(const QString& login, const QString& password,
                      std::function<void(bool, QString, QString)> cb) {
    QJsonObject o; o["login"] = login; o["password"] = password;
    auto* r = postJson("/api/login", o);
    connect(r, &QNetworkReply::finished, this, [this, r, cb]() {
        QString err; auto j = parseReply(r, err);
        bool ok = r->error() == QNetworkReply::NoError && j.contains("token");
        if (ok) token_ = j["token"].toString();
        cb(ok, token_, j.contains("error") ? j["error"].toString() : err);
        r->deleteLater();
    });
}

void ApiClient::logout(std::function<void(bool)> cb) {
    QJsonObject o; o["token"] = token_;
    auto* r = postJson("/api/logout", o);
    connect(r, &QNetworkReply::finished, this, [this, r, cb]() {
        cb(r->error() == QNetworkReply::NoError);
        token_.clear();
        r->deleteLater();
    });
}

void ApiClient::contactsList(std::function<void(bool, QJsonArray)> cb) {
    auto* r = getJson("/api/contacts?token=" + token_);
    connect(r, &QNetworkReply::finished, this, [this, r, cb]() {
        QString err; auto j = parseReply(r, err);
        bool ok = r->error() == QNetworkReply::NoError && j.contains("contacts");
        cb(ok, j.value("contacts").toArray());
        r->deleteLater();
    });
}

void ApiClient::contactRequest(const QString& to, std::function<void(bool, QString)> cb) {
    QJsonObject o; o["token"] = token_; o["to"] = to;
    auto* r = postJson("/api/contacts/request", o);
    connect(r, &QNetworkReply::finished, this, [this, r, cb]() {
        QString err; auto j = parseReply(r, err);
        bool ok = r->error() == QNetworkReply::NoError && !j.contains("error");
        cb(ok, j.contains("error") ? j["error"].toString() : err);
        r->deleteLater();
    });
}

void ApiClient::contactAccept(const QString& from, std::function<void(bool, QString)> cb) {
    QJsonObject o; o["token"] = token_; o["from"] = from;
    auto* r = postJson("/api/contacts/accept", o);
    connect(r, &QNetworkReply::finished, this, [this, r, cb]() {
        QString err; auto j = parseReply(r, err);
        bool ok = r->error() == QNetworkReply::NoError && !j.contains("error");
        cb(ok, j.contains("error") ? j["error"].toString() : err);
        r->deleteLater();
    });
}

void ApiClient::contactReject(const QString& from, std::function<void(bool, QString)> cb) {
    QJsonObject o; o["token"] = token_; o["from"] = from;
    auto* r = postJson("/api/contacts/reject", o);
    connect(r, &QNetworkReply::finished, this, [this, r, cb]() {
        QString err; auto j = parseReply(r, err);
        bool ok = r->error() == QNetworkReply::NoError && !j.contains("error");
        cb(ok, j.contains("error") ? j["error"].toString() : err);
        r->deleteLater();
    });
}

void ApiClient::contactDelete(const QString& login, std::function<void(bool, QString)> cb) {
    auto* r = deleteJson("/api/contacts/" + QUrl::toPercentEncoding(login) + "?token=" + token_);
    connect(r, &QNetworkReply::finished, this, [this, r, cb]() {
        QString err; auto j = parseReply(r, err);
        bool ok = r->error() == QNetworkReply::NoError && !j.contains("error");
        cb(ok, j.contains("error") ? j["error"].toString() : err);
        r->deleteLater();
    });
}

void ApiClient::roomsList(std::function<void(bool, QJsonArray)> cb) {
    auto* r = getJson("/api/rooms?token=" + token_);
    connect(r, &QNetworkReply::finished, this, [this, r, cb]() {
        QString err; auto j = parseReply(r, err);
        bool ok = r->error() == QNetworkReply::NoError && j.contains("rooms");
        cb(ok, j.value("rooms").toArray());
        r->deleteLater();
    });
}

void ApiClient::roomInfo(const QString& roomId, std::function<void(bool, QJsonObject)> cb) {
    auto* r = getJson("/api/rooms/" + roomId + "?token=" + token_);
    connect(r, &QNetworkReply::finished, this, [this, r, cb]() {
        QString err; auto j = parseReply(r, err);
        bool ok = r->error() == QNetworkReply::NoError && !j.contains("error");
        cb(ok, j);
        r->deleteLater();
    });
}

void ApiClient::createRoom(const QString& peer, const QString& cipher,
                           const QString& mode, const QString& padding,
                           std::function<void(bool, QJsonObject)> cb) {
    QJsonObject o;
    o["token"] = token_;
    o["peer"] = peer;
    o["cipher"] = cipher;
    o["mode"] = mode;
    o["padding"] = padding;
    auto* r = postJson("/api/rooms", o);
    connect(r, &QNetworkReply::finished, this, [this, r, cb]() {
        QString err; auto j = parseReply(r, err);
        bool ok = r->error() == QNetworkReply::NoError && j.contains("room_id");
        cb(ok, j);
        r->deleteLater();
    });
}

void ApiClient::joinRoom(const QString& roomId, const QString& publicKey,
                         std::function<void(bool, QJsonObject)> cb) {
    QJsonObject o; o["token"] = token_; o["public_key"] = publicKey;
    auto* r = postJson("/api/rooms/" + roomId + "/join", o);
    connect(r, &QNetworkReply::finished, this, [this, r, cb]() {
        QString err; auto j = parseReply(r, err);
        bool ok = r->error() == QNetworkReply::NoError && j.contains("peer_public_key");
        cb(ok, j);
        r->deleteLater();
    });
}

void ApiClient::leaveRoom(const QString& roomId, std::function<void(bool, QString)> cb) {
    QJsonObject o; o["token"] = token_;
    auto* r = postJson("/api/rooms/" + roomId + "/leave", o);
    connect(r, &QNetworkReply::finished, this, [this, r, cb]() {
        QString err; auto j = parseReply(r, err);
        bool ok = r->error() == QNetworkReply::NoError && !j.contains("error");
        cb(ok, j.contains("error") ? j["error"].toString() : err);
        r->deleteLater();
    });
}

void ApiClient::peerKey(const QString& roomId, std::function<void(bool, QString, QString)> cb) {
    auto* r = getJson("/api/rooms/" + roomId + "/peer_key?token=" + token_);
    connect(r, &QNetworkReply::finished, this, [this, r, cb]() {
        QString err; auto j = parseReply(r, err);
        bool ok = r->error() == QNetworkReply::NoError && j.contains("peer_public_key");
        cb(ok, j.value("peer_public_key").toString(),
           j.contains("error") ? j["error"].toString() : err);
        r->deleteLater();
    });
}

void ApiClient::closeRoom(const QString& roomId, std::function<void(bool, QString)> cb) {
    QJsonObject o; o["token"] = token_;
    auto* r = postJson("/api/rooms/" + roomId + "/close", o);
    connect(r, &QNetworkReply::finished, this, [this, r, cb]() {
        QString err; auto j = parseReply(r, err);
        bool ok = r->error() == QNetworkReply::NoError && !j.contains("error");
        cb(ok, j.contains("error") ? j["error"].toString() : err);
        r->deleteLater();
    });
}

void ApiClient::sendMessage(const QString& roomId, const QString& ciphertext,
                            std::function<void(bool, QString)> cb) {
    QJsonObject o; o["token"] = token_; o["ciphertext"] = ciphertext;
    auto* r = postJson("/api/rooms/" + roomId + "/send", o);
    connect(r, &QNetworkReply::finished, this, [this, r, cb]() {
        QString err; auto j = parseReply(r, err);
        bool ok = r->error() == QNetworkReply::NoError && !j.contains("error");
        cb(ok, j.contains("error") ? j["error"].toString() : err);
        r->deleteLater();
    });
}

void ApiClient::receiveMessages(const QString& roomId,
                                std::function<void(bool, QStringList, QString)> cb) {
    auto* r = getJson("/api/rooms/" + roomId + "/receive?token=" + token_);
    connect(r, &QNetworkReply::finished, this, [this, r, cb]() {
        QString err; auto j = parseReply(r, err);
        bool ok = r->error() == QNetworkReply::NoError && j.contains("messages");
        QStringList list;
        if (ok) {
            const QJsonArray arr = j["messages"].toArray();
            for (const auto& v : arr)
                list.append(v.toObject().value("ciphertext").toString());
        }
        cb(ok, list, j.contains("error") ? j["error"].toString() : err);
        r->deleteLater();
    });
}