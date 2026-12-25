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
