# Changelog

## 1.3.0 — proposed open-source release

- Reorganized the 1.2 source into a CMake project, standalone bootstrap script and offline unit tests.
- Added GitHub Actions Windows x64/Win32 builds and Linux tests, resource version information, contributor templates and MIT license.
- Stream dependency files to disk with per-file progress, downloaded MiB and average speed; use request/read timeouts and retry.
- Verify Deno SHA-256 before extraction; retain yt-dlp and FFmpeg checksum verification and FFmpeg fallback.
- Preserve the existing GUI, cache, cancellation and format selection.
- Status: offline tests passed locally; full Windows GUI, PowerShell and network tests still need to run.

## 1.2

- Added retries and a GitHub FFmpeg fallback after Gyan HTTP 503 failures.
- Deno required only for YouTube links.

## 1.1

- Added x86 GUI fallback and adjusted binary build settings after Windows loader error reports.

## 1.0

- Initial native GUI, link input, output formats, tool preparation, logs and cancellation.
