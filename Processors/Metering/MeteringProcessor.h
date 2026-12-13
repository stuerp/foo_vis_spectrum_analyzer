
/** $VER: MeteringProcessor.h (2026.12.13) P. Stuer - Implements an audio processor for the metering visualizations. **/

#pragma once

#include "BaseProcessor.h"
#include "State.h"

#include <sdk/audio_chunk.h>

#include <numbers>

namespace Metering
{

/// <summary>
/// Represents the peak and RMS measurements for one audio channel.
/// </summary>
struct measurement_t : ::measurement_t
{
    measurement_t(Channels channel, const WCHAR * channelName) noexcept : ::measurement_t(channel, channelName)
    {
        HoldDuration = 0.;
        FallSpeed = 0.;
        Opacity  = 1.;

        RMSTotal = 0.;

        Peak = -std::numeric_limits<double>::infinity();
        NormalizedPeak = 0.;
        MaxNormalizedPeak = 0.;

        RMS = -std::numeric_limits<double>::infinity();
        NormalizedRMS = 0.;
    }

    // User settings
    double HoldDuration;        // Peak hold time, in seconds [0, 2]
    double FallSpeed;           // Peak fall rate, in dB/s [0, 240]
    double Opacity;             // [0, 1]

    // Measurements
    double RMSTotal;            // Sum of squared sample amplitudes accumulated over the current RMS window.

    double Peak;                // in dBFS
    double NormalizedPeak;      // [0, 1], Normalized and smoothed value used for rendering
    double MaxNormalizedPeak;   // [0, 1], Normalized and smoothed value used for rendering

    double RMS;                 // in dBFS
    double NormalizedRMS;       // [0, 1], Normalized and smoothed value used for rendering
};

class processor_t final : public audio_processor_t
{
public:
    processor_t(state_t & state) : audio_processor_t(state) { }

    processor_t(const processor_t &) = delete;
    processor_t(processor_t &&) = delete;

    processor_t & operator=(const processor_t &) = delete;
    processor_t & operator=(processor_t &&) = delete;

    virtual ~processor_t() = default;

public:
    void Configure(const graph_options_t * options) noexcept override final;
    void Reset() noexcept override final;
    void Process(const audio_chunk & chunk) noexcept override final;
    void AnimatePeaks(bool isStopped) noexcept override final;

    void ResetMeasurements(ResetOptions options) noexcept override final;

private:
    void InitializeMeasurements(uint32_t channelMask, ChannelPair selectedChannelPair) noexcept;
    void ResetRMSDependentValues() noexcept;

    double NormalizeLLevelValue(double level) const noexcept
    {
        return msc::Map(level, -1., 1., 0., 1.);
    }

    double NormalizeValue(double amplitude) const noexcept
    {
        return std::clamp(msc::Map(amplitude, _Options->_AmplitudeLo, _Options->_AmplitudeHi, 0., 1.), 0., 1.);
    }

    double SmoothValue(double value, double smoothedValue) const noexcept
    {
        switch (_State._SmoothingMethod)
        {
            default:

            case SmoothingMethod::None:
                return value;

            case SmoothingMethod::Average:
                return std::clamp((smoothedValue * _State._SmoothingFactor) + (value * (1. - _State._SmoothingFactor)), 0., 1.);

            case SmoothingMethod::Peak:
                return std::clamp(std::max(smoothedValue * _State._SmoothingFactor, value), 0., 1.);
        }
    }

public:
    audio_chunk_impl _Chunk;

    // Peak meter
    std::vector<measurement_t> _Measurements;
    uint32_t _SelectedChannels = 0;
    ChannelPair _SelectedChannelPair = ChannelPair::FrontLeftRight;

    double _RMSTimeElapsed  = 0.; // Elapsed time in the current RMS window (in seconds).
    size_t _RMSFrameCount   = 0;  // Number of frames used in the current RMS window.

    // Balance and correlation accumulators
    double _LeftSumSquared  = 0.; // Sum of squared left-channel amplitudes.
    double _RightSumSquared = 0.; // Sum of squared right-channel amplitudes.

    double _MidSumSquared   = 0.; // Sum of squared Mid amplitudes.
    double _SideSumSquared  = 0.; // Sum of squared Side amplitudes.

    // Normalized meter values
    double _Balance         = 0.5; // [0, 1], 0.5 = Center
    double _Phase           = 0.5; // [0, 1], 0.5 = Center

    static constexpr double Amax = 1. / std::numbers::sqrt2;
    const double dBCorrection = -20. * std::log10(Amax); // 3.01 dB;
};

}
