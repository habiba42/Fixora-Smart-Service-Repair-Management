
#ifndef BOOKING_H
#define BOOKING_H

#include <iostream>
#include <string>
using namespace std;

class Booking
{
public:
    string customerName;
    string serviceType;
    string address;
    string appointmentDate;
    string problemDescription;

    void display()
    {
        cout << "\n----- FIXORA BOOKING -----" << endl;
        cout << "Customer: " << customerName << endl;
        cout << "Service: " << serviceType << endl;
        cout << "Address: " << address << endl;
        cout << "Date: " << appointmentDate << endl;
        cout << "Problem: " << problemDescription << endl;
    }
};

#endif
