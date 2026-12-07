# TubeGrab

**Вставь ссылку — получи аудиофайл прямо в своей DAW.**

TubeGrab скачивает звук из видео или трека по ссылке и сохраняет его в WAV, MP3 или FLAC. Готовый файл можно прослушать и перетащить мышкой в проект FL Studio, Ableton, Reaper и других программ.

Работает со ссылками YouTube, SoundCloud, Bandcamp, VK и [сотен других сайтов](https://github.com/yt-dlp/yt-dlp/blob/master/supportedsites.md): внутри используется yt-dlp.

> ⚠️ Правила YouTube запрещают скачивание. Используй TubeGrab для своего контента, материалов под свободной лицензией (Creative Commons) и royalty-free сэмплов.

---

## Содержание

- [Что входит](#что-входит)
- [Требования](#требования)
- [Скачать](#скачать)
- [Установка на Windows](#установка-на-windows)
- [Установка на macOS](#установка-на-macos)
- [Первый запуск](#первый-запуск)
- [Как пользоваться](#как-пользоваться)
- [Где лежат файлы](#где-лежат-файлы)
- [Частые проблемы](#частые-проблемы)
- [Удаление](#удаление)
- [Для разработчиков](#для-разработчиков)

---

## Что входит

TubeGrab есть в двух видах, и оба делают одно и то же:

- **Плагин** открывается внутри DAW: добавляешь его как инструмент, качаешь звук и сразу тащишь файл в проект.
- **Отдельное приложение** запускается само по себе, без DAW: удобно, если нужно просто скачать файлы.

| | Windows | macOS |
|---|---|---|
| Плагин VST3 (FL Studio, Ableton, Reaper, Cubase, Studio One…) | `TubeGrab.vst3` | `TubeGrab.vst3` |
| Плагин AU (Logic Pro, GarageBand, FL Studio, Ableton…) | — | `TubeGrab.component` |
| Отдельное приложение | `TubeGrab.exe` | `TubeGrab.app` |

Сборка для macOS универсальная: работает и на Apple Silicon (M1–M4), и на Intel.

## Требования

- **Windows** 10 или 11, 64-бит.
- **macOS** 11 Big Sur или новее.
- Интернет.
- До 0,5 ГБ свободного места под вспомогательные программы. Они скачиваются один раз при первом запуске, см. [Первый запуск](#первый-запуск).

## Скачать

Открой страницу **[Releases](../../releases/latest)** и скачай архив для своей системы:

- **`TubeGrab-…-windows.zip`** — `TubeGrab.vst3` и `TubeGrab.exe`;
- **`TubeGrab-…-macOS.zip`** — `TubeGrab.vst3`, `TubeGrab.component` и `TubeGrab.app`.

Там же лежит `SHA256SUMS.txt` с контрольными суммами: по ним можно проверить, что архив скачался без повреждений.

Самые свежие сборки, которые ещё не попали в релиз, есть во вкладке **[Actions](../../actions)**: последний успешный запуск **Windows build** или **macOS build** → раздел **Artifacts** внизу страницы. Архив для macOS там упакован дважды (так macOS не теряет права на запуск файлов), распакуй оба уровня. Артефакты хранятся 90 дней.

## Установка на Windows

### Плагин

1. Распакуй архив.
2. Скопируй папку **`TubeGrab.vst3` целиком** в:
   ```
   C:\Program Files\Common Files\VST3\
   ```
   Windows попросит права администратора — это нормально для этой папки.
3. Найди плагин в DAW:
   - **FL Studio:** *Options → Manage plugins → Find installed plugins*. TubeGrab появится среди генераторов (Generators), добавь его в Channel Rack.
   - **Ableton Live:** *Settings → Plug-Ins*, включи *Use VST3 Plug-In System Folders* и нажми *Rescan*. TubeGrab будет в *Plug-Ins → VST3*.
   - **Reaper:** *Options → Preferences → Plug-ins → VST → Re-scan*.

### Отдельное приложение

`TubeGrab.exe` устанавливать не нужно: положи его в любую папку, например `C:\Program Files\TubeGrab\` или на рабочий стол, и запускай.

При первом запуске Windows может показать «Система Windows защитила ваш компьютер»: у программы нет платной цифровой подписи. Нажми **«Подробнее» → «Выполнить в любом случае»**.

## Установка на macOS

### Плагины

1. Распакуй архив (оба уровня).
2. Скопируй файлы в Finder (*Переход → Переход к папке…*, ⇧⌘G):
   - `TubeGrab.vst3` → `~/Library/Audio/Plug-Ins/VST3/`
   - `TubeGrab.component` → `~/Library/Audio/Plug-Ins/Components/`
3. **Обязательно сними карантин.** Сборка не заверена Apple (на это нужен платный аккаунт разработчика), и без этого шага macOS заблокирует плагин или напишет, что он «повреждён». Открой **Терминал** и выполни:
   ```bash
   xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/TubeGrab.vst3 ~/Library/Audio/Plug-Ins/Components/TubeGrab.component
   ```
4. Найди плагин в DAW:
   - **FL Studio:** *Options → Manage plugins → Find installed plugins*.
   - **Logic Pro / GarageBand:** используют AU (`TubeGrab.component`), плагин появится в списке инструментов *Audio Units → DavidLab*. Если его нет: *Logic Pro → Settings → Plug-in Manager → Reset & Rescan Selection*.
   - **Ableton Live:** *Settings → Plug-Ins → Rescan*.

### Отдельное приложение

1. Перетащи `TubeGrab.app` в папку **Программы** (Applications).
2. Сними карантин:
   ```bash
   xattr -dr com.apple.quarantine /Applications/TubeGrab.app
   ```
3. Запускай как обычное приложение.

## Первый запуск

Для работы TubeGrab нужны три бесплатные программы: **yt-dlp** (скачивание), **ffmpeg** (конвертация звука) и **deno** (нужен yt-dlp для YouTube). В комплект они не входят, чтобы архив оставался маленьким.

1. Открой TubeGrab: плагин в DAW или отдельное приложение.
2. Посмотри на строку в правом верхнем углу: `yt-dlp: нет   ffmpeg: нет   deno: нет`.
3. Нажми **«Установить утилиты»** и дождись надписи «Утилиты установлены». Это разовая загрузка: несколько сотен мегабайт, больше всего весит ffmpeg.

Если эти программы у тебя уже установлены (через winget на Windows или `brew install yt-dlp ffmpeg deno` на macOS), TubeGrab найдёт их сам, и кнопку можно не нажимать.

## Как пользоваться

1. Скопируй ссылку на видео или трек.
2. Нажми **«Вставить»**. Можно и `Ctrl+V` / `⌘V` в поле ссылки, но FL Studio иногда перехватывает клавиатуру у окон плагинов, а кнопка работает всегда.
3. Выбери **формат**:
   - **WAV** — без потерь при конвертации, лучший вариант для сэмплов (по умолчанию);
   - **MP3 320** — компактнее;
   - **FLAC** — без потерь и примерно вдвое меньше WAV.
4. Нажми **«Скачать»**. Полоса прогресса покажет загрузку, потом конвертацию.
5. Файл появится в списке **«Скачанные файлы»**. С ним можно:
   - **перетащить** строку мышкой в Playlist или Channel Rack FL Studio, на дорожку Ableton и т. д.;
   - **прослушать**: двойной клик или кнопка «Прослушать». В плагине звук идёт через выход плагина в микшер DAW, в приложении — через звуковую карту (выбирается кнопкой *Options* в окне);
   - **«Показать файл»** — открыть папку с файлом;
   - **«Убрать из списка»** — убрать строку (сам файл остаётся на диске).

Остальные кнопки:

| Кнопка | Что делает |
|---|---|
| **Отмена** | прерывает текущую загрузку |
| **Папка…** / **Открыть** | выбрать папку для файлов / открыть её |
| **Установить утилиты** | скачать yt-dlp, ffmpeg и deno |
| **Обновить yt-dlp** | обновить yt-dlp до последней версии (см. [Частые проблемы](#частые-проблемы)) |
| **Лог** | показать подробный журнал: пригодится, если что-то пошло не так |

Полезно знать:
- Если в ссылке есть плейлист (`&list=…`), скачивается только само видео, не весь плейлист.
- Название файла берётся из названия видео, например `Song Title [dQw4w9WgXcQ].wav`. Если такой файл уже есть, добавится номер: `(2)`.
- Загрузка продолжается, даже если закрыть окно плагина.
- Список скачанных файлов и выбранная папка сохраняются вместе с проектом DAW.

## Где лежат файлы

| | Windows | macOS |
|---|---|---|
| Скачанные файлы (по умолчанию) | `Документы\TubeGrab` | `~/Music/TubeGrab` |
| Утилиты (yt-dlp, ffmpeg, deno) | `%APPDATA%\TubeGrab\bin` | `~/Library/Application Support/TubeGrab/bin` |
| Временные файлы при загрузке | `%TEMP%\TubeGrab` (удаляются сами) | системная временная папка (удаляются сами) |

Чтобы открыть папку утилит на Windows, вставь `%APPDATA%\TubeGrab\bin` в адресную строку Проводника. На macOS: ⇧⌘G в Finder и `~/Library/Application Support/TubeGrab/bin`.

## Частые проблемы

**Видео с YouTube перестало скачиваться, хотя раньше работало.**
YouTube регулярно меняет защиту, а yt-dlp так же регулярно обновляют. Нажми **«Обновить yt-dlp»** и попробуй снова.

**Ошибка `ConnectionResetError` или `10054`, «соединение разорвано».**
Страница видео открывается, а загрузка обрывается: значит, yt-dlp ходит в интернет мимо VPN. Варианты:
- перезапусти DAW уже *после* включения VPN;
- если DAW запущена от имени администратора, запусти её обычным образом;
- если VPN пропускает только выбранные программы (раздельное туннелирование), добавь в список `yt-dlp.exe` из папки утилит;
- или укажи прокси явно: создай файл `%APPDATA%\yt-dlp\config.txt` (macOS: `~/.config/yt-dlp/config.txt`) со строкой вроде `--proxy socks5://127.0.0.1:10808`, подставив адрес и порт своего VPN-клиента.

**DAW не видит плагин.**
Проверь, что скопирована вся папка `TubeGrab.vst3`, а не файл из неё, и запусти поиск плагинов заново. На macOS проверь, что снят карантин (шаг 3 установки).

**macOS пишет «TubeGrab повреждён» или «не удаётся проверить разработчика».**
Не снят карантин: выполни команду `xattr` из раздела [Установка на macOS](#установка-на-macos).

**Антивирус ругается.**
TubeGrab скачивает программы (yt-dlp, ffmpeg, deno) и запускает их, и некоторым антивирусам это не нравится. Это ложное срабатывание. Исходный код открыт в этом репозитории, сборка идёт в GitHub Actions.

**Не работает клавиатура в окне плагина в FL Studio.**
Это особенность FL. Пользуйся кнопкой «Вставить».

**Что-то другое.**
Нажми **«Лог»**: там полный вывод yt-dlp. Обычно причина видна в строке, которая начинается с `ERROR:`.

## Удаление

- **Windows:** удали `C:\Program Files\Common Files\VST3\TubeGrab.vst3`, `TubeGrab.exe` и папку `%APPDATA%\TubeGrab`.
- **macOS:** удали `~/Library/Audio/Plug-Ins/VST3/TubeGrab.vst3`, `~/Library/Audio/Plug-Ins/Components/TubeGrab.component`, `/Applications/TubeGrab.app` и папку `~/Library/Application Support/TubeGrab`.

Скачанные тобой аудиофайлы при этом остаются на месте.

---

## Для разработчиков

### Сборка

Каждый push запускает два workflow в GitHub Actions:

- [`build-windows.yml`](.github/workflows/build-windows.yml) — Windows: VST3 и `.exe`;
- [`build-macos.yml`](.github/workflows/build-macos.yml) — macOS: универсальные VST3, AU и `.app` с ad-hoc подписью. Собирается на Intel-маке GitHub, потому что очередь на arm64-машины бывает очень долгой;
- [`verify-macos-arm64.yml`](.github/workflows/verify-macos-arm64.yml) — после macOS-сборки проверяет готовые файлы на Apple Silicon. Ни сборку, ни релиз эта проверка не блокирует.

Workflow [`release.yml`](.github/workflows/release.yml) запускается вручную (*Actions → Publish release → Run workflow*, указать тег вроде `v0.2.0`). Он берёт последние успешные сборки обеих ОС и публикует их в Releases без пересборки.

Кроме сборки, они проверяют плагин через [pluginval](https://github.com/Tracktion/pluginval) (на macOS ещё и `auval`) и прогоняют сквозной тест на настоящей ОС: установку утилит, загрузку, конвертацию в три формата и отмену. Чтобы пропустить сборку для коммита без изменений кода, добавь в сообщение коммита `[skip ci]`.

Собрать локально (JUCE скачается автоматически):

```powershell
# Windows: Visual Studio 2022 с «Desktop development with C++», CMake ≥ 3.22
cmake -S . -B build -A x64
cmake --build build --config Release --target TubeGrab_VST3 TubeGrab_Standalone
```

```bash
# macOS: Xcode или Command Line Tools, CMake (brew install cmake)
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build build --target TubeGrab_VST3 TubeGrab_AU TubeGrab_Standalone --parallel
```

Результат появится в `build/TubeGrab_artefacts/Release/`.

### Устройство

Плагин написан на C++ с [JUCE](https://juce.com) 9. Тяжёлую работу делают внешние утилиты: плагин запускает yt-dlp как отдельный процесс и следит за его выводом.

| Файл | Что делает |
|---|---|
| `Source/PluginProcessor.*` | плагин-инструмент: настройки, история, предпрослушка (`AudioTransportSource` читает файл с диска в отдельном потоке) |
| `Source/PluginEditor.*` | интерфейс; перетаскивание файлов наружу через `DragAndDropContainer::shouldDropFilesWhenDraggedExternally` |
| `Source/Worker.*` | фоновый поток: запуск yt-dlp, разбор прогресса, установка утилит (HTTP + распаковка zip) |
| `Source/ProcessRunner.*` | запуск процессов; отмена убивает всё дерево процессов (Windows: Job Object, macOS/Linux: группа процессов) |
| `Source/Tools.*` | поиск yt-dlp, ffmpeg и deno; откуда их скачивать на каждой ОС |
| `tests/` | сквозной тест `Worker` с локальным HTTP-сервером |

Аудиопоток никогда ничего не ждёт: вся работа идёт в фоновом потоке, интерфейс опрашивает статус 10 раз в секунду.

Тесты (нужен `yt-dlp` в папке утилит и `ffmpeg`):

```bash
cmake -S tests -B build-tests -DJUCE_DIR=/путь/к/JUCE && cmake --build build-tests
python3 tests/make_media.py "$(which ffmpeg)" /tmp/media
python3 tests/slow_server.py /tmp/media &
./build-tests/worker_test_artefacts/Debug/worker_test dl
```

## Лицензия

Copyright © 2026 ziplockkk

TubeGrab — свободная программа: её можно использовать, изучать, изменять и распространять на условиях **GNU Affero General Public License версии 3** ([LICENSE.md](LICENSE.md)). Главное условие: если ты распространяешь TubeGrab или изменённую версию (в том числе собранные файлы), исходный код нужно открыть под той же лицензией. Программа поставляется «как есть», без каких-либо гарантий.

Сторонние компоненты:

- **JUCE** — фреймворк, на котором собран TubeGrab; используется на условиях AGPLv3 (у JUCE есть и коммерческая лицензия).
- **Утилиты** не входят в TubeGrab и скачиваются отдельно с официальных страниц: [yt-dlp](https://github.com/yt-dlp/yt-dlp) — Unlicense, [deno](https://github.com/denoland/deno) — MIT, ffmpeg — GPL (Windows: [yt-dlp/FFmpeg-Builds](https://github.com/yt-dlp/FFmpeg-Builds), macOS: [ffmpeg.martin-riedl.de](https://ffmpeg.martin-riedl.de)).
