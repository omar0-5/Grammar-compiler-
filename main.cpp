
#include <iostream>
#include <stack>
#include <queue>
#include <map>
#include <climits>
#include <vector>
#include <algorithm>
#include <string>
#include <set>
#include <cctype>

using namespace std;

// check variable declaration

// epsilon means empty string
string epsilon = "";
// my stack of buffers and stack of checks to allow backtracking
stack<queue<char>> buffer;
stack<stack<char>> stackOfCheck;
// the not ll1 parsing table
map<char, map<char, vector<string>>> parsing_table;
// the production rules of the grammar if you chose to provide a grammar
map<char, vector<string>> production_rules;
// non-terminal verticies this version of code only supports capital single letter non-terminals
vector<char> Vns;
vector<char> remainingVns;
// starting symbol of the grammar
char starting_symbol;
char ending_symbol = '\0';
// helpers in dp calculations for first and follow sets
vector<string> winp = {"underwork"};
map<char, vector<string>> firstmap;
map<char, vector<string>> followmap;


void fill_remainingVns()
{
    for(char j = 'A'; j <= 'Z'; j++)
    {
        if(find(Vns.begin(), Vns.end(), j) == Vns.end())
        {
            remainingVns.push_back(j);
        }
    }
}

void eleminateLeftRecursion()
{
    int size = (int)Vns.size();
    for (int i = 0; i < size; i++)
    {
        // First, eliminate indirect left recursion
        // Replace Ai -> Aj β where j < i
        for (int j = 0; j < i; j++)
        {
            vector<string> newRules;
            for (auto production : production_rules[Vns[i]])
            {
                if (!production.empty() && production[0] == Vns[j])
                {
                    // Replace Ai -> Aj β with Ai -> δ1 β | δ2 β | ... for each Aj -> δk
                    string beta = production.substr(1);
                    for (auto delta : production_rules[Vns[j]])
                    {
                        if (delta == epsilon)
                            newRules.push_back(beta);
                        else
                            newRules.push_back(delta + beta);
                    }
                }
                else
                {
                    newRules.push_back(production);
                }
            }
            production_rules[Vns[i]] = newRules;
        }

        // Now eliminate immediate left recursion for Ai
        vector<string> alpha;  // Ai -> Ai α
        vector<string> beta;   // Ai -> β
        
        for (auto production : production_rules[Vns[i]])
        {
            if (!production.empty() && production[0] == Vns[i])
            {
                alpha.push_back(production.substr(1));
            }
            else
            {
                beta.push_back(production);
            }
        }
        
        if (!alpha.empty())
        {
            char symbol_prime;
            if (!remainingVns.empty())
            {
                symbol_prime = remainingVns.back();
                remainingVns.pop_back();
            }
            else
            {
                cout << "Your grammar has used all the available Vns!!!" << endl;
                return;
            }
            
            // Add the new non-terminal to Vns
            Vns.push_back(symbol_prime);
            
            // Create A' -> α A' | ε
            production_rules[symbol_prime].clear();
            for (string s : alpha)
            {
                if (s == epsilon)
                    production_rules[symbol_prime].push_back(string(1, symbol_prime));
                else
                    production_rules[symbol_prime].push_back(s + symbol_prime);
            }
            production_rules[symbol_prime].push_back(epsilon);
            
            // Create A -> β A'
            production_rules[Vns[i]].clear();
            if (beta.empty())
            {
                beta.push_back(epsilon);
            }
            for (string s : beta)
            {
                if (s == epsilon)
                    production_rules[Vns[i]].push_back(string(1, symbol_prime));
                else
                    production_rules[Vns[i]].push_back(s + symbol_prime);
            }
        }
    }
}

//if possible I would like to have a function that performs left factoring on the grammar


//IMPORTANT needed I want a funcction to take input from user to fill the grammar rules that he wants to parse
// the signiture should be like void input_grammar(vector<pair<char,vector<string>>> &production_rules){}
 //it should be placed here and called in the start of fill table2 if the mode is 1


void input_grammar(vector<pair<char, vector<string>>> &rules)
{
    cout << "Enter the starting symbol (single uppercase letter): ";
    char start;
    cin >> start;
    cin.ignore();
    starting_symbol = start;
    //cin.ignore();

    cout << "Enter grammar rules in format: NonTerminal -> production1|production2|..." << endl;
    cout << "Use 'eps' or 'epsilon' for empty string" << endl;
    cout << "Enter '0psut0' when done" << endl;

    string line;
    while (getline(cin, line)) {
        if (line == "0psut0" || line.empty()) break;

        size_t arrowPos = line.find("->");
        if (arrowPos == string::npos) continue;

        char lhs = line[0];

        vector<string> productions;
        string current = "";

        // Start AFTER "->"
        
        for (size_t i = arrowPos + 2; i < line.size(); i++) {

            if (line[i] == ' ') continue; // remove spaces

            if (line[i] == '|') {
                if (!current.empty()) {
                    if (current == "eps" || current == "epsilon")
                        productions.push_back(epsilon);
                    else
                        productions.push_back(current);
                    current.clear();
                }
            } else {
                current += line[i];
            }
        }

        if (!current.empty()) {
            if (current == "eps" || current == "epsilon")
                productions.push_back(epsilon);
            else
                productions.push_back(current);
        }

        rules.push_back({lhs, productions});
    }
}





















//..........

// cleans the stacks before parsing to ensure correct results
void clean()
{
    while (!buffer.empty())
        buffer.pop();
    while (!stackOfCheck.empty())
        stackOfCheck.pop();
}

// helper function to merge two first sets ensures uniqueness and doesn't add epsilon as a bounus it sorts the first set
bool mergeInFirst(vector<string> &imp, const vector<string> &expendable)
{
    bool ep = 0;
    for (auto i : expendable)
    {
        if (i == epsilon)
        {
            ep = 1;
            continue;
        }
        imp.push_back(i);
    }
    sort(imp.begin(), imp.end());
    auto last = unique(imp.begin(), imp.end());
    imp.erase(last, imp.end());
    return ep;
}

// computing first set of a give terminal or non-terminal before running ensure we have no left recuresion
vector<string> first(const char Vn)
{
    vector<string> ans;
    // for terminal verticies
    if (Vn == tolower(Vn))
    {
        ans.push_back(string(1, Vn));
        return ans;
    }
    // memoization
    if (firstmap.find(Vn) != firstmap.end())
    {
        if (firstmap[Vn] != winp)
            return firstmap[Vn];
        else
            return vector<string>({});
    }
    // for recursion elementation if there is a loop in rules
    firstmap[Vn] = winp;
    bool epsilonin = 0; // ensures we add at most one epsilon
    for (auto i : production_rules[Vn])
    {
        bool allhavenull = !epsilonin;
        if (i == epsilon)
        {
            if (!epsilonin)
            {
                epsilonin = 1;
                allhavenull = 0;
                ans.push_back(i);
            }
            continue;
        }
        int ind = 0;
        // we keep filling the first set till we encounter a terminal in string
        while (ind < (int)i.size())
        {
            if (i[ind] == tolower(i[ind]))
            {
                allhavenull = 0;
                ans.push_back(string(1, i[ind]));
                break;
            }
            else
            {

                vector<string> trail = first(i[ind]);
                mergeInFirst(ans, trail);
                bool hasnonull = (find(trail.begin(), trail.end(), epsilon) == trail.end());

                if (hasnonull)
                {
                    allhavenull = 0;
                    break;
                }
            }
            ind++;
        }

        if (allhavenull)
        {
            ans.push_back(epsilon);
            epsilonin = 1;
        }
    }
    mergeInFirst(ans, vector<string>()); // I merge the resulting list with an empty list to enusre uniqueness in list
    return firstmap[Vn] = ans;
}

//helper function to merge a follow set with a first or a follow set ensures uniqueness doesn't add epsilon
bool mergeInFollow(vector<string> &ans, vector<string> expendable)
{
    bool has_epsilon = 0;
    for (auto i : expendable)
    {
        if (i == epsilon)
        {
            has_epsilon = 1;
        }
        else
        {
            ans.push_back(i);
        }
    }
    sort(ans.begin(), ans.end());
    auto it = unique(ans.begin(), ans.end());
    ans.erase(it, ans.end());
    return has_epsilon;
}

// computing follow set of a given non-terminal before running ensure we have no left recurrsion
//it works in a dp manner and premiss it keeps trying to add elements to follow set till no element is added then it stops
void follow()
{
    followmap[starting_symbol] = {string(1, '\0')};

    bool element_added = 1;
    // while any follow set changes we will keep repeating the loop
    while (element_added)
    {
        element_added = 0;
        // no element added till now
        // for every Vn we check its rules and try to add elements
        for (int i = 0; i < (int)Vns.size(); i++)
        {
            char lhs = Vns[i];
            for (string rhs : production_rules[lhs])
            {
                if (rhs == epsilon)
                    continue;
                vector<string> trailer = followmap[lhs];
                for (int j = (int)rhs.size() - 1; j >= 0; j--)
                {

                    if (rhs[j] == tolower(rhs[j]))
                    {
                        trailer = first(rhs[j]);
                    }
                    else
                    {

                        int oldsize = (int)followmap[rhs[j]].size();
                        mergeInFollow(followmap[rhs[j]], trailer);

                        if ((int)followmap[rhs[j]].size() > oldsize)
                            element_added = 1;
                        vector<string> firstj = first(rhs[j]);
                        vector<string> trailer_new;
                        trailer_new.clear();
                        bool hasEpsilon = 0;
                        for (string i : firstj)
                        {
                            if (i != epsilon)
                                trailer_new.push_back(i);
                            else
                                hasEpsilon = 1;
                        }
                        if (hasEpsilon)
                        {
                            mergeInFollow(trailer, trailer_new);
                        }
                        else
                            trailer = trailer_new;
                    }
                }
            }
        }
    }
}

// helper function to compute the intersection of two string vectors used to check intersection of first and follow sets
vector<string> intersect(vector<string> &a, vector<string> &b)
{
    set<string> cur;
    for (auto st : a)
        cur.insert(st);

    vector<string> ans;
    for (auto j : b)
    {
        if (cur.count(j))
            ans.push_back(j);
    }
    return ans;
}

// helper function to remove duplicates from a vector of strings
vector<string> rep_away(vector<string> &a)
{
    set<string> cur;
    for (auto st : a)
        cur.insert(st);
    vector<string> ans;
    for (auto j : cur)
        ans.push_back(j);
    return ans;
}

// helper function to check if a vector of strings contains a given string used  in fill_table2 function mode 1
bool contains(const vector<string> &yo, string tar)
{
    for (auto j : yo)
        if (tar == j)
            return true;
    return false;
}

// for testing purposes only fills the parsssing table manually
void fill_table()
{ // for testing/ last resort
    // either you store your grammar in a file and I read it or you fill your grammar hear or I provide you with a program to input the grammar and fill the parsing table
    // for this experiment I choose to fill the parsing table manually
    parsing_table.clear();
    parsing_table['A']['b'].push_back("bA");
    parsing_table['A']['a'].push_back("aA");
    parsing_table['A']['c'].push_back("cA");
    parsing_table['A']['d'].push_back("dA");
    parsing_table['A']['e'].push_back("eA");
    parsing_table['A']['f'].push_back("fA");
    parsing_table['A']['g'].push_back("gA");
    parsing_table['A']['h'].push_back("hA");
    parsing_table['A']['i'].push_back("iA");
    parsing_table['A']['j'].push_back("jA");
    parsing_table['A']['k'].push_back("kA");
    parsing_table['A']['l'].push_back("lA");
    parsing_table['A']['m'].push_back("mA");
    parsing_table['A']['n'].push_back("nA");
    parsing_table['A']['o'].push_back("oA");
    parsing_table['A']['p'].push_back("pA");
    parsing_table['A']['q'].push_back("qA");
    parsing_table['A']['r'].push_back("rA");
    parsing_table['A']['s'].push_back("sA");
    parsing_table['A']['t'].push_back("tA");
    parsing_table['A']['u'].push_back("uA");
    parsing_table['A']['v'].push_back("vA");
    parsing_table['A']['w'].push_back("wA");
    parsing_table['A']['x'].push_back("xA");
    parsing_table['A']['y'].push_back("yA");
    parsing_table['A']['z'].push_back("zA");
    parsing_table['A']['='].push_back("=C");
    parsing_table['A'][' '].push_back(" B");
    parsing_table['B'][' '].push_back(" B");
    parsing_table['B']['='].push_back("=C");
    parsing_table['C'][' '].push_back(" C");
    parsing_table['C']['0'].push_back("0D");
    parsing_table['C']['1'].push_back("1D");
    parsing_table['C']['2'].push_back("2D");
    parsing_table['C']['3'].push_back("3D");
    parsing_table['C']['4'].push_back("4D");
    parsing_table['C']['5'].push_back("5D");
    parsing_table['C']['6'].push_back("6D");
    parsing_table['C']['7'].push_back("7D");
    parsing_table['C']['8'].push_back("8D");
    parsing_table['C']['9'].push_back("9D");
    parsing_table['D']['0'].push_back("0D");
    parsing_table['D']['1'].push_back("1D");
    parsing_table['D']['2'].push_back("2D");
    parsing_table['D']['3'].push_back("3D");
    parsing_table['D']['4'].push_back("4D");
    parsing_table['D']['5'].push_back("5D");
    parsing_table['D']['6'].push_back("6D");
    parsing_table['D']['7'].push_back("7D");
    parsing_table['D']['8'].push_back("8D");
    parsing_table['D']['9'].push_back("9D");
    parsing_table['D'][ending_symbol].push_back(epsilon);
    parsing_table['D'][' '].push_back(" E");
    parsing_table['E'][' '].push_back(" E");
    parsing_table['E'][ending_symbol].push_back(epsilon);
}

//Important helper function needed it should read grammar rules prerecorded in a file called grammar.txt and fill them into the parsing table directly
    // it shoud be able to read the format given in the comment bellow

//Important helper function needed should record the grammar rules in the file called grammar.txt from user input in this format
 //starting symbol
 //vn  vt  string
 // in the end of the file there always shoold be the string YOLO to indicate end of file or you can use EOF

//fills the parsing table using first and follow sets when mode mode 1 is chosen
void fill_table2()
{
    
    vector<pair<char, vector<string>>> rules;
    
    cout<<"to use your grammar write 1 \nto use ghaith's grammar write 2"<<endl;
    int x;
    cin>>x;
    cin.ignore();
    if(x==1)
    input_grammar(rules);


    // enter the starting symbol in your language ( your language must be deterministic and have its left recursion elemenated)
   // starting_symbol = 'A';
    // enter the lhs then the rhs of your rules (when you want something to go to epsilon write epsilon) write 0 when you are done
    if(x==2){
        rules =
        {pair<char, vector<string>>('A', vector<string>{"aA", "bA", "cA", "dA", "fA", "eA", "gB"}),
            pair<char, vector<string>>('B', vector<string>{" B", "=C"}),
            pair<char, vector<string>>('C', vector<string>{" C", "1D", "2D", "3D", "4D", "5D"}),
            pair<char, vector<string>>('D', vector<string>{"1", "2", "3", "4", "5", "7"})};
        
        starting_symbol = 'A';
    }
    
    
    
    // I need function to take input and put it into rules
    for (int i = 0; i < (int)rules.size(); i++)
    {
        for (auto j : rules[i].second)
            production_rules[rules[i].first].push_back(j);
    }

    Vns.push_back(starting_symbol);
    for (auto i : production_rules)
    {
        if (i.first == starting_symbol)
            continue;
        Vns.push_back(i.first);
    }
    fill_remainingVns();
    eleminateLeftRecursion();
    for (int i = 0; i < (int)Vns.size(); i++)
    {
        first(Vns[i]);
    }
    follow();

    for (auto i : firstmap)
    {
        char lhs = i.first;
        for (auto symbol : i.second)
        {
            if (symbol == epsilon)
                continue;

            for (auto d : production_rules[lhs])
            {
                if (d == epsilon)
                    continue;
                vector<string> firstright = vector<string>();
                int ind = 0;
                bool hasepsilon = 0;
                do
                {

                    hasepsilon = mergeInFirst(firstright, first(d[ind]));
                    ind++;

                } while (hasepsilon && ind < (int)d.size());
                bool con = contains(firstright, symbol);
                if (con)
                {
                    parsing_table[lhs][symbol[0]].push_back(d);
                    continue;
                }
            }
        }
    }

    for (auto j : followmap)
    {
        char lhs = j.first;
        if (find(firstmap[lhs].begin(), firstmap[lhs].end(), epsilon) == firstmap[lhs].end())
            continue;

        for (string rhs : j.second)
        {
            parsing_table[lhs][rhs[0]].push_back(epsilon);
        }
    }

    for (char Vn : Vns)
    {
        vector<string> rule3 = intersect(firstmap[Vn], followmap[Vn]);
        for (auto j : rule3)
        {
            parsing_table[Vn][j[0]].push_back(epsilon);
        }
    }
    for (auto Vn : Vns)
    {
        for (auto cell : parsing_table[Vn])
        {
            cell.second = rep_away(cell.second);
        }
    }
}

// abcd  = 12e324
int main()
{
    string input;
    // fill the table parsing of your grammar manually or using a first and follow program
    fill_table2();
    // input your grammar in one line
    //day is never finished... master sent me working ...someday master set me free...
    // get input as line of text

    cout << "speak the language :" << endl;
    while (getline(cin, input))
    {
        queue<char> start_queue;
        stack<char> start_stack;
        for (int i = 0; i < (int)input.size(); i++)
        {
            start_queue.push(tolower(input[i]));
        }
        clean();

        start_queue.push(ending_symbol);
        start_stack.push(ending_symbol);
        start_stack.push(starting_symbol);
        buffer.push(start_queue);
        stackOfCheck.push(start_stack);
        // this parser works with not LL1 but has exponentional time if there are a lot of branches
        bool correct = 0;
        while (!stackOfCheck.empty())
        {
            // we get the stack and queue currently being worked on
            stack<char> cur_stack = stackOfCheck.top();
            stackOfCheck.pop();
            queue<char> cur_queue = buffer.top();
            buffer.pop();
            // if both are empty this path is correct so the grammar is correct
            if (cur_stack.size() == cur_queue.size() && cur_stack.size() == 0)
            {
                cout << "success" << endl;
                correct = 1;
                break;
            }
            // if both top and first letter are equal pop and advance
            else if (cur_stack.top() == cur_queue.front())
            {
                cur_stack.pop();
                cur_queue.pop();
                stackOfCheck.push(cur_stack);
                buffer.push(cur_queue);
                continue;
            }
            // if the stack has no elements and the queue still has elements then you chose the wrong rule or syntax error , sooo we try to back up
            if (cur_stack.size() == 0)
            {
                continue;
            }
            // is the entry empty
            auto Table_entry = parsing_table[cur_stack.top()].find(cur_queue.front());
            if (Table_entry == parsing_table[cur_stack.top()].end())
                continue;
            else
            { // if there is something in that entry we send all the rules to stack of our work
                vector<string> options = Table_entry->second;
                //char cur_Vn = cur_stack.top();
                cur_stack.pop();
                for (string option : options)
                {
                    int option_size =(int) option.size();
                    for (int i = option_size - 1; i >= 0; i--)
                    {
                        cur_stack.push(option[i]);
                    }
                    stackOfCheck.push(cur_stack);
                    buffer.push(cur_queue);
                    for (int i = option_size; i > 0; i--)
                    {
                        cur_stack.pop();
                    }
                }
            }
        }
        if (!correct)
            cout << "Syntax Error" << endl;
    }

    return 0;
}

