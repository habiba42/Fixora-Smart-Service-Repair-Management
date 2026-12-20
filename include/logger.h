
#ifndef LOGGER_H
#define LOGGER_H

#include <iostream>
#include <string>
using namespace std;

class Logger
{
private:

    Logger()
    {
        cout << "Logger Initialized!" << endl;
    }

public:

    
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

   
    static Logger& getInstance()
    {
        static Logger instance;
        return instance;
    }

   
    void log(string message)
    {
        cout << "[FIXORA LOG] "
             << message << endl;
    }
};

#endif
