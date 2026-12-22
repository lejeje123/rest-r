# Калькулятор эффективности хеджирования валютных рисков

Индивидуальный расчётный модуль C++17 для учебного REST API [mal-corp/rest-c](https://github.com/mal-corp/rest-c). За основу взят вариант № 20. Модуль вычисляет стоимость валютного контракта, сценарную величину риска, затраты на хеджирование и его эффективность. Поддерживаются прямая и обратная задачи.

## Запуск

Из корня репозитория:

```bash
cmake -S . -B build
cmake --build build
./build/rest_server
```

Сервер слушает только `127.0.0.1:8080`. Проверка: `curl http://127.0.0.1:8080/health`. Не используйте учебные учётные записи и эту упрощённую модель в рабочей финансовой системе.

## Формат запросов

Маршрут: POST `/api/v1.1/works/calc-individual`. Требуется действительный Bearer-токен из `/api/v1.1/auth/login`.

Прямой расчёт:

```json
{
  "mode": 1,
  "contract_value_foreign_currency": 10000,
  "current_fx_rate": 90,
  "forecasted_volatility_percentage": 10,
  "hedging_cost_percentage": 2
}
```

Для приведённых данных: стоимость контракта 900000, риск 90000, затраты 18000, чистая защита 72000, эффективность 80%.

Обратный расчёт:

```json
{
  "mode": 2,
  "contract_value_foreign_currency": 10000,
  "current_fx_rate": 90,
  "forecasted_volatility_percentage": 10,
  "target_efficiency_percentage": 75
}
```

Максимальная стоимость хеджирования — 2,5%, эффективность — 75%.

## Математическая модель

Если a — сумма контракта, r — курс, v — ожидаемое неблагоприятное изменение курса (%), c — стоимость хеджирования (%), то L = a × r, R = L × v / 100, C = L × c / 100, B = R − C, E = 100 × (1 − c / v). Обратная задача при требовании E ≥ t: c = min(50, v × (1 − t / 100)).

Предполагается полное покрытие сценарной потери; это не статистическая оценка VaR и не рекомендация заключать сделки.

## Тестирование

```bash
mkdir -p build
c++ -std=c++17 -Wall -Wextra -pedantic tests/test_variant_mine.cpp -o build/test_variant
./build/test_variant
```

Ожидается: `TOTAL 33 PASSED 33 FAILED 0`.

Маршрут GET `/api/v1.1/admin/run-tests` для admin/owner объединяет 20 исходных и 33 индивидуальных проверки (53 теста).

- `src/modules/individual/variant_mine.hpp` — расчётное ядро.
- `src/modules/individual/variant_tests.hpp` — индивидуальные автотесты.
- `tests/test_variant_mine.cpp` — автономная программа запуска тестов.
- `src/modules/individual/task.hpp` — подключение модуля к серверному каркасу.
- `src/routes/public.hpp` — включение собственных автотестов в административный маршрут.

Исходный сервер сохраняет лицензию MIT и авторство оригинального проекта.
