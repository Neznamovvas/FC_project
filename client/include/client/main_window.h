#pragma once
#include <QMainWindow>
#include <QTabWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QListWidget>
#include <QTextBrowser>
#include <QTextEdit>
#include <QProgressBar>
#include <QComboBox>
#include <QTimer>
#include "bigint_utils.h"

class ApiClient;
class CryptoWorker;
class LocalDb;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

private slots:
    void onRegister();
    void onLogin();
    void onAddContact();
    void onAcceptContact();
    void onRejectContact();
    void onDeleteContact();
    void onCreateRoom();
    void onJoinRoom();
    void onLeaveRoom();
    void onCloseRoom();
    void onSendText();
    void onSendFile();
    void onReceive();
    void onTimerReceive();
    void onPeerKeyPoll();
    void onRoomSelected(int row);
    void onRefreshRooms();
    void onRefreshContacts();
    void onTabChanged(int index);

private:
    ApiClient* api_ = nullptr;
    LocalDb* db_ = nullptr;

    BigInt dhP_, dhG_, dhPriv_, dhPub_;
    QByteArray sessionKey_;

    QString currentRoom_;
    QString currentCipher_;
    QString currentMode_;
    QString currentPadding_;

    QLineEdit* loginEdit_;
    QLineEdit* passwordEdit_;
    QPushButton* registerBtn_;
    QPushButton* loginBtn_;

    QListWidget* contactsList_;
    QPushButton* addContactBtn_;
    QPushButton* acceptContactBtn_;
    QPushButton* rejectContactBtn_;
    QPushButton* deleteContactBtn_;

    QListWidget* roomsList_;
    QComboBox* cipherCombo_;
    QComboBox* modeCombo_;
    QComboBox* paddingCombo_;
    QPushButton* createRoomBtn_;
    QPushButton* joinRoomBtn_;
    QPushButton* leaveRoomBtn_;
    QPushButton* closeRoomBtn_;
    QPushButton* refreshRoomsBtn_;

    QTextBrowser* chatView_;
    QTextEdit* inputEdit_;
    QPushButton* sendTextBtn_;
    QPushButton* sendFileBtn_;
    QProgressBar* progressBar_;
    QPushButton* cancelBtn_;

    QTimer* receiveTimer_ = nullptr;
    QTimer* peerKeyTimer_ = nullptr;
    QTimer* roomsRefreshTimer_ = nullptr;
    QTimer* contactsRefreshTimer_ = nullptr; 

    void setupDh(const QString& p, const QString& g);
    QByteArray deriveKey(const BigInt& shared);
    QByteArray generateIv();

    void sendTextMessage(QByteArray plain);
    void sendFileMessage(QString path);
    void handleIncoming(const QByteArray& raw);

    void startPeerKeyPolling();
    void stopPeerKeyPolling();

    void refreshRooms();
    void refreshContacts();
    void loadHistory(const QString& roomId);

    void applyRoomParams(const QString& cipher,
                         const QString& mode,
                         const QString& padding);
    void resetRoomState();
};