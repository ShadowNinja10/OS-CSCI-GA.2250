#include <iostream>
#include <fstream>
#include <cstring> 
#include <cctype>     
#include <string>     
#include <algorithm>
#include <stdexcept>
#include <vector>
#include <unordered_map>
#include <iomanip>
#include <stdexcept>
#include <cmath>

using namespace std;

struct Symbol {
    string name;
    int address;
    bool used;
    int module;
    bool used_E;
};


//Parse errors are handled within readInt,readSymbol and readMARIE.

int readInt(const string& token,string subsection,int lineNumber, int lineOffset,int module_abs_address) {
    if (subsection=="defcount" || subsection=="usecount"){
        if (!(!token.empty() && all_of(token.begin(), token.end(), ::isdigit)) || (stoll(token)>= pow(2,30))){
            cout<<"Parse Error line " + to_string(lineNumber) + " offset " + to_string(lineOffset) + ":  NUM_EXPECTED"<<endl;
            exit(1);
        }
        else if(stoi(token)>16){
            if (subsection=="defcount"){
                cout<<"Parse Error line " + to_string(lineNumber) + " offset " + to_string(lineOffset) + ":  TOO_MANY_DEF_IN_MODULE"<<endl;
                exit(1);

            }
            else{
                cout<<"Parse Error line " + to_string(lineNumber) + " offset " + to_string(lineOffset) + ":  TOO_MANY_USE_IN_MODULE"<<endl;
                exit(1);

            }
        }
        else{
            return stoi(token);
        }
    }

    else if (subsection=="instr_count"){
        if (!(!token.empty() && all_of(token.begin(), token.end(), ::isdigit)) || (stoll(token)>= pow(2,30))){
            cout<<"Parse Error line " + to_string(lineNumber) + " offset " + to_string(lineOffset) + ":  NUM_EXPECTED"<<endl;
            exit(1);
        }
        else if(stoi(token)+module_abs_address>512){
            cout<<"Parse Error line " + to_string(lineNumber) + " offset " + to_string(lineOffset) + ":  TOO_MANY_INSTR"<<endl;
            exit(1);
            
        }
        else{
            return stoi(token);
        }

    }

    else{
        if (!(!token.empty() && all_of(token.begin(), token.end(), ::isdigit)) || (stoll(token)>= pow(2,30))){
            cout<<"Parse Error line " + to_string(lineNumber) + " offset " + to_string(lineOffset) + ":  NUM_EXPECTED"<<endl;
            exit(1);
        }
        else{
            return stoi(token);
        }
    }

}


string readSymbol(const string& token,int lineNumber, int lineOffset) {
    if (!(!token.empty() && isalpha(token[0]) && all_of(token.begin(), token.end(), ::isalnum))){
        cout<<"Parse Error line " + to_string(lineNumber) + " offset " + to_string(lineOffset) + ":  SYM_EXPECTED"<<endl;
        exit(1);
    }

    else if (token.size()>16) {
        cout<<"Parse Error line " + to_string(lineNumber) + " offset " + to_string(lineOffset) + ":  SYM_TOO_LONG"<<endl;
        exit(1);
    }
    else{
        return token;
    }  
}


char readMARIE(const string& token,int lineNumber, int lineOffset) {
    if (!(token == "M" || token == "A" || token == "R" || token == "I" || token == "E")){
        cout<<"Parse Error line " + to_string(lineNumber) + " offset " + to_string(lineOffset) + ":  MARIE_EXPECTED"<<endl;
        exit(1);
    }
    else {
        return token[0];
    }
}


vector<Symbol> Symbol_Table;
vector<int> module_base_table;
vector<int> Memory_map;

//joint function which tokenizes input and pass1
void tokenizer_pass1(const string& filename) {

        ifstream inputFile(filename);
        if (!inputFile.is_open()) {
            cerr << "Error: Could not open file " << filename << endl;
            return;
        }

        string line;
        int lineNumber = 1;
        int gloabl_module_address = 0;
        int module_address=0;
        bool int_found_sym=false;

        bool module_start = true;
        

        bool def_bool = false;
        pair<int, int> def_count_loc = {-1, -1};

        bool use_bool = false;
        pair<int, int> use_count_loc = {-1, -1};

        bool instr_bool = false;
        pair<int, int> instr_count_loc = {-1, -1};

        pair<int,int> uninitialized = {-1,-1};
        vector<pair<string,int>> symbol_table_module;

        int module_count=0;
        

        int err_line;
        int err_offset;
        
        while (getline(inputFile, line)) {
            char* cstr = new char[line.length() + 1];  
            strcpy(cstr, line.c_str());
            char* token = strtok(cstr, " \t\n\r");  
            while (token != nullptr) {

                int tokenOffset = (token - cstr) + 1;

                if (module_start== true){

                    int defcount = readInt(token,"defcount",lineNumber,tokenOffset,gloabl_module_address); //error handling remaining for not encountring int



                    def_count_loc.first = defcount;
                    def_count_loc.second = 0;

                    module_base_table.push_back(gloabl_module_address);

                    if (defcount==0){
                        use_bool = true;
                    }
                    else{
                        def_bool= true;
                    }

                    module_start=false;
                }
                else{
                    
                    if (def_bool==true){
                        
                        if (def_count_loc.second % 2 ==0){

                            string sym = readSymbol(token,lineNumber,tokenOffset);


                            pair<string,int> p;
                            p.first=sym;
                            p.second=-1;

                            symbol_table_module.emplace_back(p);

                            def_count_loc.second ++;

                        }
                        else{

                            int val = readInt(token,"num",lineNumber,tokenOffset,gloabl_module_address);
                            
                            symbol_table_module.back().second = val;

                            def_count_loc.second ++;
                            if (2* def_count_loc.first == def_count_loc.second){
                                def_bool = false;
                                use_bool= true;
                            }
                        }


                    }
                    else if (use_bool == true){
                        if (use_count_loc == uninitialized){
 
                            int usecount = readInt(token,"usecount",lineNumber,tokenOffset,gloabl_module_address);
                            use_count_loc.first = usecount;
                            use_count_loc.second = 0;

                            if (usecount==0){
                                use_bool = false;
                                instr_bool = true;
                                use_count_loc=uninitialized;
                            }

                            else{
                                use_bool = true;
                            }
                        }

                        else{

                            string sym = readSymbol(token,lineNumber,tokenOffset);

                            use_count_loc.second++;
                            if (use_count_loc.first == use_count_loc.second){
                                use_bool=false;
                                instr_bool = true;
                                use_count_loc=uninitialized;
                            }
                        }

                    }
                    else{
                        if (instr_count_loc == uninitialized){

                            int instr_count = readInt(token,"instr_count",lineNumber,tokenOffset,gloabl_module_address);

                            instr_count_loc.first = instr_count;
                            instr_count_loc.second = 0;
                            
                            module_address = instr_count;

                            if (instr_count==0){
                                instr_bool=false;
                                module_start=true;
                                instr_count_loc=uninitialized;
                            }

                            else{
                                instr_bool=true;
                            }
                        }
                        else{
                            if (instr_count_loc.second % 2 == 0){
                                char instruction = readMARIE(token,lineNumber,tokenOffset);

                                instr_count_loc.second++;
                            }
                            else{

                                int operand = readInt(token,"num",lineNumber,tokenOffset,gloabl_module_address);

                                instr_count_loc.second++;
                                if (2*instr_count_loc.first == instr_count_loc.second){

                                    
                                    int instr_count=instr_count_loc.first;
                                    for (int k=0;k<symbol_table_module.size();k++){
                                        pair<string,int> p =symbol_table_module[k];

                                        bool found=false;
                                        int l_i=0;
                                        for (int l=0;l<Symbol_Table.size();l++){
                                            Symbol prev =Symbol_Table[l];
                                            if (prev.name==p.first){
                                                found=true;
                                                l_i=l;
                                                break;
                                            }
                                        }
                                        if (found==true){
                                            cout<<"Warning: Module "<< module_count<<": " <<p.first <<" redefinition ignored"<<endl;
                                            Symbol_Table[l_i].used=true;
 
                                        }

                                        else if (p.second>=instr_count){
                                            pair<string,int> p_new;
                                            p_new.first=p.first;
                                            p_new.second=gloabl_module_address;

                                            cout<<"Warning: Module "<< module_count<<": "<<p_new.first<<"="<<p.second<<" valid=[0.."<<instr_count-1<<"] assume zero relative"<<endl;

                                            Symbol s;
                                            s.name=p.first;
                                            s.address=gloabl_module_address;
                                            s.used=false;
                                            s.module=module_count;
                                            s.used_E=false;

                                            Symbol_Table.push_back(s);

                                        }
                                        else{

                                            Symbol s;
                                            s.name=p.first;
                                            s.address=p.second+ gloabl_module_address;
                                            s.used=false;
                                            s.module=module_count;
                                            s.used_E=false;

                                            Symbol_Table.push_back(s);
                                        }
                                    }
                                    gloabl_module_address = gloabl_module_address+instr_count;
                                    instr_bool=false;
                                    module_start=true;
                                    instr_count_loc=uninitialized;
                                    module_count++;
                                    symbol_table_module.clear();
                                }
                            }
                        }

                    }

                }
                token = strtok(nullptr, " \t\n\r"); 
            }
            err_line = lineNumber;
            err_offset = line.length() + 1;
            lineNumber++; 
            delete[] cstr;  
        }

        //If token becomes null (file ends then error checking for parse errors)
        if (module_start!=true){
            if (def_bool==true){
                if (def_count_loc.second % 2 ==0){
                    cout<<"Parse Error line " + to_string(err_line) + " offset " + to_string(err_offset) + ":  SYM_EXPECTED"<<endl;
                    exit(1);
                }
                else{
                    cout<<"Parse Error line " + to_string(err_line) + " offset " + to_string(err_offset) + ":  NUM_EXPECTED"<<endl;
                    exit(1);
                }
            }
            else if (use_bool==true){
                cout<<"Parse Error line " + to_string(err_line) + " offset " + to_string(err_offset) + ":  SYM_EXPECTED"<<endl;
                exit(1);
            }
            else if (instr_bool==true){
                if (instr_count_loc.second % 2 == 0){
                    cout<<"Parse Error line " + to_string(err_line) + " offset " + to_string(err_offset) + ":  MARIE_EXPECTED"<<endl;
                    exit(1);
                }
                else{
                    cout<<"Parse Error line " + to_string(err_line) + " offset " + to_string(err_offset) + ":  NUM_EXPECTED"<<endl;
                    exit(1);
                }
            }
        }

        inputFile.close();
}


//symbol table printer with warnings
void Symbol_table_printer(vector<Symbol>& symTable){

    cout << "Symbol Table" << endl;

    for (int i =0; i< Symbol_Table.size();i++){
        Symbol s = Symbol_Table[i];
        if (s.used==true){
            cout << s.name << "=" << s.address << " Error: This variable is multiple times defined; first value used" << endl;
        }
        else{
            cout << s.name << "=" << s.address << endl;
        }
    }

    cout << "" << endl;

}

//pass2 function (similar to tokenizer_pass1), which directly prints Memory map
void pass2(const string& filename){
    ifstream inputFile(filename);
    if (!inputFile.is_open()) {
        cerr << "Error: Could not open file " << filename << endl;
        return;
    }

    string line;
    int lineNumber = 1;
    int gloabl_module_address = 0;
    int module_address=0;


    bool module_start = true;
    

    bool def_bool = false;
    pair<int, int> def_count_loc = {-1, -1};

    bool use_bool = false;
    pair<int, int> use_count_loc = {-1, -1};

    bool instr_bool = false;
    pair<int, int> instr_count_loc = {-1, -1};

    pair<int,int> uninitialized = {-1,-1};

    char MARIE_token;
    int module_count=0;
    vector<string> uselist;
    vector<int> used_syms_E;
    int memory_map_index = 0;
    

    
    cout << "Memory Map" << endl;


    
    while (getline(inputFile, line)) {

        
        char* cstr = new char[line.length() + 1];  
        strcpy(cstr, line.c_str());
        char* token = strtok(cstr, " \t\n\r");  
        while (token != nullptr) {
            int tokenOffset = (token - cstr) + 1;

            if (module_start== true){

                int defcount = readInt(token,"defcount",lineNumber,tokenOffset,gloabl_module_address);
                def_count_loc.first = defcount;
                def_count_loc.second = 0;

                if (defcount==0){
                    use_bool = true;
                }
                else{
                    def_bool= true;
                }

                module_start=false;
            }
            else{
                
                if (def_bool==true){
                    
                    if (def_count_loc.second % 2 ==0){
                        string sym = readSymbol(token,lineNumber,tokenOffset);

                        def_count_loc.second ++;

                    }
                    else{

                        int val = readInt(token,"num",lineNumber,tokenOffset,gloabl_module_address); //error if int not there

                        def_count_loc.second ++;
                        if (2* def_count_loc.first == def_count_loc.second){
                            def_bool = false;
                            use_bool= true;
                        }
                    }


                }
                else if (use_bool == true){
                    if (use_count_loc == uninitialized){
                        int usecount = readInt(token,"usecount",lineNumber,tokenOffset,gloabl_module_address);
                        use_count_loc.first = usecount;
                        use_count_loc.second = 0;

                        if (usecount==0){
                            use_bool = false;
                            instr_bool = true;
                            use_count_loc=uninitialized;
                        }

                        else{
                            use_bool = true;
                        }
                    }

                    else{
                        string sym = readSymbol(token,lineNumber,tokenOffset); //error if valid token not occured
                        uselist.push_back(sym);

                        use_count_loc.second++;
                        if (use_count_loc.first == use_count_loc.second){
                            use_bool=false;
                            instr_bool = true;
                            use_count_loc=uninitialized;
                        }
                    }

                }
                else{
                    if (instr_count_loc == uninitialized){
                        int instr_count = readInt(token,"instr_count",lineNumber,tokenOffset,gloabl_module_address); //throw error if observed something else
                        instr_count_loc.first = instr_count;
                        instr_count_loc.second = 0;
                        module_address= instr_count;

                        if (instr_count==0){
                            instr_bool=false;
                            module_start=true;
                            instr_count_loc=uninitialized;
                        }

                        else{
                            instr_bool=true;
                        }
                    }
                    else{
                        if (instr_count_loc.second % 2 == 0){
                            char instruction = readMARIE(token,lineNumber,tokenOffset);
                            MARIE_token = instruction;
                            instr_count_loc.second++;
                        }
                        else{
                            int operand = readInt(token,"num",lineNumber,tokenOffset,gloabl_module_address);
                                if (MARIE_token=='M'){
                                    int op_code = operand/1000;
                                    int operand_code = operand % 1000;

                                    if (op_code>=10){
                                        int new_address=9999;
                                        Memory_map.push_back(new_address);

                                        cout << setw(3) << setfill('0') << memory_map_index << ": " << setw(4) << setfill('0') << new_address << " Error: Illegal opcode; treated as 9999" <<endl;
                                        memory_map_index++;
                                    }
                                    else{
                                        if (operand_code>module_base_table.size()-1){
                                            int new_address=op_code*1000+0;
                                            Memory_map.push_back(new_address);

                                            
                                            cout << setw(3) << setfill('0') << memory_map_index << ": " << setw(4) << setfill('0') << new_address << " Error: Illegal module operand ; treated as module=0" <<endl;
                                            memory_map_index++;
                                        }
                                        else{
                                            int module_address = module_base_table[operand_code];
                                            int new_address = op_code*1000+module_address;
                                            Memory_map.push_back(new_address);

                                            cout << setw(3) << setfill('0') << memory_map_index << ": " << setw(4) << setfill('0') << new_address <<endl;
                                            memory_map_index++;
                                        }
                                    }
                                }
                                else if (MARIE_token=='A'){
                                    int op_code = operand/1000;
                                    int operand_code = operand % 1000;
                                    if (op_code>=10){
                                        int new_address=9999;
                                        Memory_map.push_back(new_address);

                                        cout << setw(3) << setfill('0') << memory_map_index << ": " << setw(4) << setfill('0') << new_address <<" Error: Illegal opcode; treated as 9999" <<endl;
                                        memory_map_index++;

                                    }
                                    else{
                                        if (operand_code>=512){

                                            int new_address = op_code*1000+0;
                                            Memory_map.push_back(new_address);

                                            cout << setw(3) << setfill('0') << memory_map_index << ": " << setw(4) << setfill('0') << new_address <<" Error: Absolute address exceeds machine size; zero used" <<endl;
                                            memory_map_index++;

                                        }
                                        else{
                                            int new_address = op_code*1000+operand_code;
                                            Memory_map.push_back(operand);

                                            cout << setw(3) << setfill('0') << memory_map_index << ": " << setw(4) << setfill('0') << new_address <<endl;
                                            memory_map_index++;
                                        }
                                    }
                                }
                                else if (MARIE_token=='R'){
                                    int op_code = operand/1000;
                                    int operand_code = operand %1000;
                                    if (op_code>=10){
                                        int new_address=9999;
                                        Memory_map.push_back(new_address);

                                        cout << setw(3) << setfill('0') << memory_map_index << ": " << setw(4) << setfill('0') << new_address <<" Error: Illegal opcode; treated as 9999" <<endl;
                                        memory_map_index++;
                                    }
                                    else{

                                        int module_abs_address=module_base_table[module_count];

                                        int module_new_operand_code = operand_code+module_abs_address;

                                        if (operand_code>=module_address){
                                            int new_address = op_code*1000+module_abs_address;
                                            Memory_map.push_back(new_address);

                                            cout << setw(3) << setfill('0') << memory_map_index << ": " << setw(4) << setfill('0') << new_address <<" Error: Relative address exceeds module size; relative zero used" <<endl;
                                            memory_map_index++;
                                        }

                                        else{
                                            int new_address = op_code*1000+module_new_operand_code;
                                            Memory_map.push_back(new_address);

                                            cout << setw(3) << setfill('0') << memory_map_index <<  ": " <<setw(4) << setfill('0') << new_address <<endl;
                                            memory_map_index++;
                                        }
                                    }


                                }
                                else if (MARIE_token=='I'){
                                    int op_code = operand/1000;
                                    int operand_code = operand %1000;
                                    if (op_code>=10){
                                        int new_address=9999;
                                        Memory_map.push_back(new_address);

                                        cout << setw(3) << setfill('0') << memory_map_index << ": " << setw(4) << setfill('0') << new_address <<" Error: Illegal opcode; treated as 9999" <<endl;
                                        memory_map_index++;
                                    }
                                    else{
                                        if (operand_code>=900){
                                            int new_address = op_code*1000+999;
                                            Memory_map.push_back(new_address);

                                            cout << setw(3) << setfill('0') << memory_map_index << ": " << setw(4) << setfill('0') << new_address <<" Error: Illegal immediate operand; treated as 999" <<endl;
                                            memory_map_index++;
                                        }

                                        else{
                                            int new_address = op_code*1000+operand_code;
                                            Memory_map.push_back(new_address);

                                            cout << setw(3) << setfill('0') << memory_map_index << ": " << setw(4) << setfill('0') << new_address <<endl;
                                            memory_map_index++;
                                        }
                                    }
                                }
                                else{
                                    int op_code = operand/1000;
                                    int operand_code = operand %1000;

                                    if (op_code>=10){
                                        int new_address=9999;
                                        Memory_map.push_back(new_address);

                                        cout << setw(3) << setfill('0') << memory_map_index << ": " << setw(4) << setfill('0') << new_address <<" Error: Illegal opcode; treated as 9999" <<endl;
                                        memory_map_index++;
                                    }
                                    else{
                                        int abs_address=0;
                                        if (uselist.empty() || operand_code>uselist.size()-1){
                                            int new_address = op_code*1000+gloabl_module_address;
                                            Memory_map.push_back(new_address);

                                            cout << setw(3) << setfill('0') << memory_map_index << ": " << setw(4) << setfill('0') << new_address <<" Error: External operand exceeds length of uselist; treated as relative=0" <<endl;
                                            memory_map_index++;
                                        }
                                        else{
                                        
                                        string sym=uselist[operand_code];
                                        used_syms_E.push_back(operand_code);

                                        int li=0;
                                        for (int i=0;i<Symbol_Table.size();i++){
                                            Symbol s=Symbol_Table[i];
                                            if (s.name==sym){
                                                abs_address=s.address;
                                                li=i;
                                                break;
                                            }
                                        }

                                        if (abs_address==0){
                                            int pos = Memory_map.size();
                                            pair<string,int> p2;
                                            p2.first=sym;
                                            p2.second=pos;

                                            int new_address = op_code*1000+abs_address;
                                            Memory_map.push_back(new_address);

                                            cout << setw(3) << setfill('0') << memory_map_index << ": " <<setw(4) << setfill('0') << new_address <<" Error: "<<sym<<" is not defined; zero used" <<endl;
                                            memory_map_index++;
                                        }
                                        else{
                                            int new_address = op_code*1000+abs_address;
                                            Memory_map.push_back(new_address);
                                            Symbol_Table[li].used_E=true;
                                            cout << setw(3) << setfill('0') << memory_map_index << ": " <<setw(4) << setfill('0') << new_address <<endl;
                                            memory_map_index++;
                                    }
                                    }
                                    }
                                    
                                }

                            instr_count_loc.second++;
                            if (2*instr_count_loc.first == instr_count_loc.second){

                                for (int h=0;h<uselist.size();h++){
                                    int cnt = count(used_syms_E.begin(), used_syms_E.end(), h);

                                    if (cnt>0){
                                        continue;
                                    }
                                    else{
                                        cout<<"Warning: Module "<< module_count<<": uselist["<<h<<"]="<<uselist[h] <<" was not used"<<endl;
                                    }
                                }

                                instr_bool=false;
                                module_start=true;
                                instr_count_loc=uninitialized;
                                module_count++;
                                gloabl_module_address=gloabl_module_address+module_address;
                                module_address=0;
                                uselist.clear();
                                used_syms_E.clear();
                            }
                        }
                    }

                }

            }
            token = strtok(nullptr, " \t\n\r");
        }

        lineNumber++;
        delete[] cstr;  
    }

    inputFile.close();
}

//function which prints warning for any defined symbols not used
void warning_def_not_used_printer(){
    cout<<""<<endl;
    for (int i=0;i<Symbol_Table.size();i++){
        Symbol s = Symbol_Table[i];
        bool used = s.used_E;
        int module = s.module;

        string def = s.name;

        if(used==false){
            cout<<"Warning: Module "<< module<<": "<<def<<" was defined but never used"<<endl;
        }
        else{
            continue;
        }
    }
}


int main(int argc, char* argv[]) {
    if (argc != 2) {
        cerr << "Usage: " << argv[0] << " <input_file>" << endl;
        return 1;
    }

    string filename = argv[1];

    tokenizer_pass1(filename); //tokenizer and pass1
    Symbol_table_printer(Symbol_Table); //Symbol table printer
    pass2(filename); //pass2 and memory map printer
    warning_def_not_used_printer(); //warning regarding defined symbols not used

    return 0;
}
