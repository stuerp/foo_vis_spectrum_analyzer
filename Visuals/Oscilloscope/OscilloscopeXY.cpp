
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

    // Create the signal.
    if (!_State._IsPaused || (_State._IsPaused && _State._VisualizeDuringPause))
    {
        hr = CreateSignalGeometry(_Processor->_Chunk, TransformedGeometry);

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
            if (TransformedGeometry)
            {
                FLOAT OldOpacity = _SignalLineStyle.Brush->GetOpacity();

                _SignalLineStyle.Brush->SetOpacity(OldOpacity * .25f);

                _DeviceContext->DrawGeometry(TransformedGeometry.Get(), _SignalLineStyle.Brush.Get(), _SignalLineStyle._Thickness * 3.f, _SignalStrokeStyle.Get());

                _SignalLineStyle.Brush->SetOpacity(OldOpacity);
            }
        }

        // Draw the new content.
        if (TransformedGeometry)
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
            bool HasXLabel;
            bool HasYLabel;
        };

        std::vector<mark_t> Marks;

        if (!_GraphOptions->HasYAxis())
        {
            for (FLOAT p = .2f; p < 1.01f; p += .2f)
            {
                mark_t Mark = { .Position = p, .HasXLabel = true, .HasYLabel = true };

                ::StringCchPrintfW(Mark.NegativeText, _countof(Mark.NegativeText), L"%-.1f", -p);
                ::StringCchPrintfW(Mark.PositiveText, _countof(Mark.PositiveText), L"%+.1f",  p);

                Marks.push_back(Mark);
            }
        }
        else
        {
            // The text format is prescaled so the font size is in the same units as the grid.
            const FLOAT FontSize = (_YAxisTextStyle.TextFormat != nullptr) ? _YAxisTextStyle.TextFormat->GetFontSize() : 0.f;

            FLOAT PrevXLabel = 2.f;
            FLOAT PrevYLabel = 2.f;

            const double Step = std::max(std::abs(_GraphOptions->_AmplitudeStep), 1.);
            const int StepCount = (int) ((_GraphOptions->_AmplitudeHi - _GraphOptions->_AmplitudeLo) / Step);

            // Work from the outside in so that crowded labels are dropped near the center.
            for (int i = StepCount; i >= 0; --i)
            {
                const double Amplitude = _GraphOptions->_AmplitudeLo + (i * Step);
                const FLOAT p = (FLOAT) _GraphOptions->ScaleAmplitude(ToMagnitude(Amplitude));

                if (!((p > .001f) && (p < 1.001f)))
                    continue;

                mark_t Mark = { .Position = p };

                ::StringCchPrintfW(Mark.NegativeText, _countof(Mark.NegativeText), L"%+d", (int) Amplitude);
                ::StringCchPrintfW(Mark.PositiveText, _countof(Mark.PositiveText), L"%+d", (int) Amplitude);

                Mark.HasXLabel = (PrevXLabel - p >= FontSize * 2.5f) && (p >= FontSize * 2.5f);
                Mark.HasYLabel = (PrevYLabel - p >= FontSize * 1.3f) && (p >= FontSize * 1.3f);

                if (Mark.HasXLabel)
                    PrevXLabel = p;

                if (Mark.HasYLabel)
                    PrevYLabel = p;

                Marks.push_back(Mark);
            }
        }

        _DeviceContext->SetTarget(_StaticContent.Get());

        _DeviceContext->BeginDraw();

        _DeviceContext->SetTransform(_ScaleTransform);
        _DeviceContext->SetAntialiasMode(D2D1_ANTIALIAS_MODE_ALIASED); // Prevent line blurring

        // Draw the X-axis, Y-axis and the center label.
        {
            D2D1_RECT_F TextRect = { -1.f, 0.01f, 1.f, 1.f };

            // The center only represents 0.0 when the amplitude axis is not scaled.
            if (_GraphOptions->HasXAxis() && !_GraphOptions->HasYAxis())
            {
                _XAxisTextStyle.SetHorizontalAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
                _XAxisTextStyle.SetVerticalAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);

                _DeviceContext->DrawText(L"0.0", 3, _XAxisTextStyle.TextFormat.Get(), TextRect, _XAxisTextStyle.Brush.Get(), D2D1_DRAW_TEXT_OPTIONS_CLIP);
            }

            if (_GraphOptions->HasXAxis())
                _DeviceContext->DrawLine(D2D1::Point2F(-1.f,  0.f), D2D1::Point2F(1.f, 0.f), _XAxisLineStyle.Brush.Get(), 1.f, _StaticStrokeStyle.Get());

            if (_GraphOptions->HasYAxis())
                _DeviceContext->DrawLine(D2D1::Point2F( 0.f, -1.f), D2D1::Point2F(0.f, 1.f), _YAxisLineStyle.Brush.Get(), 1.f, _StaticStrokeStyle.Get());
        }

        _XAxisTextStyle.SetVerticalAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);

        for (const auto & Mark : Marks)
        {
            const FLOAT x = Mark.Position;

            // Draw the vertical grid line.
            if (_VerticalGridLineStyle.IsEnabled())
            {
                _DeviceContext->DrawLine(D2D1::Point2F( x, -1.f), D2D1::Point2F( x, 1.f), _VerticalGridLineStyle.Brush.Get(), 1.f, _StaticStrokeStyle.Get());
                _DeviceContext->DrawLine(D2D1::Point2F(-x, -1.f), D2D1::Point2F(-x, 1.f), _VerticalGridLineStyle.Brush.Get(), 1.f, _StaticStrokeStyle.Get());
            }

            if (_GraphOptions->HasXAxis() && Mark.HasXLabel)
            {
                // Draw the negative X label.
                _XAxisTextStyle.SetHorizontalAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);

                D2D1_RECT_F TextRect = { -x + 0.01f, 0.01f, 0.f, 1.f };

                _DeviceContext->DrawText(Mark.NegativeText, (UINT32) ::wcslen(Mark.NegativeText), _XAxisTextStyle.TextFormat.Get(), TextRect, _XAxisTextStyle.Brush.Get(), D2D1_DRAW_TEXT_OPTIONS_CLIP);

                // Draw the positive X label.
                _XAxisTextStyle.SetHorizontalAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);

                TextRect = { 0.f, 0.01f, x - 0.01f, 1.f };

                _DeviceContext->DrawText(Mark.PositiveText, (UINT32) ::wcslen(Mark.PositiveText), _XAxisTextStyle.TextFormat.Get(), TextRect, _XAxisTextStyle.Brush.Get(), D2D1_DRAW_TEXT_OPTIONS_CLIP);
            }
        }

        if (!_GraphOptions->HasXAxis())
            _DeviceContext->DrawLine(D2D1::Point2F(0.f, -1.f), D2D1::Point2F(0.f, 1.f), _VerticalGridLineStyle.Brush.Get(), 1.f, _StaticStrokeStyle.Get());

        _YAxisTextStyle.SetHorizontalAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);

        for (const auto & Mark : Marks)
        {
            const FLOAT y = Mark.Position;

            // Draw the horizontal grid line.
            if (_HorizontalGridLineStyle.IsEnabled())
            {
                _DeviceContext->DrawLine(D2D1::Point2F(-1.f,  y), D2D1::Point2F(1.f,  y), _HorizontalGridLineStyle.Brush.Get(), 1.f, _StaticStrokeStyle.Get());
                _DeviceContext->DrawLine(D2D1::Point2F(-1.f, -y), D2D1::Point2F(1.f, -y), _HorizontalGridLineStyle.Brush.Get(), 1.f, _StaticStrokeStyle.Get());
            }

            if (_GraphOptions->HasYAxis() && Mark.HasYLabel)
            {
                // Draw the negative y label.
                _YAxisTextStyle.SetVerticalAlignment(DWRITE_PARAGRAPH_ALIGNMENT_FAR);

                D2D1_RECT_F TextRect = { 0.01f, y - 0.01f, 1.f, -1.f };

                _DeviceContext->DrawText(Mark.NegativeText, (UINT32) ::wcslen(Mark.NegativeText), _YAxisTextStyle.TextFormat.Get(), TextRect, _YAxisTextStyle.Brush.Get(), D2D1_DRAW_TEXT_OPTIONS_CLIP);

                // Draw the positive y label.
                _YAxisTextStyle.SetVerticalAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);

                TextRect = { 0.01f, -y + 0.01f, 1.f, 0.f };

                _DeviceContext->DrawText(Mark.PositiveText, (UINT32) ::wcslen(Mark.PositiveText), _YAxisTextStyle.TextFormat.Get(), TextRect, _YAxisTextStyle.Brush.Get(), D2D1_DRAW_TEXT_OPTIONS_CLIP);
            }
        }

        if (!_GraphOptions->HasYAxis())
            _DeviceContext->DrawLine(D2D1::Point2F(-1.f, 0.f), D2D1::Point2F(1.f, 0.f), _HorizontalGridLineStyle.Brush.Get(), 1.f, _StaticStrokeStyle.Get());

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
HRESULT oscilloscope_xy_t::CreateSignalGeometry(const audio_chunk & chunk, ComPtr<ID2D1TransformedGeometry> & transformedGeometry) noexcept
{
    size_t FrameCount = chunk.get_sample_count();                                               // get_sample_count() actually returns the number of frames.

    const uint32_t ChannelCount         = chunk.get_channel_count();
    const uint32_t AvailableChannelMask = chunk.get_channel_config();                           // Mask containing the channels in the audio chunk.
    const uint32_t ActiveChannelMask    = _GraphOptions->_ActiveChannelMask;                                // Mask containing the channels selected by the user.
    const uint32_t PairedChannelMask    = audio_processor_t::ChannelPairs[(size_t) _GraphOptions->_ChannelPair];   // Mask containing the channels selected by the user as a channel pair.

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

    size_t Channel1 = (size_t) std::countr_zero(ChannelMask);         // Index of the channel 1 sample in the audio chunk.
    size_t Channel2 = (size_t) (31 - std::countl_zero(ChannelMask));  // Index of the channel 2 sample in the audio chunk.

    if (_GraphOptions->_SwapChannels)
        std::swap(Channel1, Channel2);

    // Create the signal geometry.
    {
        ComPtr<ID2D1PathGeometry> Geometry;

        HRESULT hr = Direct2DFactory::Get()->CreatePathGeometry(Geometry.GetAddressOf());

        if (SUCCEEDED(hr))
        {
            ComPtr<ID2D1GeometrySink> Sink;

            hr = Geometry->Open(Sink.GetAddressOf());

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

            // Scales a sample to [-1, 1], keeping its sign.
            const auto ScaleSample = [this, &Scaler](const double sample) noexcept -> FLOAT
            {
                double Value = Scaler(sample);

                if (std::isnan(Value)) // Happens when the lowest and highest amplitude are equal.
                    return 0.f;

                // The decibel and linear scalers return a magnitude.
                if (_GraphOptions->HasYAxis())
                    Value = std::copysign(std::clamp(Value, 0., 1.), sample);

                return (FLOAT) std::clamp(Value, -1., 1.);
            };

            // A rotated square does not fit in the viewport. Keep the signal inside the inscribed circle in that case.
            const bool LimitRadius = (std::fmod(_State._Rotation, 90.f) != 0.f);

            const auto GetPoint = [&](const size_t i) noexcept -> D2D1_POINT_2F
            {
                FLOAT x = ScaleSample((double) Frames[Channel1 + i] * _State._XInputGain);
                FLOAT y = ScaleSample((double) Frames[Channel2 + i] * _State._YInputGain);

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

            Sink->BeginFigure(GetPoint(0), D2D1_FIGURE_BEGIN_HOLLOW);

            for (size_t i = ChannelCount; i < FrameCount; i += ChannelCount)
                Sink->AddLine(GetPoint(i));

            Sink->EndFigure(D2D1_FIGURE_END_OPEN);

            hr = Sink->Close();
        }

        if (SUCCEEDED(hr))
        {
            const auto Rotate = D2D1::Matrix3x2F::Rotation(_State._Rotation, D2D1::Point2F(0.f, 0.f));

            hr = Direct2DFactory::Get()->CreateTransformedGeometry(Geometry.Get(), Rotate * _ScaleTransform * _TranslateTransform, transformedGeometry.GetAddressOf());
        }

        return hr;
    }
}

}
