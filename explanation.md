# C++ 概念逐步解析 — 設備感測器系統

本文件針對這個專案中每一個非顯而易見的 C++ 設計決策，逐檔案進行說明。
撰寫目的是作為面試 ASML / AMAT 類型職位的準備材料。

---

## 目錄

1. [Sensor.h — 抽象基底類別](#1-sensorh--抽象基底類別)
2. [Sensor.cpp — RAII 實踐](#2-sensorcpp--raii-實踐)
3. [TempSensor / PressureSensor — 繼承與覆寫](#3-tempsensor--pressuresensor--繼承與覆寫)
4. [DataLogger.h — 用 shared_ptr 管理所有權](#4-dataloggerh--用-shared_ptr-管理所有權)
5. [DataLogger.cpp — 移動語意與多型派發](#5-dataloggercpp--移動語意與多型派發)
6. [main.cpp — 整合所有概念](#6-maincpp--整合所有概念)
7. [GasFlowSensor — 擴充繼承層級（步驟 B）](#7-gasflowsensor--擴充繼承層級步驟-b)
8. [Alarm — shared_ptr 與共享所有權（步驟 C）](#8-alarm--shared_ptr-與共享所有權步驟-c)
9. [橫切關注點：Reference 與 Pointer 的選擇](#9-橫切關注點reference-與-pointer-的選擇)

---

## 1. `Sensor.h` — 抽象基底類別

```cpp
class Sensor {
public:
    explicit Sensor(const std::string& id);
    virtual ~Sensor();

    const std::string& getId() const;

    virtual double read() const = 0;
    virtual std::string unit() const = 0;

private:
    std::string id_;
};
```

### `explicit` 建構子

`explicit` 防止編譯器將 `std::string`（或字串字面值）隱式轉換成 `Sensor`。
沒有 `explicit` 的話，`void foo(Sensor s)` 這樣的函式就可以用 `foo("TEMP-01")` 呼叫，
這是一個隱式轉換——雖然可以編譯，但幾乎從來不是開發者的本意。

```cpp
// 加了 explicit：這行不會編譯——這是好事。
Sensor s = "TEMP-01";   // 錯誤：不允許隱式轉換
Sensor s("TEMP-01");    // OK：直接建構
```

> 在 Java 中沒有「隱式轉換建構子」的概念，所以 `explicit` 在 Java 沒有對應語法。
> 在 C++ 中，對所有只有一個參數的建構子加上 `explicit` 是最佳實踐。

---

### `virtual ~Sensor()` — 為什麼解構子必須是 virtual

這是 C++ 最重要的規則之一。

`DataLogger` 持有 `vector<shared_ptr<Sensor>>`。當一個 `shared_ptr<Sensor>` 被銷毀時，
它會對內部的原始指標呼叫 `delete`——而 `delete` 會呼叫**靜態型別** `Sensor` 的解構子，
而不是衍生型別的解構子。

沒有 `virtual` 的情況：
```
shared_ptr<Sensor> p = make_shared<TempSensor>("X");
// p 被銷毀 → 只呼叫 Sensor::~Sensor()
// TempSensor::~TempSensor() 永遠不會被呼叫 → 資源洩漏
```

有 `virtual` 的情況：
```
// p 被銷毀 → 透過 vtable 查找 → 先呼叫 TempSensor::~TempSensor()，
// 再呼叫 Sensor::~Sensor() — 正確的清理鏈
```

**規則：** 任何作為基底類別且擁有 virtual 方法的類別，解構子都必須宣告為 `virtual`。

---

### Pure virtual：`= 0`

```cpp
virtual double read() const = 0;
```

這讓 `Sensor` 成為**抽象類別**——它無法被直接實例化：

```cpp
Sensor s("X");  // 編譯錯誤：無法實例化抽象類別
```

這強制每個具體的子類別都必須提供自己的 `read()` 實作。
這是 C++ 版本的 Java `abstract` 方法或 `interface` 方法。與 Java 的比較：

| | Java | C++ |
|---|---|---|
| 抽象方法 | `abstract double read();` | `virtual double read() = 0;` |
| 抽象類別 | `abstract class Sensor` | 含有至少一個 pure virtual 方法的類別 |
| 介面 | `interface Sensor` | 只有 pure virtual 方法加上 virtual 解構子的類別 |

---

### `const std::string& getId() const`

這裡有兩個 `const`，含義不同：

- **回傳型別 `const std::string&`** — 回傳 `id_` 的唯讀 reference，呼叫者無法修改內部字串，也不會產生複製。
- **尾端的 `const`** — 將這個方法標記為「const 成員函式」，承諾不修改任何成員變數。這讓這個方法可以在 `const Sensor` 物件和 `const` reference 上被呼叫。

```cpp
const Sensor& ref = *somePtr;
ref.getId();   // OK — getId() 是 const 方法
ref.read();    // OK — read() 是 const 方法
```

---

## 2. `Sensor.cpp` — RAII 實踐

```cpp
Sensor::Sensor(const std::string& id) : id_(id) {
    std::cout << "[Sensor] " << id_ << " — connection opened\n";
}

Sensor::~Sensor() {
    std::cout << "[Sensor] " << id_ << " — connection closed\n";
}
```

### 成員初始化列表：`: id_(id)`

這是 C++ 初始化成員變數的正確方式。這**不是**賦值——而是直接建構。對於非簡單型別，差異很重要：

```cpp
// 初始化列表（正確）：
Sensor::Sensor(const std::string& id) : id_(id) {}
// id_ 從 id 直接建構一次 — 只呼叫一次 std::string 建構子

// 在函式本體中賦值（較差）：
Sensor::Sensor(const std::string& id) {
    id_ = id;  // id_ 先被預設建構，再被賦值 — 兩次操作
}
```

對 `std::string` 而言效能差異很小。但對沒有預設建構子的型別，
初始化列表是**唯一**的初始化方式。

---

### RAII（Resource Acquisition Is Initialization，資源獲取即初始化）

RAII 是 C++ 最重要的資源管理模式，核心概念：

- 在**建構子**中取得資源
- 在**解構子**中釋放資源
- 語言保證當物件離開作用域時解構子一定會執行——即使拋出例外也不例外

在這個專案中，「開啟連線」和「關閉連線」用 log 訊息模擬。
在真實的設備軟體中，可能像這樣：

```cpp
Sensor::Sensor(const std::string& id) : id_(id) {
    fd_ = open_hardware_port(id);  // 真實的資源取得
}

Sensor::~Sensor() {
    close_hardware_port(fd_);      // 保證執行的清理
}
```

**為什麼這在半導體設備中很重要：** 硬體埠、共享記憶體區段、檔案描述子，即使程式在操作中途崩潰也必須被釋放。
RAII 不需要任何 `try/finally` 就能保證清理。Java 用 `try-with-resources` 做到這件事；
C++ 對任何在堆疊上或 smart pointer 內的物件都自動做到。

---

## 3. `TempSensor` / `PressureSensor` — 繼承與覆寫

```cpp
class TempSensor : public Sensor {
public:
    explicit TempSensor(const std::string& id, double minC = 20.0, double maxC = 120.0);
    ~TempSensor() override;

    double read() const override;
    std::string unit() const override;
    ...
};
```

### `override` 關鍵字（C++11）

`override` 告訴編譯器：「我打算覆寫基底類別的 virtual 函式。」
如果簽名與基底類別的任何 virtual 函式不符，就會是**編譯錯誤**。

```cpp
// 沒有 override — 靜默的 bug：
double Read() const;    // 打字錯誤：大寫 R — 這是一個全新的函式，不是覆寫
                        // 編譯器不會說任何話，read() 永遠不會被呼叫

// 有 override — 在編譯時期被抓到：
double Read() const override;  // 錯誤：'Read' 沒有覆寫任何基底類別方法
```

> 在 Java 中，`@Override` 這個 annotation 行為完全相同。差別在於：Java 的 `@Override` 是選用的，最多只是警告；
> 而 C++ 的 `override` 一旦簽名不符就是硬性編譯錯誤。

---

### 建構子鏈：`: Sensor(id)`

```cpp
TempSensor::TempSensor(const std::string& id, double minC, double maxC)
    : Sensor(id), minC_(minC), maxC_(maxC) { ... }
```

基底類別 `Sensor` 沒有預設建構子——它需要 `id`。衍生類別**必須**在初始化列表中明確呼叫基底類別建構子，
否則無法編譯。

在 Java 這是在建構子本體內呼叫 `super(id)`。在 C++ 則在初始化列表中完成，
它在建構子本體執行**之前**就已執行——保證基底類別完全建構後，衍生類別才開始初始化自己的成員。

---

### 用 `<random>` 和 `thread_local` 模擬數值

```cpp
double TempSensor::read() const {
    thread_local static std::mt19937 rng{std::random_device{}()};
    std::uniform_real_distribution<double> dist(minC_, maxC_);
    return dist(rng);
}
```

**`std::mt19937`** — Mersenne Twister，一個高品質的偽亂數產生器。
比舊的 C `rand()` 好很多，後者週期短且分布品質差。

**`std::random_device{}`** — 從硬體熵源取得種子（非偽亂數）。只在初始化時用一次，
確保每次執行產生不同的序列。

**`thread_local static`** — 兩個關鍵字協同作用：
- `static` — 物件在呼叫之間持續存在（每個 translation unit 一個 RNG，不會每次呼叫都重建）
- `thread_local` — 每個執行緒有自己的副本，多個執行緒同時呼叫 `read()` 時不會對同一個 RNG 物件產生競爭條件。這讓 `read()` 不需要 mutex 就能達到執行緒安全。

**`std::uniform_real_distribution`** — 將 RNG 的輸出映射成 `[min, max]` 範圍內的均勻分布。
這是 C++ 的做法；在 Java 中你會用 `ThreadLocalRandom.current().nextDouble(min, max)`。

---

## 4. `DataLogger.h` — 用 `shared_ptr` 管理所有權

```cpp
class DataLogger {
public:
    void addSensor(std::shared_ptr<Sensor> sensor);
    void logAll() const;
    std::size_t count() const;

private:
    std::vector<std::shared_ptr<Sensor>> sensors_;
};
```

### 為什麼用 `vector<shared_ptr<Sensor>>` 而不是 `vector<Sensor>`

如果你寫 `vector<Sensor>`，就會發生**物件切割（object slicing）**：

```cpp
vector<Sensor> sensors;
sensors.push_back(TempSensor("X"));  // TempSensor 被切割成 Sensor
                                      // 所有衍生類別的資料與 vtable 資訊都遺失了
sensors[0].read();                    // 呼叫 Sensor::read()，但它不存在（pure virtual）
                                      // 未定義行為或崩潰
```

使用 `vector<shared_ptr<Sensor>>`，每個元素都是指向真實物件的指標，vtable 指標被保留，
`read()` 會正確派發到衍生類別的實作。

---

### `unique_ptr` vs `shared_ptr` — 選擇正確的 smart pointer

這個專案兩者都用到。以下說明各自的使用時機：

**`std::unique_ptr<T>` — 獨占所有權：**
- 獨占一個物件；不能複製；可以移動
- 與原始指標相比零額外開銷——沒有參考計數
- 當任何時間點只有一個擁有者時使用

```cpp
auto p = std::make_unique<TempSensor>("X");  // p 獨占 TempSensor
auto q = p;                                   // 編譯錯誤：unique_ptr 不能複製
auto q = std::move(p);                        // OK：所有權轉移給 q，p 變成 null
```

**`std::shared_ptr<T>` — 共享所有權：**
- 多個 `shared_ptr` 實例可以指向同一個物件
- 內部的參考計數追蹤目前有多少個擁有者
- 當最後一個 `shared_ptr` 歸零時物件才被銷毀
- 小額開銷：每次複製/銷毀都會遞增/遞減參考計數

```cpp
auto p = std::make_shared<TempSensor>("X");  // 參考計數 = 1
auto q = p;                                   // 參考計數 = 2 — 兩者都擁有這個物件
p.reset();                                    // 參考計數 = 1 — 物件仍然存活
q.reset();                                    // 參考計數 = 0 — TempSensor 在此被銷毀
```

**在這個專案中：** `DataLogger` 儲存 `shared_ptr<Sensor>`，讓某些感測器也能被 `Alarm` 擁有。
如果一個感測器只被記錄、從未被共享，它的 `use_count` 會維持在 1——功能上與 `unique_ptr` 相同，
只是略有額外開銷。

**為什麼不用原始指標 `Sensor*`？**
使用原始指標，你必須手動 `delete` 每一個你 `new` 出來的指標。漏掉一個 → 記憶體洩漏。
刪除兩次 → 未定義行為（崩潰）。Smart pointer 從設計上讓這些問題不可能發生。

**Java 類比：** Java 的垃圾回收機制讓你完全不用思考所有權。在沒有 GC 的 C++ 中，
`unique_ptr` 提供確定性的零開銷清理；`shared_ptr` 提供參考計數的清理。
兩者都在**可預測的時間點**執行解構子——而不是像 Java GC 那樣「某個不確定的時間點」。

---

## 5. `DataLogger.cpp` — 移動語意與多型派發

```cpp
void DataLogger::addSensor(std::shared_ptr<Sensor> sensor) {
    sensors_.push_back(std::move(sensor));
}
```

### `std::move` 與移動語意

`sensor` 是 `addSensor` 內的一個區域變數。要把它放入 `sensors_`，
我們需要**轉移**所有權到 vector 裡——不能複製（複製 `unique_ptr` 是被刪除的操作）。

`std::move(sensor)` 將 `sensor` 轉型成 rvalue reference（`shared_ptr<Sensor>&&`），
表示「這個物件的資源可以被奪走」。`push_back` 接著呼叫 `shared_ptr` 的移動建構子，
轉移內部的原始指標並將 `sensor` 設為 null（或空狀態）。

`std::move(sensor)` 之後，`sensor` 處於合法但空的狀態——再使用它會是一個 bug。
這就是為什麼移動語意需要仔細思考物件生命週期。

**Java 類比：** Java 沒有移動語意，因為 reference 永遠是以值複製（複製的是 reference，不是物件本身）。
C++ 的值型別有明確的複製建構子與移動建構子之分。

---

### `logAll` 中的 virtual 派發

```cpp
for (const auto& s : sensors_) {
    std::cout << "  [" << s->getId() << "] " << s->read() << " " << s->unit() << "\n";
}
```

`s` 是 `const shared_ptr<Sensor>&`。呼叫 `s->read()` 會經過 vtable：
1. `s` 解引用 `shared_ptr` 取得原始的 `Sensor*`
2. `->read()` 查找實際物件（例如 `TempSensor`）的 vtable
3. 呼叫 `TempSensor::read()`，而不是 `Sensor::read()`

這就是**執行期多型**——正確的函式在執行時根據物件的實際型別選擇，而非指標的靜態型別。
`DataLogger` 對 `TempSensor` 或 `PressureSensor` 一無所知；它只透過 `Sensor` 介面操作。

**Virtual dispatch 的代價：** 每次 virtual 呼叫多一次 vtable 間接查找。
在每秒讀取數千個感測器的熱迴圈中，這很重要。在以 1 Hz 記錄的控制系統中，完全無關緊要。
要知道什麼時候需要在意這件事。

---

## 6. `main.cpp` — 整合所有概念

```cpp
DataLogger logger;

logger.addSensor(std::make_shared<TempSensor>("TEMP-01"));
logger.addSensor(std::make_shared<TempSensor>("TEMP-02", 50.0, 200.0));
logger.addSensor(std::make_shared<PressureSensor>("PRESS-01"));

auto sharedPressure = std::make_shared<PressureSensor>("PRESS-02", 0.5, 10.0);
logger.addSensor(sharedPressure);

logger.logAll();

return 0;
// <- logger 在此被銷毀：sensors_ 中的 shared_ptr 依反向順序銷毀
```

### `std::make_shared` / `std::make_unique`（C++14）

永遠優先使用 `make_shared<T>(args...)` 而非 `new T(args...)`。兩個理由：

1. **例外安全：** `new T` 後再接 `shared_ptr<T>(ptr)` 之間有一個窗口，原始指標已存在但還沒有 smart pointer 擁有它——這個窗口如果拋出例外就會洩漏記憶體。`make_shared` / `make_unique` 以原子方式完成分配與包裝。
2. **清晰性：** 程式碼中永遠不會出現原始指標，意圖明確無歧義。

---

### LIFO 銷毀順序

輸出顯示感測器依插入的反向順序被銷毀：
```
FLOW-01 → PRESS-02 → PRESS-01 → TEMP-02 → TEMP-01
```

`std::vector` 在被銷毀時從後往前銷毀元素，這是 C++ 標準保證的行為。
每個元素是 `shared_ptr`，其解構子會觸發 virtual 解構子鏈：
`TempSensor::~TempSensor()` → `Sensor::~Sensor()`。

這種可預測的銷毀順序，正是 RAII 在 C++ 中可靠的原因。
在 Java 中，你無法預測 finalizer 何時執行（甚至不確定是否會執行）。
在 C++ 中，解構子的執行時間是確定的。

---

### `main.cpp` 中零個 `delete`——達成目標

原始目標說明：*「`main.cpp` 裡不能出現任何一個 `delete`。」*

這個目標達成了，因為：
- `make_shared` / `make_unique` 取代了 `new` 加手動所有權管理
- `shared_ptr` / `unique_ptr` 取代了手動 `delete`
- `DataLogger` 的解構子（由編譯器生成）銷毀 `vector`，vector 銷毀每個 `shared_ptr`，`shared_ptr` 銷毀每個 `Sensor`

整個清理鏈由作用域結束和解構子鏈驅動——零手動記憶體管理。

---

## 7. `GasFlowSensor` — 擴充繼承層級（步驟 B）

```cpp
class GasFlowSensor : public Sensor {
public:
    explicit GasFlowSensor(const std::string& id, double minSccm = 0.0, double maxSccm = 500.0);
    ~GasFlowSensor() override;
    double read() const override;
    std::string unit() const override;
private:
    double minSccm_;
    double maxSccm_;
};
```

### 這展示了什麼：C++ 中的開放/封閉原則

新增 `GasFlowSensor` 只需要：
- 一個新的 `.h` 和 `.cpp` 檔案
- `Sensor.h`、`DataLogger.h`、`DataLogger.cpp` **零修改**

`DataLogger::logAll()` 透過 vtable 呼叫 `s->read()`，它完全不知道也不在乎 `s` 的具體型別是什麼。
這就是**開放/封閉原則**：系統對擴充開放（可以新增感測器型別），對修改封閉（現有程式碼不需改動）。

在 Java 中也是一樣——新增一個實作介面的類別，其他什麼都不需要改。在 C++ 中，
vtable 機制使這成為可能；關鍵要求是基底類別中的 `virtual` 關鍵字。

### 單位：`sccm`（standard cubic centimetres per minute，標準立方公分每分鐘）

這是半導體氣體輸送系統中使用的真實單位（ALD、CVD、蝕刻腔體都用這個）。
ASML 和 AMAT 的工程師每天都在處理 sccm。使用真實單位讓模擬更貼近現實，
也讓你在面試中有具體的東西可以談。

---

## 8. `Alarm` — `shared_ptr` 與共享所有權（步驟 C）

```cpp
class Alarm {
public:
    Alarm(const std::string& name, std::shared_ptr<Sensor> sensor, double threshold);
    void check() const;
    long sensorUseCount() const;
private:
    std::string name_;
    std::shared_ptr<Sensor> sensor_;
    double threshold_;
};
```

### 共享所有權的情境

```
make_shared<PressureSensor>("PRESS-02")
         │
         ├── sharedPressure  （main 中的區域變數）    use_count = 1
         ├── logger.sensors_[3]                       use_count = 2
         └── pressAlarm.sensor_                       use_count = 3
```

三個 `shared_ptr` 實例都指向同一個 `PressureSensor` 物件。只要其中任何一個存在，物件就不會被銷毀。
輸出確認了這一點：

```
sharedPressure use_count = 3
```

呼叫 `sharedPressure.reset()` 後，use_count 降到 2，感測器仍然存活。
只有當 `logger` 和 `pressAlarm` 都被銷毀後，計數才會降到 0，解構子才會執行。

---

### `Alarm` 建構子以值接收 `shared_ptr`，然後移動它

```cpp
Alarm::Alarm(const std::string& name, std::shared_ptr<Sensor> sensor, double threshold)
    : name_(name), sensor_(std::move(sensor)), threshold_(threshold) { ... }
```

`sensor` 是 `shared_ptr` 的一個區域副本——複製 `shared_ptr` 會將參考計數加 1。
`std::move(sensor)` 到 `sensor_` 的過程，是將這次參考計數遞增直接轉移到成員變數中，
不會再額外遞增/遞減一次。這是「我想有效率地持有這個 shared_ptr 的一份副本」的正確寫法。

如果你寫 `sensor_(sensor)` 而非 `sensor_(std::move(sensor))` 也能運作——
但在成員初始化期間會多做一次遞增再遞減的無謂操作。
對 `shared_ptr` 來說這是輕微的低效。在高競爭的多執行緒程式碼中則有影響。

---

### `use_count()` — 適合除錯，不適合邏輯判斷

```cpp
long Alarm::sensorUseCount() const {
    return sensor_.use_count();
}
```

`use_count()` 存在的目的是診斷。**永遠不要在生產程式碼中用它做決策：**

```cpp
// 錯誤 — 在多執行緒中有競爭條件：
if (sensor_.use_count() == 1) {
    // 我以為自己是唯一擁有者——但另一個執行緒可能剛好複製了一份
}
```

在單執行緒的除錯會話中，用它觀察行為是沒問題的。
在生產環境中，信任解構子鏈來處理清理——不要手動檢查參考計數。

---

### 為什麼 `Alarm` 儲存 `shared_ptr` 而不是 `Sensor*`

你可能會想：為什麼不在 `Alarm` 裡只存一個原始的 `Sensor*`？感測器由 `DataLogger` 擁有，
只要 `DataLogger` 的生命週期比 `Alarm` 長，原始指標就是安全的。

問題在於：在真實的設備軟體中，物件的生命週期是複雜的。感測器模組可能被熱插拔，
logger 可能在 recipe 之間被重置，alarm 可能比 logger 存活更久。
使用 `shared_ptr` 表示只要有任何擁有者持有 reference，感測器物件就會繼續存活——
無論銷毀順序如何，你永遠不會得到懸空指標。

`Alarm` 中的原始 `Sensor*` 是一種「非擁有的借用」——只有在你能保證被指向的物件比指標活得更久時才安全。
在簡單的程式碼中這沒問題，但需要手動推理生命週期。`shared_ptr` 將生命週期的保證編碼到型別系統中。

---

## 9. 橫切關注點：Reference 與 Pointer 的選擇

這份表格彙整了這個程式碼庫中每一個 `&` 和 `*` 的決策，以及背後的理由。

| 位置 | 使用的型別 | 理由 |
|---|---|---|
| `Sensor(const std::string& id)` | `const T&` | 唯讀，不複製；字串存在於呼叫者的作用域中 |
| `getId() const` 回傳 `const std::string&` | `const T&` | 不複製地暴露內部字串；對呼叫者唯讀 |
| `addSensor(std::shared_ptr<Sensor> sensor)` | 以值傳遞（內部 move） | 呼叫者以值傳入；`std::move` 到成員可避免多餘的參考計數遞增 |
| `sensors_` 儲存 `shared_ptr<Sensor>` | 共享 smart pointer | 堆積分配、多型；多個模組可能共同擁有 |
| `Alarm::sensor_` 儲存 `shared_ptr<Sensor>` | 共享 smart pointer | Alarm 共同擁有感測器；無論銷毀順序如何物件都能存活 |
| `for (const auto& s : sensors_)` | `const T&` | 唯讀借用 `shared_ptr`；不複製、不轉移所有權 |
| `s->read()` | `->` （指標解引用） | `s` 是 `shared_ptr`；必須解引用才能觸及 `Sensor` 介面 |
| `sharedPressure.reset()` in main | 修改區域 `shared_ptr` | 明確釋放區域所有權；物件透過 logger + alarm 繼續存活 |

**通用規則：**
- 只需讀取、且物件已存在於某處時，使用 `const T&`
- 需要修改呼叫者的物件時，使用 `T&`
- 函式應該擁有或複製資料時，使用 `T`（以值傳遞）
- 只有一個擁有者時，使用 `unique_ptr<T>`；與原始指標相比零額外開銷
- 多個模組需要共同擁有同一個物件時，使用 `shared_ptr<T>`
- 只在能靜態保證生命週期的情況下，才將原始 `T*` 用於非擁有的借用
