# Contributing

Thanks for helping improve ClipHarbor! Russian and English issues and pull requests are welcome.

- Open an issue describing the problem or proposed change. For extractor errors, reproduce with current yt-dlp where possible.
- Fork the repository, create a focused branch, and build with the Windows SDK using the commands in README.
- Keep C++17 compatibility, native Win32 controls, Unicode support and the portable workflow. Use `.clang-format` as a formatting guide; avoid unrelated formatting churn.
- Test changes using CTest and the manual checklist in `docs/testing.md`. Include relevant OS, architecture, tool versions and sanitized logs.
- Do not commit generated binaries, credentials, cookies, personal paths or copyrighted sample media. Do not disable checksum validation or add arbitrary shell execution.
- Submit a pull request describing the change, testing performed and known limitations.

By contributing, you agree to license your contribution under the repository's MIT License. Be respectful, constructive and inclusive. Report security issues as described in SECURITY.md.
