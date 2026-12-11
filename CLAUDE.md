# CLAUDE.md

Qt 6 library for user-granted storage on desktop and Android. [README.md](README.md)
holds the API, the capability model, the build and test commands and the
requirements.

- `ctest` covers the local backend (`src/local/`), on desktop and, through
  `build-android`, on a running emulator or device. It does not reach a SAF
  tree: run changes under `src/android/` on a device or emulator, for example
  through the example app.
- SharedStorageExample (`libs/storagekit`), LsdjToolkit
  (`common/dependency/storagekit`) and QtZettel (`external/storagekit`) pin
  this repo as a git submodule. After a change lands here, bump the
  submodule in each consumer that needs it.
- `CHANGELOG.md` lists the changes of each version. A pull request with a
  change that users can see adds its line under the next version.
