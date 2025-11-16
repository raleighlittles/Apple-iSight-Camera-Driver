#include <dc1394/dc1394.h>
#include <opencv2/opencv.hpp>
#include <iostream>
#include <ctime>
#include <memory>
#include <fstream>
#include <vector>
#include <iostream>

/*
 @brief Helper function for converting a Unix timestamp (in microseconds) to a human-readable string.
*/
std::string getTimeFromUnixTimestamp(uint64_t timestamp)
{
    time_t time = static_cast<time_t>(timestamp / 1000000); // Convert microseconds to seconds
    // Convert to local time
    tm *localTime = localtime(&time);
    // Format the time as a string
    char buffer[80];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", localTime);
    return std::string(buffer);
}

// TODO Can this be replaced with a standard library function?
static inline uint8_t clamp(float x) {
    if (x < 0) return 0;
    if (x > 255) return 255;
    return (uint8_t)x;
}


int main()
{
    dc1394_t *d = dc1394_new();

    if (!d)
    {
        std::cerr << "Failed to initialize libdc1394" << std::endl;
        return 1;
    }

    dc1394camera_list_t *cameraList;
    dc1394camera_t *camera;

    if (dc1394_camera_enumerate(d, &cameraList) != dc1394error_t::DC1394_SUCCESS)
    {
        std::cerr << "Failed to enumerate cameras" << std::endl;
        dc1394_free(d);
        return 1;
    }

    if (cameraList->num == 0U)
    {
        std::cerr << "No cameras found" << std::endl;
        dc1394_camera_free_list(cameraList);
        dc1394_free(d);
        return 1;
    }

    camera = dc1394_camera_new(d, cameraList->ids[0].guid);
    if (!camera)
    {
        std::cerr << "Failed to initialize camera" << std::endl;
        dc1394_camera_free_list(cameraList);
        dc1394_free(d);
        return 1;
    }

    const char* cameraInfoFilename = "camera_info.txt";
    std::cout << "Writing camera info to " << cameraInfoFilename << std::endl;

    FILE* fileObj = std::fopen(cameraInfoFilename, "w");
    if (!fileObj)
    {
        std::cerr << "Failed to open file: " << cameraInfoFilename << std::endl;
        dc1394_camera_free(camera);
        dc1394_camera_free_list(cameraList);
        dc1394_free(d);
        return 1;
    }

    if (dc1394_camera_print_info(camera, fileObj) != dc1394error_t::DC1394_SUCCESS)
    {
        std::cerr << "Failed to print camera info" << std::endl;
        std::fclose(fileObj);
        dc1394_camera_free(camera);
        dc1394_camera_free_list(cameraList);
        dc1394_free(d);
        return 1;
    }

    const std::unique_ptr<dc1394video_modes_t> supportedVideoModes = std::make_unique<dc1394video_modes_t>();

    if (dc1394_video_get_supported_modes(camera, supportedVideoModes.get()) != dc1394error_t::DC1394_SUCCESS)
    {
        std::cerr << "Failed to get supported video modes" << std::endl;
        dc1394_camera_free(camera);
        dc1394_camera_free_list(cameraList);
        dc1394_free(d);
        return 1;
    }

    std::cout << "Supported video modes: " << std::endl;
    for (uint32_t i = 0; i < supportedVideoModes->num; i++)
    {
        std::cout << " - " << supportedVideoModes->modes[i] << std::endl;
    }

    std::cout << std::endl;

    // Setup video capture. See `types.h` in the libdc1394 source code for more details about the video modes.
    // Note: Don't trust what the camera says about supported video modes. The camera may not support all of them. It says the camera supports:
    // 320x240, YUV 422
    // 640x480, YUV 411
    // 640x480, YUV 422
    // yet in testing, the last mode didn't work; it would cause the camera to freeze
    if (dc1394_video_set_mode(camera, dc1394video_mode_t::DC1394_VIDEO_MODE_640x480_YUV411) != dc1394error_t::DC1394_SUCCESS ||
        dc1394_video_set_framerate(camera, dc1394framerate_t::DC1394_FRAMERATE_30) != dc1394error_t::DC1394_SUCCESS ||
        dc1394_capture_setup(camera, 4, DC1394_CAPTURE_FLAGS_DEFAULT) != dc1394error_t::DC1394_SUCCESS)
    {
        std::cerr << "Failed to configure video capture" << std::endl;
        dc1394_camera_free(camera);
        dc1394_camera_free_list(cameraList);
        dc1394_free(d);
        return 1;
    }

    dc1394_video_set_transmission(camera, dc1394switch_t::DC1394_ON);

    // Capture one frame
    dc1394video_frame_t *imgFrame;
    if (dc1394_capture_dequeue(camera, dc1394capture_policy_t::DC1394_CAPTURE_POLICY_WAIT, &imgFrame) != dc1394error_t::DC1394_SUCCESS)
    {
        std::cerr << "Failed to capture a frame" << std::endl;
        dc1394_video_set_transmission(camera, dc1394switch_t::DC1394_OFF);
        dc1394_capture_stop(camera);
        dc1394_camera_free(camera);
        dc1394_camera_free_list(cameraList);
        dc1394_free(d);
        return 1;
    }

    if (dc1394_capture_is_frame_corrupt(camera, imgFrame) == dc1394bool_t::DC1394_TRUE)
    {
        std::cerr << "Frame is corrupt" << std::endl;
        dc1394_camera_free(camera);
        dc1394_camera_free_list(cameraList);
        dc1394_free(d);
        return 1;
    }

    std::cout << std::endl;
    std::cout << " " << imgFrame->timestamp << " | " << getTimeFromUnixTimestamp(imgFrame->timestamp) << ": " << "Successfully captured a frame!" << std::endl;
    std::cout << "............. " << std::endl;
    std::cout << "Frame ID: " << imgFrame->id << std::endl;
    std::cout << "Frame size: " << imgFrame->size[0] << " x " << imgFrame->size[1] << std::endl;
    std::cout << "Frame bytes: " << imgFrame->image_bytes << std::endl;
    std::cout << "Frame padding bytes: " << imgFrame->padding_bytes << std::endl;
    std::cout << "Frame total bytes: " << imgFrame->total_bytes << std::endl;
    std::cout << "video mode: " << imgFrame->video_mode << std::endl;
    std::cout << "bits per pixel: " << imgFrame->data_depth << std::endl;
    std::cout << "color coding: " << imgFrame->color_coding << std::endl;
    std::cout << "YUV byte order: " << imgFrame->yuv_byte_order << std::endl;
    std::cout << "Little Endian? " << (imgFrame->little_endian == DC1394_TRUE ? "Yes" : "No") << std::endl;

    // Print the raw image data to a file
    const char* imageFilename = "captured_frame.raw";
    std::cout << "Writing captured frame to " << imageFilename << std::endl;
    FILE* imageFileObj = std::fopen(imageFilename, "wb");
    if (!imageFileObj)
    {
        std::cerr << "Failed to open file: " << imageFilename << std::endl;
    }
    else
    {
        size_t written = std::fwrite(imgFrame->image, 1, imgFrame->image_bytes, imageFileObj);
        if (written != imgFrame->image_bytes)
        {
            std::cerr << "Failed to write complete image data to file" << std::endl;
        }
        std::fclose(imageFileObj);
    }

    // Release frame
    dc1394_capture_enqueue(camera, imgFrame);

    // Stop video transmission
    dc1394_video_set_transmission(camera, dc1394switch_t::DC1394_OFF);
    dc1394_capture_stop(camera);

    // Cleanup
    dc1394_camera_free(camera);
    dc1394_camera_free_list(cameraList);
    dc1394_free(d);


    const int width  = 640;
    const int height = 480;
    const int num_pixels = width * height;
    const int blocks = num_pixels / 4;   // 4 pixels per 6-byte block
    const int expected_size = blocks * 6;

    std::string filename = "captured_frame.raw";

    // --- Read file ---
    std::ifstream f(filename, std::ios::binary);
    if (!f) {
        std::cerr << "Cannot open " << filename << "\n";
        return 1;
    }

    std::vector<uint8_t> data((std::istreambuf_iterator<char>(f)), {});
    if ((int)data.size() != expected_size) {
        std::cerr << "Invalid file size: got " << data.size()
                  << ", expected " << expected_size << "\n";
        return 1;
    }

    // --- Storage for Y/U/V ---
    std::vector<uint8_t> Y(num_pixels);
    std::vector<uint8_t> U(num_pixels);
    std::vector<uint8_t> V(num_pixels);

    // --- Decode blocks in order: U Y0 Y1 V Y2 Y3 ---
    for (int i = 0; i < blocks; i++) {
        int base = i * 6;

        uint8_t u = data[base + 0];
        uint8_t y0 = data[base + 1];
        uint8_t y1 = data[base + 2];
        uint8_t v = data[base + 3];
        uint8_t y2 = data[base + 4];
        uint8_t y3 = data[base + 5];

        U[i*4 + 0] = u;
        U[i*4 + 1] = u;
        U[i*4 + 2] = u;
        U[i*4 + 3] = u;

        V[i*4 + 0] = v;
        V[i*4 + 1] = v;
        V[i*4 + 2] = v;
        V[i*4 + 3] = v;

        Y[i*4 + 0] = y0;
        Y[i*4 + 1] = y1;
        Y[i*4 + 2] = y2;
        Y[i*4 + 3] = y3;
    }

    // --- Convert YUV → BGR (OpenCV uses BGR) ---
    cv::Mat img(height, width, CV_8UC3);

    for (int i = 0; i < num_pixels; i++) {
        float y = (float)Y[i];
        float u = (float)U[i] - 128.0f;
        float v = (float)V[i] - 128.0f;

        float r = y + 1.402f * v;
        float g = y - 0.344136f * u - 0.714136f * v;
        float b = y + 1.772f * u;

        img.data[i*3 + 0] = clamp(b);
        img.data[i*3 + 1] = clamp(g);
        img.data[i*3 + 2] = clamp(r);
    }

    // --- Save as PNG ---
    if (!cv::imwrite("output.png", img)) {
        std::cerr << "Failed to write output.png\n";
        return 1;
    }

    std::cout << "Saved output.png\n";



    return 0;
}
