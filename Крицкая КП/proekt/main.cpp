#define _CRT_SECURE_NO_WARNINGS
#pragma warning(disable: 4834)
#pragma warning(disable: 4996)
#pragma warning(disable: 6031)
#pragma warning(disable: 6262)
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <SFML/Window.hpp>
#include <vector>
#include <string>
#include <cstdlib>
#include <ctime>
#include <cstring>
#include <algorithm>
#include <random>
#include <cmath>
#include <optional>
#include <windows.h>
#include <shellapi.h>
#include <cstdint>
#include <memory>
#include <fstream>
#include <sstream>
#include <iostream>

using namespace std;

// Получение пути к папке с исполняемым файлом
std::string getExecutablePath() {
    char buffer[MAX_PATH];
    GetModuleFileNameA(NULL, buffer, MAX_PATH);
    std::string path(buffer);
    size_t pos = path.find_last_of("\\/");
    if (pos != std::string::npos) {
        path = path.substr(0, pos + 1);
    }
    return path;
}

// Вспомогательные функции для работы с русским текстом
sf::String Rus(const char* str) {
    return sf::String::fromUtf8(str, str + strlen(str));
}
sf::String Rus(const string& str) {
    return sf::String::fromUtf8(str.c_str(), str.c_str() + str.length());
}

// Перенос текста по словам
string wrapText(const string& text, int maxLength) {
    string result, currentLine;
    for (size_t i = 0; i < text.length(); i++) {
        currentLine += text[i];
        if (currentLine.length() >= (size_t)maxLength && text[i] == ' ') {
            result += currentLine + "\n";
            currentLine = "";
        }
    }
    if (!currentLine.empty()) result += currentLine;
    return result;
}

// Утилита для создания sf::FloatRect (SFML 3.0+)
sf::FloatRect makeRect(float x, float y, float w, float h) {
    return sf::FloatRect(sf::Vector2f(x, y), sf::Vector2f(w, h));
}

// Глобальные переменные
sf::Font globalFont;
unique_ptr<sf::Music> forestMusic;     // priroda-rodnik.mp3
unique_ptr<sf::Music> waterMusic;      // priroda-osennie-pticy.mp3
unique_ptr<sf::Music> menuMusic;       // priroda-osennie-pticy.mp3
unique_ptr<sf::Music> belovezhMusic;   // pesnyar.mp3

sf::Texture infoBgTexture;
sf::RectangleShape infoBgRect;
sf::Texture universalInfoBg;
sf::Texture testBg;
sf::RectangleShape universalInfoBgRect;
sf::RectangleShape testBgRect;

sf::Texture infoBgReserve[6];
sf::RectangleShape infoBgReserveRect[6];

sf::Texture victoryBgTexture;

string infoTexts[6];

bool showExitConfirm = false;

void loadInfoFromFiles(const string& exePath) {
    const char* filenames[6] = {
        "assets/txt/belovezh.txt",
        "assets/txt/braslav.txt",
        "assets/txt/naroch.txt",
        "assets/txt/pripyat.txt",
        "assets/txt/berezinsky.txt",
        "assets/txt/polesky.txt"
    };
    for (int i = 0; i < 6; i++) {
        string fullPath = exePath + filenames[i];
        ifstream file(fullPath);
        if (!file.is_open()) {
            fullPath = filenames[i];
            file.open(fullPath);
        }
        if (file.is_open()) {
            stringstream buffer;
            buffer << file.rdbuf();
            infoTexts[i] = buffer.str();
            file.close();
        }
        else infoTexts[i] = "";
    }
}

struct ReserveInfo {
    string name;
    float mapX, mapY;
    bool isWater;
    int platformsCount;
    ReserveInfo() : mapX(0), mapY(0), isWater(false), platformsCount(12) {}
    ReserveInfo(const string& n, float mx, float my, bool w, int pc)
        : name(n), mapX(mx), mapY(my), isWater(w), platformsCount(pc) {
    }
};
ReserveInfo reserves[6];

void initReservesInfo() {
    reserves[0] = ReserveInfo("Беловежская пуща", 0.25f, 0.50f, false, 12);
    reserves[1] = ReserveInfo("Браславские озёра", 0.78f, 0.46f, true, 12);
    reserves[2] = ReserveInfo("Нарочанский", 0.50f, 0.63f, true, 12);
    reserves[3] = ReserveInfo("Припятский", 0.35f, 0.85f, true, 12);
    reserves[4] = ReserveInfo("Березинский заповедник", 0.56f, 0.23f, true, 12);
    reserves[5] = ReserveInfo("Полесский заповедник", 0.70f, 0.85f, false, 12);
}

// Игровые структуры
struct Platform {
    sf::RectangleShape shape;
    bool isTrap, isFinish, visited, isMoving, isDisappearing, isVisible, moveVertical;
    float moveSpeed, moveRange, startX, startY, moveTimer, disappearTimer, reappearTimer;
    string question;
    vector<string> answers;
    int correctAnswer;
    Platform() : isTrap(false), isFinish(false), visited(false), isMoving(false),
        isDisappearing(false), isVisible(true), moveVertical(false), moveSpeed(0),
        moveRange(0), startX(0), startY(0), moveTimer(0), disappearTimer(0), reappearTimer(0), correctAnswer(0) {
    }
};

struct Coin {
    std::optional<sf::Sprite> sprite;
    bool collected;
    sf::Vector2f startPos;
    float bobOffset, rotation;
    Coin() : collected(false), bobOffset(0), rotation(0) {}
};

struct Particle {
    sf::CircleShape shape;
    sf::Vector2f velocity;
    float lifetime;
    Particle() : lifetime(1.0f) { shape.setRadius(3.0f); }
};

vector<Particle> particles;

struct Player {
    sf::RectangleShape rect;
    optional<sf::Sprite> sprite;
    sf::Texture elenaTexture;
    float velocityX, velocityY, startX, startY;
    bool onGround, jumpKeyPressed;
    int jumpsLeft, score;
    float invincibilityTimer;
    bool facingRight, useTexture;
    const float PLAYER_WIDTH = 75.0f;
    const float PLAYER_HEIGHT = 100.0f;

    Player() : velocityX(0), velocityY(0), startX(0), startY(0), onGround(true),
        jumpKeyPressed(false), jumpsLeft(2), score(0), invincibilityTimer(0),
        facingRight(true), useTexture(false) {
        rect.setSize(sf::Vector2f(PLAYER_WIDTH, PLAYER_HEIGHT));
        rect.setFillColor(sf::Color(100, 200, 255));
    }

    void setCharacterForReserve(int reserveType) {
        sf::Texture* selectedTexture = &elenaTexture;
        if (selectedTexture && selectedTexture->getSize().x > 0) {
            if (sprite.has_value()) sprite->setTexture(*selectedTexture);
            else sprite.emplace(*selectedTexture);
            useTexture = true;
            sf::Vector2u texSize = selectedTexture->getSize();
            float scaleX = PLAYER_WIDTH / (float)texSize.x;
            float scaleY = PLAYER_HEIGHT / (float)texSize.y;
            float widthFactor = 0.8f;
            sprite->setScale(sf::Vector2f(facingRight ? scaleX * widthFactor : -scaleX * widthFactor, scaleY));
        }
        else useTexture = false;
    }

    void updateAnimation(float dt) {
        if (!useTexture || !sprite.has_value()) return;
        if (velocityX > 0) facingRight = true;
        else if (velocityX < 0) facingRight = false;
        sf::Vector2u texSize = sprite->getTexture().getSize();
        float scaleX = PLAYER_WIDTH / (float)texSize.x;
        float scaleY = PLAYER_HEIGHT / (float)texSize.y;
        float widthFactor = 0.8f;
        sprite->setScale(sf::Vector2f(facingRight ? scaleX * widthFactor : -scaleX * widthFactor, scaleY));
    }

    sf::FloatRect getGlobalBounds() const {
        if (useTexture && sprite.has_value()) return sprite->getGlobalBounds();
        return rect.getGlobalBounds();
    }
    sf::Vector2f getPosition() const {
        if (useTexture && sprite.has_value()) return sprite->getPosition();
        return rect.getPosition();
    }
    void setPosition(sf::Vector2f pos) {
        if (useTexture && sprite.has_value()) sprite->setPosition(pos);
        rect.setPosition(pos);
    }
    void move(sf::Vector2f offset) {
        if (useTexture && sprite.has_value()) sprite->move(offset);
        rect.move(offset);
    }
    void draw(sf::RenderWindow& window) const {
        if (useTexture && sprite.has_value()) window.draw(*sprite);
        else window.draw(rect);
    }
};

// Глобальные объекты
vector<Platform> platforms;
vector<Coin> coins;
Player player;
bool showRiddle = false, showVictory = false, showVictoryCongrats = false, paused = false, soundEnabled = true;
float victoryCongratsTimer = 0.0f;
sf::Vector2u windowSize;
Platform* currentTrap = nullptr;
sf::Vector2f currentCameraPos, targetCameraPos;
sf::Texture platformTextures[6], backgroundTextures[6], mapTexture;
sf::RectangleShape backgroundRect, mapRect;
int totalPlatformsToVisit = 0, visitedPlatformsCount = 0;
sf::Texture coinTexture;


// Функция открытия справки (улучшенная с диагностикой)
void OpenHelp(const string& exePath) {
    // Получаем чистый путь в широких символах напрямую от ОС
    wchar_t wBuffer[MAX_PATH];
    GetModuleFileNameW(NULL, wBuffer, MAX_PATH);
    wstring wExePath(wBuffer);
    size_t pos = wExePath.find_last_of(L"\\/");
    if (pos != wstring::npos) {
        wExePath = wExePath.substr(0, pos + 1);
    }

    wstring helpFile = wExePath + L"assets/help/sprauka.chm";
    DWORD attrs = GetFileAttributesW(helpFile.c_str());ы

    if (attrs == INVALID_FILE_ATTRIBUTES) {
        helpFile = L"assets/help/sprauka.chm";
        attrs = GetFileAttributesW(helpFile.c_str());
        if (attrs == INVALID_FILE_ATTRIBUTES) {
            MessageBoxW(NULL, L"Файл справки не найден в папке assets/help/", L"Ошибка", MB_OK | MB_ICONERROR);
            return;
        }
    }

    wstring parameters = L"\"" + helpFile + L"\"";
    HINSTANCE result = ShellExecuteW(NULL, L"open", L"hh.exe", parameters.c_str(), NULL, SW_SHOWNORMAL);

    if ((INT_PTR)result <= 32) {
        MessageBoxW(NULL, L"Не удалось запустить систему справки Windows.", L"Ошибка", MB_OK | MB_ICONERROR);
        return;
    }

    Sleep(150);
    HWND hHelpWnd = FindWindowW(L"HH Parent", NULL);
    if (hHelpWnd) {
        int screenWidth = GetSystemMetrics(SM_CXSCREEN);
        int screenHeight = GetSystemMetrics(SM_CYSCREEN);

        int helpWidth = 1100;
        int helpHeight = 750;
        int posX = (screenWidth - helpWidth) / 2;
        int posY = (screenHeight - helpHeight) / 2;

        SetWindowPos(hHelpWnd, HWND_TOP, posX, posY, helpWidth, helpHeight, SWP_SHOWWINDOW);
        SetForegroundWindow(hHelpWnd);
    }
}
// Обработка коллизий 
void handleCollisions(float dt) {
    bool finished = false;
    bool foundPlatform = false;
    sf::Vector2f platformVelocity(0.f, 0.f);

    for (auto& p : platforms) {
        if (!p.isVisible) continue;
        if (p.isMoving) {
            sf::Vector2f oldPos = p.shape.getPosition();
            p.moveTimer += dt;
            float offset = sin(p.moveTimer * p.moveSpeed) * p.moveRange;
            if (p.moveVertical) p.shape.setPosition(sf::Vector2f(p.startX, p.startY + offset));
            else p.shape.setPosition(sf::Vector2f(p.startX + offset, p.startY));
            sf::FloatRect pb = player.getGlobalBounds();
            sf::FloatRect bb = p.shape.getGlobalBounds();
            if (player.onGround &&
                pb.position.y + pb.size.y >= bb.position.y - 5 &&
                pb.position.y + pb.size.y <= bb.position.y + 15 &&
                pb.position.x + pb.size.x > bb.position.x + 5 &&
                pb.position.x < bb.position.x + bb.size.x - 5) {
                platformVelocity = (p.shape.getPosition() - oldPos) / dt;
            }
        }
    }

    for (auto& p : platforms) {
        if (p.isDisappearing && p.isVisible && p.disappearTimer > 0) {
            p.disappearTimer += dt;
            if (p.disappearTimer >= 0.5f) { p.isVisible = false; p.disappearTimer = -1; p.reappearTimer = 0; }
        }
        if (p.isDisappearing && !p.isVisible && p.reappearTimer >= 0) {
            p.reappearTimer += dt;
            if (p.reappearTimer >= 3.0f) { p.isVisible = true; p.disappearTimer = 0; p.reappearTimer = 0; p.shape.setPosition(sf::Vector2f(p.startX, p.startY)); }
        }
    }

    player.move((sf::Vector2f(player.velocityX, player.velocityY) + platformVelocity) * dt);
    player.onGround = false;

    for (auto& p : platforms) {
        if (!p.isVisible) continue;
        sf::FloatRect pb = player.getGlobalBounds();
        sf::FloatRect bb = p.shape.getGlobalBounds();
        if (pb.findIntersection(bb).has_value()) {
            if (player.velocityY >= 0 && pb.position.y + pb.size.y <= bb.position.y + 15) {
                player.setPosition(sf::Vector2f(player.getPosition().x, bb.position.y - pb.size.y));
                player.velocityY = 0;
                player.onGround = true;
                foundPlatform = true;
                player.jumpsLeft = 2;
                if (!p.visited) {
                    if (p.isDisappearing && p.disappearTimer == 0) p.disappearTimer = 0.01f;
                    if (p.isTrap && !p.question.empty() && !showRiddle) {
                        showRiddle = true; currentTrap = &p; return;
                    }
                    p.visited = true;
                    visitedPlatformsCount++;
                    player.score += 25;
                }
                if (p.isFinish && visitedPlatformsCount >= totalPlatformsToVisit) finished = true;
                break;
            }
            else {
                if (player.velocityX > 0) player.setPosition(sf::Vector2f(bb.position.x - pb.size.x, player.getPosition().y));
                else if (player.velocityX < 0) player.setPosition(sf::Vector2f(bb.position.x + bb.size.x, player.getPosition().y));
                player.velocityX = 0;
            }
        }
    }

    if (foundPlatform && platformVelocity != sf::Vector2f(0.f, 0.f)) {
        for (auto& p : platforms) {
            if (!p.isVisible || !p.isMoving) continue;
            sf::FloatRect pb = player.getGlobalBounds();
            sf::FloatRect bb = p.shape.getGlobalBounds();
            if (pb.position.y + pb.size.y >= bb.position.y - 2 &&
                pb.position.y + pb.size.y <= bb.position.y + 10 &&
                pb.position.x + pb.size.x > bb.position.x + 5 &&
                pb.position.x < bb.position.x + bb.size.x - 5) {
                player.setPosition(sf::Vector2f(player.getPosition().x, bb.position.y - player.PLAYER_HEIGHT));
                player.velocityY = 0;
                player.onGround = true;
                break;
            }
        }
    }

    if (finished) {
        showVictoryCongrats = true;
        victoryCongratsTimer = 2.0f;
        player.velocityX = 0;
        player.velocityY = 0;
        return;
    }

    if (player.getPosition().y > (float)windowSize.y + 300.f) {
        player.score = std::max(0, player.score - 30);
        player.setPosition(sf::Vector2f(player.startX, player.startY));
        player.velocityX = 0.f;
        player.velocityY = 0.f;
        player.onGround = true;
        player.jumpsLeft = 2;
        visitedPlatformsCount = 0;
        for (auto& p : platforms) p.visited = false;
        currentTrap = nullptr;
        showRiddle = false;
    }
}

// Генерация платформ
void createPlatformsForReserve(int reserveType) {
    platforms.clear();
    coins.clear();
    float screenH = (float)windowSize.y;
    float baseY = screenH * 0.65f;

    if (backgroundTextures[reserveType].getSize().x > 0) {
        backgroundRect.setTexture(&backgroundTextures[reserveType]);
        backgroundRect.setSize(sf::Vector2f(12000.0f, 4000.0f));
        backgroundRect.setPosition(sf::Vector2f(-2500.0f, -1500.0f));
    }
    else {
        backgroundRect.setFillColor(sf::Color(135, 206, 235));
        backgroundRect.setSize(sf::Vector2f(12000.0f, 4000.0f));
        backgroundRect.setPosition(sf::Vector2f(-2500.0f, -1500.0f));
    }

    static const vector<vector<pair<string, vector<string>>>> allQuestions = {
        {{"Сколько видов птиц в Беловежской пуще?", {"около 250", "около 200", "около 300", "около 150"}},
         {"Площадь Беловежской пущи (тыс. га)?", {"152", "148", "156", "144"}},
         {"Какой крупный хищник водится в пуще?", {"волк", "рысь", "лиса", "медведь"}},
         {"Сколько видов млекопитающих?", {"около 60", "около 50", "около 70", "около 80"}}},
        {{"Сколько озёр в Браславской группе?", {"около 70", "около 50", "около 80", "около 60"}},
         {"Глубина озера Струсто (м)?", {"43", "38", "52", "47"}},
         {"Сколько островов на озёрах?", {"около 200", "около 150", "около 250", "около 180"}},
         {"Какая рыба водится в озёрах?", {"угорь", "щука", "окунь", "плотва"}}},
        {{"Площадь озера Нарочь (км²)?", {"79.6", "78.2", "81.0", "76.5"}},
         {"Глубина озера Нарочь (м)?", {"24", "22", "26", "20"}},
         {"Сколько видов рыб в озере?", {"32", "29", "35", "26"}},
         {"Какая река вытекает из озера?", {"Нарочь", "Вилия", "Свислочь", "Нёман"}}},
        {{"Процент болот в заповеднике?", {"50%", "47%", "53%", "44%"}},
         {"Сколько видов растений?", {"около 800", "около 700", "около 900", "около 600"}},
         {"Какая птица гнездится в дубравах?", {"большой подорлик", "орёл", "сокол", "ястреб"}},
         {"Площадь заповедника (тыс. га)?", {"82", "79", "85", "76"}}},
        {{"Год основания заповедника?", {"1925", "1928", "1922", "1930"}},
         {"Сколько видов млекопитающих?", {"56", "53", "59", "50"}},
         {"Какой вид восстановили?", {"бобр", "выдра", "норка", "глухарь"}},
         {"Площадь заповедника (тыс. га)?", {"131", "127", "135", "124"}}},
        {{"Площадь заповедника (км²)?", {"2162", "2130", "2194", "2098"}},
         {"Год создания заповедника?", {"1988", "1986", "1990", "1984"}},
         {"Сколько населённых пунктов отселено?", {"около 90", "около 80", "около 100", "около 70"}},
         {"Какой хищник обитает?", {"рысь", "волк", "медведь", "лиса"}}}
    };

    static const vector<vector<float>> fixedY = {
        {0, -90, -190, -340, -490, -60, -200, -80, -240, -40, -190, 10},
        {0, -110, -240, -370, -0, -130, -260, -390, -300, 0, -95, -225},
        {0, -130, 20, -130, -260, -130, -260, -360, -80, -200, -330, -90},
        {0, -90, -220, -310, -440, -70, -190, -300, -200, -330, -10, -120},
        {0, -60, -190, -320, -450, -230, -20, -150, -280, -170, -300, -430},
        {0, -130, 80, -50, 100, -50, -180, -310, -440, -570, -0, -130}
    };

    int TOTAL = reserves[reserveType].platformsCount;
    float platformW = 180.0f, platformH = 45.0f, spacing = 520.0f;
    random_device rd;
    mt19937 g(rd());
    const float COIN_SIZE = 36.0f;

    for (int i = 0; i < TOTAL; i++) {
        Platform p;
        float x = 150.0f + (float)i * spacing;
        float y = baseY + fixedY[reserveType][i];
        if (i == 0) y = baseY;
        else if (i == TOTAL - 1) y = baseY + fixedY[reserveType][TOTAL - 1];

        p.shape.setSize(sf::Vector2f(platformW, platformH));
        if (platformTextures[reserveType].getSize().x > 0) {
            p.shape.setTexture(&platformTextures[reserveType]);
            p.shape.setFillColor(sf::Color::White);
        }
        else p.shape.setFillColor(sf::Color(160, 100, 60));
        p.shape.setPosition(sf::Vector2f(x, y));
        p.startX = x; p.startY = y;
        p.isVisible = true;
        p.moveTimer = (float)(rand() % 100) / 10.0f;
        p.isMoving = false;
        p.isDisappearing = false;

        if (i > 0 && i < TOTAL - 1 && (i == 2 || i == 5 || i == 7 || i == 9)) {
            p.isTrap = true;
            int qi = (i == 2) ? 0 : (i == 5) ? 1 : (i == 7) ? 2 : 3;
            p.question = allQuestions[reserveType][qi].first;
            auto shuf = allQuestions[reserveType][qi].second;
            shuffle(shuf.begin(), shuf.end(), g);
            p.answers = shuf;
            for (int a = 0; a < 4; a++) if (shuf[a] == allQuestions[reserveType][qi].second[0]) { p.correctAnswer = a; break; }
        }

        if (!p.isTrap && i > 0 && i < TOTAL - 1 && (i == 3 || i == 8)) p.isDisappearing = true;
        if (!p.isTrap && !p.isDisappearing && i > 0 && i < TOTAL - 1 && (i == 4 || i == 6)) {
            p.isMoving = true;
            p.moveVertical = (i % 2 == 0);
            p.moveSpeed = 2.5f;
            p.moveRange = 60.0f;
        }
        p.isFinish = (i == TOTAL - 1);
        platforms.push_back(p);

        if (!p.isTrap && !p.isFinish && i > 0 && i % 2 == 0) {
            Coin coin;
            coin.sprite.emplace(coinTexture);
            sf::Vector2f coinPos(x + platformW / 2 - 18, y - 40.0f);
            coin.sprite->setPosition(coinPos);
            coin.startPos = coinPos;
            sf::Vector2u texSize = coinTexture.getSize();
            if (texSize.x > 0 && texSize.y > 0) {
                float scaleX = COIN_SIZE / (float)texSize.x;
                float scaleY = COIN_SIZE / (float)texSize.y;
                coin.sprite->setScale(sf::Vector2f(scaleX, scaleY));
            }
            coin.sprite->setOrigin(sf::Vector2f((float)texSize.x / 2.f, (float)texSize.y / 2.f));
            coins.push_back(coin);
        }
        if (!p.isTrap && !p.isFinish && i > 0 && i % 3 == 1 && i < TOTAL - 2) {
            Coin coin;
            coin.sprite.emplace(coinTexture);
            sf::Vector2f coinPos(x + platformW - 35, y - 40.0f);
            coin.sprite->setPosition(coinPos);
            coin.startPos = coinPos;
            sf::Vector2u texSize = coinTexture.getSize();
            if (texSize.x > 0 && texSize.y > 0) {
                float scaleX = COIN_SIZE / (float)texSize.x;
                float scaleY = COIN_SIZE / (float)texSize.y;
                coin.sprite->setScale(sf::Vector2f(scaleX, scaleY));
            }
            coin.sprite->setOrigin(sf::Vector2f((float)texSize.x / 2.f, (float)texSize.y / 2.f));
            coins.push_back(coin);
        }
    }
    totalPlatformsToVisit = TOTAL - 1;
}

// Перезапуск и инициализация уровня
void restartLevel() {
    player.setPosition(sf::Vector2f(player.startX, player.startY));
    player.velocityX = 0; player.velocityY = 0;
    player.onGround = true; player.jumpsLeft = 2;
    showRiddle = false; showVictory = false; showVictoryCongrats = false;
    currentTrap = nullptr;
    visitedPlatformsCount = 0;
    for (auto& p : platforms) {
        p.visited = false;
        p.isVisible = true;
        p.disappearTimer = 0;
        p.reappearTimer = 0;
        p.shape.setPosition(sf::Vector2f(p.startX, p.startY));
    }
    for (auto& c : coins) {
        c.collected = false;
        if (c.sprite) c.sprite->setPosition(c.startPos);
        c.rotation = 0;
    }
}

void initPlatformer(int levelType) {
    showRiddle = false; showVictory = false; showVictoryCongrats = false;
    currentTrap = nullptr;
    visitedPlatformsCount = 0;
    createPlatformsForReserve(levelType);
    player.setCharacterForReserve(levelType);
    if (!platforms.empty()) {
        float px = platforms[0].shape.getPosition().x + (platforms[0].shape.getSize().x / 2.0f) - (player.PLAYER_WIDTH / 2.0f);
        float py = platforms[0].shape.getPosition().y - player.PLAYER_HEIGHT;
        player.setPosition(sf::Vector2f(px, py));
        player.startX = px; player.startY = py;
    }
    player.velocityX = 0; player.velocityY = 0;
    player.onGround = true; player.jumpsLeft = 2;
    player.score = 0;
    currentCameraPos = sf::Vector2f(player.startX + player.PLAYER_WIDTH / 2.0f, player.startY + player.PLAYER_HEIGHT / 2.0f);
    targetCameraPos = currentCameraPos;
}

void HideConsole() { ShowWindow(GetConsoleWindow(), SW_HIDE); }

// ========== ДОБАВЛЕННАЯ ФУНКЦИЯ ДЛЯ ОТРИСОВКИ ЗАГРУЗКИ ==========
void drawLoading(sf::RenderWindow& window, float progress, const sf::Texture& bgTex) {
    window.clear();
    sf::RectangleShape bg(sf::Vector2f((float)window.getSize().x, (float)window.getSize().y));
    if (bgTex.getSize().x > 0) {
        bg.setTexture(&bgTex);
    }
    else {
        bg.setFillColor(sf::Color(50, 50, 50));
    }
    window.draw(bg);

    // Оранжевая полоса загрузки
    float barWidth = 600.f;
    float barHeight = 40.f;
    float x = (window.getSize().x - barWidth) / 2.f;
    float y = (window.getSize().y - barHeight) / 2.f + 100.f;

    sf::RectangleShape barBg(sf::Vector2f(barWidth, barHeight));
    barBg.setFillColor(sf::Color(100, 100, 100, 200));
    barBg.setPosition(sf::Vector2f(x, y));
    window.draw(barBg);

    sf::RectangleShape barFill(sf::Vector2f(barWidth * progress, barHeight));
    barFill.setFillColor(sf::Color(255, 165, 0)); 
    barFill.setPosition(sf::Vector2f(x, y));
    window.draw(barFill);

    window.display();

    // Обработка событий, чтобы окно не зависло
    while (const auto ev = window.pollEvent()) {
        if (ev->is<sf::Event::Closed>()) window.close();
    }
}

// ТОЧКА ВХОДА
int main() {
    HideConsole();
    srand((unsigned int)time(NULL));

    string exePath = getExecutablePath();

    initReservesInfo();
    loadInfoFromFiles(exePath);

    auto loadTexture = [&](sf::Texture& tex, const string& relativePath) -> bool {
        string fullPath = exePath + relativePath;
        if (tex.loadFromFile(fullPath)) return true;
        if (tex.loadFromFile(relativePath)) return true;
        return false;
        };

    auto openMusic = [&](unique_ptr<sf::Music>& music, const string& relativePath) -> bool {
        string fullPath = exePath + relativePath;
        if (music->openFromFile(fullPath)) return true;
        if (music->openFromFile(relativePath)) return true;
        return false;
        };

    // ====== ЗАГРУЖАЕМ ФОН ДЛЯ ЭКРАНА ЗАГРУЗКИ ======
    sf::Texture splashTexture;
    loadTexture(splashTexture, "assets/bg/fon.zastavka.png");

    // ====== СОЗДАНИЕ ОКНА ======
    sf::VideoMode dm = sf::VideoMode::getDesktopMode();
    windowSize = dm.size;
    sf::RenderWindow window(dm, Rus("Заповедная Беларусь"), sf::Style::Titlebar);
    window.setSize(sf::Vector2u(windowSize.x, windowSize.y));
    window.setPosition(sf::Vector2i(0, 0));

    HWND hwnd = window.getNativeHandle();
    if (hwnd) {
        LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
        style &= ~(WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU);
        SetWindowLongPtrW(hwnd, GWL_STYLE, style);

        LONG_PTR exStyle = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
        exStyle |= WS_EX_APPWINDOW;
        exStyle &= ~WS_EX_TOOLWINDOW;
        SetWindowLongPtrW(hwnd, GWL_EXSTYLE, exStyle);

        SetWindowPos(hwnd, HWND_TOP, 0, 0, windowSize.x, windowSize.y, SWP_FRAMECHANGED | SWP_SHOWWINDOW);

        wchar_t wBuffer[MAX_PATH];
        GetModuleFileNameW(NULL, wBuffer, MAX_PATH);
        wstring wExePath(wBuffer);
        size_t pos = wExePath.find_last_of(L"\\/");
        if (pos != wstring::npos) {
            wExePath = wExePath.substr(0, pos + 1);
        }
        wstring wIconPath = wExePath + L"assets/iconka.ico";
        HICON hIconBig = (HICON)LoadImageW(GetModuleHandle(NULL), wIconPath.c_str(), IMAGE_ICON,
            GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), LR_LOADFROMFILE);
        HICON hIconSmall = (HICON)LoadImageW(GetModuleHandle(NULL), wIconPath.c_str(), IMAGE_ICON,
            16, 16, LR_LOADFROMFILE);
        if (!hIconBig || !hIconSmall) {
            hIconBig = (HICON)LoadImageW(GetModuleHandle(NULL), L"assets/iconka.ico", IMAGE_ICON,
                GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), LR_LOADFROMFILE);
            hIconSmall = (HICON)LoadImageW(GetModuleHandle(NULL), L"assets/iconka.ico", IMAGE_ICON,
                16, 16, LR_LOADFROMFILE);
        }
        if (!hIconBig) hIconBig = LoadIcon(NULL, IDI_APPLICATION);
        if (!hIconSmall) hIconSmall = LoadIcon(NULL, IDI_APPLICATION);
        if (hIconBig) {
            SendMessageW(hwnd, WM_SETICON, ICON_BIG, (LPARAM)hIconBig);
            SetClassLongPtrW(hwnd, GCLP_HICON, (LONG_PTR)hIconBig);
        }
        if (hIconSmall) {
            SendMessageW(hwnd, WM_SETICON, ICON_SMALL, (LPARAM)hIconSmall);
            SetClassLongPtrW(hwnd, GCLP_HICONSM, (LONG_PTR)hIconSmall);
        }
    }

    window.setVerticalSyncEnabled(true);
    window.setFramerateLimit(60);

    // ========== ПРОГРЕСС ЗАГРУЗКИ ==========
    int loaded = 0;
    const int totalResources = 54; // общее количество загружаемых ресурсов
    auto updateProgress = [&]() {
        loaded++;
        drawLoading(window, (float)loaded / totalResources, splashTexture);
        };

    // ====== ЗАГРУЖАЕМ ВСЕ РЕСУРСЫ  ======
    if (!loadTexture(coinTexture, "assets/moneta.png")) {
        cout << "Ошибка загрузки assets/moneta.png" << endl;
    }
    updateProgress();

    if (!loadTexture(player.elenaTexture, "assets/pers/elena.png")) {
        cout << "Ошибка загрузки assets/pers/elena.png" << endl;
    }
    updateProgress();

    // Шрифт
    string fontPath = exePath + "assets/fonts/PressStart2P.ttf";
    if (!globalFont.openFromFile(fontPath))
        if (!globalFont.openFromFile("assets/fonts/PressStart2P.ttf"))
            globalFont.openFromFile("C:/Windows/Fonts/Arial.ttf");
    updateProgress();

    // Текстуры платформ (6)
    const char* platFiles[6] = {
        "assets/platform/platform_belovezh.png","assets/platform/platform_braslav.png","assets/platform/platform_naroch.png",
        "assets/platform/platform_pripyat.png","assets/platform/platform_berezinsky.png","assets/platform/platform_polesky.png"
    };
    for (int i = 0; i < 6; i++) {
        loadTexture(platformTextures[i], platFiles[i]); updateProgress();
    }

    // Фоны (6)
    const char* bgFiles[6] = {
        "assets/bg/bg_belovezh.png","assets/bg/bg_braslav.png","assets/bg/bg_naroch.png",
        "assets/bg/bg_pripyat.png","assets/bg/bg_berezinsky.png","assets/bg/bg_polesky.png"
    };
    for (int i = 0; i < 6; i++) {
        loadTexture(backgroundTextures[i], bgFiles[i]); updateProgress();
    }

    // Карта
    loadTexture(mapTexture, "assets/bg/map.png"); updateProgress();
    if (mapTexture.getSize().x > 0) {
        mapRect.setTexture(&mapTexture);
        mapRect.setSize(sf::Vector2f((float)windowSize.x, (float)windowSize.y));
        mapRect.setPosition(sf::Vector2f(0.f, 0.f));
    }

    // Фоны для информационных окон (6)
    const char* infoBgFiles[6] = {
        "assets/bg/fon.bp.png","assets/bg/fon.braslav.png","assets/bg/fon.naroch.png",
        "assets/bg/fon.prip.png","assets/bg/fon.berezinsk.png","assets/bg/fon.poless.png"
    };
    for (int i = 0; i < 6; i++) {
        loadTexture(infoBgReserve[i], infoBgFiles[i]); updateProgress();
        infoBgReserveRect[i].setSize(sf::Vector2f((float)windowSize.x, (float)windowSize.y));
        if (infoBgReserve[i].getSize().x > 0) infoBgReserveRect[i].setTexture(&infoBgReserve[i]);
        else infoBgReserveRect[i].setFillColor(sf::Color(240, 225, 180));
    }

    // Остальные фоны
    loadTexture(infoBgTexture, "assets/bg/fon.info.png"); updateProgress();
    infoBgTexture.setSmooth(true);
    infoBgRect.setSize(sf::Vector2f((float)windowSize.x, (float)windowSize.y));
    if (infoBgTexture.getSize().x > 0) infoBgRect.setTexture(&infoBgTexture);
    else infoBgRect.setFillColor(sf::Color(240, 225, 180));

    loadTexture(universalInfoBg, "assets/bg/fon.uznatifo.png"); updateProgress();
    universalInfoBgRect.setSize(sf::Vector2f((float)windowSize.x, (float)windowSize.y));
    if (universalInfoBg.getSize().x > 0) universalInfoBgRect.setTexture(&universalInfoBg);
    else universalInfoBgRect.setFillColor(sf::Color(0, 20, 10));

    loadTexture(testBg, "assets/bg/fon.testa.png"); updateProgress();
    testBgRect.setSize(sf::Vector2f((float)windowSize.x, (float)windowSize.y));
    if (testBg.getSize().x > 0) testBgRect.setTexture(&testBg);
    else testBgRect.setFillColor(sf::Color(100, 80, 40));

    loadTexture(victoryBgTexture, "assets/bg/fon.win.png"); updateProgress();

    // Кнопки (6 основных)
    vector<sf::Texture> buttonTextures(6);
    vector<sf::Sprite> buttonSprites;
    buttonSprites.reserve(6);
    sf::Vector2f positions[6] = {
        {0.33f, 0.77f}, {0.53f, 0.28f}, {0.50f, 0.45f},
        {0.73f, 0.48f}, {0.65f, 0.78f}, {0.75f, 0.82f}
    };
    const char* buttonFiles[6] = {
        "assets/button/button.belovezh.png","assets/button/button.braslav.png","assets/button/button.naroch.png",
        "assets/button/button.pripyat.png","assets/button/button.berezinsky.png","assets/button/button.polesky.png"
    };
    const float BUTTON_SCALE = 0.28f;
    sf::FloatRect mapBounds = mapRect.getGlobalBounds();
    for (int i = 0; i < 6; i++) {
        loadTexture(buttonTextures[i], buttonFiles[i]); updateProgress();
        buttonSprites.emplace_back(buttonTextures[i]);
        buttonSprites[i].setScale(sf::Vector2f(BUTTON_SCALE, BUTTON_SCALE));
        sf::Vector2u texSize = buttonTextures[i].getSize();
        buttonSprites[i].setOrigin(sf::Vector2f((float)texSize.x / 2.f, (float)texSize.y / 2.f));
        float x = mapBounds.position.x + positions[i].x * mapBounds.size.x;
        float y = mapBounds.position.y + positions[i].y * mapBounds.size.y;
        buttonSprites[i].setPosition(sf::Vector2f(x, y));
    }

    // Остальные кнопки
    sf::Texture uznatInfoTexture, vernutsaTexture;
    loadTexture(uznatInfoTexture, "assets/button/button.uznat.info.png"); updateProgress();
    loadTexture(vernutsaTexture, "assets/button/button.vernutsa.png"); updateProgress();
    optional<sf::Sprite> uznatInfoSprite, vernutsaSprite;
    if (uznatInfoTexture.getSize().x > 0) uznatInfoSprite.emplace(uznatInfoTexture);
    if (vernutsaTexture.getSize().x > 0) vernutsaSprite.emplace(vernutsaTexture);

    optional<sf::Sprite> infoBackButtonSprite;
    if (vernutsaTexture.getSize().x > 0) infoBackButtonSprite.emplace(vernutsaTexture);

    optional<sf::Sprite> exitToMapPauseBtnSprite;
    if (vernutsaTexture.getSize().x > 0) exitToMapPauseBtnSprite.emplace(vernutsaTexture);

    sf::Texture continueBtnTexture, restartBtnTexture, soundOnTexture, soundOffTexture;
    optional<sf::Sprite> continueBtnSprite, restartBtnSprite, soundPauseBtnSprite, soundSettingsBtnSprite;

    loadTexture(continueBtnTexture, "assets/button/prodolg.png"); updateProgress();
    if (continueBtnTexture.getSize().x > 0) continueBtnSprite.emplace(continueBtnTexture);
    loadTexture(restartBtnTexture, "assets/button/zanovo.png"); updateProgress();
    if (restartBtnTexture.getSize().x > 0) restartBtnSprite.emplace(restartBtnTexture);
    loadTexture(soundOnTexture, "assets/button/zv.vkl.png"); updateProgress();
    loadTexture(soundOffTexture, "assets/button/zv.vikl.png"); updateProgress();
    if (soundOnTexture.getSize().x > 0 && soundOffTexture.getSize().x > 0) {
        soundPauseBtnSprite.emplace(soundOnTexture);
        soundSettingsBtnSprite.emplace(soundOnTexture);
    }

    sf::Texture aboutSettingsTexture, exitSettingsTexture;
    optional<sf::Sprite> aboutSettingsBtnSprite, exitSettingsBtnSprite;
    loadTexture(aboutSettingsTexture, "assets/button/obigre.png"); updateProgress();
    if (aboutSettingsTexture.getSize().x > 0) aboutSettingsBtnSprite.emplace(aboutSettingsTexture);
    loadTexture(exitSettingsTexture, "assets/button/vihodizigri.png"); updateProgress();
    if (exitSettingsTexture.getSize().x > 0) exitSettingsBtnSprite.emplace(exitSettingsTexture);

    sf::Texture helpSettingsTexture;
    optional<sf::Sprite> helpSettingsBtnSprite;
    loadTexture(helpSettingsTexture, "assets/button/sprauka.png"); updateProgress();
    if (helpSettingsTexture.getSize().x > 0) {
        helpSettingsBtnSprite.emplace(helpSettingsTexture);
        std::cout << "Кнопка справки загружена" << std::endl;
    }
    else {
        std::cout << "Не удалось загрузить assets/button/sprauka.png" << std::endl;
    }

    // Диалог подтверждения
    sf::Texture confirmYesTexture, confirmNoTexture, confirmBgTexture;
    loadTexture(confirmYesTexture, "assets/button/da.png"); updateProgress();
    loadTexture(confirmNoTexture, "assets/button/net.png"); updateProgress();
    loadTexture(confirmBgTexture, "assets/bg/confirm_bg.png"); updateProgress();

    optional<sf::Sprite> confirmYesSprite, confirmNoSprite;
    if (confirmYesTexture.getSize().x > 0) {
        confirmYesSprite.emplace(confirmYesTexture);
        confirmYesSprite->setOrigin(sf::Vector2f((float)confirmYesTexture.getSize().x / 2.f, (float)confirmYesTexture.getSize().y / 2.f));
    }
    if (confirmNoTexture.getSize().x > 0) {
        confirmNoSprite.emplace(confirmNoTexture);
        confirmNoSprite->setOrigin(sf::Vector2f((float)confirmNoTexture.getSize().x / 2.f, (float)confirmNoTexture.getSize().y / 2.f));
    }
    sf::Vector2f originalConfirmYesScale = confirmYesSprite ? confirmYesSprite->getScale() : sf::Vector2f(1.f, 1.f);
    sf::Vector2f originalConfirmNoScale = confirmNoSprite ? confirmNoSprite->getScale() : sf::Vector2f(1.f, 1.f);
    float confirmBtnWidth = 200, confirmBtnHeight = 80;

    // Музыка
    forestMusic = make_unique<sf::Music>();
    waterMusic = make_unique<sf::Music>();
    menuMusic = make_unique<sf::Music>();
    belovezhMusic = make_unique<sf::Music>();

    openMusic(forestMusic, "assets/fon.music/priroda-rodnik.mp3"); updateProgress();
    openMusic(waterMusic, "assets/fon.music/priroda-osennie-pticy.mp3"); updateProgress();
    openMusic(menuMusic, "assets/fon.music/priroda-osennie-pticy.mp3"); updateProgress();
    openMusic(belovezhMusic, "assets/fon.music/pesnyar.mp3"); updateProgress();

    forestMusic->setVolume(30);
    waterMusic->setVolume(30);
    menuMusic->setVolume(40);
    belovezhMusic->setVolume(35);
    menuMusic->play();

    // Текстовые файлы уже загружены в начале, но мы не обновляли прогресс — сделаем это сейчас
    for (int i = 0; i < 6; ++i) updateProgress();

    // Настройка кнопок (масштабы) и прочие переменные
    vector<sf::Vector2f> originalScales;
    for (auto& spr : buttonSprites) {
        originalScales.push_back(spr.getScale());
    }

    auto setupBtnScale = [&](optional<sf::Sprite>& spr, const sf::Texture& tex, float targetWidth, float targetHeight, sf::Vector2f& outScale) {
        if (spr) {
            sf::Vector2u texSize = tex.getSize();
            float scaleX = targetWidth / (float)texSize.x;
            float scaleY = targetHeight / (float)texSize.y;
            float scale = min(scaleX, scaleY);
            spr->setScale(sf::Vector2f(scale, scale));
            outScale = spr->getScale();
        }
        else outScale = sf::Vector2f(1.f, 1.f);
        };

    sf::Vector2f originalUznatScale, originalVernutsaScale;
    sf::Vector2f originalContinueScale, originalRestartScale, originalSoundPauseScale, originalExitToMapScale;
    sf::Vector2f originalSoundSettingsScale, originalAboutScale, originalHelpScale, originalExitScale;

    float btnW_victory = 600, btnH_victory = 100;
    setupBtnScale(uznatInfoSprite, uznatInfoTexture, btnW_victory, btnH_victory, originalUznatScale);
    setupBtnScale(vernutsaSprite, vernutsaTexture, btnW_victory, btnH_victory, originalVernutsaScale);

    float btnW_pause = 500, btnH_pause = 90;
    setupBtnScale(continueBtnSprite, continueBtnTexture, btnW_pause, btnH_pause, originalContinueScale);
    setupBtnScale(restartBtnSprite, restartBtnTexture, btnW_pause, btnH_pause, originalRestartScale);
    setupBtnScale(soundPauseBtnSprite, soundOnTexture, btnW_pause, btnH_pause, originalSoundPauseScale);
    setupBtnScale(exitToMapPauseBtnSprite, vernutsaTexture, btnW_pause, btnH_pause, originalExitToMapScale);
    setupBtnScale(soundSettingsBtnSprite, soundOnTexture, btnW_pause, btnH_pause, originalSoundSettingsScale);
    setupBtnScale(aboutSettingsBtnSprite, aboutSettingsTexture, btnW_pause, btnH_pause, originalAboutScale);
    setupBtnScale(helpSettingsBtnSprite, helpSettingsTexture, btnW_pause, btnH_pause, originalHelpScale);
    setupBtnScale(exitSettingsBtnSprite, exitSettingsTexture, btnW_pause, btnH_pause, originalExitScale);

    if (confirmYesSprite) {
        sf::Vector2u texSize = confirmYesTexture.getSize();
        float scaleX = confirmBtnWidth / (float)texSize.x;
        float scaleY = confirmBtnHeight / (float)texSize.y;
        float scale = min(scaleX, scaleY);
        confirmYesSprite->setScale(sf::Vector2f(scale, scale));
        originalConfirmYesScale = confirmYesSprite->getScale();
    }
    if (confirmNoSprite) {
        sf::Vector2u texSize = confirmNoTexture.getSize();
        float scaleX = confirmBtnWidth / (float)texSize.x;
        float scaleY = confirmBtnHeight / (float)texSize.y;
        float scale = min(scaleX, scaleY);
        confirmNoSprite->setScale(sf::Vector2f(scale, scale));
        originalConfirmNoScale = confirmNoSprite->getScale();
    }

    // ========== ОСТАЛЬНЫЕ ПЕРЕМЕННЫЕ ==========
    enum GameState { SPLASH_SCREEN, MAP, GAME, INFO };
    GameState gameState = SPLASH_SCREEN;
    sf::Clock splashClock, clock;
    int sel = 0;
    float infoScroll = 0.0f;

    bool settingsMenuOpen = false;
    float btnWidth = 500;
    float btnHeight = 90;
    float startY_btn = (float)windowSize.y / 2 - 180;
    float btnSpacing = 30;
    sf::Vector2f soundSettingsBtnPos((float)windowSize.x / 2 - btnWidth / 2, startY_btn);
    sf::Vector2f aboutBtnPos((float)windowSize.x / 2 - btnWidth / 2, startY_btn + btnHeight + btnSpacing);
    sf::Vector2f helpSettingsBtnPos((float)windowSize.x / 2 - btnWidth / 2, startY_btn + 2 * (btnHeight + btnSpacing));
    sf::Vector2f exitSettingsBtnPos((float)windowSize.x / 2 - btnWidth / 2, startY_btn + 3 * (btnHeight + btnSpacing));

    bool showAbout = false;
    sf::RectangleShape aboutPaperBox(sf::Vector2f(1100, 600));
    aboutPaperBox.setTexture(&infoBgTexture);
    aboutPaperBox.setPosition(sf::Vector2f((float)windowSize.x / 2 - 550, (float)windowSize.y / 2 - 300));
    sf::Text aboutText(globalFont, Rus("Образовательная игра \"Заповедная Беларусь\"\n\nРазработала: Крицкая Юлиана Андреевна,\nучащаяся группы ПЗТ-45\n\nИгра создана на библиотеке SFML 3.1.0\n\nЦель игры: познакомиться с заповедниками и\nнациональными парками Беларуси\n\n© 2026"), 24);
    aboutText.setFillColor(sf::Color::Black);
    aboutText.setPosition(sf::Vector2f(aboutPaperBox.getPosition().x + 50, aboutPaperBox.getPosition().y + 180));
    sf::RectangleShape aboutCloseButton(sf::Vector2f(40, 40));
    aboutCloseButton.setFillColor(sf::Color(200, 0, 0, 200));
    aboutCloseButton.setOutlineThickness(2);
    aboutCloseButton.setOutlineColor(sf::Color::White);
    aboutCloseButton.setPosition(sf::Vector2f(aboutPaperBox.getPosition().x + aboutPaperBox.getSize().x - 50, aboutPaperBox.getPosition().y + 10));
    sf::Text aboutCloseText(globalFont, Rus("X"), 28);
    aboutCloseText.setFillColor(sf::Color::White);
    aboutCloseText.setPosition(sf::Vector2f(aboutCloseButton.getPosition().x + 20 - aboutCloseText.getLocalBounds().size.x / 2, aboutCloseButton.getPosition().y + 20 - aboutCloseText.getLocalBounds().size.y / 2));

    // ========== ЗАСТАВКА ==========
    sf::RectangleShape splashBg(sf::Vector2f((float)windowSize.x, (float)windowSize.y));
    splashBg.setFillColor(sf::Color::Black);
    sf::Text splashText(globalFont, Rus("ЗАПОВЕДНАЯ БЕЛАРУСЬ"), 90);
    splashText.setFillColor(sf::Color(255, 215, 0));
    splashText.setStyle(sf::Text::Bold);
    splashText.setPosition(sf::Vector2f((float)windowSize.x / 2 - splashText.getLocalBounds().size.x / 2, (float)windowSize.y / 2 - 100));
    sf::Text splashSubText(globalFont, Rus("Образовательная игра о природе Беларуси"), 40);
    splashSubText.setFillColor(sf::Color::White);
    splashSubText.setPosition(sf::Vector2f((float)windowSize.x / 2 - splashSubText.getLocalBounds().size.x / 2, (float)windowSize.y / 2 + 80));

    // ========== КУРСОР ==========
    window.setMouseCursorVisible(false);
    sf::Texture cursorNormalTex, cursorHoverTex;
    bool cursorVisible = true;
    float cursorIdleTime = 0.0f;
    const float CURSOR_HIDE_DELAY = 3.0f;
    std::optional<sf::Sprite> cursorMainSpr, cursorShadowSpr;
    sf::CircleShape cursorFallback;
    bool usingHoverCursor = false;
    sf::Vector2f cursorShadowOffset(4.f, 4.f);

    if (loadTexture(cursorNormalTex, "assets/cursor/my_cursor.png")) {
        if (!loadTexture(cursorHoverTex, "assets/cursor/my_cursor1.png"))
            cursorHoverTex = cursorNormalTex;
        const float DESIRED_CURSOR_WIDTH = 32.0f;
        sf::Vector2u normSize = cursorNormalTex.getSize();
        float scale = DESIRED_CURSOR_WIDTH / (float)normSize.x;
        cursorMainSpr.emplace(cursorNormalTex);
        cursorMainSpr->setOrigin(sf::Vector2f((float)normSize.x / 2.f, (float)normSize.y / 2.f));
        cursorMainSpr->setScale(sf::Vector2f(scale, scale));
        cursorShadowSpr.emplace(cursorNormalTex);
        cursorShadowSpr->setOrigin(sf::Vector2f((float)normSize.x / 2.f, (float)normSize.y / 2.f));
        cursorShadowSpr->setScale(sf::Vector2f(scale, scale));
        cursorShadowSpr->setColor(sf::Color(0, 0, 0, 120));
    }
    else {
        cursorFallback.setRadius(16.f);
        cursorFallback.setFillColor(sf::Color::Yellow);
        cursorFallback.setOutlineThickness(2.f);
        cursorFallback.setOutlineColor(sf::Color::Black);
        cursorFallback.setOrigin(sf::Vector2f(16.f, 16.f));
    }

    sf::View defaultView(sf::FloatRect(sf::Vector2f(0, 0), sf::Vector2f((float)windowSize.x, (float)windowSize.y)));

    // ====================== ГЛАВНЫЙ ЦИКЛ ======================
    while (window.isOpen()) {
        float dt = clock.restart().asSeconds();
        if (dt > 0.02f) dt = 0.02f;

        cursorIdleTime += dt;

        // ========== УПРАВЛЕНИЕ КУРСОРОМ ==========
        if (gameState == GAME && !showRiddle && !paused && !showVictory && !showVictoryCongrats) {
            cursorVisible = false;
        }
        else if (showRiddle || paused || showVictory || showVictoryCongrats) {
            cursorVisible = true;
            cursorIdleTime = 0.0f;
        }
        else {
            if (cursorIdleTime > CURSOR_HIDE_DELAY && cursorVisible) {
                cursorVisible = false;
            }
        }

        if (showVictoryCongrats) {
            victoryCongratsTimer -= dt;
            if (victoryCongratsTimer <= 0.0f) { showVictoryCongrats = false; showVictory = true; }
        }
        if (gameState == SPLASH_SCREEN && splashClock.getElapsedTime().asSeconds() > 5.0f) gameState = MAP;

        for (auto it = particles.begin(); it != particles.end();) {
            it->lifetime -= dt;
            if (it->lifetime <= 0) it = particles.erase(it);
            else {
                it->shape.move(it->velocity * dt * 100.0f);
                uint8_t alpha = (uint8_t)(200 * it->lifetime);
                it->shape.setFillColor(sf::Color(100, 255, 100, alpha));
                ++it;
            }
        }

        if (gameState == GAME && !showRiddle && !paused && !showVictory && !showVictoryCongrats) {
            for (auto& coin : coins) {
                if (!coin.collected && coin.sprite) {
                    coin.bobOffset += dt * 5.0f;
                    float yOffset = sin(coin.bobOffset) * 10.0f;
                    coin.sprite->setPosition(sf::Vector2f(coin.startPos.x, coin.startPos.y + yOffset));
                    coin.rotation += dt * 300.0f;
                    coin.sprite->setRotation(sf::degrees(coin.rotation));
                }
            }
            player.velocityX = 0;
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A)) player.velocityX = -550.0f;
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D)) player.velocityX = 550.0f;
            bool jp = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W);
            if (jp && !player.jumpKeyPressed) {
                if (player.onGround) { player.velocityY = -520.0f; player.onGround = false; player.jumpsLeft = 1; }
                else if (player.jumpsLeft > 0) { player.velocityY = -450.0f; player.jumpsLeft--; }
            }
            player.jumpKeyPressed = jp;
            player.velocityY += 1500.0f * dt;
            if (player.velocityY > 950.0f) player.velocityY = 950.0f;
            player.updateAnimation(dt);
            handleCollisions(dt);
            for (auto& coin : coins) {
                if (!coin.collected && coin.sprite && player.getGlobalBounds().findIntersection(coin.sprite->getGlobalBounds()).has_value()) {
                    coin.collected = true;
                    player.score += 15;
                }
            }
        }

        // ========== ОБРАБОТКА СОБЫТИЙ ==========
        while (const auto ev = window.pollEvent()) {
            if (ev->is<sf::Event::MouseMoved>()) {
                cursorIdleTime = 0.0f;
                if (!cursorVisible && !(gameState == GAME && !showRiddle && !paused && !showVictory && !showVictoryCongrats)) {
                    cursorVisible = true;
                }
            }
            if (ev->is<sf::Event::Closed>()) window.close();

            if (const auto* key = ev->getIf<sf::Event::KeyPressed>()) {
                if (gameState == GAME && key->code == sf::Keyboard::Key::Escape && !showRiddle && !showVictory && !showVictoryCongrats)
                    paused = !paused;
                else if (gameState == INFO && key->scancode == sf::Keyboard::Scancode::Escape) {
                    gameState = MAP; infoScroll = 0; window.setView(defaultView);
                    if (menuMusic) menuMusic->play();
                }
                else if (gameState == MAP && key->scancode == sf::Keyboard::Scancode::Escape) {
                    settingsMenuOpen = !settingsMenuOpen;
                    if (!settingsMenuOpen) showAbout = false;
                }
                if (showExitConfirm) {
                    showExitConfirm = false;
                }
            }
            if (const auto* wheel = ev->getIf<sf::Event::MouseWheelScrolled>()) {
                if (gameState == INFO) infoScroll -= wheel->delta * 50.0f;
            }
            if (auto me = ev->getIf<sf::Event::MouseButtonPressed>()) {
                sf::Vector2f mousePos((float)me->position.x, (float)me->position.y);

                if (showExitConfirm) {
                    if (confirmYesSprite && confirmYesSprite->getGlobalBounds().contains(mousePos)) {
                        window.close();
                    }
                    else if (confirmNoSprite && confirmNoSprite->getGlobalBounds().contains(mousePos)) {
                        showExitConfirm = false;
                    }
                    continue;
                }

                if (gameState == MAP) {
                    if (showAbout && aboutCloseButton.getGlobalBounds().contains(mousePos)) showAbout = false;
                    if (settingsMenuOpen) {
                        if (soundSettingsBtnSprite && soundSettingsBtnSprite->getGlobalBounds().contains(mousePos)) {
                            soundEnabled = !soundEnabled;
                            if (soundEnabled) {
                                forestMusic->setVolume(30); waterMusic->setVolume(30); menuMusic->setVolume(40); belovezhMusic->setVolume(35);
                                if (soundSettingsBtnSprite) soundSettingsBtnSprite->setTexture(soundOnTexture);
                                if (soundPauseBtnSprite) soundPauseBtnSprite->setTexture(soundOnTexture);
                            }
                            else {
                                forestMusic->setVolume(0); waterMusic->setVolume(0); menuMusic->setVolume(0); belovezhMusic->setVolume(0);
                                if (soundSettingsBtnSprite) soundSettingsBtnSprite->setTexture(soundOffTexture);
                                if (soundPauseBtnSprite) soundPauseBtnSprite->setTexture(soundOffTexture);
                            }
                        }
                        else if (aboutSettingsBtnSprite && aboutSettingsBtnSprite->getGlobalBounds().contains(mousePos)) {
                            showAbout = true;
                        }
                        else if (helpSettingsBtnSprite && helpSettingsBtnSprite->getGlobalBounds().contains(mousePos)) {
                            OpenHelp(exePath);
                        }
                        else if (exitSettingsBtnSprite && exitSettingsBtnSprite->getGlobalBounds().contains(mousePos)) {
                            showExitConfirm = true;
                            if (confirmYesSprite && confirmNoSprite) {
                                float totalWidth = confirmBtnWidth * 2 + 40;
                                float startX = ((float)windowSize.x - totalWidth) / 2;
                                float startY = (float)windowSize.y / 2 + 100;
                                confirmYesSprite->setPosition(sf::Vector2f(startX + confirmBtnWidth / 2, startY + confirmBtnHeight / 2));
                                confirmNoSprite->setPosition(sf::Vector2f(startX + confirmBtnWidth + 40 + confirmBtnWidth / 2, startY + confirmBtnHeight / 2));
                            }
                        }
                    }
                    else {
                        for (int i = 0; i < 6; i++) {
                            if (buttonSprites[i].getGlobalBounds().contains(mousePos)) {
                                sel = i; gameState = GAME;
                                forestMusic->stop(); waterMusic->stop(); menuMusic->stop(); belovezhMusic->stop();
                                if (sel == 0) { if (belovezhMusic) belovezhMusic->play(); }
                                else if (sel == 1 || sel == 2 || sel == 3 || sel == 4) { if (forestMusic) forestMusic->play(); }
                                else if (sel == 5) { if (waterMusic) waterMusic->play(); }
                                initPlatformer(sel);
                                break;
                            }
                        }
                    }
                }
                else if (gameState == GAME && showRiddle && currentTrap) {
                    for (int i = 0; i < 4; i++) {
                        sf::FloatRect ansRect = makeRect((float)windowSize.x / 2 - 500, (float)windowSize.y / 2 - 50 + i * 95, 1000, 80);
                        if (ansRect.contains(mousePos)) {
                            if (i == currentTrap->correctAnswer) {
                                currentTrap->visited = true; visitedPlatformsCount++; player.score += 50;
                                showRiddle = false; currentTrap = nullptr;
                                cursorIdleTime = 0.0f;
                            }
                            else {
                                player.setPosition(sf::Vector2f(player.startX, player.startY));
                                player.velocityX = 0; player.velocityY = 0;
                                player.onGround = true; player.jumpsLeft = 2;
                                player.score = max(0, player.score - 30);
                                showRiddle = false; currentTrap = nullptr;
                                cursorIdleTime = 0.0f;
                            }
                            break;
                        }
                    }
                }
                else if (gameState == GAME && showVictory) {
                    float btnW = 600, btnH = 100, yStart = (float)windowSize.y / 2 + 80, spacing = 40;
                    float uznatX = (float)windowSize.x / 2 - btnW - spacing / 2;
                    float vernutsaX = (float)windowSize.x / 2 + spacing / 2;
                    if (uznatInfoSprite && uznatInfoSprite->getGlobalBounds().contains(mousePos)) {
                        gameState = INFO; showVictory = false;
                        forestMusic->stop(); waterMusic->stop(); belovezhMusic->stop();
                    }
                    else if (vernutsaSprite && vernutsaSprite->getGlobalBounds().contains(mousePos)) {
                        gameState = MAP; showVictory = false; window.setView(defaultView);
                        forestMusic->stop(); waterMusic->stop(); belovezhMusic->stop(); menuMusic->play();
                    }
                }
                else if (gameState == GAME && paused) {
                    if (continueBtnSprite && continueBtnSprite->getGlobalBounds().contains(mousePos)) paused = false;
                    else if (restartBtnSprite && restartBtnSprite->getGlobalBounds().contains(mousePos)) { restartLevel(); paused = false; }
                    else if (soundPauseBtnSprite && soundPauseBtnSprite->getGlobalBounds().contains(mousePos)) {
                        soundEnabled = !soundEnabled;
                        if (soundEnabled) {
                            forestMusic->setVolume(30); waterMusic->setVolume(30); menuMusic->setVolume(40); belovezhMusic->setVolume(35);
                            soundPauseBtnSprite->setTexture(soundOnTexture);
                            if (soundSettingsBtnSprite) soundSettingsBtnSprite->setTexture(soundOnTexture);
                        }
                        else {
                            forestMusic->setVolume(0); waterMusic->setVolume(0); menuMusic->setVolume(0); belovezhMusic->setVolume(0);
                            soundPauseBtnSprite->setTexture(soundOffTexture);
                            if (soundSettingsBtnSprite) soundSettingsBtnSprite->setTexture(soundOffTexture);
                        }
                    }
                    else if (exitToMapPauseBtnSprite && exitToMapPauseBtnSprite->getGlobalBounds().contains(mousePos)) {
                        gameState = MAP; paused = false; window.setView(defaultView);
                        forestMusic->stop(); waterMusic->stop(); belovezhMusic->stop(); menuMusic->play();
                    }
                }
                else if (gameState == INFO) {
                    sf::Vector2f btnSize(300, 70);
                    float paperBoxY = (float)windowSize.y / 2 - 300;
                    sf::Vector2f btnPos((float)windowSize.x / 2 - 150, paperBoxY + 560);
                    if ((infoBackButtonSprite && infoBackButtonSprite->getGlobalBounds().contains(mousePos)) ||
                        makeRect(btnPos.x, btnPos.y, btnSize.x, btnSize.y).contains(mousePos)) {
                        gameState = MAP; infoScroll = 0; window.setView(defaultView);
                        menuMusic->play();
                    }
                }
            }
        }

        // ========== ЭФФЕКТ УВЕЛИЧЕНИЯ ПРИ НАВЕДЕНИИ ==========
        sf::Vector2f mousePosF((float)sf::Mouse::getPosition(window).x, (float)sf::Mouse::getPosition(window).y);

        for (size_t i = 0; i < buttonSprites.size(); ++i) {
            bool isHover = buttonSprites[i].getGlobalBounds().contains(mousePosF);
            buttonSprites[i].setScale(originalScales[i] * (isHover ? 1.1f : 1.0f));
        }

        auto applyHover = [&](optional<sf::Sprite>& spr, const sf::Vector2f& origScale) {
            if (spr) {
                bool hover = spr->getGlobalBounds().contains(mousePosF);
                spr->setScale(origScale * (hover ? 1.1f : 1.0f));
            }
            };

        if (gameState == MAP && settingsMenuOpen) {
            applyHover(soundSettingsBtnSprite, originalSoundSettingsScale);
            applyHover(aboutSettingsBtnSprite, originalAboutScale);
            applyHover(helpSettingsBtnSprite, originalHelpScale);
            applyHover(exitSettingsBtnSprite, originalExitScale);
        }
        if (gameState == GAME) {
            if (showVictory) {
                applyHover(uznatInfoSprite, originalUznatScale);
                applyHover(vernutsaSprite, originalVernutsaScale);
            }
            else if (paused) {
                applyHover(continueBtnSprite, originalContinueScale);
                applyHover(restartBtnSprite, originalRestartScale);
                applyHover(soundPauseBtnSprite, originalSoundPauseScale);
                applyHover(exitToMapPauseBtnSprite, originalExitToMapScale);
            }
        }
        if (showExitConfirm) {
            applyHover(confirmYesSprite, originalConfirmYesScale);
            applyHover(confirmNoSprite, originalConfirmNoScale);
        }

        bool hover = false;
        if (cursorVisible) {
            if (gameState == MAP) {
                if (settingsMenuOpen) {
                    if ((soundSettingsBtnSprite && soundSettingsBtnSprite->getGlobalBounds().contains(mousePosF)) ||
                        (aboutSettingsBtnSprite && aboutSettingsBtnSprite->getGlobalBounds().contains(mousePosF)) ||
                        (helpSettingsBtnSprite && helpSettingsBtnSprite->getGlobalBounds().contains(mousePosF)) ||
                        (exitSettingsBtnSprite && exitSettingsBtnSprite->getGlobalBounds().contains(mousePosF)) ||
                        (showAbout && aboutCloseButton.getGlobalBounds().contains(mousePosF))) hover = true;
                }
                else {
                    for (auto& btn : buttonSprites)
                        if (btn.getGlobalBounds().contains(mousePosF)) { hover = true; break; }
                }
            }
            else if (gameState == GAME) {
                if (showRiddle && currentTrap) {
                    for (int i = 0; i < 4; ++i) {
                        sf::FloatRect ansRect = makeRect((float)windowSize.x / 2 - 500, (float)windowSize.y / 2 - 50 + i * 95, 1000, 80);
                        if (ansRect.contains(mousePosF)) { hover = true; break; }
                    }
                }
                else if (showVictory) {
                    float btnW = 600, btnH = 100, yStart = (float)windowSize.y / 2 + 80, spacing = 40;
                    float uznatX = (float)windowSize.x / 2 - btnW - spacing / 2;
                    float vernutsaX = (float)windowSize.x / 2 + spacing / 2;
                    sf::FloatRect uznatRect(sf::Vector2f(uznatX, yStart), sf::Vector2f(btnW, btnH));
                    sf::FloatRect vernutsaRect(sf::Vector2f(vernutsaX, yStart), sf::Vector2f(btnW, btnH));
                    if (uznatRect.contains(mousePosF) || vernutsaRect.contains(mousePosF)) hover = true;
                }
                else if (paused) {
                    if ((continueBtnSprite && continueBtnSprite->getGlobalBounds().contains(mousePosF)) ||
                        (restartBtnSprite && restartBtnSprite->getGlobalBounds().contains(mousePosF)) ||
                        (soundPauseBtnSprite && soundPauseBtnSprite->getGlobalBounds().contains(mousePosF)) ||
                        (exitToMapPauseBtnSprite && exitToMapPauseBtnSprite->getGlobalBounds().contains(mousePosF))) hover = true;
                }
            }
            else if (gameState == INFO) {
                sf::Vector2f btnSize(300, 70);
                sf::Vector2f btnPos((float)windowSize.x / 2 - 150, (float)windowSize.y / 2 - 300 + 560);
                if (makeRect(btnPos.x, btnPos.y, btnSize.x, btnSize.y).contains(mousePosF) ||
                    (infoBackButtonSprite && infoBackButtonSprite->getGlobalBounds().contains(mousePosF))) hover = true;
            }
        }
        if (hover != usingHoverCursor) {
            usingHoverCursor = hover;
            if (cursorMainSpr && cursorShadowSpr) {
                sf::Texture& newTex = usingHoverCursor ? cursorHoverTex : cursorNormalTex;
                cursorMainSpr->setTexture(newTex);
                cursorShadowSpr->setTexture(newTex);
            }
        }

        // ========== КАМЕРА ==========
        if (gameState == GAME && !showRiddle && !showVictory && !showVictoryCongrats && !paused) {
            float tx = player.getPosition().x + player.PLAYER_WIDTH / 2 - (float)windowSize.x / 2;
            float ty = player.getPosition().y + player.PLAYER_HEIGHT / 2 - (float)windowSize.y / 2;
            if (tx < -700) tx = -700;
            if (ty < -350) ty = -350;
            targetCameraPos = sf::Vector2f(tx + (float)windowSize.x / 2, ty + (float)windowSize.y / 2);
            currentCameraPos += (targetCameraPos - currentCameraPos) * 8.0f * dt;
            sf::View gameView(sf::FloatRect(sf::Vector2f(0, 0), sf::Vector2f((float)windowSize.x, (float)windowSize.y)));
            gameView.setCenter(currentCameraPos);
            window.setView(gameView);
        }
        else {
            window.setView(defaultView);
        }

        window.clear(sf::Color(135, 206, 235));

        // ОТРИСОВКА

        if (gameState == SPLASH_SCREEN) {
            window.draw(splashBg);
            if (splashTexture.getSize().x > 0) {
                sf::Sprite tempSprite(splashTexture);
                tempSprite.setScale(sf::Vector2f((float)windowSize.x / (float)splashTexture.getSize().x, (float)windowSize.y / (float)splashTexture.getSize().y));
                window.draw(tempSprite);
            }
            window.draw(splashText);
            window.draw(splashSubText);
        }
        else if (gameState == MAP) {
            window.draw(mapRect);
            for (int i = 0; i < 6; i++) window.draw(buttonSprites[i]);

            if (settingsMenuOpen) {
                sf::RectangleShape darkenBg(sf::Vector2f((float)windowSize.x, (float)windowSize.y));
                darkenBg.setFillColor(sf::Color(0, 0, 0, 150));
                window.draw(darkenBg);

                auto drawCenteredBtn = [&](optional<sf::Sprite>& spr, const sf::Vector2f& pos, float btnW, float btnH) {
                    if (spr) {
                        sf::FloatRect bounds = spr->getGlobalBounds();
                        float x = pos.x + (btnW - bounds.size.x) / 2.f;
                        float y = pos.y + (btnH - bounds.size.y) / 2.f;
                        spr->setPosition(sf::Vector2f(x, y));
                        window.draw(*spr);
                    }
                    };
                drawCenteredBtn(soundSettingsBtnSprite, soundSettingsBtnPos, btnWidth, btnHeight);
                drawCenteredBtn(aboutSettingsBtnSprite, aboutBtnPos, btnWidth, btnHeight);
                drawCenteredBtn(helpSettingsBtnSprite, helpSettingsBtnPos, btnWidth, btnHeight);
                drawCenteredBtn(exitSettingsBtnSprite, exitSettingsBtnPos, btnWidth, btnHeight);
                if (showAbout) {
                    window.draw(aboutPaperBox);
                    window.draw(aboutText);
                    window.draw(aboutCloseButton);
                    window.draw(aboutCloseText);
                }
            }
        }
        else if (gameState == GAME) {
            window.draw(backgroundRect);
            for (auto& p : platforms) if (p.isVisible) window.draw(p.shape);
            for (auto& coin : coins) if (!coin.collected && coin.sprite) window.draw(*coin.sprite);
            for (auto& part : particles) window.draw(part.shape);
            player.draw(window);

            sf::Text scoreText(globalFont, Rus("Счёт: " + to_string(player.score)), 30);
            scoreText.setFillColor(sf::Color::White);
            scoreText.setOutlineColor(sf::Color::Black);
            scoreText.setOutlineThickness(2);
            sf::Vector2f cc = window.getView().getCenter();
            scoreText.setPosition(sf::Vector2f(cc.x - (float)windowSize.x / 2 + 25, cc.y - (float)windowSize.y / 2 + 25));
            window.draw(scoreText);

            sf::Text cnt(globalFont, Rus(to_string(visitedPlatformsCount) + "/" + to_string(totalPlatformsToVisit)), 30);
            cnt.setFillColor(sf::Color::White);
            cnt.setOutlineColor(sf::Color::Black);
            cnt.setOutlineThickness(2);
            cnt.setPosition(sf::Vector2f(cc.x + (float)windowSize.x / 2 - 160, cc.y - (float)windowSize.y / 2 + 25));
            window.draw(cnt);

            if (showRiddle && currentTrap) {
                window.setView(defaultView);
                testBgRect.setSize(sf::Vector2f((float)windowSize.x, (float)windowSize.y));
                window.draw(testBgRect);
                string wrappedQ = wrapText(currentTrap->question, 50);
                sf::Text qt(globalFont, Rus(wrappedQ), 28);
                qt.setFillColor(sf::Color::Black);
                qt.setPosition(sf::Vector2f((float)windowSize.x / 2 - qt.getLocalBounds().size.x / 2, (float)windowSize.y / 2 - 220));
                window.draw(qt);

                sf::Vector2f mousePosF2((float)sf::Mouse::getPosition(window).x, (float)sf::Mouse::getPosition(window).y);
                for (int i = 0; i < 4; i++) {
                    sf::RectangleShape ansRect(sf::Vector2f(1000, 75));
                    ansRect.setFillColor(sf::Color(220, 200, 160));
                    ansRect.setOutlineThickness(3);
                    ansRect.setOutlineColor(sf::Color(120, 80, 40));
                    float xPos = (float)windowSize.x / 2 - 500;
                    float yPos = (float)windowSize.y / 2 - 50 + i * 95;
                    ansRect.setPosition(sf::Vector2f(xPos, yPos));

                    bool hoverAns = ansRect.getGlobalBounds().contains(mousePosF2);
                    float scaleFactor = hoverAns ? 1.1f : 1.0f;
                    if (hoverAns) {
                        sf::Vector2f newSize = ansRect.getSize() * scaleFactor;
                        sf::Vector2f delta = (newSize - ansRect.getSize()) / 2.f;
                        ansRect.setSize(newSize);
                        ansRect.setPosition(ansRect.getPosition() - delta);
                    }
                    window.draw(ansRect);

                    string wrappedA = wrapText(currentTrap->answers[i], 60);
                    sf::Text at(globalFont, Rus(wrappedA), (unsigned int)(24 * scaleFactor));
                    at.setFillColor(sf::Color::Black);
                    sf::FloatRect rectBounds = ansRect.getGlobalBounds();
                    at.setPosition(sf::Vector2f(
                        rectBounds.position.x + rectBounds.size.x / 2 - at.getLocalBounds().size.x / 2,
                        rectBounds.position.y + rectBounds.size.y / 2 - at.getLocalBounds().size.y / 2
                    ));
                    window.draw(at);
                }
                sf::Text hint(globalFont, Rus("Выберите ответ мышкой"), 22);
                hint.setFillColor(sf::Color(60, 40, 20));
                hint.setPosition(sf::Vector2f((float)windowSize.x / 2 - hint.getLocalBounds().size.x / 2, (float)windowSize.y / 2 + 360));
                window.draw(hint);
            }

            if (paused) {
                window.setView(defaultView);
                sf::RectangleShape darkenBg(sf::Vector2f((float)windowSize.x, (float)windowSize.y));
                darkenBg.setFillColor(sf::Color(0, 0, 0, 150));
                window.draw(darkenBg);
                sf::Text pt(globalFont, Rus("ПАУЗА"), 72);
                pt.setFillColor(sf::Color(255, 165, 0));
                pt.setOutlineColor(sf::Color::Black);
                pt.setOutlineThickness(2);
                pt.setPosition(sf::Vector2f((float)windowSize.x / 2 - pt.getLocalBounds().size.x / 2, (float)windowSize.y / 2 - 280));
                window.draw(pt);

                float startY = (float)windowSize.y / 2 - 80;
                float cx = (float)windowSize.x / 2;
                auto drawPauseBtn = [&](optional<sf::Sprite>& spr, const sf::Vector2f& pos, float btnW, float btnH) {
                    if (spr) {
                        sf::FloatRect bounds = spr->getGlobalBounds();
                        float x = pos.x + (btnW - bounds.size.x) / 2.f;
                        float y = pos.y + (btnH - bounds.size.y) / 2.f;
                        spr->setPosition(sf::Vector2f(x, y));
                        window.draw(*spr);
                    }
                    };
                sf::Vector2f continuePos(cx - btnWidth / 2, startY);
                sf::Vector2f restartPos(cx - btnWidth / 2, startY + btnHeight + btnSpacing);
                sf::Vector2f soundPos(cx - btnWidth / 2, startY + 2 * (btnHeight + btnSpacing));
                sf::Vector2f exitPos(cx - btnWidth / 2, startY + 3 * (btnHeight + btnSpacing));
                drawPauseBtn(continueBtnSprite, continuePos, btnWidth, btnHeight);
                drawPauseBtn(restartBtnSprite, restartPos, btnWidth, btnHeight);
                if (soundPauseBtnSprite) drawPauseBtn(soundPauseBtnSprite, soundPos, btnWidth, btnHeight);
                if (exitToMapPauseBtnSprite) drawPauseBtn(exitToMapPauseBtnSprite, exitPos, btnWidth, btnHeight);
            }

            if (showVictoryCongrats) {
                window.setView(defaultView);
                sf::RectangleShape victoryBg(sf::Vector2f((float)windowSize.x, (float)windowSize.y));
                if (victoryBgTexture.getSize().x > 0) victoryBg.setTexture(&victoryBgTexture);
                else victoryBg.setFillColor(sf::Color(0, 80, 0));
                window.draw(victoryBg);
                sf::Text congratsText(globalFont, Rus("ПОЗДРАВЛЯЮ!"), 80);
                congratsText.setFillColor(sf::Color::Yellow);
                congratsText.setStyle(sf::Text::Bold);
                congratsText.setOutlineColor(sf::Color::Black);
                congratsText.setOutlineThickness(2);
                congratsText.setPosition(sf::Vector2f((float)windowSize.x / 2 - congratsText.getLocalBounds().size.x / 2, (float)windowSize.y / 2 - 60));
                window.draw(congratsText);
                sf::Text congratsSubText(globalFont, Rus("Вы прошли уровень!"), 40);
                congratsSubText.setFillColor(sf::Color::White);
                congratsSubText.setOutlineColor(sf::Color::Black);
                congratsSubText.setOutlineThickness(1);
                congratsSubText.setPosition(sf::Vector2f((float)windowSize.x / 2 - congratsSubText.getLocalBounds().size.x / 2, (float)windowSize.y / 2 + 40));
                window.draw(congratsSubText);
            }

            if (showVictory) {
                window.setView(defaultView);
                universalInfoBgRect.setSize(sf::Vector2f((float)windowSize.x, (float)windowSize.y));
                window.draw(universalInfoBgRect);

                sf::Text victoryTitle(globalFont, Rus("ПОБЕДА!"), 80);
                victoryTitle.setFillColor(sf::Color(220, 150, 30));
                victoryTitle.setOutlineColor(sf::Color(0, 100, 0));
                victoryTitle.setOutlineThickness(3.f);
                victoryTitle.setStyle(sf::Text::Bold);
                victoryTitle.setPosition(sf::Vector2f((float)windowSize.x / 2 - victoryTitle.getLocalBounds().size.x / 2, (float)windowSize.y / 2 - 160));
                window.draw(victoryTitle);

                sf::Text victoryScore(globalFont, Rus("Ваш счёт: " + to_string(player.score)), 36);
                victoryScore.setFillColor(sf::Color(0, 100, 0));
                victoryScore.setPosition(sf::Vector2f((float)windowSize.x / 2 - victoryScore.getLocalBounds().size.x / 2, (float)windowSize.y / 2 - 40));
                window.draw(victoryScore);

                float btnW = 600, btnH = 100, yStart = (float)windowSize.y / 2 + 80, spacing = 40;
                float uznatX = (float)windowSize.x / 2 - btnW - spacing / 2;
                float vernutsaX = (float)windowSize.x / 2 + spacing / 2;

                auto drawVictoryBtn = [&](optional<sf::Sprite>& spr, const sf::Vector2f& pos, float btnW, float btnH) {
                    if (spr) {
                        sf::FloatRect bounds = spr->getGlobalBounds();
                        float x = pos.x + (btnW - bounds.size.x) / 2.f;
                        float y = pos.y + (btnH - bounds.size.y) / 2.f;
                        spr->setPosition(sf::Vector2f(x, y));
                        window.draw(*spr);
                    }
                    };

                if (uznatInfoSprite) {
                    drawVictoryBtn(uznatInfoSprite, sf::Vector2f(uznatX, yStart), btnW, btnH);
                }
                else {
                    sf::RectangleShape uznatBtn(sf::Vector2f(btnW, btnH));
                    uznatBtn.setFillColor(sf::Color(140, 200, 100, 220));
                    uznatBtn.setOutlineThickness(3);
                    uznatBtn.setOutlineColor(sf::Color::White);
                    uznatBtn.setPosition(sf::Vector2f(uznatX, yStart));
                    window.draw(uznatBtn);
                    sf::Text uznatText(globalFont, Rus("Узнать информацию"), 34);
                    uznatText.setFillColor(sf::Color(255, 255, 0));
                    uznatText.setPosition(sf::Vector2f(uznatX + btnW / 2 - uznatText.getLocalBounds().size.x / 2, yStart + btnH / 2 - uznatText.getLocalBounds().size.y / 2));
                    window.draw(uznatText);
                }
                if (vernutsaSprite) {
                    drawVictoryBtn(vernutsaSprite, sf::Vector2f(vernutsaX, yStart), btnW, btnH);
                }
                else {
                    sf::RectangleShape vernutsaBtn(sf::Vector2f(btnW, btnH));
                    vernutsaBtn.setFillColor(sf::Color(140, 200, 100, 220));
                    vernutsaBtn.setOutlineThickness(3);
                    vernutsaBtn.setOutlineColor(sf::Color::White);
                    vernutsaBtn.setPosition(sf::Vector2f(vernutsaX, yStart));
                    window.draw(vernutsaBtn);
                    sf::Text vernutsaText(globalFont, Rus("Вернуться на карту"), 34);
                    vernutsaText.setFillColor(sf::Color(255, 255, 0));
                    vernutsaText.setPosition(sf::Vector2f(vernutsaX + btnW / 2 - vernutsaText.getLocalBounds().size.x / 2, yStart + btnH / 2 - vernutsaText.getLocalBounds().size.y / 2));
                    window.draw(vernutsaText);
                }
            }
        }
        else if (gameState == INFO) {
            window.setView(defaultView);
            if (infoBgReserve[sel].getSize().x > 0) window.draw(infoBgReserveRect[sel]);
            else window.draw(infoBgRect);

            // ===== Увеличенное окно информации =====
            sf::RectangleShape paperBox(sf::Vector2f(1000, 700));
            paperBox.setPosition(sf::Vector2f((float)windowSize.x / 2 - 500, (float)windowSize.y / 2 - 350));
            paperBox.setTexture(&infoBgTexture);
            window.draw(paperBox);

            static sf::RenderTexture textCanvas;
            static bool canvasInit = false;
            if (!canvasInit) {
                textCanvas.resize(sf::Vector2u(900, 600));
                canvasInit = true;
            }
            static int lastSel = -1;
            static vector<sf::Text> cachedLines;
            static float totalTextHeight = 0;
            if (lastSel != sel) {
                cachedLines.clear(); totalTextHeight = 0;
                stringstream ss(infoTexts[sel]); string line; float yPos = 0;
                while (getline(ss, line)) {
                    if (line.empty()) { yPos += 20; continue; }
                    string wrapped = wrapText(line, 55);
                    sf::Text t(globalFont);
                    t.setString(Rus(wrapped));
                    t.setCharacterSize(18);
                    t.setFillColor(sf::Color::Black);
                    t.setPosition(sf::Vector2f(0, yPos));
                    cachedLines.push_back(t);
                    yPos += (count(wrapped.begin(), wrapped.end(), '\n') + 1) * 30;
                }
                totalTextHeight = yPos;
                lastSel = sel;
            }
            textCanvas.clear(sf::Color::Transparent);
            for (auto& t : cachedLines) {
                sf::Vector2f pos = t.getPosition();
                t.setPosition(sf::Vector2f(0, pos.y - infoScroll));
                textCanvas.draw(t);
                t.setPosition(pos);
            }
            textCanvas.display();
            sf::Sprite textSprite(textCanvas.getTexture());
            textSprite.setPosition(paperBox.getPosition() + sf::Vector2f(100, 50));
            window.draw(textSprite);

            // Кнопка "На карту"
            sf::Vector2f btnSize(300, 70);
            sf::Vector2f btnPos((float)windowSize.x / 2 - 150, paperBox.getPosition().y + paperBox.getSize().y - 70);
            if (infoBackButtonSprite) {
                infoBackButtonSprite->setPosition(btnPos);
                infoBackButtonSprite->setScale(sf::Vector2f(btnSize.x / (float)vernutsaTexture.getSize().x, btnSize.y / (float)vernutsaTexture.getSize().y));
                window.draw(*infoBackButtonSprite);
            }
            else {
                sf::RectangleShape backButton(btnSize);
                backButton.setFillColor(sf::Color(100, 80, 50));
                backButton.setPosition(btnPos);
                window.draw(backButton);
                sf::Text backText(globalFont, Rus("На карту"), 20);
                backText.setFillColor(sf::Color::White);
                backText.setPosition(sf::Vector2f(btnPos.x + btnSize.x / 2 - backText.getLocalBounds().size.x / 2, btnPos.y + btnSize.y / 2 - backText.getLocalBounds().size.y / 2));
                window.draw(backText);
            }

            float maxScroll = max(0.f, totalTextHeight - 600);
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down)) infoScroll += dt * 500;
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up)) infoScroll -= dt * 500;
            if (infoScroll < 0) infoScroll = 0;
            if (infoScroll > maxScroll) infoScroll = maxScroll;
        }

        // ========== ДИАЛОГ ПОДТВЕРЖДЕНИЯ  ==========
        if (showExitConfirm) {
            sf::RectangleShape overlay(sf::Vector2f((float)windowSize.x, (float)windowSize.y));
            overlay.setFillColor(sf::Color(0, 0, 0, 200));
            window.draw(overlay);

            sf::RectangleShape dialogBox(sf::Vector2f(700, 400));
            if (confirmBgTexture.getSize().x > 0) {
                dialogBox.setTexture(&confirmBgTexture);
            }
            else {
                dialogBox.setFillColor(sf::Color(50, 50, 80, 240));
            }
            dialogBox.setPosition(sf::Vector2f((float)windowSize.x / 2 - 350, (float)windowSize.y / 2 - 200));
            window.draw(dialogBox);

            sf::Text line1(globalFont, Rus("Точно ли вы хотите"), 28);
            line1.setFillColor(sf::Color::Black);
            line1.setPosition(sf::Vector2f(
                dialogBox.getPosition().x + dialogBox.getSize().x / 2 - line1.getLocalBounds().size.x / 2,
                dialogBox.getPosition().y + 90
            ));
            window.draw(line1);

            sf::Text line2(globalFont, Rus("выйти из игры?"), 28);
            line2.setFillColor(sf::Color::Black);
            line2.setPosition(sf::Vector2f(
                dialogBox.getPosition().x + dialogBox.getSize().x / 2 - line2.getLocalBounds().size.x / 2,
                dialogBox.getPosition().y + 90 + line1.getLocalBounds().size.y + 10
            ));
            window.draw(line2);

            if (confirmYesSprite) window.draw(*confirmYesSprite);
            if (confirmNoSprite) window.draw(*confirmNoSprite);
        }

        // ========== ОТРИСОВКА КУРСОРА ==========
        if (cursorVisible) {
            sf::Vector2f mousePosF2((float)sf::Mouse::getPosition(window).x, (float)sf::Mouse::getPosition(window).y);
            if (cursorMainSpr && cursorShadowSpr) {
                cursorShadowSpr->setPosition(mousePosF2 + cursorShadowOffset);
                window.draw(*cursorShadowSpr);
                cursorMainSpr->setPosition(mousePosF2);
                window.draw(*cursorMainSpr);
            }
            else {
                cursorFallback.setPosition(mousePosF2);
                window.draw(cursorFallback);
            }
        }

        window.display();
    }
    return 0;
}