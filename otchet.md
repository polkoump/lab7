## Московский государственный технический университет имени Н.Э. Баумана

# Отчёт по лабораторной работе № 7 «Изучение потоковой многозадачности»


**Выполнила:** Смирнова Полина Игоревна  
**Проверил:** Барыкин Дмиртий Ваильевич  
**Группа:** ИУ8-14  
**Вариант:** 22
Номер задания: 22 % 5 = 2.

**Москва, 2026**


## 1. Цель работы

Научиться запускать несколько потоков в C++, передавать им параметры и синхронизировать их с помощью мьютекса, блокировки и условной переменной.

## 2. Задание

Кроме главного создаются три потока. `thread1` печатает n1 произведений вещественных чисел, `thread2` печатает n2 сумм, `thread3` печатает n3 случайных чисел. Числа для операций лежат в массивах, которые заполняются до запуска потоков. Имя потока и количество значений передаются через параметры.

- Часть 1: две программы (класс `thread` и `future` с `async`), запуски без задержки и с задержкой 10 мс.
- Часть 2: печать строки без разрывов (мьютекс и блокировка), ожидание потоков через условную переменную.

## 3. Краткая теория

- **Поток** — это отдельная ветка выполнения программы. Порядок, в котором работают потоки, выбирает операционная система.
- **thread** запускает функцию в новом потоке, а `join` ждёт её окончания.
- **async** запускает функцию и возвращает `future`. Метод `get` ждёт окончания и отдаёт результат.
- **mutex** пропускает к общему ресурсу (здесь это `cout`) только один поток за раз.
- **lock_guard** сам захватывает мьютекс и сам освобождает его в конце блока.
- **condition_variable** позволяет потоку спать, пока другой поток не сообщит о событии.

## 4. Часть 1. Программа с классом thread

```cpp
#include <iostream>
#include <string>
#include <vector>
#include <random>
#include <chrono>
#include <thread>
#include <cstdlib>
#include <iomanip>

using namespace std;

int readValue(const string& text, int minValue, int maxValue)
{
    int value = 0;
    while (true)
    {
        cout << text << " (" << minValue << ".." << maxValue << "): ";
        if (cin >> value && value >= minValue && value <= maxValue)
            return value;
        if (cin.eof())
            exit(1);
        cout << "Oshibka vvoda, povtorite" << endl;
        cin.clear();
        cin.ignore(10000, '\n');
    }
}

vector<double> makeArray(int size, mt19937& gen)
{
    uniform_real_distribution<double> dist(1.0, 10.0);
    vector<double> data(size);
    for (double& x : data)
        x = dist(gen);
    return data;
}

void pauseFor(int ms)
{
    if (ms > 0)
        this_thread::sleep_for(chrono::milliseconds(ms));
}

void multiplyTask(string name, int n, const vector<double>& a, const vector<double>& b, int delay)
{
    for (int i = 0; i < n; ++i)
    {
        cout << '\n' << name;
        pauseFor(delay);
        cout << ": " << a[i] << " * " << b[i] << " = " << a[i] * b[i];
    }
}

void addTask(string name, int n, const vector<double>& a, const vector<double>& b, int delay)
{
    for (int i = 0; i < n; ++i)
    {
        cout << '\n' << name;
        pauseFor(delay);
        cout << ": " << a[i] << " + " << b[i] << " = " << a[i] + b[i];
    }
}

void randomTask(string name, int n, unsigned seed, int delay)
{
    mt19937 gen(seed);
    uniform_int_distribution<int> dist(0, 999);
    for (int i = 0; i < n; ++i)
    {
        cout << '\n' << name;
        pauseFor(delay);
        cout << ": " << dist(gen);
    }
}

int main()
{
    int n1 = readValue("Vvedite n1", 1, 100);
    int n2 = readValue("Vvedite n2", 1, 100);
    int n3 = readValue("Vvedite n3", 1, 100);
    int delay = readValue("Zaderzhka, ms", 0, 1000);

    mt19937 gen(22);
    vector<double> a = makeArray(n1, gen);
    vector<double> b = makeArray(n1, gen);
    vector<double> c = makeArray(n2, gen);
    vector<double> d = makeArray(n2, gen);

    cout << fixed << setprecision(2);

    thread t1(multiplyTask, "thread1", n1, cref(a), cref(b), delay);
    thread t2(addTask, "thread2", n2, cref(c), cref(d), delay);
    thread t3(randomTask, "thread3", n3, 2022u, delay);

    t1.join();
    t2.join();
    t3.join();

    cout << "\nGlavniy potok: rabota zavershena" << endl;
    return 0;
}
```

## 5. Часть 1. Программа с future и async

```cpp
#include <iostream>
#include <string>
#include <vector>
#include <random>
#include <chrono>
#include <thread>
#include <cstdlib>
#include <iomanip>
#include <future>

using namespace std;

int readValue(const string& text, int minValue, int maxValue)
{
    int value = 0;
    while (true)
    {
        cout << text << " (" << minValue << ".." << maxValue << "): ";
        if (cin >> value && value >= minValue && value <= maxValue)
            return value;
        if (cin.eof())
            exit(1);
        cout << "Oshibka vvoda, povtorite" << endl;
        cin.clear();
        cin.ignore(10000, '\n');
    }
}

vector<double> makeArray(int size, mt19937& gen)
{
    uniform_real_distribution<double> dist(1.0, 10.0);
    vector<double> data(size);
    for (double& x : data)
        x = dist(gen);
    return data;
}

void pauseFor(int ms)
{
    if (ms > 0)
        this_thread::sleep_for(chrono::milliseconds(ms));
}

string multiplyTask(string name, int n, const vector<double>& a, const vector<double>& b, int delay)
{
    for (int i = 0; i < n; ++i)
    {
        cout << '\n' << name;
        pauseFor(delay);
        cout << ": " << a[i] << " * " << b[i] << " = " << a[i] * b[i];
    }
    return name;
}

string addTask(string name, int n, const vector<double>& a, const vector<double>& b, int delay)
{
    for (int i = 0; i < n; ++i)
    {
        cout << '\n' << name;
        pauseFor(delay);
        cout << ": " << a[i] << " + " << b[i] << " = " << a[i] + b[i];
    }
    return name;
}

string randomTask(string name, int n, unsigned seed, int delay)
{
    mt19937 gen(seed);
    uniform_int_distribution<int> dist(0, 999);
    for (int i = 0; i < n; ++i)
    {
        cout << '\n' << name;
        pauseFor(delay);
        cout << ": " << dist(gen);
    }
    return name;
}

int main()
{
    int n1 = readValue("Vvedite n1", 1, 100);
    int n2 = readValue("Vvedite n2", 1, 100);
    int n3 = readValue("Vvedite n3", 1, 100);
    int delay = readValue("Zaderzhka, ms", 0, 1000);

    mt19937 gen(22);
    vector<double> a = makeArray(n1, gen);
    vector<double> b = makeArray(n1, gen);
    vector<double> c = makeArray(n2, gen);
    vector<double> d = makeArray(n2, gen);

    cout << fixed << setprecision(2);

    future<string> f1 = async(launch::async, multiplyTask, "thread1", n1, cref(a), cref(b), delay);
    future<string> f2 = async(launch::async, addTask, "thread2", n2, cref(c), cref(d), delay);
    future<string> f3 = async(launch::async, randomTask, "thread3", n3, 2022u, delay);

    string r1 = f1.get();
    string r2 = f2.get();
    string r3 = f3.get();

    cout << "\nZaversheny: " << r1 << ", " << r2 << ", " << r3;
    cout << "\nGlavniy potok: rabota zavershena" << endl;
    return 0;
}
```

## 6. Результаты части 1

Везде n1 = n2 = n3 = 20. Исходные числа при каждом запуске одинаковые. Показаны первые 12 строк вывода. Запуски сделаны в Linux на одном ядре процессора.

### Без задержки (thread)

```text
thread1: 7.32 * 9.51 = 69.61
thread1: 7.57 * 9.42 = 71.32
thread1: 6.74 * 1.50 = 10.13
thread1: 8.02 * 1.87 = 14.98
thread1: 8.62 * 8.98 = 77.39
thread1: 9.04 * 4.59 = 41.46
thread1: 3.11 * 9.59 = 29.84
thread1: 1.10 * 7.70 = 8.49
thread1: 5.18 * 8.00 = 41.40
thread1: 8.22 * 9.35 = 76.90
thread1: 2.38 * 9.46 = 22.55
thread1: 2.00 * 5.93 = 11.87
```

Три запуска дали одинаковый вывод. С `async` три запуска тоже совпали между собой.

### Задержка 10 мс (thread), запуск 1

```text
thread1
thread2
thread3: 9.38 + 7.99 = 17.38
thread2: 9
thread3: 7.32 * 9.51 = 69.61
thread1: 7.57 * 9.42 = 71.32
thread1: 882
thread3: 5.54 + 4.29 = 9.83
thread2: 499
thread3: 8.07 + 7.39 = 15.46
thread2: 6.74 * 1.50 = 10.13
thread1: 8.02 * 1.87 = 14.98
```

### Задержка 10 мс (thread), запуск 2

```text
thread1
thread2
thread3: 9.38 + 7.99 = 17.38
thread2: 9
thread3: 7.32 * 9.51 = 69.61
thread1: 7.57 * 9.42 = 71.32
thread1: 882
thread3: 5.54 + 4.29 = 9.83
thread2: 499
thread3: 8.07 + 7.39 = 15.46
thread2: 6.74 * 1.50 = 10.13
thread1: 5.44 + 8.46 = 13.90
```

### Задержка 10 мс (async)

```text
thread1
thread2
thread3: 7.32 * 9.51 = 69.61
thread1: 9.38 + 7.99 = 17.38
thread2: 9
thread3: 7.57 * 9.42 = 71.32
thread1: 882
thread3: 5.54 + 4.29 = 9.83
thread2: 6.74 * 1.50 = 10.13
thread1: 499
thread3: 8.07 + 7.39 = 15.46
thread2: 5.44 + 8.46 = 13.90
```

### Выводы по части 1

- Без задержки каждый поток успевал напечатать много строк подряд, потому что работы мало. На другом компьютере, особенно с несколькими ядрами, строки могут перемешаться.
- С задержкой поток засыпает между именем и значением, и в это время печатают другие. Строки разрываются, а значение может оказаться после чужого имени.
- Порядок вывода меняется от запуска к запуску.
- `thread` и `async` ведут себя одинаково. С `async` удобнее получать результат из потока.

## 7. Часть 2. Синхронизация

```cpp
#include <iostream>
#include <string>
#include <vector>
#include <random>
#include <chrono>
#include <thread>
#include <cstdlib>
#include <iomanip>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <sstream>
#include <functional>

using namespace std;

int readValue(const string& text, int minValue, int maxValue)
{
    int value = 0;
    while (true)
    {
        cout << text << " (" << minValue << ".." << maxValue << "): ";
        if (cin >> value && value >= minValue && value <= maxValue)
            return value;
        if (cin.eof())
            exit(1);
        cout << "Oshibka vvoda, povtorite" << endl;
        cin.clear();
        cin.ignore(10000, '\n');
    }
}

vector<double> makeArray(int size, mt19937& gen)
{
    uniform_real_distribution<double> dist(1.0, 10.0);
    vector<double> data(size);
    for (double& x : data)
        x = dist(gen);
    return data;
}

void pauseFor(int ms)
{
    if (ms > 0)
        this_thread::sleep_for(chrono::milliseconds(ms));
}

mutex coutMutex;
mutex doneMutex;
condition_variable doneSignal;
queue<string> doneNames;

void printLine(const string& name, const string& value, bool useGuard, int delay)
{
    if (useGuard)
    {
        lock_guard<mutex> lock(coutMutex);
        cout << name;
        pauseFor(delay);
        cout << ": " << value << endl;
    }
    else
    {
        coutMutex.lock();
        cout << name;
        pauseFor(delay);
        cout << ": " << value << endl;
        coutMutex.unlock();
    }
}

void notifyMain(const string& name)
{
    {
        lock_guard<mutex> lock(doneMutex);
        doneNames.push(name);
    }
    doneSignal.notify_one();
}

string format(double x, char op, double y)
{
    ostringstream out;
    out << fixed << setprecision(2) << x << ' ' << op << ' ' << y << " = "
        << (op == '*' ? x * y : x + y);
    return out.str();
}

void operationTask(string name, int n, const vector<double>& a, const vector<double>& b,
                   char op, bool useGuard, int delay)
{
    for (int i = 0; i < n; ++i)
        printLine(name, format(a[i], op, b[i]), useGuard, delay);
    notifyMain(name);
}

void randomTask(string name, int n, unsigned seed, bool useGuard, int delay)
{
    mt19937 gen(seed);
    uniform_int_distribution<int> dist(0, 999);
    for (int i = 0; i < n; ++i)
        printLine(name, to_string(dist(gen)), useGuard, delay);
    notifyMain(name);
}

void waitForThreads(int count)
{
    for (int i = 0; i < count; ++i)
    {
        unique_lock<mutex> lock(doneMutex);
        doneSignal.wait(lock, [] { return !doneNames.empty(); });
        string name = doneNames.front();
        doneNames.pop();
        lock.unlock();

        lock_guard<mutex> outLock(coutMutex);
        cout << "Glavniy potok: " << name << " zavershil rabotu" << endl;
    }
}

int main()
{
    int n1 = readValue("Vvedite n1", 1, 100);
    int n2 = readValue("Vvedite n2", 1, 100);
    int n3 = readValue("Vvedite n3", 1, 100);
    int delay = readValue("Zaderzhka, ms", 0, 1000);

    mt19937 gen(22);
    vector<double> a = makeArray(n1, gen);
    vector<double> b = makeArray(n1, gen);
    vector<double> c = makeArray(n2, gen);
    vector<double> d = makeArray(n2, gen);

    for (bool useGuard : {false, true})
    {
        cout << (useGuard ? "\n--- lock_guard ---" : "\n--- mutex lock/unlock ---") << endl;

        thread t1(operationTask, "thread1", n1, cref(a), cref(b), '*', useGuard, delay);
        thread t2(operationTask, "thread2", n2, cref(c), cref(d), '+', useGuard, delay);
        thread t3(randomTask, "thread3", n3, 2022u, useGuard, delay);

        waitForThreads(3);

        t1.join();
        t2.join();
        t3.join();
    }

    cout << "Glavniy potok: rabota zavershena" << endl;
    return 0;
}
```

### Результат (n1 = n2 = n3 = 4, задержка 10 мс)

```text
--- mutex lock/unlock ---
thread1: 7.32 * 8.62 = 63.08
thread1: 7.57 * 9.04 = 68.47
thread1: 6.74 * 3.11 = 20.96
thread2: 5.18 + 1.80 = 6.98
thread3: 9
thread3: 882
thread3: 499
thread1: 8.02 * 1.10 = 8.84
thread2: 8.22 + 8.82 = 17.04
thread2: 2.38 + 4.98 = 7.36
Glavniy potok: thread1 zavershil rabotu
thread3: 513
thread2: 2.00 + 2.16 = 4.16
Glavniy potok: thread3 zavershil rabotu
Glavniy potok: thread2 zavershil rabotu

--- lock_guard ---
thread1: 7.32 * 8.62 = 63.08
thread2: 5.18 + 1.80 = 6.98
thread3: 9
thread3: 882
thread3: 499
thread1: 7.57 * 9.04 = 68.47
thread1: 6.74 * 3.11 = 20.96
thread3: 513
thread2: 8.22 + 8.82 = 17.04
thread2: 2.38 + 4.98 = 7.36
thread2: 2.00 + 2.16 = 4.16
thread1: 8.02 * 1.10 = 8.84
Glavniy potok: thread3 zavershil rabotu
Glavniy potok: thread2 zavershil rabotu
Glavniy potok: thread1 zavershil rabotu
Glavniy potok: rabota zavershena
```

### Выводы по части 2

- Имя и значение всегда стоят в одной строке, даже с задержкой внутри.
- Порядок строк разных потоков всё равно может меняться: мьютекс защищает строку, но не задаёт очередь.
- Оба способа дают правильный результат. `lock_guard` надёжнее: мьютекс освободится, даже если внутри блока возникнет исключение.
- Главный поток получает по одному оповещению от каждого потока. Имена кладутся в очередь, поэтому оповещение не теряется, даже если пришло раньше, чем главный поток начал ждать.

## 8. Общий вывод

Без синхронизации вывод потоков непредсказуем. Мьютекс убирает разрывы строк, а условная переменная позволяет главному потоку ждать дочерние без постоянных проверок в цикле.
