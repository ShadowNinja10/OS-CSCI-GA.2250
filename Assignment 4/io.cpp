#include <iostream>
#include <queue>
#include <vector>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cmath>
#include <climits>
#include <string>
#include <memory> 

#include <deque>

using namespace std;


struct IORequest {
    int id;             // Unique identifier for the request
    int arrival_time;   // Time when the request arrives
    int track_number;   // Disk track number to access
    int start_time;     // Time when processing starts
    int end_time;       // Time when processing ends

    IORequest(int request_id, int at, int tn) 
        : id(request_id), arrival_time(at), track_number(tn), start_time(-1), end_time(-1) {}
};

class IO_sched {
public:
    virtual void Add_Request(IORequest* request) = 0;
    virtual IORequest* GetNextReq(int current_time, int current_track) = 0;
    virtual bool Pending_Request() = 0;
    virtual ~IO_sched() {}
};


class FIFO : public IO_sched {
private:
    queue<IORequest*> io_queue;

public:



    bool Pending_Request() override {
        return (io_queue.size()!=0);
    }



    IORequest* GetNextReq(int current_time, int current_track) override {
        IORequest* next_final = nullptr;

        int io_queue_len = io_queue.size();


        if (io_queue_len == 0) {
            next_final = nullptr;
        }
        else{
            IORequest* next_request = io_queue.front();
            io_queue.pop();
            next_final = next_request;
        }

        return next_final;
        
    }


        
    void Add_Request(IORequest* request) override {
        io_queue.push(request);
    }


    
};


class SSTF : public IO_sched {
private:
    vector<IORequest*> io_requests;

public:


    bool Pending_Request() override {
        return (io_requests.size()!=0);
    }



    IORequest* GetNextReq(int current_time, int current_track) override {
        IORequest* next_final = nullptr;

        int io_queue_len = io_requests.size();


        if (io_queue_len == 0) {
            next_final = nullptr;
        }

        else{

            size_t min_index = 0;
            int min_seek_time = INT_MAX;
            size_t i = 0;

            while (i < io_requests.size()) {
                int seek_time = abs(io_requests[i]->track_number - current_track);
                if (seek_time < min_seek_time) {
                    min_seek_time = seek_time;
                    min_index = i;
                    next_final = io_requests[min_index];
                }
                ++i;
            }
            auto it = io_requests.begin() + min_index;
            io_requests.erase(it);

        }

        return next_final;
    }

        
    void Add_Request(IORequest* request) override {
        io_requests.push_back(request);
    }

};


// LOOK Scheduler Class
class LOOK : public IO_sched {
private:
    vector<IORequest*> io_requests;
    bool direction; 

    void sortRequests() {
        if (!direction) {
            sort(io_requests.begin(), io_requests.end(),
                 [](IORequest* a, IORequest* b) {
                     if (!(a->track_number == b->track_number)) {
                        return a->track_number < b->track_number;
                        
                     }
                     else{
                        return a->arrival_time > b->arrival_time;
                     }
                     
                 });
            
        } else {
            sort(io_requests.begin(), io_requests.end(),
                 [](IORequest* a, IORequest* b) {
                     if (!(a->track_number == b->track_number)) {
                        return a->track_number < b->track_number;
                     }
                     else{
                        return a->arrival_time < b->arrival_time;
                     }
                     
                 });
        }
    }

    IORequest* findNextRequest(int current_track) {
        IORequest* next_request = nullptr;
        size_t i = 0;

        if (direction) { 
            while (i < io_requests.size()) {
                if (io_requests[i]->track_number >= current_track) {
                    next_request = io_requests[i];
                    break;
                }
                ++i;
            }
        } else { 
            i = io_requests.size();
            while (i > 0) {
                --i;
                if (io_requests[i]->track_number <= current_track) {
                    next_request = io_requests[i];
                    break;
                }
            }
        }

        return next_request;
    }


    void removeRequest(IORequest* request) {
        auto it = remove(io_requests.begin(), io_requests.end(), request);
        io_requests.erase(it, io_requests.end());
    }

public:

    LOOK() : direction(true) {}

    void Add_Request(IORequest* request) override {
        io_requests.push_back(request);
    }

    IORequest* GetNextReq(int current_time, int current_track) override {
        IORequest* next_final = nullptr;

        if (io_requests.empty()) {
            return nullptr;
        }
        sortRequests();

        next_final = findNextRequest(current_track);


        if (!next_final) {
            direction = !direction;
            next_final = GetNextReq(current_time, current_track);
        } else {
            removeRequest(next_final);
        }

        return next_final;
    }


    bool Pending_Request() override {
        return !io_requests.empty();
    }
};

class CLOOK : public IO_sched {
private:
    vector<IORequest*> io_requests; // Pending IO requests


    void sortRequests() {
        for (size_t i = 0; i < io_requests.size() - 1; ++i) {
            for (size_t j = i + 1; j < io_requests.size(); ++j) {
                if (io_requests[j]->track_number < io_requests[i]->track_number ||
                    (io_requests[j]->track_number == io_requests[i]->track_number &&
                     io_requests[j]->arrival_time < io_requests[i]->arrival_time)) {
                    swap(io_requests[i], io_requests[j]);
                }
            }
        }
    }


    IORequest* findNextRequest(int current_track) {
        IORequest* next_request = nullptr;
        size_t i = 0;


        while (i < io_requests.size()) {
            if (io_requests[i]->track_number >= current_track) {
                next_request = io_requests[i];
                break;
            }
            ++i;
        }

        if (!next_request && !io_requests.empty()) {
            next_request = io_requests[0];
        }

        return next_request;
    }

    void removeRequest(IORequest* request) {
        for (size_t i = 0; i < io_requests.size(); ++i) {
            if (io_requests[i] == request) {
                io_requests.erase(io_requests.begin() + i);
                break;
            }
        }
    }

public:

    void Add_Request(IORequest* request) override {
        io_requests.push_back(request);
    }

    IORequest* GetNextReq(int current_time, int current_track) override {
        IORequest* next_final = nullptr;

        if (io_requests.empty()) {
            return nullptr;
        }

        sortRequests();

        next_final = findNextRequest(current_track);

        if (next_final != nullptr) {
            removeRequest(next_final);
        }

        return next_final;
    }

    bool Pending_Request() override {
        int io_requests_len = io_requests.size();
        
        return (io_requests_len!=0);
    }
};


class FLOOK : public IO_sched {
private:
    deque<IORequest*> active_queue;
    deque<IORequest*> add_queue;     
    bool direction;                 

public:

    FLOOK() : direction(true) {} 

    bool Pending_Request() override {
        int active_queue_len = active_queue.size();
        int add_queue_len = add_queue.size();

        return ((active_queue_len!=0) ||(add_queue_len!=0));
    }



    IORequest* GetNextReq(int current_time, int current_track) override {

        int active_queue_len = active_queue.size();
        if (active_queue_len != 0){
            // continue;
                if (!direction){
                sort(active_queue.begin(), active_queue.end(),
                    [](IORequest* a, IORequest* b) {
                        if (a->track_number != b->track_number) {
                            return a->track_number < b->track_number;
                            
                        }
                        else{
                            return a->arrival_time > b->arrival_time;
                        }
                        
                    });
                
            }
            else{
                                
                sort(active_queue.begin(), active_queue.end(),
                    [](IORequest* a, IORequest* b) {
                        if (a->track_number != b->track_number) {
                            return a->track_number < b->track_number;
                        }
                        else{
                        
                        return a->arrival_time < b->arrival_time;
                        }
                    });
            }
            

            IORequest* next_request = nullptr;

            if (!direction) {

                for (auto it = active_queue.rbegin(); it != active_queue.rend(); ++it) {
                    if ((*it)->track_number <= current_track) {
                        next_request = *it;
                        break;
                    }
                }

                
            } else { 

                for (auto* req : active_queue) {
                    if (req->track_number >= current_track) {
                        next_request = req;
                        break;
                    }
                }
            }


            if (!next_request) {
                direction = !direction;
                return GetNextReq(current_time, current_track);
            }


            auto it = remove(active_queue.begin(), active_queue.end(), next_request);
            active_queue.erase(it, active_queue.end());


            return next_request;
        }

        else {
            
            if (add_queue.empty()) return nullptr;
            active_queue.swap(add_queue);
            direction = true; 
        
        if (!direction){

            sort(active_queue.begin(), active_queue.end(),
                 [](IORequest* a, IORequest* b) {
                     if (a->track_number != b->track_number) {
                        return a->track_number < b->track_number;
                         
                     }
                     else{
                        return a->arrival_time > b->arrival_time;
                     }
                     
                 });
        }
        else{
            sort(active_queue.begin(), active_queue.end(),
                 [](IORequest* a, IORequest* b) {
                     if (a->track_number != b->track_number) {
                        return a->track_number < b->track_number;
                         
                     }
                     else{
                        return a->arrival_time < b->arrival_time;
                     }
                     
                 });
        }
        


        IORequest* next_request = nullptr;

        if (direction) { 
            for (auto* req : active_queue) {
                if (current_track <= req->track_number) {
                    next_request = req;
                    break;
                }
            }
        } else { 
            for (auto it = active_queue.rbegin(); it != active_queue.rend(); ++it) {
                if ( current_track > (*it)->track_number) {
                    next_request = *it;
                    break;
                }
            }
        }

        if (!next_request) {
            direction = !direction;
            return GetNextReq(current_time, current_track);
        }


        auto it = remove(active_queue.begin(), active_queue.end(), next_request);
        active_queue.erase(it, active_queue.end());


        return next_request;}
    }




    void Add_Request(IORequest* request) override {
        add_queue.push_back(request);
    }
};


struct Statistics {
    int total_time = 0;
    int total_movement = 0;
    double total_wait_time = 0;
    double total_turnaround_time = 0;
    int max_wait_time = 0;
    int busy_time = 0;
    double io_utilization = 0.0;
    double avg_turnaround = 0.0;
    double avg_wait_time = 0.0;
};

bool parseCommandLineArguments(int argc, char* argv[], string& sched_algo, string& input_file) {
    if (argc < 2 || argc > 3) {
        cerr << "Usage: " << argv[0] << " [-s<schedalgo>] <inputfile>" << endl;
        return false;
    }

    sched_algo = "N"; 
    if (argc == 3) {
        string arg = argv[1];
        if (arg.rfind("-s", 0) == 0 && arg.size() > 2) {
            sched_algo = arg.substr(2);
        } else {
            cerr << "Argument Invalid " << arg << endl;
            return false;
        }
        input_file = argv[2];
    } else {
        input_file = argv[1];
    }
    return true;
}

bool readInputFile(const string& input_file, vector<IORequest>& requests) {
    ifstream infile(input_file);
    if (!infile) {
        cerr << "Error: Unable to open file " << input_file << endl;
        return false;
    }

    string line;
    int id_counter = 0;
    while (getline(infile, line)) {
        if (line.empty() || line[0] == '#') continue;
        stringstream ss(line);
        int arrival, track;
        ss >> arrival >> track;
        if (ss.fail()) {
            cerr << "Error: Invalid line format: " << line << endl;
            continue;
        }
        requests.emplace_back(id_counter++, arrival, track);
    }
    return true;
}
unique_ptr<IO_sched> createScheduler(const string& sched_algo) {
    if (sched_algo == "N") {
        return make_unique<FIFO>();
    } else if (sched_algo == "S") {
        return make_unique<SSTF>();
    } else if (sched_algo == "L") {
        return make_unique<LOOK>();
    } else if (sched_algo == "C") {
        return make_unique<CLOOK>();
    } else if (sched_algo == "F") {
        return make_unique<FLOOK>();
    } else {
        cerr << "Error: Unknown scheduler algorithm " << sched_algo << endl;
        return nullptr;
    }
}

void addArrivingRequests(IO_sched* scheduler, const std::vector<IORequest>& requests, int current_time, size_t& index) {
    while (index < requests.size() && requests[index].arrival_time == current_time) {
        scheduler->Add_Request(const_cast<IORequest*>(&requests[index]));
        ++index;
    }
}

bool checkAndCompleteActiveRequest(IORequest*& active_request, Statistics& stats, int& current_track, int current_time) {
    if (active_request && active_request->end_time == current_time) {

        stats.total_turnaround_time += (active_request->end_time - active_request->arrival_time);
        stats.total_wait_time += (active_request->start_time - active_request->arrival_time);
        stats.max_wait_time = std::max(stats.max_wait_time, active_request->start_time - active_request->arrival_time);


        current_track = active_request->track_number;
        active_request = nullptr;
        return true; 
    }
    return false; 
}


bool startNewIOOperation(IO_sched* scheduler, IORequest*& active_request, Statistics& stats, int& current_track, int current_time) {
    if (!active_request && scheduler->Pending_Request()) {
        active_request = scheduler->GetNextReq(current_time, current_track);
        if (active_request) {
            active_request->start_time = current_time;
            active_request->end_time = current_time + std::abs(active_request->track_number - current_track);

            // Update statistics
            stats.busy_time += (active_request->end_time - active_request->start_time);
            stats.total_movement += std::abs(active_request->track_number - current_track);

            // Handle immediate completion where start_time == end_time
            if (active_request->start_time == active_request->end_time) {
                stats.total_turnaround_time += (active_request->end_time - active_request->arrival_time);
                stats.total_wait_time += (active_request->start_time - active_request->arrival_time);
                stats.max_wait_time = std::max(stats.max_wait_time, active_request->start_time - active_request->arrival_time);

                current_track = active_request->track_number;
                active_request = nullptr;
                return true; 
            }
            return false;
        }
    }
    return false; 
}

void computeFinalStatistics(Statistics& stats, int current_time, size_t total_requests) {
    stats.total_time = current_time;
    // Avoid division by zero
    stats.io_utilization = (stats.total_time > 0) ? static_cast<double>(stats.busy_time) / stats.total_time : 0.0;
    stats.avg_turnaround = (total_requests > 0) ? static_cast<double>(stats.total_turnaround_time) / total_requests : 0.0;
    stats.avg_wait_time = (total_requests > 0) ? static_cast<double>(stats.total_wait_time) / total_requests : 0.0;
}

void runSimulation(IO_sched* scheduler, const std::vector<IORequest>& requests, Statistics& stats) {
    IORequest* active_request = nullptr;
    int current_time = 0;
    int current_track = 0;
    size_t index = 0; 
    size_t total_requests = requests.size();

    while (true) {

        addArrivingRequests(scheduler, requests, current_time, index);

        checkAndCompleteActiveRequest(active_request, stats, current_track, current_time);

        bool immediate_completion = startNewIOOperation(scheduler, active_request, stats, current_track, current_time);

        if (immediate_completion) {

            continue;
        }

        if (!active_request && !scheduler->Pending_Request() && index == total_requests) {
            break;
        }

        current_time++;
    }

    computeFinalStatistics(stats, current_time, total_requests);
}


void printResults(const vector<IORequest>& requests, const Statistics& stats) {

    for (const auto& req : requests) {
        printf("%5d: %5d %5d %5d\n", req.id, req.arrival_time, req.start_time, req.end_time);
    }


    printf("SUM: %d %d %.4lf %.2lf %.2lf %d\n",
           stats.total_time,
           stats.total_movement,
           stats.io_utilization,
           stats.avg_turnaround,
           stats.avg_wait_time,
           stats.max_wait_time);
}

int main(int argc, char* argv[]) {
    string sched_algo;
    string input_file;


    if (!parseCommandLineArguments(argc, argv, sched_algo, input_file)) {
        return 1;
    }


    vector<IORequest> requests;
    if (!readInputFile(input_file, requests)) {
        return 1;
    }

    unique_ptr<IO_sched> scheduler = createScheduler(sched_algo);
    if (!scheduler) {
        return 1;
    }

    Statistics stats;

    runSimulation(scheduler.get(), requests, stats);

    printResults(requests, stats);

    return 0;
}
