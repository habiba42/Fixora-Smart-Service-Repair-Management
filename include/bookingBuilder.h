
#ifndef BOOKINGBUILDER_H
#define BOOKINGBUILDER_H

#include "booking.h"

class BookingBuilder
{
private:
    Booking booking;

public:
    BookingBuilder& setCustomer(string name)
    {
        booking.customerName = name;
        return *this;
    }

    BookingBuilder& setService(string service)
    {
        booking.serviceType = service;
        return *this;
    }

    BookingBuilder& setAddress(string address)
    {
        booking.address = address;
        return *this;
    }

    BookingBuilder& setDate(string date)
    {
        booking.appointmentDate = date;
        return *this;
    }

    BookingBuilder& setProblem(string problem)
    {
        booking.problemDescription = problem;
        return *this;
    }

    Booking build()
    {
        return booking;
    }
};

#endif
