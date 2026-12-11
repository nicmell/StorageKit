// SPDX-License-Identifier: MIT
#include "backend_p.h"

namespace StorageKit {

#ifdef Q_OS_ANDROID
namespace {

bool isContentUrl(const QUrl &url)
{
    return url.scheme() == QLatin1String("content");
}

} // namespace
#endif

std::shared_ptr<Backend> createBackend(const QUrl &root)
{
#ifdef Q_OS_ANDROID
    if (isContentUrl(root))
        return saf::createBackend(root);
#endif
    return local::createBackend(root);
}

int openUrl(const QUrl &url, int flags)
{
#ifdef Q_OS_ANDROID
    if (isContentUrl(url))
        return saf::openUrl(url, flags);
#endif
    return local::openUrl(url, flags);
}

FileInfo urlInfo(const QUrl &url)
{
#ifdef Q_OS_ANDROID
    if (isContentUrl(url))
        return saf::urlInfo(url);
#endif
    return local::urlInfo(url);
}

bool removeUrl(const QUrl &url)
{
#ifdef Q_OS_ANDROID
    if (isContentUrl(url))
        return saf::removeUrl(url);
#endif
    return local::removeUrl(url);
}

QUrl renameUrl(const QUrl &url, const QString &newName)
{
#ifdef Q_OS_ANDROID
    if (isContentUrl(url))
        return saf::renameUrl(url, newName);
#endif
    return local::renameUrl(url, newName);
}

void releaseGrant(const QUrl &url)
{
#ifdef Q_OS_ANDROID
    if (isContentUrl(url))
        saf::releaseGrant(url);
#else
    Q_UNUSED(url)
#endif
}

} // namespace StorageKit
