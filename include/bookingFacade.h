
#ifndef BOOKINGFACADE_H
#define BOOKINGFACADE_H

#include "paymentAdapter.h"
#include "logger.h"
#include "bookingEventPublisher.h"
#include "booking.h"
#include "bookingServiceProxy.h"
#include "serviceHandlerFactory.h"
#include "technicianAssignment.h"
#include "serviceCost.h"

#include <iostream>
#include <vector>
#include <memory>

using namespace std;

class BookingFacade
{
public:

    void processBooking(
        const Booking& booking,
        BookingServiceProxy& proxy,
        ServiceHandlerFactory& factory,
        TechnicianAssignmentStrategy& strategy,
        vector<Technician>& technicians,
        ServiceCost* cost,
        BookingEventPublisher& publisher,
        PaymentProcessor& payment)
    {
        Logger& logger = Logger::getInstance();

        logger.log("Fixora booking process started.");

        // 1. Booking Access Check
        cout << "\n----- BOOKING ACCESS CHECK -----" << endl;

        if (!proxy.createBooking(booking))
        {
            cout << "Booking process stopped!" << endl;
            return;
        }

        publisher.notifyAll("Your booking has been created!");
        logger.log("New booking created successfully.");

        // 2. Service Processing
        cout << "\n----- SERVICE PROCESSING -----" << endl;

        unique_ptr<ServiceHandler> handler(
            factory.createHandler()
        );

        handler->handleService();

        logger.log("Repair service processing completed.");

        // 3. Technician Assignment
        cout << "\n----- TECHNICIAN ASSIGNMENT -----" << endl;

        TechnicianAssignmentContext context;

        context.setStrategy(&strategy);

        Technician* assigned =
            context.assignTechnician(technicians);

        if (assigned != nullptr)
        {
            cout << "Assigned Technician: "
                 << assigned->name << endl;

            cout << "Distance: "
                 << assigned->distance << " km" << endl;

            cout << "Rating: "
                 << assigned->rating << endl;

            cout << "Active Jobs: "
                 << assigned->activeJobs << endl;

            publisher.notifyAll(
                "A technician has been assigned!"
            );

            logger.log("Technician assigned successfully.");
        }
        else
        {
            cout << "No technician available!" << endl;
            return;
        }

        // 4. Service Cost Calculation
        cout << "\n----- SERVICE COST -----" << endl;

        if (cost == nullptr)
        {
            cout << "Service cost unavailable!" << endl;
            return;
        }

        cout << "Service: "
             << cost->getDescription() << endl;

        cout << "Total Cost: Tk. "
             << cost->getCost() << endl;

        logger.log("Service cost calculated successfully.");

        // 5. Payment Processing
        cout << "\n----- PAYMENT PROCESSING -----" << endl;

        payment.pay(cost->getCost());

        cout << "Payment processed successfully!" << endl;

        logger.log("Payment request processed.");

    }
};

#endif
