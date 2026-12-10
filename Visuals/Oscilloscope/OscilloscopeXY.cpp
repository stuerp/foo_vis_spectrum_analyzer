
/** $VER: OscilloscopeXY.cpp (2026.11.05) P. Stuer - Implements an oscilloscope in X-Y mode. **/

#include <pch.h>

#include "OscilloscopeXY.h"

#include "AmplitudeScaler.h"
#include "Direct2D.h"
#include "Support.h"

#pragma hdrstop

namespace Oscilloscope
{

/// <summary>
/// Destroys this instance.
/// </summary>
oscilloscope_xy_t::~oscilloscope_xy_t() noexcept
{
    Reset();
}

/// <summary>
/// Moves this instance on the canvas.
/// </summary>
void oscilloscope_xy_t::Move(const D2D1_RECT_F & rect) noexcept
{
//  Log.Write("*** " __FUNCTION__ );

    InitializeMetrics(rect);
}

/// <summary>
/// Initializes this instance.
/// </summary>
void oscilloscope_xy_t::Configure(graph_options_t * options, audio_processor_t * processor, bool isFirst, bool isLast) noexcept
{
    _GraphOptions = options;
    _Processor    = (processor_t *) processor;
    _IsFirst      = isFirst;
    _IsLast       = isLast;

    _SquareBitmaps = true;

    Reset();

    CreateDeviceIndependentResources();
}

/// <summary>
/// Renders this instance.
/// </summary>
void oscilloscope_xy_t::Render(ID2D1DeviceContext * deviceContext) noexcept
{
    HRESULT hr = CreateDeviceSpecificResources(deviceContext);

    if (FAILED(hr))
        return;

    ComPtr<ID2D1TransformedGeometry> TransformedGeometry;
    std::vector<signal_segment_t> Segments;

    // Create the signal.
    if (!_State._IsPaused || (_State._IsPaused && _State._VisualizeDuringPause))
    {
        hr = CreateSignalGeometry(_Processor->_Chunk, TransformedGeometry, Segments);

        if (FAILED(hr))
            return;
    }
    else
        TransformedGeometry.Reset();

    {
        const FLOAT Opacity = (_State._Afterglow != 0.f) ? std::expf(-(1000.f / (FLOAT) _State._TargetRefreshRate) / _State._Afterglow) : 0.f;

        _OpacityEffect->SetValue(D2D1_OPACITY_PROP_OPACITY, Opacity);

        _BlurEffect->SetValue(D2D1_GAUSSIANBLUR_PROP_STANDARD_DEVIATION, _State._BlurSigma);
    }

    const size_t BitmapIndex = 1 - _PrevBitmapIndex;

    // Draw the signal in the composite buffer. Keep drawing even if no signal data is available to create the blur effect.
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
            else if (TransformedGeometry)
            {
                FLOAT OldOpacity = _SignalLineStyle.Brush->GetOpacity();

                _SignalLineStyle.Brush->SetOpacity(OldOpacity * .25f);

                _DeviceContext->DrawGeometry(TransformedGeometry.Get(), _SignalLineStyle.Brush.Get(), _SignalLineStyle._Thickness * 3.f, _SignalStrokeStyle.Get());

                _SignalLineStyle.Brush->SetOpacity(OldOpacity);
            }
        }

        // Draw the new content.
        if (_State._HasVelocityBrightness)
            DrawSignalSegments(_DeviceContext.Get(), Segments, _SignalLineStyle._Thickness);
        else if (TransformedGeometry)
        {
            _DeviceContext->DrawGeometry(TransformedGeometry.Get(), _SignalLineStyle.Brush.Get(), _SignalLineStyle._Thickness, _SignalStrokeStyle.Get());
        }

        hr = _DeviceContext->EndDraw();

        if (FAILED(hr))
            return;
    }

    {
        // Draw the static content.
        {
            const auto Translate = D2D1::Matrix3x2F::Translation(_Rect.left + _CenterX, _Rect.top + _CenterY);
            const auto Rotate    = D2D1::Matrix3x2F::Rotation(_State._Rotation, D2D1::Point2F(0.f, 0.f));

            deviceContext->SetTransform(Rotate * Translate);

            deviceContext->DrawImage(_StaticContent.Get());
        }

        // Draw the composite buffer to the window.
        {
            const auto Translate = D2D1::Matrix3x2F::Translation(_Rect.left + ((_Size.width - _Side) / 2.f), _Rect.top + ((_Size.height - _Side) / 2.f));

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
void oscilloscope_xy_t::Reset() noexcept
{
    DeleteDeviceSpecificResources();
    DeleteDeviceIndependentResources();

    __super::Reset();
}

/// <summary>
/// Creates resources which are not bound to any D3D device. Their lifetime effectively extends for the duration of the app.
/// </summary>
HRESULT oscilloscope_xy_t::CreateDeviceIndependentResources() noexcept
{
    HRESULT hr = oscilloscope_base_t::CreateDeviceIndependentResources();

    return hr;
}

/// <summary>
/// Releases the device independent resources.
/// </summary>
void oscilloscope_xy_t::DeleteDeviceIndependentResources() noexcept
{
    oscilloscope_base_t::DeleteDeviceIndependentResources();
}

/// <summary>
/// Creates resources which are bound to a particular D3D device.
/// </summary>
HRESULT oscilloscope_xy_t::CreateDeviceSpecificResources(ID2D1DeviceContext * deviceContext) noexcept
{
    if (_State._ColorsHaveChanged || _State._SizeHasChanged)
        DeleteDeviceSpecificResources();

    HRESULT hr = oscilloscope_base_t::CreateDeviceSpecificResources(deviceContext);

    if (FAILED(hr))
        return hr;

    auto & StyleManager = _GraphOptions->_UseLocalStyles ? _GraphOptions->_StyleManager : _State._StyleManager;

    if (_XAxisTextStyle.Brush == nullptr)
    {
        _XAxisTextStyle = *StyleManager.GetStyle(VisualElement::XAxisText);

        _XAxisTextStyle.SetColor(&_State);

        // The font style is created prescaled to counter the Scale transform in the command list.
        hr = _XAxisTextStyle.CreateDeviceSpecificResources(deviceContext, _Size, L"+0.0", _HalfSide);

        if (FAILED(hr))
            return hr;
    }

    if (_YAxisTextStyle.Brush == nullptr)
    {
        _YAxisTextStyle = *StyleManager.GetStyle(VisualElement::YAxisText);

        _YAxisTextStyle.SetColor(&_State);

        // The font style is created prescaled to counter the Scale transform in the command list.
        hr = _YAxisTextStyle.CreateDeviceSpecificResources(deviceContext, _Size, L"+0.0", _HalfSide);

        if (FAILED(hr))
            return hr;
    }

    if (_StaticContent == nullptr)
        hr = CreateStaticContent();

    return hr;
}

/// <summary>
/// Deletes the device specific resources.
/// </summary>
void oscilloscope_xy_t::DeleteDeviceSpecificResources() noexcept
{
    _StaticContent.Reset();

    _YAxisTextStyle.DeleteDeviceSpecificResources();
    _XAxisTextStyle.DeleteDeviceSpecificResources();

    oscilloscope_base_t::DeleteDeviceSpecificResources();
}

/// <summary>
/// Creates a command list to render the static content (grid, the X and Y axis labels).
/// This is created in a [-1, 1] axis setup and scaled up as necessary.
/// </summary>
HRESULT oscilloscope_xy_t::CreateStaticContent() noexcept
{
    HRESULT hr = S_OK;

    _TranslateTransform = D2D1::Matrix3x2F::Translation(_HalfSide, _HalfSide);
    _ScaleTransform     = D2D1::Matrix3x2F::Scale(D2D1::SizeF(_HalfSide, _HalfSide));

    // Create a command list that will store the grid pattern and the axes.
    if (SUCCEEDED(hr))
        hr = _DeviceContext->CreateCommandList(_StaticContent.GetAddressOf());

    if (SUCCEEDED(hr))
    {
        // A grid mark, drawn on both sides of the center of both axes.
        struct mark_t
        {
            FLOAT Position;             // Distance from the center, [0, 1]
            WCHAR NegativeText[8];
            WCHAR PositiveText[8];
            bool HasLabel;              // True if this mark is labeled. The X and the Y axis always label the same marks.
        };

        // Maximum number of labels on an axis with an amplitude scale.
        constexpr size_t MaxLabelCount = 8;

        std::vector<mark_t> Marks;

        if (!_GraphOptions->HasYAxis())
        {
            for (FLOAT p = .2f; p < 1.01f; p += .2f)
            {
                mark_t Mark = { .Position = p, .HasLabel = true };

                ::StringCchPrintfW(Mark.NegativeText, _countof(Mark.NegativeText), L"%-.1f", -p);
                ::StringCchPrintfW(Mark.PositiveText, _countof(Mark.PositiveText), L"%+.1f",  p);

                Marks.push_back(Mark);
            }
        }
        else
        {
            // The text formats are prescaled so the font size is in the same units as the grid.
            const FLOAT XFontSize = (_XAxisTextStyle.TextFormat != nullptr) ? _XAxisTextStyle.TextFormat->GetFontSize() : 0.f;
            const FLOAT YFontSize = (_YAxisTextStyle.TextFormat != nullptr) ? _YAxisTextStyle.TextFormat->GetFontSize() : 0.f;

            const double Step = std::max(std::abs(_GraphOptions->_AmplitudeStep), 1.);
            const int StepCount = (int) ((_GraphOptions->_AmplitudeHi - _GraphOptions->_AmplitudeLo) / Step);

            // Collect the marks from the outside in so that crowded labels are dropped near the center.
            for (int i = StepCount; i >= 0; --i)
            {
                const double Amplitude = _GraphOptions->_AmplitudeLo + (i * Step);
                const FLOAT p = (FLOAT) _GraphOptions->ScaleAmplitude(ToMagnitude(Amplitude));

                if (!((p > .001f) && (p < 1.001f)))
                    continue;

                mark_t Mark = { .Position = p };

                ::StringCchPrintfW(Mark.NegativeText, _countof(Mark.NegativeText), L"%+d", (int) Amplitude);
                ::StringCchPrintfW(Mark.PositiveText, _countof(Mark.PositiveText), L"%+d", (int) Amplitude);

                Marks.push_back(Mark);
            }

            // Decide which marks get a label. This is done once for both axes so that they always show the same numbers.
            // At most MaxLabelCount marks are labeled, evenly spread and starting at the outermost mark. A label is also dropped when it would overlap its neighbor
            // or the labels of the other axis near the origin. The widest labels, those of the X axis, determine how much room a label needs.
            {
                const FLOAT FontSize = std::max(XFontSize, YFontSize);
                const size_t Stride  = std::max<size_t>(1, (Marks.size() + (MaxLabelCount - 1)) / MaxLabelCount);

                FLOAT PrevLabel = 2.f;

                for (size_t i = 0; i < Marks.size(); i += Stride)
                {
                    mark_t & Mark = Marks[i];

                    if ((PrevLabel - Mark.Position >= FontSize * 1.25f) && (Mark.Position >= FontSize * 1.3f))
                    {
                        Mark.HasLabel = true;

                        PrevLabel = Mark.Position;
                    }
                }
            }
        }

        _DeviceContext->SetTarget(_StaticContent.Get());

        _DeviceContext->BeginDraw();

        _DeviceContext->SetTransform(_ScaleTransform);
        _DeviceContext->SetAntialiasMode(D2D1_ANTIALIAS_MODE_ALIASED); // Prevent line blurring

        // With a scaled amplitude axis the origin is in the bottom left corner. Without one it is in the center.
        const bool IsScaled = _GraphOptions->HasYAxis();

        const auto DrawVerticalGridLine = [this](FLOAT x) noexcept
        {
            if (_VerticalGridLineStyle.IsEnabled())
                _DeviceContext->DrawLine(D2D1::Point2F(x, -1.f), D2D1::Point2F(x, 1.f), _VerticalGridLineStyle.Brush.Get(), 1.f, _StaticStrokeStyle.Get());
        };

        const auto DrawHorizontalGridLine = [this](FLOAT y) noexcept
        {
            if (_HorizontalGridLineStyle.IsEnabled())
                _DeviceContext->DrawLine(D2D1::Point2F(-1.f, y), D2D1::Point2F(1.f, y), _HorizontalGridLineStyle.Brush.Get(), 1.f, _StaticStrokeStyle.Get());
        };

        const auto DrawLabel = [this](const WCHAR * text, style_t & style, const D2D1_RECT_F & rect, DWRITE_TEXT_ALIGNMENT horizontal, DWRITE_PARAGRAPH_ALIGNMENT vertical) noexcept
        {
            style.SetHorizontalAlignment(horizontal);
            style.SetVerticalAlignment(vertical);

            _DeviceContext->DrawText(text, (UINT32) ::wcslen(text), style.TextFormat.Get(), rect, style.Brush.Get(), D2D1_DRAW_TEXT_OPTIONS_CLIP);
        };

        // Draw the grid.
        for (const auto & Mark : Marks)
        {
            const FLOAT p = Mark.Position;

            if (IsScaled)
            {
                DrawVerticalGridLine((2.f * p) - 1.f);
                DrawHorizontalGridLine(1.f - (2.f * p));
            }
            else
            {
                DrawVerticalGridLine( p);
                DrawVerticalGridLine(-p);
                DrawHorizontalGridLine( p);
                DrawHorizontalGridLine(-p);
            }
        }

        // Draw the X-axis and Y-axis on top of the grid. Keep them one pixel inside the edge so they are not clipped.
        {
            const FLOAT Edge = 1.f - (1.f / std::max(_HalfSide, 1.f));

            const FLOAT x = IsScaled ? -Edge : 0.f;
            const FLOAT y = IsScaled ?  Edge : 0.f;

            _DeviceContext->DrawLine(D2D1::Point2F(-1.f, y), D2D1::Point2F(1.f, y), _XAxisLineStyle.Brush.Get(), 1.f, _StaticStrokeStyle.Get());
            _DeviceContext->DrawLine(D2D1::Point2F(x, -1.f), D2D1::Point2F(x, 1.f), _YAxisLineStyle.Brush.Get(), 1.f, _StaticStrokeStyle.Get());
        }

        // Draw the labels.
        if (!IsScaled)
        {
            // X-axis labels: along the horizontal axis, each one just inside its vertical grid line.
            if (_GraphOptions->HasXAxis())
            {
                DrawLabel(L"0.0", _XAxisTextStyle, { -1.f, .01f, 1.f, 1.f }, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_NEAR);

                for (const auto & Mark : Marks)
                {
                    const FLOAT x = Mark.Position;

                    DrawLabel(Mark.NegativeText, _XAxisTextStyle, { -x + .01f, .01f, 0.f, 1.f }, DWRITE_TEXT_ALIGNMENT_LEADING,  DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
                    DrawLabel(Mark.PositiveText, _XAxisTextStyle, { 0.f, .01f, x - .01f, 1.f },  DWRITE_TEXT_ALIGNMENT_TRAILING, DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
                }
            }

            // Y-axis labels: along the vertical axis, each one just inside its horizontal grid line (the mirror image of the X-axis labels).
            // The vertical axis of the plot points down (a positive sample is drawn below the center), so the label below the center is the positive one.
            // There is no amplitude axis in this mode so the style of the Y-axis text decides if the labels are shown.
            if (_YAxisTextStyle.IsEnabled())
            {
                for (const auto & Mark : Marks)
                {
                    const FLOAT y = Mark.Position;

                    DrawLabel(Mark.NegativeText, _YAxisTextStyle, { .01f, -y + .01f, 1.f, 0.f }, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
                    DrawLabel(Mark.PositiveText, _YAxisTextStyle, { .01f, 0.f, 1.f, y - .01f },  DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_FAR);
                }
            }
        }
        else
        {
            const FLOAT XFontSize = (_XAxisTextStyle.TextFormat != nullptr) ? _XAxisTextStyle.TextFormat->GetFontSize() : 0.f;
            const FLOAT YFontSize = (_YAxisTextStyle.TextFormat != nullptr) ? _YAxisTextStyle.TextFormat->GetFontSize() : 0.f;

            for (const auto & Mark : Marks)
            {
                if (!Mark.HasLabel)
                    continue;

                const FLOAT x = (2.f * Mark.Position) - 1.f;
                const FLOAT y = 1.f - (2.f * Mark.Position);

                // The X and Y labels are mirror images of each other (across the diagonal through the origin): same gap to the edge, same gap to the grid line.
                if (_GraphOptions->HasXAxis())
                    DrawLabel(Mark.PositiveText, _XAxisTextStyle, { x - (XFontSize * 4.f), 1.f - (XFontSize * 1.5f), x - .01f, 1.f - .01f }, DWRITE_TEXT_ALIGNMENT_TRAILING, DWRITE_PARAGRAPH_ALIGNMENT_FAR);

                DrawLabel(Mark.PositiveText, _YAxisTextStyle, { -1.f + .01f, y + .01f, -1.f + (YFontSize * 4.f), y + (YFontSize * 1.5f) }, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
            }
        }
        _DeviceContext->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);

        _DeviceContext->SetTransform(D2D1::Matrix3x2F::Identity());

        hr = _DeviceContext->EndDraw();
    }

    if (SUCCEEDED(hr))
        hr = _StaticContent->Close();

    return hr;
}

/// <summary>
/// Creates the path geometry for the signal.
/// </summary>
HRESULT oscilloscope_xy_t::CreateSignalGeometry(const audio_chunk & chunk, ComPtr<ID2D1TransformedGeometry> & transformedGeometry, std::vector<signal_segment_t> & segments) noexcept
{
    size_t FrameCount = chunk.get_sample_count();                                               // get_sample_count() actually returns the number of frames.
    const size_t SourceFrameCount = FrameCount;
    const FLOAT SampleInterval = (SourceFrameCount > 0) ? (FLOAT) (chunk.get_duration() / (double) SourceFrameCount) : 0.f;
    const bool UseVelocityDimming = _State._HasVelocityBrightness;

    segments.clear();

    const uint32_t ChannelCount         = chunk.get_channel_count();
    const uint32_t AvailableChannelMask = chunk.get_channel_config();                           // Mask containing the channels in the audio chunk.
    const uint32_t ActiveChannelMask    = _GraphOptions->_ActiveChannelMask;                    // Mask containing the channels selected by the user.
    const uint32_t PairedChannelMask    = audio_processor_t::ChannelPairs[(size_t) _GraphOptions->_ChannelPair];

    const uint32_t ChannelMask = AvailableChannelMask & ActiveChannelMask & PairedChannelMask;

    if ((ChannelCount < 2) || (ChannelMask == 0))
        return S_FALSE;

    const audio_sample * Frames = chunk.get_data();

    if (_State._ZeroCrossingTrigger && (FrameCount >= 4))
    {
        FrameCount /= 2;

        const size_t CrossIndex = FindZeroCrossing(Frames, FrameCount, ChannelCount);

        Frames += CrossIndex * ChannelCount;
    }

    if (FrameCount < 2)
        return S_FALSE;

    // Keep the channel indices correct even when the chunk omits lower-numbered channels.
    const uint32_t Channel1Bit = 1u << std::countr_zero(ChannelMask);
    const uint32_t Channel2Bit = 1u << (31 - std::countl_zero(ChannelMask));

    size_t Channel1 = (size_t) std::popcount(AvailableChannelMask & (Channel1Bit - 1u));
    size_t Channel2 = (size_t) std::popcount(AvailableChannelMask & (Channel2Bit - 1u));

    if (_GraphOptions->_SwapChannels)
        std::swap(Channel1, Channel2);

    // Create the signal geometry.
    {
        HRESULT hr = S_OK;
        ComPtr<ID2D1PathGeometry> Geometry;
        ComPtr<ID2D1GeometrySink> Sink;

        if (!UseVelocityDimming)
        {
            hr = Direct2DFactory::Get()->CreatePathGeometry(Geometry.GetAddressOf());
            if (FAILED(hr))
                return hr;

            hr = Geometry->Open(Sink.GetAddressOf());
            if (FAILED(hr))
                return hr;
        }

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

        // Scales samples according to the configured amplitude axis.
        const auto ScaleSample = [this, &Scaler](const double sample) noexcept -> FLOAT
        {
            const double Value = Scaler(sample);

            if (std::isnan(Value)) // Happens when the lowest and highest amplitude are equal.
                return 0.f;

            return (FLOAT) std::clamp(Value, _GraphOptions->HasYAxis() ? 0. : -1., 1.);
        };

        // A rotated square does not fit in the viewport. Keep the signal inside the inscribed circle in that case.
        const bool LimitRadius = (std::fmod(_State._Rotation, 90.f) != 0.f);

        const auto GetPoint = [&](const size_t i) noexcept -> D2D1_POINT_2F
        {
            FLOAT x = ScaleSample((double) Frames[Channel1 + i] * _State._XInputGain);
            FLOAT y = ScaleSample((double) Frames[Channel2 + i] * _State._YInputGain);

            // Move the origin to the bottom left corner so loud samples end up in the top right.
            if (_GraphOptions->HasYAxis())
            {
                x = (2.f * x) - 1.f;
                y = 1.f - (2.f * y);
            }

            if (LimitRadius)
            {
                const FLOAT Radius = std::hypot(x, y);

                if (Radius > 1.f)
                {
                    x /= Radius;
                    y /= Radius;
                }
            }

            return D2D1::Point2F(x, y);
        };

        const auto Rotate = D2D1::Matrix3x2F::Rotation(_State._Rotation, D2D1::Point2F(0.f, 0.f));
        const auto TraceTransform = Rotate * _ScaleTransform * _TranslateTransform;

        D2D1_POINT_2F PreviousPoint = GetPoint(0);

        if (!UseVelocityDimming)
            Sink->BeginFigure(PreviousPoint, D2D1_FIGURE_BEGIN_HOLLOW);

        for (size_t i = ChannelCount; i < FrameCount; i += ChannelCount)
        {
            const D2D1_POINT_2F CurrentPoint = GetPoint(i);

            if (UseVelocityDimming)
            {
                // [-1, 1] spans the full display diameter, so divide by two for a fraction of screen size.
                const FLOAT DX = (CurrentPoint.x - PreviousPoint.x) * .5f;
                const FLOAT DY = (CurrentPoint.y - PreviousPoint.y) * .5f;
                const FLOAT Distance = std::sqrtf((DX * DX) + (DY * DY));

                segments.push_back({
                    TraceTransform.TransformPoint(PreviousPoint),
                    TraceTransform.TransformPoint(CurrentPoint),
                    GetVelocityOpacity(Distance, SampleInterval)
                });
            }
            else
                Sink->AddLine(CurrentPoint);

            PreviousPoint = CurrentPoint;
        }

        if (!UseVelocityDimming)
        {
            Sink->EndFigure(D2D1_FIGURE_END_OPEN);
            hr = Sink->Close();
        }

        if (SUCCEEDED(hr) && !UseVelocityDimming)
            hr = Direct2DFactory::Get()->CreateTransformedGeometry(Geometry.Get(), TraceTransform, transformedGeometry.GetAddressOf());

        return hr;
    }
}

}
