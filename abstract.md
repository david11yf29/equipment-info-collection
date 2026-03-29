# 設備感測器資料收集系統

## 為什麼選這個題目？

直接對應 ASML/AMAT 的工作場景——機台會有各種感測器（溫度、壓力、氣體流量），需要收集、儲存、查詢這些數據。題目本身就是你面試時的故事素材。

---

## 核心學習目標

| 概念 | 說明 |
|------|------|
| **Reference vs Pointer** | 決定何時用 `&`、`*`、`const T&`——這是設計決策，不只是語法 |
| **Smart Pointer** | 用 `unique_ptr` 管理感測器物件生命週期；用 `shared_ptr` 處理多模組共享資料 |
| **繼承與多型** | 不同感測器繼承同一 `Sensor` base class，透過 `virtual` 實現不同讀值行為 |
| **RAII** | 感測器「開啟連線」時取得資源，destructor 自動關閉，不需手動清理 |

---

## 建議的系統結構

```
sensor_system/
├── include/
│   ├── Sensor.h          ← abstract base class
│   ├── TempSensor.h      ← 繼承 Sensor
│   ├── PressureSensor.h  ← 繼承 Sensor
│   └── DataLogger.h      ← 用 smart pointer 持有 Sensor
└── src/
    ├── main.cpp
    ├── Sensor.cpp
    ├── TempSensor.cpp
    ├── PressureSensor.cpp
    └── DataLogger.cpp
```

---

## 核心設計目標

1. `Sensor` 是 abstract class，有 pure virtual 的 `read()` 方法，**不能被直接實例化**
2. `DataLogger` 用 `vector<unique_ptr<Sensor>>` 持有所有感測器，不是 raw pointer，不是 value
3. `Sensor` 的 constructor 模擬「開啟連線」，destructor 模擬「關閉連線」，透過 console 輸出讓你親眼看到物件生命週期
4. `main.cpp` 裡**完全不出現 `delete`**
