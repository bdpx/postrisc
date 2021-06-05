#include <QImage>

#include "util/common.hpp"
#include "util/logger.hpp"
#include "doom/doomkeys.hpp"
#include "QtDoomInterface.hpp"
#include "FrameBufferWindow.hpp" // for KeyRing

namespace postrisc {

/***************************************************************************
* QT doom interface
***************************************************************************/
QtDoomInterface::QtDoomInterface(const Configuration& configuration_, QObject *parent)
        : QObject(parent), configuration(configuration_)
{
}

QtDoomInterface::~QtDoomInterface(void)
{
    if (streamer) delete streamer;
}

int QtDoomInterface::start(void)
{
    LOG_DEBUG(LOG_DOOM) << "QT: start";

    if (!configuration.get_video_file_name().empty()) {
        LOG_DEBUG(LOG_DOOM) << "video capture: " << configuration.get_video_file_name();
        streamer = new VideoStreamer;
        streamer->setup(configuration);
    }

    return 0;
}

int QtDoomInterface::finish(void)
{
    LOG_DEBUG(LOG_DOOM) << "QT: finish";

    if (streamer) {
        LOG_DEBUG(LOG_DOOM) << "finish: stop video capture: " << configuration.get_video_file_name();
        streamer->stop();
    }

    return 0;
}

void QtDoomInterface::process(void)
{
    configuration.run(*this);
    LOG_DEBUG(LOG_ALWAYS) << "runner stopped";

    emit finished();
    LOG_DEBUG(LOG_DISPLAY) << "runner finished";
}

int QtDoomInterface::init(u32 resx, u32 resy)
{
    LOG_DEBUG(LOG_DOOM) << "QT: Init: w=" << resx << " h=" << resy;
    return 0;
}

int QtDoomInterface::drawFrame(const u8 *screenbuffer, u32 resx, u32 resy, const DoomColor *colormap)
{
    if (stopped)
        return -1;

    LOG_DEBUG(LOG_DOOM) << "QT: Draw: w=" << resx << " h=" << resy;

    QImage image(screenbuffer, resx, resy, resx * sizeof(u8), QImage::Format_Indexed8);
    image.setColorCount(256);
    for (int i = 0; i < 256; i++) {
        const DoomColor& c = colormap[i];
        image.setColor(i, qRgb(c.red, c.green, c.blue));
    }

#if 0
    if (getFramesNum() % 1000 == 0) {
        QString path("doom-");
        path += QString::fromStdString(std::to_string(getFramesNum()));
        path += QString(".png");
        image.save(path, "png");
    }
#endif

    if (streamer) {
        streamer->capture(image, getFramesNum());
    }

    emit applyImage(image);
    return 0;
}

int QtDoomInterface::setWindowTitle(const char *title)
{
    LOG_DEBUG(LOG_DOOM) << "QT: Title: " << title;
    return 0;
}

static u8 convertToDoomKey(Qt::Key key)
{
    u8 res = 0;
    switch (key) {
    case Qt::Key_Return:   res = KEY_ENTER;       break;
    case Qt::Key_Escape:   res = KEY_ESCAPE;      break;
    case Qt::Key_Left:     res = KEY_LEFTARROW;   break;
    case Qt::Key_Right:    res = KEY_RIGHTARROW;  break;
    case Qt::Key_Up:       res = KEY_UPARROW;     break;
    case Qt::Key_Down:     res = KEY_DOWNARROW;   break;
    case Qt::Key_Control:  res = KEY_FIRE;        break;
    case Qt::Key_Space:    res = KEY_USE;         break;
    case Qt::Key_Shift:    res = KEY_RSHIFT;      break;
    case Qt::Key_Alt:      res = KEY_LALT;        break;
    case Qt::Key_F2:       res = KEY_F2;          break;
    case Qt::Key_F3:       res = KEY_F3;          break;
    case Qt::Key_F4:       res = KEY_F4;          break;
    case Qt::Key_F5:       res = KEY_F5;          break;
    case Qt::Key_F6:       res = KEY_F6;          break;
    case Qt::Key_F7:       res = KEY_F7;          break;
    case Qt::Key_F8:       res = KEY_F8;          break;
    case Qt::Key_F9:       res = KEY_F9;          break;
    case Qt::Key_F10:      res = KEY_F10;         break;
    case Qt::Key_F11:      res = KEY_F11;         break;
    case Qt::Key_Equal:
    case Qt::Key_Plus:     res = KEY_EQUALS;      break;
    case Qt::Key_Minus:    res = KEY_MINUS;       break;
    default:
        res = std::tolower((char)key);
        break;
    }
    return res;
}

int QtDoomInterface::getKey(int *pressed, u8 *doomKey)
{
    bool ispressed;
    Qt::Key keyCode;
    if (KeyRing::s_KeyRing.GetKey(ispressed, keyCode)) {
        *pressed = ispressed;
        *doomKey = convertToDoomKey(keyCode);
        return 1;
    }
    return 0;
}

} // namespace postrisc
