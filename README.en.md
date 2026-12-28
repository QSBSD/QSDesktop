<div align="center">
  <img src="https://avatars.githubusercontent.com/u/329755507?s=200&v=4" alt="QSDesktop" width="120" height="120">

  # QSDesktop

  Minimalist desktop with only icons, no labels.

  [![License: BSD 2-Clause](https://img.shields.io/badge/License-BSD%202--Clause-AB2B28.svg)](./LICENSE)

  [![Русский](https://img.shields.io/badge/lang-Русский-lightgrey)](README.md)
  [![English](https://img.shields.io/badge/lang-English-blue)](README.en.md)
</div>

## About the Project

QSDesktop is a minimalist desktop, only SVG icons with no labels. Supported platforms: Linux, FreeBSD.

## Features

**Positioning**
 - `Position=` property in the `.desktop` file.
 - Right-click on an icon, then right-click on empty space.

**Desktop configuration**
 - icon_size - icon size in pixels
 - icon_padding - horizontal distance between icons
 - row_gap - vertical distance between icon rows
 - grid_start_x - icon grid offset from the left edge of the screen
 - grid_start_y - icon grid offset from the top edge of the screen
 - icons_dir - directory to search for SVG icons by relative path from Icon= in the .desktop file

Default path to .desktop files is `~/Desktop`.
Everything else is set in `~/.config/QSDesktop/config.conf` after the first run.

## Build / Run

**FreeBSD**
```
sudo pkg install libxcb pkgconf gmake
gmake

./QSDesktop
```

**Ubuntu/Debian**
```
sudo apt install build-essential pkg-config libxcb1-dev
make

./QSDesktop
```

## Technologies

- C, XCB, nanosvg

## License

Distributed under the terms of the BSD 2-Clause License, as specified
in the [LICENSE](./LICENSE) file.

```
Copyright (c) 2026, QSBSD Contributors
All rights reserved.

Redistribution and use in source and/or binary forms, with or without
modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright
   notice, this list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright
   notice, this list of conditions and the following disclaimer in the
   documentation and/or other materials provided with the distribution.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
"AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
HOLDERS OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
```
