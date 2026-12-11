# Changelog

The changes of each version of StorageKit. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

## 0.1.1 (unreleased)

### Fixed

- A `Dir` whose root is not an absolute `file://` URL now fails each call.
  Before, a `content://` URL on desktop or an empty URL reached paths under the
  filesystem root, and `file:notes` reached the working directory.
- An empty name no longer acts on the current folder: `mkdir("")`,
  `rmdir("")`, `remove("")`, `rename("", name)` and `File(dir, "")` fail.
  Before, `rmdir("")` removed the current folder and `mkdir("")` created a
  missing root. On a SAF tree, `rename("", name)` renamed the granted folder
  and `rmdir("")` deleted it.
- `Dir::cd("")` keeps `path()` as it is, as `QDir::cd("")` does. It added a `/`
  at the end.
- `Dir::entryInfoList()` sorts as `QDir` does: `Time` puts the newest first,
  `Size` the largest first, equal keys sort by name, and `Unsorted` keeps the
  listing order. Before, `Time` and `Size` sorted the other way, equal keys
  kept the order of the disk, `Unsorted` sorted by name, and `Reversed` with
  equal keys broke the sort.
- `File::open()` honors `QIODevice::NewOnly` and `QIODevice::ExistingOnly`, as
  `QFile` does. With `NewOnly` it emptied a file that existed, and with
  `ExistingOnly` it created a missing file.
- `File::rename()` fails when another file has the new name, as
  `QFile::rename()` does. A change of case alone still works. Before, it
  replaced the other file.
- `FolderModel::newFile()` creates the file in one step, with `NewOnly`.
  Before, it checked `exists()` and then opened with `WriteOnly`, so a file
  that another app created between the two calls lost its content.
- A write error, such as a full disk, shows in `File::write()`. Before, the
  bytes waited in a buffer, and `close()` lost the error of the last flush.
- Android: a `Dir` or a `File` on a `file://` URL, such as a folder in the
  private storage of the app, works through the local backend. Before, its
  first call aborted the app.
- Android: a SAF call that throws a Java exception, as for a URI that is not a
  tree, fails. Before, the next JNI call aborted the app.

### Changed

- `File` has no write buffer of its own: `write()` reaches the file descriptor
  before it returns. Reads keep the buffer of `QIODevice`.
- Android: on a SAF tree, `Dir::rename()` over a file that exists deletes that
  file and then renames, as `rename(2)` replaces a file on desktop. Before, it
  failed with `EEXIST`.

### Added

- `File::handle()` gives the file descriptor of an open file, as
  `QFile::handle()` does. With it, a caller can `fsync()` the file. The README
  shows a save that never leaves half a file.
- The unit tests run on Android: `ctest --test-dir build-android` runs them on
  the device or emulator that adb reaches.

## 0.1.0

The first version.
