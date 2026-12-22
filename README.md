[![C++ Build and Tests](https://github.com/lejeje123/rest-r/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/lejeje123/rest-r/actions/workflows/ci.yml)

# Калькулятор эффективности хеджирования валютных рисков

**Курсовая работа по программированию — Решетнев Дмитрий Андреевич, УИБО-04-25.**

Учебный REST-API C++17 (RBAC), на основе проекта [mal-corp/rest-c](https://github.com/mal-corp/rest-c).

Проект собирается **без внешних зависимостей** (кроме SQLite) и работает
на Windows, Linux и macOS

[ТЗ для индивидуального выполнения](https://github.com/mal-corp/rest-c/blob/main/src/modules/individual/README.md)

## Индивидуальный модуль — калькулятор эффективности хеджирования валютных рисков

Реализация на основе варианта № 20: прямая задача (эффективность хеджирования), обратная задача (предельная стоимость при заданной эффективности), 33 собственных автотеста и 53 проверки через административный маршрут.

[Описание калькулятора, примеры запросов и команды тестирования](README_variant.md).

---

## Возможности

- **Многопоточность** — `httplib` обрабатывает каждый запрос в отдельном
  потоке из пула.
- **Авторизация через Bearer-токены** — с ограниченным временем жизни
  (TTL Time to Live настраивается).
- **RBAC** — Role-Based Access Control, три роли: `user`, `admin`, `owner`. Доступ к защищённым
  эндпоинтам проверяется.
- **Безопасные пароли** — соль + Secure Hash Algorithm SHA-256. В БД пароли в открытом виде
  не хранятся.
- **SQL-защита** — Structured Query Language, все запросы параметризованы через `?` (нет
  SQL-инъекций).
- **JSON** — JavaScript Object Notation все ответы возвращаются в формате JSON.
- **Единый формат ошибок** — middleware перехватывает исключения и
  стандартизирует ответы.
- **CORS** — Cross-Origin Resource Sharing, браузерные клиенты (fetch/AJAX) работают из коробки.
- **Healthcheck** — `GET /health` для мониторинга.
- **Логирование** — каждый запрос пишется в консоль и в таблицу `logs`.

---

## Структура проекта

```
rest-r/
├── .github/workflows/ci.yml              CI: сборка, CTest, HTTP-проверки
├── tests/test_variant_mine.cpp          Запуск 33 автотестов
├── README_variant.md                     Модель, примеры и ограничения
├── frontend/index.html                   Редактор запросов к серверу
├── CMakeLists.txt                          Сборка
├── main.cpp                                Точка входа + middleware
├── README.md                               Этот файл
└── src/
    ├── json.hpp                            Сборка JSON-ответов
    ├── crypto.hpp                          SHA-256, пароли, токены
    ├── database.hpp                        Работа с SQLite + конфиг
    │
    ├── routes/
    │   ├── auth.hpp                        8 эндпоинтов авторизации
    │   └── public.hpp                      Счётчики, история, admin-эндпоинты
    │
    ├── modules/
    │   ├── example/
    │   │   └── stats.hpp                   Демо: статистика (как пример)
    │   └── individual/
    │       ├── task.hpp                    Каркас индивидуального задания (не трогать)
    │       ├── variant_roi.hpp             Исходный пример: ROMI/ROAS
    │       ├── variant_mine.hpp            Калькулятор валютных рисков
    │       ├── variant_tests.hpp           33 автономных проверки
    │       └── README.md                   ТЗ-Инструкция к выполнению
    │
    └── lib/
        ├── httplib.h                       Сторонний HTTP-движок
        └── sqlite_loader.hpp               Загрузчик SQLite
```


---

## Быстрая проверка проекта (CMake + CTest)

```bash
git clone https://github.com/lejeje123/rest-r.git
cd rest-r
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --verbose --output-on-failure
```

CTest запускает автономный файл `tests/test_variant_mine.cpp`: ожидаемый итог `TOTAL 33 PASSED 33 FAILED 0`. Сервер и база данных для этого не нужны. В [GitHub Actions](https://github.com/lejeje123/rest-r/actions) сборка и CTest автоматически выполняются на Linux и Windows. Дополнительно можно запустить workflow вручную кнопкой Run workflow — тогда проверка также выполняется на macOS. На Linux и при ручном запуске на macOS проверяются HTTP-запросы к запущенному серверу, включая неправильные данные, авторизацию и 53 встроенных проверки.

На macOS/Linux сервер запускается командой `./build/rest_server`. Для Windows с Visual Studio (multi-config) — `./build/Release/rest_server.exe`, а с Ninja — `./build/rest_server.exe`. Сервер доступен только на локальном адресе `http://127.0.0.1:8080`. GitHub Actions выполняет проверки, но не размещает постоянно работающий сервер.

Если на macOS нет CMake, используйте установленный Apple Clang из Xcode Command Line Tools:

```bash
mkdir -p build
xcrun clang++ -std=c++17 -pthread main.cpp -lsqlite3 -o build/rest_server
xcrun clang++ -std=c++17 -Wall -Wextra -pedantic tests/test_variant_mine.cpp -o build/test_variant
./build/test_variant
./build/rest_server
```

Для ручной проверки откройте `frontend/index.html` после запуска сервера, выполните вход как `user1`, выберите прямой или обратный расчёт и измените JSON. Неправильные диапазоны, пропущенные и лишние поля, неверный JSON должны отклоняться с HTTP 400. Проверка без токена — HTTP 401. Подробнее: [README_variant.md](README_variant.md).

---

## Быстрый старт

### Windows (w64devkit)

Проект протестирован с портативным GCC-дистрибутивом
[w64devkit](https://github.com/skeeto/w64devkit/releases).

```powershell
# 1. Убедитесь, что sqlite3.dll лежит рядом с .exe, ИЛИ
#    используется встроенный winsqlite3.dll (Windows 10+).

# 2. Сборка
cd C:\wp\cpp\REST-API
Remove-Item -Recurse -Force CMakeCache.txt, CMakeFiles, build.ninja, .ninja_deps, .ninja_log, cmake_install.cmake -ErrorAction SilentlyContinue
cmake .
cmake --build .

# 3. Запуск
.\rest_server.exe
```

### Linux (Ubuntu/Debian) 
[cmake](https://cmake.org/download/).

```bash
sudo apt update
sudo apt install -y build-essential cmake sqlite3 libsqlite3-dev

cd REST-API
cmake .
cmake --build .
./rest_server
```

### macOS

```bash
xcode-select --install
brew install cmake sqlite

cd REST-API
cmake .
cmake --build .
./rest_server
```

Успешный запуск:

```
=============================================
  Server running on http://localhost:8080
  Healthcheck: http://localhost:8080/health
=============================================
```

### Стартовые пользователи

При первом запуске создаются три аккаунта:

| Логин    | Пароль   | Роль    |
|----------|----------|---------|
| `owner1` | `owner1` | owner   |
| `admin1` | `admin1` | admin   |
| `user1`  | `user1`  | user    |


### Веб-коллекция для тестирования и работы: `frontend/index.html`

---

## Безопасность

| Механизм | Реализация |
|----------|-----------|
| Хеширование паролей | Соль + SHA-256 (`<salt>$<hash>`) |
| Генерация токенов | `std::mt19937_64` + `std::random_device` |
| SQL-инъекции | Все запросы параметризованы через `?` |
| JSON-инъекции | Все строки проходят через `jesc()` |
| RBAC | Проверка роли в защищённых эндпоинтах |
| TTL токена | Сессии истекают через `TOKEN_TTL_SECONDS` |
| Многопоточность | Мьютекс `db_lock` на всех запросах к БД |
| Размер запроса | Ограничение 1 МБ в `main.cpp` |

**Для продакшена дополнительно:**
- Использовать PBKDF2/bcrypt/argon2 вместо SHA-256.
- Настроить HTTPS (TLS).
- Разрешить CORS не для `*`, а для конкретных доменов.
- Ограничить rate-limit по IP.

---


## Тестирование

### Проверка SQL-инъекций

```bash
curl -X POST http://localhost:8080/api/v1.1/auth/login \
  -H "Content-Type: application/json" \
  -d '{"username":"'"'"' OR 1=1 --","password":"x"}'
# → 401 Invalid credentials (инъекция не проходит)
```

### Проверка RBAC

```bash
# Логин как обычный user
curl -X POST http://localhost:8080/api/v1.1/auth/login \
  -H "Content-Type: application/json" \
  -d '{"username":"user1","password":"user1"}'

# Попытка получить список пользователей — 403
curl http://localhost:8080/api/v1.1/auth/users \
  -H "Authorization: Bearer <USER_TOKEN>"
```


## Решение проблем

### `sqlite3.dll not found`

**Причина:** Windows не нашла SQLite.
**Решение:**
- Скачайте `sqlite3.dll` с https://www.sqlite.org/download.html
  (раздел **Precompiled Binaries for Windows**).
- Положите рядом с `rest_server.exe`.
- **Или** запустите на Windows 10/11 — подхватится встроенный
  `winsqlite3.dll` из `C:\Windows\System32`.

### `[ERROR] bind: Address already in use`

**Причина:** порт 8080 занят другим процессом.
**Решение:**

```powershell
Get-Process | Where-Object { $_.ProcessName -match "rest_server" }
Stop-Process -Name rest_server -Force
```

Или измените порт в `main.cpp`:

```cpp
svr.listen("127.0.0.1", 8081);
```

### 401 Unauthorized после логина

**Причины:**
1. Токен просрочен (по умолчанию 5 минут).
2. Сервер был перезапущен — таблица `sessions` очищается при старте.
3. В заголовке пропущен `Bearer `.

**Решение:** залогиньтесь заново, скопируйте свежий токен.

### 403 Forbidden на `/auth/users`

**Причина:** у текущего пользователя роль `user`, а не `admin`/`owner`.
**Решение:** залогиньтесь как `admin1` / `admin1`.


### Очистить базу

```powershell
# Остановите сервер, удалите файл, перезапустите
Remove-Item data\rest.db
.\rest_server.exe
```

При следующем запуске схема пересоздастся, стартовые пользователи
появятся снова.

---

## Лицензия

Учебный проект. Сторонние библиотеки:
- [`cpp-httplib`](https://github.com/yhirose/cpp-httplib) — MIT.
- [`SQLite`](https://sqlite.org) — Public Domain.