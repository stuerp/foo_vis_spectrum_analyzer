
/** $VER: SWIFTAnalyzer.cpp (2026.12.13) P. Stuer - Based on TF3RDL's Sliding Windowed Infinite Fourier Transform (SWIFT), https://codepen.io/TF3RDL/pen/JjBzjeY **/

#include "pch.h"
#include "SWIFTAnalyzer.h"

#include "Support.h"

#pragma hdrstop

/// <summary>
/// Initializes a new instance.
/// </summary>
swift_analyzer_t::swift_analyzer_t(const state_t & state, uint32_t sampleRate, uint32_t channelCount, uint32_t channelSetup) : analyzer_t(state, sampleRate, channelCount, channelSetup, window_function_t())
{
}

/// <summary>
/// Initializes this instance.
/// </summary>
bool swift_analyzer_t::Initialize(const frequency_bands_t & frequencyBands) noexcept
{
    const double Constant1 = 4. * _State._IIRBandwidth / (double) _SampleRate;
    const double Constant2 = 1. / (_State._TimeResolution * (double) _SampleRate / 2000.);

    const double a = TwoPi / (double) _SampleRate;

    _Coefs.clear();
    _Coefs.reserve(frequencyBands.size());

    // Note: x and y are used instead of real and imaginary numbers since vector rotation is the equivalent of the complex one.
    // Pre-calculate rX and rY here since sin and cos functions are pretty slow.
    for (const auto & fb : frequencyBands)
    {
        assert(fb.Low <= fb.Center && fb.Center <= fb.High);

        const double rX    = std::cos(fb.Center * a);
        const double rY    = std::sin(fb.Center * a);

        const double Exponent      = -std::abs(fb.High - fb.Low) * Constant1 - Constant2;
        const double OneMinusDecay = -std::expm1(Exponent);
        const double Decay         = 1. - OneMinusDecay;

        const double Denominator   = std::hypot(OneMinusDecay, 2. * std::sqrt(Decay) * rY);
        const double Leakage       = std::pow(OneMinusDecay / Denominator, (double) _State._FilterBankOrder);
        const double Scale         = 2. / (1. + Leakage);

        _Coefs.emplace_back(rX, rY, Decay, OneMinusDecay, Scale);
    }

    return true;
}

/// <summary>
/// Calculates the transform and returns the updated frequency bands.
/// </summary>
bool swift_analyzer_t::AnalyzeAudio(const audio_sample * frames, size_t frameCount, uint32_t selectedChannels, frequency_bands_t & frequencyBands) noexcept
{
    for (auto & fb : frequencyBands)
        fb.Magnitude = 0.;

    const size_t SampleCount = frameCount * _ChannelCount;

    for (size_t i = 0; i < SampleCount; i += _ChannelCount)
    {
        const audio_sample Sample = Downmix(&frames[i], selectedChannels);

        size_t k = 0;

        for (auto & Coef : _Coefs)
        {
            swift_value_t CurValue = { Sample, 0. };

            for (uint32_t j = 0; j < _State._FilterBankOrder; ++j)
            {
                swift_value_t & Value = Coef.Values[j];

                Value =
                {
                    Value.x * Coef.RotX - Value.y * Coef.RotY + CurValue.x * Coef.OneMinusDecay,
                    Value.x * Coef.RotY + Value.y * Coef.RotX + CurValue.y * Coef.OneMinusDecay
                };

                CurValue = Value;
            }

            // CurValue now contains the last calculated value.
            frequencyBands[k].Magnitude = std::max(frequencyBands[k].Magnitude, (CurValue.x * CurValue.x) + (CurValue.y * CurValue.y));
            ++k;
        }
    }

    // Normalize the magnitudes taking into account negative-frequency leakage.
    for (size_t i = 0; i < frequencyBands.size(); ++i)
        frequencyBands[i].Magnitude = _Coefs[i].Scale * std::sqrt(frequencyBands[i].Magnitude);

    return true;
}
