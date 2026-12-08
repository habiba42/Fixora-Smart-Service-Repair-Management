
#ifndef LOGGER_H
#define LOGGER_H

#include <iostream>
#include <string>
using namespace std;

class Logger
{
private:

    // Private constructor
    Logger()
    {
        cout << "Logger Initialized!" << endl;
    }

public:

    // Prevent copying
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    // Single instance
    static Logger& getInstance()
    {
        static Logger instance;
        return instance;
    }

    // Logging function
    void log(string message)
    {
        cout << "[FIXORA LOG] "
             << message << endl;
    }
};

#endif
