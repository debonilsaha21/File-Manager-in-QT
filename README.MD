# FileDeck

## Introduction

FileDeck is a cross-platform file manager written in C++ with Qt 6, maintained by Debonil Saha.

FileDeck is an extension of the public open-source project [File-Manager](https://github.com/kitswas/File-Manager) by kitswas. It keeps the original's tabbed browsing, folder tree, file operations, drive info and search, and adds the features below. Modified by Debonil Saha since December 2026.

## What FileDeck adds

- **Bookmarks sidebar:** Home, Desktop, Documents and Downloads by default. Bookmark any folder with <kbd>Ctrl</kbd>+<kbd>D</kbd> or from the right-click menu. Bookmarks are saved between sessions.
- **Back and forward history:** a forward button (<kbd>Alt</kbd>+<kbd>Right</kbd>) next to back; both are disabled when there is nowhere to go.
- **Right-click menu** in the folder view: open, cut, copy, paste, rename, delete, copy path, bookmark, new file or folder.
- **Safer delete:** <kbd>Del</kbd> moves items to the trash, <kbd>Shift</kbd>+<kbd>Del</kbd> deletes permanently, and failed deletes are reported.
- **Background search:** the window stays responsive, a search can be stopped, and the number of results is shown. Wildcards such as `*.pdf` are supported.
- **View options:** show hidden files (<kbd>Ctrl</kbd>+<kbd>H</kbd>) and dark mode, both remembered between sessions.
- **Resizable sidebar**, and a fix so closing a background tab no longer closes the active one.

## License

FileDeck is licensed under GPLv3, the same license as the original project. See [LICENSE.TXT](LICENSE.TXT).

_Warranty **not** included._ Use it at your own risk.

## Setting up your development environment

See the [Setup Guide](Setup_Guide.md).

## Generating Documentation

This project uses [Doxygen](https://www.doxygen.nl/index.html) to generate documentation.  
If Doxygen is available on your system,  
You can generate the documentation by running the following command:

```bash
doxygen Doxyfile
```

Once done, you can open the generated documentation by opening the [`docs/index.html`](docs/index.html) file in your browser.

This repository has automated workflow(s) via GitHub Actions. Documentation is auto-generated.
