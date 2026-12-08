
#ifndef SERVICECOST_H
#define SERVICECOST_H

#include <iostream>
#include <string>
using namespace std;

// Component Interface
class ServiceCost
{
public:
    virtual double getCost() const = 0;
    virtual string getDescription() const = 0;

    virtual ~ServiceCost() = default;
};

// Concrete Component

class BasicServiceCost : public ServiceCost
{
private:
    string serviceName;

public:
    BasicServiceCost(string name)
        : serviceName(name) {}

    double getCost() const override
    {
        return 1000;
    }

    string getDescription() const override
    {
        return "Basic " + serviceName;
    }
};


// Base Decorator
class ServiceCostDecorator : public ServiceCost
{
protected:
    ServiceCost* cost;

public:
    ServiceCostDecorator(ServiceCost* c)
        : cost(c) {}

    double getCost() const override
    {
        return cost->getCost();
    }

    string getDescription() const override
    {
        return cost->getDescription();
    }
};

// Concrete Decorator 1
class EmergencyService : public ServiceCostDecorator
{
public:
    EmergencyService(ServiceCost* c)
        : ServiceCostDecorator(c) {}

    double getCost() const override
    {
        return 300 + ServiceCostDecorator::getCost();
    }

    string getDescription() const override
    {
        return ServiceCostDecorator::getDescription()
               + " + Emergency Service";
    }
};

// Concrete Decorator 2
class AdditionalParts : public ServiceCostDecorator
{
public:
    AdditionalParts(ServiceCost* c)
        : ServiceCostDecorator(c) {}

    double getCost() const override
    {
        return 500 + ServiceCostDecorator::getCost();
    }

    string getDescription() const override
    {
        return ServiceCostDecorator::getDescription()
               + " + Additional Parts";
    }
};

// Concrete Decorator 3
class ExtendedWarranty : public ServiceCostDecorator
{
public:
    ExtendedWarranty(ServiceCost* c)
        : ServiceCostDecorator(c) {}

    double getCost() const override
    {
        return 200 + ServiceCostDecorator::getCost();
    }

    string getDescription() const override
    {
        return ServiceCostDecorator::getDescription()
               + " + Extended Warranty";
    }
};

#endif
