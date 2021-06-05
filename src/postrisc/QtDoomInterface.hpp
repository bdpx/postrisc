#pragma once

#include "doom/DoomInterface.hpp"
#include "emulator/Configuration.hpp"
#include "VideoStreamer.hpp"

/***************************************************************************
* DoomInterface which triggers redraw from emulator thread to gui thread
***************************************************************************/

namespace postrisc {

class QtDoomInterface : public QObject, public DoomInterface {
    Q_OBJECT

public:
    explicit QtDoomInterface(const Configuration& configuration_, QObject *parent = nullptr);

    // Doom interface
    ~QtDoomInterface(void) override;
    int start(void) override;
    int finish(void) override;
    int init(u32 resx, u32 resy) override;
    int drawFrame(const u8 *screenbuffer, u32 resx, u32 resy, const DoomColor *colormap) override;
    int getKey(int* pressed, u8* Key) override;
    int setWindowTitle(const char *title) override;

public slots:
    void process(void);

signals:
    void applyImage(const QImage& image);
    void finished(void);
    void error(QString err);

public:
    bool stopped = false;

private:
    const Configuration& configuration;
    VideoStreamer *streamer = nullptr;
};

} // namespace postrisc
