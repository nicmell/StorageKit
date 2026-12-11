// SPDX-License-Identifier: MIT
#include "backend_p.h"

#include "fileinfo_p.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QMimeDatabase>

#include <cerrno>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

namespace StorageKit {

namespace {

int fail(int err)
{
    errno = err;
    return -1;
}

QString absoluteLocalPath(const QUrl &url)
{
    const QString path = url.isLocalFile() ? url.toLocalFile() : QString{};
    return QDir::isAbsolutePath(path) ? path : QString{};
}

QString mimeForPath(const QString &absPath, bool isDir)
{
    if (isDir)
        return QStringLiteral("inode/directory");
    static thread_local QMimeDatabase db;
    return db.mimeTypeForFile(absPath, QMimeDatabase::MatchExtension).name();
}

FileInfo makeInfo(const QFileInfo &qfi, const QString &relPath)
{
    auto *data = new FileInfoData;
    data->name = qfi.fileName();
    data->filePath = relPath;
    data->size = qfi.isDir() ? 0 : qfi.size();
    data->dir = qfi.isDir();
    data->present = qfi.exists();
    data->mtime = qfi.lastModified();
    data->readable = qfi.isReadable();
    data->writable = qfi.isWritable();
    data->mime = mimeForPath(qfi.absoluteFilePath(), qfi.isDir());
    return FileInfo(data);
}

class LocalBackend : public Backend
{
public:
    explicit LocalBackend(const QUrl &root)
        : m_root(root)
        , m_rootDir(absoluteLocalPath(root))
    {
    }

    bool isValid() const override
    {
        if (!hasRoot())
            return false;
        const QFileInfo fi(m_rootDir);
        return fi.isDir() && fi.isReadable();
    }

    QUrl root() const override { return m_root; }

    int openFd(const QString &path, int flags) override
    {
        if (!hasRoot())
            return fail(EINVAL);
        return ::open(abs(path).toLocal8Bit().constData(), flags, 0644);
    }

    int statOne(const QString &path, Stat *out) override
    {
        if (!hasRoot())
            return fail(EINVAL);
        const QFileInfo qfi(abs(path));
        if (!qfi.exists()) {
            errno = ENOENT;
            return -1;
        }
        if (out) {
            out->type = qfi.isDir() ? Stat::Dir : Stat::File;
            out->size = qfi.isDir() ? 0 : qfi.size();
            out->mtime = qfi.lastModified();
            out->mime = mimeForPath(qfi.absoluteFilePath(), qfi.isDir());
            out->readable = qfi.isReadable();
            out->writable = qfi.isWritable();
        }
        return 0;
    }

    int mkdir(const QString &path) override
    {
        if (!hasRoot())
            return fail(EINVAL);
        return ::mkdir(abs(path).toLocal8Bit().constData(), 0755);
    }

    int rmdir(const QString &path) override
    {
        if (!hasRoot())
            return fail(EINVAL);
        return ::rmdir(abs(path).toLocal8Bit().constData());
    }

    int unlink(const QString &path) override
    {
        if (!hasRoot())
            return fail(EINVAL);
        return ::unlink(abs(path).toLocal8Bit().constData());
    }

    int rename(const QString &from, const QString &to) override
    {
        if (!hasRoot())
            return fail(EINVAL);
        return ::rename(abs(from).toLocal8Bit().constData(), abs(to).toLocal8Bit().constData());
    }

    int replace(const QString &from, const QString &to) override
    {
        if (rename(from, to) != 0)
            return -1;
        // The rename has taken place: a failed sync of the folder does not undo it.
        const int slash = to.lastIndexOf(u'/');
        const QString folder = abs(slash < 0 ? QString{} : to.left(slash));
        const int fd = ::open(folder.toLocal8Bit().constData(), O_RDONLY | O_DIRECTORY);
        if (fd >= 0) {
            ::fsync(fd);
            ::close(fd);
        }
        return 0;
    }

    bool exists(const QString &path) override
    {
        return hasRoot() && QFileInfo::exists(abs(path));
    }

    int rawList(const QString &path, FileInfoList *out) override
    {
        if (!hasRoot())
            return fail(EINVAL);
        const QString dirPath = abs(path);
        const QFileInfo dirInfo(dirPath);
        if (!dirInfo.exists()) {
            errno = ENOENT;
            return -1;
        }
        if (!dirInfo.isDir()) {
            errno = ENOTDIR;
            return -1;
        }
        QDirIterator it(dirPath, QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden);
        while (it.hasNext()) {
            it.next();
            const QString rel = path.isEmpty() ? it.fileName() : path + u'/' + it.fileName();
            out->append(makeInfo(it.fileInfo(), rel));
        }
        return 0;
    }

private:
    bool hasRoot() const { return !m_rootDir.isEmpty(); }

    QString abs(const QString &path) const
    {
        return path.isEmpty() ? m_rootDir : m_rootDir + u'/' + path;
    }

    QUrl m_root;
    QString m_rootDir;
};

} // namespace

std::shared_ptr<Backend> createBackend(const QUrl &root)
{
    return std::make_shared<LocalBackend>(root);
}

int openUrl(const QUrl &url, int flags)
{
    if (!url.isLocalFile()) {
        errno = EINVAL;
        return -1;
    }
    return ::open(url.toLocalFile().toLocal8Bit().constData(), flags, 0644);
}

FileInfo urlInfo(const QUrl &url)
{
    const QString path = url.isLocalFile() ? url.toLocalFile() : url.toString();
    const QFileInfo qfi(path);
    if (path.isEmpty() || !qfi.exists())
        return {};
    return makeInfo(qfi, qfi.absoluteFilePath());
}

bool removeUrl(const QUrl &url)
{
    return url.isLocalFile() && QFile::remove(url.toLocalFile());
}

QUrl renameUrl(const QUrl &url, const QString &newName)
{
    if (!url.isLocalFile())
        return {};
    const QFileInfo qfi(url.toLocalFile());
    const QString newPath = qfi.absolutePath() + u'/' + newName;
    return QFile::rename(qfi.absoluteFilePath(), newPath) ? QUrl::fromLocalFile(newPath) : QUrl{};
}

void releaseGrant(const QUrl &)
{
    // Desktop paths carry no revocable grant.
}

} // namespace StorageKit
