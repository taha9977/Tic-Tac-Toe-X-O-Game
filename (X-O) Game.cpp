#include <iostream>
#include <vector>
#include <string>
#include <cstdlib>
#include <ctime>
#include <cctype>
#include <limits>

using namespace std;

class Board {
private:
    char grid[3][3];

public:
    Board() {
        reset();
    }

    void reset() {
        char num = '1';
        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                grid[i][j] = num++;
            }
        }
    }

    void display() const {
        cout << "\n";
        for (int i = 0; i < 3; i++) {
            cout << " ";
            for (int j = 0; j < 3; j++) {
                cout << grid[i][j];
                if (j < 2) cout << " | ";
            }
            cout << "\n";
            if (i < 2) cout << "---+---+---\n";
        }
        cout << "\n";
    }

    bool isValidMove(int pos) const {
        if (pos < 1 || pos > 9) return false;
        int r = (pos - 1) / 3;
        int c = (pos - 1) % 3;
        return grid[r][c] != 'X' && grid[r][c] != 'O';
    }

    bool placeMark(int pos, char sym) {
        if (!isValidMove(pos)) return false;
        int r = (pos - 1) / 3;
        int c = (pos - 1) % 3;
        grid[r][c] = sym;
        return true;
    }

    void undoMove(int pos) {
        int r = (pos - 1) / 3;
        int c = (pos - 1) % 3;
        grid[r][c] = '0' + pos;
    }

    bool checkWin(char sym) const {
        for (int i = 0; i < 3; i++) {
            if (grid[i][0] == sym && grid[i][1] == sym && grid[i][2] == sym) return true;
            if (grid[0][i] == sym && grid[1][i] == sym && grid[2][i] == sym) return true;
        }
        if (grid[0][0] == sym && grid[1][1] == sym && grid[2][2] == sym) return true;
        if (grid[0][2] == sym && grid[1][1] == sym && grid[2][0] == sym) return true;
        return false;
    }

    bool isFull() const {
        for (int i = 1; i <= 9; i++) {
            if (isValidMove(i)) return false;
        }
        return true;
    }
};

class Strategy {
public:
    virtual int determineMove(Board& board, char aiSym, char oppSym) = 0;
    virtual ~Strategy() {}
};

class RandomStrategy : public Strategy {
public:
    int determineMove(Board& board, char aiSym, char oppSym) override {
        vector<int> available;
        for (int i = 1; i <= 9; i++) {
            if (board.isValidMove(i)) {
                available.push_back(i);
            }
        }
        int idx = rand() % available.size();
        return available[idx];
    }
};

class MediumStrategy : public Strategy {
public:
    int determineMove(Board& board, char aiSym, char oppSym) override {
        for (int i = 1; i <= 9; i++) {
            if (board.isValidMove(i)) {
                board.placeMark(i, aiSym);
                if (board.checkWin(aiSym)) {
                    board.undoMove(i);
                    return i;
                }
                board.undoMove(i);
            }
        }

        for (int i = 1; i <= 9; i++) {
            if (board.isValidMove(i)) {
                board.placeMark(i, oppSym);
                if (board.checkWin(oppSym)) {
                    board.undoMove(i);
                    return i;
                }
                board.undoMove(i);
            }
        }

        vector<int> available;
        for (int i = 1; i <= 9; i++) {
            if (board.isValidMove(i)) {
                available.push_back(i);
            }
        }
        return available[rand() % available.size()];
    }
};

class MinimaxStrategy : public Strategy {
private:
    int minimax(Board& board, int depth, bool isMax, char aiSym, char oppSym) {
        if (board.checkWin(aiSym)) return 10 - depth;
        if (board.checkWin(oppSym)) return depth - 10;
        if (board.isFull()) return 0;

        if (isMax) {
            int best = -1000;
            for (int i = 1; i <= 9; i++) {
                if (board.isValidMove(i)) {
                    board.placeMark(i, aiSym);
                    int val = minimax(board, depth + 1, false, aiSym, oppSym);
                    board.undoMove(i);
                    if (val > best) best = val;
                }
            }
            return best;
        }
        else {
            int best = 1000;
            for (int i = 1; i <= 9; i++) {
                if (board.isValidMove(i)) {
                    board.placeMark(i, oppSym);
                    int val = minimax(board, depth + 1, true, aiSym, oppSym);
                    board.undoMove(i);
                    if (val < best) best = val;
                }
            }
            return best;
        }
    }
public:
    int determineMove(Board& board, char aiSym, char oppSym) override {
        int bestVal = -1000;
        int bestMove = -1;

        for (int i = 1; i <= 9; i++) {
            if (board.isValidMove(i)) {
                board.placeMark(i, aiSym);
                int moveVal = minimax(board, 0, false, aiSym, oppSym);
                board.undoMove(i);

                if (moveVal > bestVal) {
                    bestMove = i;
                    bestVal = moveVal;
                }
            }
        }
        return bestMove;
    }
};

class Player {
protected:
    char symbol;
    string name;

public:
    Player(char sym, string n) : symbol(sym), name(n) {}
    virtual int chooseMove(Board& board) = 0;

    char getSymbol() const {
        return symbol;
    }

    string getName() const {
        return name;
    }

    virtual ~Player() {}
};

class HumanPlayer : public Player {
public:
    HumanPlayer(char sym, string n) : Player(sym, n) {}

    int chooseMove(Board& board) override {
        int pos;
        while (true) {
            cout << name << " (" << symbol << "), enter position (1-9): ";
            if (!(cin >> pos)) {
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cout << "Invalid input. Try again.\n";
                continue;
            }
            if (board.isValidMove(pos)) {
                return pos;
            }
            cout << "Spot taken or out of range. Try again.\n";
        }
    }
};

class ComputerPlayer : public Player {
private:
    Strategy* strategy;
    char opponentSymbol;

public:
    ComputerPlayer(char sym, char oppSym, Strategy* strat)
        : Player(sym, "Computer"), opponentSymbol(oppSym), strategy(strat) {
    }

    void setStrategy(Strategy* strat) {
        if (strategy != NULL) delete strategy;
        strategy = strat;
    }

    int chooseMove(Board& board) override {
        cout << "Computer (" << symbol << ") is thinking...\n";
        return strategy->determineMove(board, symbol, opponentSymbol);
    }

    ~ComputerPlayer() {
        delete strategy;
    }
};

class Game {
private:
    Board board;
    Player* player1;
    Player* player2;
    int scoreP1;
    int scoreP2;
    int draws;

    void clearPlayers() {
        if (player1 != NULL) {
            delete player1;
            player1 = NULL;
        }
        if (player2 != NULL) {
            delete player2;
            player2 = NULL;
        }
    }
public:
    Game() {
        player1 = NULL;
        player2 = NULL;
        scoreP1 = 0;
        scoreP2 = 0;
        draws = 0;
    }

    ~Game() {
        clearPlayers();
    }

    void setup() {
        clearPlayers();
        scoreP1 = 0;
        scoreP2 = 0;
        draws = 0;

        int mode;
        cout << "=== Tic-Tac-Toe ===\n";
        cout << "1. Player vs Player\n";
        cout << "2. Player vs Computer\n";
        cout << "Choose mode (1 or 2): ";
        cin >> mode;

        char p1Sym;
        cout << "Choose symbol for Player 1 (X or O): ";
        cin >> p1Sym;
        p1Sym = toupper(p1Sym);
        if (p1Sym != 'X' && p1Sym != 'O') p1Sym = 'X';
        char p2Sym = (p1Sym == 'X') ? 'O' : 'X';

        if (mode == 1) {
            player1 = new HumanPlayer(p1Sym, "Player 1");
            player2 = new HumanPlayer(p2Sym, "Player 2");
        }
        else {
            int diff;
            cout << "Choose Difficulty: 1. Easy | 2. Medium | 3. Hard: ";
            cin >> diff;

            Strategy* strat = NULL;
            if (diff == 1) {
                strat = new RandomStrategy();
            }
            else if (diff == 2) {
                strat = new MediumStrategy();
            }
            else {
                strat = new MinimaxStrategy();
            }

            int first;
            cout << "Who starts first? 1. You | 2. Computer: ";
            cin >> first;

            if (first == 1) {
                player1 = new HumanPlayer(p1Sym, "You");
                player2 = new ComputerPlayer(p2Sym, p1Sym, strat);
            }
            else {
                player1 = new ComputerPlayer(p2Sym, p1Sym, strat);
                player2 = new HumanPlayer(p1Sym, "You");
            }
        }
    }

    void playRound() {
        board.reset();
        Player* current = player1;

        while (true) {
            board.display();
            int move = current->chooseMove(board);
            board.placeMark(move, current->getSymbol());

            if (board.checkWin(current->getSymbol())) {
                board.display();
                cout << current->getName() << " (" << current->getSymbol() << ") wins!\n";
                if (current == player1) scoreP1++;
                else scoreP2++;
                break;
            }

            if (board.isFull()) {
                board.display();
                cout << "It's a draw!\n";
                draws++;
                break;
            }

            current = (current == player1) ? player2 : player1;
        }

        cout << "\nScore -> " << player1->getName() << ": " << scoreP1
            << " | " << player2->getName() << ": " << scoreP2
            << " | Draws: " << draws << "\n";
    }

    void run() {
        setup();
        int choice;
        while (true) {
            playRound();
            cout << "\n1. New Round\n";
            cout << "2. Reset Score & Settings\n";
            cout << "3. Exit\n";cout << "Select option: ";
            cin >> choice;

            if (choice == 1) {
                continue;
            }
            else if (choice == 2) {
                setup();
            }
            else {
                break;
            }
        }
    }
};

int main() {
    srand(static_cast<unsigned int>(time(0)));
    Game game;
    game.run();
    return 0;
}