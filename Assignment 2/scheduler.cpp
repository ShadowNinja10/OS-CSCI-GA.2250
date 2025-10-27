#include <iostream>
#include <fstream>
#include <list>
#include <queue>
#include <string>
#include <sstream>
#include <vector>
#include <iomanip>
#include <set>


using namespace std;

enum ProcessState { CREATED, READY, RUNNING, BLOCKED, TERMINATED };

bool verbose = false, trace_events = false, show_eventQ = false, show_preemptions = false;

enum EventType { TRANS_TO_READY, TRANS_TO_PREEMPT, TRANS_TO_RUN, TRANS_TO_BLOCK, TRANS_TO_TERMINATE };




class Process;
class Event;
class Scheduler;


int CURRENT_TIME = 0;
vector<int> randvals; 
int ofs = 0; 


int myrandom(int burst) {
    int value = 1 + (randvals[ofs] % burst);
    ofs = (ofs + 1) % randvals.size();
    return value;
}

void load_random_values(const string& filename) {
    ifstream infile(filename);
    if (!infile) {
        cerr << "Error: Cannot open random numbers file " << filename << endl;
        exit(1);
    }

    int count;
    infile >> count;
    randvals.resize(count);
    for (int i = 0; i < count; ++i) {
        infile >> randvals[i];
    }
}


class Process {
public:
    int pid;
    int arrivalTime;
    int totalCPUTime;
    int cpuBurst;
    int ioBurst;
    int remainingTime;
    int static_priority;
    int dynamic_priority;
    ProcessState state;
    int state_ts;
    int arrivalOrder;

    int cpuBurstRemaining = 0;
    int finishTime = 0;
    int turnaroundTime = 0;
    int ioTime = 0;
    int cpuWaitingTime = 0;

    Process(int id, int at, int tc, int cb, int io, int maxprio, ProcessState state, int state_ts)
        : pid(id), arrivalTime(at), totalCPUTime(tc), cpuBurst(cb), ioBurst(io), state(state), state_ts(state_ts) {
        remainingTime = totalCPUTime;
        static_priority = myrandom(maxprio);
        dynamic_priority = static_priority - 1;
    }

    void print() const {
        cout << setw(4) << setfill('0') << pid << ": "
             << setw(4) << arrivalTime << " "
             << setw(4) << totalCPUTime << " "
             << setw(4) << cpuBurst << " "
             << setw(4) << ioBurst << " "
             << setw(2) << static_priority << " | "
             << setw(4) << finishTime << " "
             << setw(4) << turnaroundTime << " "
             << setw(4) << ioTime << " "
             << setw(4) << cpuWaitingTime << endl;
    }
};
Process* CURRENT_RUNNING_PROCESS = nullptr;

class Event {
public:
    int timestamp;
    EventType type;
    Process* process;

    Event(int ts, EventType et, Process* proc) : timestamp(ts), type(et), process(proc) {}
};


list<Event*> eventQueue;

class Scheduler {
protected:
    int quantum;
public:
    Scheduler(int q = 10000) : quantum(q) {}
    virtual void add_process(Process* process) = 0;
    virtual Process* get_next_process() = 0;
    virtual bool test_preempt(Process* activated_process) = 0;
    int get_quantum() const { return quantum; }

    virtual ~Scheduler() {}
};

class FIFO_Scheduler : public Scheduler {
private:
    queue<Process*> readyQueue;

public:
    FIFO_Scheduler() : Scheduler(10000) {}
    void add_process(Process* process) override {
        readyQueue.push(process);
    }

    Process* get_next_process() override {
        if (readyQueue.empty()) return nullptr;
        Process* next = readyQueue.front();
        readyQueue.pop();
        return next;
    }

    bool test_preempt(Process* ) override {
        return false;
    }
};


class LCFS_Scheduler : public Scheduler {
private:
    vector<Process*> readyStack; 

public:
    LCFS_Scheduler() : Scheduler(10000) {}
    void add_process(Process* process) override {
        readyStack.push_back(process);
    }

    Process* get_next_process() override {
        if (readyStack.empty()) return nullptr;
        Process* next = readyStack.back();
        readyStack.pop_back();
        return next;
    }

    bool test_preempt(Process*) override {
        return false;
    }
};

#include <set>

struct SRTF_Comparator {
    bool operator()(Process* a, Process* b) const {
        if (a->remainingTime != b->remainingTime) {
            return a->remainingTime < b->remainingTime;
        }
        return a->arrivalOrder < b->arrivalOrder; 
    }
};

class SRTF_Scheduler : public Scheduler {
private:
    set<Process*, SRTF_Comparator> readyQueue;
    int arrivalCounter = 0;

public:
    SRTF_Scheduler() : Scheduler(10000) {}
    void add_process(Process* process) override {
        process->arrivalOrder = arrivalCounter++;
        readyQueue.insert(process);
    }

    Process* get_next_process() override {
        if (readyQueue.empty()) return nullptr;
        Process* next = *readyQueue.begin();
        readyQueue.erase(readyQueue.begin());
        return next;
    }

    bool test_preempt(Process* activated_process) override {
        return false;
    }
};

class RR_Scheduler : public Scheduler {
private:
    queue<Process*> readyQueue;
public:
    RR_Scheduler(int q) : Scheduler(q) {}
    void add_process(Process* process) override {
        readyQueue.push(process);
    }
    Process* get_next_process() override {
        if (readyQueue.empty()) return nullptr;
        Process* next = readyQueue.front();
        readyQueue.pop();
        return next;
    }
    bool test_preempt(Process*) override {
        return false;
    }
};

class PRIO_Scheduler : public Scheduler {
private:
    int maxprio;
    vector<queue<Process*>>* activeQ;
    vector<queue<Process*>>* expiredQ;

public:

    PRIO_Scheduler(int q, int maxp) : Scheduler(q), maxprio(maxp) {
        activeQ = new vector<queue<Process*>>(maxprio);
        expiredQ = new vector<queue<Process*>>(maxprio);
    }

    ~PRIO_Scheduler() {
        delete activeQ;
        delete expiredQ;
    }

    void add_process(Process* process) override {
        if (process->dynamic_priority < 0) {
            process->dynamic_priority = process->static_priority - 1;
            (*expiredQ)[process->dynamic_priority].push(process);
        } else {
            (*activeQ)[process->dynamic_priority].push(process);
        }
    }

    Process* get_next_process() override {
        for (int prio = maxprio - 1; prio >= 0; prio--) {
            if (!(*activeQ)[prio].empty()) {
                Process* proc = (*activeQ)[prio].front();
                (*activeQ)[prio].pop();
                return proc;
            }
        }
        swap(activeQ, expiredQ);
        for (int prio = maxprio - 1; prio >= 0; prio--) {
            if (!(*activeQ)[prio].empty()) {
                Process* proc = (*activeQ)[prio].front();
                (*activeQ)[prio].pop();
                return proc;
            }
        }
        return nullptr;
    }

    bool test_preempt(Process* ) override {
        return false;
    }
};


class PREPRIO_Scheduler : public PRIO_Scheduler {
public:
    PREPRIO_Scheduler(int q, int maxp) : PRIO_Scheduler(q, maxp) {}

    bool test_preempt(Process* activated_process) override {
        if (CURRENT_RUNNING_PROCESS != nullptr) {
            if (activated_process->dynamic_priority > CURRENT_RUNNING_PROCESS->dynamic_priority) {
                bool has_future_event = false;
                for (Event* evt : eventQueue) {
                    if (evt->process == CURRENT_RUNNING_PROCESS && evt->timestamp == CURRENT_TIME) {
                        has_future_event = true;
                        break;
                    }
                }
                if (!has_future_event) {
                    return true;
                }
            }
        }
        return false;
    }
};




void add_event(int timestamp, EventType type, Process* process) {
    if (process == nullptr) {
        cerr << "Error: Trying to add event with null process!" << endl;
        return;
    }
    Event* newEvent = new Event(timestamp, type, process);

    auto it = eventQueue.begin();
    while (it != eventQueue.end() && (*it)->timestamp <= timestamp) {
        ++it;
    }
    eventQueue.insert(it, newEvent);
}


Event* get_event() {
    if (eventQueue.empty()) {
        return nullptr;
    }
    Event* evt = eventQueue.front();
    eventQueue.pop_front();
    return evt;
}

int get_next_event_time() {
    if (eventQueue.empty()) {
        return -1;
    }
    return eventQueue.front()->timestamp;
}


bool CALL_SCHEDULER = false;

void Simulation(Scheduler* scheduler,int& cpuActiveTime, int& ioActiveTime) {
    Event* evt;
    int cpuBurst = 0;
    int ioBurst = 0;
    int lastIoTime = -1;
    int ioActiveCount = 0;

    while ((evt = get_event()) != nullptr) {
        Process* proc = evt->process;
        CURRENT_TIME = evt->timestamp;

        int timeInPrevState = CURRENT_TIME - proc->state_ts;
        proc->state_ts = CURRENT_TIME;

        
        if (proc->state == READY) proc->cpuWaitingTime += timeInPrevState;
        if (proc->state == BLOCKED) proc->ioTime += timeInPrevState;

        
        if (proc->state == BLOCKED) {
            ioActiveCount--;
            if (ioActiveCount == 0 && lastIoTime != -1) {
                ioActiveTime += CURRENT_TIME - lastIoTime;
                lastIoTime = -1;  
            }
        }

        switch (evt->type) {

            case TRANS_TO_READY:{
                if (proc->state == BLOCKED) {
                    proc->dynamic_priority = proc->static_priority - 1;
                }

                if (verbose){
                    cout << setw(3) << CURRENT_TIME << " " 
                  << proc->pid << " " 
                  << setw(2) << timeInPrevState 
                  << ": " << (proc->state == CREATED ? "CREATED -> READY" : "BLOCK -> READY") << endl;
                }
                

                proc->state = READY;

                scheduler->add_process(proc);

                if (verbose){

                    if (CURRENT_RUNNING_PROCESS!=nullptr){
                        bool cond1 = false;
                        bool cond2 = true;
                        int time_till_next_evt;
                        if (CURRENT_RUNNING_PROCESS->dynamic_priority < proc->dynamic_priority){
                            cond1 = true;
                        }
                        for (Event* evt : eventQueue) {
                            if (evt->process == CURRENT_RUNNING_PROCESS){
                                time_till_next_evt = evt->timestamp;
                                if (evt->timestamp == CURRENT_TIME){
                                    cond2 = false;
                                    break;
                                }
                            }
                        }
                        time_till_next_evt -= CURRENT_TIME;
                        int Cond1 = cond1;
                        int Cond2 = cond2;
                        if (!(cond1 && cond2)){
                            cout<<"    --> PrioPreempt Cond1="<<Cond1<<" Cond2="<<Cond2<<" ("<<time_till_next_evt<<") --> NO"<<endl;
                        }
                        else{
                            cout<<"    --> PrioPreempt Cond1="<<Cond1<<" Cond2="<<Cond2<<" ("<<time_till_next_evt<<") --> YES"<<endl;
                        }
                        

                    }
                }

                if (scheduler->test_preempt(proc)) {

                    Event* future_event = nullptr;
                    int future_ts;
                    for (auto it = eventQueue.begin(); it != eventQueue.end(); ++it) {
                        Event* evt = *it;
                        if (evt->process == CURRENT_RUNNING_PROCESS && evt->timestamp > CURRENT_TIME) {
                            future_event = evt;
                            future_ts=evt->timestamp;
                            eventQueue.erase(it);
                            delete future_event;
                            break;
                        }
                    }
                    CURRENT_RUNNING_PROCESS->cpuBurstRemaining += future_ts - CURRENT_TIME;
                    CURRENT_RUNNING_PROCESS->remainingTime += future_ts - CURRENT_TIME;
                    cpuActiveTime -= future_ts - CURRENT_TIME;

                    add_event(CURRENT_TIME, TRANS_TO_PREEMPT, CURRENT_RUNNING_PROCESS);
                    CALL_SCHEDULER = true;
                    
                } else {
                    CALL_SCHEDULER = true;
                }
                break;

            }
            case TRANS_TO_PREEMPT:
                if (verbose){
                    cout << setw(3) << CURRENT_TIME << " " 
                << proc->pid << " " 
                << setw(2) << timeInPrevState 
                << ": RUNNG -> READY  cb=" << proc->cpuBurstRemaining 
                << " rem=" << proc->remainingTime 
                << " prio=" << proc->dynamic_priority << endl;
                }
                


                proc->dynamic_priority--;

                proc->state = READY;
                scheduler->add_process(proc);
                CURRENT_RUNNING_PROCESS = nullptr;
                CALL_SCHEDULER = true;
                break;

            case TRANS_TO_RUN:{
                
                

                proc->state = RUNNING;

                if (proc->cpuBurstRemaining == 0) {
                    proc->cpuBurstRemaining = min(myrandom(proc->cpuBurst), proc->remainingTime);
                }

                int time_slice = min(proc->cpuBurstRemaining, scheduler->get_quantum());

                if (verbose){
                    cout << setw(3) << CURRENT_TIME << " " 
                  << proc->pid << " " 
                  << setw(2) << timeInPrevState 
                  << ": READY -> RUNNG cb=" << proc->cpuBurstRemaining 
                  << " rem=" << proc->remainingTime 
                  << " prio=" << proc->dynamic_priority << endl;
                }
                

                int nextEventTime = CURRENT_TIME + time_slice;
                proc->cpuBurstRemaining -= time_slice;
                proc->remainingTime -= time_slice;
                cpuActiveTime += time_slice;
                
                
                if (proc->remainingTime == 0) {
                    add_event(nextEventTime, TRANS_TO_TERMINATE, proc);
                } else if (proc->cpuBurstRemaining == 0) {
                    add_event(nextEventTime, TRANS_TO_BLOCK, proc);
                } else {
                    add_event(nextEventTime, TRANS_TO_PREEMPT, proc);
                }
                break;
                
            }

            case TRANS_TO_BLOCK:
            
                proc->state = BLOCKED;
                ioBurst = myrandom(proc->ioBurst);
                if (verbose){
                    cout << setw(3) << CURRENT_TIME << " " 
                  << proc->pid << " " 
                  << setw(2) << timeInPrevState 
                  << ": RUNNG -> BLOCK ib=" << ioBurst 
                  << " rem=" << proc->remainingTime << endl;
                }
                

                add_event(CURRENT_TIME + ioBurst, TRANS_TO_READY, proc);

                if (ioActiveCount == 0) {
                    lastIoTime = CURRENT_TIME;
                }
                ioActiveCount++;

                CURRENT_RUNNING_PROCESS = nullptr;
                CALL_SCHEDULER = true;
                break;

            case TRANS_TO_TERMINATE:
                if (verbose){
                    cout << setw(3) << CURRENT_TIME << " " 
                  << proc->pid << " " 
                  << setw(2) << timeInPrevState 
                  << ": DONE" << endl;
                }
                

                proc->state = TERMINATED;
                proc->finishTime = CURRENT_TIME;
                proc->turnaroundTime = proc->finishTime - proc->arrivalTime;
                CURRENT_RUNNING_PROCESS = nullptr;
                CALL_SCHEDULER = true;
                break;
        }

        if (CALL_SCHEDULER) {
            if (get_next_event_time() == CURRENT_TIME) {
                continue;
            }
            CALL_SCHEDULER = false;

            if (CURRENT_RUNNING_PROCESS == nullptr) {
                CURRENT_RUNNING_PROCESS = scheduler->get_next_process();
                if (CURRENT_RUNNING_PROCESS != nullptr) {
                    add_event(CURRENT_TIME, TRANS_TO_RUN, CURRENT_RUNNING_PROCESS);
                }
            }
        }

        delete evt;
        evt = nullptr;
    }
    if (ioActiveCount > 0 && lastIoTime != -1) {
        ioActiveTime += CURRENT_TIME - lastIoTime;
    }
}



void print_results(const vector<Process*>& processes, int finishTime, int cpuActiveTime, int ioActiveTime, const string& schedulerName) {
    cout << schedulerName << endl;

    int totalTurnaroundTime = 0;
    int totalCpuWaitingTime = 0;
    int numProcesses = processes.size();

    for (const Process* p : processes) {
        totalTurnaroundTime += p->turnaroundTime;
        totalCpuWaitingTime += p->cpuWaitingTime;

        cout << setw(4) << setfill('0') << p->pid << ": ";
        cout << setw(4) << setfill(' ') << p->arrivalTime << " "; 
        cout << setw(4) << p->totalCPUTime << " "; 
        cout << setw(4) << p->cpuBurst << " ";      
        cout << setw(4) << p->ioBurst << "";       
        cout << setw(2) << p->static_priority << " | "; 
        cout << setw(5) << p->finishTime << " ";   
        cout << setw(5) << p->turnaroundTime << " "; 
        cout << setw(5) << p->ioTime << " ";        
        cout << setw(5) << p->cpuWaitingTime << endl; 
    }

    double cpuUtilization = (cpuActiveTime * 100.0) / finishTime;
    double ioUtilization = (ioActiveTime * 100.0) / finishTime;
    double avgTurnaroundTime = totalTurnaroundTime / static_cast<double>(numProcesses);
    double avgCpuWaitingTime = totalCpuWaitingTime / static_cast<double>(numProcesses);
    double throughput = numProcesses / (finishTime / 100.0);

    ostringstream oss;
    oss << "SUM: " << finishTime << " "; 
    oss << fixed << setprecision(2) << cpuUtilization << " ";
    oss << fixed << setprecision(2) << ioUtilization << " ";
    oss << fixed << setprecision(2) << avgTurnaroundTime << " ";
    oss << fixed << setprecision(2) << avgCpuWaitingTime << " ";
    oss << fixed << setprecision(3) << throughput;

    cout << oss.str() << endl;
}



#include <unistd.h>
#include <cstring>

int main(int argc, char* argv[]) {
    int option;

    string schedulerName = "";
    string sched_spec = "";
    string inputfile, randfile;
    int quantum = 0, maxprio = 4; 

    while ((option = getopt(argc, argv, "hvtpe:s:")) != -1) {
        switch (option) {
            case 'h':
                cout << "Usage: " << argv[0] << " [-h] [-v] [-t] [-e] [-p] [-s<schedspec>] inputfile randfile\n";
                return 0;
            case 'v':
                verbose = true;
                break;
            case 't':
                trace_events = true;
                break;
            case 'e':
                show_eventQ = true;
                break;
            case 'p':
                show_preemptions = true;
                break;
            case 's':
                sched_spec = optarg;
                break;
            default:
                cerr << "Unknown option: " << option << endl;
                return 1;
        }
    }

    if (optind + 2 > argc) {
        cerr << "Error: Missing inputfile or randfile.\n";
        return 1;
    }
    
    inputfile = argv[optind];
    randfile = argv[optind + 1];


    if (sched_spec[0] == 'R') {
        sscanf(sched_spec.c_str() + 1, "%d", &quantum);
        schedulerName = "RR " + to_string(quantum);
    } else if (sched_spec[0] == 'P') {
        sscanf(sched_spec.c_str() + 1, "%d:%d", &quantum, &maxprio);
        schedulerName = "PRIO " + to_string(quantum);
    } else if (sched_spec[0] == 'E') {
        sscanf(sched_spec.c_str() + 1, "%d:%d", &quantum, &maxprio);
        schedulerName = "PREPRIO " + to_string(quantum);
    } else if (sched_spec[0] == 'F') {
        schedulerName = "FCFS";
    } else if (sched_spec[0] == 'L') {
        schedulerName = "LCFS";
    } else if (sched_spec[0] == 'S') {
        schedulerName = "SRTF";
    }

    Scheduler* scheduler = nullptr;
    switch (sched_spec[0]) {
        case 'F':
            scheduler = new FIFO_Scheduler();
            break;
        case 'L':
            scheduler = new LCFS_Scheduler();
            break;
        case 'S':
            scheduler = new SRTF_Scheduler();
            break;
        case 'R':
            scheduler = new RR_Scheduler(quantum);
            break;
        case 'P':
            scheduler = new PRIO_Scheduler(quantum, maxprio);
            break;
        case 'E':
            scheduler = new PREPRIO_Scheduler(quantum, maxprio);
            break;
        default:
            cerr << "Unknown scheduler specification: " << sched_spec << endl;
            return 1;
    }

    load_random_values(randfile);
    vector<Process*> processes;

    ifstream infile(inputfile);
    string line;
    int pid = 0;
    while (getline(infile, line)) {
        istringstream iss(line);
        int arrivalTime, totalCPUTime, cpuBurst, ioBurst;
        ProcessState state = CREATED;
        if (iss >> arrivalTime >> totalCPUTime >> cpuBurst >> ioBurst) {
            Process* process = new Process(pid++, arrivalTime, totalCPUTime, cpuBurst, ioBurst, maxprio, state, arrivalTime);
            processes.push_back(process);
            add_event(arrivalTime, TRANS_TO_READY, process);
        }
    }

    int cpuActiveTime = 0, ioActiveTime = 0;
    Simulation(scheduler, cpuActiveTime, ioActiveTime);

    int finishTime = CURRENT_TIME;
    print_results(processes, finishTime, cpuActiveTime, ioActiveTime, schedulerName);

    for (Process* process : processes) delete process;
    for (Event* event : eventQueue) delete event;
    delete scheduler;

    return 0;
}
