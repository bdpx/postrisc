#pragma once

#include <QMediaCaptureSession>
#include <QMediaRecorder>
#include <QVideoFrameInput>

#include "emulator/Configuration.hpp"

namespace postrisc {

class VideoStreamer {
public:
    VideoStreamer();
    ~VideoStreamer();

    void setup(const Configuration& configuration);
    void stop(void);
    bool capture(const QImage& image, size_t frameNum);

    static const int width = 320;
    static const int height = 240;
    static const int fps = 30;

private:
    bool waitFrameInput(void);
    void waitMediaRecorder(void);

private:
    QMediaCaptureSession                   m_session;
    QMediaRecorder                         m_recorder;
    QVideoFrameInput                       m_frameInput;
    std::chrono::steady_clock::time_point  m_start_point;
    u64                                    m_previuos_time = 0;
    size_t                                 m_frameNum = 0;
};

} // namespace postrisc
