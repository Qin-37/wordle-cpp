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
#include <cstring>

using namespace std;
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

// ==================== Color Class ====================
enum class Color {
    GREEN,
    YELLOW,
    GRAY,
    RESET
};

// ==================== Character Feedback ====================
struct CharFeedback {
    string character;
    Color color;
};

// ==================== Color Setting ====================
void setColorGlobal(Color color) {
#ifdef _WIN32
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    switch(color) {
        case Color::GREEN:
            SetConsoleTextAttribute(hConsole, 10);
            break;
        case Color::YELLOW:
            SetConsoleTextAttribute(hConsole, 14);
            break;
        case Color::GRAY:
            SetConsoleTextAttribute(hConsole, 8);
            break;
        case Color::RESET:
            SetConsoleTextAttribute(hConsole, 7);
            break;
    }
#else
    switch(color) {
        case Color::GREEN:
            cout << "\033[32m";
            break;
        case Color::YELLOW:
            cout << "\033[33m";
            break;
        case Color::GRAY:
            cout << "\033[90m";
            break;
        case Color::RESET:
            cout << "\033[0m";
            break;
    }
#endif
}

// ==================== EnglishWordle ====================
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
    bool makeGuess(const string& guess);
    void displayBoard();
    bool isGameOver();
    bool hasWon();
    string getAnswer() const { return answer; }
    vector<vector<CharFeedback>> getHistory() const { return guessHistory; }
    int getRemainingAttempts() const { return maxAttempts - currentAttempt; }
    void autoSolve();
};

// ==================== ChineseWordle ====================
class ChineseWordle {
private:
    vector<string> poems;
    string answer;
    int targetLength;
    int maxAttempts;
    int currentAttempt;
    vector<vector<CharFeedback>> guessHistory;
    int hintLevel;
    
    void loadPoems();
    string selectRandomPoem(int length);
    vector<CharFeedback> checkGuess(const string& guess);
    bool isValidPoemLine(const string& line);
    string extractChinese(const string& str) const;
    int getChineseLength(const string& str) const;
    vector<string> splitChinese(const string& str) const;
    
public:
    ChineseWordle(int length);
    void newGame();
    bool makeGuess(const string& guess);
    void displayBoard();
    bool isGameOver();
    bool hasWon();
    void autoSolve();
    string getAnswer() const { return answer; }
    vector<vector<CharFeedback>> getHistory() const { return guessHistory; }
    int getTargetLength() const { return targetLength; }
    
    string getFirstCharacter() const;
    string getHint();
    void resetHintLevel() { hintLevel = 0; }
};

// ==================== WordleGameController ====================
class WordleGameController {
private:
    EnglishWordle* englishGame;
    ChineseWordle* chineseGame10;
    ChineseWordle* chineseGame14;
    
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

// ======================================================================
// ==================== EnglishWordle Implementation ====================
// ======================================================================

EnglishWordle::EnglishWordle() : maxAttempts(6), currentAttempt(0) {
    loadWordLists();
}

// ==================== Tramsfer to lowercase ====================

string EnglishWordle::toLower(const string& str) {
    string result = str;
    transform(result.begin(), result.end(), result.begin(), ::tolower);
    return result;
}

// ==================== Loading Possible Answers ====================
//1.Answers
    void EnglishWordle::loadWordLists() {
    ifstream answerFile("possible_answer.txt");
    if (answerFile.is_open()) {
        string word;
        while (getline(answerFile, word)) {
            if (!word.empty() && word.length() == 5) {
                possibleAnswers.push_back(toLower(word));
            }
        }
        answerFile.close();
    }
    //2.Guesses
    ifstream guessFile("possible_guess.txt");
    if (guessFile.is_open()) {
        string word;
        while (getline(guessFile, word)) {
            if (!word.empty() && word.length() == 5) {
                possibleGuesses.push_back(toLower(word));
            }
        }
        guessFile.close();
    }
    //3.Possible Answers(if failed to open possible_answer.txt)
    if (possibleAnswers.empty()) {
        vector<string> defaultAnswers = {
            "apple", "brain", "crane", "delta", "eagle", "flame", "grace", 
            "heart", "image", "jolly", "kayak", "lemon", "magic", "night",
            "olive", "pilot", "quiet", "rover", "sunny", "tiger", "unity",
            "vivid", "waltz", "xenon", "young", "zebra"
        };
        possibleAnswers = defaultAnswers;
    }
    //4.Possible Answers(if failed to open possible_guess.txt)
    if (possibleGuesses.empty()) {
        possibleGuesses = possibleAnswers;
        vector<string> extraGuesses = {
            "about", "above", "actor", "acute", "admit", "adopt", "adult",
            "after", "again", "agent", "agree", "ahead", "alarm", "album"
        };
        possibleGuesses.insert(possibleGuesses.end(), extraGuesses.begin(), extraGuesses.end());
    }
}
//5.Answer Checking
bool EnglishWordle::isValidWord(const string& word) {
    string lowerWord = toLower(word);
    if (lowerWord.length() != 5) return false;
    
    for (const auto& w : possibleAnswers) {
        if (w == lowerWord) return true;
    }
    for (const auto& w : possibleGuesses) {
        if (w == lowerWord) return true;
    }
    return false;
}

// ==================== Loading Possible Answers ====================

vector<CharFeedback> EnglishWordle::checkGuess(const string& guess) {
    string lowerGuess = toLower(guess);
    vector<CharFeedback> result;
    map<char, int> answerCharCount;
    vector<bool> matched(5, false);
    
    for (char c : answer) {
        answerCharCount[c]++;
    }
    //correct character & position
    for (int i = 0; i < 5; i++) {
        if (lowerGuess[i] == answer[i]) {
            result.push_back({string(1, lowerGuess[i]), Color::GREEN});
            answerCharCount[lowerGuess[i]]--;
            matched[i] = true;
        } else {
            result.push_back({string(1, lowerGuess[i]), Color::GRAY});
        }
    }
    //correct character only
    for (int i = 0; i < 5; i++) {
        if (!matched[i] && answerCharCount[lowerGuess[i]] > 0) {
            result[i].color = Color::YELLOW;
            answerCharCount[lowerGuess[i]]--;
        }
    }
    
    return result;
}

// ==================== Game Start ====================

void EnglishWordle::newGame() {
    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<> dis(0, possibleAnswers.size() - 1);
    answer = possibleAnswers[dis(gen)];
    currentAttempt = 0;
    guessHistory.clear();
}

// ==================== Guess Start ====================
bool EnglishWordle::makeGuess(const string& guess) {
    string lowerGuess = toLower(guess);
    //1.Input Detection
    if (!isValidWord(lowerGuess)) {
        cout << "Invalid word! Please enter a valid 5-letter word." << endl;
        return false;
    }
    //2.History Guess Preservation
    vector<CharFeedback> feedback = checkGuess(lowerGuess);
    guessHistory.push_back(feedback);
    currentAttempt++;
    
    return true;
}

// ==================== Interface Display ====================

void EnglishWordle::displayBoard() {
    cout << "\n========== ENGLISH WORDLE ==========" << endl;
    cout << "Attempts remaining: " << getRemainingAttempts() << "/" << maxAttempts << endl;
    cout << "====================================" << endl;
    
    for (const auto& attempt : guessHistory) {
        cout << "  ";
        for (const auto& cf : attempt) {
            setColorGlobal(cf.color);
            cout << cf.character << " ";
            setColorGlobal(Color::RESET);
        }
        cout << endl;
    }
    
    for (int i = guessHistory.size(); i < maxAttempts; i++) {
        cout << "  _ _ _ _ _" << endl;
    }
    cout << "====================================" << endl;
}

// ==================== Game End ====================

bool EnglishWordle::isGameOver() {
    if (hasWon()) return true;
    return currentAttempt >= maxAttempts;
}

bool EnglishWordle::hasWon() {
    if (guessHistory.empty()) return false;
    
    for (const auto& cf : guessHistory.back()) {
        if (cf.color != Color::GREEN) return false;
    }
    return true;
}
// ==================== Automatic Solving ====================
void EnglishWordle::autoSolve() {
    cout << "\n=== Auto-solving English Wordle ===" << endl;
    cout << "Target word: " << answer << endl;
    //1.Initializing
    vector<string> possible = possibleAnswers;
    set<char> grayLetters;
    map<char, vector<int>> yellowLetters;
    map<char, vector<int>> greenLetters;
    //2.loop
    while (!isGameOver()) {
        if (possible.empty()) {
            cout << "No possible words found!" << endl;
            break;
        }
        //2.1 First Guess
        string guess = possible[0];
        
        cout << "Guess " << (currentAttempt + 1) << ": " << guess << endl;
        
        vector<CharFeedback> feedback = checkGuess(guess);
        guessHistory.push_back(feedback);
        currentAttempt++;
       
        for (const auto& cf : feedback) {
            setColorGlobal(cf.color);
            cout << cf.character;
            setColorGlobal(Color::RESET);
        }
        cout << endl;
        
        if (hasWon()) {
            cout << "Solved in " << currentAttempt << " attempts!" << endl;
            break;
        }
        //2.2 Gainning Feedback
        for (size_t i = 0; i < feedback.size(); i++) {
            char c = guess[i];
            switch(feedback[i].color) {
                case Color::GREEN:
                    greenLetters[c].push_back(i);
                    break;
                case Color::YELLOW:
                    yellowLetters[c].push_back(i);
                    break;
                case Color::GRAY:
                    grayLetters.insert(c);
                    break;
                default:
                    break;
            }
        }
        //2.3 Filting Possible Answews
        vector<string> newPossible;
        for (const auto& word : possible) {
            bool valid = true;
            //2.3.1 Gray
            for (char c : grayLetters) {
                if (word.find(c) != string::npos) {
                    valid = false;
                    break;
                }
            }
            if (!valid) continue;
            //2.3.2 Green
            for (const auto& [c, positions] : greenLetters) {
                for (int pos : positions) {
                    if (word[pos] != c) {
                        valid = false;
                        break;
                    }
                }
                if (!valid) break;
            }
            if (!valid) continue;
            //2.3.3 Yellow
            for (const auto& [c, positions] : yellowLetters) {
                if (word.find(c) == string::npos) {
                    valid = false;
                    break;
                }
                for (int pos : positions) {
                    if (word[pos] == c) {
                        valid = false;
                        break;
                    }
                }
                if (!valid) break;
            }
            
            if (valid) {
                newPossible.push_back(word);
            }
        }
        
        possible = newPossible;
        cout << "Remaining possibilities: " << possible.size() << endl;
    }
    
    if (!hasWon() && currentAttempt >= maxAttempts) {
        cout << "Failed to solve! The word was: " << answer << endl;
    }
}

//=======================================================================
// ==================== ChineseWordle Implementation ====================
//=======================================================================

ChineseWordle::ChineseWordle(int length) : targetLength(length), maxAttempts(20), currentAttempt(0), hintLevel(0) {
    loadPoems();
}
// ==================== Chinese Character Counting ====================
int ChineseWordle::getChineseLength(const string& str) const {
    int count = 0;
    for (size_t i = 0; i < str.length(); ) {
        unsigned char c = str[i];
        if (c >= 0x80) {
            i += 3;//each Chinese charater need 3 bits
            count++;
        } else {
            i++;
        }
    }
    return count;
}

// ==================== Splitting Sentences ====================
vector<string> ChineseWordle::splitChinese(const string& str) const {
    vector<string> result;
    for (size_t i = 0; i < str.length(); ) {
        unsigned char c = str[i];
        if (c >= 0x80 && i + 2 < str.length()) {
            result.push_back(str.substr(i, 3));
            i += 3;
        } else {
            i++;
        }
    }
    return result;
}

// ==================== Exteact Chinese Characters ====================

string ChineseWordle::extractChinese(const string& str) const {
    string result;
    for (size_t i = 0; i < str.length(); ) {
        unsigned char c = str[i];
        if (c >= 0x80 && i + 2 < str.length()) {
            result += str.substr(i, 3);
            i += 3;
        } else {
            i++;//Avoid puntuation mark
        }
    }
    return result;
}

// ==================== Loading Poems ====================

void ChineseWordle::loadPoems() {
    ifstream poemFile("poem.txt");
    if (!poemFile.is_open()) {
        cerr << "Warning: Cannot open poem.txt, using default poems." << endl;
        poems.push_back("床前明月光疑是地上霜");
        poems.push_back("举头望明月低头思故乡");
        poems.push_back("春眠不觉晓处处闻啼鸟");
        poems.push_back("夜来风雨声花落知多少");
        poems.push_back("白日依山尽黄河入海流");
        poems.push_back("欲穷千里目更上一层楼");
        return;
    }
    //1.Intialize status
    string line;
    string currentPoem = "";
    bool inPoem = false;
    //2.Input Analysis
    while (getline(poemFile, line)) {
        //2.1Empty Line
        if (line.empty() || line.find_first_not_of(" \t\r\n") == string::npos) {
            if (inPoem && !currentPoem.empty()) {
                string purePoem = extractChinese(currentPoem);
                if (!purePoem.empty() && getChineseLength(purePoem) >= 10) {
                    poems.push_back(purePoem);
                }
                currentPoem = "";
                inPoem = false;
            }
            continue;
        }
        //2.2 Title
        bool isTitleLine = false;
        if (line.length() >= 3 && line.substr(0, 3) == "卷"){
            isTitleLine = true;
        }
        
        if (isTitleLine) {
            if (inPoem && !currentPoem.empty()) {
                string purePoem = extractChinese(currentPoem);
                if (!purePoem.empty() && getChineseLength(purePoem) >= 10) {
                    poems.push_back(purePoem);
                }
                currentPoem = "";
            }
            inPoem = true;
            continue;
        }
        //2.3 Poem
        if (inPoem) {
            size_t start = line.find_first_not_of(" \t\r\n");
            if (start != string::npos) {
                size_t end = line.find_last_not_of(" \t\r\n");
                string trimmedLine = line.substr(start, end - start + 1);
                currentPoem += trimmedLine;
            }
        }
    }
    
    if (inPoem && !currentPoem.empty()) {
        string purePoem = extractChinese(currentPoem);
        if (!purePoem.empty() && getChineseLength(purePoem) >= 10) {
            poems.push_back(purePoem);
        }
    }
    
    poemFile.close();
    //3.Empty File Protection
    if (poems.empty()) {
        poems.push_back("床前明月光疑是地上霜");
        poems.push_back("举头望明月低头思故乡");
        poems.push_back("春眠不觉晓处处闻啼鸟");
        poems.push_back("夜来风雨声花落知多少");
    }
    
    cout << "Loaded " << poems.size() << " poems." << endl;
}

// ==================== Poem Selection ====================
//1. Length 
string ChineseWordle::selectRandomPoem(int length) {
    vector<string> candidates;
    for (const auto& poem : poems) {
        if (getChineseLength(poem) == length) {
            candidates.push_back(poem);
        }
    }
    
    if (candidates.empty()) {
        if (length == 10) return "床前明月光疑是地上霜";
        else return "北城击柝复欲罢东方明星亦不迟";
    }
    //2. Random Pick
    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<> dis(0, candidates.size() - 1);
    return candidates[dis(gen)];
}

// ==================== Game Start ====================
void ChineseWordle::newGame() {
    answer = selectRandomPoem(targetLength);
    currentAttempt = 0;
    guessHistory.clear();
    hintLevel = 0;
}

// ==================== Answer Detection ====================

vector<CharFeedback> ChineseWordle::checkGuess(const string& guess) {
    string normalizedGuess = extractChinese(guess);
    vector<CharFeedback> result;
    map<string, int> answerCharCount;
    //1. Answer split
    vector<string> answerChars = splitChinese(answer);
    vector<string> guessChars = splitChinese(normalizedGuess);
    //2.Length match
    if (guessChars.size() != answerChars.size()) {
        for (size_t i = 0; i < guessChars.size(); i++) {
            result.push_back({guessChars[i], Color::GRAY});
        }
        return result;
    }
    
    for (const auto& ch : answerChars) {
        answerCharCount[ch]++;
    }
    
    vector<bool> matched(answerChars.size(), false);
    //3.Initializing characters in gray
    for (size_t i = 0; i < guessChars.size(); i++) {
        if (guessChars[i] == answerChars[i]) {
            result.push_back({guessChars[i], Color::GREEN});
            answerCharCount[guessChars[i]]--;
            matched[i] = true;
        } else {
            result.push_back({guessChars[i], Color::GRAY});
        }
    }
    //3.1Yellow
    for (size_t i = 0; i < guessChars.size(); i++) {
        if (!matched[i] && answerCharCount[guessChars[i]] > 0) {
            result[i].color = Color::YELLOW;
            answerCharCount[guessChars[i]]--;
        }
    }
    
    return result;
}
//4.Input check
bool ChineseWordle::isValidPoemLine(const string& line) {
    string normalized = extractChinese(line);
    return getChineseLength(normalized) == targetLength;
}

// ==================== DisplayBoard ====================

void ChineseWordle::displayBoard() {
    string modeName = (targetLength == 10) ? "CHINESE WORDLE (10 chars)" : "CHINESE WORDLE (14 chars)";
    cout << "\n========== " << modeName << " ==========" << endl;
    cout << "Attempts remaining: " << (maxAttempts - currentAttempt) << "/" << maxAttempts << endl;
    cout << "========================================" << endl;
    
    for (const auto& attempt : guessHistory) {
        cout << "  ";
        for (const auto& cf : attempt) {
            setColorGlobal(cf.color);
            cout << cf.character;
            setColorGlobal(Color::RESET);
        }
        cout << endl;
    }
    
    for (int i = guessHistory.size(); i < maxAttempts && i < 10; i++) {
        cout << "  ";
        for (int j = 0; j < targetLength; j++) {
            cout << "_";
        }
        cout << endl;
    }
    cout << "========================================" << endl;
}

bool ChineseWordle::makeGuess(const string& guess) {
    if (!isValidPoemLine(guess)) {
        cout << "Invalid input! Please enter a " << targetLength 
                  << "-character Chinese line." << endl;
        return false;
    }
    
    vector<CharFeedback> feedback = checkGuess(guess);
    guessHistory.push_back(feedback);
    currentAttempt++;
    
    return true;
}

bool ChineseWordle::isGameOver() {
    if (hasWon()) return true;
    return currentAttempt >= maxAttempts;
}

bool ChineseWordle::hasWon() {
    if (guessHistory.empty()) return false;
    
    for (const auto& cf : guessHistory.back()) {
        if (cf.color != Color::GREEN) return false;
    }
    return true;
}

string ChineseWordle::getFirstCharacter() const {
    string purePoem = extractChinese(answer);
    if (purePoem.length() >= 3) {
        return purePoem.substr(0, 3);
    }
    return "";
}

// ==================== Hint ====================

string ChineseWordle::getHint() {
    string firstChar = getFirstCharacter();
    string pureAnswer = extractChinese(answer);
    string lastChar = "";
    if (pureAnswer.length() >= 3) {
        lastChar = pureAnswer.substr(pureAnswer.length() - 3, 3);
    }
    
    switch(hintLevel % 4) {
        case 0:
            hintLevel++;
            return "Hint: The poem line starts with '" + firstChar + "'";
        case 1: {
            hintLevel++;
            return "Hint: The poem line starts with '" + firstChar + 
                   "' and ends with '" + lastChar + "'";
        }
        case 2: {
            hintLevel++;
            return "Hint: The poem line has " + to_string(targetLength) + 
                   " characters. First character: '" + firstChar + "'";
        }
        case 3: {
            hintLevel++;
            string pureFirstTwo = "";
            if (pureAnswer.length() >= 6) {
                pureFirstTwo = pureAnswer.substr(0, 6);
            }
            return "Hint: The first two characters are '" + pureFirstTwo + "'";
        }
        default:
            return "Hint: Try guessing common poem lines! First character: '" + 
                   firstChar + "'";
    }
}

void ChineseWordle::autoSolve() {
    cout << "\n=== Auto-solving Chinese Wordle (" << targetLength << " chars) ===" << endl;
    cout << "Target: " << answer << endl;
    
    vector<string> possible;
    for (const auto& poem : poems) {
        if (getChineseLength(poem) == targetLength) {
            possible.push_back(poem);
        }
    }
    
    set<string> grayChars;
    map<string, vector<int>> yellowChars;
    map<string, vector<int>> greenChars;
    
    while (!isGameOver() && !possible.empty()) {
        string guess = possible[0];
        
        cout << "Guess " << (currentAttempt + 1) << ": " << guess << endl;
        
        vector<CharFeedback> feedback = checkGuess(guess);
        guessHistory.push_back(feedback);
        currentAttempt++;
        
        vector<string> guessChars = splitChinese(guess);
        
        for (size_t i = 0; i < feedback.size() && i < guessChars.size(); i++) {
            string ch = guessChars[i];
            switch(feedback[i].color) {
                case Color::GREEN:
                    greenChars[ch].push_back(i);
                    break;
                case Color::YELLOW:
                    yellowChars[ch].push_back(i);
                    break;
                case Color::GRAY:
                    grayChars.insert(ch);
                    break;
                default:
                    break;
            }
        }
        
        for (const auto& cf : feedback) {
            setColorGlobal(cf.color);
            cout << cf.character;
            setColorGlobal(Color::RESET);
        }
        cout << endl;
        
        if (hasWon()) {
            cout << "Solved in " << currentAttempt << " attempts!" << endl;
            break;
        }
        
        vector<string> newPossible;
        for (const auto& poem : possible) {
            vector<string> poemChars = splitChinese(poem);
            
            bool valid = true;
            
            for (const auto& ch : grayChars) {
                if (find(poemChars.begin(), poemChars.end(), ch) != poemChars.end()) {
                    valid = false;
                    break;
                }
            }
            if (!valid) continue;
            
            for (const auto& [ch, positions] : greenChars) {
                for (int pos : positions) {
                    if (pos >= (int)poemChars.size() || poemChars[pos] != ch) {
                        valid = false;
                        break;
                    }
                }
                if (!valid) break;
            }
            if (!valid) continue;
            
            for (const auto& [ch, positions] : yellowChars) {
                bool found = false;
                for (size_t j = 0; j < poemChars.size(); j++) {
                    if (poemChars[j] == ch) {
                        found = true;
                        for (int pos : positions) {
                            if (j == (size_t)pos) {
                                found = false;
                                break;
                            }
                        }
                        if (found) break;
                    }
                }
                if (!found) {
                    valid = false;
                    break;
                }
            }
            
            if (valid) {
                newPossible.push_back(poem);
            }
        }
        
        possible = newPossible;
        cout << "Remaining possibilities: " << possible.size() << endl;
    }
    
    if (!hasWon()) {
        cout << "Failed to solve! The answer was: " << answer << endl;
    }
}

//==============================================================================
// ==================== WordleGameController Implementation ====================
//==============================================================================


WordleGameController::WordleGameController() 
    : englishGame(nullptr), chineseGame10(nullptr), chineseGame14(nullptr) {
    englishGame = new EnglishWordle();
    chineseGame10 = new ChineseWordle(10);
    chineseGame14 = new ChineseWordle(14);
}

WordleGameController::~WordleGameController() {
    delete englishGame;
    delete chineseGame10;
    delete chineseGame14;
}

void WordleGameController::displayWelcomeMessage() {
    cout << "\n========================================" << endl;
    cout << "     WELCOME TO WORDLE GAME!" << endl;
    cout << "========================================" << endl;
    cout << "Color Guide:" << endl;
    setColorGlobal(Color::GREEN);
    cout << "  GREEN  ";
    setColorGlobal(Color::RESET);
    cout << "- Letter in correct position" << endl;
    setColorGlobal(Color::YELLOW);
    cout << "  YELLOW ";
    setColorGlobal(Color::RESET);
    cout << "- Letter in wrong position" << endl;
    setColorGlobal(Color::GRAY);
    cout << "  GRAY   ";
    setColorGlobal(Color::RESET);
    cout << "- Letter not in the word" << endl;
    cout << "========================================\n" << endl;
}

void WordleGameController::displayMenu() {
    cout << "\n========== MAIN MENU ==========" << endl;
    cout << "1. Play English Wordle (5 letters)" << endl;
    cout << "2. Play Chinese Wordle (10 characters)" << endl;
    cout << "3. Play Chinese Wordle (14 characters)" << endl;
    cout << "4. Auto-solve English Wordle" << endl;
    cout << "5. Auto-solve Chinese Wordle (10 chars)" << endl;
    cout << "6. Auto-solve Chinese Wordle (14 chars)" << endl;
    cout << "7. Exit" << endl;
    cout << "================================" << endl;
    cout << "Enter your choice: ";
}

// ====================  English WordleGame Mode Implementation ====================

void WordleGameController::playEnglishMode() {
    englishGame->newGame();
    string guess;
    
    cout << "\n=== English Wordle Game ===" << endl;
    cout << "Guess a 5-letter word. You have 6 attempts." << endl;
    cout << "Commands: 'quit' to exit, 'hint' for hint, 'answer' to reveal answer" << endl;
    
    while (!englishGame->isGameOver()) {
        englishGame->displayBoard();
        cout << "Enter your guess: ";
        cin >> guess;
        
        if (guess == "quit") {
            cout << "The word was: " << englishGame->getAnswer() << endl;
            return;
        }
        
        if (guess == "hint") {
            cout << "Hint: The word starts with '" << englishGame->getAnswer()[0] << "'" << endl;
            continue;
        }
        
        if (guess == "answer") {
            cout << "\n⚠️  The answer is: " << englishGame->getAnswer() << " ⚠️" << endl;
            cout << "Game will continue. You can still keep guessing!" << endl;
            continue;
        }
        
        if (englishGame->makeGuess(guess)) {
            if (englishGame->hasWon()) {
                englishGame->displayBoard();
                cout << "\n🎉 Congratulations! You guessed the word in " 
                          << englishGame->getHistory().size() << " attempts! 🎉" << endl;
                return;
            }
        }
    }
    
    englishGame->displayBoard();
    cout << "\nGame Over! The word was: " << englishGame->getAnswer() << endl;
}

// ====================  Chinese  WordleGame (10Charactors) Mode Implementation ====================

void WordleGameController::playChinese10Mode() {
    chineseGame10->newGame();
    string guess;
    
    cout << "\n=== Chinese Wordle Game (10 characters) ===" << endl;
    cout << "Guess a 10-character Chinese poem line. You have 20 attempts." << endl;
    cout << "Example: 床前明月光疑是地上霜" << endl;
    cout << "Commands: 'quit' to exit, 'hint' for hint, 'answer' to reveal answer" << endl;
    
    while (!chineseGame10->isGameOver()) {
        chineseGame10->displayBoard();
        cout << "Enter your guess: ";
        cin >> guess;
        
        if (guess == "quit") {
            cout << "The answer was: " << chineseGame10->getAnswer() << endl;
            return;
        }
        
        if (guess == "hint") {
            cout << chineseGame10->getHint() << endl;
            continue;
        }
        
        if (guess == "answer") {
            cout << "\n⚠️  The answer is: " << chineseGame10->getAnswer() << " ⚠️" << endl;
            cout << "Game will continue. You can still keep guessing!" << endl;
            continue;
        }
        
        if (chineseGame10->makeGuess(guess)) {
            if (chineseGame10->hasWon()) {
                chineseGame10->displayBoard();
                cout << "\n🎉 Congratulations! You guessed the poem line in " 
                          << chineseGame10->getHistory().size() << " attempts! 🎉" << endl;
                return;
            }
        }
    }
    
    chineseGame10->displayBoard();
    cout << "\nGame Over! The answer was: " << chineseGame10->getAnswer() << endl;
}

// ====================  Chinese  WordleGame (14Charactors) Mode Implementation ====================

void WordleGameController::playChinese14Mode() {
    chineseGame14->newGame();
    string guess;
    
    cout << "\n=== Chinese Wordle Game (14 characters) ===" << endl;
    cout << "Guess a 14-character Chinese poem line. You have 20 attempts." << endl;
    cout << "Example: 北城击柝复欲罢东方明星亦不迟" << endl;
    cout << "Commands: 'quit' to exit, 'hint' for hint, 'answer' to reveal answer" << endl;
    
    while (!chineseGame14->isGameOver()) {
        chineseGame14->displayBoard();
        cout << "Enter your guess: ";
        cin >> guess;
        
        if (guess == "quit") {
            cout << "The answer was: " << chineseGame14->getAnswer() << endl;
            return;
        }
        
        if (guess == "hint") {
            cout << chineseGame14->getHint() << endl;
            continue;
        }
        
        if (guess == "answer") {
            cout << "\n⚠️  The answer is: " << chineseGame14->getAnswer() << " ⚠️" << endl;
            cout << "Game will continue. You can still keep guessing!" << endl;
            continue;
        }
        
        if (chineseGame14->makeGuess(guess)) {
            if (chineseGame14->hasWon()) {
                chineseGame14->displayBoard();
                cout << "\n🎉 Congratulations! You guessed the poem line in " 
                          << chineseGame14->getHistory().size() << " attempts! 🎉" << endl;
                return;
            }
        }
    }
    
    chineseGame14->displayBoard();
    cout << "\nGame Over! The answer was: " << chineseGame14->getAnswer() << endl;
}

// ====================  Running Cycle ====================

void WordleGameController::run() {
    displayWelcomeMessage();
    
    int choice;
    do {
        displayMenu();
        cin >> choice;
        
        switch(choice) {
            case 1:
                playEnglishMode();
                break;
            case 2:
                playChinese10Mode();
                break;
            case 3:
                playChinese14Mode();
                break;
            case 4:
                englishGame->newGame();
                englishGame->autoSolve();
                break;
            case 5:
                chineseGame10->newGame();
                chineseGame10->autoSolve();
                break;
            case 6:
                chineseGame14->newGame();
                chineseGame14->autoSolve();
                break;
            case 7:
                cout << "\nThank you for playing Wordle! Goodbye!" << endl;
                break;
            default:
                cout << "Invalid choice. Please try again." << endl;
        }
    } while (choice != 7);
}

// ==================== Main Function ====================
int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    
    WordleGameController game;
    game.run();
    
    return 0;
}