
VLC player is ok for captured video,
but Windows media player can't open it,
probably due to unsupported yuv420p10le format (10 bit):

# see info:
ffmpeg -i doom-video.mp4

Stream #0:0[0x1](und): Video: h264 (High 10) (avc1 / 0x31637661), yuv420p10le(progressive), 320x200 [SAR 1:1 DAR 8:5], 210 kb/s, 66.35 fps, 60 tbr, 30k tbn (default)

# convert video for media player (to 8-bit yuv420p):
ffmpeg -i doom-video.mp4 -c:v libx264 -pix_fmt yuv420p -c:a aac -b:a 128k doom-video-mplayer.mp4

# after that:
Stream #0:0[0x1](und): Video: h264 (High) (avc1 / 0x31637661), yuv420p(progressive), 320x200 [SAR 1:1 DAR 8:5], 277 kb/s, 56.38 fps, 60 tbr, 15360 tbn (default)
