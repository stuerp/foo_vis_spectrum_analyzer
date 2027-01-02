
/** $VER: VisualizationPageLayout.h (2027.01.01) P. Stuer - Defines the layout of a configuration dialog page. **/

#pragma once

#include "ConfigurationDialogLayout.h"

// Label
#define W_C01    18
#define H_C01    H_LBL
#define X_C01    0
#define Y_C01    0

// Combobox
#define W_C03    100
#define H_C03    H_CBX
#define X_C03    X_C01 + W_C01 + IX
#define Y_C03    Y_C01

/** Spectrum Bars / Spectrum Curve *******************************************/

#define X_A01    X_C01
#define Y_A01    Y_C03 + H_C03 + IY
#define W_A01    1000
#define H_A01    1000

#define X_A02    X_C01
#define Y_A02    Y_C03 + H_C03 + IY
#define W_A02    1000
#define H_A02    1000

    /** Bars **/

    // Groupbox
    #define X_B05   0
    #define Y_B05   0

        // Label
        #define W_M01    44
        #define H_M01    H_LBL
        #define X_M01    (X_B05 + 5)
        #define Y_M01    (Y_B05 + 11)

        // Textbox
        #define W_M03    30
        #define H_M03    H_TBX
        #define X_M03    (X_M01 + W_M01 + IX)
        #define Y_M03    Y_M01

    #define W_B05   116
    #define H_B05   (11 + H_M03 + 7)

    // Groupbox: Peak Indicators
    #define X_B01   0
    #define Y_B01   0

        #pragma region Peak Mode
        // Label
        #define W_D01    44
        #define H_D01    H_LBL
        #define X_D01    X_B01 + 5
        #define Y_D01    Y_B01 + 11

        // Combobox
        #define W_D03    58
        #define H_D03    H_CBX
        #define X_D03    X_D01 + W_D01 + IX
        #define Y_D03    Y_D01
        #pragma endregion

        #pragma region Hold time (ms)
        // Label
        #define W_D05    44
        #define H_D05    H_LBL
        #define X_D05    X_D01
        #define Y_D05    Y_D03 + H_D03 + IY

        // Textbox
        #define W_D07    30
        #define H_D07    H_TBX
        #define X_D07    X_D05 + W_D05 + IX
        #define Y_D07    Y_D05

        // Label: Unit
        #define W_D09    16
        #define H_D09    H_LBL
        #define X_D09    X_D07 + W_D07 + IX
        #define Y_D09    Y_D07
        #pragma endregion

        #pragma region Fall speed (dB/s)
        // Label
        #define W_D11    44
        #define H_D11    H_LBL
        #define X_D11    X_D05
        #define Y_D11    Y_D07 + H_D07 + IY

        // Textbox
        #define W_D13    30
        #define H_D13    H_TBX
        #define X_D13    X_D11 + W_D11 + IX
        #define Y_D13    Y_D11

        // Label: Unit
        #define W_D15    16
        #define H_D15    H_LBL
        #define X_D15    X_D13 + W_D13 + IX
        #define Y_D15    Y_D13
        #pragma endregion

        // Checkbox: Reset on track change
        #define W_D17    106
        #define H_D17    H_CHB
        #define X_D17    X_D11
        #define Y_D17    Y_D13 + H_D13 + IY

    #define W_B01   116
    #define H_B01   11 + (H_D03 + IY + H_D07 + IY + H_D13 + IY + H_D17 + 7)

    // Groupbox: LEDs
    #define X_B03   0
    #define Y_B03   0

        #pragma region LED mode
        // Checkbox
        #define W_E01    42
        #define H_E01    H_CHB
        #define X_E01    X_B03 + 5
        #define Y_E01    Y_B03 + 11
        #pragma endregion

        #pragma region LED size
        // Label
        #define W_E03    42
        #define H_E03    H_LBL
        #define X_E03    X_E01
        #define Y_E03    Y_E01 + H_E01 + IY

        // Textbox
        #define W_E05    30
        #define H_E05    H_TBX
        #define X_E05    X_E03 + W_E03 + IX
        #define Y_E05    Y_E03
        #pragma endregion

        #pragma region LED gap
        // Label
        #define W_E07    42
        #define H_E07    H_LBL
        #define X_E07    X_E03
        #define Y_E07    Y_E05 + H_E05 + IY

        // Textbox
        #define W_E09    30
        #define H_E09    H_TBX
        #define X_E09    X_E07 + W_E07 + IX
        #define Y_E09    Y_E07
        #pragma endregion

        #pragma region LED integral size
        // Checkbox
        #define W_E11    60
        #define H_E11    H_CHB
        #define X_E11    X_E01
        #define Y_E11    Y_E09 + H_E09 + IY
        #pragma endregion

    #define W_B03  W_B01
    #define H_B03  (11 + H_E01 + IY + H_E05 + IY + H_E09 + IY + H_E11 + 7)

/** Spectrogram **************************************************************/

#define X_A03    X_C01
#define Y_A03    Y_C03 + H_C03 + IY
#define W_A03    1000
#define H_A03    1000

    // Groupbox
    #define X_B11   0
    #define Y_B11   0

        // Checkbox: Scrolling
        #define W_H01    80
        #define H_H01    H_CHB
        #define X_H01    X_B11 + 5
        #define Y_H01    Y_B11 + 11

        // Checkbox: Horizontal
        #define W_H03    80
        #define H_H03    H_CHB
        #define X_H03    X_H01
        #define Y_H03    Y_H01 + H_H01 + IY

        // Checkbox: Spectrum Bar Metrics
        #define W_H05    90
        #define H_H05    H_CHB
        #define X_H05    X_H03
        #define Y_H05    Y_H03 + H_H03 + IY

        // Checkbox: Legend
        #define W_H07    90
        #define H_H07    H_CHB
        #define X_H07    X_H05
        #define Y_H07    Y_H05 + H_H05 + IY

    #define W_B11   116
    #define H_B11   (11 + H_H01 + IY + H_H03 + IY + H_H05 + IY + H_H07 + 7)

/** Peak Meter / RMS Meter****************************************************/

#define X_A04    X_C01
#define Y_A04    Y_C03 + H_C03 + IY
#define W_A04    1000
#define H_A04    1000

    // Groupbox
    #define X_B13   0
    #define Y_B13   0

        // Checkbox: Horizontal
        #define W_I01    80
        #define H_I01    H_CHB
        #define X_I01    X_B13 + 5
        #define Y_I01    Y_B13 + 11

       // Checkbox: RMS +3
        #define W_I03    80
        #define H_I03    H_CHB
        #define X_I03    X_I01
        #define Y_I03    Y_I01 + H_I01 + IY

        // Checkbox: Center scale
        #define W_I05    80
        #define H_I05    H_CHB
        #define X_I05    X_I01 + W_I01 + IX
        #define Y_I05    Y_I01 

        // Checkbox: Scale lines
        #define W_I07    80
        #define H_I07    H_CHB
        #define X_I07    X_I05
        #define Y_I07    Y_I05 + H_I05 + IY 

        #pragma region RMS window
        // Label: RMS window
        #define W_I09   46
        #define H_I09   H_LBL
        #define X_I09   X_I03
        #define Y_I09   Y_I03 + H_I03 + IY

        // Text Box
        #define W_I11   34
        #define H_I11   H_TBX
        #define X_I11   X_I09 + W_I09 + IX
        #define Y_I11   Y_I09

        // Label: Unit
        #define W_I13   10
        #define H_I13   H_LBL
        #define X_I13   X_I11 + W_I11 + IX
        #define Y_I13   Y_I11
        #pragma endregion

        // Label: Bar gap
        #define W_I15   46
        #define H_I15   H_LBL
        #define X_I15   X_I09
        #define Y_I15   Y_I11 + H_I11 + IY

        // Text Box
        #define W_I17   34
        #define H_I17   H_TBX
        #define X_I17   X_I15 + W_I15 + IX
        #define Y_I17   Y_I15

        // Label: Max. bar size
        #define W_I19   46
        #define H_I19   H_LBL
        #define X_I19   X_I17 + W_I17 + IX
        #define Y_I19   Y_I15

        // Text Box
        #define W_I21   34
        #define H_I21   H_TBX
        #define X_I21   X_I19 + W_I19 + IX
        #define Y_I21   Y_I19

    #define W_B13  182
    #define H_B13  (11 + H_I01 + IY + H_I03 + IY + H_I11 + IY + H_I17 + 7)

/** Level Meter **************************************************************/

#define X_A05    X_C01
#define Y_A05    Y_C03 + H_C03 + IY
#define W_A05    1000
#define H_A05    1000

    // Groupbox
    #define X_B15   0
    #define Y_B15   0

        // Checkbox: Horizontal
        #define W_J01    60
        #define H_J01    H_CHB
        #define X_J01    X_I01
        #define Y_J01    Y_B15 + 11

    #define W_B15  116
    #define H_B15  (11 + H_J01 + 7)

/** Radial Spectrum Bars / Radial Spectrum Curve *****************************/

#define X_A06    X_C01
#define Y_A06    Y_C03 + H_C03 + IY
#define W_A06    1000
#define H_A06    1000

    // Groupbox
    #define X_B07   0
    #define Y_B07   0

        #pragma region Inner radius
        // Label
        #define W_F01    52
        #define H_F01    H_LBL
        #define X_F01    X_B07 + 5
        #define Y_F01    Y_B07 + 11

        // Textbox
        #define W_F03    30
        #define H_F03    H_TBX
        #define X_F03    X_F01 + W_F01 + IX
        #define Y_F03    Y_F01
        #pragma endregion

        #pragma region Outer radius
        // Label
        #define W_F05    W_F01
        #define H_F05    H_LBL
        #define X_F05    X_F01
        #define Y_F05    Y_F03 + H_F03 + IY

        // Textbox
        #define W_F07    W_F03
        #define H_F07    H_TBX
        #define X_F07    X_F05 + W_F05 + IX
        #define Y_F07    Y_F05
        #pragma endregion

        #pragma region Angular velocity
        // Label
        #define W_F09    W_F05
        #define H_F09    H_LBL
        #define X_F09    X_F05
        #define Y_F09    Y_F07 + H_F07 + IY

        // Textbox
        #define W_F11    W_F07
        #define H_F11    H_TBX
        #define X_F11    X_F09 + W_F09 + IX
        #define Y_F11    Y_F09
        #pragma endregion

    #define W_B07   W_B05
    #define H_B07   (11 + H_F03 + IY + H_F07 + IY + H_F11 + 7)

/** Oscilloscope / Goniometer ************************************************/

#define X_A07    X_C01
#define Y_A07    Y_C03 + H_C03 + IY
#define W_A07    1000
#define H_A07    1000

    // Groupbox
    #define X_B17   0
    #define Y_B17   0

        // Checkbox: X-Y mode
        #define W_K01    62
        #define H_K01    H_CHB
        #define X_K01    X_B17 +  5
        #define Y_K01    Y_B17 + 11

        // Label: X input gain
        #define W_K03    40
        #define H_K03    H_LBL
        #define X_K03    X_K01 + W_K01 + IX
        #define Y_K03    Y_K01

        // Textbox: X input gain
        #define W_K05    30
        #define H_K05    H_TBX
        #define X_K05    X_K03 + W_K03 + IX
        #define Y_K05    Y_K03

        // Label: Y input gain
        #define W_K07    42
        #define H_K07    H_LBL
        #define X_K07    X_K05 + W_K05 + IX
        #define Y_K07    Y_K05

        // Textbox: Y input gain
        #define W_K09    30
        #define H_K09    H_TBX
        #define X_K09    X_K07 + W_K07 + IX
        #define Y_K09    Y_K07

        // Label: Rotation
        #define W_K11    W_K03
        #define H_K11    H_LBL
        #define X_K11    X_K03
        #define Y_K11    Y_K09 + H_K09 + IY

        // Textbox: Rotation
        #define W_K13    30
        #define H_K13    H_TBX
        #define X_K13    X_K11 + W_K11 + IX
        #define Y_K13    Y_K11

        // Label: Frame Count
        #define W_K15    W_K07
        #define H_K15    H_LBL
        #define X_K15    X_K07
        #define Y_K15    Y_K11

        // Textbox: Frame Count
        #define W_K17    30
        #define H_K17    H_TBX
        #define X_K17    X_K09
        #define Y_K17    Y_K13

        // Checkbox: Phosphor decay
        #define W_K19    62
        #define H_K19    H_CHB
        #define X_K19    X_K01
        #define Y_K19    Y_K13 + H_K13 + IY

        // Label: Blur sigma
        #define W_K21    W_K11
        #define H_K21    H_LBL
        #define X_K21    X_K19 + W_K19 + IX
        #define Y_K21    Y_K19

        // Textbox: Blur sigma
        #define W_K23    30
        #define H_K23    H_TBX
        #define X_K23    X_K21 + W_K21 + IX
        #define Y_K23    Y_K21

        // Label: Decay factor
        #define W_K25    W_K07
        #define H_K25    H_LBL
        #define X_K25    X_K23 + W_K23 + IX
        #define Y_K25    Y_K23

        // Textbox: Decay factor
        #define W_K27    30
        #define H_K27    H_TBX
        #define X_K27    X_K25 + W_K25 + IX
        #define Y_K27    Y_K25

        // Checkbox: Downmix to mono
        #define W_K29    80
        #define H_K29    H_CHB
        #define X_K29    X_K19
        #define Y_K29    Y_K27 + H_K27 + IY

        // Checkbox: Zero-crossing trigger
        #define W_K31    80
        #define H_K31    H_CHB
        #define X_K31    X_K29 + W_K29 + IX
        #define Y_K31    Y_K29

        // Label: Goniometer Mode
        #define W_K33    58
        #define H_K33    H_LBL
        #define X_K33    X_K29
        #define Y_K33    Y_K29 + H_K29 + IY

        // Combobox: Goniometer Mode
        #define W_K35    42
        #define H_K35    H_CBX
        #define X_K35    X_K33 + W_K33 + IX
        #define Y_K35    Y_K33

    #define W_B17  230
    #define H_B17  (11 + H_K03 + IY + H_K13 + IY + H_K23 + IY + H_K29 + IY + H_K35 + IY + 7)

    // Groupbox: Visual Gain (dB)
    #define X_B19   X_B17
    #define Y_B19   Y_B17 + H_B17 + IY

        // Label: Low
        #define W_L01   20
        #define H_L01   H_LBL
        #define X_L01   X_B19 +  5
        #define Y_L01   Y_B19 + 11

        // Editbox: Low
        #define W_L03   28
        #define H_L03   H_TBX
        #define X_L03   X_L01 + W_L01 + IX
        #define Y_L03   Y_L01

        // Label: Mid
        #define W_L05   W_L01
        #define H_L05   H_LBL
        #define X_L05   X_L03 + W_L03 + IX
        #define Y_L05   Y_L03

        // Editbox: Mid
        #define W_L07   W_L03
        #define H_L07   H_TBX
        #define X_L07   X_L05 + W_L05 + IX
        #define Y_L07   Y_L05

        // Label: High
        #define W_L09   W_L05
        #define H_L09   H_LBL
        #define X_L09   X_L07 + W_L07 + IX
        #define Y_L09   Y_L07

        // Editbox: High
        #define W_L11   W_L07
        #define H_L11   H_TBX
        #define X_L11   X_L09 + W_L09 + IX
        #define Y_L11   Y_L09

    #define W_B19   W_B17
    #define H_B19   11 + H_L03 + 7

/** Bit Meter ****************************************************************/

#define X_A08    X_C01
#define Y_A08    Y_C03 + H_C03 + IY
#define W_A08    1000
#define H_A08    1000

    // Groupbox
    #define X_B09   0
    #define Y_B09   0

        // Label: Mode
        #define W_G01    20
        #define H_G01    H_LBL
        #define X_G01    X_B09 + 5
        #define Y_G01    Y_B09 + 11

        // Combobox: Mode
        #define W_G03    82
        #define H_G03    H_CBX
        #define X_G03    X_G01 + W_G01 + IX
        #define Y_G03    Y_G01

        // Textbox: Bits per integer
        #define W_G05    14
        #define H_G05    H_TBX
        #define X_G05    X_G03
        #define Y_G05    Y_G03 + H_G03 + IY

        // Label: Bits per integer
        #define W_G07    60
        #define H_G07    H_LBL
        #define X_G07    X_G05 + W_G05 + IX
        #define Y_G07    Y_G05

        // Checkbox: Opacity Mode
        #define W_G09    60
        #define H_G09    H_CHB
        #define X_G09    X_G01
        #define Y_G09    Y_G05 + H_G05 + IY

    #define W_B09   W_B07
    #define H_B09   (11 + H_G03 + IY + H_G05 + IY + H_G09 + 7)

/** Eye Candy ****************************************************************/

#define X_A09    X_C01
#define Y_A09    Y_C03 + H_C03 + IY
#define W_A09    1000
#define H_A09    1000

    // Groupbox: Visual Effects
    #define X_B21   0
    #define Y_B21   0

        // Label: Category
        #define W_N01    34
        #define H_N01    H_LBL
        #define X_N01    X_B21 + 5
        #define Y_N01    Y_B21 + 11

        // Combobox: Category
        #define W_N02    86
        #define H_N02    H_CBX
        #define X_N02    X_N01 + W_N01 + IX
        #define Y_N02    Y_N01

        // Label: Effect
        #define W_N03    34
        #define H_N03    H_LBL
        #define X_N03    X_N01
        #define Y_N03    Y_N02 + H_N02 + IY

        // Combobox: Effect
        #define W_N04    100
        #define H_N04    H_CBX
        #define X_N04    X_N03 + W_N03 + IX
        #define Y_N04    Y_N03

        /* Quality */

        // Label
        #define W_N05    34
        #define H_N05    H_LBL
        #define X_N05    X_N01
        #define Y_N05    Y_N04 + H_N04 + IY

        // Combobox
        #define W_N06    86
        #define H_N06    H_CBX
        #define X_N06    X_N05 + W_N05 + IX
        #define Y_N06    Y_N05

        /* Speed */

        // Label
        #define W_N07    34
        #define H_N07    H_LBL
        #define X_N07    X_N05
        #define Y_N07    Y_N06 + H_N06 + IY

        // Combobox
        #define W_N08    86
        #define H_N08    H_CBX
        #define X_N08    X_N07 + W_N07 + IX
        #define Y_N08    Y_N07

        /* Brightness */

        // Label
        #define W_N09    34
        #define H_N09    H_LBL
        #define X_N09    X_N07
        #define Y_N09    Y_N08 + H_N08 + IY

        // Combobox
        #define W_N10    86
        #define H_N10    H_CBX
        #define X_N10    X_N09 + W_N09 + IX
        #define Y_N10    Y_N09

        /* Density */

        // Label
        #define W_N11    34
        #define H_N11    H_LBL
        #define X_N11    X_N09
        #define Y_N11    Y_N10 + H_N10 + IY

        // Combobox
        #define W_N12    86
        #define H_N12    H_CBX
        #define X_N12    X_N11 + W_N11 + IX
        #define Y_N12    Y_N11

    #define W_B21   148
    #define H_B21   (11 + H_N02 + IY + H_N04 + IY + H_N06 + IY + H_N08 + IY + H_N10 + IY + H_N12 + 7)
