# Музыкальные сервисы исходной программы

Экранов этих сервисов в этой версии нет, код остался от исходной программы и не вызывается
из интерфейса. Тексты песен программа берёт из открытого каталога LRCLIB.

| Часть | Источник | Лицензия |
| --- | --- | --- |
| NetEase | `@neteasecloudmusicapienhanced/api` 4.40.1 и 4.41.1 | MIT, см. `NETEASE-API-LICENSE.txt` |
| QQ | Folia Major, `electron/qqMusicBridge.cjs`, `qqMusicPlayback.cjs`, версия `fa057895f916d0c2482785a150dce51ad6fc928c` | AGPL-3.0-only |
| Строки текста QQ | `yt-dlp` 2025.09.26, `yt_dlp/extractor/qqmusic.py` (только поля запроса) | Unlicense |
| KuGou | `kugoumusicapi` 1.5.1 и Folia Major, `electron/kugouApiBridge.cjs` | MIT и AGPL-3.0-only |

Воспроизведение NetEase описано в `FOLIA-PLAYBACK-SOURCES.md`. Исходные записи автора лежат в ветке `main` этого репозитория.
