#include <dc1394/dc1394.h>
#include <iostream>
#include <ctime>
#include <memory>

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

    std::cout << "------ Camera information ------" << std::endl;
    std::cout << "Vendor   | Vendor ID          :     " << camera->vendor << " " << " (0x" << std::hex << camera->vendor_id << std::dec << ")" << " " << camera->vendor_id << "d" << std::endl;
    std::cout << "Model    | Model ID           :     " << camera->model << " " << "(0x" << std::hex << camera->model_id << std::dec << ")" << " " << camera->model_id << "d" << std::endl;
    std::cout << "GUID                          :     0x" << std::hex << camera->guid << std::dec << " " << camera->guid << "d" << std::endl;
    std::cout << "Unit specific ID              :     0x" << std::hex << camera->unit_spec_ID << std::dec << " " << camera->unit_spec_ID << "d" << std::endl;
    std::cout << "IIDC version                  :     " << camera->iidc_version << std::endl;
    std::cout << "Unit directory                :     0x" << std::hex << camera->unit_directory << std::dec << " " << camera->unit_directory << "d" << std::endl;

    std::cout << "Unit dependent directory      :     0x" << std::hex << camera->unit_dependent_directory << std::dec << " " << camera->unit_dependent_directory << "d" << std::endl;
    std::cout << "Multi-shot capable            ?      " << (camera->multi_shot_capable ? "Yes" : "No") << std::endl;
    std::cout << "On-Off switching supported    ?      " << (camera->can_switch_on_off ? "Yes" : "No") << std::endl;

    std::cout << std::endl;
    std::cout << "~~~~~~ 1394 Link information ~~~~~" << std::endl;
    std::cout << "1394b support (Firewire 800)  ?      " << (camera->bmode_capable ? "Yes" : "No") << std::endl;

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
    std::cout << "color coding: " << imgFrame->color_coding << std::endl;
    std::cout << "YUV byte order: " << imgFrame->yuv_byte_order << std::endl;

    // Release frame
    dc1394_capture_enqueue(camera, imgFrame);

    // Stop video transmission
    dc1394_video_set_transmission(camera, dc1394switch_t::DC1394_OFF);
    dc1394_capture_stop(camera);

    // Cleanup
    dc1394_camera_free(camera);
    dc1394_camera_free_list(cameraList);
    dc1394_free(d);

    std::cout << "Done." << std::endl;

    return 0;
}
