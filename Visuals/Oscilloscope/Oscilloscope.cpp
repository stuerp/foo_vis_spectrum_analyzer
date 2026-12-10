
/** $VER: Oscilloscope.cpp (2026.11.05) P. Stuer - Implements an oscilloscope. **/

#include <pch.h>

#include "Oscilloscope.h"
#include "AmplitudeScaler.h"
#include "Support.h"
#include "Direct2D.h"

#pragma hdrstop

namespace Oscilloscope
{

/// <summary>
/// Destroys this instance.
/// </summary>
oscilloscope_t::~oscilloscope_t() noexcept
{
    Reset();
}

/// <summary>
/// Moves this instance on the canvas.
/// </summary>
void oscilloscope_t::Move(const D2D1_RECT_F & rect) noexcept
{
//  Log.Write("*** " __FUNCTION__ );

    InitializeMetrics(rect);
}

/// <summary>
/// Initializes this instance.
/// </summary>
void oscilloscope_t::Configure(graph_options_t * options, audio_processor_t * processor, bool isFirst, bool isLast) noexcept
{
    _GraphOptions = options;
    _Processor    = (processor_t *) processor;
    _IsFirst      = isFirst;
    _IsLast       = isLast;

    _SquareBitmaps = false;

    Reset();

    // Create the labels.
    {
        _Labels.clear();

        WCHAR Text[16] = { };

        for (double Amplitude = _GraphOptions->_AmplitudeLo; Amplitude <= _GraphOptions->_AmplitudeHi; Amplitude -= _GraphOptions->_AmplitudeStep)
        {
            ::StringCchPrintfW(Text, _countof(Text), L"%+d", (int) Amplitude);

            const label_t lb =
            {
                .Text = Text,
                .Amplitude = Amplitude
            };

            _Labels.push_back(lb);
        }

        if (!_Labels.empty())
        {
            _Labels.front().IsMin = true;
            _Labels.back().IsMax  = true;
        }
    }

    CreateDeviceIndependentResources();
}

/// <summary>
/// Renders this instance.
/// </summary>
void oscilloscope_t::Render(ID2D1DeviceContext * deviceContext) noexcept
{
    // Bail out if no audio is playing. We need the channel count and configuration to draw the axes.
    if (_Processor->_Chunk.is_empty())
        return;

    if (_GraphOptions->HasXAxis() && (_ChunkDuration != _Processor->_Chunk.get_duration()))
    {
        _StaticContext.Reset();

        _AxesCount = 0;
    }

    HRESULT hr = CreateDeviceSpecificResources(deviceContext);

    if (FAILED(hr))
        return;

    const FLOAT YAxisWidth = _YAxisTextStyle.Width;

    FLOAT XOffset = 0.f;
    FLOAT YAxisCount = 0.f;

    if (_GraphOptions->HasYAxis() && _GraphOptions->_YAxisLeft)
    {
        XOffset = YAxisWidth;

        ++YAxisCount;
    }

    if (_GraphOptions->HasYAxis() && _GraphOptions->_YAxisRight)
        ++YAxisCount;

    ComPtr<ID2D1PathGeometry> Geometry;
    std::vector<signal_segment_t> Segments;

    // Create the signal.
    if (!_State._IsPaused || (_State._IsPaused && _State._VisualizeDuringPause))
    {
        // Create the signal geometry.
        const D2D1_SIZE_F SignalSize = { _Size.width - (YAxisWidth * YAxisCount), _Size.height };

        {
            audio_chunk_impl DstChunk;

            const double Ratio = (double) _Processor->_Chunk.get_sample_count() / (double) SignalSize.width;

            _Downsampler.Process(_Processor->_Chunk, DstChunk, Ratio);

            hr = CreateSignalGeometry(DstChunk, SignalSize, Geometry, Segments);

            if (FAILED(hr))
                return;
        }
    }
    else
        Geometry.Reset();

    {
        const FLOAT Opacity = (_State._Afterglow != 0.f) ? std::expf(-(1000.f / (FLOAT) _State._TargetRefreshRate) / _State._Afterglow) : 0.f;

        _OpacityEffect->SetValue(D2D1_OPACITY_PROP_OPACITY, Opacity);

        _BlurEffect->SetValue(D2D1_GAUSSIANBLUR_PROP_STANDARD_DEVIATION, _State._BlurSigma);
    }

    const size_t BitmapIndex = 1 - _PrevBitmapIndex;

    // Draw the signal in the composite buffer.
    {
        _DeviceContext->SetTarget(_Bitmaps[BitmapIndex].Get());

        _DeviceContext->BeginDraw();

        _DeviceContext->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);

        _DeviceContext->Clear(); // Transparent

        if (_State._HasPhosphorDecay)
        {
            // Draw a faded and blurred version of the previous bitmap.
            {
                _OpacityEffect->SetInput(0, _Bitmaps[_PrevBitmapIndex].Get());

                _DeviceContext->DrawImage(_BlurEffect.Get());
            }

            // Draw a faded and wide version of the signal.
            if (_State._HasVelocityBrightness)
                DrawSignalSegments(_DeviceContext.Get(), Segments, _SignalLineStyle._Thickness * 3.f, .25f);
            else if (Geometry)
            {
                FLOAT OldOpacity = _SignalLineStyle.Brush->GetOpacity();

                _SignalLineStyle.Brush->SetOpacity(OldOpacity * .25f);

                _DeviceContext->DrawGeometry(Geometry.Get(), _SignalLineStyle.Brush.Get(), _SignalLineStyle._Thickness * 3.f, _SignalStrokeStyle.Get());

                _SignalLineStyle.Brush->SetOpacity(OldOpacity);
            }
        }

        // Draw a normal version of the signal.
        if (_State._HasVelocityBrightness)
            DrawSignalSegments(_DeviceContext.Get(), Segments, _SignalLineStyle._Thickness);
        else if (Geometry)
        {
            _DeviceContext->DrawGeometry(Geometry.Get(), _SignalLineStyle.Brush.Get(), _SignalLineStyle._Thickness, _SignalStrokeStyle.Get());
        }

        hr = _DeviceContext->EndDraw();
    }

    {
        // Draw the static content.
        {
            const D2D1_MATRIX_3X2_F Translate = D2D1::Matrix3x2F::Translation(_Rect.left, _Rect.top);

            deviceContext->SetTransform(Translate);

            deviceContext->DrawImage(_StaticContext.Get());
        }

        // Draw the composite buffer to the window.
        {
            const D2D1_MATRIX_3X2_F Translate = D2D1::Matrix3x2F::Translation(_Rect.left + XOffset, _Rect.top);

            deviceContext->SetTransform(Translate);

            deviceContext->DrawBitmap(_Bitmaps[BitmapIndex].Get());
        }

        deviceContext->SetTransform(D2D1::Matrix3x2F::Identity());
    }

    _PrevBitmapIndex = BitmapIndex;
}

/// <summary>
/// Resets this instance.
/// </summary>
void oscilloscope_t::Reset() noexcept
{
    DeleteDeviceSpecificResources();
    DeleteDeviceIndependentResources();

    __super::Reset();
}

/// <summary>
/// Creates resources which are not bound to any D3D device. Their lifetime effectively extends for the duration of the app.
/// </summary>
HRESULT oscilloscope_t::CreateDeviceIndependentResources() noexcept
{
    HRESULT hr = oscilloscope_base_t::CreateDeviceIndependentResources();

    return hr;
}

/// <summary>
/// Releases the device independent resources.
/// </summary>
void oscilloscope_t::DeleteDeviceIndependentResources() noexcept
{
    oscilloscope_base_t::DeleteDeviceIndependentResources();
}

/// <summary>
/// Creates resources which are bound to a particular D3D device.
/// </summary>
HRESULT oscilloscope_t::CreateDeviceSpecificResources(ID2D1DeviceContext * deviceContext) noexcept
{
    if (_State._ColorsHaveChanged || _State._SizeHasChanged)
        DeleteDeviceSpecificResources();

    HRESULT hr = oscilloscope_base_t::CreateDeviceSpecificResources(deviceContext);

    if (FAILED(hr))
        return hr;

    auto & StyleManager = _GraphOptions->_UseLocalStyles ? _GraphOptions->_StyleManager : _State._StyleManager;

    // The font style is created prescaled to counter the Scale transform in the command list.
    if (_XAxisTextStyle.Brush == nullptr)
    {
        _XAxisTextStyle = *StyleManager.GetStyle(VisualElement::XAxisText);

        _XAxisTextStyle.SetColor(&_State);

        hr = _XAxisTextStyle.CreateDeviceSpecificResources(deviceContext, _Size, L"-999", 1.f);

        if (FAILED(hr))
            return hr;
    }

    // The font style is created prescaled to counter the Scale transform in the command list.
    if (_YAxisTextStyle.Brush == nullptr)
    {
        _YAxisTextStyle = *StyleManager.GetStyle(VisualElement::YAxisText);

        _YAxisTextStyle.SetColor(&_State);

        hr = _YAxisTextStyle.CreateDeviceSpecificResources(deviceContext, _Size, L"-999", 1.f);

        if (FAILED(hr))
            return hr;
    }

    const uint32_t AxesCount = (size_t) _State._Downmix ? 1u : std::popcount(_Processor->_Chunk.get_channel_config() & _GraphOptions->_ActiveChannelMask);

    if ((_StaticContext == nullptr) || (_AxesCount != AxesCount))
        hr = CreateStaticContent(AxesCount);

    return hr;
}

/// <summary>
/// Releases the device specific resources.
/// </summary>
void oscilloscope_t::DeleteDeviceSpecificResources() noexcept
{
    _StaticContext.Reset();
    _AxesCount = 0;

    _YAxisTextStyle.DeleteDeviceSpecificResources();
    _XAxisTextStyle.DeleteDeviceSpecificResources();

    oscilloscope_base_t::DeleteDeviceSpecificResources();
}

/// <summary>
/// Creates the path geometry for the signal.
/// </summary>
HRESULT oscilloscope_t::CreateSignalGeometry(const audio_chunk & chunk, const D2D1_SIZE_F & clientSize, ComPtr<ID2D1PathGeometry> & geometry, std::vector<signal_segment_t> & segments) noexcept
{
    size_t FrameCount = chunk.get_sample_count();                       // get_sample_count() actually returns the number of frames.
    const size_t SourceFrameCount = FrameCount;
    const FLOAT SampleInterval = (SourceFrameCount > 0) ? (FLOAT) (chunk.get_duration() / (double) SourceFrameCount) : 0.f;
    const bool UseVelocityDimming = _State._HasVelocityBrightness;

    segments.clear();

    const uint32_t ChannelCount         = chunk.get_channel_count();
    const uint32_t AvailableChannelMask = chunk.get_channel_config();         // Mask containing the channels in the audio chunk.

          uint32_t ActiveChannelMask    = _GraphOptions->_ActiveChannelMask;  // Mask containing the channels selected by the user.

    const size_t ActiveChannelCount = (size_t) std::popcount(AvailableChannelMask & ActiveChannelMask);

    const FLOAT ChannelHeight = clientSize.height / (FLOAT) ActiveChannelCount; // Height available to one channel.
    const FLOAT ChannelMax    = ChannelHeight * (_GraphOptions->HasYAxis() ? 1.0f : 0.5f);

    const audio_sample * Frames = chunk.get_data();

    if (_State._ZeroCrossingTrigger && (FrameCount >= 4))
    {
        const size_t SearchFrameCount = FrameCount / 2;
        const size_t CrossIndex = FindZeroCrossing(Frames, SearchFrameCount, ChannelCount);

        if (CrossIndex < SearchFrameCount)
        {
            Frames     += CrossIndex * ChannelCount;
            FrameCount -= CrossIndex;
        }
    }

    if (FrameCount < 2)
        return S_FALSE;

    // Create the signal geometry.
    {
        amplitude_scaler_t Scaler;

        switch (_GraphOptions->_YAxisMode)
        {
            case YAxisMode::None:
                Scaler.SetNormalizedMode();
                break;

            case YAxisMode::Decibels:
                Scaler.SetDecibelMode(_GraphOptions->_AmplitudeLo, _GraphOptions->_AmplitudeHi);
                break;

            case YAxisMode::Linear:
                Scaler.SetLinearMode(_GraphOptions->_AmplitudeLo, _GraphOptions->_AmplitudeHi, _GraphOptions->_Gamma, _GraphOptions->_UseAbsolute);
                break;
        }

        HRESULT hr = S_OK;

        if (!UseVelocityDimming)
        {
            hr = Direct2DFactory::Get()->CreatePathGeometry(geometry.ReleaseAndGetAddressOf());
            if (FAILED(hr))
                return hr;
        }

        const auto InputGain = _State._YInputGain;
        const auto DeltaX    = clientSize.width / (FLOAT) FrameCount;

        ComPtr<ID2D1GeometrySink> Sink;

        if (!UseVelocityDimming)
        {
            hr = geometry->Open(Sink.GetAddressOf());
            if (FAILED(hr))
                return hr;
        }

        FLOAT ChannelBaseline = ChannelMax;
            
        auto ChannelIndex = (size_t) 0;

        uint32_t RemainingChannels = AvailableChannelMask;

        for (const auto & Channel : _State._ChannelOrder)
        {
            if ((RemainingChannels == 0) || (ActiveChannelMask == 0))
                break;

            // The channel has been found in the chunk.
            {
                if ((RemainingChannels & (uint32_t) Channel) == 0)
                    continue;

                RemainingChannels &= ~(uint32_t) Channel;
            }

            // The channel has been selected for display.
            {
                if ((ActiveChannelMask & (uint32_t) Channel) == 0)
                    continue;

                ActiveChannelMask &= ~(uint32_t) Channel;
            }

            // Determine the index of the channel in the chunk.
            {
                const uint32_t PrecedingChannels = AvailableChannelMask & ((uint32_t) Channel - 1u);

                ChannelIndex = (size_t) std::popcount(PrecedingChannels);

                assert(ChannelIndex < ChannelCount);
            }

            // Create the geometry.
            {
                const audio_sample * Samples = Frames + ChannelIndex;

                // Calculate the y-coordinate of the sample.
                const auto ScaleSample = [InputGain, ChannelMax, ChannelBaseline, &Scaler](const audio_sample sample) noexcept -> FLOAT
                {
                    const FLOAT NormalizedSample = std::clamp((FLOAT) (Scaler(sample) * InputGain), -1.f, 1.f);

                    return ChannelBaseline - (NormalizedSample * ChannelMax);
                };

                FLOAT x = 0.f;
                FLOAT y = ScaleSample(*Samples);
                D2D1_POINT_2F PreviousPoint = D2D1::Point2F(x, y);

                if (!UseVelocityDimming)
                    Sink->BeginFigure(PreviousPoint, D2D1_FIGURE_BEGIN_HOLLOW);

                for (size_t FrameNumber = 1; FrameNumber < FrameCount; ++FrameNumber)
                {
                    Samples += ChannelCount;

                    x += DeltaX;
                    y = ScaleSample(*Samples);
                    const D2D1_POINT_2F CurrentPoint = D2D1::Point2F(x, y);

                    if (UseVelocityDimming)
                    {
                        const FLOAT NormalizedDX = (CurrentPoint.x - PreviousPoint.x) / clientSize.width;
                        const FLOAT NormalizedDY = (CurrentPoint.y - PreviousPoint.y) / clientSize.height;
                        const FLOAT Distance = std::sqrtf((NormalizedDX * NormalizedDX) + (NormalizedDY * NormalizedDY));
                        segments.push_back({ PreviousPoint, CurrentPoint, GetVelocityOpacity(Distance, SampleInterval) });
                    }
                    else
                        Sink->AddLine(CurrentPoint);

                    PreviousPoint = CurrentPoint;
                }

                if (!UseVelocityDimming)
                    Sink->EndFigure(D2D1_FIGURE_END_OPEN);

                ChannelBaseline += ChannelHeight;
            }
        }

        if (!UseVelocityDimming)
            hr = Sink->Close();

        return hr;
    }
}

/// <summary>
/// Creates a command list to render the grid and the X and Y axis labels.
/// </summary>
HRESULT oscilloscope_t::CreateStaticContent(uint32_t axesCount) noexcept
{
    _StaticContext.Reset();

    const FLOAT ChannelHeight = _Size.height / (FLOAT) axesCount; // Height available to one channel.
    const FLOAT YAxisWidth = _YAxisTextStyle.Width;

    const FLOAT x1 = 0.f         + ((_GraphOptions->HasYAxis() && _GraphOptions->_YAxisLeft)  ? YAxisWidth : 0.f);
    const FLOAT x2 = _Size.width - ((_GraphOptions->HasYAxis() && _GraphOptions->_YAxisRight) ? YAxisWidth : 0.f);

    // Create a command list that will store the grid pattern and the axes.
    HRESULT hr = _DeviceContext->CreateCommandList(_StaticContext.GetAddressOf());

    if (FAILED(hr))
        return hr;

    _DeviceContext->SetTarget(_StaticContext.Get());

    _DeviceContext->BeginDraw();

    _DeviceContext->SetAntialiasMode(D2D1_ANTIALIAS_MODE_ALIASED); // Prevent line blurring

    // Y-axis
    if (_GraphOptions->HasYAxis())
    {
        _YAxisTextStyle.SetHorizontalAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);
        _YAxisTextStyle.SetVerticalAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

        FLOAT y1 = 0.f;
        FLOAT y2 = ChannelHeight;

        D2D1_RECT_F TextRect = { };

        for (uint32_t i = 0; i < axesCount; ++i)
        {
            if (_GraphOptions->_YAxisLeft)
                _DeviceContext->DrawLine(D2D1::Point2F(YAxisWidth, y1), D2D1::Point2F(YAxisWidth, y2), _YAxisLineStyle.Brush.Get(), _YAxisLineStyle._Thickness, nullptr);

            if (_GraphOptions->_YAxisRight)
                _DeviceContext->DrawLine(D2D1::Point2F(_Size.width - (YAxisWidth - 1.f), y1), D2D1::Point2F(_Size.width - (YAxisWidth - 1.f), y2), _YAxisLineStyle.Brush.Get(), _YAxisLineStyle._Thickness, nullptr);

            if (_YAxisTextStyle.IsEnabled())
            {
                for (const label_t & Label : _Labels)
                {
                    const FLOAT y = msc::Map(_GraphOptions->ScaleAmplitude(ToMagnitude(Label.Amplitude)), 0., 1., y2, y1);

                    if (_HorizontalGridLineStyle.IsEnabled())
                        _DeviceContext->DrawLine(D2D1::Point2F(x1, y), D2D1::Point2F(x2, y), _HorizontalGridLineStyle.Brush.Get(), _HorizontalGridLineStyle._Thickness, _StaticStrokeStyle.Get());

                    TextRect.top    = Label.IsMin ? y - _YAxisTextStyle.Height : (Label.IsMax ? y : y - (_YAxisTextStyle.Height / 2.f));
                    TextRect.bottom = TextRect.top + _YAxisTextStyle.Height;

                    if (_GraphOptions->_YAxisLeft)
                    {
                        TextRect.left  = 0.f;
                        TextRect.right = YAxisWidth - 2.f;

                        _DeviceContext->DrawText(Label.Text.c_str(), (UINT) Label.Text.size(), _YAxisTextStyle.TextFormat.Get(), TextRect, _YAxisTextStyle.Brush.Get(), D2D1_DRAW_TEXT_OPTIONS_CLIP);
                    }

                    if (_GraphOptions->_YAxisRight)
                    {
                        TextRect.left  = x2 + 2.f;
                        TextRect.right = _Size.width - 1.f;

                        _DeviceContext->DrawText(Label.Text.c_str(), (UINT) Label.Text.size(), _YAxisTextStyle.TextFormat.Get(), TextRect, _YAxisTextStyle.Brush.Get(), D2D1_DRAW_TEXT_OPTIONS_CLIP);
                    }
                }
            }

            y1  = y2;
            y2 += ChannelHeight;
        }
    }

    // X-axis
    if (_GraphOptions->HasXAxis())
    {
        _XAxisTextStyle.SetHorizontalAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
        _XAxisTextStyle.SetVerticalAlignment(DWRITE_PARAGRAPH_ALIGNMENT_FAR);

        FLOAT y = ChannelHeight * (_GraphOptions->HasYAxis() ? 1.0f : 0.5f);

        FLOAT y1 = 0;
        FLOAT y2 = ChannelHeight;

        D2D1_RECT_F TextRect = { 0.f, 0.f, x2, 0.f };

        _ChunkDuration = _Processor->_Chunk.get_duration();

        const int dt = (int) (_ChunkDuration * 100.); // Convert to 10-milliseconds units

        for (uint32_t i = 0; i < axesCount; ++i)
        {
            int Time = dt;

            if (_XAxisLineStyle.IsEnabled())
                _DeviceContext->DrawLine(D2D1::Point2F(x1, y), D2D1::Point2F(x2, y), _XAxisLineStyle.Brush.Get(), _XAxisLineStyle._Thickness, _StaticStrokeStyle.Get());

            if (_XAxisTextStyle.IsEnabled())
            {
                TextRect.bottom = y;

                const FLOAT dx = (x2 - x1) / 10.f;

                for (TextRect.left = x1 + dx; TextRect.left < x2; TextRect.left += dx)
                {
                    if (_VerticalGridLineStyle.IsEnabled())
                        _DeviceContext->DrawLine(D2D1::Point2F(TextRect.left, y1), D2D1::Point2F(TextRect.left, y2), _VerticalGridLineStyle.Brush.Get(), _VerticalGridLineStyle._Thickness, _StaticStrokeStyle.Get());

                    WCHAR Text[8] = { };

                    ::StringCchPrintfW(Text, _countof(Text), L"%3d ms", Time);

                    _DeviceContext->DrawText(Text, (UINT32) ::wcslen(Text), _XAxisTextStyle.TextFormat.Get(), TextRect, _XAxisTextStyle.Brush.Get(), D2D1_DRAW_TEXT_OPTIONS_CLIP);

                    Time += dt;
                }
            }

            y += ChannelHeight;

            y1 += ChannelHeight;
            y2 += ChannelHeight;
        }
    }

    (void) _DeviceContext->EndDraw();

    hr = _StaticContext->Close();

    _AxesCount = axesCount;

    return hr;
}

}
