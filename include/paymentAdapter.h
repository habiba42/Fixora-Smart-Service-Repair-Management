
#ifndef PAYMENTADAPTER_H
#define PAYMENTADAPTER_H

#include <iostream>
#include <string>
using namespace std;

// Target Interface
class PaymentProcessor
{
public:
    virtual void pay(double amount) = 0;

    virtual ~PaymentProcessor() = default;
};

// bKash Service
class BKash
{
public:
    void makePayment(double amount)
    {
        cout << "Payment through bKash: Tk. "
             << amount << endl;
    }
};

// Nagad Service
class Nagad
{
public:
    void sendMoney(double amount)
    {
        cout << "Payment through Nagad: Tk. "
             << amount << endl;
    }
};

// SSLCommerz Service
class SSLCommerz
{
public:
    void processTransaction(double amount)
    {
        cout << "Payment through SSLCommerz: Tk. "
             << amount << endl;
    }
};

// bKash Adapter
class BKashAdapter : public PaymentProcessor
{
private:
    BKash bkash;

public:
    void pay(double amount) override
    {
        bkash.makePayment(amount);
    }
};

// Nagad Adapter
class NagadAdapter : public PaymentProcessor
{
private:
    Nagad nagad;

public:
    void pay(double amount) override
    {
        nagad.sendMoney(amount);
    }
};

// SSLCommerz Adapter
class SSLCommerzAdapter : public PaymentProcessor
{
private:
    SSLCommerz ssl;

public:
    void pay(double amount) override
    {
        ssl.processTransaction(amount);
    }
};

#endif
