#pragma once
#include <string>
#include <map>

class Rotor {
public:
    Rotor(const std::string& wiring, char notch, int ring = 0);

    void step();
    bool atNotch() const;

    char forward(char c) const;
    char backward(char c) const;

    char position() const;   // visible rotor letter

private:
    std::string wiring_;
    char notch_;
    int offset_;
    int ringSetting_;
};

class Reflector {
public:
    explicit Reflector(const std::string& wiring);
    char reflect(char c) const;

private:
    std::string wiring_;
};

class Plugboard {
public:
    void add(char a, char b);
    char swap(char c) const;

private:
    std::map<char, char> mapping_;
};

class EnigmaMachine {
public:
    EnigmaMachine(Rotor r1, Rotor r2, Rotor r3,
                  Reflector reflector, Plugboard plugboard);

    char encrypt(char c);

    // Get current rotor letters for display
    char getR1Pos() const { return r1_.position(); }
    char getR2Pos() const { return r2_.position(); }
    char getR3Pos() const { return r3_.position(); }

private:
    Rotor r1_, r2_, r3_;
    Reflector reflector_;
    Plugboard plugboard_;

    void stepRotors();
};
