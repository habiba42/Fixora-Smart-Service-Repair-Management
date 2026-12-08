
#include <iostream>
#include <vector>

#include "bookingBuilder.h"
#include "bookingFacade.h"
#include "paymentAdapter.h"

using namespace std;

int main()
{
    cout << "Welcome to Fixora!" << endl;
    cout << "Smart Service & Repair Management Platform" << endl;

    // 1. Select Repair Service
    int choice;

    cout << "\nSelect Your Repair Service:" << endl;
    cout << "1. AC Repair" << endl;
    cout << "2. Electrical Repair" << endl;
    cout << "3. Plumbing" << endl;

    cout << "Enter choice: ";
    cin >> choice;

    // 2. Factory Pattern
    ACRepairFactory acFactory;
    ElectricalFactory electricalFactory;
    PlumbingFactory plumbingFactory;

    ServiceHandlerFactory* factory = nullptr;
    string service;

    if (choice == 1)
    {
        factory = &acFactory;
        service = "AC Repair";
    }
    else if (choice == 2)
    {
        factory = &electricalFactory;
        service = "Electrical Repair";
    }
    else if (choice == 3)
    {
        factory = &plumbingFactory;
        service = "Plumbing";
    }
    else
    {
        cout << "Invalid choice!" << endl;
        return 0;
    }

    // 3. Builder Pattern
    BookingBuilder builder;

    Booking myBooking = builder
        .setCustomer("Habiba")
        .setService(service)
        .setAddress("Dhaka, Bangladesh")
        .setDate("10 December 2026")
        .setProblem("Repair service required")
        .build();

    myBooking.display();

    // 4. Proxy Pattern
    BookingServiceProxy proxy(true);

    // 5. Technician Information
    vector<Technician> technicians =
    {
        {"Shihab", 2.0, 4.5, 3},
        {"Sanju", 5.0, 4.9, 1},
        {"Hasan", 3.0, 4.7, 2}
    };

    // 6. Strategy Pattern
    int strategyChoice;

    cout << "\nSelect Technician Strategy:" << endl;
    cout << "1. Nearest Technician" << endl;
    cout << "2. Highest Rated Technician" << endl;
    cout << "3. Lowest Workload Technician" << endl;

    cout << "Choose Strategy: ";
    cin >> strategyChoice;

    NearestTechnicianStrategy nearest;
    HighestRatedStrategy highest;
    LowestWorkloadStrategy lowest;

    TechnicianAssignmentStrategy* strategy = nullptr;

    if (strategyChoice == 1)
        strategy = &nearest;
    else if (strategyChoice == 2)
        strategy = &highest;
    else if (strategyChoice == 3)
        strategy = &lowest;
    else
    {
        cout << "Invalid strategy!" << endl;
        return 0;
    }

    // 7. Decorator Pattern
    BasicServiceCost basicCost(service);

    EmergencyService emergency(&basicCost);
    AdditionalParts parts(&emergency);
    ExtendedWarranty warranty(&parts);

    // 8. Observer Pattern
    CustomerObserver customer;
    TechnicianObserver technicianObserver;
    AdminObserver admin;

    BookingEventPublisher publisher;

    publisher.subscribe(&customer);
    publisher.subscribe(&technicianObserver);
    publisher.subscribe(&admin);

    // 9. Adapter Pattern - Payment Selection
    cout << "\n===== FIXORA PAYMENT SYSTEM =====" << endl;

    cout << "1. Pay with bKash" << endl;
    cout << "2. Pay with Nagad" << endl;
    cout << "3. Pay with SSLCommerz" << endl;

    int paymentChoice;

    cout << "Choose Payment Method: ";
    cin >> paymentChoice;

    BKashAdapter bkash;
    NagadAdapter nagad;
    SSLCommerzAdapter ssl;

    PaymentProcessor* payment = nullptr;

    if (paymentChoice == 1)
        payment = &bkash;
    else if (paymentChoice == 2)
        payment = &nagad;
    else if (paymentChoice == 3)
        payment = &ssl;
    else
    {
        cout << "Invalid payment method!" << endl;
        return 0;
    }

    // 10. Facade Pattern
    BookingFacade facade;

    cout << "\n===== FIXORA BOOKING SYSTEM =====" << endl;

    facade.processBooking(
        myBooking,
        proxy,
        *factory,
        *strategy,
        technicians,
        &warranty,
        publisher,
        *payment
    );

    return 0;
}
