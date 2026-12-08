
#ifndef SERVICEHANDLER_H
#define SERVICEHANDLER_H

#include <iostream>
using namespace std;


class ServiceHandler
{
public:
    virtual void handleService() = 0;

    virtual ~ServiceHandler() = default;
};


class ACRepairHandler : public ServiceHandler
{
public:
    void handleService() override
    {
        cout << "Handling AC Repair Service" << endl;
    }
};


class ElectricalHandler : public ServiceHandler
{
public:
    void handleService() override
    {
        cout << "Handling Electrical Repair Service" << endl;
    }
};


class PlumbingHandler : public ServiceHandler
{
public:
    void handleService() override
    {
        cout << "Handling Plumbing Service" << endl;
    }
};

#endif
