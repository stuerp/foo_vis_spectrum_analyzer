
/** $VER: GoniometerProcessor.cpp (2026.12.24) P. Stuer - Implements an audio processor for the goniometer. **/

#include <pch.h>

#include "GoniometerProcessor.h"

#include <cmath>
#include <numbers>

namespace Goniometer
{

/// <summary>
/// Configures this instance.
/// </summary>
void processor_t::Configure(const graph_options_t * options) noexcept
{
    __super::Configure(options);

    _LowBand  = _State._LowBand;
    _HighBand = _State._HighBand;

    SetColorMode(_State._GoniometerColorMode);
    SetCrossoverMode(_State._CrossoverMode);
    SetVisualGain(_State._LowVisualGain, _State._MidVisualGain, _State._HighVisualGain);
}

/// <summary>
/// Resets this instance.
/// </summary>
void processor_t::Reset() noexcept
{
    __super::Reset();

    PointCount = 0;

    _Chunk.reset();
}

/// <summary>
/// Processes an audio chunk.
/// </summary>
void processor_t::Process(const audio_chunk & chunk) noexcept
{
    PointCount = 0;

    if (chunk.is_empty())
    {
        Reset();

        return;
    }

    Configure(_LowBand, _HighBand, (double) chunk.get_sample_rate());

    const size_t FrameCount             = chunk.get_sample_count();    // get_sample_count() actually returns the number of frames.

    const uint32_t ChannelCount         = chunk.get_channel_count();
    const uint32_t AvailableChannelMask = chunk.get_channel_config();                                       // Mask containing the channels in the audio chunk.
    const uint32_t ActiveChannelMask    = _Options->_ActiveChannelMask;                                     // Mask containing the channels selected by the user.
    const uint32_t PairedChannelMask    = audio_processor_t::ChannelPairs[(size_t) _Options->_ChannelPair]; // Mask containing the channels selected by the user as a channel pair.

    const uint32_t ChannelMask = AvailableChannelMask & ActiveChannelMask & ((ChannelCount > 1) ? PairedChannelMask : ~0u);

    if ((FrameCount == 0) || (ChannelCount < 1) || (ChannelMask == 0))
        return;

    size_t ChannelIndexL = 0;
    size_t ChannelIndexR = 0;

    if (ChannelCount > 1)
    {
        const auto ChannelBitL = (uint32_t)        std::countr_zero(ChannelMask);
        const auto ChannelBitR = (uint32_t) (31u - std::countl_zero(ChannelMask));

        ChannelIndexL = (size_t) std::popcount(AvailableChannelMask & ((1u << ChannelBitL) - 1u)); // Index of the channel 1 sample in the audio chunk.
        ChannelIndexR = (size_t) std::popcount(AvailableChannelMask & ((1u << ChannelBitR) - 1u)); // Index of the channel 2 sample in the audio chunk.
    }

    {
        const auto PointCapacity = (_ColorMode == goniometer::ColorMode::Triband) ? (FrameCount * 3) : FrameCount;

        if (Points.size() < PointCapacity)
            Points.resize(PointCapacity);
    }

    double LeftPowerSum = 0., RightPowerSum = 0., CrossPowerSum = 0.;

    const audio_sample * CurrentFrame = chunk.get_data();

    for (size_t FrameIndex = 0; FrameIndex < FrameCount; ++FrameIndex)
    {
        const auto SampleL = CurrentFrame[ChannelIndexL];
        const auto SampleR = CurrentFrame[ChannelIndexR];

        {
            // Reset the low-band, mid-band, and high-band amplitudes of both channels.
            double LowL = 0., MidL = 0., HighL = 0., LowR = 0., MidR = 0., HighR = 0.;

            _CrossoverL.Process(SampleL, LowL, MidL, HighL);
            _CrossoverR.Process(SampleR, LowR, MidR, HighR);

            if (_ColorMode == goniometer::ColorMode::Mono)
            {
                AddPoint(SampleL, SampleR, _MonoColor);
            }
            else
            {
                const double LowBandPower  = (LowL  * LowL)  + (LowR  * LowR);
                const double MidBandPower  = (MidL  * MidL)  + (MidR  * MidR);
                const double HighBandPower = (HighL * HighL) + (HighR * HighR);

                if (_ColorMode == goniometer::ColorMode::RGB)
                {
                    const auto TotalBandPower = LowBandPower + MidBandPower + HighBandPower + 1e-12;

                    const auto Color = D2D1::ColorF((float) std::sqrt(LowBandPower / TotalBandPower), (float) std::sqrt(MidBandPower / TotalBandPower), (float) std::sqrt(HighBandPower / TotalBandPower), (FLOAT) _MidOpacity);

                    AddPoint(SampleL, SampleR, Color);
                }
                else
                {
                    if (LowBandPower > _BandPowerThreshold)
                        AddPoint(LowL,  LowR,  _LowColor);

                    if (MidBandPower > _BandPowerThreshold)
                        AddPoint(MidL,  MidR,  _MidColor);

                    if (HighBandPower > _BandPowerThreshold)
                        AddPoint(HighL, HighR, _HighColor);
                }
            }
        }

        // Update the correlation accumulators.
        LeftPowerSum  += SampleL * SampleL;
        RightPowerSum += SampleR * SampleR;
        CrossPowerSum += SampleL * SampleR;

        CurrentFrame += ChannelCount;
    }

    // Calculate the normalized cross-correlation coefficient.
    {
        const double Normalizer = std::sqrt(LeftPowerSum * RightPowerSum);

        const double InstantCorrelation = (Normalizer > 1e-20) ? std::clamp(CrossPowerSum / Normalizer, -1., 1.) : 0.;

        _Correlation += (InstantCorrelation - _Correlation) * .16; // Avoid jitter by smoothing the value.
    }
}

/// <summary>
/// 
/// </summary>
void processor_t::AnimatePeaks(bool isStopped) noexcept
{
    if (isStopped)
        _Chunk.reset();
}

/// <summary>
/// Adds a point.
/// </summary>
void processor_t::AddPoint(double l, double r, const D2D1_COLOR_F color) noexcept
{
    constexpr double InverseSqrt2 = 1. / std::numbers::sqrt2_v<double>; // = cos 45 = sin 45

    const auto x = (FLOAT) std::clamp((l - r) * InverseSqrt2 * _State._XInputGain, -1., 1.); // Side component
    const auto y = (FLOAT) std::clamp((l + r) * InverseSqrt2 * _State._YInputGain, -1., 1.); // Mid component

    Points[PointCount++] =
    {
        x, y,
        color,
    };
}

/// <summary>
/// Configures the audio processor.
/// </summary>
HRESULT processor_t::Configure(double lowBand, double highBand, double sampleRate) noexcept
{
    if ((lowBand >= highBand) || (sampleRate <= 0.))
        return E_INVALIDARG;

    if ((lowBand == _LowBand) && (highBand == _HighBand) && (sampleRate == _SampleRate))
        return S_FALSE;

    _LowBand    = lowBand;
    _HighBand   = highBand;
    _SampleRate = sampleRate;

    HRESULT hr = _CrossoverL.Configure(_LowBand, _HighBand, sampleRate);

    if (FAILED(hr))
        return hr;

    hr = _CrossoverR.Configure(_LowBand, _HighBand, sampleRate);

    if (FAILED(hr))
        return hr;

    hr = _CrossoverL.SetCrossoverMode(_CrossoverMode);

    if (FAILED(hr))
        return hr;

    hr = _CrossoverR.SetCrossoverMode(_CrossoverMode);

    return hr;
}

/// <summary>
/// 
/// </summary>
HRESULT processor_t::SetCrossoverMode(crossover::Mode mode) noexcept
{
    if (mode == _CrossoverMode)
        return S_FALSE;

    _CrossoverMode = mode;

    HRESULT hr = _CrossoverL.SetCrossoverMode(_CrossoverMode);

    if (FAILED(hr))
        return hr;

    hr = _CrossoverR.SetCrossoverMode(_CrossoverMode);

    return hr;
}

}
