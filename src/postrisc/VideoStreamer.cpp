#include <QTimer>
#include <QImage>
#include <QDir>
#include <QUrl>
#include <QMediaFormat>
#include <QVideoFrame>
#include <QVideoFrameInput>

#include "util/logger.hpp"
#include "util/common.hpp"
#include "VideoStreamer.hpp"

template <typename T>
std::ostream& operator<<(std::ostream& os, const QList<T>& list) {
    for (const auto& x : list) {
        os << ' ' << static_cast<int>(x);
    }
    return os;
}

namespace postrisc {

VideoStreamer::VideoStreamer()
    : m_frameInput(/*QVideoFrameFormat(QSize(width, height), QVideoFrameFormat::Format_RGBA8888)*/)
{
}

VideoStreamer::~VideoStreamer()
{
}

void VideoStreamer::setup(const Configuration& configuration)
{
    // Set up capture session, frame input, and recorder
    // Configure output format and file path
    QMediaFormat format;
    format.setFileFormat(QMediaFormat::MPEG4);
    format.setVideoCodec(QMediaFormat::VideoCodec::H264);
    format.setAudioCodec(QMediaFormat::AudioCodec::Unspecified);

    auto supportedContainers = format.supportedFileFormats(QMediaFormat::Encode);
    LOG_DEBUG(LOG_DOOM) << "File:" << supportedContainers;

    auto supportedVideo = format.supportedVideoCodecs(QMediaFormat::Encode);
    LOG_DEBUG(LOG_DOOM) << "Video:" << supportedVideo;

    auto supportedAudio = format.supportedAudioCodecs(QMediaFormat::Encode);
    LOG_DEBUG(LOG_DOOM) << "Audio:" << supportedAudio;

    m_start_point = std::chrono::steady_clock::now();
    m_previuos_time = 0;

    if (!format.isSupported(QMediaFormat::Encode)) {
        LOG_DEBUG(LOG_DOOM) << "QMediaFormat not supported: fileFormat=" << static_cast<int>(format.fileFormat()) << " videoCodec=" << static_cast<int>(format.videoCodec());
        format.resolveForEncoding(QMediaFormat::RequiresVideo);
        LOG_DEBUG(LOG_DOOM) << "Chosen: fileFormat=" << static_cast<int>(format.fileFormat()) << " videoCodec=" << static_cast<int>(format.videoCodec());
        // std::exit(1);
    }

    m_recorder.setMediaFormat(format);
    m_recorder.setVideoFrameRate(fps);
    m_recorder.setOutputLocation(QUrl::fromLocalFile(QDir::current().filePath(QString::fromStdString(configuration.get_video_file_name()))));
    m_recorder.setQuality(QMediaRecorder::NormalQuality);
    m_recorder.setEncodingMode(QMediaRecorder::ConstantQualityEncoding);

    m_session.setRecorder(&m_recorder);

    m_session.setVideoFrameInput(&m_frameInput);
    m_recorder.record();
}

bool VideoStreamer::waitFrameInput(void)
{
    QEventLoop loop;
    bool ready = false;
    QObject::connect(&m_frameInput, &QVideoFrameInput::readyToSendVideoFrame, &loop, [&]() {
        LOG_DEBUG(LOG_DOOM) << "QVideoFrameInput ready";
        ready = true;
        loop.quit();
    });
    loop.exec();
    return ready;
}

bool VideoStreamer::capture(const QImage& image, size_t frameNum)
{
    const std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now();
    const auto diff = end - m_start_point;
    // FIXME: due to _GLIBCXX_RESOLVE_LIB_DEFECTS 2094, std::micro is not usable for duration
    const u64 run_time = std::chrono::duration<u64, std::nano>(diff).count() / 1000;

    // indexed format nor supported for video capture
    // QImage img = image.convertToFormat(QImage::Format_RGBA8888); //QVideoFrameFormat::Format_RGBA8888

    // Construct QVideoFrame directly from QImage (Qt 6.8+)
    QVideoFrame frame(image);

    // Set presentation timestamps in microseconds for smooth playback timing
    frame.setStartTime(m_previuos_time);
    frame.setEndTime(run_time);

    m_previuos_time = run_time;
    m_frameNum = frameNum;

    if (m_frameInput.sendVideoFrame(frame)) {
        LOG_DEBUG(LOG_DOOM) << "send: currentFrame=" << frameNum << " start=" << frame.startTime() << " end=" << frame.endTime();
        return true;
    }

    const bool ready = waitFrameInput();
    if (ready) {
        LOG_DEBUG(LOG_DOOM) << "send 2: currentFrame=" << frameNum << " start=" << frame.startTime() << " end=" << frame.endTime();
        return m_frameInput.sendVideoFrame(frame);
    }

    return false;
}

void VideoStreamer::waitMediaRecorder(void)
{
    QEventLoop loop;
    QObject::connect(&m_recorder, &QMediaRecorder::recorderStateChanged, &loop, [&](QMediaRecorder::RecorderState state) {
        if (state == QMediaRecorder::StoppedState) {
            LOG_DEBUG(LOG_DOOM) << "QMediaRecorder stopped";
            loop.quit();
        }
    });
    loop.exec();
}

void VideoStreamer::stop(void)
{
    LOG_DEBUG(LOG_DOOM) << "Send an empty QVideoFrame to signal End-of-Stream (EOS)";
    m_frameInput.sendVideoFrame(QVideoFrame());
    m_recorder.stop();

    // Exit once recording finalizes
    waitMediaRecorder();
    LOG_DEBUG(LOG_DOOM) << "end recording: frameNum=" << m_frameNum;
}

} // namespace postrisc
