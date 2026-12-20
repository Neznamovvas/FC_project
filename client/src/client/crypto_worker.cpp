#include "client/crypto_worker.h"

#include "cipher_interfaces.h"
#include "mars/mars.h"
#include "twofish/twofish.h"
#include <memory>
#include <vector>
#include <algorithm>
#include <QFile>

namespace {

CipherMode toMode(const QString& m) {
    if (m == "ECB")         return CipherMode::ECB;
    if (m == "CBC")         return CipherMode::CBC;
    if (m == "PCBC")        return CipherMode::PCBC;
    if (m == "CFB")         return CipherMode::CFB;
    if (m == "OFB")         return CipherMode::OFB;
    if (m == "CTR")         return CipherMode::CTR;
    if (m == "RandomDelta") return CipherMode::RANDOM_DELTA;
    return CipherMode::ECB;
}

PaddingMode toPadding(const QString& p) {
    if (p == "Zeros")     return PaddingMode::ZEROS;
    if (p == "ANSI_X923") return PaddingMode::ANSI_X923;
    if (p == "PKCS7")     return PaddingMode::PKCS7;
    if (p == "ISO_10126") return PaddingMode::ISO_10126;
    return PaddingMode::PKCS7;
}

std::vector<uint8_t> toVec(const QByteArray& a) {
    return std::vector<uint8_t>(a.begin(), a.end());
}
QByteArray toQ(const std::vector<uint8_t>& v) {
    return QByteArray(reinterpret_cast<const char*>(v.data()), (int)v.size());
}

constexpr size_t CHUNK_SIZE = 64 * 1024;

} // namespace

CryptoWorker::CryptoWorker(const QString& cipher,
                           const QByteArray& key,
                           const QString& mode,
                           const QString& padding,
                           QObject* parent)
    : QObject(parent), cipher_(cipher), mode_(mode), padding_(padding), key_(key) {}

void CryptoWorker::processFile(const QString& inPath, const QString& outPath,
                                const QByteArray& iv, bool encrypt) {
    try {
        cancel_ = false;

        QFile in(inPath);
        if (!in.open(QIODevice::ReadOnly)) {
            emit error("Не удалось открыть входной файл");
            return;
        }
        QFile out(outPath);
        if (!out.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            emit error("Не удалось открыть выходной файл");
            return;
        }

        std::shared_ptr<ISymmetricCipher> cipher;
        if (cipher_ == "MARS") cipher = std::make_shared<Mars>();
        else                   cipher = std::make_shared<Twofish>();

        auto key = toVec(key_);
        auto ivv = toVec(iv);
        std::vector<std::any> extra;
        if (toMode(mode_) == CipherMode::RANDOM_DELTA) extra.push_back(ivv);

        CipherContext ctx(key, toMode(mode_), toPadding(padding_), ivv, extra);
        ctx.setCipher(cipher, key);

        qint64 total = in.size();
        qint64 processed = 0;

        while (!in.atEnd()) {
            if (cancel_) {
                out.close();
                emit error("Отменено");
                return;
            }

            QByteArray chunk = in.read((qint64)CHUNK_SIZE);
            bool isLast = in.atEnd();
            auto result = encrypt
                ? ctx.encryptChunk(toVec(chunk), isLast)
                : ctx.decryptChunk(toVec(chunk), isLast);

            out.write(toQ(result));
            processed += chunk.size();
            emit progress(total > 0 ? (int)(processed * 100 / total) : 100);
        }

        out.close();
        in.close();
        emit finishedFile(outPath, iv);
    } catch (const std::exception& e) {
        emit error(QString::fromStdString(e.what()));
    }
}

void CryptoWorker::encryptFile(const QString& inPath, const QString& outPath,
                                const QByteArray& iv) {
    processFile(inPath, outPath, iv, true);
}

void CryptoWorker::decryptFile(const QString& inPath, const QString& outPath,
                                const QByteArray& iv) {
    processFile(inPath, outPath, iv, false);
}

void CryptoWorker::encryptBuffer(const QByteArray& data, const QByteArray& iv) {
    try {
        cancel_ = false;
        if (data.isEmpty()) {
            emit progress(100);
            emit finished(QByteArray(), iv);
            return;
        }
        std::shared_ptr<ISymmetricCipher> cipher;
        if (cipher_ == "MARS") cipher = std::make_shared<Mars>();
        else                   cipher = std::make_shared<Twofish>();

        auto key = toVec(key_);
        auto ivv = toVec(iv);
        std::vector<std::any> extra;
        if (toMode(mode_) == CipherMode::RANDOM_DELTA) extra.push_back(ivv);

        CipherContext ctx(key, toMode(mode_), toPadding(padding_), ivv, extra);
        ctx.setCipher(cipher, key);

        QByteArray out;
        size_t total = data.size();
        size_t off = 0;
        while (off < total) {
            if (cancel_) { emit error("Отменено"); return; }
            size_t end = std::min(off + CHUNK_SIZE, total);
            bool isLast = (end == total);
            QByteArray piece = data.mid((int)off, (int)(end - off));
            auto result = ctx.encryptChunk(toVec(piece), isLast);
            out.append(toQ(result));
            off = end;
            emit progress((int)(off * 100 / std::max<size_t>(1, total)));
        }
        emit finished(out, iv);
    } catch (const std::exception& e) {
        emit error(QString::fromStdString(e.what()));
    }
}

void CryptoWorker::decryptBuffer(const QByteArray& data, const QByteArray& iv) {
    try {
        cancel_ = false;
        if (data.isEmpty()) {
            emit progress(100);
            emit finished(QByteArray(), iv);
            return;
        }
        std::shared_ptr<ISymmetricCipher> cipher;
        if (cipher_ == "MARS") cipher = std::make_shared<Mars>();
        else                   cipher = std::make_shared<Twofish>();

        auto key = toVec(key_);
        auto ivv = toVec(iv);
        std::vector<std::any> extra;
        if (toMode(mode_) == CipherMode::RANDOM_DELTA) extra.push_back(ivv);

        CipherContext ctx(key, toMode(mode_), toPadding(padding_), ivv, extra);
        ctx.setCipher(cipher, key);

        QByteArray out;
        size_t total = data.size();
        size_t off = 0;
        while (off < total) {
            if (cancel_) { emit error("Отменено"); return; }
            size_t end = std::min(off + CHUNK_SIZE, total);
            bool isLast = (end == total);
            QByteArray piece = data.mid((int)off, (int)(end - off));
            auto result = ctx.decryptChunk(toVec(piece), isLast);
            out.append(toQ(result));
            off = end;
            emit progress((int)(off * 100 / std::max<size_t>(1, total)));
        }
        emit finished(out, iv);
    } catch (const std::exception& e) {
        emit error(QString::fromStdString(e.what()));
    }
}