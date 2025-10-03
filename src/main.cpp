#include <iostream>
#include "pipewire/pipewire.h"
#include "spa/pod/builder.h"
#include "spa/param/latency-utils.h"

struct Port
{
    class AudioFilter *filterContext = nullptr;
};

class AudioFilter
{
private:
    pw_main_loop *loop = nullptr;
    pw_filter *filter = nullptr;
    Port *inputPort = {};
    Port *outputPort = {};
    uint8_t buffer[1024] = {};
    const spa_pod *params[1] = {};

public:
    AudioFilter()=default;
    ~AudioFilter();
    static void on_process(void *user_data, spa_io_position *position);
    static void do_quit(void *user_data, int signal);
    bool initialize(int argc = 0, char *argv[] = nullptr);
    void run();
    void cleanup();
};

AudioFilter::~AudioFilter()
{
    cleanup();
}

bool AudioFilter::initialize(int argc, char *argv[])
{
    pw_init(&argc, &argv);
    loop = pw_main_loop_new(nullptr);
    if (!loop)
    {
        std::cerr << "Failed to create main loop" << std::endl;
        return false;
    }
    pw_loop_add_signal(pw_main_loop_get_loop(loop), SIGINT, do_quit, this);
    pw_loop_add_signal(pw_main_loop_get_loop(loop), SIGTERM, do_quit, this);

    static const pw_filter_events filter_events = {
        PW_VERSION_FILTER_EVENTS,
        .process = on_process,
    };

    filter = pw_filter_new_simple(
        pw_main_loop_get_loop(loop),
        "audio-filter",
        pw_properties_new(
            PW_KEY_MEDIA_TYPE, "Audio",
            PW_KEY_MEDIA_CATEGORY, "Filter",
            PW_KEY_MEDIA_ROLE, "DSP",
            nullptr),
        &filter_events,
        this);

    if (!filter)
    {
        std::cerr << "Failed to create filter" << std::endl;
        return false;
    }

    inputPort = static_cast<Port *>(pw_filter_add_port(
        filter,
        SPA_DIRECTION_INPUT,
        PW_FILTER_PORT_FLAG_MAP_BUFFERS,
        sizeof(Port),
        pw_properties_new(
            PW_KEY_PORT_NAME, "input",
            nullptr),
        nullptr,
        0));
    if (!inputPort)
    {
        std::cerr << "Failed to create input port" << std::endl;
        return false;
    }

    outputPort = static_cast<Port *>(pw_filter_add_port(
        filter,
        SPA_DIRECTION_OUTPUT,
        PW_FILTER_PORT_FLAG_MAP_BUFFERS,
        sizeof(Port),
        pw_properties_new(
            PW_KEY_PORT_NAME, "output",
            nullptr),
        nullptr,
        0));
    if (!outputPort)
    {
        std::cerr << "Failed to create output port" << std::endl;
        return false;
    }

    struct spa_pod_builder b = SPA_POD_BUILDER_INIT(buffer, sizeof(buffer));
    struct spa_process_latency_info latency_info = SPA_PROCESS_LATENCY_INFO_INIT(.ns = 10 * SPA_NSEC_PER_MSEC);

    params[0] = spa_process_latency_build(
        &b,
        SPA_PARAM_ProcessLatency,
        &latency_info);

    if (pw_filter_connect(filter, PW_FILTER_FLAG_RT_PROCESS, params, 1) < 0)
    {
        std::cerr << "Failed to connect filter" << std::endl;
        return false;
    }
    std::cout << "Filter initialized and running" << std::endl;
    return true;
}

void AudioFilter::cleanup()
{
    if (filter)
    {
        pw_filter_destroy(filter);
        filter = nullptr;
    }
    if (loop)
    {
        pw_main_loop_destroy(loop);
        loop = nullptr;
    }
    pw_deinit();
}
void AudioFilter::run()
{
    if (loop)
        pw_main_loop_run(loop);
}

void AudioFilter::on_process(void *user_data, spa_io_position *position)
{
    AudioFilter *self = static_cast<AudioFilter *>(user_data);
    // Processing logic would go here
}

void AudioFilter::do_quit(void *user_data, int signal)
{
    AudioFilter *self = static_cast<AudioFilter *>(user_data);
    if (self->loop)
        pw_main_loop_quit(self->loop);
}

int main(int argc, char *argv[])
{
    AudioFilter filter;
    bool success = filter.initialize(argc, argv);
    if (success)
    {
        filter.run();
    }
    filter.cleanup();
    return 0;
}