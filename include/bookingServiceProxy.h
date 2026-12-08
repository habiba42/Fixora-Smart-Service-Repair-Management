
#ifndef BOOKINGSERVICEPROXY_H
#define BOOKINGSERVICEPROXY_H

#include <iostream>
#include "booking.h"

using namespace std;

// Subject Interface
class BookingService
{
public:
    virtual bool createBooking(const Booking& booking) = 0;

    virtual ~BookingService() = default;
};

// Real Subject
class RealBookingService : public BookingService
{
public:
    bool createBooking(const Booking& booking) override
    {
        cout << "Booking successfully created for "
             << booking.customerName << endl;

        return true;
    }
};

// Proxy
class BookingServiceProxy : public BookingService
{
private:
    RealBookingService realService;
    bool isAuthenticated;

public:
    BookingServiceProxy(bool authenticated)
    {
        isAuthenticated = authenticated;
    }

    bool createBooking(const Booking& booking) override
    {
        if (isAuthenticated)
        {
            cout << "Access Granted!" << endl;

            return realService.createBooking(booking);
        }
        else
        {
            cout << "Access Denied! Please login first."
                 << endl;

            return false;
        }
    }
};

#endif
