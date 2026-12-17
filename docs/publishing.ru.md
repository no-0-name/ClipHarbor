# Как опубликовать ClipHarbor на GitHub

1. Распакуйте архив и откройте папку `ClipHarbor` (корень — там, где лежат README.md и CMakeLists.txt).
2. Проверьте лицензию MIT и при желании уточните строку правообладателя в LICENSE. Убедитесь, что у вас есть права на все добавляемые вами материалы.
3. Создайте пустой репозиторий GitHub с именем `ClipHarbor`, выберите Public. Не создавайте дополнительный README, .gitignore или лицензию на сайте — они уже есть в папке.
4. Загрузите содержимое корня, включая скрытую папку `.github` и файлы с точкой, через Git (предпочтительно):

```bash
git init
git add .
git commit -m "Initial open-source release"
git branch -M main
git remote add origin https://github.com/YOUR_USERNAME/ClipHarbor.git
git push -u origin main
```

Замените `YOUR_USERNAME` своим логином. Для выполнения push Git может запросить авторизацию. Если Git не установлен, можно использовать веб-загрузку GitHub, но проверьте, что скрытые конфигурационные файлы и `.github/workflows/ci.yml` действительно попали в репозиторий.

## Первый релиз

Откройте Actions → Build and test. После успешной сборки скачайте артефакт `ClipHarbor-x64`, распакуйте его и проверьте EXE по [чек-листу](testing.md) на реальной Windows. Только после этого создайте Release с тегом `v1.3.0`, прикрепите EXE и укажите отсутствие цифровой подписи, если не подписывали его. Можно приложить SHA-256, полученный командой `Get-FileHash .\ClipHarbor.exe -Algorithm SHA256`.

Не прикладывайте сторонние бинарники без выполнения условий их лицензий. Не публикуйте личные пути, cookies, токены или журналы с приватными ссылками. Автоматическая сборка не является доказательством работы всех сайтов.

**Описание репозитория:** Native C++17/Win32 media downloader GUI for YouTube Shorts, TikTok and Instagram Reels, powered by yt-dlp and FFmpeg.

**Topics:** `cpp`, `win32`, `windows`, `yt-dlp`, `ffmpeg`, `media-downloader`, `open-source`.
