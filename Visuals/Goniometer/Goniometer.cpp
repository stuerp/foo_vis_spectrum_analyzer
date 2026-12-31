
/** $VER: Goniometer.cpp (2026.12.26) P. Stuer - Implements a goniometer. **/

#include <pch.h>

#include "Goniometer.h"

#include "Direct2D.h"

#pragma hdrstop

namespace Goniometer
{

/// <summary>
/// Destroys this instance.
/// </summary>
goniometer_t::~goniometer_t() noexcept
{
    Reset();
}

/// <summary>
/// Initializes this instance.
/// </summary>
void goniometer_t::Configure(graph_options_t * options, audio_processor_t * processor, bool isFirst, bool isLast) noexcept
{
    _GraphOptions = options;
    _Processor    = (processor_t *) processor;
    _IsFirst      = isFirst;
    _IsLast       = isLast;

    _SpriteDestinations.resize(0);
    _SpriteSources     .resize(0);
    _SpriteColors      .resize(0);
    _SpriteTransforms  .resize(0);

    CreateDeviceIndependentResources();
}

/// <summary>
/// Moves this instance on the canvas.
/// </summary>
void goniometer_t::Move(const D2D1_RECT_F & rect) noexcept
{
    InitializeMetrics(rect);

    _TranslationMatrix = D2D1::Matrix3x2F::Translation(_Rect.left + _CenterX, _Rect.top + _CenterY);
}

/// <summary>
/// Renders this instance.
/// </summary>
void goniometer_t::Render(ID2D1DeviceContext * deviceContext) noexcept
{
    HRESULT hr = CreateDeviceSpecificResources(deviceContext);

    if (FAILED(hr))
        return;

    // Create the sprite batch from the audio points.
    if (_Processor->PointCount != 0)
    {
        hr = CreateSprites();

        if (FAILED(hr))
            return;
    }
    else
        _SpriteBatch->Clear();

    // Render only the sprites into a separate command list for the glow to prevent blurring the accumulated phosphor history again.
    ComPtr<ID2D1CommandList> Glow;

    if (_State._HasPhosphorDecay && (_State._BlurSigma > 0.f) && (_SpriteBatch->GetSpriteCount() != 0))
    {
        hr = _DeviceContext->CreateCommandList(Glow.GetAddressOf());

        if (FAILED(hr))
            return;

        _DeviceContext->SetTarget(Glow.Get());

        _DeviceContext->BeginDraw();

        _DeviceContext->Clear(); // Transparent
        _DeviceContext->SetAntialiasMode(D2D1_ANTIALIAS_MODE_ALIASED);
        _DeviceContext->DrawSpriteBatch(_SpriteBatch.Get(), _Sprite.Get(), D2D1_BITMAP_INTERPOLATION_MODE_LINEAR, D2D1_SPRITE_OPTIONS_NONE);

        hr = _DeviceContext->EndDraw();

        _DeviceContext->SetTarget(nullptr);

        if (FAILED(hr))
            return;

        hr = Glow->Close();

        if (FAILED(hr))
            return;
    }

    // Ping-pong the target bitmap.
    const size_t BitmapIndex = 1 - _PrevBitmapIndex;

    // Draw the next back buffer frame.
    {
        _DeviceContext->SetTarget(_Bitmaps[BitmapIndex].Get());

        _DeviceContext->BeginDraw();

        _DeviceContext->SetAntialiasMode(D2D1_ANTIALIAS_MODE_ALIASED);

        _DeviceContext->Clear(); // Transparent

        // Draw a faded version of the previous bitmap without blurring the history.
        if (_State._HasPhosphorDecay)
        {
            {
                const FLOAT Opacity = (_State._Afterglow != 0.f) ? std::expf(-(1000.f / (FLOAT) _State._TargetRefreshRate) / _State._Afterglow) : 0.f;

                _OpacityEffect->SetValue(D2D1_OPACITY_PROP_OPACITY, Opacity);

                _BlurEffect->SetValue(D2D1_GAUSSIANBLUR_PROP_STANDARD_DEVIATION, _State._BlurSigma);
            }

            _OpacityEffect->SetInput(0, _Bitmaps[_PrevBitmapIndex].Get());

            _DeviceContext->DrawImage(_OpacityEffect.Get());

            // Refresh the glow without accumulating alpha at overlapping pixels.
            _DeviceContext->SetPrimitiveBlend(D2D1_PRIMITIVE_BLEND_MAX);

            if (Glow)
            {
                _BlurEffect->SetInput(0, Glow.Get());
                _DeviceContext->DrawImage(_BlurEffect.Get());
            }

            _DeviceContext->SetPrimitiveBlend(D2D1_PRIMITIVE_BLEND_SOURCE_OVER);
        }

        hr = _DeviceContext->EndDraw();

        _DeviceContext->SetTarget(nullptr);

        // Do not retain target references.
        _OpacityEffect->SetInput(0, nullptr);
        _BlurEffect->SetInput(0, nullptr);

        if (FAILED(hr))
            return;
    }

    {
        // Draw the static content to the front buffer.
        deviceContext->SetTransform(_TranslationMatrix);

        deviceContext->DrawImage(_StaticContent.Get());

        deviceContext->SetTransform(D2D1::Matrix3x2F::Identity());

        // Draw the accumulated glow to the front buffer.
        deviceContext->DrawBitmap(_Bitmaps[BitmapIndex].Get(), _DestinationRectangle, 1.f, D2D1_INTERPOLATION_MODE_LINEAR);

        // Draw the sprites without adding them to the phosphor history.
        if (_SpriteBatch->GetSpriteCount() != 0)
        {
            ComPtr<ID2D1DeviceContext3> FrontContext;

            hr = deviceContext->QueryInterface(IID_PPV_ARGS(FrontContext.GetAddressOf()));

            if (FAILED(hr))
                return;

            const auto Translate = D2D1::Matrix3x2F::Translation(_DestinationRectangle.left, _DestinationRectangle.top);

            FrontContext->SetTransform(Translate);

            FrontContext->SetAntialiasMode(D2D1_ANTIALIAS_MODE_ALIASED);
            FrontContext->DrawSpriteBatch(_SpriteBatch.Get(), _Sprite.Get(), D2D1_BITMAP_INTERPOLATION_MODE_LINEAR, D2D1_SPRITE_OPTIONS_NONE);

            FrontContext->SetTransform(D2D1::Matrix3x2F::Identity());
        }
    }

    _PrevBitmapIndex = BitmapIndex;
}

/// <summary>
/// Resets this instance.
/// </summary>
void goniometer_t::Reset() noexcept
{
    DeleteDeviceSpecificResources();
    DeleteDeviceIndependentResources();
}

/// <summary>
/// Creates resources which are not bound to any D3D device. Their lifetime effectively extends for the duration of the app.
/// </summary>
HRESULT goniometer_t::CreateDeviceIndependentResources() noexcept
{
    HRESULT hr = S_OK;

    // Create a brush stroke style for the static content that remains fixed during the scaling transformation.
    if (_StaticStrokeStyle == nullptr)
    {
        D2D1_STROKE_STYLE_PROPERTIES1 StrokeStyleProperties = D2D1::StrokeStyleProperties1();

        StrokeStyleProperties.transformType = D2D1_STROKE_TRANSFORM_TYPE_FIXED; // Prevent stroke scaling

        hr = Direct2DFactory::Get()->CreateStrokeStyle(StrokeStyleProperties, nullptr, 0, _StaticStrokeStyle.GetAddressOf());

        if (FAILED(hr))
            return hr;
    }

    return hr;
}

/// <summary>
/// Releases the device independent resources.
/// </summary>
void goniometer_t::DeleteDeviceIndependentResources() noexcept
{
    DeleteColorDependentResources();
    DeleteSizeDependentResources();

    _StaticStrokeStyle.Reset();
}

/// <summary>
/// Creates resources which are bound to a particular D3D device.
/// </summary>
HRESULT goniometer_t::CreateDeviceSpecificResources(ID2D1DeviceContext * deviceContext) noexcept
{
    HRESULT hr = S_OK;

#if defined(_DEBUG)
    if (_DebugBrush == nullptr)
        (void) deviceContext->CreateSolidColorBrush(D2D1::ColorF(D2D1::ColorF::Red), _DebugBrush.GetAddressOf());
#endif

    if (_DeviceContext == nullptr)
    {
        ComPtr<ID2D1Device> D2DDevice;

        deviceContext->GetDevice(D2DDevice.GetAddressOf());

        ComPtr<ID2D1DeviceContext> DeviceContext;

        hr = D2DDevice->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_ENABLE_MULTITHREADED_OPTIMIZATIONS, DeviceContext.GetAddressOf());

        if (FAILED(hr))
            return hr;

        hr = DeviceContext.As(&_DeviceContext);

        if (FAILED(hr))
            return hr;
    }

    if (_OpacityEffect == nullptr)
    {
        hr = _DeviceContext->CreateEffect(CLSID_D2D1Opacity, _OpacityEffect.GetAddressOf());

        if (FAILED(hr))
            return hr;
    }

    if (_BlurEffect == nullptr)
    {
        hr = _DeviceContext->CreateEffect(CLSID_D2D1GaussianBlur, _BlurEffect.GetAddressOf());

        if (FAILED(hr))
            return hr;

        _BlurEffect->SetValue(D2D1_GAUSSIANBLUR_PROP_OPTIMIZATION, D2D1_GAUSSIANBLUR_OPTIMIZATION_BALANCED);
        _BlurEffect->SetValue(D2D1_GAUSSIANBLUR_PROP_BORDER_MODE, D2D1_BORDER_MODE_HARD);
    }

    if (_Sprite == nullptr)
    {
        hr = CreatePointSprite(_Sprite);

        if (FAILED(hr))
            return hr;
    }

    if (_SpriteBatch == nullptr)
    {
        hr = _DeviceContext->CreateSpriteBatch(_SpriteBatch.GetAddressOf());

        if (FAILED(hr))
            return hr;
    }

    if (_State.ColorsHaveChanged || _State.SizeHasChanged)
    {
        DeleteColorDependentResources();

        Initialize();

        hr = CreateColorDependentResources(deviceContext);

        if (FAILED(hr))
            return hr;

        if (_State.SizeHasChanged || _State.ColorsHaveChanged)
        {
            DeleteSizeDependentResources();

            hr = CreateSizeDependentResources(deviceContext);

            if (FAILED(hr))
                return hr;
        }
    }

    return hr;
}

/// <summary>
/// Releases the device specific resources.
/// </summary>
void goniometer_t::DeleteDeviceSpecificResources() noexcept
{
    if (_DeviceContext)
        _DeviceContext->SetTarget(nullptr);

    if (_OpacityEffect)
        _OpacityEffect->SetInput(0, nullptr);

    if (_BlurEffect)
        _BlurEffect->SetInput(0, nullptr);

    _SpriteBatch.Reset();
    _Sprite.Reset();

    _BlurEffect.Reset();
    _OpacityEffect.Reset();
    
    _DeviceContext.Reset();

#if defined(_DEBUG)
    _DebugBrush.Reset();
#endif
}

/// <summary>
/// Creates the resources that depend on the size of the front buffer of the device context.
/// </summary>
HRESULT goniometer_t::CreateSizeDependentResources(ID2D1DeviceContext * deviceContext) noexcept
{
    if ((_Size.width <= 0.f) || _Size.height <= 0.f)
        return E_INVALIDARG;

    HRESULT hr = S_OK;

    auto & StyleManager = _GraphOptions->_UseLocalStyles ? _GraphOptions->_StyleManager : _State._StyleManager;

    if (_SignalStyle.Brush == nullptr)
    {
        _SignalStyle = *StyleManager.GetStyle(VisualElement::Signal);

        _SignalStyle.SetColor(&_State);

        hr = _SignalStyle.CreateDeviceSpecificResources(deviceContext, _Size, L"", _HalfSide);

        if (FAILED(hr))
            return hr;

        if (_Processor->GetColorMode() == goniometer::ColorMode::Mono)
        {
            if (_SignalStyle._ColorSource == ColorSource::Gradient)
            {
                D2D1_COLOR_F cm = { };

                // Find the first color that is in the middle of the gradient.
                for (auto & gs : _SignalStyle.CurrentGradientStops)
                {
                    cm = gs.color;

                    if (msc::InRange(gs.position, 1.f / 3.f, 2.f / 3.f))
                        break;
                }

                _Processor->SetMonoColor(cm);
            }
            else
            {
                _Processor->SetMonoColor(_SignalStyle.CurrentColor);
            }
        }
        else
        if (_Processor->GetColorMode() == goniometer::ColorMode::Triband)
        {
            if ((_SignalStyle._ColorSource == ColorSource::Gradient) && !_SignalStyle.CurrentGradientStops.empty())
            {
                auto cl = _SignalStyle.CurrentGradientStops.front().color;
                auto ch = _SignalStyle.CurrentGradientStops.back().color;

                D2D1_COLOR_F cm = { };

                // Find the first color that is in the middle of the gradient.
                for (auto & gs : _SignalStyle.CurrentGradientStops)
                {
                    cm = gs.color;

                    if (msc::InRange(gs.position, 1.f / 3.f, 2.f / 3.f))
                        break;
                }

                _Processor->SetTriBandColors(cl, cm, ch);
            }
            else
            {
                _Processor->SetTriBandColors(_SignalStyle.CurrentColor, _SignalStyle.CurrentColor, _SignalStyle.CurrentColor);
            }
        }
    }

    if (_StaticLinesStyle.Brush == nullptr)
    {
        _StaticLinesStyle = *StyleManager.GetStyle(VisualElement::StaticLines);

        _StaticLinesStyle.SetColor(&_State);

        // The font style is created prescaled to counter the Scale transform in the command list.
        hr = _StaticLinesStyle.CreateDeviceSpecificResources(deviceContext, _Size, L"", 1.f);

        if (FAILED(hr))
            return hr;
    }

    if (_StaticTextStyle.Brush == nullptr)
    {
        _StaticTextStyle = *StyleManager.GetStyle(VisualElement::StaticText);

        _StaticTextStyle.SetColor(&_State);

        // Create a temporary non-scaled version of the font.
        {
            (void) _StaticTextStyle.CreateDeviceSpecificResources(deviceContext, _Size, L"L", 1.f);

            _Radius = .98f - (_StaticTextStyle.Height / _HalfSide);

            _StaticTextStyle.DeleteDeviceSpecificResources();
        }

        // The font style is created prescaled to counter the Scale transform in the command list.
        hr = _StaticTextStyle.CreateDeviceSpecificResources(deviceContext, _Size, L"L", _HalfSide);

        if (FAILED(hr))
            return hr;
    }

    if ((_Bitmaps[0] == nullptr) || (_Bitmaps[1] == nullptr))
    {
        const D2D1_BITMAP_PROPERTIES1 BitmapProperties = D2D1::BitmapProperties1
        (
            D2D1_BITMAP_OPTIONS_TARGET,
            D2D1::PixelFormat(DXGI_FORMAT_R16G16B16A16_FLOAT, D2D1_ALPHA_MODE_PREMULTIPLIED) // Preserve small alpha values during phosphor decay.
        );

        const FLOAT x = _Rect.left + (_Size.width  - _Side) / 2.f;
        const FLOAT y = _Rect.top  + (_Size.height - _Side) / 2.f;

        _DestinationRectangle = { x, y, x + _Side, y + _Side };

        if (_Bitmaps[0] == nullptr)
        {
            hr = deviceContext->CreateBitmap(D2D1::SizeU((UINT32) _Side, (UINT32) _Side), nullptr, 0, &BitmapProperties, _Bitmaps[0].GetAddressOf());

            if (FAILED(hr))
                return hr;
        }

        if (_Bitmaps[1] == nullptr)
        {
            hr = deviceContext->CreateBitmap(D2D1::SizeU((UINT32) _Side, (UINT32) _Side), nullptr, 0, &BitmapProperties, _Bitmaps[1].GetAddressOf());

            if (FAILED(hr))
                return hr;
        }

        _PrevBitmapIndex = 1; // Start rendering in bitmap 0.

        hr = ClearBitmaps();

        if (FAILED(hr))
            return hr;
    }

    if (_StaticContent == nullptr)
        hr = CreateStaticContent();

    return hr;
}

/// <summary>
/// Deletes the resources that depend on the size of the front buffer of the device context.
/// </summary>
void goniometer_t::DeleteSizeDependentResources() noexcept
{
    if (_DeviceContext)
        _DeviceContext->SetTarget(nullptr);

    if (_OpacityEffect)
        _OpacityEffect->SetInput(0, nullptr);

    if (_BlurEffect)
        _BlurEffect->SetInput(0, nullptr);

    _StaticContent.Reset();

    _Bitmaps[1].Reset();
    _Bitmaps[0].Reset();

    _StaticTextStyle.DeleteDeviceSpecificResources();
    _StaticLinesStyle.DeleteDeviceSpecificResources();

    _SignalStyle.DeleteDeviceSpecificResources();
}

/// <summary>
/// Creates the resources that depend on the color palette.
/// </summary>
HRESULT goniometer_t::CreateColorDependentResources(ID2D1DeviceContext * deviceContext) noexcept
{
    return S_OK;
}

/// <summary>
/// Deletes the resources that depend on the color palette.
/// </summary>
void goniometer_t::DeleteColorDependentResources() noexcept
{
}

/// <summary>
/// Clears the back buffers.
/// </summary>
HRESULT goniometer_t::ClearBitmaps() noexcept
{
    HRESULT hr = E_FAIL;

    _DeviceContext->BeginDraw();

    for (auto Bitmap : _Bitmaps)
    {
        if (Bitmap == nullptr)
            continue;

        _DeviceContext->SetTarget(Bitmap.Get());

        _DeviceContext->Clear(); // Transparent
    }

    _DeviceContext->SetTarget(nullptr);

    hr = _DeviceContext->EndDraw();

    return hr;
}

/// <summary>
/// Creates the sprites from the calculates points.
/// </summary>
HRESULT goniometer_t::CreateSprites() noexcept
{
    HRESULT hr = S_OK;

    if (_SpriteDestinations.size() != _Processor->PointCount)
    {
        _SpriteDestinations.resize(_Processor->PointCount);
        _SpriteSources     .resize(_Processor->PointCount);
        _SpriteColors      .resize(_Processor->PointCount);
        _SpriteTransforms  .resize(_Processor->PointCount);

        std::fill(_SpriteSources.begin(),    _SpriteSources.end(),    SpriteRectangle);
        std::fill(_SpriteTransforms.begin(), _SpriteTransforms.end(), D2D1::Matrix3x2F::Identity());
    }

    for (size_t i = 0; i < _Processor->PointCount; ++i)
    {
        const auto & Point = _Processor->Points[i];

        const FLOAT CenterX = _HalfSide + (Point.x * _HalfSide * _Radius);
        const FLOAT CenterY = _HalfSide + (Point.y * _HalfSide * _Radius);

        _SpriteDestinations[i] = D2D1::RectF(CenterX - SpriteRadius, CenterY - SpriteRadius, CenterX + SpriteRadius, CenterY + SpriteRadius);
        _SpriteColors      [i] = Point.Color;
    }

    const auto SpriteCount = _SpriteBatch->GetSpriteCount();

    if (SpriteCount != _Processor->PointCount)
    {
        _SpriteBatch->Clear();

        hr = _SpriteBatch->AddSprites
        (
            (UINT32) _SpriteDestinations.size(),
            _SpriteDestinations.data(),
            _SpriteSources.data(),
            _SpriteColors.data(),
            _SpriteTransforms.data(),
            sizeof(D2D1_RECT_F),
            sizeof(D2D1_RECT_U),
            sizeof(D2D1_COLOR_F),
            sizeof(D2D1_MATRIX_3X2_F)
        );
    }
    else
    {
        hr = _SpriteBatch->SetSprites
        (
            0u,
            SpriteCount,
            _SpriteDestinations.data(),
            _SpriteSources.data(),
            _SpriteColors.data(),
            _SpriteTransforms.data(),
            sizeof(D2D1_RECT_F),
            sizeof(D2D1_RECT_U),
            sizeof(D2D1_COLOR_F),
            sizeof(D2D1_MATRIX_3X2_F)
        );
    }

    return hr;
}

/// <summary>
/// Creates the point sprite.
/// </summary>
HRESULT goniometer_t::CreatePointSprite(ComPtr<ID2D1Bitmap1> & bitmap) noexcept
{
    if (_DeviceContext == nullptr)
        return E_INVALIDARG;

    bitmap.Reset();

    const D2D1_SIZE_U Size = { (UINT32) (SpriteRadius * 2.f), (UINT32) (SpriteRadius * 2.f) };

    const D2D1_BITMAP_PROPERTIES1 Properties = D2D1::BitmapProperties1
    (
        D2D1_BITMAP_OPTIONS_TARGET,
        D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED)
    );

    HRESULT hr = _DeviceContext->CreateBitmap(Size, nullptr, 0, &Properties, bitmap.GetAddressOf());

    if (FAILED(hr))
        return hr;

    _DeviceContext->SetTarget(bitmap.Get());

    _DeviceContext->BeginDraw();

    _DeviceContext->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);

    _DeviceContext->Clear(); // Transparent

    ComPtr<ID2D1SolidColorBrush> WhiteBrush;

    hr = _DeviceContext->CreateSolidColorBrush(D2D1::ColorF(D2D1::ColorF::White), WhiteBrush.GetAddressOf());

    if (SUCCEEDED(hr))
    {
        const auto Circle = D2D1::Ellipse(D2D1::Point2F(SpriteRadius, SpriteRadius), SpriteRadius, SpriteRadius);

        _DeviceContext->FillEllipse(Circle, WhiteBrush.Get());
    }

    hr = _DeviceContext->EndDraw();

    if (FAILED(hr))
        bitmap.Reset();

    return hr;
}

/// <summary>
/// Creates a command list to render static content.
/// This is created in a [-1, 1] axis setup and scaled up as necessary.
/// </summary>
HRESULT goniometer_t::CreateStaticContent() noexcept
{
    const auto ScaleTransform = D2D1::Matrix3x2F::Scale(D2D1::SizeF(_HalfSide, _HalfSide));

    // Create a command list that will store the grid pattern and the axes.
    HRESULT hr = _DeviceContext->CreateCommandList(_StaticContent.GetAddressOf());

    if (FAILED(hr))
        return hr;

    _DeviceContext->SetTarget(_StaticContent.Get());

    _DeviceContext->BeginDraw();

    _DeviceContext->SetTransform(ScaleTransform);

    _DeviceContext->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);

    FLOAT Sin, Cos;

    ::D2D1SinCos(std::numbers::pi_v<FLOAT> / 4.f, &Sin, &Cos);

    // Draw the L-axis.
    {
        _DeviceContext->DrawLine(D2D1::Point2F(-_Radius * Sin, -_Radius * Cos), D2D1::Point2F(_Radius * Sin, _Radius * Cos), _StaticLinesStyle.Brush.Get(), 1.f, _StaticStrokeStyle.Get());

        _StaticTextStyle.SetHorizontalAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);
        _StaticTextStyle.SetVerticalAlignment(DWRITE_PARAGRAPH_ALIGNMENT_FAR);

        const D2D1_RECT_F TextRect = {-Sin, -Cos, -_Radius * Sin, -_Radius * Cos };

        _DeviceContext->DrawText(L"L", 1u, _StaticTextStyle.TextFormat.Get(), TextRect, _StaticTextStyle.Brush.Get(), D2D1_DRAW_TEXT_OPTIONS_NONE);
    }

    // Draw the R-axis.
    {
        _DeviceContext->DrawLine(D2D1::Point2F(-_Radius * Sin, _Radius * Cos), D2D1::Point2F(_Radius * Sin, -_Radius * Cos), _StaticLinesStyle.Brush.Get(), 1.f, _StaticStrokeStyle.Get());

        _StaticTextStyle.SetHorizontalAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
        _StaticTextStyle.SetVerticalAlignment(DWRITE_PARAGRAPH_ALIGNMENT_FAR);

        const D2D1_RECT_F TextRect = { _Radius * Sin, -_Radius * Cos, Sin, -Cos };

        _DeviceContext->DrawText(L"R", 1u, _StaticTextStyle.TextFormat.Get(), TextRect, _StaticTextStyle.Brush.Get(), D2D1_DRAW_TEXT_OPTIONS_NONE);
    }

    // Draw the S-axis.
    {
        _DeviceContext->DrawLine(D2D1::Point2F(-_Radius, 0.f), D2D1::Point2F(_Radius, 0.f), _StaticLinesStyle.Brush.Get(), 1.f, _StaticStrokeStyle.Get());

        {
            _StaticTextStyle.SetHorizontalAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);
            _StaticTextStyle.SetVerticalAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

            const D2D1_RECT_F TextRect = { -_Radius, 0.f, -_Radius, 0.f };

            _DeviceContext->DrawText(L"+S", 2u, _StaticTextStyle.TextFormat.Get(), TextRect, _StaticTextStyle.Brush.Get(), D2D1_DRAW_TEXT_OPTIONS_NONE);
        }

        {
            _StaticTextStyle.SetHorizontalAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);

            const D2D1_RECT_F TextRect = { _Radius, 0.f, _Radius, 0.f };

            _DeviceContext->DrawText(L"-S", 2u, _StaticTextStyle.TextFormat.Get(), TextRect, _StaticTextStyle.Brush.Get(), D2D1_DRAW_TEXT_OPTIONS_NONE);
        }
    }

    // Draw the M-axis.
    {
        _DeviceContext->DrawLine(D2D1::Point2F(0.f, -_Radius), D2D1::Point2F(0, _Radius), _StaticLinesStyle.Brush.Get(), 1.f, _StaticStrokeStyle.Get());

        {
            _StaticTextStyle.SetHorizontalAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
            _StaticTextStyle.SetVerticalAlignment(DWRITE_PARAGRAPH_ALIGNMENT_FAR);

            const D2D1_RECT_F TextRect = { 0.f, -_Radius, 0.f, -_Radius };

            _DeviceContext->DrawText(L"+M", 2u, _StaticTextStyle.TextFormat.Get(), TextRect, _StaticTextStyle.Brush.Get(), D2D1_DRAW_TEXT_OPTIONS_NONE);
        }

        {
            _StaticTextStyle.SetVerticalAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);

            const D2D1_RECT_F TextRect = { 0.f, _Radius, 0.f, _Radius };

            _DeviceContext->DrawText(L"-M", 2u, _StaticTextStyle.TextFormat.Get(), TextRect, _StaticTextStyle.Brush.Get(), D2D1_DRAW_TEXT_OPTIONS_NONE);
        }
/*
        _XAxisTextStyle.SetHorizontalAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
        _XAxisTextStyle.SetVerticalAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);

        const D2D1_RECT_F TextRect = {-r, 0.f, r, 0.f };

        _DeviceContext->DrawText(L"L", 1u, _XAxisTextStyle._TextFormat.Get(), TextRect, _XAxisTextStyle._Brush.Get(), D2D1_DRAW_TEXT_OPTIONS_CLIP);
*/
    }

    // Draw the outer circle (0 dBFS).
    {
        auto Ellipse = D2D1::Ellipse(D2D1::Point2F(0.f, 0.f), _Radius, _Radius);

        _DeviceContext->DrawEllipse(Ellipse, _StaticLinesStyle.Brush.Get(), 1.f, _StaticStrokeStyle.Get());
    }

    // Draw the middle circle (-6 dBFS).
    {
        const auto r = _Radius * std::powf(10.f, -6.f / 20.f);

        auto Ellipse = D2D1::Ellipse(D2D1::Point2F(0.f, 0.f), r, r);

        _DeviceContext->DrawEllipse(Ellipse, _StaticLinesStyle.Brush.Get(), 1.f, _StaticStrokeStyle.Get());
    }

    // Draw the inner circle (-12 dBFS).
    {
        const auto r = _Radius * std::powf(10.f, -12.f / 20.f);

        auto Ellipse = D2D1::Ellipse(D2D1::Point2F(0.f, 0.f), r, r);


        _DeviceContext->DrawEllipse(Ellipse, _StaticLinesStyle.Brush.Get(), 1.f, _StaticStrokeStyle.Get());
    }

    _DeviceContext->SetTransform(D2D1::Matrix3x2F::Identity());

    hr = _DeviceContext->EndDraw();

    if (FAILED(hr))
        return hr;

    hr = _StaticContent->Close();

    return hr;
}

/// <summary>
/// Handles a configuration change.
/// </summary>
void goniometer_t::OnConfigurationChanged(ConfigurationChanges configurationChanges) noexcept
{
    if (!IsSet(configurationChanges, ConfigurationChanges::Goniometer))
        return;

    _Processor->SetColorMode(_State._GoniometerColorMode);
    _Processor->SetCrossoverMode(_State._CrossoverMode);
    _Processor->SetVisualGain(_State._LowVisualGain, _State._MidVisualGain, _State._HighVisualGain);

    // Recreate the signal style to refresh the Mono and Triband colors.
    _State.SizeHasChanged = true;
}

}
