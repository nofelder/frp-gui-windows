# FRP Config Editor (Windows)

**RU** | [English below](#english)

Простой графический редактор конфигов [frp](https://github.com/fatedier/frp): `frpc` (клиент) и `frps` (сервер).
frp открывает доступ из интернета к компьютеру за NAT: на сервере с публичным адресом работает `frps`, на домашнем устройстве `frpc`.
Эта программа помогает составить и проверить их настройки. Сама она туннели не поднимает и frp в себя не включает.

- Один небольшой exe без установки и без .NET; цель: Windows Vista и новее (x86 и x64).
- TOML и INI. Форма меняет только изменённые поля, остальные строки и комментарии сохраняются.
- Добавление прокси tcp, udp, http, https.
- Перетащите на окно конфиг (тип и формат определяются сами) или бинарник frpc/frps (Windows, Linux x86/x64/arm/arm64, OpenWrt mips/mipsle): программа определит версию и подстроит поля.
- Диапазон версий frp «от – до»: параметры, которых нет хотя бы в одной версии диапазона, отключены, а при сохранении выдаётся предупреждение. Таблица построена по настоящим бинарникам всех релизов frp (`sync/frp-compat.json`).
- Кнопка «Проверить через frp» запускает `verify` вашего frpc/frps.
- Русский и английский интерфейс.

**Как пользоваться:** скачайте exe из Releases, выберите frpc или frps и целевую ОС, откройте конфиг или начните новый,
заполните поля, нажмите «Поля → текст», затем «Сохранить как». Путь к frpc/frps нужен только для проверки.

| Целевая ОС | Версия frp | Формат |
|---|---|---|
| Windows 10/11 | 0.52 и новее | TOML |
| Windows 7/8 | 0.22.0 – 0.54.0 (Go 1.11–1.20) | INI, а с 0.52.0 и TOML |
| Vista | 0.21.0 и старее (Go 1.10) | INI |
| Универсал | все версии | INI, только параметры, известные каждой версии |

Статус: ранняя версия. Планируется: мониторинг подключений и история, вкладка
[ssh-frps-client](https://github.com/spicicpein/ssh-frps-client), правка конфигов по SSH (Raspberry Pi, OpenWrt), загрузка frp и автозапуск.

## English

A small native GUI editor for [frp](https://github.com/fatedier/frp) `frpc` / `frps` configs, targeting Windows Vista and newer.
TOML and INI, comment-preserving form editing, proxy adding, validation through your own `frpc/frps verify`, RU/EN interface.
It does not include frp itself. Early version; get the exe from Releases.

Build: `sh build.sh` (mingw-w64). Core tests: `sh tests/run.sh`.
