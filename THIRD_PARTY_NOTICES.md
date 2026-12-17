# Third-party software

The MIT license in this repository applies to ClipHarbor's own source and resources. No external executables are bundled in this source distribution. The application invokes external programs as separate processes and fetches them at runtime with the user's approval.

| Project | Licensing information | Source / releases |
| --- | --- | --- |
| yt-dlp | Core project: Unlicense. Standalone executable contains other components under separate licenses. | [Repository and licensing](https://github.com/yt-dlp/yt-dlp) / [Releases](https://github.com/yt-dlp/yt-dlp/releases) |
| FFmpeg / FFprobe | FFmpeg is generally LGPL or GPL depending on build configuration. The GPL builds selected by this app include GPL components. Consult the exact build's notices. | [FFmpeg legal](https://ffmpeg.org/legal.html) / [Gyan builds](https://www.gyan.dev/ffmpeg/builds/) / [FFmpeg-Builds](https://github.com/FFmpeg-Builds/FFmpeg-Builds) |
| Deno | MIT, with third-party notices for bundled dependencies. | [Repository](https://github.com/denoland/deno) / [Releases](https://github.com/denoland/deno/releases) |

If you choose to redistribute external executables, review their exact licenses, provide corresponding notices and source availability as required, and comply with the applicable GPL/LGPL obligations. A separate MIT license does not override those conditions. The source-only release and CI artifacts do not contain these external programs.
