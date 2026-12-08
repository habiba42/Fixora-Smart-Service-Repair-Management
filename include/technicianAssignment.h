
#ifndef TECHNICIANASSIGNMENT_H
#define TECHNICIANASSIGNMENT_H

#include <iostream>
#include <vector>
#include <algorithm>
#include <string>

using namespace std;

// Technician Structure
struct Technician
{
    int technicianId;
    string name;
    double distance;
    double rating;
    int activeJobs;
};

// Strategy Interface
class TechnicianAssignmentStrategy
{
public:
    virtual Technician* assign(
        vector<Technician>& technicians
    ) = 0;

    virtual ~TechnicianAssignmentStrategy() = default;
};

// 1. Nearest Technician
class NearestTechnicianStrategy
    : public TechnicianAssignmentStrategy
{
public:
    Technician* assign(vector<Technician>& technicians) override
    {
        if (technicians.empty()) return nullptr;

        return &(*min_element(
            technicians.begin(),
            technicians.end(),
            [](const Technician& a, const Technician& b)
            {
                return a.distance < b.distance;
            }
        ));
    }
};

// 2. Highest Rated Technician
class HighestRatedStrategy
    : public TechnicianAssignmentStrategy
{
public:
    Technician* assign(vector<Technician>& technicians) override
    {
        if (technicians.empty()) return nullptr;

        return &(*max_element(
            technicians.begin(),
            technicians.end(),
            [](const Technician& a, const Technician& b)
            {
                return a.rating < b.rating;
            }
        ));
    }
};

// 3. Lowest Workload Technician
class LowestWorkloadStrategy
    : public TechnicianAssignmentStrategy
{
public:
    Technician* assign(vector<Technician>& technicians) override
    {
        if (technicians.empty()) return nullptr;

        return &(*min_element(
            technicians.begin(),
            technicians.end(),
            [](const Technician& a, const Technician& b)
            {
                return a.activeJobs < b.activeJobs;
            }
        ));
    }
};

// 4. Best Available Technician
class BestAvailableTechnicianStrategy
    : public TechnicianAssignmentStrategy
{
public:
    Technician* assign(vector<Technician>& technicians) override
    {
        if (technicians.empty()) return nullptr;

        return &(*min_element(
            technicians.begin(),
            technicians.end(),
            [](const Technician& a, const Technician& b)
            {
                if (a.activeJobs != b.activeJobs)
                    return a.activeJobs < b.activeJobs;

                if (a.distance != b.distance)
                    return a.distance < b.distance;

                return a.rating > b.rating;
            }
        ));
    }
};

// Context Class
class TechnicianAssignmentContext
{
private:
    TechnicianAssignmentStrategy* strategy;

public:
    TechnicianAssignmentContext()
    {
        strategy = nullptr;
    }

    void setStrategy(TechnicianAssignmentStrategy* s)
    {
        strategy = s;
    }

    Technician* assignTechnician(vector<Technician>& technicians)
    {
        if (strategy == nullptr)
            return nullptr;

        return strategy->assign(technicians);
    }
};

#endif
