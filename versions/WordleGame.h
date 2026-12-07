//Head file of 
#ifndef WORDLE_GAME_H
#define WORDLE_GAME_H

#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <random>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <cctype>

using namespace std;

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

// ==================== Color Clas ====================
enum class Color {
    GREEN,   
    YELLOW,  
    GRAY,    
    RESET
};

// ==================== Game Mode ====================
enum class GameMode {
    ENGLISH_5,      
    CHINESE_10,     
    CHINESE_14      
};

// ==================== Character Feedback ====================
struct CharFeedback {
    wchar_t character;
    Color color;
};

// ==================== Game Result ====================
struct GameResult {
    bool won;
    int attempts;
    string answer;
    vector<vector<CharFeedback>> history;
};

// ==================== EnglishWordle Mode ====================
class EnglishWordle {
private:
    vector<string> possibleAnswers;
    vector<string> possibleGuesses;
    string answer;
    int maxAttempts;
    int currentAttempt;
    vector<vector<CharFeedback>> guessHistory;
    
    void loadWordLists();
    string toLower(const string& str);
    bool isValidWord(const string& word);
    vector<CharFeedback> checkGuess(const string& guess);
    
public:
    EnglishWordle();
    void newGame();
    bool makeGuess(const std::string& guess);
    void displayBoard();
    bool isGameOver();
    bool hasWon();
    string getAnswer() const { return answer; }
    vector<std::vector<CharFeedback>> getHistory() const { return guessHistory; }
    int getRemainingAttempts() const { return maxAttempts - currentAttempt; }
    void autoSolve();
};

// ==================== Chinese Wordle Mode ====================
class ChineseWordle {
private:
    vector<std::string> poems;
    string answer;
    int targetLength;
    int maxAttempts;
    int currentAttempt;
    vector<vector<CharFeedback>> guessHistory;
    
    void loadPoems();
    string selectRandomPoem(int length);
    vector<CharFeedback> checkGuess(const string& guess);
    bool isValidPoemLine(const string& line);
    string normalizeChinese(const string& str);
    
public:
    ChineseWordle(int length);
    void newGame();
    bool makeGuess(const string& guess);
    void displayBoard();
    bool isGameOver();
    bool hasWon();
    std::string getAnswer() const { return answer; }
    std::vector<std::vector<CharFeedback>> getHistory() const { return guessHistory; }
    void autoSolve();
};

// ==================== Wordle Game Controller ====================
class WordleGameController {
private:
    GameMode currentMode;
    EnglishWordle* englishGame;
    ChineseWordle* chineseGame10;
    ChineseWordle* chineseGame14;
    
    void setColor(Color color);
    void displayWelcomeMessage();
    void displayMenu();
    void playEnglishMode();
    void playChinese10Mode();
    void playChinese14Mode();
    
public:
    WordleGameController();
    ~WordleGameController();
    void run();
};

#endif