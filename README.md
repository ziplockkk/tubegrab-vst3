# TubeGrab

Плагин для FL Studio (VST3 на Windows, VST3 и AU на macOS): вставляешь ссылку (YouTube и всё, что умеет yt-dlp: SoundCloud, Bandcamp, VK и т. д.) и получаешь аудиофайл в WAV, MP3 320 или FLAC. Файл появляется в списке плагина, его можно прослушать и перетащить в Playlist или Channel Rack. Есть и отдельное приложение: `TubeGrab.exe` на Windows, `TubeGrab.app` на macOS.

Внутри работают [yt-dlp](https://github.com/yt-dlp/yt-dlp), ffmpeg и deno (JS-рантайм, без него yt-dlp не проходит проверки YouTube). Плагин ставит их сам по кнопке «Установить утилиты»:

| ОС | Папка утилит | Папка для файлов по умолчанию |
|---|---|---|
| Windows | `%APPDATA%\TubeGrab\bin` | `Документы\TubeGrab` |
| macOS | `~/Library/Application Support/TubeGrab/bin` | `~/Music/TubeGrab` |

Если утилиты уже установлены в системе (`winget`, `brew install yt-dlp ffmpeg deno`), плагин возьмёт их.

> Скачивание с YouTube нарушает его правила использования. Используй для своего контента, CC и royalty-free материалов.

## Как получить сборку

### Вариант A: GitHub Actions

При каждом push запускаются два workflow: **Windows build** и **macOS build**, примерно 15–25 минут каждый. На странице запуска внизу, в разделе **Artifacts**, появятся:

- **TubeGrab-windows** — `TubeGrab.vst3` и `TubeGrab.exe`;
- **TubeGrab-macOS** — внутри `TubeGrab-macOS.zip` с `TubeGrab.vst3`, `TubeGrab.component` (AU) и `TubeGrab.app`. Это универсальная сборка для Apple Silicon и Intel. Архив двойной: так сохраняются права на запуск внутри бандлов.

Кроме сборки, workflow проверяют плагин через pluginval (на macOS ещё и `auval`) и прогоняют сквозной тест на настоящей ОС: установку утилит, загрузку, конвертацию и отмену.

### Вариант B: собрать локально

**Windows:** Visual Studio 2022 (или Build Tools) с «Desktop development with C++», CMake ≥ 3.22, Git.

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --target TubeGrab_VST3 TubeGrab_Standalone
```

**macOS:** Xcode (или Command Line Tools) и CMake (`brew install cmake`).

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build build --target TubeGrab_VST3 TubeGrab_AU TubeGrab_Standalone --parallel
```

JUCE скачается автоматически. Результат появится в `build/TubeGrab_artefacts/Release/`.

## Установка

### Windows

1. Скопируй папку `TubeGrab.vst3` целиком в `C:\Program Files\Common Files\VST3\`.
2. В FL Studio открой *Options → Manage plugins → Find installed plugins*.
3. TubeGrab появится среди генераторов. Добавь его в Channel Rack.

### macOS

1. Распакуй `TubeGrab-macOS.zip`.
2. Скопируй плагины в свою библиотеку:
   - `TubeGrab.vst3` → `~/Library/Audio/Plug-Ins/VST3/`
   - `TubeGrab.component` → `~/Library/Audio/Plug-Ins/Components/`
   - `TubeGrab.app` → `/Applications` (по желанию)
3. **Сними карантин.** Сборка подписана только локально (ad-hoc), без нотаризации Apple, и Gatekeeper заблокирует скачанные из интернета файлы. В Терминале:
   ```bash
   xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/TubeGrab.vst3 \
       ~/Library/Audio/Plug-Ins/Components/TubeGrab.component /Applications/TubeGrab.app
   ```
4. В FL Studio открой *Options → Manage plugins → Find installed plugins*.

Нотаризация убрала бы шаг 3, но для неё нужен платный аккаунт Apple Developer (Developer ID).

## Использование

1. При первом запуске нажми **«Установить утилиты»**. Это одноразовая загрузка примерно на 100–270 МБ в зависимости от ОС.
2. Вставь ссылку кнопкой **«Вставить»**: FL иногда перехватывает клавиатуру у окон плагинов. Затем нажми **«Скачать»**.
3. Готовый файл окажется в списке и в папке для файлов. Папку можно сменить кнопкой «Папка…».
4. Перетащи строку из списка в Playlist или Channel Rack. Двойной клик или «Прослушать» проигрывает файл через выход плагина.

Если YouTube перестал отдавать видео, нажми **«Обновить yt-dlp»**: его обновляют почти каждую неделю именно из-за изменений на YouTube. Подробности ошибок смотри в логе (кнопка «Лог»).

Если страница видео открывается, а загрузка обрывается с ошибкой `ConnectionResetError` / `10054`, yt-dlp идёт в интернет мимо VPN. Перезапусти DAW при включённом VPN или пропиши прокси в `%APPDATA%\yt-dlp\config.txt` (macOS: `~/.config/yt-dlp/config.txt`), например `--proxy socks5://127.0.0.1:10808`.

Одна ссылка — одно видео: параметр `&list=` игнорируется (`--no-playlist`).

## Устройство

| Файл | Что делает |
|---|---|
| `Source/PluginProcessor.*` | плагин-генератор: настройки, история, предпрослушка (`AudioTransportSource`, чтение с диска в отдельном потоке) |
| `Source/PluginEditor.*` | интерфейс; drag&drop наружу через `DragAndDropContainer::shouldDropFilesWhenDraggedExternally` |
| `Source/Worker.*` | фоновый поток: запуск yt-dlp, разбор прогресса, установка утилит (HTTP + распаковка zip) |
| `Source/ProcessRunner.*` | запуск процессов с убийством всего дерева при отмене (Windows: Job Object; POSIX: группа процессов) |
| `Source/Tools.*` | поиск yt-dlp / ffmpeg / deno и список загрузок для каждой ОС |
| `tests/` | сквозной тест Worker с локальным HTTP-сервером |

Аудиопоток ничего не ждёт: вся работа идёт в фоновом потоке, интерфейс опрашивает статус 10 раз в секунду. Загрузка продолжается, даже если закрыть окно плагина.

## Лицензии

JUCE распространяется под AGPLv3 или по коммерческой лицензии JUCE. Для личного использования этого достаточно, а при публикации исходников или бинарников действуют условия AGPLv3. yt-dlp — Unlicense, deno — MIT, ffmpeg — GPL: на Windows сборка [yt-dlp/FFmpeg-Builds](https://github.com/yt-dlp/FFmpeg-Builds), на macOS [ffmpeg.martin-riedl.de](https://ffmpeg.martin-riedl.de). Утилиты не входят в плагин, а скачиваются отдельно.
