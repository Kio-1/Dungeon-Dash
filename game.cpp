#include <iostream>
#include <vector>
#include <map>
#include <string>
#include <fstream> // Required for file handling (ifstream)
#include <conio.h> // Required for _getch() (keyboard input without pressing Enter)
#include <chrono>  // Required for the in-game timer
using namespace std;

void display_header()
{
    cout << "\033[H"; // Moves cursor to top-left instead of clearing screen (prevents flickering)
    cout << "==================================================================================" << endl;
    cout << "  _____  _    _ _   _  _____ ______ ____  _   _     _____           _____ _    _" << endl;
    cout << " |  __ \\| |  | | \\ | |/ ____|  ____/ __ \\| \\ | |   |  __ \\   /\\    / ____| |  | |" << endl;
    cout << " | |  | | |  | |  \\| | |  __| |__ | |  | |  \\| |   | |  | | /  \\  | (___ | |__| |" << endl;
    cout << " | |  | | |  | | . ` | | |_ |  __|| |  | | . ` |   | |  | |/ /\\ \\  \\___ \\|  __  |" << endl;
    cout << " | |__| | |__| | |\\  | |__| | |___| |__| | |\\  |   | |__| / ____ \\ ____) | |  | |" << endl;
    cout << " |_____/ \\____/|_| \\_|\\_____|______\\____/|_| \\_|   |_____/_/    \\_\\_____/|_|  |_|" << endl;
    cout << "\n                                    V 2 . 0" << endl;
    cout << "==================================================================================" << endl;
}

class Player;

// ==========================================
// CLASS: Maze
// Purpose: Handles file loading, grid rendering, the timer, and teleporter data
// ==========================================
class Maze
{
public:
    vector<string> grid;
    int rows = 0;
    chrono::steady_clock::time_point startTime;
    string level;
    bool timerActive = false;

    // Maps a level file to its teleporter pairs: {{trigger_x, trigger_y}, {dest_x, dest_y}}
    map<string, map<pair<int, int>, pair<int, int>>> teleports = {
        // LEVEL 1
        {"levels/level_1.txt", {{{15, 49}, {17, 17}}, {{17, 17}, {15, 49}}}},
        {"levels/level_2.txt", {{{1, 1}, {14, 35}}, {{14, 35}, {1, 1}}, {{12, 32}, {18, 26}}, {{18, 26}, {12, 32}}}}};

    void startTimer()
    {
        if (!timerActive)
        {
            startTime = chrono::steady_clock::now();
            timerActive = true;
        }
    }

    int getTime()
    {
        if (!timerActive)
            return 0;
        auto now = chrono::steady_clock::now();
        return chrono::duration_cast<chrono::seconds>(now - startTime).count();
    }

    // Reads the .txt file and converts it into a 2D vector (grid)
    bool loadLevel(string filename)
    {
        grid.clear();
        timerActive = false;
        ifstream file(filename);
        level = filename;
        if (!file.is_open())
            throw string("File System Error: Could not find " + filename);

        string line;
        while (getline(file, line))
        {
            grid.push_back(line);
        }

        rows = grid.size();
        file.close();

        if (rows == 0)
        {
            throw string("Corruption Error: " + filename + " appears to be empty.");
        }
        return true;
    }

    // Helper wrapper for loadLevel with basic error catching
    bool load(Maze &dungeon, string f)
    {
        if (!dungeon.loadLevel(f))
        {
            cout << "Critical Error: Cannot find level.txt." << endl;
            _getch();
            return false;
        }
        return true;
    }

    void display(Player &hero);
};

// ==========================================
// CLASS: Player
// Purpose: Handles player coordinates, movement logic, and map collisions
// ==========================================
class Player
{
public:
    string name;
    Player(string n) { name = n; }
    int lives = 3;
    int x, y;   // Current row and column
    int xI, yI; // Initial starting coordinates (spawn point)

    // Scans the loaded map to find the 'O' character and sets it as the spawn point
    bool findStart(Maze &m)
    {
        for (int i = 0; i < m.rows; i++)
        {
            for (int j = 0; j < (int)m.grid[i].length(); j++)
            {
                if (m.grid[i][j] == 'O')
                {
                    x = i;
                    y = j;
                    xI = x;
                    yI = y;
                    cout << "(" << x << "," << y << ")";
                    return true;
                }
            }
        }
        throw string("Map Integrity Error: No starting position ('O') found in level file.");
    }

    // Core Gameplay Logic: Checks input, calculates next move, and handles collisions
    bool move(char input, Maze &m)
    {
        int targetX = x;
        int targetY = y;

        // Maps WASD keys to row/col coordinate changes
        static map<char, pair<int, int>> controls =
            {
                {'w', {-1, 0}},
                {'W', {-1, 0}},
                {'s', {1, 0}},
                {'S', {1, 0}},
                {'a', {0, -1}},
                {'A', {0, -1}},
                {'d', {0, 1}},
                {'D', {0, 1}},
            };

        if (controls.count(input))
            m.startTimer();

        auto offset = controls[input];
        targetX += offset.first;
        targetY += offset.second;

        if (input == 27) // 27 is the ASCII code for ESC
        {
            cout << "\nQuitting game..";
            return false;
        }

        // Ensures the player doesn't walk outside the bounds of the vector
        if (targetX >= 0 && targetX < m.rows && targetY >= 0 && targetY < (int)m.grid[targetX].length())
        {
            char obstacle = m.grid[targetX][targetY];

            // 1. Move into empty space
            if (obstacle == ' ')
            {
                // Leaves a 'T' behind if the player was standing on a teleporter
                if (m.teleports.count(m.level) && m.teleports[m.level].count({x, y}))
                    m.grid[x][y] = 'T';
                else
                    m.grid[x][y] = ' ';

                x = targetX;
                y = targetY;
                m.grid[x][y] = 'O';
            }
            // 2. Win condition
            else if (obstacle == 'E')
                return Win();
            // 3. Hazard condition
            else if (obstacle == 'X')
                Trap(m);
            // 4. Teleport condition
            else if (obstacle == 'T')
                Teleport(m, targetX, targetY);
        }
        return true;
    }

    bool Win()
    {
        cout << "\n[EX]ELLENT JOB! YOU ESCAPED THE DUNGEON!" << endl;
        cout << " Press any key to return to the Main Menu..." << endl;
        _getch();
        return false;
    }

    void Trap(Maze &m)
    {
        m.grid[x][y] = ' ';
        x = xI; // Reset to initial X
        y = yI; // Reset to initial Y
        m.grid[x][y] = 'O';
        lives--;
    }

    void Teleport(Maze &m, int tX, int tY)
    {
        // Safety check: ensure the coordinates exist in the map before teleporting
        if (m.teleports.count(m.level) && m.teleports[m.level].count({tX, tY}))
        {
            m.grid[x][y] = ' ';

            pair<int, int> destination = m.teleports[m.level][{tX, tY}];
            x = destination.first;
            y = destination.second;

            m.grid[x][y] = 'O';
        }
        else
        {
            cout << "Teleport coordinates not found!" << endl;
            _getch();
        }
    }
};

// Renders the current state of the grid to the console
void Maze::display(Player &hero)
{
    if (hero.lives == 0)
    {
        cout << "\nNo lives left..YOU DIED   (Skill issue)";
        _getch();
        exit(0);
    }
    cout << "\033[H";
    display_header();
    cout << "\n";
    for (const string &row : grid)
    {
        cout << row << endl;
    }
    cout << "[ GOAL: REACH 'E' ]   [ TIME: " << getTime() << "s]   " << "[Lives left: " << hero.lives << "]" << endl;
    cout << "----------------------------------------------------------" << endl;
    cout << "\n[ HOW TO PLAY ]" << endl;
    cout << "MOVE: USE A-W-S-D | TRAP: 'X' (Sends you back!) | ESC: Quit" << endl;
}

// ==========================================
// MENU CLASS
// Purpose: Handles UI routing and level selection logic
// ==========================================
class Menu
{
public:
    map<int, string> levels = {
        {1, "The Tutorial (Very Easy)"},
        {2, "Crossings    (Easy)"},
        {3, "The Spiral   (Easy)"},
        {4, "The Zig-Zag  (Easy)"},
        {5, "Risk vs Reward (Easy)"},
        {6, "Minefield    (Medium)"},
        {7, "Tight Squeeze (Medium)"},
        {8, "Blind Alleys (Medium)"},
        {9, "The Gauntlet (Medium)"},
        {10, "Final Dash   (Hard)"}};

    Maze *dungeon;

    // Main UI Router for the Player
    bool main(char input, Maze &m, Player &hero)
    {
        dungeon = &m;
        if (input == '1')
        {
            system("cls");
            display_header();
            cout << "\n==========================================" << "\n";
            cout << "\033[1m" << "             SELECT LEVEL" << "\033[0m" << "\n";
            cout << "==========================================" << endl;
            for (const auto &[lvl, diff] : levels)
            {
                cout << "Level " << lvl << ":" << diff << endl;
            }
            cout << endl;
            string lvl;
            cin >> lvl;
            return play_level(lvl);
        }

        else if (input == '2')
        {
            cout << "\n\033[1;33m [ GAME MANUAL ] \033[0m" << endl;
            cout << "---------------------------------------------------------------------------------" << endl;
            cout << "\n 1. OBJECTIVE:" << endl;
            cout << "    Navigate your character ('O') through the maze to reach the Exit ('E')." << endl;
            cout << "\n 2. CONTROLS:" << endl;
            cout << "    - Use the keys W-A-S-D to move." << endl;
            cout << "    - Press 'ESC' at any time during gameplay to quit to desktop." << endl;
            cout << "\n 3. HAZARDS & LIVES:" << endl;
            cout << "    - 'X' are BOMB traps. Hitting one will send you back to the start." << endl;
            cout << "    - Each time you hit a trap, you lose 1 LIFE." << endl;
            cout << "    - If your lives drop to 0, the game ends immediately." << endl;
            cout << "\n 4. SCORING:" << endl;
            cout << "    - Your time is tracked in seconds. Try to find the fastest route!" << endl;
            cout << "\n---------------------------------------------------------------------------------" << endl;
            cout << " Press any key to return to the main menu..." << endl;
            _getch();
        }

        else if (input == '3')
        {
            string feedback;
            cout << "\nWhat do you wanna say? We take feedback very seriously :)\n";
            getline(cin >> ws, feedback);
            ofstream outFile("Comments.txt", ios::app); // Append mode
            if (outFile.is_open())
            {
                outFile << hero.name << ": " << feedback << endl;
                outFile.close();
                cout << "\nThankyou for your comments :D";
                _getch();
            }
            else
            {
                cout << "\nError: could'nt open file..";
            }
            return false;
        }

        else if (input == '4' || input == 27)
        {
            cout << "\nExiting game...";
            _getch();
            exit(0);
        }
        return false;
    }

    // Explicitly routes the user's string input to the correct file
    bool play_level(string input)
    {
        bool success = false;
        if (input == "1")
            success = dungeon->load(*dungeon, "levels/level_1.txt");
        if (input == "2")
            success = dungeon->load(*dungeon, "levels/level_2.txt");
        if (input == "3")
            success = dungeon->load(*dungeon, "levels/level_3.txt");
        if (input == "4")
            success = dungeon->load(*dungeon, "levels/level_4.txt");
        if (input == "5")
            success = dungeon->load(*dungeon, "levels/level_5.txt");
        if (input == "6")
            success = dungeon->load(*dungeon, "levels/level_6.txt");
        if (input == "7")
            success = dungeon->load(*dungeon, "levels/level_7.txt");
        if (input == "8")
            success = dungeon->load(*dungeon, "levels/level_8.txt");
        if (input == "9")
            success = dungeon->load(*dungeon, "levels/level_9.txt");
        if (input == "10")
            success = dungeon->load(*dungeon, "levels/level_10.txt");
        return success;
    }
};

// ==========================================
// MAIN FUNCTION (The Application Entry Point)
// ==========================================
int main()
{

    // THE MASTER LOOP: Ensures the app keeps running until forcibly exited
    while (true)
    {
        string answer = "";
        string name = "";
        Menu m;

        cout << "What's Your name dear user? ";
        cin >> name;

        // 2. PLAYER SESSION FLOW

        Player hero(name);
        Maze dungeon;

        while (true)
        {
            bool isGameRunning = false;

            // Displays the Menu until the user selects a valid level
            while (!isGameRunning)
            {
                try
                {
                    system("cls");
                    display_header();
                    cout << "[PLAYER: " << hero.name << "]\n\n";
                    cout << "Hello " << hero.name << "! Ready to roll?\n";
                    cout << "1.Play\n2.How to play\n3.Leave a review!\n4.Exit (esc)\n";
                    char key = _getch();
                    if (m.main(key, dungeon, hero))
                    {
                        if (hero.findStart(dungeon))
                            isGameRunning = true; // Transition to gameplay loop
                    }
                }
                catch (string error)
                {
                    system("cls");
                    cout << "\033[1;31m[CRITICAL ERROR]\033[0m " << error << endl;
                    cout << "Press any key to return to menu...";
                    _getch();
                }
            }

            // Actively renders the maze and waits for input
            while (isGameRunning)
            {
                dungeon.display(hero);
                isGameRunning = hero.move(_getch(), dungeon);
            }
            hero.lives = 3; // Reset lives when returning to menu after a win or quit
        }
    }
    return 0;
}