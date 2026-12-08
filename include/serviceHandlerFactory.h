
#ifndef SERVICEHANDLERFACTORY_H
#define SERVICEHANDLERFACTORY_H

#include "serviceHandler.h"


class ServiceHandlerFactory
{
public:
    virtual ServiceHandler* createHandler() = 0;

    virtual ~ServiceHandlerFactory() = default;
};


class ACRepairFactory : public ServiceHandlerFactory
{
public:
    ServiceHandler* createHandler() override
    {
        return new ACRepairHandler();
    }
};


class ElectricalFactory : public ServiceHandlerFactory
{
public:
    ServiceHandler* createHandler() override
    {
        return new ElectricalHandler();
    }
};


class PlumbingFactory : public ServiceHandlerFactory
{
public:
    ServiceHandler* createHandler() override
    {
        return new PlumbingHandler();
    }
};

#endif
