// Design and implement a small HTTP service to manage background jobs.
 
// The service should allow clients to submit jobs that need to be processed asynchronously. Jobs can have different priorities, and the system should decide how to handle them based on their priority.
 
// HIGH: Process the job immediately using a mock worker.
 
// MEDIUM: Record the job for later processing.
 
// LOW: Record the job for later processing.
 
// The system should maintain the state of submitted jobs so that their progress and outcomes can be tracked.

//1.user should be able to submit jobs with priority , 
//2.user should be able to check state of a job 
//3.system should be able to execute jobs (first synchrdous -> then asynchronus) 

#include<bits/stdc++.h>
using namespace std;

enum class Jobstate
{
    Scheduled,
    Running,
    Completed,
    Failed,
    Invalid
};

enum class JobPriority
{
    HIGH,
    MEDIUM,
    LOW
};

class Job
{
    public:
    int id;
    string name;
    JobPriority priority;
    Jobstate state;
    Job(int id, string name, JobPriority priority): id(id), name(name), priority(priority)
    {
        state=Jobstate::Scheduled;
    }
    bool execute()
    {
        state=Jobstate::Running;
        cout<<name<<endl;
        return true;
    }
    Jobstate getState()
    {
        return state;
    }
    void markCompleted()
    {
        state=Jobstate::Completed;
    }
    void markFailed()
    {
        state=Jobstate::Failed;
    }
    
};

struct Compare
{
    bool operator() (const Job* a, const Job* b)
    {
        if(a->priority==b->priority)
        {
            return a->id>b->id;
        }
        return a->priority>b->priority;
    }
};

class JobExecutor
{
    public:
    int jobId=0;
    priority_queue<Job*, vector<Job*>, Compare> jobQueue;
    unordered_map<int, Job*>jobMap;
    vector<thread>workers;
    int totalWorkers=5;
    condition_variable cv;
    mutex mtx;
    JobExecutor()
    {
        for(int i=0;i<totalWorkers;++i)
        {
            workers.emplace_back(&JobExecutor::run, this);
        }
    }
    int submitJob(string name, JobPriority priority)
    {
        Job* job= new Job(jobId, name, priority);
        {
            unique_lock<mutex>lock(mtx);
            jobMap[jobId]=job;
            if(priority!=JobPriority::HIGH)
                jobQueue.push(job);
            cv.notify_all();
        }
        if(priority==JobPriority::HIGH)
        {
            job->execute();
            job->markCompleted();
            return jobId++;
        }
        return jobId++;
    }
    Jobstate getJobstatus(int jobId)
    {
        unique_lock<mutex>lock(mtx);
        if(jobMap.find(jobId)!=jobMap.end())
        {
            return jobMap[jobId]->getState();
        }
        return Jobstate::Invalid;
    }
    void run()
    {
        Job* job;
        while(true)
        {
            
           {
                unique_lock<mutex>lock(mtx); 
                while(jobQueue.size()==0)
                {
                    cv.wait(lock);
                }
                job=jobQueue.top();
                jobQueue.pop();
           }
           job->execute();
           job->markCompleted();
        }
    }
    ~JobExecutor()
    {
        for(auto &t: workers)
        {
            t.join();
        }
    }

};


int main()
{
    JobExecutor jobExecutor;
    int id1=jobExecutor.submitJob("job1", JobPriority::LOW);
    int id2=jobExecutor.submitJob("job2", JobPriority::HIGH);
    //cout<<(Jobstate::Completed==jobExecutor.getJobstatus(id2))<<endl;
    //cout<<(Jobstate::Completed==jobExecutor.getJobstatus(id1))<<endl;

    int id3=jobExecutor.submitJob("job3", JobPriority::MEDIUM);
    int id4=jobExecutor.submitJob("job4", JobPriority::HIGH);
    int id5=jobExecutor.submitJob("job5", JobPriority::MEDIUM);
}


//  A,C->B
