
#ifndef BOOKINGEVENTPUBLISHER_H
#define BOOKINGEVENTPUBLISHER_H

#include <iostream>
#include <vector>
#include <string>
using namespace std;

class BookingObserver
{
public:
    virtual void update(string message) = 0;

    virtual ~BookingObserver() = default;
};


class CustomerObserver : public BookingObserver
{
public:
    void update(string message) override
    {
        cout << "Customer Notification: "
             << message << endl;
    }
};


class TechnicianObserver : public BookingObserver
{
public:
    void update(string message) override
    {
        cout << "Technician Notification: "
             << message << endl;
    }
};


class AdminObserver : public BookingObserver
{
public:
    void update(string message) override
    {
        cout << "Admin Notification: "
             << message << endl;
    }
};


class BookingEventPublisher
{
private:
    vector<BookingObserver*> observers;

public:
    void subscribe(BookingObserver* observer)
    {
        observers.push_back(observer);
    }

    void notifyAll(string message)
    {
        for (BookingObserver* observer : observers)
        {
            observer->update(message);
        }
    }
};

#endif
