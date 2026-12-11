// SPDX-License-Identifier: MIT
#include "backend_p.h"

#ifdef Q_OS_ANDROID
#define DISPATCH(url, call) ((url).scheme() == QLatin1String("content") ? saf::call : local::call)
#else
#define DISPATCH(url, call) local::call
#endif

namespace StorageKit {

std::shared_ptr<Backend> createBackend(const QUrl &root) { return DISPATCH(root, createBackend(root)); }
int openUrl(const QUrl &url, int flags) { return DISPATCH(url, openUrl(url, flags)); }
FileInfo urlInfo(const QUrl &url) { return DISPATCH(url, urlInfo(url)); }
bool removeUrl(const QUrl &url) { return DISPATCH(url, removeUrl(url)); }
QUrl renameUrl(const QUrl &url, const QString &newName) { return DISPATCH(url, renameUrl(url, newName)); }
void releaseGrant(const QUrl &url) { DISPATCH(url, releaseGrant(url)); }

} // namespace StorageKit

#undef DISPATCH
