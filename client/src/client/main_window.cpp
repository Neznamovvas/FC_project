#include "client/main_window.h"
#include "client/api_client.h"
#include "client/crypto_worker.h"
#include "client/local_db.h"

#include "sha256.h"
#include "service.h"
#include "dh/dh_service.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTabWidget>
#include <QFileDialog>
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QInputDialog>
#include <QMessageBox>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonDocument>
#include <QThread>
#include <QRandomGenerator>
#include <QUrl>

namespace {

void cleanupWorker(QThread* thread, CryptoWorker* worker) {
    if (worker) worker->deleteLater();
    if (thread) {
        thread->quit();
        thread->wait();
        thread->deleteLater();
    }
}

} 

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    api_ = new ApiClient(this);
    db_  = new LocalDb("client_messages.db");

    auto* tabs = new QTabWidget(this);

    
    auto* accountTab = new QWidget;
    auto* accountLayout = new QVBoxLayout(accountTab);
    loginEdit_ = new QLineEdit; loginEdit_->setPlaceholderText("Логин");
    passwordEdit_ = new QLineEdit; passwordEdit_->setPlaceholderText("Пароль");
    passwordEdit_->setEchoMode(QLineEdit::Password);
    registerBtn_ = new QPushButton("Регистрация");
    loginBtn_ = new QPushButton("Войти");
    accountLayout->addWidget(loginEdit_);
    accountLayout->addWidget(passwordEdit_);
    accountLayout->addWidget(registerBtn_);
    accountLayout->addWidget(loginBtn_);
    tabs->addTab(accountTab, "Аккаунт");

    
    auto* contactsTab = new QWidget;
    auto* contactsLayout = new QVBoxLayout(contactsTab);
    contactsList_ = new QListWidget;
    addContactBtn_ = new QPushButton("Добавить контакт");
    acceptContactBtn_ = new QPushButton("Принять");
    rejectContactBtn_ = new QPushButton("Отклонить");
    deleteContactBtn_ = new QPushButton("Удалить");
    contactsLayout->addWidget(contactsList_);
    contactsLayout->addWidget(addContactBtn_);
    contactsLayout->addWidget(acceptContactBtn_);
    contactsLayout->addWidget(rejectContactBtn_);
    contactsLayout->addWidget(deleteContactBtn_);
    tabs->addTab(contactsTab, "Контакты");

    
    auto* roomsTab = new QWidget;
    auto* roomsLayout = new QVBoxLayout(roomsTab);
    roomsList_ = new QListWidget;
    cipherCombo_ = new QComboBox; cipherCombo_->addItems({"MARS", "Twofish"});
    modeCombo_ = new QComboBox;
    modeCombo_->addItems({"ECB","CBC","PCBC","CFB","OFB","CTR","RandomDelta"});
    paddingCombo_ = new QComboBox;
    paddingCombo_->addItems({"Zeros","ANSI_X923","PKCS7","ISO_10126"});
    createRoomBtn_ = new QPushButton("Создать комнату");
    joinRoomBtn_ = new QPushButton("Подключиться");
    leaveRoomBtn_ = new QPushButton("Отключиться");
    closeRoomBtn_ = new QPushButton("Закрыть комнату");
    refreshRoomsBtn_ = new QPushButton("Обновить");
    roomsLayout->addWidget(roomsList_);
    roomsLayout->addWidget(cipherCombo_);
    roomsLayout->addWidget(modeCombo_);
    roomsLayout->addWidget(paddingCombo_);
    roomsLayout->addWidget(createRoomBtn_);
    roomsLayout->addWidget(joinRoomBtn_);
    roomsLayout->addWidget(leaveRoomBtn_);
    roomsLayout->addWidget(closeRoomBtn_);
    roomsLayout->addWidget(refreshRoomsBtn_);
    tabs->addTab(roomsTab, "Чаты");

    auto* chatTab = new QWidget;
    auto* chatLayout = new QVBoxLayout(chatTab);
    chatView_ = new QTextBrowser;
    inputEdit_ = new QTextEdit;
    inputEdit_->setPlaceholderText("Введите текст сообщения...");
    sendTextBtn_ = new QPushButton("Отправить текст");
    sendFileBtn_ = new QPushButton("Отправить файл");
    progressBar_ = new QProgressBar;
    progressBar_->setVisible(false);
    cancelBtn_ = new QPushButton("Отменить");
    cancelBtn_->setVisible(false);
    chatLayout->addWidget(chatView_);
    chatLayout->addWidget(inputEdit_);
    chatLayout->addWidget(sendTextBtn_);
    chatLayout->addWidget(sendFileBtn_);
    chatLayout->addWidget(progressBar_);
    chatLayout->addWidget(cancelBtn_);
    tabs->addTab(chatTab, "Сообщения");

    setCentralWidget(tabs);
    resize(900, 700);

    connect(tabs, &QTabWidget::currentChanged, this, &MainWindow::onTabChanged);
    connect(registerBtn_, &QPushButton::clicked, this, &MainWindow::onRegister);
    connect(loginBtn_, &QPushButton::clicked, this, &MainWindow::onLogin);
    connect(addContactBtn_, &QPushButton::clicked, this, &MainWindow::onAddContact);
    connect(acceptContactBtn_, &QPushButton::clicked, this, &MainWindow::onAcceptContact);
    connect(rejectContactBtn_, &QPushButton::clicked, this, &MainWindow::onRejectContact);
    connect(deleteContactBtn_, &QPushButton::clicked, this, &MainWindow::onDeleteContact);
    connect(createRoomBtn_, &QPushButton::clicked, this, &MainWindow::onCreateRoom);
    connect(joinRoomBtn_, &QPushButton::clicked, this, &MainWindow::onJoinRoom);
    connect(leaveRoomBtn_, &QPushButton::clicked, this, &MainWindow::onLeaveRoom);
    connect(closeRoomBtn_, &QPushButton::clicked, this, &MainWindow::onCloseRoom);
    connect(sendTextBtn_, &QPushButton::clicked, this, &MainWindow::onSendText);
    connect(sendFileBtn_, &QPushButton::clicked, this, &MainWindow::onSendFile);
    connect(refreshRoomsBtn_, &QPushButton::clicked, this, &MainWindow::onRefreshRooms);

    connect(roomsList_, &QListWidget::currentRowChanged,
            this, &MainWindow::onRoomSelected);

    receiveTimer_ = new QTimer(this);
    connect(receiveTimer_, &QTimer::timeout, this, &MainWindow::onTimerReceive);
    receiveTimer_->start(3000);

    peerKeyTimer_ = new QTimer(this);
    connect(peerKeyTimer_, &QTimer::timeout, this, &MainWindow::onPeerKeyPoll);
    peerKeyTimer_->setInterval(1500);
    peerKeyTimer_->stop();

    roomsRefreshTimer_ = new QTimer(this);
    connect(roomsRefreshTimer_, &QTimer::timeout, this, &MainWindow::onRefreshRooms);
    roomsRefreshTimer_->start(10000);

    contactsRefreshTimer_ = new QTimer(this);
    connect(contactsRefreshTimer_, &QTimer::timeout, this, &MainWindow::onRefreshContacts);
    contactsRefreshTimer_->start(10000);
}

MainWindow::~MainWindow() {
    stopPeerKeyPolling();
    delete db_;
}

void MainWindow::setupDh(const QString& p, const QString& g) {
    dhP_ = BigInt(p.toStdString());
    dhG_ = BigInt(g.toStdString());
    DhParams params{dhP_, dhG_};
    DhService svc(params);
    auto kp = svc.generate_keypair();
    dhPriv_ = kp.private_key;
    dhPub_  = kp.public_key;
}

QByteArray MainWindow::deriveKey(const BigInt& shared) {
    std::string s = shared.convert_to<std::string>();
    auto h = Sha256::hash(s);
    return QByteArray(reinterpret_cast<const char*>(h.data()), (int)h.size());
}

QByteArray MainWindow::generateIv() {
    QByteArray iv(16, 0);
    for (int i = 0; i < 16; ++i)
        iv[i] = (char)(QRandomGenerator::global()->bounded(256));
    return iv;
}

void MainWindow::applyRoomParams(const QString& cipher,
                                 const QString& mode,
                                 const QString& padding) {
    currentCipher_ = cipher;
    currentMode_ = mode;
    currentPadding_ = padding;
}

void MainWindow::resetRoomState() {
    stopPeerKeyPolling();
    sessionKey_.clear();
    dhPriv_ = 0;
    dhPub_ = 0;
    dhP_ = 0;
    dhG_ = 0;
    currentRoom_.clear();
    currentCipher_.clear();
    currentMode_.clear();
    currentPadding_.clear();
}

void MainWindow::startPeerKeyPolling() {
    peerKeyTimer_->start();
}

void MainWindow::stopPeerKeyPolling() {
    peerKeyTimer_->stop();
}

void MainWindow::onPeerKeyPoll() {
    if (currentRoom_.isEmpty() || !sessionKey_.isEmpty()) {
        stopPeerKeyPolling();
        return;
    }

    api_->peerKey(currentRoom_, [this](bool ok, QString peer, QString err) {
        (void)err;
        if (!ok || peer.isEmpty()) return;
        if (dhP_ == 0 || dhPriv_ == 0) {
            stopPeerKeyPolling();
            return;
        }
        DhParams params{dhP_, dhG_};
        DhService svc(params);
        BigInt shared;
        try {
            BigInt peerPub(peer.toStdString());
            shared = svc.compute_shared_secret(dhPriv_, peerPub).value;
        } catch (const std::exception&) {
            return; 
        }
        sessionKey_ = deriveKey(shared);
        stopPeerKeyPolling();
        QMessageBox::information(this, "Ключ", "Сеансовый ключ установлен");
    });
}

void MainWindow::sendTextMessage(QByteArray plain) {
    if (sessionKey_.isEmpty() || currentRoom_.isEmpty()) {
        QMessageBox::warning(this, "Крипто", "Сеансовый ключ или комната не установлены");
        return;
    }
    if (plain.isEmpty()) {
        QMessageBox::warning(this, "Отправка", "Пустое сообщение");
        return;
    }
    QByteArray iv = generateIv();

    auto* worker = new CryptoWorker(currentCipher_, sessionKey_,
                                    currentMode_, currentPadding_);
    auto* thread = new QThread;
    worker->moveToThread(thread);

    connect(thread, &QThread::started, worker, [worker, plain, iv]() {
        worker->encryptBuffer(plain, iv);
    });
    connect(worker, &CryptoWorker::progress, progressBar_, &QProgressBar::setValue);
    connect(worker, &CryptoWorker::error, this,
            [this, worker, thread](QString msg) {
        QMessageBox::warning(this, "Крипто", msg);
        progressBar_->setVisible(false);
        cancelBtn_->setVisible(false);
        cleanupWorker(thread, worker);
    });
    connect(worker, &CryptoWorker::finished, this,
            [this, worker, thread, plain](QByteArray ct, QByteArray ivv) {
        progressBar_->setVisible(false);
        cancelBtn_->setVisible(false);

        QJsonObject msg;
        msg["type"] = "text";
        msg["iv"]   = QString::fromLatin1(ivv.toBase64());
        msg["ct"]   = QString::fromLatin1(ct.toBase64());

        QString payload = QJsonDocument(msg).toJson(QJsonDocument::Compact);

        api_->sendMessage(currentRoom_, payload,
            [this](bool ok, QString err) {
                if (!ok) QMessageBox::warning(this, "Отправка", err);
            });

        db_->saveMessage(currentRoom_, true, "text", "", plain);

        
        chatView_->append("Я: " + QString::fromUtf8(plain));

        cleanupWorker(thread, worker);
    });

    progressBar_->setVisible(true); progressBar_->setValue(0);
    cancelBtn_->setVisible(true);
    connect(cancelBtn_, &QPushButton::clicked, worker, &CryptoWorker::cancel);
    thread->start();
}

void MainWindow::sendFileMessage(QString path) {
    if (sessionKey_.isEmpty() || currentRoom_.isEmpty()) {
        QMessageBox::warning(this, "Крипто", "Сеансовый ключ или комната не установлены");
        return;
    }
    QByteArray iv = generateIv();
    QString tmpEnc = QDir::tempPath() + "/" + QFileInfo(path).fileName() + ".enc";

    QString ext = QFileInfo(path).suffix().toLower();
    QString msgType = (ext == "png" || ext == "jpg" || ext == "jpeg") ? "image" : "file";

    auto* worker = new CryptoWorker(currentCipher_, sessionKey_,
                                    currentMode_, currentPadding_);
    auto* thread = new QThread;
    worker->moveToThread(thread);

    connect(thread, &QThread::started, worker, [worker, path, tmpEnc, iv]() {
        worker->encryptFile(path, tmpEnc, iv);
    });
    connect(worker, &CryptoWorker::progress, progressBar_, &QProgressBar::setValue);
    connect(worker, &CryptoWorker::error, this,
            [this, worker, thread, tmpEnc](QString msg) {
        QMessageBox::warning(this, "Крипто", msg);
        QFile::remove(tmpEnc);
        progressBar_->setVisible(false);
        cancelBtn_->setVisible(false);
        cleanupWorker(thread, worker);
    });
    connect(worker, &CryptoWorker::finishedFile, this,
            [this, worker, thread, tmpEnc, path, msgType](QString, QByteArray ivv) {
        progressBar_->setVisible(false);
        cancelBtn_->setVisible(false);

        QFile f(tmpEnc);
        if (f.open(QIODevice::ReadOnly)) {
            QByteArray ct = f.readAll();
            f.close();

            QJsonObject msg;
            msg["type"] = msgType;
            msg["name"] = QFileInfo(path).fileName();
            msg["iv"]   = QString::fromLatin1(ivv.toBase64());
            msg["ct"]   = QString::fromLatin1(ct.toBase64());

            QString payload = QJsonDocument(msg).toJson(QJsonDocument::Compact);

            api_->sendMessage(currentRoom_, payload,
                [this](bool ok, QString err) {
                    if (!ok) QMessageBox::warning(this, "Отправка", err);
                });

            
            if (msgType == "image") {
                QFile orig(path);
                if (orig.open(QIODevice::ReadOnly)) {
                    QByteArray pt = orig.readAll();
                    QString b64 = QString::fromLatin1(pt.toBase64());
                    chatView_->append("Я: " + QString(
                        "<img src=\"data:image/png;base64,%1\" width=\"300\">").arg(b64));
                } else {
                    chatView_->append("Я: [изображение: " + QFileInfo(path).fileName() + "]");
                }
            } else {
                chatView_->append("Я: [файл: " + QFileInfo(path).fileName() + "]");
            }
        }
        QFile::remove(tmpEnc);
        cleanupWorker(thread, worker);
    });

    progressBar_->setVisible(true); progressBar_->setValue(0);
    cancelBtn_->setVisible(true);
    connect(cancelBtn_, &QPushButton::clicked, worker, &CryptoWorker::cancel);
    thread->start();
}

void MainWindow::handleIncoming(const QByteArray& raw) {
    QJsonDocument doc = QJsonDocument::fromJson(raw);
    if (!doc.isObject()) return;
    QJsonObject msg = doc.object();

    QString type = msg["type"].toString();
    QByteArray iv = QByteArray::fromBase64(msg["iv"].toString().toLatin1());
    QByteArray ct = QByteArray::fromBase64(msg["ct"].toString().toLatin1());
    QString name  = msg["name"].toString();

    if (sessionKey_.isEmpty()) return;

    auto* worker = new CryptoWorker(currentCipher_, sessionKey_,
                                    currentMode_, currentPadding_);
    auto* thread = new QThread;
    worker->moveToThread(thread);

    connect(thread, &QThread::started, worker, [worker, ct, iv]() {
        worker->decryptBuffer(ct, iv);
    });
    connect(worker, &CryptoWorker::finished, this,
            [this, worker, thread, type, name](QByteArray pt, QByteArray) {
        if (type == "text") {
            chatView_->append("Собеседник: " + QString::fromUtf8(pt));
        } else if (type == "image") {
            QString b64 = QString::fromLatin1(pt.toBase64());
            chatView_->append("Собеседник: " + QString(
                "<img src=\"data:image/png;base64,%1\" width=\"300\">").arg(b64));
        } else if (type == "file") {
            QString savePath = QFileDialog::getSaveFileName(this, "Сохранить файл", name);
            if (!savePath.isEmpty()) {
                QFile f(savePath);
                if (f.open(QIODevice::WriteOnly)) {
                    f.write(pt);
                    f.close();
                    chatView_->append("Собеседник: файл сохранён: " + savePath);
                }
            }
        }
        db_->saveMessage(currentRoom_, false, type, name, pt);
        cleanupWorker(thread, worker);
    });
    connect(worker, &CryptoWorker::error, this,
            [this, worker, thread](QString msg) {
        QMessageBox::warning(this, "Дешифрование", msg);
        cleanupWorker(thread, worker);
    });
    thread->start();
}

void MainWindow::refreshRooms() {
    if (api_->token().isEmpty()) return;
    api_->roomsList([this](bool ok, QJsonArray arr) {
        if (!ok) return;
        QString selectedRoom = currentRoom_;
        roomsList_->blockSignals(true);
        roomsList_->clear();
        for (const auto& v : arr) {
            QJsonObject o = v.toObject();
            QString roomId  = o["room_id"].toString();
            QString peer    = o["peer"].toString();
            QString cipher  = o["cipher"].toString();
            QString mode    = o["mode"].toString();
            QString padding = o["padding"].toString();
            QString p       = o["p"].toString();
            QString g       = o["g"].toString();
            auto* item = new QListWidgetItem(
                QString("%1 [%2/%3/%4] — %5").arg(peer, cipher, mode, padding, roomId));
            item->setData(Qt::UserRole,     roomId);
            item->setData(Qt::UserRole + 1, cipher);
            item->setData(Qt::UserRole + 2, mode);
            item->setData(Qt::UserRole + 3, padding);
            item->setData(Qt::UserRole + 4, p);
            item->setData(Qt::UserRole + 5, g);
            roomsList_->addItem(item);
            if (roomId == selectedRoom)
                roomsList_->setCurrentItem(item);
        }
        roomsList_->blockSignals(false);
    });
}

void MainWindow::loadHistory(const QString& roomId) {
    chatView_->clear();
    auto msgs = db_->loadMessages(roomId);
    for (const auto& m : msgs) {
        QString prefix = m.outgoing ? "Я: " : "Собеседник: ";
        if (m.type == "image") {
            QString b64 = QString::fromLatin1(m.content.toBase64());
            chatView_->append(prefix + QString(
                "<img src=\"data:image/png;base64,%1\" width=\"300\">").arg(b64));
        } else if (m.type == "file") {
            chatView_->append(prefix + "[файл: " + m.name + "]");
        } else {
            chatView_->append(prefix + QString::fromUtf8(m.content));
        }
    }
}

void MainWindow::onRoomSelected(int row) {
    if (row < 0) return;
    auto* item = roomsList_->item(row);
    if (!item) return;

    QString roomId = item->data(Qt::UserRole).toString();
    if (roomId == currentRoom_) return;

    resetRoomState();
    currentRoom_ = roomId;
    applyRoomParams(item->data(Qt::UserRole + 1).toString(),
                    item->data(Qt::UserRole + 2).toString(),
                    item->data(Qt::UserRole + 3).toString());

    QString p = item->data(Qt::UserRole + 4).toString();
    QString g = item->data(Qt::UserRole + 5).toString();
    if (!p.isEmpty() && !g.isEmpty()) {
        setupDh(p, g);
    } else {
        api_->roomInfo(roomId, [this, roomId](bool ok, QJsonObject info) {
            if (!ok || currentRoom_ != roomId) return;
            QString p2 = info["p"].toString();
            QString g2 = info["g"].toString();
            if (p2.isEmpty() || g2.isEmpty()) return;
            for (int i = 0; i < roomsList_->count(); ++i) {
                auto* it = roomsList_->item(i);
                if (it->data(Qt::UserRole).toString() == roomId) {
                    it->setData(Qt::UserRole + 4, p2);
                    it->setData(Qt::UserRole + 5, g2);
                    break;
                }
            }
            setupDh(p2, g2);
        });
    }

    loadHistory(currentRoom_);
}

void MainWindow::onRefreshRooms() {
    refreshRooms();
}

void MainWindow::onRegister() {
    api_->registerUser(loginEdit_->text(), passwordEdit_->text(),
        [this](bool ok, QString err) {
            QMessageBox::information(this, "Регистрация",
                ok ? "Успешно" : "Ошибка: " + err);
        });
}

void MainWindow::onLogin() {
    api_->login(loginEdit_->text(), passwordEdit_->text(),
        [this](bool ok, QString token, QString err) {
            (void)token;
            if (ok) {
                QMessageBox::information(this, "Вход", "Токен получен");
                refreshRooms();
                refreshContacts();
            } else {
                QMessageBox::warning(this, "Вход", "Ошибка: " + err);
            }
        });
}

void MainWindow::onAddContact() {
    QString to = QInputDialog::getText(this, "Контакт", "Логин:");
    if (to.isEmpty()) return;
    api_->contactRequest(to, [this](bool ok, QString err) {
        QMessageBox::information(this, "Контакт",
            ok ? "Запрос отправлен" : "Ошибка: " + err);
        if (ok) refreshContacts();
    });
}

void MainWindow::onAcceptContact() {
    auto* it = contactsList_->currentItem();
    if (!it) return;
    QString from      = it->data(Qt::UserRole).toString();
    QString direction = it->data(Qt::UserRole + 1).toString();
    QString status    = it->data(Qt::UserRole + 2).toString();

    if (direction != "incoming" || status != "pending") {
        QMessageBox::warning(this, "Контакт",
            "Принять можно только входящий запрос со статусом pending");
        return;
    }
    api_->contactAccept(from, [this](bool ok, QString err) {
        QMessageBox::information(this, "Контакт",
            ok ? "Принято" : "Ошибка: " + err);
        if (ok) refreshContacts();
    });
}

void MainWindow::onRejectContact() {
    auto* it = contactsList_->currentItem();
    if (!it) return;
    QString from      = it->data(Qt::UserRole).toString();
    QString direction = it->data(Qt::UserRole + 1).toString();
    QString status    = it->data(Qt::UserRole + 2).toString();

    if (direction != "incoming" || status != "pending") {
        QMessageBox::warning(this, "Контакт",
            "Отклонить можно только входящий запрос со статусом pending");
        return;
    }
    api_->contactReject(from, [this](bool ok, QString err) {
        QMessageBox::information(this, "Контакт",
            ok ? "Отклонено" : "Ошибка: " + err);
        if (ok) refreshContacts();
    });
}

void MainWindow::onDeleteContact() {
    auto* it = contactsList_->currentItem();
    if (!it) return;
    QString login = it->data(Qt::UserRole).toString();
    api_->contactDelete(login, [this](bool ok, QString err) {
        QMessageBox::information(this, "Контакт",
            ok ? "Удалено" : "Ошибка: " + err);
        if (ok) refreshContacts();
    });
}

void MainWindow::onCreateRoom() {
    QString peer = QInputDialog::getText(this, "Комната", "Логин собеседника:");
    if (peer.isEmpty()) return;

    QString cipher = cipherCombo_->currentText();
    QString mode = modeCombo_->currentText();
    QString padding = paddingCombo_->currentText();

    api_->createRoom(peer, cipher, mode, padding,
        [this, cipher, mode, padding](bool ok, QJsonObject obj) {
            if (!ok) {
                QMessageBox::warning(this, "Комната", "Ошибка: " + obj["error"].toString());
                return;
            }
            QString roomId = obj["room_id"].toString();
            resetRoomState();
            currentRoom_ = roomId;
            applyRoomParams(obj["cipher"].toString(cipher),
                            obj["mode"].toString(mode),
                            obj["padding"].toString(padding));

            setupDh(obj["p"].toString(), obj["g"].toString());
            QString pub = QString::fromStdString(
                dhPub_.convert_to<std::string>());

            api_->joinRoom(roomId, pub, [this, roomId](bool ok2, QJsonObject joinObj) {
                if (!ok2) {
                    QMessageBox::warning(this, "Комната",
                        "Ошибка публикации ключа: " + joinObj["error"].toString());
                    return;
                }
                QString peerKey = joinObj["peer_public_key"].toString();
                if (!peerKey.isEmpty()) {
                    try {
                        DhParams params{dhP_, dhG_};
                        DhService svc(params);
                        BigInt peerPub(peerKey.toStdString());
                        BigInt shared = svc.compute_shared_secret(dhPriv_, peerPub).value;
                        sessionKey_ = deriveKey(shared);
                    } catch (const std::exception&) {
                        startPeerKeyPolling();
                    }
                } else {
                    startPeerKeyPolling();
                }
                QMessageBox::information(this, "Комната", "Создана: " + roomId);
                refreshRooms();
            });
        });
}

void MainWindow::onJoinRoom() {
    auto* it = roomsList_->currentItem();
    if (!it) {
        QMessageBox::warning(this, "Join", "Не выбрана комната");
        return;
    }
    QString roomId  = it->data(Qt::UserRole).toString();
    QString cipher  = it->data(Qt::UserRole + 1).toString();
    QString mode    = it->data(Qt::UserRole + 2).toString();
    QString padding = it->data(Qt::UserRole + 3).toString();
    QString p       = it->data(Qt::UserRole + 4).toString();
    QString g       = it->data(Qt::UserRole + 5).toString();

    if (roomId.isEmpty()) {
        QMessageBox::warning(this, "Join", "Не выбрана комната");
        return;
    }

    if (p.isEmpty() || g.isEmpty()) {
        api_->roomInfo(roomId, [this, roomId, cipher, mode, padding](bool ok, QJsonObject info) {
            if (!ok) {
                QMessageBox::warning(this, "Join", "Не удалось получить параметры комнаты");
                return;
            }
            QString p2 = info["p"].toString();
            QString g2 = info["g"].toString();
            if (p2.isEmpty() || g2.isEmpty()) {
                QMessageBox::warning(this, "Join", "Сервер не отдал DH-параметры");
                return;
            }
            resetRoomState();
            currentRoom_ = roomId;
            applyRoomParams(info["cipher"].toString(cipher),
                            info["mode"].toString(mode),
                            info["padding"].toString(padding));
            setupDh(p2, g2);

            QString pub = QString::fromStdString(dhPub_.convert_to<std::string>());
            api_->joinRoom(roomId, pub, [this, roomId](bool ok2, QJsonObject obj) {
                if (!ok2) {
                    QMessageBox::warning(this, "Join", obj["error"].toString());
                    return;
                }
                applyRoomParams(obj["cipher"].toString(),
                                obj["mode"].toString(),
                                obj["padding"].toString());
                loadHistory(roomId);

                QString peer = obj["peer_public_key"].toString();
                if (!peer.isEmpty()) {
                    try {
                        DhParams params{dhP_, dhG_};
                        DhService svc(params);
                        BigInt peerPub(peer.toStdString());
                        BigInt shared = svc.compute_shared_secret(dhPriv_, peerPub).value;
                        sessionKey_ = deriveKey(shared);
                        QMessageBox::information(this, "Join", "Ключ установлен");
                    } catch (const std::exception& e) {
                        QMessageBox::warning(this, "Join",
                            QString("Некорректный ключ собеседника: ") + e.what());
                        startPeerKeyPolling();
                    }
                } else {
                    startPeerKeyPolling();
                }
            });
        });
        return;
    }

    resetRoomState();
    currentRoom_ = roomId;
    applyRoomParams(cipher, mode, padding);
    setupDh(p, g);

    QString pub = QString::fromStdString(dhPub_.convert_to<std::string>());
    api_->joinRoom(roomId, pub,
        [this, roomId](bool ok, QJsonObject obj) {
            if (!ok) {
                QMessageBox::warning(this, "Join", obj["error"].toString());
                return;
            }
            applyRoomParams(obj["cipher"].toString(),
                            obj["mode"].toString(),
                            obj["padding"].toString());
            loadHistory(roomId);

            QString peer = obj["peer_public_key"].toString();
            if (!peer.isEmpty()) {
                try {
                    DhParams params{dhP_, dhG_};
                    DhService svc(params);
                    BigInt peerPub(peer.toStdString());
                    BigInt shared = svc.compute_shared_secret(dhPriv_, peerPub).value;
                    sessionKey_ = deriveKey(shared);
                    QMessageBox::information(this, "Join", "Ключ установлен");
                } catch (const std::exception& e) {
                    QMessageBox::warning(this, "Join",
                        QString("Некорректный ключ собеседника: ") + e.what());
                    startPeerKeyPolling();
                }
            } else {
                startPeerKeyPolling();
            }
        });
}

void MainWindow::onLeaveRoom() {
    auto* it = roomsList_->currentItem();
    QString roomId = it ? it->data(Qt::UserRole).toString() : currentRoom_;
    if (roomId.isEmpty()) {
        QMessageBox::warning(this, "Leave", "Не выбрана комната");
        return;
    }
    api_->leaveRoom(roomId, [this, roomId](bool ok, QString err) {
        if (ok) {
            for (int i = 0; i < roomsList_->count(); ++i) {
                if (roomsList_->item(i)->data(Qt::UserRole).toString() == roomId) {
                    delete roomsList_->takeItem(i);
                    break;
                }
            }
            if (currentRoom_ == roomId) {
                resetRoomState();
                chatView_->clear();
            }
        }
        QMessageBox::information(this, "Leave",
            ok ? "Отключено" : "Ошибка: " + err);
    });
}

void MainWindow::onCloseRoom() {
    auto* it = roomsList_->currentItem();
    QString roomId = it ? it->data(Qt::UserRole).toString() : currentRoom_;
    if (roomId.isEmpty()) {
        QMessageBox::warning(this, "Close", "Не выбрана комната");
        return;
    }
    api_->closeRoom(roomId, [this, roomId](bool ok, QString err) {
        if (ok) {
            for (int i = 0; i < roomsList_->count(); ++i) {
                if (roomsList_->item(i)->data(Qt::UserRole).toString() == roomId) {
                    delete roomsList_->takeItem(i);
                    break;
                }
            }
            if (currentRoom_ == roomId) {
                resetRoomState();
                chatView_->clear();
            }
        }
        QMessageBox::information(this, "Close",
            ok ? "Комната закрыта" : "Ошибка: " + err);
    });
}

void MainWindow::onSendText() {
    if (currentRoom_.isEmpty()) {
        QMessageBox::warning(this, "Отправка", "Не выбрана комната");
        return;
    }
    QByteArray plain = inputEdit_->toPlainText().toUtf8();
    if (plain.isEmpty()) {
        QMessageBox::warning(this, "Отправка", "Пустое сообщение");
        return;
    }
    sendTextMessage(plain);
    inputEdit_->clear();
}

void MainWindow::onSendFile() {
    if (currentRoom_.isEmpty()) {
        QMessageBox::warning(this, "Отправка", "Не выбрана комната");
        return;
    }
    QString path = QFileDialog::getOpenFileName(this, "Выбрать файл");
    if (path.isEmpty()) return;
    sendFileMessage(path);
}

void MainWindow::onReceive() {
    if (currentRoom_.isEmpty() || api_->token().isEmpty()) return;
    api_->receiveMessages(currentRoom_,
        [this](bool ok, QStringList msgs, QString err) {
            (void)err;
            if (!ok) return;
            for (auto& m : msgs) {
                handleIncoming(m.toUtf8());
            }
        });
}

void MainWindow::onTimerReceive() {
    onReceive();
}

void MainWindow::onRefreshContacts() {
    refreshContacts();
}

void MainWindow::onTabChanged(int index) {
    if (index == 1) {
        refreshContacts();
    }
}

void MainWindow::refreshContacts() {
    if (api_->token().isEmpty()) return;
    QString selectedLogin;
    if (auto* cur = contactsList_->currentItem())
        selectedLogin = cur->data(Qt::UserRole).toString();

    api_->contactsList([this, selectedLogin](bool ok, QJsonArray arr) {
        if (!ok) return;
        contactsList_->blockSignals(true);
        contactsList_->clear();
        QListWidgetItem* toSelect = nullptr;
        for (const auto& v : arr) {
            QJsonObject o = v.toObject();
            QString login     = o["login"].toString();
            QString status    = o["status"].toString();
            QString direction = o["direction"].toString();

            QString label = QString("%1 (%2)").arg(login, status);
            if (direction == "incoming")
                label += "  ← входящий";
            else if (direction == "outgoing")
                label += "  → исходящий";
            else if (direction == "mutual")
                label += "  ✓";

            auto* item = new QListWidgetItem(label);
            item->setData(Qt::UserRole,     login);
            item->setData(Qt::UserRole + 1, direction);
            item->setData(Qt::UserRole + 2, status);
            contactsList_->addItem(item);
            if (login == selectedLogin) toSelect = item;
        }
        if (toSelect) contactsList_->setCurrentItem(toSelect);
        contactsList_->blockSignals(false);
    });
}