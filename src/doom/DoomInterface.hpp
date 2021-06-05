#pragma once

namespace postrisc {

class DoomColor {
public:
    u8 blue;
    u8 green;
    u8 red;
    u8 alpha;
};

class DoomInterface {
public:
    static size_t const width = 320;
    static size_t const height = 200;

    virtual ~DoomInterface(void) {}
    virtual int start(void) = 0;
    virtual int finish(void) = 0;
    virtual int init(u32 resx, u32 resy) = 0;
    virtual int drawFrame(const u8 *screenbuffer, u32 resx, u32 resy, const DoomColor *colormap) = 0;
    virtual int getKey(int* pressed, u8* Key) = 0;
    virtual int setWindowTitle(const char *title) = 0;

    size_t getFramesNum(void) const { return m_frames_num; }
    void IncFramesNum(void) { ++m_frames_num; }

private:
    size_t m_frames_num = 0;
};

} // namespace postrisc
