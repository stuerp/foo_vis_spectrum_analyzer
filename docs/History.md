
# foo_vis_spectrum_analyzer History

v0.15.0.0-alpha4, 2026-12-26

- Improved: Semi-transparent background handling thanks to code kindly contributed by [oops](https://hydrogenaudio.org/index.php?action=profile;u=160042).
- Improved: The alternate fullscreen animation is now performed with DirectComposition resulting a smoother transition.
- Fixed: The Oscilloscope and Goniometer afterglow no longer builds up a ghost image.

v0.15.0.0-alpha3, 2026-12-16

- Improved: Spectrogram retains the rendered spectra when resizing.
- Improved: Refactored the numeric controls of the Frequencies page to have friendlier spinner behavior and keyboard input support.
- Changed: Reduced the minimum height of the configuration dialog a little to make it fit on a full HD screen at scale 150%.
- Fixed: Vertical spectrogram did not always render the axis correctly.

v0.15.0.0-alpha2, 2026-12-13

- Added: Option `Stop rendering when covered`. Default is on.
- Added: The last loaded preset name is remembered between sessions as long as you don't change any parameters.
- Improved: Optimized the SWIFT analyzer a little bit.
- Changed: Built with foobar2000 SDK 2026-12-03.
- Changed: Increased maximum bands per octave to 216 (12 * 18).
- Fixed: Rendering would stop when the component was hosted in a foobar2000 child window that did not overlap with the main foob2000 window.
- Fixed: Oscilloscope and goniometer did not always determine the correct sample index in an audio chunk for some signal pairs.
- Fixed: The Peak Meter and Balance Meter did not process all frames from an audio chunk.
- Fixed: Correlation calculation of the Balance Meter.
- Fixed: 6dB bias in CQT and SWIFT analyzer.
- Fixed: Various little user interface and edge case fixes.

v0.15.0.0-alpha1, 2026-12-02

- Changed: Removed WS_EX_TRANSPARENT window style which is supposed to fix stuttering in full screen mode on some systems.

v0.14.0.0, 2026-11-13

- New: Composite three-tier FFT
  - It uses all the settings of the normal FFT but it splits the spectrum into three logarithmic ranges.
  - The bass tier uses four times the number of bins; the middle tier uses two times the number of bin.
- New: Decades frequency distribution. It generates frequency bands whose center frequency is a multiple of 10, 100 or 1000 Hz.
- New: Hop size support for the spectrum analyzers.
  - The `Hop size fraction` parameter specifies a hop size relative to the FFT size. Smaller hops (larger fraction) produce more frequent analysis updates.
  - The default value is 0% which results in the old behavior.
- New: [Reassignment sharpening](https://en.wikipedia.org/wiki/Reassignment_method). [Github Issue 63](https://github.com/stuerp/foo_vis_spectrum_analyzer/issues/63).
  - Produces a sharper spectrum by relocating energy to a bin that represents more accurately the frequency at the cost of extra processing.
  - Works for an FFT and Composite FFT using Standard coefficient mapping.
  - Disabled by default.
- New: Peak detector. It identifies the strongest local maxima in the current frequency spectrum.
  - Enable it using the configuration dialog on the Transform page.
  - Two new styles (Peak Marker and Peak Text) allow you to customize the rendering.
- New: Alternate full screen mode for DUI. It reuses the current window (and preset) instead of starting a second instance.
  - Enable it using the configuration dialog on the Common page.
  - Double click the left mouse button to enter fullscreen mode. Doubleclick again or press Escape to exit.
  - You can use the Page Up and Page Down key to move the window between monitors.
- New: Don't render anything to reduce CPU usage when component window is completely covered.
- New: Balance / Correlation Meter uses the Fall Speed setting instead of a fixed decay speed.
- New: Eye Candy visualizer with multiple effects in 5 categories.
- Improved: The alignment of the X-axis frequency labels with the band centers.
- Improved: Decades frequency setting generates at least the requested number of frequency bands.
- Improved: The composite three-tier FFT analyzer cross-fades between the tiers using ratios derived from the FFT's bin width instead of fixed ratios.
- Improved: Goniometer Mono and Triband modes react better to the color changes of the Signal style.
- Improved: Oscilloscope and Goniometer now supports local styles and Overlap mode.
- Improved: Streamlined the high-DPI calculations.
- Changed: Refactored the whole audio processor hierarchy to facilitate maintenance, improve performance and make future expansion easier.
- Changed: Various little tweaks and corrections to the peak marker animation.
- Fixed: Styles that use the artwork colors were not correctly initialized at startup. (Regression)
- Fixed: Peak Meter render bug when multiple graphs are used in the layout. It was caused by unfinished code for this use case.
- Fixed: Spectrogram showed spectrum residue to the left and top when scrolling in high-DPI scenarios.
- Fixed: Cosmetic error. The label of the top tick of a Y-axis of the spectrogram was cut off when the tick aligned with the top of the viewport.
- Fixed: Peak Meter static content did not react to changed color selections.
- Fixed: The input ring buffer did not handle non-radix 2 FFT's correctly.
- Fixed: Static content did not always respond to color changes.
- Fixed: Oscilloscope and Goniometer did not position themselves correctly in a multiple graph scenario.
-
- v0.14.0.0-alpha5, 2026-11-06

- New: Peak detector. It identifies the strongest local maxima in the current frequency spectrum.
  - Enable it using the configuration dialog on the Transform page.
  - Two new styles (Peak Marker and Peak Text) allow you to customize the rendering.
- New: Alternate full screen mode for DUI. It reuses the current window (and preset) instead of starting a second instance.
  - Enable it using the configuration dialog on the Common page.
  - Double click the left mouse button to enter fullscreen mode. Doubleclick again or press Escape to exit.
  - You can use the Page Up and Page Down key to move the window between monitors.
- New: Don't render anything to reduce CPU usage when component window is completely covered.
- New: Balance / Correlation Meter uses the Fall Speed setting instead of a fixed decay speed.
- New: Eye Candy effects: Rotozoomer, Dither Field, Flip Dot Matrix, Hidden-line Landscape, Interference Moiré, Flower Scope and Harmonic Harp.
- Improved: Goniometer Mono and Triband modes react better to the color changes of the Signal style.
- Improved: Oscilloscope and Goniometer now supports local styles and Overlap mode.
- Changed: Various little tweaks and corrections to the peak marker animation.
- Fixed: The input ring buffer did not handle non-radix 2 FFT's correctly.
- Fixed: Static content did not always respond to color changes.
- Fixed: Oscilloscope and Goniometer did not position themselves correctly in a multiple graph scenario.

v0.14.0.0-alpha4, 2026-11-01

- Improved: The composite three-tier FFT analyzer cross-fades between the tiers using ratios derived from the FFT's bin width instead of fixed ratios.
- Fixed: Peak Meter static content did not react to changed color selections.
- Fixed: Non-spectrum analyzers received many short audio chunks due to a bug in the FFT hop code. (Alpha3 regression).
- Fixed: Spectrogram showed spectrum residue to the left and top when scrolling in high-DPI scenarios. (Confirmed fix).

v0.14.0.0-alpha3, 2026-10-31, Halloween edition.

- Changed: Refactored the whole audio processor hierarchy to facilitate maintenance, improve performance and make future expansion easier. Things may have gotten broken. Report any issues, please.
- Improved: Decades frequency setting generates at least the requested number of frequency bands.
- New: Hop size support for the spectrum analyzers.
  - The `Hop size fraction` parameter specifies a hop size relative to the FFT size. Smaller hops (larger fraction) produce more frequent analysis updates.
  - The default value is 0% which results in the old behavior.
- Fixed: Styles that use the artwork colors were not correctly initialized at startup. (Regression)
- Fixed: Peak Meter render bug when multiple graphs are used in the layout. It was caused by unfinished code for this use case.
- Fixed: Spectrogram showed spectrum residue to the left and top when scrolling in high-DPI scenarios.
- Fixed: Cosmetic error. The label of the top tick of a Y-axis of the spectrogram was cut off when the tick aligned with the top of the viewport.

v0.14.0.0-alpha2, 2026-10-25

- New: Composite three-tier FFT
  - It uses all the settings of the normal FFT but it splits the spectrum into three logarithmic ranges.
  - The bass tier uses four times the number of bins; the middle tier uses two times the number of bin.
- New: Decades frequency distribution. It generates frequency bands whose center frequency is a multiple of 10, 100 or 1000 Hz.
- Improved: The alignment of the X-axis frequency labels with the band centers.

v0.14.0.0-alpha1, 2026-10-23

- New: Eye Candy visualizer with multiple effects in the following 5 categories.
  - Dynamic Systems: Aizawa Attractor, Halvorsen Attractor, Lorenz Attractor, Rössler Attractor, Thomas Attractor, Double Pendulum
  - Fields: Aurora, Fluid Ink, Metaballs, Plasma
  - Particle Systems: Audio Galaxy, Fireflies, Fireworks, Particle Vortex, Starfield, Swarm
  - Retro: Neon Tunnel, Vector Grid
  - Trails: Lissajous Trails, Ribbon Flow, Spirograph

v0.13.0.0, 2026-10-11

- Added: Artwork Fit Mode `Cover`.
- Fixed: Color sorting did not work completely correct due to a bug in the HSL to RGB conversion code.
- Fixed: Peak Meter did not handle mono tracks correctly.

v0.13.0.0-rc2, 2026-10-09

- Improved: Oscilloscope honors the channel order specified in the configuration dialog.
- Breaking change
  - Artwork Fit Modes are now `Free`, `Fit largest`, `Fit smallest`, `Fit width` and `Fit height`. `Fill` has been dropped.
  - Extra setting `Allow upscaling` will upscale the bitmap while respecting any Fit Mode except `Free`. [Forum request](https://hydrogenaudio.org/index.php/topic,125031.msg1088426.html#msg1088426)

v0.13.0.0-rc1, 2026-10-07

- New: You can modify the position of a gradient stop by clicking and dragging on the gradient control. The value will be constrained between the previous and next gradient stop position.
- Changed: DirectX version requirements were relaxed.
- Improved: Optimized the spectrum LED rendering.
- Improved: Peak Meter and Bit Meter honor the channel order specified in the configuration dialog.
- Fixed: Spectrum LED rendering when using two or more graphs.

v0.13.0.0-alpha4, 2026-10-03

- New: The channels in the configuration dialog can be reordered. [Forum request](https://hydrogenaudio.org/index.php/topic,125031.msg1087375.html#msg1087375)
- Changed: Artwork `Fill` mode will scale up images smaller than the visualizer panel.
- Fixed: Vertical Grid style of the Oscilloscope visualization did not react to changes. (Regression)
- Fixed: Another attempt to fix the DirectX factory creation code. (Regression)

v0.13.0.0-alpha3, 2026-09-30

- Fixed: Race condition during the destruction of DirectX resources when using multiple instances.

v0.13.0.0-alpha2, 2026-09-30

- New: Compiled with foobar2000 SDK 2026-09-17.
- New: Gradient stops can have color source `Solid`, `Dominant Color`, `Windows` and `User Interface`. [Forum Request](https://hydrogenaudio.org/index.php/topic,125031.msg1087413.html#msg1087413)
- Changed: `Decay Factor` is now `Afterglow`, expressed in ms, and independent of the refresh rate. Use values between 80 and 150 ms to imitate the afterglow of an analog oscilloscope.
- Improved: Optimized the render path of the oscilloscope and goniometer.
- Improved: The file path of the fixed artwork path can contain Windows environment variables.
- Improved: Curve visualization is 4 times faster.
- Fixed: Controls on the Graphs page were not always enabled or disabled correctly when the visualization changed.

v0.13.0.0-alpha1, 2026-09-22

- New: Goniometer with a 1st order or 4-th order Linkwitz-Riley crossover filter.
  - Has a mono, RGB and Triband mode.
  - The crossover filter can be configured on the `Filters` configuration page.
- New: *Gold* and *Triband* gradient.
- New: `Reset on track change` setting to reset the FFT peaks when a track starts or stops. Useful when you set the fall rate to 0 dB/s. [Forum request](https://hydrogenaudio.org/index.php/topic,125031.msg1087330.html#msg1087330)
- Fixed: A 3-year old bug in the non-radix 2 FFT.
- Fixed: 32-bit Bit Meter interpreted the audio sample as 64-bit.
- Fixed: Enabling and disabling Bit Meter opacity mode did not reset the opacity of the bit styles.
- Fixed: Axis settings were disabled for the peak meter.
- Fixed: Some visualizations did not pick up changes to the user interface colors. (Regression)

v0.12.0.0, 2026-09-11

- New: You can downmix the input of the oscilloscope to mono.
- New: [Turbo](https://research.google/blog/turbo-an-improved-rainbow-colormap-for-visualization/) and a couple of Perceptually Uniform Sequential [Matplotlib](https://matplotlib.org/stable/users/explain/colors/colormaps.html) color maps.
- New: Mel scale frequency distribution.
- New: A spectrogram color legend can be enabled in the configuration dialog.
- New: Lanczos and 4-term Blackman-Harris window function.
  - The latter produces very clean peaks with minimal leakage from strong tones into neighboring bins.
- New: Option to render the window function and weighing function over the spectrum.
  - Only useful to see the shape of both functions.
- New: Zero-crossing trigger for the oscilloscope. Best used with non-music signals such as those generated by [foo_input_signal](https://github.com/stuerp/foo_input_signal).
- Improved: Visualizations continue without interruption when starting a new track.
- Improved: Performance and numeric stability of the CQT transform.
- Improved: Downsampling of the oscilloscope input should now retain more peak values and produce better representation of large input audio chunks.
- Improved: Tweaked the behavior of the visualizations when changing tracks. They no longer fully reset.
- Improved: Overall code hardening and cleanup.
- Improved: Optimized the FFT analyzer and improved all coefficient mapping modes.
- Improved: Cleaned up the rough edges of the spectrogram.
- Improved: Minor redesign of the Graphs page to make the spectrogram easier to configure.
  - Left/Right and Top/Bottom axis should be more consistent for a horizontal or vertical spectrogram.
- Changed: Peak values continue to animate when the parent window is minimized.
- Changed: Made the CPU/GPU use optimization logic less invasive when the visualization is hidden or minimized to react more predictable to track changes and the end of a playlist.
- Changed: Component group on the Common settings page is now called Diagnostics.
- Breaking Change: The peak hold time and fall rate (was Acceleration) are now expressed in seconds and dB/s respectively to make them independent of the frame rate. The old values will be remapped to the new ranges but some tweaking may be necessary.
- Breaking Change: Multiple graphs used to imply the use of local styles. By default global styles will be used unless you enable the setting `Use local style` on the `Graphs` page.
- Fixed: Peak mode configuration was disabled for the Peak / RMS meter.
- Fixed: Minor regressions caused by the introduction of local styles.
- Fixed: Triangular Filter Bank (TFB) coefficient mapping. This mapping will always use frequencies generated using the Mel scale.

v0.12.0.0-rc1, 2026-09-07

- New: Lanczos and 4-term Blackman-Harris window function.
  - The latter produces very clean peaks with minimal leakage from strong tones into neighboring bins.
- Improved: Cleaned up the rough edges of the spectrogram.
- Improved: Minor redesign of the Graphs page to make the spectrogram easier to configure.
  - Left/Right and Top/Bottom axis should be more consistent for a horizontal or vertical spectrogram.
- Changed: Made the CPU/GPU use optimization logic less invasive when the visualization is hidden or minimized to react more predictable to track changes and the end of a playlist.

v0.12.0.0-alpha3, 2026-09-04

- New: Mel scale frequency distribution.
- New: A spectrogram color legend can be enabled in the configuration dialog.
- Improved: Optimized the FFT analyzer and improved all coefficient mapping modes.
- Fixed: Triangular Filter Bank (TFB) coefficient mapping. This mapping will always use frequencies generated using the Mel scale.
- Changed: Peak values continue to animate when the parent window is minimized.

v0.12.0.0-alpha2, 2026-08-30

- Improved: Tweaked the behavior of the visualizations when changing tracks. They no longer fully reset.
- Improved: Overall code hardening and cleanup.
- Fixed: Minor regressions caused by the introduction of local styles.

v0.12.0.0-alpha1, 2026-08-23

- New: You can downmix the input of the oscilloscope to mono.
- New: [Turbo](https://research.google/blog/turbo-an-improved-rainbow-colormap-for-visualization/) and a couple of Perceptually Uniform Sequential [Matplotlib](https://matplotlib.org/stable/users/explain/colors/colormaps.html) color maps.
- Improved: Visualizations continue without interruption when starting a new track.
- Improved: Performance and numeric stability of the CQT transform.
- Improved: Downsampling of the oscilloscope input should now retain more peak values and produce better representation of large input audio chunks.
- Breaking Change: The peak hold time and fall rate (was Acceleration) are now expressed in seconds and dB/s respectively to make them independent of the frame rate. The old values will be remapped to the new ranges but some tweaking may be necessary.
- Breaking Change: Multiple graphs used to imply the use of local styles. By default global styles will be used unless you enable the setting `Use local style` on the `Graphs` page.
- Fixed: Peak mode configuration was disabled for the Peak / RMS meter.

v0.11.0.0, 2026-08-16

- New: The number of decimals used by the X-axis labels can be configured.
- New: Added Integer mode to the Bit Meter visualization.
  - The number of bits can be configured.
- New: Artwork can be blurred. Setting the number of pixels to 0 (default) disables the blurring.
- New: Overlapping graphs support for bar, curve, radial bar and radial curve visualizations. See `Overlap graphs` option on the `Graph` page.
  - Graphs can be rendered overlapped instead of in a row or column layout. Each graph can have its own styles. This can be used to render two or more channels with different colors on top of each other.
- New: Global and local styles.
  - Each graph can have its own styles. This is particularly useful for overlapping graphs.
  - Make sure the styles of overlapping visual elements are set to `None` to prevent overpainting (e.g. the background style of all but the first graph).
- New: Channel Pair can be configured per graph.
- New: `Frame count` setting determines the number of audio frames that will be used by the oscilloscope per screen update.
- New: Oscilloscope uses decimation to improve the quality of the rendered signal.
- New: Spectrogram uses resampling to improve the quality of the rendered spectrum.
- Improved: Significantly improved the afterglow effect of the oscilloscope. Also, it should work now with a transparent background.
- Changed: Saves the settings as a human-readable JSON object.
  - The component will keep reading presets files from v0.10.0.0 and older. But going forward, all new settings will only be saved in the new format.
  - An extra benefit is that the presets files can be used by the x86 and x64 versions of the component.
- Changed: Bit Meter Integer mode now uses the absolute value of the samples to visualize the signal.
- Changed: Reduced Bit Meter Integer mode to use max. 32 bits. Thx. to [@Case](https://hydrogenaudio.org/index.php?action=profile;u=322) for the input and testing.
- Changed: Builds with Visual Studio 2026.
- Fixed: The JSON configuration file reader ignored the Y-axis visibility setting.
- Fixed: Level Meter should not show a measurement unless all channels of the selected channel pair were selected for measurement.
- Fixed: Weird caret behavior of the numeric edit controls.

v0.11.0.0-alpha6, 2026-07-04

- New: `Frame count` setting determines the number of audio frames that will be used by the oscilloscope per screen update.
- Fixed: Initializing gradient brushes (Regression)
- Fixed: Phosphor Decay setting was not respected (Regression)

v0.11.0.0-alpha5, 2026-06-24

- New: Overlapping graphs support for bar, curve, radial bar and radial curve visualizations. See `Overlap graphs` option on the `Graph` page.
  - Graphs can be rendered overlapped instead of in a row or column layout. Each graph can have its own styles. This can be used to render two or more channels with different colors on top of each other.
- New: Global and local styles.
  - Each graph can have its own styles. This is particularly useful for overlapping graphs.
  - Make sure the styles of overlapping visual elements are set to `None` to prevent overpainting (e.g. the background style of all but the first graph).
- New: Channel Pair can be configured per graph.
- Improved: Significantly improved the afterglow effect of the oscilloscope. Also, it should work now with a transparent background.
- Fixed: Artwork Blur for high DPI screens.
- Fixed: Switching between oscilloscope modes was not picked up until a new track started. (Regression)
- Fixed: Level Meter should not show a measurement unless all channels of the selected channel pair were selected for measurement.
- Fixed: Weird caret behavior of the numeric edit controls.

v0.11.0.0-alpha4, 2026-06-09

- New: Artwork can be blurred. Setting the number of pixels to 0 (default) disables the blurring.
- Fixed: Static content of the bit meter did not resize correctly.

v0.11.0.0-alpha3, 2026-05-30

- Changed: Reduced Bit Meter Integer mode to use max. 32 bits. Thx. to [@Case](https://hydrogenaudio.org/index.php?action=profile;u=322) for the input and testing.
- Fixed: The JSON configuration file reader ignored the Y-axis visibility setting.

v0.11.0.0-alpha2, 2026-05-25

- Changed: Bit Meter Integer mode now uses the absolute value of the samples to visualize the signal.

v0.11.0.0-alpha1, 2026-05-24

- New: The number of decimals used by the X-axis labels can be configured.
- New: Added Integer mode to the Bit Meter visualization.
  - The number of bits can be configured.
- Changed: Saves the settings as a human-readable JSON object.
  - The component will keep reading presets files from v0.10.0.0 and older. But going forward, all new settings will only be saved in the new format.
  - An extra benefit is that the presets files can be used by the x86 and x64 versions of the component.
- Changed: Builds with Visual Studio 2026.

v0.10.0.0, 2026-03-15

- Release to repository.

v0.10.0.0-beta2, 2026-03-13

- Fixed: Clicking the Reset button resulted in a crash. (Regression)

v0.10.0.0-beta1, 2026-03-12

- New: Bit Meter vizualisation
  - New `Sign Bits`, `Exponent Bits` and `Mantissa Bits` styles
  - `Opacity Mode` renders the bit histogram by varying the bar opacity instead of the bar height.
- Fixed: Some missing event handlers in the new Configuration dialog. (Regression)
- Fixed: Some Configuration dialog notifications in 32-bit version. (Regression)

v0.10.0.0-alpha7, 2026-03-01

- Improved: Completely refactored the configuration dialog.
  - It became too complex to maintain.
  - Faster interaction with the render thread.
- Improved: The preset location supports `%fb2k_path%`, `%fb2k_component_path%` and `%fb2k_profile_path%`.
- Fixed: The gradient stops are no longer reset when editing a color of the gradient.
- Fixed: Oscilloscope did not implement all of the Y-axis settings.
- Fixed: Oscilloscope did not render the chunk duration on the X-axis correctly.
- Fixed: Oscilloscope did not render the vertical grid lines correctly.
- Fixed: Spectrum visualization did not render the peak top correctly when the peak area style was set to None. [GitHub Issue 78](https://github.com/stuerp/foo_vis_spectrum_analyzer/issues/78)

v0.10.0.0-alpha6, 2026-02-21

- Fixed: The Preset directory no longer resets to the foobar2000 profile directory when loading a preset.

v0.10.0.0-alpha5, 2026-02-18

- Added: `Swap channels` option to swap the channels of a channel pair during visualisation e.g. the X and Y axis of an X/Y oscilloscope.
- Added: `Rotation` option to rotate the X/Y oscilloscope.
- Improved: Spectogram honors the new `Visualize on pause` setting.
- Improved: Started tweaking the interaction between the configuration dialog and the renderer.
- Fixed: While editing the stops of a color gradient the component would appear to hang if the stops were not in ascending order.

v0.10.0.0-alpha4, 2026-01-25

- New: `Visualize during pause` option. Enable to continue visualization when playback is paused. (Default: Enabled)
- New: `Scale lines` option. Enable to draw scale lines on the bar area of a peak meter. (Default: Enabled)
- Fixed: Render code for the peak meter Top LED. (Regression)

v0.10.0.0-alpha3, 2025-12-20

- Fixed: 32-bit backwards compatibility with settings.

v0.10.0.0-alpha2, 2025-12-20

- Improved: Peak meter
  - Removal of overlapping labels.
  - Axis lines added again.
- Fixed: Annoying tooltip appearing all over the place in the configuration dialog.
- Fixed: SWIFT optimization bug.
- Fixed: Lanczos interpolation bug.

v0.10.0.0-alpha1, 2025-11-10

- New: Implemented a high resolution timer.
  - Refresh rates greater than 60Hz are now achievable if your machine can handle it.
- New: All / None button in configuration dialog to quickly select all or no channels.
- Improved: Complete rewrite of Peak meter visualization.
  - Reduced CPU and GPU load.
  - Fixed known graphical glitches and inconsistencies.
  - New: *Center scale* setting to draw scales between the peak meter bars.
  - New: *Max. bar size* setting to constrain the width/height of a meter bar. (Forum feature request)
- Improved: Raised the max. number of frequency bins from 512 to 8192.
- Improved: Added Overlap-Add (OLA) to the FFT analyzer.

v0.9.1.0, 2025-11-02

- Fixed: Handling of selected channels for FFT-based visualizations.

v0.9.0.0, 2025-11-01

- Fixed: Regression in level meter rendering of tracks with more than 2 channels.

v0.9.0.0-beta1, 2025-10-22

- New: Support for semi and fully transparent Background styles.
- Improved; Overall LED rendering fidelity and performance.
- Improved: Spectrum curve stopped at the Nyquist frequency.
- Improved: Small changes in the main processing loop to support delta-timing.
- Fixed: CQT transform did not handle audio with more than 1 channel correctly.
- Fixed: High DPI support for device contexts. (Regression)
 
v0.9.0.0-alpha3, 2025-10-17

- New: Oscilloscope time-domain mode
  - Supports X-axis with time labels.
  - Signal gain.
  - Optional phosphor decay effect with Gauss sigma and color decay factor setting.
- New: Oscilloscope X-Y mode.
  - Supports X and Y-axis.
  - X and Y signal gain.
  - Optional phosphor decay effect with Gauss sigma and color decay factor setting.
- Improved: Rendering stops when the host window gets minimized instead of the main window to improve behavior in foo_flowin.
- Improved: Various little useability tweaks and fixes in the Configuration dialog.
- Changed: Upgraded rendering code from render targets to device contexts.
- Fixed: Delay between playback and visualization. The back buffer was not initialized.
 
v0.9.0.0-alpha2, 2025-10-09

- New: Separate styles for X-axis vs. horizontal grid lines and Y-axis vs. vertical grid lines.
- New: LED Mode has an *Integral Size* setting that will render the LEDs at full instead of fractional block sizes.
- New: The configuration dialog will only show the styles that are used by the current visualization.
- Improved: Oscilloscope visualization.
  - X and Y-axis support
  - Y-axis none, dBFS and linear dBFS modes.
  - Only the selected channels are rendered.
- Fixed: Rendering bug in horizontally scrolling spectrogram.

v0.9.0.0-alpha1, 2025-10-05

- New: Radial Curve visualization.
- New: Oscilloscope visualization.
- Fixed: Too few samples were taken into account during analysis (frame count vs. sample count). Thanks to TF3RDL for detecting and reporting it.

v0.8.1.0, 2025-09-26

* New: The graph horizontal alignment setting has a new *Fit* option to make the Bar visualization use the complete width of the graph (minus the X-axis when enabled).
* New: If the artwork can't be retrieved or is not available the stub image will be used.
* Improved: The tooltip will only show the note name if the note's frequency falls within the frequency range of the spectrum bar.
* Improved: Going forward older versions of the component will be able to read the configuration and preset files from newer versions in case you want or need to downgrade.
* Fixed: Artwork not showing up when a track is already playing when switching to fullscreen. (0.8.0.0-beta2 regression)
* Fixed: Restored compatibility with foobar 1.6.18.
* Fixed: Spectrum bar top and peak size miscalculation. (0.7.6.2 regression)

v0.8.0.0, 2025-09-22

* New: The album art type that is shown on the background can be selected in the configuration dialog.
* New: The log verbosity can be set on the **Common** page of the configuration dialog.
* Improved: Stability of album art rendering with multiple instances and heavy load.
* Fixed: Rendering negative infinity in the peak meter readout was broken. (Beta 2 regression)
* Fixed: Analyzer initialization after channel configuration changes.

v0.8.0.0-beta3, 2025-09-19

* New: [User guide](docs/README.md) documenting all the configuration settings.
* New: When the `Tool tips` option is disabled you can still get a tool tip when you click and hold the left mousebutton over a frequency band.
* Improved: Radial Bars
  * Implemented horizontal and amplitude-based gradient, peak mode.
* Fixed: Weird behavior in IIR filter bank/analog-style analyzer. (Provided by TF3RDL)
* Fixed: Stability of the tooltip.
* Fixed: SWIFT analyzer (Regression)
* Fixed: Artwork color sorting (Regression)

v0.8.0.0-beta2, 2024-08-18

* New: Radial Bar visualization.
* Improved: Smoothing factor can be specified with 2 decimals. (Forum request)
* Improved: The spectrum bars can be horizontally aligned in the graph area. (Forum request)
* Fixed: Rounding errors when calculating the gauge metrics with non-default DPI settings.
* Fixed: Gauge scale lines were too short (Regression).
* Fixed: Slow spectrum rendering with DSD streams.
* Builds with foobar2000 SDK 2024-08-07.

v0.8.0.0-beta1, 2024-05-01

* New: Left/Right and Mid/Side level meter.
  * The left/right channel pair is selectable.
* Spectrogram
  * New: Vertical scrolling and static spectrogram. A special setting is available to align the spectrogram with a spectrum bars visualization over or under the spectrogram.
  * Improved: Overall polishing and removal of glitches.
* Added: Separate peak and RMS level read outs to the peak meter.
* Fixed: An old color bug in the owner-drawn menu list.

v0.7.6.2, 2024-04-17

* Peak Meter
  * Changed: Removed the 1/sqrt(2) correction from the RMS reading after a long discussion on the forum.

v0.7.6.1, 2024-04-17

* Peak Meter
  * Fixed: The RMS text reading did not appear if the corresponding X-axis was disabled.
  * Fixed: Work-around for disappearing LED bars (Odd behaviour of FillOpacityMask())
 
v0.7.6.0, 2024-04-16

* Peak Meter
  * Added: Option to allow the user to get readings compliant with IEC 61606:1997 / AES17-1998 standard (RMS +3).
  * Added: The gap between the gauges can be configured.
  * Changed: Removed the 3.01 dB from the peak value.
  * Changed: Tweaked the coordinate calculations a bit to produce a more polished result.
* Improved: The context menu will put a checkmark next to the last selected preset.

v0.7.5.4, 2024-04-13

* Peak Meter
  * Changed: Swiched the unit from dB to dBFS.
  * Fixed: Some channel configurations (e.g. with side channels) were not displayed correctly.

v0.7.5.3, 2024-04-13

* Improved: Peak Meter
  * Added style to display the peak and RMS values larger than 0dB.
  * Added style to display the top peak value.
  * RMS Window is now configurable. Defaults to 300ms. This makes the RMS value more stable. The RMS is relative to 0 dBFS + 3.01 dB.
  * The level values were not calculated correctly when the selected channels did not correspond to the channel configuration of the track.
* Fixed: Overlap of the X-axis labels (Regression)

v0.7.5.2, 2024-04-10

* Improved: Peak Meter
  * Calibrated the peak meter according to the IEC 61606:1997 / AES17-1998 standard (RMS +3).
  * Added style to display the RMS value as text.
  * Reduced jitter.
* Improved: Increased the maximum amplitude to +6dB.
* Improved: Optimized rendering the axes a little bit and tried to preserve the more imported labels.
* Improved: Artwork fit mode can use the full component window instead of just the client area of the graph.
* Fixed: Setting the LED size and LED gap both to zero caused the component to freeze.
* Fixed: Artwork fit mode "Fill" was implemented backwards.

v0.7.5.1, 2024-04-06

* Fixed: Peak Meter axes now behave as intended.
* Fixed: Sample rate initialization and Nyquist frequency marker display when the component is used in a popup window.
* Fixed: Disappearing artwork when the component is used in a popup window.

v0.7.5.0, 2024-04-04

* New: Spectrogram visualization.
  * Static or scrolling
* New: Peak Meter visualization.
* New: Built-in SoX color scheme and corresponding non-linear amplitude color map suited for the spectrogram visualization.
* New: The context menu can be used to load a preset.
* New: Artwork Fit mode. Defaults to "Fit Big".
* Improved: Double-clicking a preset activates it.
* Improved: Edge cases for the scaling and position of the spectrum bars and curve vs. the X-axis.
* Improved: LED Mode is also applied to the bar background.
* Improved: The LED size and gap can be configured.
* Improved: The font of the X and Y-axis can be configured in all visualizations.
* Fixed: Privacy issue: The preset path will no longer be saved to a preset file.
* Fixed: The spin buttons were not updated when switching between multiple graphs in the configuration dialog.
* Fixed: Inconsistent state of the color buttons and values when switching between styles in the configuration dialog.
* Fixed: User interface colors were not activated after loading a preset.
* Fixed: The custom Solid color was not always saved correctly.
* Fixed: Deadlock condition specific to CUI when playback was set to resume at startup.
* Fixed: Memory leak in tool tips when resizing the component.
* Fixed: Artwork should now consistently be rendered when requested.

v0.7.4.1, 2024-03-14

* Fixed: CUI configurations with styles that use color source "User Interface" caused a hard crash.

v0.7.4.0, 2024-03-13

* New: Amplitude-based color selection.
  * The colors of the spectrum bars can be set based on the amplitude of the frequency when using a horizontal gradient.
  * The colors of the current gradient are used to create a color list. Works with fixed, custom and artwork-based gradients.
  * Only the Bar Area and Bar Peak Area styles support this feature.
* Improved: Gradient editing
  * Adding a color to a gradient will no longer recalculate the position of all colors. The added color will get a position between its predecessor and successor.
  * Removing a color from a gradient will leave all remaining positions untouched.
* Fixed: The user interface colors and Windows colors were not consistently used and updated after the introduction of styles.
* Fixed: Several minor fixes and tweaks to clean up inconsistencies and rough edges.

v0.7.3.0, 2024-03-09

* New: Presets.
  * The configuration of the component can be written to and read from preset files (*.fvsa).
  * The default location of the preset files is the root of your profile directory but this can be changed.
* New: Extra styles.
  * Bar Area: The new name for the Bar Spectrum style.
  * Bar Top: Defines the style for the top of the spectrum bar. Defaults to color source None for backwards compatibility.
  * Peak Area: Defines the style for the area below the peak indicator. Defaults to color source None for backwards compatibility.
  * Peak Top: The new name for the Peak Indicator style.
* Improved: LED mode properly renders the 'LEDs' as blocks.
* Improved: The font of the graph description can be specified.
* Improved: Dark mode tooltips.
* Fixed: Multiple controls were not updated when switching graphs in the configuration dialog.

v0.7.2.0, 2024-03-03

* Changed: The grid lines can be displayed without an X or Y-axis.
  * X-axis and Y-axis mode "None" still disables everything.
  * The X-axis or Y-axis labels can be controlled with the top, bottom, left and right settings.
  * The X-axis Line and Y-axis Line style have been renamed to Vertical and Horizontal Grid Line.

v0.7.2.0-alpha-1, 2024-03-02

* New: Analog-style spectrum analysis. Based on https://codepen.io/TF3RDL/pen/MWLzPoO.
* Improved: Performance optimization. Rendering will stop when the main window is minimized.
* Improved: Small performance optimization in SWIFT.
* Fixed: The style list box in the configuration dialog was not cleared before it was filled again after a reset.
* Fixed (Regression): Gradient brushes are created again with the colors in the same order as shown in the configuration dialog.

v0.7.1.0, 2024-02-29

* Fixed: Reversing the colors of a gradient did not recalculate the position of the colors. Instead it spread out the color evenly.
* Changed: To avoid confusion color source None for the background has been disabled until it can be properly implemented.

v0.7.1.0-rc-3, 2024-02-28

* Improved: Tweaked the background painting again to prevent flashes when resizing the component.
* Fixed: The selected gradient color scheme was not activated after startup.

v0.7.1.0-rc-2, 2024-02-27

* Fixed (Regression): Non-radix-2 FFT's caused a crash.

v0.7.1.0-rc-1, 2024-02-26

* New: The style of the graph description background can be specified.
* New: A marker for the Nyquist frequency can be enabled on the Styles page.
* Improved: The frequency tooltip tries to stay within borders of the component.
* Fixed: The graph description will not be shown when it is left empty or when its color source is set to "None".
* Fixed: The gradient brushes were not recreated when the graph was resized.
* Fixed: X-axis scaling did not obey the selected scaling function.
* Fixed: Most visual elements with color source "None" ignored the setting.

v0.7.1.0-beta-2, 2024-02-22

* New: Multiple graphs.
  * Each graph can be configured to show the analysis of one or more channels.
  * A graph can be flipped horizontally or vertically.
  * Graphs can be stacked vertically or on a horizontal line.
* New: Context menu item to freeze and unfreeze the component.
* Improved: Rendering and spectrum computation are not performed when the component window is hidden (to reduce the load on the computer).

v0.7.1.0-beta-1, 2024-02-14

* New: Sliding Windowed Infinite Fourier Transform (SWIFT). Based on https://codepen.io/TF3RDL/pen/JjBzjeY.
* New: Reaction Alignment parameter allow you to control the delay between the actual playback and the visualization.
* New: The X-axis can be displayed on top, below or on both sides of the spectrum.
* New: The Y-axis can be displayed on left, right or on both sides of the spectrum.
* New: Option to enable or disable the rendering of the mirror image of the spectrum (Anything above the Nyquist frequency). Default is disabled.
* Changed: Y-axis mode Logarithmic is now called Linear/n-th root.
* Fixed: Added some missing range checks in the configuration dialog that could lead to a crash.
* Fixed (Regression): Incorrect background color during startup caused a bright flash in dark mode.

v0.7.0.0, 2024-02-12

* New: Tooltips that provides some explanation about the various configuration settings.

v0.7.0.0-rc-2, 2024-02-10

* Fixed (RC 1 regression): A couple of small bugs that could cause horrible crashes.

v0.7.0.0-rc-1, 2024-02-07

* New: Styles. Moved all the fragmented visual parameters (color, opacity thickness) into one unified style system.
    * Upon first use the old settings are converted to styles and sensible defaults are set for the new features.
    * The "Draw Band Background" option has been removed. It has been replaced by the color source of the dark and light band color.
    * The "Artwork & Dominant Color" background mode has been removed. It has been replaced by the Dominant Color source.
* New: The background and curve peak line and area can be styled.
* Changed: X-axis mode 'Octaves' shows only 'C' notes; Mode 'Notes' shows all notes.
* Improved: Minor performance optimizations due to styles.
* Improved: Optimized the calculation of the Curve visual.
* Fixed (Beta 4 regression): Removed the DirectComposition code that enabled transparent child windows. It was fun while it lasted.

v0.7.0.0-beta-4, 2024-01-29

* New: File path of the artwork can be specified as a file path or a title formatting script that returns a file path.
* Fixed (Beta 3 regression): Crash when resizing the component.

v0.7.0.0-beta-3, 2024-01-28

* New: Brown-Puckette constant Q transform.
* New: Background mode "None" does not draw a background resulting in transparent element.
* New: Full Screen mode for Columns UI.
* Improved: Bar width and peak indicator thickness get rounded to pixels for a more visually pleasing result.

v0.7.0.0-beta-2, 2024-01-26

* New: Acoustic weighting filters (A-, B-, C-, D- and M-weighting (ITU-R 468))
* Improved: Curve mode no longer has vertical lines at the beginning and the end of the spectrum.
* Improved: The Curve line color can be specified.
* Improved: The Curve peak line color can be specified.
* Fixed (Beta 1 regression): Crash when switching to full screen or when modifying the layout.

v0.7.0.0-beta-1, 2024-01-21

* New: The cover art of the playing track can be used as background image.
  * Opacity can be specified.
  * The dominant color of the cover art can be used as a filler.
* New: The dominant colors of the cover art can be used to generate a gradient.
  * Color scheme "Artwork" turns on the feature.
  * Between 2 and 256 colors can be selected.
  * Lightness threshold determines which light colors will be ignored.
* New: The Curve visual has a peak line.
* New: Dark mode support.
* New: Fading AIMP peak mode, a combination of AIMP and Fade Out mode.
* Improved: Curve mode can use a horizontal gradient.
* Improved: The curve is no longer visible as a flat line when no track is playing.

v0.6.0.3, 2024-01-13

* Improved: The sample window size for the FFT is now calculated based on the sample rate and the FFT size.
* Fixed: The spectrum was not cleared after stopping a paused track.
* Fixed: Wrong note names in the tooltip when using a non-default number of bands per octave.

v0.6.0.2, 2024-01-02

* Fixed: Finally found a (the?) correct way to use the sample window duration of foobar2000.
* Fixed: Frequency range specification when using notes.
* Fixed: Code to determine Tooltip text.
* Fixed: The Add button of the configuration dialog still displayed the old color dialog.

v0.6.0.1, 2024-01-01

* Fixed: Bug fix for the broken improved DPI check.

v0.6.0.0, 2023-12-31

* New: Curve visualization with customizable line width and area opacity.
* New: The position of the custom gradient colors can be specified individually.
* New: The color dialog can create colors with a specific opacity.
* Improved: Added fall-back case for pre-Windows 10 1903 versions. Completely untested. Your mileage may vary.
* Improved: Hardened the reading and writing of the configuration.
* Improved: Various minor tweaks with focus on stability and future expandability:
  * The graph is drawn completely even when there is no track playing.
  * The peak indicators animation continues when the track stops playing or when it is paused.
  * The configuration dialog page is remembered.
* Improved: The x axis shows labels for the complete specified frequency range.
* Fixed: Crash when adding multiple instances to CUI (Columns User Interface) layouts.
* Fixed: Removed background 'flash' when the element gets created.
* Fixed: The spin controls of the Pitch setting used a wrong divider.
* Fixed: Rewrote the handling of the spin controls to fix range checking and acceleration handling.

v0.5.1.0, 2023-12-14

* New: Support for DUI and CUI default user interface colors.
* New: LED mode.
* New: The color scheme can be used as a horizontal gradient.
* New: The color for the background of white and black 'keys' can be selected separately.
* New: ([Galss](https://hydrogenaud.io/index.php/topic,125031.msg1036200.html#msg1036200)) window function.
* Improved: Rendering occurs on a separate thread resulting in smoother animation.
* Improved: Re-designed configuration dialog to fit on installations scaled higher than 100%.
* Fixed: Some settings were reset when the configuration dialog re-opened during the same session.
* Fixed: Scaling method was available when other than Linear distribution was selected.
* Fixed: Bug in Median, RMS and RMS Sum summation method.

v0.5.0.0, 2023-12-08

* New: Columns UI support.
* Fixed: Tooltips display at the correct position on installations scaled higher than 100%.

v0.4.2.1, 2023-12-05

* Improved: Some internal tweaks and fixes.
* Fixed: The default size of the configuration dialog was not initialized.

v0.4.2.0, 2023-12-03

* New: Hovering over the spectrum displays a tooltip with the center frequency and the note name (when applicable) of the band over which the mouse hovers.
* New: You can select which channels will be used during the transform in the configuration dialog.
* New: You can select the window function that will be applied to the samples.
* Improved: Made color scheme editing more resilient.
* Improved: Added 30fps refresh rate.
* Improved: The configuration dialog does no longer restrict the minimum size. You can resize it to any size no in case some controls are not accessible.

v0.4.1.1, 2023-11-29

* New: Amplitude increment/decrement is configurable.
* Improved: Some numeric controls are editable again. Range checking has been improved.
* Improved: The high amplitude label and grid line on the Y axis are now fully visible.
* Improved: Labels don't overlap anymore.
* Fixed: The "Band Background" label was cut off.
* Fixed: Range checking on some configuration panel controls.
* Fixed: Content scaling should be DPI-aware now.
* Fixed regression: Resetting the configuration failed.

v0.4.0.0, 2023-11-26

* New: Most colors and the custom color scheme can be modified in the configuration dialog.
* Improved: Each instance of the component now has its own configuration. Note: The fullscreen version is a separate instance.
* Improved: Added spin buttons to most numeric controls.
* Changed: Mel scale mapping is now called Triangular Filter Bank scale mapping.

v0.3.0.0, 2023-11-20

* New: Implemented a first version of a Constant-Q transform (CQT). Default is still FFT.
* New: A custom FFT size can be specified in the configuration dialog.
* New: A sample rate-based FFT size can be specified in the configuration dialog. The FFT size will be calculated based on the duration specified and the sample rate of the track being played.
* New: Implemented Mel scale mapping of the FFT coefficients.
* New: X-axis and Y-axis can hidden by selecting the "None" mode of each of the axes.
* Improved: Added a versioning mechanism to the settings of the component. Unfortunate side-effect: Any configuration will be reset.
* Improved: Tweaked the layout and the size of the configuration dialog a little bit.
* Improved: Removed the client edge of the window for a cleaner look.
* Fixed: The configuration dialog disabled the decibel settings when selecting a logarithmic Y-axis scale.
* Fixed: Opening the visualization when a track was already playing did not show the spectrum.

v0.2.0.0, 2023-11-18

* New: Implemented a configuration dialog.
  * It's not pretty to look at, has a lot of rough edges and is not user-friendly but it works. Use it to play with but except things to change (and hopefully improve).
  * The JSON file will be ignored from now on, possibly later to be re-used for loading and saving presets.
* New: Implemented logarithmic Y-axis.
* New: Experimental "Fade-Out" mode for the peak indicators.

v0.1.0.4, 2023-11-16

* New: Implemented color schemes.
* New: Implemented the peak value indicators.
* Improved: Replaced the FFT with one that supports complex values and non-radix-2 FFT sizes.
* Improved: Improved and refactored rendering code.

v0.1.0.3, 2023-11-14

* New: Implemented the frequency bands of [AveePlayer](https://aveeplayer.com/).
* New: Implemented the smoothing methods of the spectrum.
* New: Added some DirectX debug logging to the console. Set the "LogLevel" parameter to 1 to enable; Use 6 (default) to disable.

v0.1.0.2, 2023-11-13

* New: The configuration is now read from a JSON file. Note: Not all parameters are implemented yet.
* New: Implemented all frequency scaling methods.
* New: Implemented all coefficient summation methods.
* New: The X-axis has 3 extra display modes.

v0.1.0.1, 2023-11-12

* Fixed: Spectrum calculation used the wrong FFT size. A 440Hz A4 note now appears in the right place.
* Fixed: Crash in 32-bit version.

v0.1.0.0, 2023-11-12, *"Scratchin' the itch"*

* Initial release.
