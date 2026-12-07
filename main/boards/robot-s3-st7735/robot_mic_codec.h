#ifndef _ROBOT_MIC_CODEC_H_
#define _ROBOT_MIC_CODEC_H_

#include "codecs/no_audio_codec.h"

#include <esp_log.h>
#include <cmath>
#include <cstdint>
#include <cstdlib>

class RobotMicCodec : public NoAudioCodecSimplex {
public:
    using NoAudioCodecSimplex::NoAudioCodecSimplex;

protected:
    int Read(int16_t* dest, int samples) override {
        const int samples_read = NoAudioCodec::Read(dest, samples);
        AmplifyAndMeasure(dest, samples_read);
        return samples_read;
    }

private:
    static constexpr int kMicGain = 1;
    static constexpr int kLogIntervalSamples = 16000;
    static constexpr const char* kTag = "RobotMic";

    int64_t squared_sum_ = 0;
    int measured_samples_ = 0;
    int peak_ = 0;
    int clipped_samples_ = 0;

    static constexpr int kDcShift = 10;
    int32_t dc_estimate_ = 0;
    int previous_sample_ = 0;
    int before_previous_sample_ = 0;

    static int MedianOfThree(int a, int b, int c) {
        const int low = a < b ? a : b;
        const int high = a < b ? b : a;
        return c < low ? low : (c > high ? high : c);
    }

    int RemoveImpulse(int sample) {
        const int filtered = MedianOfThree(before_previous_sample_, previous_sample_, sample);
        before_previous_sample_ = previous_sample_;
        previous_sample_ = sample;
        return filtered;
    }

    int RemoveDc(int sample) {
        dc_estimate_ += ((sample << 4) - dc_estimate_) >> kDcShift;
        return sample - (dc_estimate_ >> 4);
    }

    void AmplifyAndMeasure(int16_t* data, int samples) {
        for (int i = 0; i < samples; ++i) {
            const int amplified = RemoveDc(RemoveImpulse(data[i])) * kMicGain;
            const int clamped = amplified > INT16_MAX ? INT16_MAX : (amplified < -INT16_MAX ? -INT16_MAX : amplified);
            data[i] = static_cast<int16_t>(clamped);

            const int magnitude = std::abs(clamped);
            squared_sum_ += static_cast<int64_t>(clamped) * clamped;
            peak_ = magnitude > peak_ ? magnitude : peak_;
            clipped_samples_ += magnitude >= INT16_MAX ? 1 : 0;
        }
        measured_samples_ += samples;
        if (measured_samples_ >= kLogIntervalSamples) {
            LogLevelAndReset();
        }
    }

    void LogLevelAndReset() {
        const int rms = static_cast<int>(std::sqrt(static_cast<double>(squared_sum_) / measured_samples_));
        ESP_LOGI(kTag, "level rms=%d peak=%d clipped=%d", rms, peak_, clipped_samples_);
        squared_sum_ = 0;
        measured_samples_ = 0;
        peak_ = 0;
        clipped_samples_ = 0;
    }
};

#endif  // _ROBOT_MIC_CODEC_H_
