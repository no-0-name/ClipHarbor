# Security

The proposed 1.3.x release is the active development line. Older versions are not maintained separately.

Report vulnerabilities through the repository's private vulnerability reporting feature if enabled (Security → Report a vulnerability). If it is unavailable, ask the maintainer for a private channel in a public issue without posting exploit details or secrets. Do not include access tokens, browser cookies, private video URLs or personally identifying logs.

## Trust model

The app downloads executable dependencies over HTTPS only after user confirmation. The bootstrap checks SHA-256 against upstream checksums; this checks integrity relative to that source, not a separately authenticated signature. The project does not independently validate publisher signatures, pin releases, or recheck manually placed/existing cached executables on each run. Cache contents must be trusted by the local user. No elevation is requested. User-provided URLs and output paths are passed as quoted arguments to yt-dlp, not interpolated into a shell script. The application is not a sandbox for third-party tools.

If a dependency download fails integrity verification, do not bypass the check. Report the upstream version and sanitized log. Do not turn off antivirus or use untrusted mirrors to solve an installation error.
