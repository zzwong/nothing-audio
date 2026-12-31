# Third-party notices

These notices cover the named upstream components, not the license of this application.

The build stages [Blood v0.0.29](https://github.com/anomalyco/blood/tree/v0.0.29) and patches its Wayland UI backend. The [Blood license](https://github.com/anomalyco/blood/blob/v0.0.29/LICENSE) is MIT. See also the [toolchain notices](https://github.com/anomalyco/blood/blob/v0.0.29/THIRD-PARTY-NOTICES.md).

The renderer uses [wgpu-native v29.0.1.1](https://github.com/gfx-rs/wgpu-native/releases/tag/v29.0.1.1), supplied under [MIT](https://github.com/gfx-rs/wgpu-native/blob/v29.0.1.1/LICENSE.MIT) or [Apache-2.0](https://github.com/gfx-rs/wgpu-native/blob/v29.0.1.1/LICENSE.APACHE). The build downloads the library separately. No renderer binary is committed here.

The static site generator and interactive preview use [Blood Web](https://github.com/anomalyco/blood-web/tree/98c9d05c78384852852ad37d87c95b8115143d75), including its embedded browser runtime, under the [MIT license](https://github.com/anomalyco/blood-web/blob/98c9d05c78384852852ad37d87c95b8115143d75/LICENSE). Blood Web: Copyright (c) 2026 Anomaly.

## MIT License

Blood: Copyright (c) 2026 Anomaly

wgpu-native: Copyright (c) 2021 The gfx-rs developers

Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the "Software"), to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

## References

See [architecture](docs/architecture.md#protocol-references) for protocol and desktop references. Nothing and CMF are names used to identify devices. This project is independent. The headphone illustration is drawn in Blood, and the included screenshots and recording use a simulated player rather than third-party album artwork.
