#include "enigma.hpp"

static int idx(char c) { return c - 'A'; }
static char chr(int i) { return char('A' + (i + 26) % 26); }

// Rotor constructor with ring setting
Rotor::Rotor(const std::string& wiring, char notch, int ring)
    : wiring_(wiring), notch_(notch), offset_(0), ringSetting_(ring) {}

void Rotor::step() { offset_ = (offset_ + 1) % 26; }

bool Rotor::atNotch() const { return chr(offset_) == notch_; }

char Rotor::forward(char c) const {
    int i = (idx(c) + offset_ - ringSetting_ + 26) % 26;
    char wired = wiring_[i];
    int result = (idx(wired) - offset_ + ringSetting_ + 26) % 26;
    return chr(result);
}

char Rotor::backward(char c) const {
    int i = (idx(c) + offset_ - ringSetting_ + 26) % 26;
    int pos = wiring_.find(chr(i));
    int result = (pos - offset_ + ringSetting_ + 26) % 26;
    return chr(result);
}

char Rotor::position() const { return chr(offset_); }

// Reflector
Reflector::Reflector(const std::string& wiring) : wiring_(wiring) {}

char Reflector::reflect(char c) const { return wiring_[idx(c)]; }

// Plugboard
void Plugboard::add(char a, char b) { mapping_[a]=b; mapping_[b]=a; }

char Plugboard::swap(char c) const {
    auto it = mapping_.find(c);
    return it != mapping_.end() ? it->second : c;
}

// EnigmaMachine
EnigmaMachine::EnigmaMachine(Rotor r1, Rotor r2, Rotor r3,
                             Reflector reflector, Plugboard plugboard)
    : r1_(r1), r2_(r2), r3_(r3), reflector_(reflector), plugboard_(plugboard) {}

// Realistic stepping with double-step
void EnigmaMachine::stepRotors() {
    if(r2_.atNotch()) r3_.step();                   // middle at notch => left steps
    if(r1_.atNotch() || r2_.atNotch()) r2_.step(); // right at notch or middle at notch => middle steps
    r1_.step();                                     // right rotor always steps
}

char EnigmaMachine::encrypt(char c) {
    if(c<'A' || c>'Z') return c;

    stepRotors();

    c = plugboard_.swap(c);
    c = r1_.forward(c);
    c = r2_.forward(c);
    c = r3_.forward(c);

    c = reflector_.reflect(c);

    c = r3_.backward(c);
    c = r2_.backward(c);
    c = r1_.backward(c);

    return plugboard_.swap(c);
}
