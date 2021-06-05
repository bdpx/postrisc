#pragma once

#include "DoomInterface.hpp"

namespace postrisc {

class CliDoomInterface : public DoomInterface {
public:
    CliDoomInterface(void) {}
    ~CliDoomInterface(void) override {}

    int start(void) override {
        std::cerr << "CLI start" << std::endl;
        return 0;
    }

    int finish(void) override {
        std::cerr << "CLI finish" << std::endl;
        return 0;
    }

    int init(u32 resx, u32 resy) override {
        std::cerr << "CLI init: " << resx << 'x' << resy << std::endl;
        return 0;
    }

    int drawFrame(const u8 *UNUSED(screenbuffer), u32 resx, u32 resy, const DoomColor *UNUSED(colormap)) override {
        std::cerr << "CLI frame: " << resx << ',' << resy << std::endl;
        return 0;
    }

    int getKey(int* UNUSED(pressed), u8* UNUSED(key)) override {
        return 0;
    }

    int setWindowTitle(const char *title) override {
        std::cerr << "CLI title: " << title << std::endl;
        return 0;
    }
};

} // namespace postrisc
