# Release verification

## Automated checks

`ctest` exercises URL validation, trimming, argument quoting (including Cyrillic paths, quotes and trailing backslashes), and capacity limits. GitHub Actions is configured to compile x64/Win32 with MSVC, run those tests, parse the PowerShell script without downloading tools, and upload the binaries. The Linux job runs the portable tests.

## Manual Windows checklist

Run this before publishing binaries. Use only media you own or have permission to download.

- [ ] Launch on Windows 10 x64 and Windows 11 x64 without admin rights or a development environment.
- [ ] Verify Cyrillic text, folder selection, settings persistence and scaling at 100% and 150%.
- [ ] Reject invalid URLs and missing folders; accept a supported HTTPS URL with query parameters.
- [ ] Fresh cache: check first-run confirmation, progress in MiB, hash checks and successful component extraction.
- [ ] Simulate a network outage or unavailable source; confirm retry, fallback and meaningful errors.
- [ ] Test a known permitted video on each supported platform; verify MP4, 1080p cap, MP3 and M4A where available.
- [ ] Cancel during setup and during media download; verify the child-process tree terminates and retry works.
- [ ] Restart with cached tools; confirm the first-run downloads are not repeated unnecessarily.
- [ ] Try a path with spaces and Cyrillic characters; ensure media lands in the chosen folder.
- [ ] Test update yt-dlp and manually provisioned FFmpeg.
- [ ] Verify the actual release binary hash, architecture, and signing status.

## Current verification status

Portable C++ tests passed locally. The provided workflow is a configuration, not a report of a completed GitHub run. Native Windows SDK compilation, Windows GUI behavior, PowerShell execution and live media downloads are not confirmed in the authoring environment. Complete the checklist before labeling a release stable.
