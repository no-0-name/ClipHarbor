# Architecture

ClipHarbor uses a single Win32 UI thread. `src/main.cpp` manages controls, settings, process launch, cancellation, pipe polling, and output format selection. `src/text.hpp` contains the platform-independent URL validation and Windows command-line quoting routines. `scripts/bootstrap.ps1` is the canonical source of the bootstrap code: CMake embeds it into a generated wide-string header so the EXE does not need an adjacent script file.

## Operation

1. Validate HTTPS URLs against supported domain suffixes and require an existing output folder. Store folder and format in the local settings INI.
2. If required executables are missing, ask for consent and launch the fixed PowerShell bootstrap. It downloads into the per-user cache, retries failures, checks hashes and extracts archives. FFmpeg falls back to GitHub if Gyan fails.
3. Invoke yt-dlp directly via CreateProcessW with an explicitly selected executable, an argument list encoded according to Windows quoting rules, `--ignore-config`, and `--no-plugin-dirs`. User input is never included in the PowerShell script.
4. Poll redirected output with a timer; parse download/setup progress and surface errors in the log. A job object owns child processes so cancellation stops the process tree.
5. Keep tools and settings in `%LOCALAPPDATA%\ClipHarbor`; downloaded media goes into the selected folder.

## Known limitations / future improvements

- Fixed-size Russian Win32 layout; no full localization or dynamic layout yet.
- Setup progress is per file; content length can be absent, and extraction has no byte progress.
- Interrupted component downloads restart from zero. Cached tools are trusted rather than reverified at each launch.
- No embedded third-party executable, cookies import or automatic platform login. No guarantee of service availability.
- Direct command construction is bounded; paths have fixed buffer limits and the legacy folder dialog has MAX_PATH limitations.
- Upstream latest release URLs can change during downloads; hash mismatch is treated as an error rather than bypassed. The bootstrap is not a signed package manager.
- Windows integration and live media downloads must be tested separately from unit tests.
