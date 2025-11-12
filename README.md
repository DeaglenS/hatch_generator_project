# Hatch Generator

Генератор штриховки для полигонов на C++20.

## Сборка

```bash
mkdir build && cd build
cmake -DENABLE_TELEMETRY=ON -DBUILD_TESTING=ON ..
cmake --build . --config Release
```

## Запуск

```bash
# Прямоугольник
./hatch_generator --angle 45 --step 1 --rect 0,0,10,10 --svg out.svg

# Полигон
./hatch_generator --angle 30 --step 0.8 --poly 0,0;100,0;100,60;60,60;60,40;0,40 --svg hatch.svg

# С метриками
./hatch_generator --angle 45 --step 1 --rect 0,0,200,120 --svg out.svg --metrics-port 8080 --health-port 8081 --serve 30
```

## Тесты

```bash
ctest --output-on-failure -C Release
```

## Мониторинг

Запуск стека мониторинга (Prometheus + Grafana + OTel Collector):

```bash
docker compose up -d
```

- Prometheus: http://localhost:9090
- Grafana: http://localhost:3000 (admin/admin)
- Метрики: http://localhost:8080/metrics
- Health: http://localhost:8081/healthz
