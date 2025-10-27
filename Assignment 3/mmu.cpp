#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <sstream>
#include <deque>
#include <bitset>
#include <getopt.h> 
#include <unistd.h>  
#include <climits>

using namespace std;

#define FILEMAPPED_BIT 0x1
#define WRITEPROTECT_BIT 0x2
#define MAX_VPAGES 64


bool O_option = false;
bool P_option = false;
bool F_option = false;
bool S_option = false;
bool x_option = false;
bool y_option = false;
bool f_option = false;
bool a_option = false;


const unsigned long COST_CONTEXT_SWITCH = 130;
const unsigned long COST_PROCESS_EXIT = 1230;
const unsigned long COST_READ_WRITE = 1;
const unsigned long COST_MAP = 350;
const unsigned long COST_UNMAP = 410;
const unsigned long COST_IN = 3200;
const unsigned long COST_OUT = 2750;
const unsigned long COST_FIN = 2350;
const unsigned long COST_FOUT = 2800;
const unsigned long COST_ZERO = 150;
const unsigned long COST_SEGV = 440;
const unsigned long COST_SEGPROT = 410;

int num_frames = 32;  // Default value
char algo_option = 'f';  // Default algorithm
string options = "";
string inputfile;
string randfile;


struct Statistics {
    unsigned long unmaps = 0;
    unsigned long maps = 0;
    unsigned long ins = 0;
    unsigned long outs = 0;
    unsigned long fins = 0;
    unsigned long fouts = 0;
    unsigned long zeros = 0;
    unsigned long segv = 0;
    unsigned long segprot = 0;
};

Statistics total_stats;
unsigned long long total_cost = 0;
unsigned long inst_count = 0;
unsigned long ctx_switches = 0;
unsigned long process_exits = 0;


struct PTE {
    unsigned int present        : 1;
    unsigned int referenced     : 1;
    unsigned int modified       : 1;
    unsigned int write_protect  : 1;
    unsigned int paged_out      : 1;
    unsigned int frame_number   : 7;
    unsigned int unused         : 20;
};


struct VMA {
    int start_vpage;
    int end_vpage;
    bool write_protected;
    bool file_mapped;
};


struct Process {
    int pid;
    vector<VMA> vmas;
    PTE page_table[MAX_VPAGES] = {};
    Statistics stats;
};


struct Instruction {
    char operation;
    int arg;
};


struct Frame {
    int frame_number;
    int pid;
    int vpage;        

    unsigned int age : 32;
    unsigned long time_of_last_use; 
};


vector<Process> processes;
vector<Instruction> instructions;

vector<Frame> frame_table;
deque<Frame*> free_frames;

class Pager {
public:
    virtual Frame* select_victim_frame(vector<Frame>& frame_table) = 0;
    virtual void reset_age(Frame* frame) {}
    virtual ~Pager() {} 
};

class FIFO_Pager : public Pager {
private:
    int hand; 
public:
    FIFO_Pager() : hand(0) {}

    Frame* select_victim_frame(vector<Frame>& frame_table) override {
        Frame* frame = &frame_table[hand];
        hand = (hand + 1) % frame_table.size();
        return frame;
    }

    void reset_age(Frame* frame) override {
    }
};

class Clock_Pager : public Pager {
private:
    int hand;
public:
    Clock_Pager() : hand(0) {}

    Frame* select_victim_frame(vector<Frame>& frame_table) override {
        while (true) {
            Frame* frame = &frame_table[hand];
            int pid = frame->pid;
            int vpage = frame->vpage;
            PTE& pte = processes[pid].page_table[vpage];

            if (pte.referenced == 0) {
                hand = (hand + 1) % frame_table.size();
                return frame;
            } else {
                pte.referenced = 0;
                hand = (hand + 1) % frame_table.size();
            }
        }
    }

    void reset_age(Frame* frame) override {
    }
};


class NRU_Pager : public Pager {
private:
    int hand;
    unsigned long last_reset;

public:
    NRU_Pager() : hand(0), last_reset(0) {}

    Frame* select_victim_frame(vector<Frame>& frame_table) override {
        bool need_to_reset = (inst_count - last_reset) >= 48;
        Frame* class_frames[4] = {nullptr, nullptr, nullptr, nullptr};
        int num_frames = frame_table.size();
        Frame* victim = nullptr;
        int lowest_class = 4;

        int curr_hand = hand;
        int scanned = 0;

        while (scanned < num_frames) {
            Frame& frame = frame_table[curr_hand];
            if (frame.pid != -1) { 
                Process& proc = processes[frame.pid];
                PTE& pte = proc.page_table[frame.vpage];
                int r = pte.referenced;
                int m = pte.modified;
                int class_index = (r << 1) | m;

                if (class_index < lowest_class && class_frames[class_index] == nullptr) {
                    class_frames[class_index] = &frame;
                    lowest_class = class_index;

                    if (class_index == 0 && !need_to_reset) {
                        victim = class_frames[0];
                        break;
                    }
                }

                if (need_to_reset) {
                    pte.referenced = false;
                }
            }

            curr_hand = (curr_hand + 1) % num_frames;
            scanned++;
        }

        if (!victim) {
            for (int cls = 0; cls < 4; ++cls) {
                if (class_frames[cls] != nullptr) {
                    victim = class_frames[cls];
                    break;
                }
            }
        }

        if (victim) {
            hand = (victim->frame_number + 1) % num_frames;
        }

        if (need_to_reset) {
            last_reset = inst_count;
        }

        return victim;
    }

    void reset_age(Frame* frame) override {
    }
};


class Aging_Pager : public Pager {
private:
    int hand;

public:
    Aging_Pager() : hand(0) {}

    Frame* select_victim_frame(vector<Frame>& frame_table) override {
        Frame* victim_frame = nullptr;
        unsigned int min_age = UINT_MAX;

        int frames_count = frame_table.size();

        for (int i = 0; i < frames_count; ++i) {
            Frame* frame = &frame_table[hand];

            if (frame->pid == -1) {
                hand = (hand + 1) % frames_count;
                continue;
            }

            Process& proc = processes[frame->pid];
            PTE& pte = proc.page_table[frame->vpage];

            frame->age >>= 1;


            if (pte.referenced) {
                frame->age |= 0x80000000;
                pte.referenced = 0;        
            }

            if (frame->age < min_age) {
                min_age = frame->age;
                victim_frame = frame;
            }

            hand = (hand + 1) % frames_count;
        }

        hand = (victim_frame->frame_number + 1) % frames_count;

        return victim_frame;
    }

    void reset_age(Frame* frame) override {
        frame->age = 0;
    }
};

class WorkingSet_Pager : public Pager {
private:
    int hand; 
    const unsigned int TAU = 49; 

public:
    WorkingSet_Pager() : hand(0) {}

    Frame* select_victim_frame(vector<Frame>& frame_table) override {
        Frame* victim_frame = nullptr;
        Frame* oldest_unused_frame = nullptr;
        unsigned long max_age = 0;

        int frames_count = frame_table.size();
        unsigned long current_time = inst_count-1; 

        for (int i = 0; i < frames_count; ++i) {
            Frame* frame = &frame_table[hand];
            
            if (frame->pid != -1) {
                Process& proc = processes[frame->pid];
                PTE& pte = proc.page_table[frame->vpage];

                unsigned long age = current_time - frame->time_of_last_use;


                if (!pte.referenced) {

                    if (age > TAU) {
                        victim_frame = frame;
                        break;
                    } else {
                        if (age > max_age) {
                            max_age = age;
                            oldest_unused_frame = frame;
                        }
                    }
                } else {

                    frame->time_of_last_use = current_time;
                    pte.referenced = 0;

                }
            }

            hand = (hand + 1) % frames_count;
        }

        if (!victim_frame) {
            victim_frame = oldest_unused_frame;
        }

        if (!victim_frame) {
            victim_frame = &frame_table[hand];

        }



        hand = (victim_frame->frame_number + 1) % frames_count;

        return victim_frame;
    }

    void reset_age(Frame* frame) override {
        frame->time_of_last_use = inst_count-1;
    }
};



class RandomPager : public Pager {
private:
    vector<int> randvals;
    size_t ofs;            

public:

    RandomPager(const string& randfile) : ofs(0) {
        load_random_values(randfile); 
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

    Frame* select_victim_frame(vector<Frame>& frame_table) override {
        while (true) {
            int victim_frame_index = myrandom(frame_table.size());
            if (frame_table[victim_frame_index].pid != -1) {
                return &frame_table[victim_frame_index];
            }
        }
    }

    int myrandom(int burst) {
        int value = randvals[ofs] % burst;
        ofs = (ofs + 1) % randvals.size(); 
        return value;
    }
};




void frame_generate(int num_frames) {
    frame_table.resize(num_frames);
    for (int i = 0; i < num_frames; ++i) {
        frame_table[i].frame_number = i;
        frame_table[i].pid = -1; 
        frame_table[i].vpage = -1;
        frame_table[i].age = 0;
        frame_table[i].time_of_last_use = 0;
        free_frames.push_back(&frame_table[i]);
    }
}


Pager* select_pager(char algo_option, const string& randfile) {
    switch (algo_option) {
        case 'f':
            return new FIFO_Pager();
        case 'r':
            return new RandomPager(randfile);
        case 'c':
            return new Clock_Pager();
        case 'e':
            return new NRU_Pager();
        case 'a':
            return new Aging_Pager();
        case 'w':
            return new WorkingSet_Pager();
        default:
            cerr << "Unknown algorithm option: " << algo_option << endl;
            exit(1);
    }
}

void parse_input(const string& inputfile, vector<Process>& processes, vector<Instruction>& instructions) {
    ifstream infile(inputfile);
    if (!infile) {
        cerr << "Error opening input file.\n";
        return;
    }

    string line;
    int num_processes = 0;

    while (getline(infile, line)) {
        if (line.empty() || line[0] == '#') continue;
        istringstream(line) >> num_processes;
        break;
    }

    for (int i = 0; i < num_processes; ++i) {
        Process proc;
        proc.pid = i;

        int num_vmas = 0;
        while (getline(infile, line)) {
            if (line.empty() || line[0] == '#') continue;
            if (line.find("####") != string::npos) continue;
            istringstream(line) >> num_vmas;
            break;
        }

        for (int j = 0; j < num_vmas; ++j) {
            VMA vma;
            while (getline(infile, line)) {
                if (line.empty() || line[0] == '#') continue;
                istringstream(line) >> vma.start_vpage >> vma.end_vpage >> vma.write_protected >> vma.file_mapped;
                proc.vmas.push_back(vma);
                break;
            }
        }

        processes.push_back(proc);
    }

    while (getline(infile, line)) {
        if (line.empty() || line[0] == '#') continue;
        Instruction instr;
        istringstream(line) >> instr.operation >> instr.arg;
        instructions.push_back(instr);
    }
}

bool is_vpage_in_vma(Process* proc, int vpage, VMA& vma_found) {
    for (const auto& vma : proc->vmas) {
        if (vpage >= vma.start_vpage && vpage <= vma.end_vpage) {
            vma_found = vma;
            return true;
        }
    }
    return false;
}

Frame* allocate_frame_from_free_list() {
    if (!free_frames.empty()) {
        Frame* frame = free_frames.front();
        free_frames.pop_front();
        return frame;
    } else {
        return nullptr;
    }
}



void process_exit(Process& proc) {
    if (O_option){
    cout << "EXIT current process " << proc.pid << endl;}
    for (int vpage = 0; vpage < 64; ++vpage) {
        PTE& pte = proc.page_table[vpage];
        if (pte.present) {

            Frame& frame = frame_table[pte.frame_number];

            cout << " UNMAP " << proc.pid << ":" << vpage << endl;
            proc.stats.unmaps++;
            total_stats.unmaps++;
            total_cost += COST_UNMAP;

            if (pte.modified && (pte.unused & FILEMAPPED_BIT)) {
                cout << " FOUT" << endl;
                proc.stats.fouts++;
                total_stats.fouts++;
                total_cost += COST_FOUT;
            }

            frame.pid = -1;
            frame.vpage = -1;

            free_frames.push_back(&frame);
        }

        pte.present = 0;
        pte.referenced = 0;
        pte.modified = 0;
        pte.write_protect = 0;
        pte.paged_out = 0; 
        pte.frame_number = 0;
        pte.unused = 0;
    }
}

int PageFault_Handler(Process* current_process, int vpage, Pager* pager) {

    PTE& pte = current_process->page_table[vpage];

    VMA vma;
    if (!is_vpage_in_vma(current_process, vpage, vma)) {

        if (O_option) {
        cout << " SEGV" << endl;}
        current_process->stats.segv++;
        total_stats.segv++;
        total_cost += COST_SEGV;
        return -1; 
    }

    if (vma.write_protected) {
        pte.write_protect = 1;
    } else {
        pte.write_protect = 0;
    }

    if (vma.file_mapped) {
        pte.unused |= FILEMAPPED_BIT;
    } else {
        pte.unused &= ~FILEMAPPED_BIT;
    }

    Frame* frame = allocate_frame_from_free_list();

    if (frame == nullptr) {

        frame = pager->select_victim_frame(frame_table);

        Process* old_proc = &processes[frame->pid];
        int old_vpage = frame->vpage;
        PTE& old_pte = old_proc->page_table[old_vpage];

        if (O_option) {
        cout << " UNMAP " << frame->pid << ":" << old_vpage << endl;}
        old_proc->stats.unmaps++;
        total_stats.unmaps++;
        total_cost += COST_UNMAP;

        if (old_pte.modified) {
            if (old_pte.unused & FILEMAPPED_BIT) {
                if (O_option) {
                cout << " FOUT" << endl;}
                old_proc->stats.fouts++;
                total_stats.fouts++;
                total_cost += COST_FOUT;
            } else {
                if (O_option) {
                cout << " OUT" << endl;}
                old_proc->stats.outs++;
                total_stats.outs++;
                total_cost += COST_OUT;
                old_pte.paged_out = 1; 
            }
        }

        old_pte.present = 0;
        old_pte.referenced = 0;
        old_pte.modified = 0;

        frame->pid = -1;
        frame->vpage = -1;
    }


    pager->reset_age(frame);
    frame->pid = current_process->pid;
    frame->vpage = vpage;

    pte.frame_number = frame->frame_number;
    pte.present = 1;
    pte.referenced = 0;
    pte.modified = 0;

    if (pte.unused & FILEMAPPED_BIT) {

        if (O_option) {
        cout << " FIN" << endl;}
        current_process->stats.fins++;
        total_stats.fins++;
        total_cost += COST_FIN;
    } else {
        if (pte.paged_out) {

            if (O_option) {
            cout << " IN" << endl;}
            current_process->stats.ins++;
            total_stats.ins++;
            total_cost += COST_IN;
        } else {

            if (O_option) {
            cout << " ZERO" << endl;}
            current_process->stats.zeros++;
            total_stats.zeros++;
            total_cost += COST_ZERO;
        }
    }

    if (O_option) {
    cout << " MAP " << frame->frame_number << endl;}
    current_process->stats.maps++;
    total_stats.maps++;
    total_cost += COST_MAP;

    return 0;
}

void simulation(vector<Process>& processes, vector<Instruction>& instructions, Pager* pager) {
    Process* current_process = nullptr;

    for (const auto& instr : instructions) {
        
        if (O_option) {
            cout << inst_count << ": ==> " << instr.operation << " " << instr.arg << endl;
        }
        inst_count++;

        if (instr.operation == 'c') {

            int procid = instr.arg;
            current_process = &processes[procid];
            ctx_switches++;
            total_cost += COST_CONTEXT_SWITCH;
        } else if (instr.operation == 'e') {

            int procid = instr.arg;
            process_exit(*current_process);
            process_exits++;
            total_cost += COST_PROCESS_EXIT;
            current_process = nullptr;
            
        } else if (instr.operation == 'r' || instr.operation == 'w') {

            total_cost += COST_READ_WRITE;

            if (current_process == nullptr) {
                cerr << "No current process. Skipping instruction.\n";
                continue;
            }

            int vpage = instr.arg;

            PTE& pte = current_process->page_table[vpage];

            if (!pte.present) {

                int x = PageFault_Handler(current_process, vpage, pager);

                if (x == -1){
                    continue;
                }
            }

            pte.referenced = 1;

            if (instr.operation == 'w') {
                if (pte.write_protect) {
                    if (O_option) {
                    cout << " SEGPROT" << endl;}
                    current_process->stats.segprot++;
                    total_stats.segprot++;
                    total_cost += COST_SEGPROT;
                } else {
                    pte.modified = 1;
                }
            }
        }

        
    }
}

void print_page_table(const Process& proc) {
    cout << "PT[" << proc.pid << "]:";
    for (int i = 0; i < MAX_VPAGES; ++i) {
        const PTE& pte = proc.page_table[i];
        if (pte.present) {
            cout << " " << i << ":";
            cout << (pte.referenced ? "R" : "-");
            cout << (pte.modified ? "M" : "-");
            cout << (pte.paged_out ? "S" : "-");
        } else if (pte.paged_out) {
            cout << " #";
        } else {
            cout << " *";
        }
    }
    cout << endl;
}

void print_frame_table() {
    cout << "FT:";
    for (const auto& frame : frame_table) {
        if (frame.pid != -1) {
            cout << " " << frame.pid << ":" << frame.vpage;
        } else {
            cout << " *";
        }
    }
    cout << endl;
}


int main(int argc, char* argv[]) {
    int c;
    opterr = 0; 

    int num_frames; 
    char algo_option = 'f';
    string options = "";
    string inputfile;
    string randfile;

    while ((c = getopt(argc, argv, "f:a:o:")) != -1) {
        switch (c) {
            case 'f':
                num_frames = atoi(optarg);
                break;
            case 'a':
                algo_option = optarg[0];
                break;
            case 'o':
                options = optarg;
                break;
            case '?':
                if (optopt == 'f' || optopt == 'a' || optopt == 'o') {
                    fprintf(stderr, "Option -%c requires an argument.\n", optopt);
                } else {
                    fprintf(stderr, "Unknown option character `\\x%x'.\n", optopt);
                }
                return 1;
            default:
                abort();
        }
    }

    if (optind + 1 >= argc) {
        fprintf(stderr, "Expected inputfile and randfile after options\n");
        return 1;
    }

    inputfile = argv[optind];
    randfile = argv[optind + 1];

    for (char ch : options) {
        switch (ch) {
            case 'O':
                O_option = true;
                break;
            case 'P':
                P_option = true;
                break;
            case 'F':
                F_option = true;
                break;
            case 'S':
                S_option = true;
                break;
            case 'x':
                x_option = true;
                break;
            case 'y':
                y_option = true;
                break;
            case 'f':
                f_option = true;
                break;
            case 'a':
                a_option = true;
                break;
            default:
                cerr << "Unknown output option: " << ch << endl;
                exit(1);
        }
    }

    parse_input(inputfile, processes, instructions);
    frame_generate(num_frames);

    Pager* pager = select_pager(algo_option, randfile);

    simulation(processes, instructions, pager);

    if (P_option) {
        for (const auto& proc : processes) {
            print_page_table(proc);
        }
    }

    if (F_option) {
        print_frame_table();
    }

    if (S_option) {
        for (const auto& proc : processes) {
            printf("PROC[%d]: U=%lu M=%lu I=%lu O=%lu FI=%lu FO=%lu Z=%lu SV=%lu SP=%lu\n",
                   proc.pid, proc.stats.unmaps, proc.stats.maps, proc.stats.ins, proc.stats.outs,
                   proc.stats.fins, proc.stats.fouts, proc.stats.zeros, proc.stats.segv, proc.stats.segprot);
        }

        printf("TOTALCOST %lu %lu %lu %llu %lu\n",
               inst_count, ctx_switches, process_exits, total_cost, sizeof(PTE));

    }

    return 0;

    delete pager;
}
