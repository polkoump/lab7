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
