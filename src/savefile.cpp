// SPDX-License-Identifier: MIT
#include <StorageKit/SaveFile.h>

#include "internal_p.h"

#include <QFile>
#include <QRandomGenerator>

#include <cerrno>
#include <cstring>
#include <unistd.h>

namespace StorageKit {

namespace {

QString errnoString(int err)
{
    return QString::fromLocal8Bit(std::strerror(err));
}

QString temporaryPath(const QString &path)
{
    const int slash = path.lastIndexOf(u'/');
    const QString hex = QString::number(QRandomGenerator::global()->generate(), 16)
                            .rightJustified(8, u'0');
    return path.left(slash + 1) + u'.' + path.mid(slash + 1) + u'.' + hex + u".tmp";
}

} // namespace

class SaveFile::Private
{
public:
    std::shared_ptr<Backend> backend;
    QString path;      // the target; null when the name failed validation
    QString tempPath;  // set while the temporary file exists
    QFile impl;        // adopts the descriptor of the temporary file
    bool canceled = false;

    // The error of the first step that fails, or an empty string.
    QString flushSyncAndClose()
    {
        if (!impl.flush())
            return impl.errorString();
        // EINVAL, EROFS: a descriptor that cannot sync, such as a pipe from a SAF provider.
        if (::fsync(impl.handle()) != 0 && errno != EINVAL && errno != EROFS)
            return errnoString(errno);
        impl.close();
        if (impl.error() != QFileDevice::NoError)
            return impl.errorString();
        return {};
    }

    void removeTemporaryFile()
    {
        impl.close();
        if (!tempPath.isEmpty())
            backend->unlink(tempPath);
        tempPath.clear();
    }
};

SaveFile::SaveFile(const Dir &dir, const QString &fileName, QObject *parent)
    : QIODevice(parent)
    , d(std::make_unique<Private>())
{
    d->backend = dir.d;
    d->path = dir.entryPath(fileName);
}

SaveFile::~SaveFile()
{
    d->removeTemporaryFile();
}

bool SaveFile::open(QIODevice::OpenMode mode)
{
    if (isOpen()) {
        setErrorString(QStringLiteral("Device already open"));
        return false;
    }
    const QIODevice::OpenMode allowed = QIODevice::WriteOnly | QIODevice::Truncate
        | QIODevice::Text | QIODevice::Unbuffered;
    if (!(mode & QIODevice::WriteOnly) || (mode & ~allowed)) {
        setErrorString(QStringLiteral("Invalid open mode"));
        return false;
    }
    if (d->path.isNull()) {
        setErrorString(QStringLiteral("Invalid file reference"));
        return false;
    }
    int fd = -1;
    for (int attempt = 0; fd < 0 && attempt < 4; ++attempt) {
        d->tempPath = temporaryPath(d->path);
        fd = d->backend->openFd(d->tempPath, O_WRONLY | O_CREAT | O_EXCL);
        if (fd < 0 && errno != EEXIST)
            break;
    }
    if (fd < 0) {
        setErrorString(errnoString(errno));
        d->tempPath.clear();
        return false;
    }
    if (!d->impl.open(fd, mode, QFileDevice::AutoCloseHandle)) {
        ::close(fd);
        setErrorString(d->impl.errorString());
        d->removeTemporaryFile();
        return false;
    }
    d->canceled = false;
    return QIODevice::open(mode);
}

bool SaveFile::commit()
{
    if (!isOpen()) {
        setErrorString(QStringLiteral("Device not open"));
        return false;
    }
    QIODevice::close();
    if (d->canceled) {
        d->canceled = false;
        return false;
    }
    QString error = d->flushSyncAndClose();
    if (error.isEmpty() && d->backend->replace(d->tempPath, d->path) != 0)
        error = errnoString(errno);
    if (!error.isEmpty()) {
        d->removeTemporaryFile();
        setErrorString(error);
        return false;
    }
    d->tempPath.clear();
    return true;
}

void SaveFile::cancelWriting()
{
    if (!isOpen() || d->canceled)
        return;
    d->canceled = true;
    d->removeTemporaryFile();
    setErrorString(QStringLiteral("Writing canceled"));
}

QString SaveFile::fileName() const
{
    return d->path.mid(d->path.lastIndexOf(u'/') + 1);
}

bool SaveFile::seek(qint64 pos)
{
    return QIODevice::seek(pos) && !d->canceled && d->impl.seek(pos);
}

qint64 SaveFile::readData(char *, qint64)
{
    return -1;
}

qint64 SaveFile::writeData(const char *data, qint64 maxSize)
{
    if (d->canceled)
        return -1;
    const qint64 n = d->impl.write(data, maxSize);
    if (n < 0)
        setErrorString(d->impl.errorString());
    return n;
}

void SaveFile::close()
{
    qFatal("SaveFile::close() called: end a save with commit() or cancelWriting()");
}

} // namespace StorageKit
