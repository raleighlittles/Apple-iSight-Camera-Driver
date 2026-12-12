// Live Apple iSight (FireWire) -> v4l2loopback bridge.
#include <dc1394/dc1394.h>
#include <opencv2/opencv.hpp>

#include <cerrno>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <vector>

#include <fcntl.h>
#include <linux/videodev2.h>
#include <sys/ioctl.h>
#include <unistd.h>

static volatile std::sig_atomic_t running = 1;
static void stopRunning(int) { running = 0; }

// Camera sends U Y0 Y1 V Y2 Y3 (4 pixels in 6 bytes).
// YUYV wants Y0 U Y1 V Y2 U Y3 V (4 pixels in 8 bytes).
static void yuv411ToYuyv(const uint8_t *src, uint8_t *dst, size_t srcBytes)
{
    for (size_t i = 0; i < srcBytes; i += 6, src += 6, dst += 8)
    {
        const uint8_t u = src[0], v = src[3];
        dst[0] = src[1];
        dst[1] = u;
        dst[2] = src[2];
        dst[3] = v;
        dst[4] = src[4];
        dst[5] = u;
        dst[6] = src[5];
        dst[7] = v;
    }
}

// Debug aid: save one frame as raw YUV411 bytes and as a PNG.
// A failure here only prints a warning, so streaming still carries on.
static void saveSnapshot(const uint8_t *src, size_t srcBytes, int width, int height)
{
    FILE *raw = std::fopen("captured_frame.raw", "wb");
    const bool rawOk = raw && std::fwrite(src, 1, srcBytes, raw) == srcBytes;
    if (raw && std::fclose(raw) != 0)
        fprintf(stderr, "Warning: failed to close captured_frame.raw\n");
    if (!rawOk)
        fprintf(stderr, "Warning: failed to write captured_frame.raw\n");

    cv::Mat img(height, width, CV_8UC3);
    uint8_t *dst = img.data;
    for (size_t i = 0; i < srcBytes; i += 6)
    {
        const float u = src[i] - 128.0f, v = src[i + 3] - 128.0f;
        for (int offset : {1, 2, 4, 5}) // Y0 Y1 Y2 Y3
        {
            const float y = src[i + offset];
            *dst++ = cv::saturate_cast<uint8_t>(y + 1.772f * u);                    // B
            *dst++ = cv::saturate_cast<uint8_t>(y - 0.344136f * u - 0.714136f * v); // G
            *dst++ = cv::saturate_cast<uint8_t>(y + 1.402f * v);                    // R
        }
    }

    if (cv::imwrite("output_bgr_8uc2.png", img))
        puts("Saved snapshot to output_bgr_8uc2.png");
    else
        fprintf(stderr, "Warning: failed to write output_bgr_8uc2.png\n");
}

static int openLoopback(const char *path, int width, int height)
{
    const int fd = open(path, O_RDWR);
    if (fd < 0)
    {
        perror("open loopback");
        return -1;
    }

    v4l2_format fmt{};
    fmt.type = V4L2_BUF_TYPE_VIDEO_OUTPUT;
    fmt.fmt.pix.width = width;
    fmt.fmt.pix.height = height;
    fmt.fmt.pix.pixelformat = V4L2_PIX_FMT_YUYV;
    fmt.fmt.pix.field = V4L2_FIELD_NONE;
    fmt.fmt.pix.bytesperline = width * 2;
    fmt.fmt.pix.sizeimage = width * height * 2;
    fmt.fmt.pix.colorspace = V4L2_COLORSPACE_SRGB;

    if (ioctl(fd, VIDIOC_S_FMT, &fmt) < 0)
    {
        perror("VIDIOC_S_FMT");
        close(fd);
        return -1;
    }
    return fd;
}

// Streams until Ctrl+C or an error. Returns false on error.
static bool stream(dc1394camera_t *camera, int fd, int width, int height)
{
    std::vector<uint8_t> yuyv(width * height * 2);
    const size_t expected = width * height * 3 / 2; // YUV411
    bool snapshotSaved = false;

    while (running)
    {
        dc1394video_frame_t *frame = nullptr;
        if (dc1394_capture_dequeue(camera, DC1394_CAPTURE_POLICY_WAIT, &frame) != DC1394_SUCCESS || !frame)
        {
            if (!running)
                break;
            fprintf(stderr, "Failed to capture a frame\n");
            return false;
        }

        const bool good = dc1394_capture_is_frame_corrupt(camera, frame) == DC1394_FALSE &&
                          frame->image_bytes == expected;
        if (good)
        {
            yuv411ToYuyv(frame->image, yuyv.data(), expected);

            if (!snapshotSaved)
            {
                saveSnapshot(frame->image, expected, width, height);
                snapshotSaved = true;
            }
        }

        // Hand the buffer back to the camera as soon as we've copied it
        dc1394_capture_enqueue(camera, frame);

        if (good && write(fd, yuyv.data(), yuyv.size()) != static_cast<ssize_t>(yuyv.size()))
        {
            if (errno == EINTR)
                continue;
            perror("write to loopback");
            return false;
        }
    }
    return true;
}

int main()
{
    const int width = 640, height = 480;

    dc1394_t *context = dc1394_new();
    if (!context)
        return 1;

    dc1394camera_list_t *list = nullptr;
    dc1394camera_t *camera = nullptr;
    if (dc1394_camera_enumerate(context, &list) == DC1394_SUCCESS && list->num > 0)
        camera = dc1394_camera_new(context, list->ids[0].guid);
    if (list)
        dc1394_camera_free_list(list);
    if (!camera)
    {
        fprintf(stderr, "No usable camera found\n");
        dc1394_free(context);
        return 1;
    }

    bool ok = false;
    const int fd = openLoopback("/dev/video10", width, height);
    if (fd >= 0)
    {
        if (dc1394_video_set_mode(camera, DC1394_VIDEO_MODE_640x480_YUV411) == DC1394_SUCCESS &&
            dc1394_video_set_framerate(camera, DC1394_FRAMERATE_30) == DC1394_SUCCESS &&
            dc1394_capture_setup(camera, 4, DC1394_CAPTURE_FLAGS_DEFAULT) == DC1394_SUCCESS)
        {
            std::signal(SIGINT, stopRunning);
            std::signal(SIGTERM, stopRunning);

            if (dc1394_video_set_transmission(camera, DC1394_ON) == DC1394_SUCCESS)
            {
                puts("Streaming. Press Ctrl+C to stop.");
                ok = stream(camera, fd, width, height);
                dc1394_video_set_transmission(camera, DC1394_OFF);
            }
            dc1394_capture_stop(camera);
        }
        else
        {
            fprintf(stderr, "Failed to configure video capture\n");
        }
        close(fd);
    }

    dc1394_camera_free(camera);
    dc1394_free(context);
    return ok ? 0 : 1;
}