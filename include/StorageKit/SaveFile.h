// SPDX-License-Identifier: MIT
#pragma once

#include <StorageKit/Dir.h>

#include <QIODevice>

#include <memory>

namespace StorageKit {

/*!
 * A file in a granted Dir that a save replaces whole or not at all,
 * mirroring QSaveFile: open(WriteOnly) writes to a temporary file next to
 * the target, and commit() puts it in place of the target. cancelWriting(),
 * or destruction without commit(), keeps the old content. The folder of the
 * target must exist.
 *
 * On Android the replacement takes two steps (see the README). Blocking
 * API — call from a worker thread on Android (binder IPC).
 */
class SaveFile : public QIODevice
{
    Q_OBJECT

public:
    SaveFile(const Dir &dir, const QString &fileName, QObject *parent = nullptr);
    ~SaveFile() override;

    bool open(QIODevice::OpenMode mode) override; // WriteOnly, plus Truncate, Text, Unbuffered
    bool commit();
    void cancelWriting();
    QString fileName() const; // display name of the target

    bool seek(qint64 pos) override;

protected:
    qint64 readData(char *data, qint64 maxSize) override;
    qint64 writeData(const char *data, qint64 maxSize) override;

private:
    void close() override; // fatal, as in QSaveFile: a save ends with commit() or cancelWriting()

    class Private;
    std::unique_ptr<Private> d;
};

} // namespace StorageKit
