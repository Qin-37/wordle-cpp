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
#include <windows.h>
#endif

// ==================== Coloer Class ====================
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
            std::cout << "\033[32m";
            break;
        case Color::YELLOW:
            std::cout << "\033[33m";
            break;
        case Color::GRAY:
            std::cout << "\033[90m";
            break;
        case Color::RESET:
            std::cout << "\033[0m";
            break;
    }
#endif
}

// ==================== EnglishWordle 类 ====================
class EnglishWordle {
private:
    std::vector<std::string> possibleAnswers;
    std::vector<std::string> possibleGuesses;
    std::string answer;
    int maxAttempts;
    int currentAttempt;
    std::vector<std::vector<CharFeedback>> guessHistory;
    
    void loadWordLists();
    std::string toLower(const std::string& str);
    bool isValidWord(const std::string& word);
    std::vector<CharFeedback> checkGuess(const std::string& guess);
    
public:
    EnglishWordle();
    void newGame();
    bool makeGuess(const std::string& guess);
    void displayBoard();
    bool isGameOver();
    bool hasWon();
    std::string getAnswer() const { return answer; }
    std::vector<std::vector<CharFeedback>> getHistory() const { return guessHistory; }
    int getRemainingAttempts() const { return maxAttempts - currentAttempt; }
    void autoSolve();
};

// ==================== ChineseWordle 类 ====================
class ChineseWordle {
private:
    std::vector<std::string> poems;
    std::string answer;
    int targetLength;
    int maxAttempts;
    int currentAttempt;
    std::vector<std::vector<CharFeedback>> guessHistory;
    int hintLevel;
    
    void loadPoems();
    std::string selectRandomPoem(int length);
    std::vector<CharFeedback> checkGuess(const std::string& guess);
    bool isValidPoemLine(const std::string& line);
    std::string extractChinese(const std::string& str) const;
    int getChineseLength(const std::string& str) const;
    std::vector<std::string> splitChinese(const std::string& str) const;
    
public:
    ChineseWordle(int length);
    void newGame();
    bool makeGuess(const std::string& guess);
    void displayBoard();
    bool isGameOver();
    bool hasWon();
    void autoSolve();
    std::string getAnswer() const { return answer; }
    std::vector<std::vector<CharFeedback>> getHistory() const { return guessHistory; }
    int getTargetLength() const { return targetLength; }
    
    std::string getFirstCharacter() const;
    std::string getHint();
    void resetHintLevel() { hintLevel = 0; }
};

// ==================== WordleGameController 类 ====================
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

// ==================== EnglishWordle 实现 ====================

EnglishWordle::EnglishWordle() : maxAttempts(6), currentAttempt(0) {
    loadWordLists();
}

std::string EnglishWordle::toLower(const std::string& str) {
    std::string result = str;
    std::transform(result.begin(), result.end(), result.begin(), ::tolower);
    return result;
}

void EnglishWordle::loadWordLists() {
    std::ifstream answerFile("possible_answer.txt");
    if (answerFile.is_open()) {
        std::string word;
        while (std::getline(answerFile, word)) {
            if (!word.empty() && word.length() == 5) {
                possibleAnswers.push_back(toLower(word));
            }
        }
        answerFile.close();
    }
    
    std::ifstream guessFile("possible_guess.txt");
    if (guessFile.is_open()) {
        std::string word;
        while (std::getline(guessFile, word)) {
            if (!word.empty() && word.length() == 5) {
                possibleGuesses.push_back(toLower(word));
            }
        }
        guessFile.close();
    }
    
    if (possibleAnswers.empty()) {
        std::vector<std::string> defaultAnswers = {
            "apple", "brain", "crane", "delta", "eagle", "flame", "grace", 
            "heart", "image", "jolly", "kayak", "lemon", "magic", "night",
            "olive", "pilot", "quiet", "rover", "sunny", "tiger", "unity",
            "vivid", "waltz", "xenon", "young", "zebra"
        };
        possibleAnswers = defaultAnswers;
    }
    
    if (possibleGuesses.empty()) {
        possibleGuesses = possibleAnswers;
        std::vector<std::string> extraGuesses = {
            "about", "above", "actor", "acute", "admit", "adopt", "adult",
            "after", "again", "agent", "agree", "ahead", "alarm", "album"
        };
        possibleGuesses.insert(possibleGuesses.end(), extraGuesses.begin(), extraGuesses.end());
    }
}

bool EnglishWordle::isValidWord(const std::string& word) {
    std::string lowerWord = toLower(word);
    if (lowerWord.length() != 5) return false;
    
    for (const auto& w : possibleAnswers) {
        if (w == lowerWord) return true;
    }
    for (const auto& w : possibleGuesses) {
        if (w == lowerWord) return true;
    }
    return false;
}

std::vector<CharFeedback> EnglishWordle::checkGuess(const std::string& guess) {
    std::string lowerGuess = toLower(guess);
    std::vector<CharFeedback> result;
    std::map<char, int> answerCharCount;
    std::vector<bool> matched(5, false);
    
    for (char c : answer) {
        answerCharCount[c]++;
    }
    
    for (int i = 0; i < 5; i++) {
        if (lowerGuess[i] == answer[i]) {
            result.push_back({std::string(1, lowerGuess[i]), Color::GREEN});
            answerCharCount[lowerGuess[i]]--;
            matched[i] = true;
        } else {
            result.push_back({std::string(1, lowerGuess[i]), Color::GRAY});
        }
    }
    
    for (int i = 0; i < 5; i++) {
        if (!matched[i] && answerCharCount[lowerGuess[i]] > 0) {
            result[i].color = Color::YELLOW;
            answerCharCount[lowerGuess[i]]--;
        }
    }
    
    return result;
}

void EnglishWordle::newGame() {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, possibleAnswers.size() - 1);
    answer = possibleAnswers[dis(gen)];
    currentAttempt = 0;
    guessHistory.clear();
}

bool EnglishWordle::makeGuess(const std::string& guess) {
    std::string lowerGuess = toLower(guess);
    
    if (!isValidWord(lowerGuess)) {
        std::cout << "Invalid word! Please enter a valid 5-letter word." << std::endl;
        return false;
    }
    
    std::vector<CharFeedback> feedback = checkGuess(lowerGuess);
    guessHistory.push_back(feedback);
    currentAttempt++;
    
    return true;
}

void EnglishWordle::displayBoard() {
    std::cout << "\n========== ENGLISH WORDLE ==========" << std::endl;
    std::cout << "Attempts remaining: " << getRemainingAttempts() << "/" << maxAttempts << std::endl;
    std::cout << "====================================" << std::endl;
    
    for (const auto& attempt : guessHistory) {
        std::cout << "  ";
        for (const auto& cf : attempt) {
            setColorGlobal(cf.color);
            std::cout << cf.character << " ";
            setColorGlobal(Color::RESET);
        }
        std::cout << std::endl;
    }
    
    for (int i = guessHistory.size(); i < maxAttempts; i++) {
        std::cout << "  _ _ _ _ _" << std::endl;
    }
    std::cout << "====================================" << std::endl;
}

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

void EnglishWordle::autoSolve() {
    std::cout << "\n=== Auto-solving English Wordle ===" << std::endl;
    std::cout << "Target word: " << answer << std::endl;
    
    std::vector<std::string> possible = possibleAnswers;
    std::set<char> grayLetters;
    std::map<char, std::vector<int>> yellowLetters;
    std::map<char, std::vector<int>> greenLetters;
    
    while (!isGameOver()) {
        if (possible.empty()) {
            std::cout << "No possible words found!" << std::endl;
            break;
        }
        
        std::string guess = possible[0];
        
        std::cout << "Guess " << (currentAttempt + 1) << ": " << guess << std::endl;
        
        std::vector<CharFeedback> feedback = checkGuess(guess);
        guessHistory.push_back(feedback);
        currentAttempt++;
        
        for (const auto& cf : feedback) {
            setColorGlobal(cf.color);
            std::cout << cf.character;
            setColorGlobal(Color::RESET);
        }
        std::cout << std::endl;
        
        if (hasWon()) {
            std::cout << "Solved in " << currentAttempt << " attempts!" << std::endl;
            break;
        }
        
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
        
        std::vector<std::string> newPossible;
        for (const auto& word : possible) {
            bool valid = true;
            
            for (char c : grayLetters) {
                if (word.find(c) != std::string::npos) {
                    valid = false;
                    break;
                }
            }
            if (!valid) continue;
            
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
            
            for (const auto& [c, positions] : yellowLetters) {
                if (word.find(c) == std::string::npos) {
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
        std::cout << "Remaining possibilities: " << possible.size() << std::endl;
    }
    
    if (!hasWon() && currentAttempt >= maxAttempts) {
        std::cout << "Failed to solve! The word was: " << answer << std::endl;
    }
}

// ==================== ChineseWordle 实现 ====================

ChineseWordle::ChineseWordle(int length) : targetLength(length), maxAttempts(20), currentAttempt(0), hintLevel(0) {
    loadPoems();
}

int ChineseWordle::getChineseLength(const std::string& str) const {
    int count = 0;
    for (size_t i = 0; i < str.length(); ) {
        unsigned char c = str[i];
        if (c >= 0x80) {
            i += 3;
            count++;
        } else {
            i++;
        }
    }
    return count;
}

std::vector<std::string> ChineseWordle::splitChinese(const std::string& str) const {
    std::vector<std::string> result;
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

std::string ChineseWordle::extractChinese(const std::string& str) const {
    std::string result;
    for (size_t i = 0; i < str.length(); ) {
        unsigned char c = str[i];
        if (c >= 0x80 && i + 2 < str.length()) {
            result += str.substr(i, 3);
            i += 3;
        } else {
            i++;
        }
    }
    return result;
}

void ChineseWordle::loadPoems() {
    std::ifstream poemFile("poem.txt");
    if (!poemFile.is_open()) {
        std::cerr << "Warning: Cannot open poem.txt, using default poems." << std::endl;
        poems.push_back("床前明月光疑是地上霜");
        poems.push_back("举头望明月低头思故乡");
        poems.push_back("春眠不觉晓处处闻啼鸟");
        poems.push_back("夜来风雨声花落知多少");
        poems.push_back("白日依山尽黄河入海流");
        poems.push_back("欲穷千里目更上一层楼");
        return;
    }
    
    std::string line;
    std::string currentPoem = "";
    bool inPoem = false;
    
    while (std::getline(poemFile, line)) {
        // 跳过空行
        if (line.empty() || line.find_first_not_of(" \t\r\n") == std::string::npos) {
            if (inPoem && !currentPoem.empty()) {
                std::string purePoem = extractChinese(currentPoem);
                if (!purePoem.empty() && getChineseLength(purePoem) >= 10) {
                    poems.push_back(purePoem);
                }
                currentPoem = "";
                inPoem = false;
            }
            continue;
        }
        
        // 检查是否是标题行（以"卷"开头）
        bool isTitleLine = false;
        if (line.length() > 0 && line[0] == '\xe5\x8d\xb7') {
            isTitleLine = true;
        }
        
        if (isTitleLine) {
            if (inPoem && !currentPoem.empty()) {
                std::string purePoem = extractChinese(currentPoem);
                if (!purePoem.empty() && getChineseLength(purePoem) >= 10) {
                    poems.push_back(purePoem);
                }
                currentPoem = "";
            }
            inPoem = true;
            continue;
        }
        
        if (inPoem) {
            size_t start = line.find_first_not_of(" \t\r\n");
            if (start != std::string::npos) {
                size_t end = line.find_last_not_of(" \t\r\n");
                std::string trimmedLine = line.substr(start, end - start + 1);
                currentPoem += trimmedLine;
            }
        }
    }
    
    if (inPoem && !currentPoem.empty()) {
        std::string purePoem = extractChinese(currentPoem);
        if (!purePoem.empty() && getChineseLength(purePoem) >= 10) {
            poems.push_back(purePoem);
        }
    }
    
    poemFile.close();
    
    if (poems.empty()) {
        poems.push_back("床前明月光疑是地上霜");
        poems.push_back("举头望明月低头思故乡");
        poems.push_back("春眠不觉晓处处闻啼鸟");
        poems.push_back("夜来风雨声花落知多少");
    }
    
    std::cout << "Loaded " << poems.size() << " poems." << std::endl;
}

std::string ChineseWordle::selectRandomPoem(int length) {
    std::vector<std::string> candidates;
    for (const auto& poem : poems) {
        if (getChineseLength(poem) == length) {
            candidates.push_back(poem);
        }
    }
    
    if (candidates.empty()) {
        if (length == 10) return "床前明月光疑是地上霜";
        else return "白日依山尽黄河入海流欲穷千里目更上一层楼";
    }
    
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, candidates.size() - 1);
    return candidates[dis(gen)];
}

void ChineseWordle::newGame() {
    answer = selectRandomPoem(targetLength);
    currentAttempt = 0;
    guessHistory.clear();
    hintLevel = 0;
}

std::vector<CharFeedback> ChineseWordle::checkGuess(const std::string& guess) {
    std::string normalizedGuess = extractChinese(guess);
    std::vector<CharFeedback> result;
    std::map<std::string, int> answerCharCount;
    
    std::vector<std::string> answerChars = splitChinese(answer);
    std::vector<std::string> guessChars = splitChinese(normalizedGuess);
    
    if (guessChars.size() != answerChars.size()) {
        for (size_t i = 0; i < guessChars.size(); i++) {
            result.push_back({guessChars[i], Color::GRAY});  // 修复：存储完整字符
        }
        return result;
    }
    
    for (const auto& ch : answerChars) {
        answerCharCount[ch]++;
    }
    
    std::vector<bool> matched(answerChars.size(), false);
    
    for (size_t i = 0; i < guessChars.size(); i++) {
        if (guessChars[i] == answerChars[i]) {
            result.push_back({guessChars[i], Color::GREEN});  // 修复：存储完整字符
            answerCharCount[guessChars[i]]--;
            matched[i] = true;
        } else {
            result.push_back({guessChars[i], Color::GRAY});   // 修复：存储完整字符
        }
    }
    
    for (size_t i = 0; i < guessChars.size(); i++) {
        if (!matched[i] && answerCharCount[guessChars[i]] > 0) {
            result[i].color = Color::YELLOW;
            answerCharCount[guessChars[i]]--;
        }
    }
    
    return result;
}

bool ChineseWordle::isValidPoemLine(const std::string& line) {
    std::string normalized = extractChinese(line);
    return getChineseLength(normalized) == targetLength;
}

void ChineseWordle::displayBoard() {
    std::string modeName = (targetLength == 10) ? "CHINESE WORDLE (10 chars)" : "CHINESE WORDLE (14 chars)";
    std::cout << "\n========== " << modeName << " ==========" << std::endl;
    std::cout << "Attempts remaining: " << (maxAttempts - currentAttempt) << "/" << maxAttempts << std::endl;
    std::cout << "========================================" << std::endl;
    
    for (const auto& attempt : guessHistory) {
        std::cout << "  ";
        for (const auto& cf : attempt) {
            setColorGlobal(cf.color);
            std::cout << cf.character;  // 直接输出完整字符串
            setColorGlobal(Color::RESET);
        }
        std::cout << std::endl;
    }
    
    for (int i = guessHistory.size(); i < maxAttempts && i < 10; i++) {
        std::cout << "  ";
        for (int j = 0; j < targetLength; j++) {
            std::cout << "_";
        }
        std::cout << std::endl;
    }
    std::cout << "========================================" << std::endl;
}

bool ChineseWordle::makeGuess(const std::string& guess) {
    if (!isValidPoemLine(guess)) {
        std::cout << "Invalid input! Please enter a " << targetLength 
                  << "-character Chinese line." << std::endl;
        return false;
    }
    
    std::vector<CharFeedback> feedback = checkGuess(guess);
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

std::string ChineseWordle::getFirstCharacter() const {
    std::string purePoem = extractChinese(answer);
    if (purePoem.length() >= 3) {
        return purePoem.substr(0, 3);
    }
    return "";
}

std::string ChineseWordle::getHint() {
    std::string firstChar = getFirstCharacter();
    std::string pureAnswer = extractChinese(answer);
    std::string lastChar = "";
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
            return "Hint: The poem line has " + std::to_string(targetLength) + 
                   " characters. First character: '" + firstChar + "'";
        }
        case 3: {
            hintLevel++;
            std::string pureFirstTwo = "";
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
    std::cout << "\n=== Auto-solving Chinese Wordle (" << targetLength << " chars) ===" << std::endl;
    std::cout << "Target: " << answer << std::endl;
    
    std::vector<std::string> possible;
    for (const auto& poem : poems) {
        if (getChineseLength(poem) == targetLength) {
            possible.push_back(poem);
        }
    }
    
    std::set<std::string> grayChars;
    std::map<std::string, std::vector<int>> yellowChars;
    std::map<std::string, std::vector<int>> greenChars;
    
    while (!isGameOver() && !possible.empty()) {
        std::string guess = possible[0];
        
        std::cout << "Guess " << (currentAttempt + 1) << ": " << guess << std::endl;
        
        std::vector<CharFeedback> feedback = checkGuess(guess);
        guessHistory.push_back(feedback);
        currentAttempt++;
        
        std::vector<std::string> guessChars = splitChinese(guess);
        
        for (size_t i = 0; i < feedback.size() && i < guessChars.size(); i++) {
            std::string ch = guessChars[i];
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
        
        // 显示反馈
        for (const auto& cf : feedback) {
            setColorGlobal(cf.color);
            std::cout << cf.character;
            setColorGlobal(Color::RESET);
        }
        std::cout << std::endl;
        
        if (hasWon()) {
            std::cout << "Solved in " << currentAttempt << " attempts!" << std::endl;
            break;
        }
        
        std::vector<std::string> newPossible;
        for (const auto& poem : possible) {
            std::vector<std::string> poemChars = splitChinese(poem);
            
            bool valid = true;
            
            for (const auto& ch : grayChars) {
                if (std::find(poemChars.begin(), poemChars.end(), ch) != poemChars.end()) {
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
        std::cout << "Remaining possibilities: " << possible.size() << std::endl;
    }
    
    if (!hasWon()) {
        std::cout << "Failed to solve! The answer was: " << answer << std::endl;
    }
}

// ==================== WordleGameController 实现 ====================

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
    std::cout << "\n========================================" << std::endl;
    std::cout << "     WELCOME TO WORDLE GAME!" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << "Color Guide:" << std::endl;
    setColorGlobal(Color::GREEN);
    std::cout << "  GREEN  ";
    setColorGlobal(Color::RESET);
    std::cout << "- Letter in correct position" << std::endl;
    setColorGlobal(Color::YELLOW);
    std::cout << "  YELLOW ";
    setColorGlobal(Color::RESET);
    std::cout << "- Letter in wrong position" << std::endl;
    setColorGlobal(Color::GRAY);
    std::cout << "  GRAY   ";
    setColorGlobal(Color::RESET);
    std::cout << "- Letter not in the word" << std::endl;
    std::cout << "========================================\n" << std::endl;
}

void WordleGameController::displayMenu() {
    std::cout << "\n========== MAIN MENU ==========" << std::endl;
    std::cout << "1. Play English Wordle (5 letters)" << std::endl;
    std::cout << "2. Play Chinese Wordle (10 characters)" << std::endl;
    std::cout << "3. Play Chinese Wordle (14 characters)" << std::endl;
    std::cout << "4. Auto-solve English Wordle" << std::endl;
    std::cout << "5. Auto-solve Chinese Wordle (10 chars)" << std::endl;
    std::cout << "6. Auto-solve Chinese Wordle (14 chars)" << std::endl;
    std::cout << "7. Exit" << std::endl;
    std::cout << "================================" << std::endl;
    std::cout << "Enter your choice: ";
}

void WordleGameController::playEnglishMode() {
    englishGame->newGame();
    std::string guess;
    
    std::cout << "\n=== English Wordle Game ===" << std::endl;
    std::cout << "Guess a 5-letter word. You have 6 attempts." << std::endl;
    std::cout << "Commands: 'quit' to exit, 'hint' for hint, 'answer' to reveal answer" << std::endl;
    
    while (!englishGame->isGameOver()) {
        englishGame->displayBoard();
        std::cout << "Enter your guess: ";
        std::cin >> guess;
        
        if (guess == "quit") {
            std::cout << "The word was: " << englishGame->getAnswer() << std::endl;
            return;
        }
        
        if (guess == "hint") {
            std::cout << "Hint: The word starts with '" << englishGame->getAnswer()[0] << "'" << std::endl;
            continue;
        }
        
        if (guess == "answer") {
            std::cout << "\n⚠️  The answer is: " << englishGame->getAnswer() << " ⚠️" << std::endl;
            std::cout << "Game will continue. You can still keep guessing!" << std::endl;
            continue;
        }
        
        if (englishGame->makeGuess(guess)) {
            if (englishGame->hasWon()) {
                englishGame->displayBoard();
                std::cout << "\n🎉 Congratulations! You guessed the word in " 
                          << englishGame->getHistory().size() << " attempts! 🎉" << std::endl;
                return;
            }
        }
    }
    
    englishGame->displayBoard();
    std::cout << "\nGame Over! The word was: " << englishGame->getAnswer() << std::endl;
}

void WordleGameController::playChinese10Mode() {
    chineseGame10->newGame();
    std::string guess;
    
    std::cout << "\n=== Chinese Wordle Game (10 characters) ===" << std::endl;
    std::cout << "Guess a 10-character Chinese poem line. You have 20 attempts." << std::endl;
    std::cout << "Example: 床前明月光疑是地上霜" << std::endl;
    std::cout << "Commands: 'quit' to exit, 'hint' for hint, 'answer' to reveal answer" << std::endl;
    
    while (!chineseGame10->isGameOver()) {
        chineseGame10->displayBoard();
        std::cout << "Enter your guess: ";
        std::cin >> guess;
        
        if (guess == "quit") {
            std::cout << "The answer was: " << chineseGame10->getAnswer() << std::endl;
            return;
        }
        
        if (guess == "hint") {
            std::cout << chineseGame10->getHint() << std::endl;
            continue;
        }
        
        if (guess == "answer") {
            std::cout << "\n⚠️  The answer is: " << chineseGame10->getAnswer() << " ⚠️" << std::endl;
            std::cout << "Game will continue. You can still keep guessing!" << std::endl;
            continue;
        }
        
        if (chineseGame10->makeGuess(guess)) {
            if (chineseGame10->hasWon()) {
                chineseGame10->displayBoard();
                std::cout << "\n🎉 Congratulations! You guessed the poem line in " 
                          << chineseGame10->getHistory().size() << " attempts! 🎉" << std::endl;
                return;
            }
        }
    }
    
    chineseGame10->displayBoard();
    std::cout << "\nGame Over! The answer was: " << chineseGame10->getAnswer() << std::endl;
}

void WordleGameController::playChinese14Mode() {
    chineseGame14->newGame();
    std::string guess;
    
    std::cout << "\n=== Chinese Wordle Game (14 characters) ===" << std::endl;
    std::cout << "Guess a 14-character Chinese poem line. You have 20 attempts." << std::endl;
    std::cout << "Example: 白日依山尽黄河入海流欲穷千里目更上一层楼" << std::endl;
    std::cout << "Commands: 'quit' to exit, 'hint' for hint, 'answer' to reveal answer" << std::endl;
    
    while (!chineseGame14->isGameOver()) {
        chineseGame14->displayBoard();
        std::cout << "Enter your guess: ";
        std::cin >> guess;
        
        if (guess == "quit") {
            std::cout << "The answer was: " << chineseGame14->getAnswer() << std::endl;
            return;
        }
        
        if (guess == "hint") {
            std::cout << chineseGame14->getHint() << std::endl;
            continue;
        }
        
        if (guess == "answer") {
            std::cout << "\n⚠️  The answer is: " << chineseGame14->getAnswer() << " ⚠️" << std::endl;
            std::cout << "Game will continue. You can still keep guessing!" << std::endl;
            continue;
        }
        
        if (chineseGame14->makeGuess(guess)) {
            if (chineseGame14->hasWon()) {
                chineseGame14->displayBoard();
                std::cout << "\n🎉 Congratulations! You guessed the poem line in " 
                          << chineseGame14->getHistory().size() << " attempts! 🎉" << std::endl;
                return;
            }
        }
    }
    
    chineseGame14->displayBoard();
    std::cout << "\nGame Over! The answer was: " << chineseGame14->getAnswer() << std::endl;
}

void WordleGameController::run() {
    displayWelcomeMessage();
    
    int choice;
    do {
        displayMenu();
        std::cin >> choice;
        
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
                std::cout << "\nThank you for playing Wordle! Goodbye!" << std::endl;
                break;
            default:
                std::cout << "Invalid choice. Please try again." << std::endl;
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