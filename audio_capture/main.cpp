#include <pipewire/pipewire.h>
#include <spa/param/audio/format-utils.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <csignal>

/*
1. Initialize PipeWire and establish a connection.
2. Enumerate available audio capture devices programmatically.
3. Select the Scarlett by its node.name property.
4. Negotiate a ten-channel audio format.
5. Receive audio buffers through callbacks.
6. Calculate and display peak amplitude for each channel independently.
7. Wrap everything in a reusable C++ library.
*/


/*int main(int argc, char* argv[]) {
    return 0;
}*/


constexpr uint32_t Channels = 10;
constexpr uint32_t SampleRate = 48000;

pw_main_loop* loop = nullptr;
pw_stream* stream = nullptr;

void ProcessAudio(const float* samples, uint32_t frameCount) {
    static std::array<float, Channels> peaks{};
    static uint32_t accumulatedFrames = 0;

    for (uint32_t frame = 0; frame < frameCount; ++frame) {
        for (uint32_t ch = 0; ch < Channels; ++ch) {
            const float sample = samples[frame * Channels + ch];
            peaks[ch] = std::max(peaks[ch], std::abs(sample));
        }
    }

    accumulatedFrames += frameCount;

    // Update the display approximately 10 times per second.
    if (accumulatedFrames >= SampleRate / 10) {
        std::printf("\r");
        for (float peak : peaks) {
            std::printf("%7.4f ", peak);
        }
        std::fflush(stdout);

        peaks.fill(0.0f);
        accumulatedFrames = 0;
    }
}

void OnProcess(void*) {
    pw_buffer* buffer = pw_stream_dequeue_buffer(stream);
    if (!buffer) {
        return;
    }

    spa_data& data = buffer->buffer->datas[0];
    if (data.data && data.chunk) {
        const std::byte* bytes = static_cast<const std::byte*>(data.data);
        const float* samples = reinterpret_cast<const float*>(bytes + data.chunk->offset);
        const uint32_t frameCount = data.chunk->size / (sizeof(float) * Channels);
        ProcessAudio(samples, frameCount);
    }

    pw_stream_queue_buffer(stream, buffer);
}

void OnQuit(void*, int) {
    pw_main_loop_quit(loop);
}

int main() {
    pw_init(nullptr, nullptr);

    loop = pw_main_loop_new(nullptr);

    if (!loop) {
        return 1;
    }

    pw_loop_add_signal(pw_main_loop_get_loop(loop), SIGINT, OnQuit, nullptr);

    pw_stream_events events{};
    events.version = PW_VERSION_STREAM_EVENTS;
    events.process = OnProcess;

    stream = pw_stream_new_simple(
        pw_main_loop_get_loop(loop),
        "Audio Capture",
        pw_properties_new(
            PW_KEY_MEDIA_TYPE, "Audio",
            PW_KEY_MEDIA_CATEGORY, "Capture",
            PW_KEY_MEDIA_ROLE, "Music",
            nullptr
        ),
        &events,
        nullptr
    );

    if (!stream) {
        std::fprintf(stderr, "Failed to create stream\n");
        pw_main_loop_destroy(loop);
        pw_deinit();
        return 1;
    }

    alignas(8) uint8_t storage[1024];

    spa_pod_builder builder = SPA_POD_BUILDER_INIT(storage, sizeof(storage));

    spa_audio_info_raw format{};
    format.format = SPA_AUDIO_FORMAT_F32;
    format.rate = SampleRate;
    format.channels = Channels;

    for (uint32_t i = 0; i < Channels; ++i) {
        format.position[i] = SPA_AUDIO_CHANNEL_AUX0 + i;
    }

    const spa_pod* params[] = {spa_format_audio_raw_build(&builder, SPA_PARAM_EnumFormat, &format)};

    const pw_stream_flags flags = static_cast<pw_stream_flags>(PW_STREAM_FLAG_AUTOCONNECT | PW_STREAM_FLAG_MAP_BUFFERS);
    const int result = pw_stream_connect(stream, PW_DIRECTION_INPUT, PW_ID_ANY, flags, params, 1);

    if (result < 0) {
        std::fprintf(stderr, "Failed to connect: %d\n", result);
    } else {
        pw_main_loop_run(loop);
    }

    pw_stream_destroy(stream);
    pw_main_loop_destroy(loop);
    pw_deinit();

    return result < 0;
}





