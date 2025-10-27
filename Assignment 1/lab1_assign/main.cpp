#include <iostream>
#include <fstream>
#include <cstring>    // For strtok()
#include <cctype>     // For character checks
#include <string>     // For std::string
#include <algorithm>
#include <stdexcept>
#include <vector>
#include <unordered_map>
#include <iomanip>
#include <stdexcept>
#include <cmath>

using namespace std;


// Function to read and tokenize input file

int readInt(const string& token,string subsection,int lineNumber, int lineOffset) {
    if (subsection=="defcount" || subsection=="usecount"){
        if (!(!token.empty() && all_of(token.begin(), token.end(), ::isdigit)) || (stoll(token)>= pow(2,30))){
            // throw runtime_error("NUM_EXPECTED");
            throw runtime_error("Parse Error line " + to_string(lineNumber) + " offset " + to_string(lineOffset) + ":  NUM_EXPECTED");
        }
        else if(stoi(token)>16){
            if (subsection=="defcount"){
                // throw runtime_error("TOO_MANY_DEF_IN_MODULE");
                throw runtime_error("Parse Error line " + to_string(lineNumber) + " offset " + to_string(lineOffset) + ":  TOO_MANY_DEF_IN_MODULE");

            }
            else{
                // throw runtime_error("TOO_MANY_USE_IN_MODULE");
                throw runtime_error("Parse Error line " + to_string(lineNumber) + " offset " + to_string(lineOffset) + ":  TOO_MANY_USE_IN_MODULE");

            }
        }
        else{
            return stoi(token);
        }
    }

    else if (subsection=="instr_count"){
        if (!(!token.empty() && all_of(token.begin(), token.end(), ::isdigit)) || (stoll(token)>= pow(2,30))){
            throw runtime_error("Parse Error line " + to_string(lineNumber) + " offset " + to_string(lineOffset) + ":  NUM_EXPECTED");
        }
        else if(stoi(token)>512){
            
            // throw runtime_error("TOO_MANY_INSTR");
            throw runtime_error("Parse Error line " + to_string(lineNumber) + " offset " + to_string(lineOffset) + ":  TOO_MANY_INSTR");
            
        }
        else{
            return stoi(token);
        }

    }

    else{
        if (!(!token.empty() && all_of(token.begin(), token.end(), ::isdigit)) || (stoll(token)>= pow(2,30))){
            // throw runtime_error("NUM_EXPECTED");
            throw runtime_error("Parse Error line " + to_string(lineNumber) + " offset " + to_string(lineOffset) + ":  NUM_EXPECTED");
            
        }
        else{
            return stoi(token);
        }
    }

}

// Checks if a token is a valid symbol
string readSymbol(const string& token,int lineNumber, int lineOffset) {
    if (!(!token.empty() && isalpha(token[0]) && all_of(token.begin(), token.end(), ::isalnum))){
        // throw runtime_error("SYM_EXPECTED");
        throw runtime_error("Parse Error line " + to_string(lineNumber) + " offset " + to_string(lineOffset) + ":  SYM_EXPECTED");
    }

    else if (token.size()>16) {
        // throw runtime_error("SYM_TOO_LONG");  // Return the symbol if valid
        throw runtime_error("Parse Error line " + to_string(lineNumber) + " offset " + to_string(lineOffset) + ":  SYM_TOO_LONG");
    }
    // Placeholder return (error handling would go here)
    else{
        return token;
    }  
}

// Checks if a token is a valid MARIE instruction
char readMARIE(const string& token,int lineNumber, int lineOffset) {
    if (!(token == "M" || token == "A" || token == "R" || token == "I" || token == "E")){
        // throw runtime_error("MARIE_EXPECTED");
        throw runtime_error("Parse Error line " + to_string(lineNumber) + " offset " + to_string(lineOffset) + ":  MARIE_EXPECTED");
    }
    else {
        return token[0];
    }
    // Placeholder return (error handling would go here)
}


// void process_module(const vector<Module>){

// }




unordered_map<string, int> symbolTable;
vector<pair<string,int>> symTable;
vector<int> module_base_table;
vector<int> Memory_map;

// vector<pair<string,int>> symbol_table;

void tokenizer(const string& filename) {
    try{
        ifstream inputFile(filename);
        if (!inputFile.is_open()) {
            cerr << "Error: Could not open file " << filename << endl;
            return;
        }

        string line;
        int lineNumber = 1;
        int lineOffset = 1;
        int gloabl_module_address = 0;


        bool module_start = true;
        

        bool def_bool = false;
        pair<int, int> def_count_loc = {-1, -1};

        bool use_bool = false;
        pair<int, int> use_count_loc = {-1, -1};

        bool instr_bool = false;
        pair<int, int> instr_count_loc = {-1, -1};

        pair<int,int> uninitialized = {-1,-1};
        


        
        while (getline(inputFile, line)) {
            char* cstr = new char[line.length() + 1];  
            strcpy(cstr, line.c_str());
            char* token = strtok(cstr, " \t\n");  
            while (token != nullptr) {

                cout << "token=<" << token << "> position=" << lineNumber << ":" << lineOffset << endl;
                //DO all the module-updateing

                if (module_start== true){

                    int defcount = readInt(token,"defcount",lineNumber,lineOffset); //error handling remaining for not encountring int

                    def_count_loc.first = defcount;
                    def_count_loc.second = 0;

                    // Module m1;
                    // m1.updateBaseaddress(gloabl_module_address);
                    // modules.push_back(m1);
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
                            string sym = readSymbol(token,lineNumber,lineOffset);  // error if sym expected


                            pair<string,int> p;
                            p.first=sym;
                            p.second=-1;

                            symTable.emplace_back(p);

                            def_count_loc.second ++;

                        }
                        else{
                            int val = readInt(token,"num",lineNumber,lineOffset); //error if int not there

                            symTable.back().second = val+gloabl_module_address;

                            def_count_loc.second ++;
                            if (2* def_count_loc.first == def_count_loc.second){
                                def_bool = false;
                                use_bool= true;
                            }
                        }


                    }
                    else if (use_bool == true){
                        if (use_count_loc == uninitialized){
                            int usecount = readInt(token,"usecount",lineNumber,lineOffset); //error if int not seen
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
                            string sym = readSymbol(token,lineNumber,lineOffset); //error if valid token not occured

                            // modules.back().addUse(sym);

                            use_count_loc.second++;
                            if (use_count_loc.first == use_count_loc.second){
                                use_bool=false;
                                instr_bool = true;
                                use_count_loc=uninitialized;
                            }
                        }

                    }
                    else{
                        //instruct_bool = true
                        if (instr_count_loc == uninitialized){
                            int instr_count = readInt(token,"instr_count",lineNumber,lineOffset); //throw error if observed something else
                            instr_count_loc.first = instr_count;
                            instr_count_loc.second = 0;
                            gloabl_module_address = gloabl_module_address+instr_count;

                            // modules.back().RelBaseaddress = module_address;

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
                                char instruction = readMARIE(token,lineNumber,lineOffset); //throw error is observed something else

                                instr_count_loc.second++;
                            }
                            else{
                                int operand = readInt(token,"num",lineNumber,lineOffset); // throw error if observed something else

                                instr_count_loc.second++;
                                if (2*instr_count_loc.first == instr_count_loc.second){
                                    instr_bool=false;
                                    module_start=true;
                                    instr_count_loc=uninitialized;
                                }
                            }
                        }

                    }

                }
                lineOffset += strlen(token) + 1;  // Update line offset for next token
                token = strtok(nullptr, " \t\n");  // Continue tokenizing the current line
            }

            lineNumber++;  // Move to the next line
            lineOffset = 1;  // Reset line offset for the new line
            delete[] cstr;  
        }

        // Output the final EOF position
        cout << "EOF position " << lineNumber << ":" << lineOffset - 1 << endl;

        inputFile.close();
    }
    catch(const runtime_error& e){
        cerr << e.what() << endl;
        exit(1);  // Stop the program after printing the error
    }
}


void pass1(vector<pair<string,int>>& symTable){
    cout << "Symbol Table: "<< endl;
    
    for (int i=0;i<symTable.size();i++){
        pair<string,int> s1 = symTable[i];
        cout << s1.first << " = " << s1.second << endl;
    }

    // for (int i=0;i<modules.size();i++){
    //     Module temp_m = modules[i];
    //     for (int j=0;j<temp_m.defList.size();j++){
    //         pair<string,int> p = temp_m.defList[j];
    //         p.second = p.second+temp_m.RelBaseaddress;
    //         // symbol_table.emplace_back(p);
    //         symbolTable[p.first]=p.second;
    //         cout << p.first << " = " << p.second << endl;
    //     }
    // }
    // cout << "  \n"<< endl;
}




void pass2(const string& filename){
    ifstream inputFile(filename);
    if (!inputFile.is_open()) {
        cerr << "Error: Could not open file " << filename << endl;
        return;
    }

    string line;
    int lineNumber = 1;
    int lineOffset = 1;
    int gloabl_module_address = 0;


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
    


    
    while (getline(inputFile, line)) {
        char* cstr = new char[line.length() + 1];  
        strcpy(cstr, line.c_str());
        char* token = strtok(cstr, " \t\n");  
        while (token != nullptr) {

            // cout << "token=<" << token << "> position=" << lineNumber << ":" << lineOffset << endl;
            //DO all the module-updateing

            if (module_start== true){

                int defcount = readInt(token,"defcount",lineNumber,lineOffset); //error handling remaining for not encountring int

                def_count_loc.first = defcount;
                def_count_loc.second = 0;

                // Module m1;
                // m1.updateBaseaddress(gloabl_module_address);
                // modules.push_back(m1);

                if (defcount> 20){
                    cout<<"defcount greater than 20"<<endl;
                }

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
                        string sym = readSymbol(token,lineNumber,lineOffset);  // error if sym expected
                        // pair<string,int> def_pair = {sym,-1};
                        // modules.back().addDefinition(sym,-1);


                        pair<string,int> p;
                        p.first=sym;
                        p.second=-1;

                        symTable.emplace_back(p);

                        def_count_loc.second ++;

                    }
                    else{
                        int val = readInt(token,"num",lineNumber,lineOffset); //error if int not there


                        // modules.back().defList.back().second = val;

                        def_count_loc.second ++;
                        if (2* def_count_loc.first == def_count_loc.second){
                            def_bool = false;
                            use_bool= true;
                        }
                    }


                }
                else if (use_bool == true){
                    if (use_count_loc == uninitialized){
                        int usecount = readInt(token,"usecount",lineNumber,lineOffset); //error if int not seen
                        use_count_loc.first = usecount;
                        use_count_loc.second = 0;

                        if (usecount > 20){
                            cout<<"usecount greater than 20: error"<<endl;
                        }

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
                        string sym = readSymbol(token,lineNumber,lineOffset); //error if valid token not occured

                        // modules.back().addUse(sym);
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
                    //instruct_bool = true
                    if (instr_count_loc == uninitialized){
                        int instr_count = readInt(token,"instr_count",lineNumber,lineOffset); //throw error if observed something else
                        instr_count_loc.first = instr_count;
                        instr_count_loc.second = 0;
                        
                        // modules.back().RelBaseaddress = module_address;

                        if (instr_count>20){
                             cout<<"instrcount greater than 20: error"<<endl; //throw error
                        }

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
                            char instruction = readMARIE(token,lineNumber,lineOffset); //throw error is observed something else
                            MARIE_token = instruction;
                            // modules.back().addInstruction(instruction,-1);
                            instr_count_loc.second++;
                        }
                        else{
                            int operand = readInt(token,"num",lineNumber,lineOffset); // throw error if observed something else
                                if (MARIE_token=='M'){
                                    if (operand>module_base_table.size()-1){
                                        cout<<"Warning module called is not in base address"<<endl;
                                        Memory_map.push_back(0);
                                    }
                                    else{
                                        int module_address = module_base_table[operand];
                                        Memory_map.push_back(module_address);
                                    }
                                }
                                else if (MARIE_token=='A'){
                                    if (operand>9999){
                                        cout<<"warning base address > 999"<<endl;
                                        Memory_map.push_back(0);
                                    }
                                    else{
                                        Memory_map.push_back(operand);
                                    }

                                }
                                else if (MARIE_token=='R'){
                                    int op_code = operand/1000;
                                    int operand_code = operand %1000;

                                    int module_abs_address=module_base_table[module_count];

                                    int module_new_operand_code = operand_code+module_abs_address;

                                    if (module_new_operand_code>999){
                                        cout<<"R op_code > 999"<<endl;
                                        int new_address = op_code*1000+0;
                                        Memory_map.push_back(new_address);
                                    }

                                    else{
                                        int new_address = op_code*1000+module_new_operand_code;
                                        Memory_map.push_back(new_address);
                                    }


                                }
                                else if (MARIE_token=='I'){
                                    int op_code = operand/1000;
                                    int operand_code = operand %1000;

                                    if (operand_code>900){
                                        cout<<"I op_code > 999"<<endl;
                                        int new_address = op_code*1000+0;
                                        Memory_map.push_back(new_address);
                                    }

                                    else{
                                        int new_address = op_code*1000+operand_code;
                                        Memory_map.push_back(new_address);
                                    }
                                }
                                else{
                                    int op_code = operand/1000;
                                    int operand_code = operand %1000;

                                    //if else error condition remaining

                                    string sym=uselist[operand_code];

                                    int abs_address=0;

                                    for (int i=0;i<symTable.size();i++){
                                        pair<string,int> p =symTable[i];
                                        if (p.first==sym){
                                            abs_address=p.second;
                                            break;
                                        }
                                    }

                                    int new_address = op_code*1000+abs_address;
                                    Memory_map.push_back(new_address);
                                }



                            // modules.back().instructionList.back().second = operand;
                            instr_count_loc.second++;
                            if (2*instr_count_loc.first == instr_count_loc.second){
                                instr_bool=false;
                                module_start=true;
                                instr_count_loc=uninitialized;
                                module_count++;
                            }
                        }
                    }

                }

            }
            lineOffset += strlen(token) + 1;  // Update line offset for next token
            token = strtok(nullptr, " \t\n");  // Continue tokenizing the current line
        }

        lineNumber++;  // Move to the next line
        lineOffset = 1;  // Reset line offset for the new line
        delete[] cstr;  
    }

    // Output the final EOF position
    cout << "EOF position " << lineNumber << ":" << lineOffset - 1 << endl;

    inputFile.close();
}

void memory_map_printer(){
    cout<<"Memory Map"<<endl;
    for(int i=0;i<Memory_map.size();i++){
        cout<<i<<": "<<Memory_map[i]<<endl;
    }
}

void module_base_table_printer(){
    cout<<"Module Base"<<endl;
    for(int i=0;i<module_base_table.size();i++){
        cout<<i<<": "<<module_base_table[i]<<endl;
    }
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        cerr << "Usage: " << argv[0] << " <input_file>" << endl;
        return 1;
    }

    string filename = argv[1];
    // string filename = "C:/MSCS/FALL 2024/OS/lab1/lab1_code/input-1";
    tokenizer(filename);
    pass1(symTable);
    pass2(filename);
    module_base_table_printer();
    memory_map_printer();

    // pass2(modules,symbolTable);

    return 0;
}
