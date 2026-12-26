
/** $VER: CommonPageLayout.h (2026.12.06) P. Stuer - Defines the layout of a configuration dialog page. **/

#pragma once

#include "ConfigurationDialogLayout.h"

// Groupbox: Common
#define X_B04   0
#define Y_B04   0

    // Label: Smoothing Method
    #define W_A17    66
    #define H_A17    H_LBL
    #define X_A17    X_B04 + 5
    #define Y_A17    Y_B04 + 11

    // Combobox: Smoothing Method
    #define W_A18    60
    #define H_A18    H_CBX
    #define X_A18    X_A17 + W_A17 + IX
    #define Y_A18    Y_A17

    // Label: Smoothing Factor
    #define W_A37    66
    #define H_A37    H_LBL
    #define X_A37    X_A17
    #define Y_A37    Y_A18 + H_A18 + IY

    // Textbox: Smoothing Factor
    #define W_A38    30
    #define H_A38    H_TBX
    #define X_A38    X_A37 + W_A37 + IX
    #define Y_A38    Y_A37

    // Checkbox: Tool tips
    #define W_A87    80
    #define H_A87    H_CHB
    #define X_A87    X_A17
    #define Y_A87    Y_A38 + H_A38 + IY

    // Checkbox: Suppress mirror image
    #define W_G19    W_A87
    #define H_G19    H_CHB
    #define X_G19    X_A87
    #define Y_G19    Y_A87 + H_A87 + IY

    // Checkbox: Visualize during pause
    #define W_A95    90
    #define H_A95    H_CHB
    #define X_A95    X_A87 + W_A87 + IX
    #define Y_A95    Y_A87

    // Checkbox: Alternate fullscreen mode
    #define W_A96    W_A95
    #define H_A96    H_CHB
    #define X_A96    X_A95
    #define Y_A96    Y_A95 + H_A95 + IY

    // Checkbox: Stop rendering when covered
    #define W_G50    104
    #define H_G50    H_CHB
    #define X_G50    X_A95 + W_A95 + IX
    #define Y_G50    Y_A95

    // Checkbox: Alternate fullscreen animation
    #define W_G51    W_G50
    #define H_G51    H_CHB
    #define X_G51    X_G50
    #define Y_G51    Y_G50 + H_G50 + IY

#define W_B04  294
#define H_B04   11 + H_A18 + IY + H_A38 + IY + H_A87 + IY + H_G19 + 7

// Groupbox: Artwork
#define X_B06   X_B04
#define Y_B06   Y_B04 + H_B04 + IY

    // Label: Artwork Type
    #define W_G40    66
    #define H_G40    H_LBL
    #define X_G40    X_B06 + 5
    #define Y_G40    Y_B06 + 11

    // Combobox: Artwork Type
    #define W_G41    86
    #define H_G41    H_CBX
    #define X_G41    X_G40 + W_G40 + IX
    #define Y_G41    Y_G40

    // Label: Artwork Colors
    #define W_G06    66
    #define H_G06    H_LBL
    #define X_G06    X_G40
    #define Y_G06    Y_G41 + H_G41 + IY

    // Textbox: Artwork Colors
    #define W_G07    30
    #define H_G07    H_TBX
    #define X_G07    X_G06 + W_G06 + IX
    #define Y_G07    Y_G06

    // Label: Lightness Threshold
    #define W_G08    66
    #define H_G08    H_LBL
    #define X_G08    X_G06
    #define Y_G08    Y_G07 + H_G07 + IY

    // Textbox: Lightness Threshold
    #define W_G09    30
    #define H_G09    H_TBX
    #define X_G09    X_G08 + W_G08 + IX
    #define Y_G09    Y_G08

    // Label: "%"
    #define W_G10    10
    #define H_G10    H_LBL
    #define X_G10    X_G09 + W_G09 + IX
    #define Y_G10    Y_G08

    // Label: Color Order
    #define W_G11    66
    #define H_G11    H_LBL
    #define X_G11    X_G08
    #define Y_G11    Y_G09 + H_G09 + IY

    // Combobox: Color Order
    #define W_G12    86
    #define H_G12    H_CBX
    #define X_G12    X_G11 + W_G11 + IX
    #define Y_G12    Y_G11

    // Checkbox: Show artwork on background
    #define W_G02    160
    #define H_G02    H_CHB
    #define X_G02    X_B06 + 5
    #define Y_G02    Y_G12 + H_G12 + IY

    /** Fit mode **/

    // Label
    #define W_G30    66
    #define H_G30    H_LBL
    #define X_G30    X_G02
    #define Y_G30    Y_G02 + H_G02 + IY

    // Combobox
    #define W_G31    86
    #define H_G31    H_CBX
    #define X_G31    X_G30 + W_G30 + IX
    #define Y_G31    Y_G30

    // Checkbox: Allow upscaling
    #define W_G32    70
    #define H_G32    H_CHB
    #define X_G32    X_G31
    #define Y_G32    Y_G31 + H_G31 + IY

    // Checkbox: Fit window
    #define W_G34    60
    #define H_G34    H_CHB
    #define X_G34    X_G32 + W_G32 + IX
    #define Y_G34    Y_G32

    // Label: Opacity
    #define W_G03    66
    #define H_G03    H_LBL
    #define X_G03    X_G30
    #define Y_G03    Y_G32 + H_G32 + IY

    // Textbox: Opacity Value
    #define W_G04    30
    #define H_G04    H_TBX
    #define X_G04    X_G03 + W_G03 + IX
    #define Y_G04    Y_G03

    // Label: Opacity Unit
    #define W_G05    10
    #define H_G05    H_LBL
    #define X_G05    X_G04 + W_G04 + IX
    #define Y_G05    Y_G03

    // Label: Blur Radius
    #define W_G20    38
    #define H_G20    H_LBL
    #define X_G20    X_G05 + W_G05 + IX
    #define Y_G20    Y_G03

    // Label: Blur Radius Value
    #define W_G21    34
    #define H_G21    H_LBL
    #define X_G21    X_G20 + W_G20 + IX
    #define Y_G21    Y_G20

    // Slider: Blur Radius
    #define W_G22    80
    #define H_G22    15
    #define X_G22    X_G21 + W_G21 + IX
    #define Y_G22    Y_G21 - 2

    // Label: Script
    #define W_G13    66
    #define H_G13    H_LBL
    #define X_G13    X_G03
    #define Y_G13    Y_G04 + H_G04 + IY

    // Textbox: Script
    #define X_G14    X_G13 + W_G13 + IX
    #define Y_G14    Y_G13
    #define W_G14    208
    #define H_G14    H_TBX

#define W_B06  W_B04
#define H_B06   11 + H_G41 + IY + H_G07 + IY + H_G09 + IY + H_G12 + IY + H_G02 + IY + H_G31 + IY + H_G32 + IY + H_G04 + IY + H_G14 + 7

// Groupbox: Component
#define X_K00   X_B06
#define Y_K00   Y_B06 + H_B06 + IY
#define W_K00   W_B06

    // Label: Log level
    #define X_K01    X_K00 +  5
    #define Y_K01    Y_K00 + 11
    #define W_K01    34
    #define H_K01    H_LBL

    // Combobox: Log level
    #define X_K02    X_K01 + W_K01 + IX
    #define Y_K02    Y_K01
    #define W_K02    48
    #define H_K02    H_CBX

    // Checkbox: Show window function
    #define W_K03    88
    #define H_K03    H_CHB
    #define X_K03    X_K02 + W_K02 + IX
    #define Y_K03    Y_K02

    // Checkbox: Show weighing function
    #define W_K04    88
    #define H_K04    H_CHB
    #define X_K04    X_K03 + W_K03 + IX
    #define Y_K04    Y_K03

#define H_K00   11 + H_K02 + 7
