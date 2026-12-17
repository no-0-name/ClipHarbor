<p align="center"><img src="resources/logo.png" width="88" alt="ClipHarbor logo"></p>

# ClipHarbor

**A small, native Windows GUI for saving video and audio from supported media links.**

![Platform: Windows](https://img.shields.io/badge/platform-Windows%2010%20%2F%2011-0078D4) ![Language: C++17](https://img.shields.io/badge/C%2B%2B-17-00599C) ![License: MIT](https://img.shields.io/badge/license-MIT-2ea44f)

[Русская документация](docs/README.ru.md) · [Contributing](CONTRIBUTING.md) · [Changelog](CHANGELOG.md)

ClipHarbor wraps [yt-dlp](https://github.com/yt-dlp/yt-dlp) and [FFmpeg](https://ffmpeg.org/) in a Russian-language Win32 interface. No Qt, .NET desktop framework, Python installation or administrator privileges are required for normal use. Internet access and the Windows-provided PowerShell 5.1 are required to prepare the external portable tools.

## Features

- Paste a supported HTTPS link: YouTube (including Shorts), TikTok or Instagram Reels.
- Save MP4 (best available or up to 1080p), MP3 or M4A.
- Select a local destination; remember folder and format.
- Progress and logs for dependency preparation and media downloads; cancel the entire child-process tree.
- Reuse downloaded tools; manually provide FFmpeg if both automatic sources fail.
- Retry failed component requests and fall back from Gyan to GitHub for FFmpeg.

The supported sites and formats depend on yt-dlp and the site's current restrictions. ClipHarbor does not provide DRM circumvention, private-account access or a guarantee that every URL works. Only download content you own or have permission to save, in compliance with applicable law and platform terms.

## Quick start

1. Obtain `ClipHarbor.exe` from a build you trust (see **Build from source** below or the repository's Actions artifacts once CI has run).
2. Launch it, paste a media link, choose a destination and format, and click **Скачать** (Download).
3. Accept the first-run component prompt. Tools are downloaded to `%LOCALAPPDATA%\ClipHarbor` and reused later. FFmpeg alone may be around 200 MiB depending on the upstream build. YouTube additionally needs Deno.
4. Check the log for progress or errors. Use **Обновить yt-dlp** to refresh the downloader.

The current target is Windows 10/11 **x64**. A Win32 GUI can also be built as a compatibility alternative, but its external tools are still x64; it is not a solution for a 32-bit OS. The project is unsigned unless the publisher adds signing. The source archive deliberately does not bundle third-party binaries.

## Build from source

Developer requirements: Visual Studio 2022 (or Build Tools) with **Desktop development with C++**, the Windows SDK and CMake 3.21+. The runtime is statically linked under MSVC; these development tools are not required to run the resulting application.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

Output: `build/Release/ClipHarbor.exe`. Alternatively, run `scripts/build-windows.cmd`. For a Win32 GUI, use `-A Win32` in a different build directory. The supplied GitHub Actions workflow builds and tests both variants and uploads the EXE files as workflow artifacts. It does not publish releases automatically.

The input-validation tests also run on Linux/macOS using a C++17 compiler and CMake:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Project layout

```text
ClipHarbor/
├── .github/              # CI, issue and PR templates
├── docs/                 # Russian guide, architecture, test checklist
├── resources/            # Icon and Windows version resource
├── scripts/              # Dependency bootstrap and build helper
├── src/                  # Native GUI and input helpers
├── tests/                # Offline unit tests
├── CMakeLists.txt
├── LICENSE
└── README.md
```

## Troubleshooting

| Problem | What to do |
| --- | --- |
| HTTP 503 during FFmpeg setup | The bootstrap retries and switches sources. Check the log; a large archive may take several minutes. |
| Missing FFmpeg | Download a trusted **static x64** build from a source linked by [FFmpeg](https://ffmpeg.org/download.html#build-windows); extract `ffmpeg.exe` and `ffprobe.exe` into `%LOCALAPPDATA%\ClipHarbor`, then retry. |
| Media extractor error | Update yt-dlp. Some links are unavailable because of login, geographic or platform restrictions. |
| Windows loader error | Use the x64 build on x64 Windows; if it still fails, report the exact error and OS architecture. Do not download random DLLs. |
| No visible percentage | When a server does not report Content-Length, the log still reports downloaded MiB and average speed. Progress is per component, not overall. |

See [architecture](docs/architecture.md), [manual test checklist](docs/testing.md) and [security](SECURITY.md) for limitations and reporting instructions.

## License and dependencies

ClipHarbor's own source is provided under the [MIT License](LICENSE). External programs are downloaded separately from upstream releases and remain governed by their own licenses. See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) before redistributing any of those executables.

This is an independent community project, not affiliated with YouTube, TikTok, Instagram or their owners.
