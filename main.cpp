#include <dc1394/dc1394.h>
#include <iostream>

int main()
{
    dc1394_t *d;
    dc1394camera_list_t *list;
    dc1394camera_t *camera;
    dc1394video_frame_t *frame;

    d = dc1394_new();
    if (!d)
    {
        std::cerr << "Failed to initialize libdc1394" << std::endl;
        return 1;
    }

    if (dc1394_camera_enumerate(d, &list) != DC1394_SUCCESS)
    {
        std::cerr << "Failed to enumerate cameras" << std::endl;
        dc1394_free(d);
        return 1;
    }

    if (list->num == 0)
    {
        std::cerr << "No cameras found" << std::endl;
        dc1394_camera_free_list(list);
        dc1394_free(d);
        return 1;
    }

    camera = dc1394_camera_new(d, list->ids[0].guid);
    if (!camera)
    {
        std::cerr << "Failed to initialize camera" << std::endl;
        dc1394_camera_free_list(list);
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

    std::cout << "~~~~~~ 1394 Link information ~~~~~" << std::endl;
    std::cout << "1394b support (Firewire 800)  ?      " << (camera->bmode_capable ? "Yes" : "No") << std::endl;


    // Setup video capture
    if (dc1394_video_set_mode(camera, DC1394_VIDEO_MODE_640x480_MONO8) != DC1394_SUCCESS ||
        dc1394_video_set_framerate(camera, DC1394_FRAMERATE_30) != DC1394_SUCCESS ||
        dc1394_capture_setup(camera, 4, DC1394_CAPTURE_FLAGS_DEFAULT) != DC1394_SUCCESS)
    {
        std::cerr << "Failed to configure video capture" << std::endl;
        dc1394_camera_free(camera);
        dc1394_camera_free_list(list);
        dc1394_free(d);
        return 1;
    }

    dc1394_video_set_transmission(camera, DC1394_ON);

    // Capture one frame
    if (dc1394_capture_dequeue(camera, DC1394_CAPTURE_POLICY_WAIT, &frame) != DC1394_SUCCESS)
    {
        std::cerr << "Failed to capture a frame" << std::endl;
        dc1394_video_set_transmission(camera, DC1394_OFF);
        dc1394_capture_stop(camera);
        dc1394_camera_free(camera);
        dc1394_camera_free_list(list);
        dc1394_free(d);
        return 1;
    }

    std::cout << "Captured a frame of size: " << frame->size[0] << " x " << frame->size[1] << std::endl;

    // Release frame
    dc1394_capture_enqueue(camera, frame);

    // Stop video transmission
    dc1394_video_set_transmission(camera, DC1394_OFF);
    dc1394_capture_stop(camera);

    // Cleanup
    dc1394_camera_free(camera);
    dc1394_camera_free_list(list);
    dc1394_free(d);

    std::cout << "Done." << std::endl;

    return 0;
}
