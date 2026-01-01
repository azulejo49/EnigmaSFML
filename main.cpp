#include <SFML/Graphics.hpp>
#include "enigma.hpp"
#include <vector>
#include <string>
#include <iostream>

// Helper: wrap letter A-Z
char wrapChar(char c, int shift) {
    return char('A' + (c - 'A' + shift + 26) % 26);
}

int main() {
    const int windowWidth = 1200;
    const int windowHeight = 600;
    sf::RenderWindow window(sf::VideoMode(windowWidth, windowHeight), "Enigma Machine - SFML", sf::Style::Close);

    sf::Font font;
    if (!font.loadFromFile("arial.ttf")) {
        std::cerr << "Failed to load font\n";
        return -1;
    }

    // --- Create Enigma Machine ---
    Rotor r1("EKMFLGDQVZNTOWYHXUSPAIBRCJ", 'Q', 0);
    Rotor r2("AJDKSIRUXBLHWTMCQGZNPYFVOE", 'E', 0);
    Rotor r3("BDFHJLCPRTXVZNYEIWGAKMUSQO", 'V', 0);
    Reflector reflector("YRUHQSLDPXNGOKMIEBFZCWVJAT");

    Plugboard plugboard;
    plugboard.add('A', 'Z');
    plugboard.add('G', 'M');

    EnigmaMachine enigma(r1, r2, r3, reflector, plugboard);

    // --- Rotor Display Setup ---
    struct RotorDisplay {
        sf::RectangleShape box;
        sf::Text top, mid, bot;
    };
    std::vector<RotorDisplay> rotorDisplays(3);

    const int rotorXStart = 100;
    const int rotorY = 30;
    const int rotorSpacing = 120;

    for (int i = 0; i < 3; i++) {
        rotorDisplays[i].box.setSize(sf::Vector2f(60, 90));
        rotorDisplays[i].box.setFillColor(sf::Color::Black);
        rotorDisplays[i].box.setOutlineThickness(2);
        rotorDisplays[i].box.setOutlineColor(sf::Color::White);
        rotorDisplays[i].box.setPosition(rotorXStart + i * rotorSpacing, rotorY);

        rotorDisplays[i].top.setFont(font);
        rotorDisplays[i].top.setCharacterSize(24);
        rotorDisplays[i].top.setFillColor(sf::Color(0, 255, 100));
        rotorDisplays[i].top.setPosition(rotorXStart + i * rotorSpacing + 18, rotorY + 5);

        rotorDisplays[i].mid.setFont(font);
        rotorDisplays[i].mid.setCharacterSize(48);
        rotorDisplays[i].mid.setFillColor(sf::Color(0, 255, 100));
        rotorDisplays[i].mid.setPosition(rotorXStart + i * rotorSpacing + 15, rotorY + 30);

        rotorDisplays[i].bot.setFont(font);
        rotorDisplays[i].bot.setCharacterSize(24);
        rotorDisplays[i].bot.setFillColor(sf::Color(0, 255, 100));
        rotorDisplays[i].bot.setPosition(rotorXStart + i * rotorSpacing + 18, rotorY + 70);
    }

    // --- Lampboard Setup ---
    struct Lamp {
        sf::CircleShape circle;
        sf::Text letter;
    };
    std::vector<Lamp> lamps(26);

    const int lampRadius = 18;
    const int lampStartX = 100;
    const int lampStartY = 150;
    const int lampSpacing = 50;

    for (int i = 0; i < 26; i++) {
        lamps[i].circle = sf::CircleShape(lampRadius);
        lamps[i].circle.setFillColor(sf::Color(30, 30, 30));
        lamps[i].circle.setOutlineColor(sf::Color::White);
        lamps[i].circle.setOutlineThickness(1);

        // Two-row layout
        int row = i / 13;
        int col = i % 13;
        lamps[i].circle.setPosition(lampStartX + col * lampSpacing, lampStartY + row * (lampRadius * 2 + 10));

        lamps[i].letter.setFont(font);
        lamps[i].letter.setString(std::string(1, 'A' + i));
        lamps[i].letter.setCharacterSize(20);
        lamps[i].letter.setFillColor(sf::Color::White);
        lamps[i].letter.setPosition(lampStartX + col * lampSpacing + 7, lampStartY + row * (lampRadius * 2 + 10) + 5);
    }

    // --- On-screen Keyboard ---
    struct Key {
        sf::RectangleShape box;
        sf::Text letter;
    };
    std::vector<Key> keys;
    const int keyWidth = 40, keyHeight = 40;
    const int keyStartX = 100;
    int keyStartY = 280;
    const int keySpacingX = 45;

    auto addKeysRow = [&](const std::string& row, int y) {
        for (size_t i = 0; i < row.size(); i++) {
            Key key;
            key.box = sf::RectangleShape(sf::Vector2f(keyWidth, keyHeight));
            key.box.setFillColor(sf::Color(50, 50, 50));
            key.box.setPosition(keyStartX + i * keySpacingX, y);

            key.letter.setFont(font);
            key.letter.setString(std::string(1, row[i]));
            key.letter.setCharacterSize(20);
            key.letter.setFillColor(sf::Color::White);
            key.letter.setPosition(keyStartX + i * keySpacingX + 12, y + 5);

            keys.push_back(key);
        }
    };
    addKeysRow("QWERTYUIOP", keyStartY);
    keyStartY += 50;
    addKeysRow("ASDFGHJKL", keyStartY);
    keyStartY += 50;
    addKeysRow("ZXCVBNM", keyStartY);

    // --- Input/Output Text ---
    sf::Text inputText("", font, 22);
    sf::Text outputText("", font, 22);
    inputText.setFillColor(sf::Color::White);
    outputText.setFillColor(sf::Color::White);
    inputText.setPosition(20, windowHeight - 70);
    outputText.setPosition(20, windowHeight - 40);

    std::string input, output;
    char litLamp = 0;
    sf::Clock lampClock;

    // --- Update rotor letters ---
    auto updateRotorDisplay = [](RotorDisplay& rd, char pos) {
        rd.top.setString(std::string(1, wrapChar(pos, -1)));
        rd.mid.setString(std::string(1, pos));
        rd.bot.setString(std::string(1, wrapChar(pos, 1)));
    };

    while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) window.close();

            if (event.type == sf::Event::TextEntered) {
                char c = static_cast<char>(event.text.unicode);
                if (c >= 'a' && c <= 'z') c -= 32;

                if (c >= 'A' && c <= 'Z') {
                    input += c;
                    char encrypted = enigma.encrypt(c);
                    output += encrypted;

                    litLamp = encrypted;
                    lampClock.restart();
                }
            }

            // Mouse click keyboard
            if (event.type == sf::Event::MouseButtonPressed) {
                sf::Vector2f mp(event.mouseButton.x, event.mouseButton.y);
                for (size_t i = 0; i < keys.size(); i++) {
                    if (keys[i].box.getGlobalBounds().contains(mp)) {
                        char c = keys[i].letter.getString()[0];
                        input += c;
                        char encrypted = enigma.encrypt(c);
                        output += encrypted;

                        litLamp = encrypted;
                        lampClock.restart();
                    }
                }
            }
        }

        // --- Update rotors ---
        updateRotorDisplay(rotorDisplays[0], enigma.getR1Pos());
        updateRotorDisplay(rotorDisplays[1], enigma.getR2Pos());
        updateRotorDisplay(rotorDisplays[2], enigma.getR3Pos());

        // --- Update lamps ---
        for (auto& lamp : lamps) lamp.circle.setFillColor(sf::Color(30, 30, 30));
        if (litLamp != 0 && lampClock.getElapsedTime().asMilliseconds() < 150) {
            lamps[litLamp - 'A'].circle.setFillColor(sf::Color(255, 220, 80));
        }

        // --- Draw everything ---
        window.clear(sf::Color(20, 20, 20));

        for (auto& rd : rotorDisplays) {
            window.draw(rd.box);
            window.draw(rd.top);
            window.draw(rd.mid);
            window.draw(rd.bot);
        }

        for (auto& lamp : lamps) {
            window.draw(lamp.circle);
            window.draw(lamp.letter);
        }

        for (auto& key : keys) {
            window.draw(key.box);
            window.draw(key.letter);
        }

        inputText.setString("Input:  " + input);
        outputText.setString("Output: " + output);
        window.draw(inputText);
        window.draw(outputText);

        window.display();
    }

    return 0;
}
