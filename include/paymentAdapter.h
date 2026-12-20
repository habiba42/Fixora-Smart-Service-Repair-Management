
#ifndef PAYMENTADAPTER_H
#define PAYMENTADAPTER_H

#include <iostream>
#include <string>
using namespace std;


class PaymentProcessor
{
public:
    virtual void pay(double amount) = 0;

    virtual ~PaymentProcessor() = default;
};


class BKash
{
public:
    void makePayment(double amount)
    {
        cout << "Payment through bKash: Tk. "
             << amount << endl;
    }
};


class Nagad
{
public:
    void sendMoney(double amount)
    {
        cout << "Payment through Nagad: Tk. "
             << amount << endl;
    }
};


class SSLCommerz
{
public:
    void processTransaction(double amount)
    {
        cout << "Payment through SSLCommerz: Tk. "
             << amount << endl;
    }
};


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
