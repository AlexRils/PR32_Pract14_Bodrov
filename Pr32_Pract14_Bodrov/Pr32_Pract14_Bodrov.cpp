
#include <iostream>
#include <Windows.h>


#define MAX_LOGS 1000
#define MAX_TEXT 128

/**
* Структура записи журнала событий
*/

struct LogRecord {

    DWORD threadId;
    int priority;
    DWORD tick;
    char message[MAX_TEXT];

};

/**
* Структура Журнала событий
*/

struct LogBuffer {

    LogRecord records[MAX_LOGS];
    LONG index;

};



LogBuffer logBuffer = {};

CRITICAL_SECTION criticalSection;

int useCriticalSection = 0;

LONG running = 1;


void AddLog(const char* message)
{
    if (useCriticalSection == 1) {

        EnterCriticalSection(&criticalSection);
    }

    if (logBuffer.index < MAX_LOGS) {

        LONG currentIndex = logBuffer.index;

        logBuffer.records[currentIndex].threadId = GetCurrentThreadId();

        logBuffer.records[currentIndex].priority = GetThreadPriority(GetCurrentThread());

        logBuffer.records[currentIndex].tick = GetTickCount();

        sprintf_s(logBuffer.records[currentIndex].message, "%s  Общая запись №%d", message, currentIndex + 1);

        logBuffer.index++;

    }

    if (useCriticalSection == 1) {

        LeaveCriticalSection(&criticalSection);

    }

}



DWORD WINAPI Logger(LPVOID lpParam)
{
    const char* name = (const char*)lpParam;

    for (int i = 0; i < 1000; i++) {

        if (running == 0) {
            break;
        }

        char message[MAX_TEXT];

        sprintf_s(message, "%s: запись №%d", name, i + 1);

        AddLog(message);

        Sleep(10 + GetTickCount() % 91);
    }

    return 0;
}



DWORD WINAPI Observer(LPVOID lpParam)
{
    while (running == 1) {

        LogRecord lastRecords[5] = {};

        int count = 0;

        if (useCriticalSection == 1) {

            EnterCriticalSection(&criticalSection);

        }

        LONG index = logBuffer.index;

        if (index > MAX_LOGS) {

            index = MAX_LOGS;

        }

        for (int i = index - 5; i < index; i++) {

            if (i >= 0) {
                lastRecords[count] = logBuffer.records[i];
                count++;
            }

        }

        if (useCriticalSection == 1) {

            LeaveCriticalSection(&criticalSection);

        }

        std::cout << std::endl;

        std::cout << "Последние записи:" << std::endl;

        for (int i = 0; i < count; i++) {

            std::cout << "ID: " << lastRecords[i].threadId << "  Приоритет = " << lastRecords[i].priority << "  Время = " << GetTickCount() - lastRecords[i].tick << "мс" << "  " << lastRecords[i].message << std::endl;
        }

        if (index >= MAX_LOGS) {
            break;
        }

        Sleep(100);
    }

    return 0;
}

void StartProgram(int mode)
{
    logBuffer = {};

    running = 1;

    useCriticalSection = mode;

    if (useCriticalSection == 1) {

        InitializeCriticalSection(&criticalSection);

    }


    SetProcessAffinityMask(GetCurrentProcess(), 1);

    HANDLE threads[4];

    threads[0] = CreateThread(NULL, 0, Logger, (LPVOID)"T1", 0, NULL);
    threads[1] = CreateThread(NULL, 0, Logger, (LPVOID)"T2", 0, NULL);
    threads[2] = CreateThread(NULL, 0, Logger, (LPVOID)"T3", 0, NULL);
    threads[3] = CreateThread(NULL, 0, Observer, NULL, 0, NULL);

    SetThreadPriority(threads[0], THREAD_PRIORITY_HIGHEST);
    SetThreadPriority(threads[1], THREAD_PRIORITY_NORMAL);
    SetThreadPriority(threads[2], THREAD_PRIORITY_BELOW_NORMAL);
    SetThreadPriority(threads[3], THREAD_PRIORITY_LOWEST);


    WaitForMultipleObjects(3, threads, TRUE, INFINITE);


    running = 0;

    WaitForSingleObject(threads[3], INFINITE);

    int countT1 = 0;
    int countT2 = 0;
    int countT3 = 0;

    std::cout << "Результаты =" << std::endl;

    for (int i = 0; i < logBuffer.index && i < MAX_LOGS; i++) {

        if (strncmp(logBuffer.records[i].message, "T1", 2) == 0) {
            countT1++;
        }

        if (strncmp(logBuffer.records[i].message, "T2", 2) == 0) {
            countT2++;
        }

        if (strncmp(logBuffer.records[i].message, "T3", 2) == 0) {
            countT3++;
        }

    }

    std::cout << "T1 записей: " << countT1 << std::endl;
    std::cout << "T2 записей: " << countT2 << std::endl;
    std::cout << "T3 записей: " << countT3 << std::endl;

    std::cout << "Всего записей: " << logBuffer.index << std::endl;

    for (int i = 0; i < 4; i++) {
        CloseHandle(threads[i]);
    }

    if (useCriticalSection == 1) {
        DeleteCriticalSection(&criticalSection);
    }
}






int main()
{

    setlocale(LC_ALL, "Russian");

    srand(time(NULL));

    while (true) {
        
        std::cout << "Критические секции:" << std::endl;

        std::cout << "1 - запуск с критическими секциями" << std::endl;

        std::cout << "2 - запуск без критических секций" << std::endl;

        std::cout << "0 - выход" << std::endl;

        int vibor = 0;
        std::cin >> vibor;

        switch (vibor)
        {
        case 1: {

            StartProgram(1);

            break;
        }

        case 2: {

            StartProgram(0);

            break;

        }
        case 0: {

            std::cout << "завершение программы" << std::endl;

            return 0;

        }


        default:

            std::cout << "не правильный выбор";

            break;
        }



    }





}
