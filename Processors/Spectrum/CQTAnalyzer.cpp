
/** $VER: CQTAnalyzer.cpp (2026.12.13) P. Stuer - Based on TF3RDL's Constant-Q analyzer, https://codepen.io/TF3RDL/pen/poQJwRW **/

#include "pch.h"

#include "CQTAnalyzer.h"

#pragma hdrstop

/// <summary>
/// Initializes a new instance.
/// </summary>
cqt_analyzer_t::cqt_analyzer_t(const state_t & state, uint32_t sampleRate, uint32_t channelCount, uint32_t channelSetup, const window_function_t & windowFunction) : analyzer_t(state, sampleRate, channelCount, channelSetup, windowFunction)
{
}

/// <summary>
/// Calculates the Constant-Q Transform on the sample data and returns the frequency bands using a variable-window Goertzel bank with adaptive decimation.
/// Each frequency band chooses its own observation length and sampling period.
/// </summary>
bool cqt_analyzer_t::AnalyzeAudio(const audio_sample * frames, size_t frameCount, uint32_t selectedChannels, frequency_bands_t & frequencyBands) noexcept
{
    if ((frames == nullptr) || (frameCount == 0) || (_ChannelCount == 0) || (_SampleRate == 0))
        return false;

    const double FrequencyResolution = (double) _SampleRate / (double) frameCount; // Fs / frameCount

    constexpr bool UseGranularSamplingPeriod = false;
    constexpr bool UseGranularBandwidth = true;

    // Precompute the selected-channel average once, one value per audio frame.
    if (_MonoSamples.size() != frameCount)
        _MonoSamples.resize(frameCount);

    for (size_t SrcFrame = 0, DstFrame = 0; DstFrame < frameCount; SrcFrame += _ChannelCount, ++DstFrame)
        _MonoSamples[DstFrame] = Downmix(&frames[SrcFrame], selectedChannels);

    for (frequency_band_t & fb : frequencyBands)
    {
        assert(fb.Low <= fb.Center && fb.Center <= fb.High);

        // Calculate the band width (in Hz).
        const double Bandwidth = std::abs(fb.High - fb.Low) + (FrequencyResolution * _State._CQTBandwidthOffset);

        if (Bandwidth <= 0.)
        {
            fb.Magnitude = 0.;
            continue;
        }

        // Calculate frame duration (in seconds).
        const double FrameDuration = std::min(1. / Bandwidth, (double) frameCount / (double) _SampleRate);

        if (FrameDuration <= 0.)
        {
            fb.Magnitude = 0.;
            continue;
        }

        // Calculate the number of frames per band.
        const size_t BandFrameCount = [&]() -> size_t
        {
            double Count = FrameDuration * (double) _SampleRate;

            if (!UseGranularBandwidth)
                Count = std::min(std::trunc(std::pow(2., std::round(std::log2(Count)))), (double) frameCount);

            return (size_t) std::clamp(std::trunc(Count), 1., (double) frameCount);
        }();

        // Calculate the optimal sampling period.
        const size_t SamplingPeriod = [&]() -> size_t
        {
            double Period = std::max(1., std::trunc(((double) _SampleRate * _State._CQTDownSample) / (fb.Center + Bandwidth)));

            if (!UseGranularSamplingPeriod)
                Period = std::pow(2., std::trunc(std::log2(Period)));

            return (size_t) std::max(1., Period);
        }();

        const double EffectiveNyquist = (double) _SampleRate / (2. * (double) SamplingPeriod);

        // Goertzel coefficient. Effective sample rate is Fs / SamplingPeriod.
        const double Omega = TwoPi * fb.Center * (double) SamplingPeriod / (double) _SampleRate;

        const double Cos   = std::cos(Omega);
        const double Sin   = std::sin(Omega);
        const double Coeff = 2. * Cos;

        const double Alignment = std::clamp(_State._CQTAlignment, -1., 1.);

        const double OffsetFloat = std::trunc((double)(frameCount - BandFrameCount) * (0.5 + Alignment * 0.5));
        const size_t Offset = (size_t) std::clamp(OffsetFloat, 0., (double)(frameCount - BandFrameCount));

        const size_t LoSample = Offset;
        const size_t HiSample = Offset + BandFrameCount - 1;

        if (HiSample <= LoSample || HiSample >= frameCount)
        {
            fb.Magnitude = 0.;
            continue;
        }

        double f1 = 0.;
        double f2 = 0.;

        double WindowSum = 0.;

        for (size_t SampleIndex = LoSample; SampleIndex <= HiSample; SampleIndex += SamplingPeriod)
        {
            const double Position = (double) (SampleIndex - LoSample) / (double) (HiSample - LoSample);

            const double x = Position * 2. - 1.;
            const double w = WindowFunction(x);

            const auto Sample = (audio_sample) _MonoSamples[SampleIndex] * w;

            const double s = Sample + (Coeff * f1) - f2;

            f2 = f1;
            f1 = s;

            WindowSum += w;

            if (HiSample - SampleIndex < SamplingPeriod)
                break;
        }

        if (WindowSum <= 0.)
        {
            fb.Magnitude = 0.;
            continue;
        }

        const double Real = f1 - f2 * Cos;
        const double Imag =      f2 * Sin;

        const double Magnitude = std::hypot(Real, Imag);

        const bool IsDC      = (fb.Center == 0.);
        const bool IsNyquist = (fb.Center == EffectiveNyquist);

        const double Scale = (IsDC || IsNyquist) ? 1. : 2.;

        fb.Magnitude = (Scale * Magnitude) / WindowSum;
    }

    return true;
}
