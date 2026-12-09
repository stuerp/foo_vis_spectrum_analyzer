
/** $VER: OscilloscopeProcessor.cpp (2026.10.28) P. Stuer - Implements an audio processor for the oscilloscope visualization. **/

#include <pch.h>

#include "OscilloscopeProcessor.h"

#include "Downmixer.h"

namespace Oscilloscope
{
    /// <summary>
    /// 
    /// </summary>
    void processor_t::Configure(const graph_options_t * options) noexcept
    {
        __super::Configure(options);
    }

    /// <summary>
    /// 
    /// </summary>
    void processor_t::Reset() noexcept
    {
        __super::Reset();

        _Chunk.reset();
    }

    /// <summary>
    /// 
    /// </summary>
    void processor_t::Process(const audio_chunk & chunk) noexcept
    {
        if (_State._Downmix)
        {
            downmixer_t Downmixer;

            Downmixer(chunk, _Options->_ActiveChannelMask, _Chunk);
        }
        else
            _Chunk.copy(chunk, true);

        // Flip the polarity of the left and/or right channel of the channel pair (X-Y mode only).
        // This is done before the chunk reaches the oscilloscope so that the trigger, the amplitude scaling and the renderer all see the flipped signal.
        if (_State._XYMode && (_Options->_InvertLeftChannel || _Options->_InvertRightChannel))
        {
            const uint32_t ChannelCount = _Chunk.get_channel_count();
            const uint32_t Available    = _Chunk.get_channel_config();      // Channels in the chunk. The samples are interleaved in the order of the bits of this mask.
            const uint32_t Pair         = ChannelPairs[(size_t) _Options->_ChannelPair];

            const uint32_t LeftBit  = Pair & (~Pair + 1u);                  // Lowest bit of the pair: the left channel.
            const uint32_t RightBit = Pair ^ LeftBit;                       // The other bit: the right channel.

            const auto Invert = [this, ChannelCount, Available](const uint32_t channelBit) noexcept
            {
                if (((Available & channelBit) == 0) || (ChannelCount == 0))
                    return;

                // The index of a channel in a frame is the number of channels that precede it in the chunk.
                const size_t ChannelIndex = (size_t) std::popcount(Available & (channelBit - 1u));

                if (ChannelIndex >= ChannelCount)
                    return;

                audio_sample * Sample = _Chunk.get_data() + ChannelIndex;

                for (size_t i = 0, n = _Chunk.get_sample_count(); i < n; ++i, Sample += ChannelCount) // get_sample_count() actually returns the number of frames.
                    *Sample = -*Sample;
            };

            if (_Options->_InvertLeftChannel)
                Invert(LeftBit);

            if (_Options->_InvertRightChannel)
                Invert(RightBit);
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
}
